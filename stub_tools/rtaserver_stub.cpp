/***********************************************************************
 * 
 * Copyright (c) 2021 Baidu.com, Inc. All Rights Reserved
 *
 ***********************************************************************/
/**
 * @file    rtaserver_stub.cpp
 * @author  keshuai(keshuai@baidu.com)
 * @date    2021年01月28日
 * @brief   rtaserver stub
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
#include "rtaserver-interface.pb.h"
#include "rpchead/ImRpcHeader.pb.h"
#include "debugpf.h"

using ::baidu::hulu::pbrpc::RpcServer;
using ::baidu::hulu::pbrpc::RpcServerOptions;
using ::baidu::hulu::pbrpc::RpcServerContext;
using im::rpchead::ImRequestHeader;
using im::rpchead::ImResponseHeader;

namespace feed {
    
class FeedRtaServerService : public feed::rtaserver::RtaServerService {
public:
    FeedRtaServerService() {}
    virtual ~FeedRtaServerService() {}

    int do_initialize(const char* json_path) {
        _json_file = bsl::string(json_path);
        return 0;
    }

    int handle_debugpf(ImRequestHeader *req, ImResponseHeader *res) {
        if (!req->has_qid()) {
            CFATAL_LOG("qid is missing in ImRequestHeader");
            return -1;
        }
        if (!req->has_debug_request_binary()) {
            CWARNING_LOG("this is not debugpf request");
            return 0;
        }
        unsigned long qid64 = req->qid();
        CWARNING_LOG("this is debugpf request with qid = %lu, binary len = %lu bytes",
                qid64, req->debug_request_binary().size());
        if (D_INIT_SEARCH_EX(static_cast<uint32_t>(qid64 >> 32), static_cast<uint32_t>(qid64),
                req->debug_request_binary().c_str(), req->debug_request_binary().size()) != 0) {
            CFATAL_LOG("D_INIT_SEARCH_EX() failed");
            return -1;
        }
        D_BRIEF("/test", "hello feedas");
        const void *buf = NULL;
        unsigned int size = 0;
        if (D_PACK(buf, size) != 0) {
            CFATAL_LOG("D_PACK() FAILED");
            D_CLEANUP();
            return -1;
        }
        if (size > 0) {
            res->set_debug_response_binary(buf, size);
        }
        CWARNING_LOG("debugpf response packed: %lu bytes", res->debug_response_binary().size());
        D_CLEANUP();
        return 0;
    }

    int load_data() {
        const char* json_path = _json_file.c_str();
        // 从文件读取json返回内容
        FILE* fp = fopen(json_path, "r");
        if (NULL == fp) {
            CFATAL_LOG("open json file failed, path [%s]", json_path);
            return -1;
        }
    
        char buffer[PATH_MAX];
        _json_response.clear();
        while (fgets(buffer, PATH_MAX, fp) != NULL) {
            size_t len = strlen(buffer);
            if (len > 0 && buffer[len - 1] == '\n') {
                buffer[len - 1] = ' ';
            }
            _json_response.append(buffer);
        }
    
        fclose(fp);
        return 0;
    }

    virtual void RtaServerRpc(
            ::google::protobuf::RpcController* controller,
            const feed::rtaserver::RtaServerRequest* request,
            feed::rtaserver::RtaServerResponse* response,
            ::google::protobuf::Closure* done) {
        RpcServerContext *cntx = static_cast<RpcServerContext*>(controller);
        ImRequestHeader  im_req_hdr;
        ImResponseHeader im_res_hdr;
        if (!im_req_hdr.ParseFromString(cntx->GetRequestUserData())) {
            CFATAL_LOG("parse ImRequestHeader FAILED");
            return;
        }
        if (handle_debugpf(&im_req_hdr, &im_res_hdr) != 0) {
            CFATAL_LOG("handle debugpf FAILED");
            return;
        }

        if (load_data() < 0) {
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
}

namespace {
// there's no way to get ul_logstat_t* from comlog.
// leaving this untouched will disable ullog printing.
// debugpf needs this to init.
ul_logstat_t g_logstat;
void thread_initializer(int unused) {
    static_cast<void>(unused);
    if (D_INIT_THREAD() != 0) {
        CFATAL_LOG("D_INIT_THREAD() FAILED");
    }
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
    int ret = conf.load("./conf", "rtaserver_stub.conf");
    if (0 != ret)  {
        CFATAL_LOG("load conf failed");
        return ret;
    }
    // prepare debugpf
    if (D_CONF_LOAD("./conf", "debugpf.conf") != 0 || D_INIT_EX("rtaserver", 0, &g_logstat) != 0) {
        CFATAL_LOG("cannot init debugpf");
        return -1;
    }
    feed::FeedRtaServerService feed_rtaserver_service;
    try {
        feed_rtaserver_service.do_initialize(conf["response_dat"].to_cstr());
        ret = server.RegisterService(&feed_rtaserver_service);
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
    } catch (const comcfg::ConfigException& e) {
        CFATAL_LOG("parse conf failed");
        return -1;
    }
    CWARNING_LOG("server running");
    ret = server.WaitForStop();
    D_DESTROY();
    com_closelog(3000);
    return 0;
}
/* vim: set expandtab ts=4 sw=4 sts=4 tw=100: */
