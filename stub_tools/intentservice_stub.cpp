/***********************************************************************
 * 
 * Copyright (c) 2019 Baidu.com, Inc. All Rights Reserved
 *
 ***********************************************************************/


/**
 * @file    user_center_stub.cpp
 * @author  menjunyi(menjunyi@baidu.com)
 * @date    2019年11月25日 11时00分
 * @brief   user_center_stub
 *
 *
 **/

#include <iostream>
#include <fstream>
#include <string>
#include "bsl/string.h"
#include "Configure.h"
#include "com_log.h"
#include "google/protobuf/message.h"
#include "json_to_pb.h"
#include "hulu/pbrpc/rpc_server.h"
#include "hulu/pbrpc/pbrpc.h"
#include "rpchead/ImRpcHeader.pb.h"
#include "intent_service.pb.h"

using ::baidu::hulu::pbrpc::RpcServer;
using ::baidu::hulu::pbrpc::RpcServerOptions;
using ::baidu::hulu::pbrpc::RpcServerContext;
using im::rpchead::ImRequestHeader;
using im::rpchead::ImResponseHeader;
namespace feed {
    
class IntentServiceStub : public im::goldengate::intent::IntentService {
public:
    IntentServiceStub() { };
    virtual ~IntentServiceStub() { };

    int do_initialize(const char* json_path) {
        _json_file = bsl::string(json_path);
        return 0;
    }

    int load_data() {
        // 从文件读取json返回内容
        FILE* fp = fopen(_json_file.c_str(), "r");
        if (NULL == fp) {
            CFATAL_LOG("open json file failed, path [%s]", _json_file.c_str());
            return -1;
        }
        char buffer[PATH_MAX];
        _json_response.clear();
        while (fgets(buffer, PATH_MAX, fp) != NULL) {
            size_t len = strlen(buffer);
            if (0 < len && buffer[len - 1] == '\n') {
                buffer[len - 1] = ' ';
            }
            _json_response.append(buffer);
        }
        fclose(fp);
        return 0;
    }

    virtual void get_intent_all(
            ::google::protobuf::RpcController* controller,
            const im::goldengate::intent::IntentAllRequest* request,
            im::goldengate::intent::IntentAllResponse* response,
            ::google::protobuf::Closure* done) {

        RpcServerContext *cntx = static_cast<RpcServerContext*>(controller);
        ImRequestHeader  im_req_hdr;
        ImResponseHeader im_res_hdr;

        if (!im_req_hdr.ParseFromString(cntx->GetRequestUserData())) {
            CFATAL_LOG("parse ImRequestHeader FAILED");
            return;
        }

        CWARNING_LOG("usercenter_response[%s]", response->DebugString().c_str());
        if (load_data()) {
            CWARNING_LOG("load response failed.");
            return;
        }

        try {
            std::string error;
            if (!JsonToProtoMessage(std::string(_json_response.c_str()), response, &error)) {
                CWARNING_LOG("json to protobuf failed, json is [%s], error [%s]",
                        _json_response.c_str(), error.c_str());
                return;
            }
        } catch (std::exception& ex) {
            CFATAL_LOG("build pb response from json exception: %s", ex.what());
            return;
        } catch (...) {
            CFATAL_LOG("build pb reponse from json unknown error");
            return;
        }

        {
            std::string str;
            im_res_hdr.SerializeToString(&str);
            cntx->SetResponseUserData(str);
            CWARNING_LOG("ImResponseHeader size: %lu bytes", str.size());
        }

        if (done) {
            done->Run();
        }
    }

private:
    bsl::string _json_response;
    bsl::string _json_file;
};
} // namespace feed

namespace {
// there's no way to get ul_logstat_t* from comlog.
// leaving this untouched will disable ullog printing.
// debugpf needs this to init.

void thread_initializer(int unused) {
    static_cast<void>(unused);
}
}

int main() {
    RpcServer server;
    RpcServerOptions option;
    option.net_threads_num = 1;
    option.worker_threads_num = 1;
    option.thread_init_proc = thread_initializer;
    server.set_options(option);

    com_loadlog("./conf", "log.conf");
    comcfg::Configure conf;
    int ret = conf.load("./conf", "intentservice_stub.conf");
    if (0 != ret)  {
        CFATAL_LOG("load conf failed");
        return ret;
    }

    feed::IntentServiceStub service_stub;
    try {
        service_stub.do_initialize(conf["response_dat"].to_cstr());
        ret = server.RegisterService(&service_stub);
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
