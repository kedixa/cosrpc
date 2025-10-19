#include <chrono>
#include <format>
#include <iostream>

#include "coke/global.h"
#include "coke/wait.h"
#include "database.cosrpc.h"

template<typename... Args>
void print(std::format_string<Args...> fmt, Args &&...args)
{
    std::cout << std::format(std::move(fmt), std::forward<Args>(args)...);
}

int64_t current_ms()
{
    auto now = std::chrono::system_clock::now().time_since_epoch();
    return std::chrono::duration_cast<std::chrono::milliseconds>(now).count();
}

coke::Task<> use_string_client(cosrpc::ClientParams params)
{
    using namespace database::v1;

    StringClient cli(params);

    // set
    {
        cosrpc::ClientContext ctx;
        SetRequest req;
        SetResponse resp;

        req.set_key("key");
        req.set_timestamp(current_ms());
        req.set_value("value");

        co_await cli.set(ctx, req, resp);

        if (ctx.get_rpc_status() == cosrpc::RPC_STATUS_OK) {
            print("Set OK key:{} code:{} timestamp:{} value:{}\n", req.key(),
                  resp.code(), req.timestamp(), req.value());
        }
        else {
            print("Set FAIL key:{} status:{} error:{}\n", req.key(),
                  ctx.get_rpc_status(), ctx.get_rpc_error());
        }
    }

    // get
    {
        cosrpc::ClientContext ctx;
        GetRequest req;
        GetResponse resp;

        req.set_key("key");

        co_await cli.get(ctx, req, resp);

        if (ctx.get_rpc_status() == cosrpc::RPC_STATUS_OK) {
            print("Get OK key:{} code:{} timestamp:{} value:{}\n", req.key(),
                  resp.code(), resp.timestamp(), resp.value());
        }
        else {
            print("Get FAIL key:{} status:{} error:{}\n", req.key(),
                  ctx.get_rpc_status(), ctx.get_rpc_error());
        }
    }

    // del
    {
        cosrpc::ClientContext ctx;
        DelRequest req;
        DelResponse resp;

        req.set_key("key");

        co_await cli.del(ctx, req, resp);

        if (ctx.get_rpc_status() == cosrpc::RPC_STATUS_OK) {
            print("Del OK key:{} code:{} timestamp:{}\n", req.key(),
                  resp.code(), resp.timestamp());
        }
        else {
            print("Del FAIL status:{} error:{}\n", ctx.get_rpc_status(),
                  ctx.get_rpc_error());
        }
    }
}

coke::Task<> use_hash_client(cosrpc::ClientParams params)
{
    using namespace database::v1;

    HashClient cli(params);

    // hset
    {
        cosrpc::ClientContext ctx;
        HsetRequest req;
        HsetResponse resp;
        FieldElement *fe;

        req.set_key("hashkey");

        fe = req.add_elements();
        fe->set_field("field1");
        fe->set_element("element1");
        fe = req.add_elements();
        fe->set_field("field2");
        fe->set_element("element2");

        co_await cli.hset(ctx, req, resp);
        if (ctx.get_rpc_status() == cosrpc::RPC_STATUS_OK) {
            print("Hset OK key:{} code:{}\n", req.key(), resp.code());
        }
        else {
            print("Hset FAIL key:{} status:{} error:{}\n", req.key(),
                  ctx.get_rpc_status(), ctx.get_rpc_error());
        }
    }

    // hdel
    {
        cosrpc::ClientContext ctx;
        HdelRequest req;
        HdelResponse resp;

        req.set_key("hashkey");
        req.add_fields("field1");

        co_await cli.hdel(ctx, req, resp);
        if (ctx.get_rpc_status() == cosrpc::RPC_STATUS_OK) {
            print("Hdel OK key:{} code:{}\n", req.key(), resp.code());
        }
        else {
            print("Hdel FAIL key:{} status:{} error:{}\n", req.key(),
                  ctx.get_rpc_status(), ctx.get_rpc_error());
        }
    }

    // hget
    {
        cosrpc::ClientContext ctx;
        HgetRequest req;
        HgetResponse resp;

        req.set_key("hashkey");
        req.add_fields("field1");
        req.add_fields("field2");

        co_await cli.hget(ctx, req, resp);
        if (ctx.get_rpc_status() == cosrpc::RPC_STATUS_OK) {
            print("Hget OK key:{} code:{}\n", req.key(), resp.code());
            for (const auto &e : resp.values()) {
                print("  element:{}\n", e);
            }
        }
        else {
            print("Hget FAIL key:{} status:{} error:{}\n", req.key(),
                  ctx.get_rpc_status(), ctx.get_rpc_error());
        }
    }

    // del
    {
        cosrpc::ClientContext ctx;
        DelRequest req;
        DelResponse resp;

        req.set_key("hashkey");

        co_await cli.del(ctx, req, resp);

        if (ctx.get_rpc_status() == cosrpc::RPC_STATUS_OK) {
            print("Del OK key:{} code:{}\n", req.key(), resp.code());
        }
        else {
            print("Del FAIL status:{} error:{}\n", ctx.get_rpc_status(),
                  ctx.get_rpc_error());
        }
    }
}

int main()
{
    GOOGLE_PROTOBUF_VERIFY_VERSION;

    cosrpc::ClientParams params = {
        .host = "127.0.0.1",
        .port = "1412",
    };

    coke::sync_wait(use_string_client(params));
    coke::sync_wait(use_hash_client(params));

    google::protobuf::ShutdownProtobufLibrary();

    return 0;
}
