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

#ifndef COSRPC_BASIC_SERVICE_H
#define COSRPC_BASIC_SERVICE_H

#include <functional>
#include <string>
#include <unordered_map>

#include <google/protobuf/message.h>

#include "coke/task.h"
#include "cosrpc/constant.h"
#include "cosrpc/srpc_meta.pb.h"
#include "cosrpc/task.h"

namespace cosrpc {

using ProtobufMessage = google::protobuf::Message;

class ServiceContext {
private:
    ServiceContext(RpcTask *task) : task(task), replied(false) {}

public:
    ServiceContext(const ServiceContext &) = delete;
    ServiceContext &operator=(const ServiceContext &) = delete;

    ~ServiceContext() = default;

    bool is_replied() const { return replied; }

    int get_rpc_status() const { return rpc_resp.response().status_code(); }

    int get_rpc_error() const { return rpc_resp.response().error(); }

    void set_rpc_status(int code)
    {
        rpc_resp.mutable_response()->set_status_code(code);
    }

    void set_rpc_error(int error)
    {
        rpc_resp.mutable_response()->set_error(error);
    }

    coke::Task<> reply() { return do_reply(); }

    void noreply()
    {
        if (!replied) {
            task->noreply();
            replied = true;
        }
    }

public:
    // Don't use `Method &` here.
    template<typename Req, typename Resp, typename Method>
    coke::Task<> invoke(Method method);

private:
    coke::Task<> do_reply(bool nobody = false)
    {
        if (replied)
            co_return;

        std::string resp_meta, resp_body;

        if (!nobody && !resp_msg->SerializeToString(&resp_body)) {
            set_rpc_status(RPC_STATUS_RESP_SERIALIZE_ERROR);
            set_rpc_error(-1);
            noreply();
            co_return;
        }

        rpc_resp.set_compress_type(RPC_COMPRESS_NONE);
        rpc_resp.set_origin_size((int32_t)resp_body.size());
        rpc_resp.set_compressed_size(0);
        rpc_resp.set_data_type(RPC_DATA_PROTOBUF);

        if (!rpc_resp.SerializeToString(&resp_meta)) {
            set_rpc_status(RPC_STATUS_RESP_SERIALIZE_ERROR);
            set_rpc_error(-1);
            noreply();
            co_return;
        }

        RpcResponse *task_resp = task->get_resp();
        task_resp->set_meta(std::move(resp_meta));
        task_resp->set_body(std::move(resp_body));

        co_await RpcAwaiter(task, true);
        replied = true;

        if (task->get_state() == WFT_STATE_SYS_ERROR) {
            set_rpc_status(RPC_STATUS_SYSTEM_ERROR);
            set_rpc_error(task->get_error());
        }

        co_return;
    }

private:
    bool replied;
    RpcTask *task;
    ProtobufMessage *resp_msg{nullptr};

    RPCMeta rpc_req;
    RPCMeta rpc_resp;
    std::string req_body;

    friend class Server;
};

using rpc_method_t = std::function<coke::Task<>(ServiceContext &)>;

class BasicService {
public:
    BasicService(const std::string &service_name) : name(service_name) {}
    virtual ~BasicService() = default;

    std::string get_name() const { return name; }

    bool has_method(const std::string &method_name) const
    {
        return methods.contains(method_name);
    }

    void add_method(const std::string &method_name, rpc_method_t &&method)
    {
        methods[method_name] = std::move(method);
    }

    rpc_method_t *get_method(const std::string &method_name)
    {
        auto it = methods.find(method_name);

        if (it != methods.end())
            return &(it->second);

        return nullptr;
    }

private:
    std::string name;
    std::unordered_map<std::string, rpc_method_t> methods;
};

template<typename Req, typename Resp, typename Method>
coke::Task<> ServiceContext::invoke(Method method)
{
    Req req;
    Resp resp;

    if (!req.ParseFromString(req_body)) {
        set_rpc_status(RPC_STATUS_REQ_DESERIALIZE_ERROR);
        set_rpc_error(-1);
        co_await do_reply(true);
        co_return;
    }

    this->resp_msg = &resp;
    this->set_rpc_status(RPC_STATUS_OK);
    this->set_rpc_error(0);

    co_await method(*this, req, resp);
    co_await reply();
}

} // namespace cosrpc

#endif // COSRPC_BASIC_SERVICE_H
