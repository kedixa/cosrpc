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

#ifndef COSRPC_CONSTANT_H
#define COSRPC_CONSTANT_H

namespace cosrpc {

// clang-format off

enum {
    RPC_DATA_PROTOBUF = 0,
};

enum {
    RPC_STATUS_UNDEFINED        = 0,
    RPC_STATUS_OK               = 1,
    RPC_STATUS_SERVICE_NOTFOUND = 2,
    RPC_STATUS_METHOD_NOTFOUND  = 3,
    RPC_STATUS_METAERROR        = 4,

    RPC_STATUS_REQ_SERIALIZE_ERROR      = 11,
    RPC_STATUS_REQ_DESERIALIZE_ERROR    = 12,
    RPC_STATUS_RESP_SERIALIZE_ERROR     = 19,
    RPC_STATUS_RESP_DESERIALIZE_ERROR   = 20,


	RPC_STATUS_URI_INVALID          = 30,
	RPC_STATUS_UPSTREAM_FAILED      = 31,

	RPC_STATUS_SYSTEM_ERROR         = 100,
	RPC_STATUS_SSL_ERROR            = 101,
	RPC_STATUS_DNS_ERROR            = 102,
	RPC_STATUS_PROCESS_TERMINATED   = 103,
};

enum {
    RPC_COMPRESS_NONE = 0,
};

// clang-format on

} // namespace cosrpc

#endif // COSRPC_CONSTANT_H
