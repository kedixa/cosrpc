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

#ifndef COSRPC_MESSAGE_H
#define COSRPC_MESSAGE_H

#include <cstddef>
#include <cstdint>
#include <string>

#include "workflow/ProtocolMessage.h"

namespace cosrpc {

class RpcMessage : public protocol::ProtocolMessage {
    enum {
        APPEND_INIT = 0,
        APPEND_HEAD = 1,
        APPEND_META = 2,
        APPEND_BODY = 3,
        APPEND_DONE = 4,
    };

    static bool append_to(const char *&cur, const char *end, std::string &str,
                          std::size_t total_size);

public:
    void set_meta(std::string meta) { this->meta = std::move(meta); }

    std::string &get_meta() { return meta; }

    const std::string &get_meta() const { return meta; }

    void set_body(std::string body) { this->body = std::move(body); }

    std::string &get_body() { return body; }

    const std::string &get_body() const { return body; }

protected:
    virtual int encode(struct iovec vectors[], int max) override;

    virtual int append(const void *buf, size_t *size) override;

private:
    int append_state{APPEND_INIT};
    uint32_t recv_meta_size;
    uint32_t recv_body_size;

    std::string head;
    std::string meta;
    std::string body;
};

using RpcRequest = RpcMessage;
using RpcResponse = RpcMessage;

} // namespace cosrpc

#endif // COSRPC_MESSAGE_H
