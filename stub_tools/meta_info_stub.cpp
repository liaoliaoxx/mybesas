/***********************************************************************
 * 
 * Copyright (c) 2019 Baidu.com, Inc. All Rights Reserved
 *
 ***********************************************************************/


/**
 * @file    meta_info_stub.cpp
 * @author  menjunyi(menjunyi@baidu.com)
 * @date    2019-06-20 11:00:00
 * @brief   meta_info stub client 
 *
 **/

#include <iostream>
#include <fstream>
#include <gflags/gflags.h>
#include <base/logging.h>
#include <base/comlog_sink.h>
#include "Configure.h"
#include "com_log.h"
#include <baidu/rpc/server.h>
#include <baidu/rpc/nshead_service.h>
#include "boost/algorithm/string.hpp"
#include <rapidjson_1.0/document.h>
#include <rapidjson_1.0/writer.h>
#include <rapidjson_1.0/stringbuffer.h>

comcfg::Configure g_conf;

int data_process(const baidu::rpc::NsheadMessage& request,
        baidu::rpc::NsheadMessage* response) {
    if (response == NULL) {
        CWARNING_LOG("reponse is null");
        return -1;
    }

    // 逐行读取数据
    bsl::string file_path = g_conf["response_dat"].to_cstr();
    std::ifstream file_in(file_path.c_str());
    if (!file_in.is_open()) {
        CWARNING_LOG("Fail to open data file[%s]", file_path.c_str());
        return -1;
    }
    // 整行文本
    std::string line;
    // 整行按分隔符切分后结果
    std::vector<std::string> elements;
    getline(file_in, line);
    if (line.empty()) {
        response->body.append("{}");
    } else {
        response->body.append(line.c_str());
    }
    return 0;
}

class StubMetainfo : public baidu::rpc::NsheadService {
public:
    void ProcessNsheadRequest(const baidu::rpc::Server&,
            baidu::rpc::Controller* cntl,
            const baidu::rpc::NsheadMessage& request,
            baidu::rpc::NsheadMessage* response, 
            baidu::rpc::NsheadClosure* done) {
        baidu::rpc::ClosureGuard done_guard(done);
        if (cntl->Failed()) {
            cntl->CloseConnection("Close connection due to previous error");
            return;
        }
        data_process(request, response);
    }
};

// 基于brpc的metainfo client,将文件中数据写入metainfo-server
int main() {
    //get port
    com_loadlog("./conf", "log.conf");
    int ret = g_conf.load("./conf", "meta_info_stub.conf");
    if (0 != ret)  {
        CFATAL_LOG("load conf failed");
        return ret;
    }
    int32_t port  = g_conf["server_port"].to_int32();

    baidu::rpc::Server server;
    baidu::rpc::ServerOptions options;
    options.nshead_service = new StubMetainfo;
    options.idle_timeout_sec = 100;
    options.max_concurrency = 0;
    // Start the server.
    if (server.Start(port, &options) != 0) {
        CWARNING_LOG("start MetainfoServer fail");
        return -1;
    }
    CDEBUG_LOG("start MetainfoServer success");
    // Wait until Ctrl-C is pressed, then Stop() and Join() the server.
    server.RunUntilAskedToQuit();
    return 0;
}
