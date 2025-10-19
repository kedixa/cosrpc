# cosrpc

本项目实现了一个简洁的RPC框架，其中网络模块依赖[coke](https://github.com/kedixa/coke)，结构化数据格式使用[Protocol Buffers](https://github.com/protocolbuffers/protobuf)，网络协议采用与[srpc](https://github.com/sogou/srpc)一致的形式。该项目站在了巨人的肩膀上，它们在各自擅长的领域，扮演着不可或缺的角色，为观众奉献了一场精彩绝伦的好戏，因此该项目命名为`cos rpc`。

## 设计理念

不同场景下的数据格式和服务名称各不相同，本项目采用代码生成的方式，为每个场景提供便捷的接口。

以`example/database.proto`为例，`protobuf`会生成一份`database.pb.h`和`database.pb.cc`用来实现数据的存储和序列化，而`cosrpc`的代码生成器会为其生成一份`database.cosrpc.h`，用来描述客户端和服务端的接口。

示例中的`service`部分如下

```protobuf
syntax = "proto3";
package database.v1;

service String {
    rpc get(GetRequest) returns (GetResponse);
    rpc set(SetRequest) returns (SetResponse);
    rpc del(DelRequest) returns (DelResponse);
}
```

在服务端会看到下述形式的声明，用户需要继承`StringService`类型并实现这些接口。

```cpp
namespace database::v1 {

class StringService : public ::cosrpc::BasicService {
public:
    virtual
    ::coke::Task<> get(::cosrpc::ServiceContext &ctx,
                       const GetRequest &req,
                       GetResponse &resp) = 0;

    // 其他接口省略
};

}
```

而在客户端，用户会看到类似的函数接口

```cpp
namespace database::v1 {

class StringClient  : public ::cosrpc::BasicClient {
public:
    ::coke::Task<> get(::cosrpc::ClientContext &ctx,
                       const GetRequest &req,
                       GetResponse &resp);

    // 其他接口省略
};

}
```

这样一来，调用一个远程接口，就像调用一个本地函数一样简单

```cpp
coke::Task<> func() {
    // ...

    cosrpc::ClientContext ctx;
    SetRequest req;
    SetResponse resp;

    // 省略创建请求的代码

    co_await cli.set(ctx, req, resp);

    // 省略处理结果的代码
}
```

## 构建环境

- GCC >= 13
- Bazel >= 7

## LICENSE
Apache 2.0
