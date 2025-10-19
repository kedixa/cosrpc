/**
 * Copyright 2025 kedixa.
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 *
 * Authors: kedixa (https://github.com/kedixa)
 */

#ifndef COSRPC_SERVER_H
#define COSRPC_SERVER_H

#include <memory>
#include <string>
#include <unordered_map>

#include "coke/task.h"
#include "cosrpc/basic_service.h"
#include "cosrpc/srpc_meta.pb.h"
#include "cosrpc/task.h"
#include "workflow/WFServer.h"

namespace cosrpc {

struct ServerParams {
    TransportType transport_type{TT_TCP};
    std::size_t max_connections{2000};
    int peer_response_timeout{10 * 1000};
    int receive_timeout{-1};
    int keep_alive_timeout{60 * 1000};
    std::size_t request_size_limit{(std::size_t)-1};
    int ssl_accept_timeout{10 * 1000};

    operator WFServerParams() const noexcept
    {
        WFServerParams r = SERVER_PARAMS_DEFAULT;

        r.transport_type = transport_type;
        r.max_connections = max_connections;
        r.peer_response_timeout = peer_response_timeout;
        r.receive_timeout = receive_timeout;
        r.keep_alive_timeout = keep_alive_timeout;
        r.request_size_limit = request_size_limit;
        r.ssl_accept_timeout = ssl_accept_timeout;

        return r;
    }
};

class Server : public WFServer<RpcRequest, RpcResponse> {
private:
    static auto get_process(Server *server)
    {
        return [server](RpcTask *task) -> void {
            coke::Task<> co_task = server->co_process(task);
            co_task.detach_on_series(series_of(task));
        };
    }

    static void dummy_dtor(void *) {}

    Server(const WFServerParams &params, const ServerParams &srv_params)
        : WFServer<RpcRequest, RpcResponse>(&params, get_process(this)),
          srv_params(srv_params)
    {
    }

public:
    explicit Server(const ServerParams &params) : Server(params, params) {}

    void add_service(std::shared_ptr<BasicService> service)
    {
        services[service->get_name()] = std::move(service);
    }

    void add_service(BasicService &service)
    {
        auto ptr = std::shared_ptr<BasicService>(&service, dummy_dtor);
        add_service(std::move(ptr));
    }

protected:
    virtual coke::Task<> co_process(RpcTask *task)
    {
        ServiceContext ctx(task);
        RpcRequest *req = task->get_req();

        if (!ctx.rpc_req.ParseFromString(req->get_meta())) {
            ctx.set_rpc_status(RPC_STATUS_METAERROR);
            ctx.set_rpc_error(-1);
            co_await ctx.do_reply(true);
            co_return;
        }

        std::string service_name = ctx.rpc_req.request().service_name();
        std::string method_name = ctx.rpc_req.request().method_name();

        auto it = services.find(service_name);
        if (it == services.end()) {
            ctx.set_rpc_status(RPC_STATUS_SERVICE_NOTFOUND);
            ctx.set_rpc_error(-1);
            co_await ctx.do_reply(true);
            co_return;
        }

        rpc_method_t *func = it->second->get_method(method_name);
        if (!func) {
            ctx.set_rpc_status(RPC_STATUS_METHOD_NOTFOUND);
            ctx.set_rpc_error(-1);
            co_await ctx.do_reply(true);
            co_return;
        }

        ctx.req_body = std::move(req->get_body());
        co_await (*func)(ctx);
    }

protected:
    std::unordered_map<std::string, std::shared_ptr<BasicService>> services;
    ServerParams srv_params;
};

} // namespace cosrpc

#endif // COSRPC_SERVER_H
