// @Author: yangziqiang@baidu.com
// @Time:   17-11-5
// @File:   adrest_stub.cpp

#include <iostream>
#include <fstream>
#include <string>
#include "bsl/string.h"
#include "Configure.h"
#include "com_log.h"
#include "google/protobuf/message.h"
#include "json_to_pb.h"
#include "pb_to_json.h"
#include "hulu/pbrpc/rpc_server.h"
#include "hulu/pbrpc/pbrpc.h"
#include "feedadrest.pb.h"
#include "rpchead/ImRpcHeader.pb.h"
#include "debugpf.h"

using ::baidu::hulu::pbrpc::RpcServer;
using ::baidu::hulu::pbrpc::RpcServerOptions;
using ::baidu::hulu::pbrpc::RpcServerContext;
using im::rpchead::ImRequestHeader;
using im::rpchead::ImResponseHeader;

namespace feed {

class FeedAdrestService : public FeedAdrestServicePbDesc {
public:
    FeedAdrestService() { };
    virtual ~FeedAdrestService() { };

    int do_initialize(const char* json_path) {
        _json_file = bsl::string(json_path);
        CWARNING_LOG("_json_file: %s", _json_file.c_str());
        return 0;
    }

    int get_message_from_json_file(google::protobuf::Message* message) {
        std::ifstream fd(_json_file.c_str());
        std::string json;
        json.assign(std::istreambuf_iterator<char>(fd), std::istreambuf_iterator<char>());
        if (!JsonToProtoMessage(json, message)) {
            CFATAL_LOG("JsonToProtoMessage failed, file_path:%s", _json_file.c_str());
            return -1;
        }
        return 0;
    }

    virtual void seek_ad_info(
            ::google::protobuf::RpcController* controller,
            const FeedAdrestReq* request, FeedAdrestRes* response,
            ::google::protobuf::Closure* done) {
        std::string request_string = request->SerializeAsString();
        CWARNING_LOG("request[%s]", request_string.c_str());
        CWARNING_LOG("request[%s]", request->Utf8DebugString().c_str());
        std::string request_json;
        ProtoMessageToJson(*request, &request_json);
        CWARNING_LOG("request[%s]", request_json.c_str());
        std::ofstream fd_json("adrest_request.json");
        fd_json << request_json;
        fd_json.close();
        std::ofstream fd_debug_string("adrest_request.debug_string");
        fd_debug_string << request->Utf8DebugString();
        fd_debug_string.close();

        if (get_message_from_json_file(response) != 0) {
            CFATAL_LOG("get message from json file failed");
        }

        CWARNING_LOG("response: %s", response->DebugString().c_str());

        if (done) {
            done->Run();
        }

    }

private:
    bsl::string _json_response;
    bsl::string _json_file;
};

}

int main() {
    RpcServer server;
    RpcServerOptions option;
    option.net_threads_num = 1;
    option.worker_threads_num = 1;
    server.set_options(option);

    com_loadlog("./conf", "log.conf");
    comcfg::Configure conf;
    int ret = conf.load("./conf", "adrest_stub.conf");
    if (0 != ret)  {
        CFATAL_LOG("load conf failed");
        return ret;
    }

    feed::FeedAdrestService adrest_service;
    try {
        adrest_service.do_initialize(conf["response_dat"].to_cstr());
        ret = server.RegisterService(&adrest_service);
        if (0 != ret) {
            CFATAL_LOG("server register service failed.");
            return ret;
        }

        int32_t port = conf["server_port"].to_int32();
        ret = server.Start(port);
        if (0 != ret) {
            CFATAL_LOG("server start failed.");
            return ret;
        }

    } catch (comcfg::ConfigException e) {
        CFATAL_LOG("parse conf failed");
        return -1;
    }

    CWARNING_LOG("server running");
    ret = server.WaitForStop();

    com_closelog(3000);
    return 0;
}

/* vim: set expandtab ts=4 sw=4 sts=4 tw=100: */
