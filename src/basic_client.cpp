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

#include <cstring>

#include "workflow/WFTaskError.h"
#include "workflow/WFTaskFactory.h"

#include "cosrpc/basic_client.h"
#include "cosrpc/task.h"

namespace cosrpc {

static RpcTask *create_rpc_task(const std::string &host,
                                const std::string &port, int retry_max)
{
    using ComplexTask = WFComplexClientTask<RpcRequest, RpcResponse>;

    auto *task = new ComplexTask(retry_max, nullptr);
    ParsedURI uri;

    uri.scheme = strdup("cosrpc");
    uri.host = strdup(host.c_str());
    uri.port = strdup(port.c_str());

    if (!uri.scheme || !uri.host || !uri.port) {
        uri.state = URI_STATE_ERROR;
        uri.error = errno;
    }
    else
        uri.state = URI_STATE_SUCCESS;

    task->init(std::move(uri));
    task->set_transport_type(TT_TCP);

    return task;
}

coke::Task<> BasicClient::request_impl(ClientContext &ctx)
{
    std::string req_meta, req_body;

    if (!ctx.req_msg->SerializeToString(&req_body)) {
        ctx.rpc_status = RPC_STATUS_REQ_SERIALIZE_ERROR;
        ctx.rpc_error = -1;
        co_return;
    }

    ctx.rpc_req.set_origin_size((int32_t)req_body.size());
    ctx.rpc_req.set_compressed_size(0);

    if (!ctx.rpc_req.SerializeToString(&req_meta)) {
        ctx.rpc_status = RPC_STATUS_REQ_SERIALIZE_ERROR;
        ctx.rpc_error = -1;
        co_return;
    }

    RpcTask *task = create_rpc_task(params.host, params.port, params.retry_max);

    RpcRequest *req = task->get_req();
    req->set_meta(std::move(req_meta));
    req->set_body(std::move(req_body));

    co_await RpcAwaiter(task);

    int state = task->get_state();
    int error = task->get_error();

    if (state != WFT_STATE_SUCCESS) {
        switch (state) {
        case WFT_STATE_SSL_ERROR:
            ctx.rpc_status = RPC_STATUS_SSL_ERROR;
            ctx.rpc_error = error;
            break;

        case WFT_STATE_SYS_ERROR:
            ctx.rpc_status = RPC_STATUS_SYSTEM_ERROR;
            ctx.rpc_error = error;
            break;

        case WFT_STATE_DNS_ERROR:
            ctx.rpc_status = RPC_STATUS_DNS_ERROR;
            ctx.rpc_error = error;
            break;

        case WFT_STATE_ABORTED:
            ctx.rpc_status = RPC_STATUS_PROCESS_TERMINATED;
            ctx.rpc_error = error;
            break;

        case WFT_STATE_TASK_ERROR:
            switch (error) {
            case WFT_ERR_URI_PARSE_FAILED:
            case WFT_ERR_URI_SCHEME_INVALID:
            case WFT_ERR_URI_PORT_INVALID:
                ctx.rpc_status = RPC_STATUS_URI_INVALID;
                break;
            case WFT_ERR_UPSTREAM_UNAVAILABLE:
                ctx.rpc_status = RPC_STATUS_UPSTREAM_FAILED;
                break;
            default:
                ctx.rpc_status = RPC_STATUS_UNDEFINED;
                ctx.rpc_error = error;
                break;
            }
            break;

        default:
            ctx.rpc_status = RPC_STATUS_UNDEFINED;
            ctx.rpc_error = error;
            break;
        }

        co_return;
    }

    RpcResponse *resp = task->get_resp();
    const std::string &resp_meta = resp->get_meta();
    const std::string &resp_body = resp->get_body();

    if (!ctx.rpc_resp.ParseFromString(resp_meta) ||
        !ctx.resp_msg->ParseFromString(resp_body))
    {
        ctx.rpc_status = RPC_STATUS_RESP_DESERIALIZE_ERROR;
        ctx.rpc_error = -1;
    }
    else {
        ctx.rpc_status = ctx.rpc_resp.response().status_code();
        ctx.rpc_error = ctx.rpc_resp.response().error();
    }

    co_return;
}

} // namespace cosrpc
