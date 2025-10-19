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

#include <arpa/inet.h>

#include "cosrpc/message.h"

namespace cosrpc {

constexpr std::size_t RPC_HEADER_LEN = 16;

bool RpcMessage::append_to(const char *&cur, const char *end, std::string &str,
                           std::size_t total_size)
{
    std::size_t left = total_size - str.size();

    if (left > (std::size_t)(end - cur))
        left = (std::size_t)(end - cur);

    str.append(cur, cur + left);
    cur += left;

    return str.size() == total_size;
}

int RpcMessage::encode(struct iovec vectors[], int max)
{
    uint32_t meta_len = htonl(meta.size());
    uint32_t body_len = htonl(body.size());
    uint32_t zero = 0;

    head.reserve(RPC_HEADER_LEN);
    head.assign("SRPC")
        .append((const char *)&meta_len, 4)
        .append((const char *)&body_len, 4)
        .append((const char *)&zero, 4);

    vectors[0].iov_base = (void *)head.data();
    vectors[0].iov_len = head.size();
    vectors[1].iov_base = (void *)meta.data();
    vectors[1].iov_len = meta.size();
    vectors[2].iov_base = (void *)body.data();
    vectors[2].iov_len = body.size();

    return 3;
}

int RpcMessage::append(const void *buf, size_t *size)
{
    const char *cur = (const char *)buf;
    const char *end = cur + *size;
    int ret = 0;

    switch (append_state) {
    case APPEND_INIT:
        head.reserve(RPC_HEADER_LEN);
        append_state = APPEND_HEAD;
        [[fallthrough]];

    case APPEND_HEAD: {
        if (!append_to(cur, end, head, RPC_HEADER_LEN))
            break;

        if (!head.starts_with("SRPC")) {
            errno = EBADMSG;
            return -1;
        }

        const uint32_t *p = (const uint32_t *)head.data();
        std::size_t limit = get_size_limit();

        recv_meta_size = ntohl(p[1]);
        recv_body_size = ntohl(p[2]);

        if (recv_meta_size > limit || recv_body_size > limit - recv_meta_size) {
            errno = EMSGSIZE;
            return -1;
        }

        meta.reserve(recv_meta_size);
        append_state = APPEND_META;
        [[fallthrough]];
    }

    case APPEND_META:
        if (!append_to(cur, end, meta, recv_meta_size))
            break;

        body.reserve(recv_body_size);
        append_state = APPEND_BODY;
        [[fallthrough]];

    case APPEND_BODY:
        if (!append_to(cur, end, body, recv_body_size))
            break;

        append_state = APPEND_DONE;
        [[fallthrough]];

    case APPEND_DONE:
        ret = 1;
    }

    *size = cur - (const char *)buf;
    return ret;
}

} // namespace cosrpc
