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

#ifndef COSRPC_BASIC_CLIENT_H
#define COSRPC_BASIC_CLIENT_H

#include <string>
#include <string_view>
#include <type_traits>

#include <google/protobuf/message.h>

#include "coke/task.h"
#include "cosrpc/constant.h"
#include "cosrpc/srpc_meta.pb.h"

namespace cosrpc {

using ProtobufMessage = google::protobuf::Message;

class BasicClient;

struct ClientParams {
    std::string host;
    std::string port;

    int retry_max{0};
};

class ClientContext {
public:
    ClientContext() = default;
    ~ClientContext() = default;

    int get_rpc_status() const { return rpc_status; }

    int get_rpc_error() const { return rpc_error; }

    void set_service_name(const std::string &service_name)
    {
        rpc_req.mutable_request()->set_service_name(service_name);
    }

    void set_method_name(const std::string &method_name)
    {
        rpc_req.mutable_request()->set_method_name(method_name);
    }

    const std::string &get_service_name() const
    {
        return rpc_req.request().service_name();
    }

    const std::string &get_method_name() const
    {
        return rpc_req.request().method_name();
    }

private:
    int rpc_status{RPC_STATUS_OK};
    int rpc_error{0};

    RPCMeta rpc_req;
    RPCMeta rpc_resp;

    const ProtobufMessage *req_msg{nullptr};
    ProtobufMessage *resp_msg{nullptr};

    friend BasicClient;
};

class BasicClient {
public:
    BasicClient(const ClientParams &params) : params(params) {}

    ClientContext make_context() { return ClientContext(); }

    template<typename Request, typename Response>
        requires (std::is_base_of_v<ProtobufMessage, Request> &&
                  std::is_base_of_v<ProtobufMessage, Response>)
    coke::Task<> do_request(ClientContext &ctx, const Request &req,
                            Response &resp)
    {
        ctx.req_msg = &req;
        ctx.resp_msg = &resp;

        return request_impl(ctx);
    }

private:
    coke::Task<> request_impl(ClientContext &ctx);

private:
    ClientParams params;
};

} // namespace cosrpc

#endif // COSRPC_BASIC_CLIENT_H
