#include <format>
#include <iostream>
#include <map>
#include <shared_mutex>
#include <string>

#include "cosrpc/server.h"
#include "database.cosrpc.h"

constexpr int32_t DB_OP_SUCCESS = 0;
constexpr int32_t DB_KEY_MISSING = 1;

template<typename... Args>
void print(std::format_string<Args...> fmt, Args &&...args)
{
    std::cout << std::format(std::move(fmt), std::forward<Args>(args)...);
}

namespace database::v1 {

class StringServiceImpl : public StringService {
    struct Value {
        int64_t timestamp;
        std::string value;
    };

public:
    coke::Task<> get(::cosrpc::ServiceContext &ctx, const GetRequest &req,
                     GetResponse &resp) override
    {
        {
            std::shared_lock _(mtx);

            auto it = db.find(req.key());
            if (it == db.end())
                resp.set_code(DB_KEY_MISSING);
            else {
                resp.set_code(DB_OP_SUCCESS);
                resp.set_timestamp(it->second.timestamp);
                resp.set_value(it->second.value);
            }
        }

        print("GET key:{} ret:{} vsize:{}\n", req.key(), resp.code(),
              resp.value().size());

        // ATTENTION: reply out of lock
        co_await ctx.reply();
    }

    coke::Task<> set(::cosrpc::ServiceContext &ctx, const SetRequest &req,
                     SetResponse &resp) override
    {
        {
            std::lock_guard _(mtx);
            db[req.key()] = Value{req.timestamp(), req.value()};
        }

        resp.set_code(DB_OP_SUCCESS);

        print("SET key:{} ret:{} vsize:{}\n", req.key(), DB_OP_SUCCESS,
              req.value().size());

        // Without explicit call ctx.reply, it will be executed automatically.
        co_return;
    }

    coke::Task<> del(::cosrpc::ServiceContext &ctx, const DelRequest &req,
                     DelResponse &resp) override
    {
        {
            std::lock_guard _(mtx);

            auto it = db.find(req.key());
            if (it == db.end())
                resp.set_code(DB_KEY_MISSING);
            else {
                resp.set_code(DB_OP_SUCCESS);
                resp.set_timestamp(it->second.timestamp);
                db.erase(it);
            }
        }

        print("DEL key:{} ret:{}\n", req.key(), resp.code());

        co_return;
    }

private:
    std::shared_mutex mtx;
    std::map<std::string, Value> db;
};

class HashServiceImpl : public HashService {
    using value_t = std::map<std::string, std::string>;

public:
    ::coke::Task<> hget(::cosrpc::ServiceContext &ctx, const HgetRequest &req,
                        HgetResponse &resp) override
    {
        {
            std::shared_lock _(mtx);

            auto it = db.find(req.key());
            if (it == db.end())
                resp.set_code(DB_KEY_MISSING);
            else {
                value_t value = it->second;

                for (int i = 0; i < req.fields_size(); i++) {
                    auto fit = value.find(req.fields(i));
                    if (fit == value.end())
                        resp.add_values("");
                    else
                        resp.add_values(fit->second);
                }

                resp.set_code(DB_OP_SUCCESS);
            }
        }

        print("HGET key:{} fields:{} ret:{}\n", req.key(), req.fields_size(),
              resp.code());

        co_return;
    }

    ::coke::Task<> hset(::cosrpc::ServiceContext &ctx, const HsetRequest &req,
                        HsetResponse &resp) override
    {
        {
            std::lock_guard _(mtx);

            auto it = db.lower_bound(req.key());
            if (it == db.end() || it->first != req.key())
                it = db.emplace_hint(it, req.key(), value_t{});

            value_t &value = it->second;
            for (int i = 0; i < req.elements_size(); i++) {
                const FieldElement &fe = req.elements(i);
                value[fe.field()] = fe.element();
            }

            resp.set_code(DB_OP_SUCCESS);
        }

        print("HSET key:{} fields:{} ret:{}\n", req.key(), req.elements_size(),
              resp.code());

        co_return;
    }

    ::coke::Task<> hdel(::cosrpc::ServiceContext &ctx, const HdelRequest &req,
                        HdelResponse &resp) override
    {
        {
            std::lock_guard _(mtx);

            auto it = db.find(req.key());
            if (it == db.end())
                resp.set_code(DB_KEY_MISSING);
            else {
                for (int i = 0; i < req.fields_size(); i++)
                    it->second.erase(req.fields(i));

                resp.set_code(DB_OP_SUCCESS);
            }
        }

        print("HDEL key:{} fields:{} ret:{}\n", req.key(), req.fields_size(),
              resp.code());

        co_return;
    }

    ::coke::Task<> del(::cosrpc::ServiceContext &ctx, const DelRequest &req,
                       DelResponse &resp) override
    {
        {
            std::lock_guard _(mtx);

            auto it = db.find(req.key());
            if (it == db.end())
                resp.set_code(DB_KEY_MISSING);
            else {
                db.erase(it);
                resp.set_code(DB_OP_SUCCESS);
            }
        }

        print("DEL key:{} ret:{}\n", req.key(), resp.code());

        co_return;
    }

private:
    std::shared_mutex mtx;
    std::map<std::string, value_t> db;
};

} // namespace database::v1

int main()
{
    GOOGLE_PROTOBUF_VERIFY_VERSION;

    int port = 1412;
    cosrpc::ServerParams params;
    cosrpc::Server srv(params);

    database::v1::StringServiceImpl string_service;
    database::v1::HashServiceImpl hash_service;
    srv.add_service(string_service);
    srv.add_service(hash_service);

    print("Start server on port {}\n", port);

    if (srv.start(port) < 0) {
        print("Start server error {} {}\n", (int)errno, strerror(errno));
        return 1;
    }

    print("Press Enter to stop server.\n");
    std::cin.get();
    srv.stop();

    google::protobuf::ShutdownProtobufLibrary();
    return 0;
}
