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

#ifndef COSRPC_TASK_H
#define COSRPC_TASK_H

#include "coke/basic_awaiter.h"
#include "cosrpc/message.h"
#include "workflow/WFTask.h"

namespace cosrpc {

using RpcTask = WFNetworkTask<RpcRequest, RpcResponse>;

class RpcAwaiter : public coke::BasicAwaiter<void> {
public:
    RpcAwaiter(RpcTask *task, bool in_series = false)
    {
        task->set_callback([info = this->get_info()](void *) {
            auto *awaiter = info->get_awaiter<RpcAwaiter>();
            awaiter->done();
        });

        this->set_task(task, in_series);
    }
};

} // namespace cosrpc

#endif // COSRPC_TASK_H
