/***********************************************************************
 * 
 * Copyright (c) 2024 Baidu.com, Inc. All Rights Reserved
 *
 ***********************************************************************/
/**
 * @file    eyeserver_stub.cpp
 * @author  yingubei(yingubei@baidu.com)
 * @date    2024年04月15日
 * @brief   eyeserver stub
 **/

#include <iostream>
#include <fstream>
#include <string>
#include "bsl/string.h"
#include "Configure.h"
#include "com_log.h"
#include "google/protobuf/message.h"
#include "json_to_pb.h"
#include <baidu/rpc/server.h>
#include <baidu/rpc/policy/itp.h>
#include "eyeserver.pb.h"
#include "debugpf.h"

namespace stub {
namespace eyeserver {
    
class EyeServerService : public bes::eyeserver::EyeserverCacheService {
public:
    EyeServerService() {}
    virtual ~EyeServerService() {}

    int do_initialize(const char* json_path_set, const char* json_path_get) {
        _json_file_set = bsl::string(json_path_set);
        _json_file_get = bsl::string(json_path_get);
        CWARNING_LOG("eyeserver Initialize path[%s]", _json_file_set.c_str());
        return 0;
    }

    int load_data(const char* json_path) {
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

    virtual void set(
            google::protobuf::RpcController* cntl_base,
            const bes::eyeserver::EyeServerRequest* request,
            bes::eyeserver::EyeServerResponse* response,
            google::protobuf::Closure* done) {
        CWARNING_LOG("eyeserver set start.");
        CWARNING_LOG("eyeserver request[%s]", request->ShortDebugString().c_str()); 

        const char* json_path = _json_file_set.c_str();
        if (load_data(json_path) < 0) {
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
            CWARNING_LOG("eyeserver response[%s]", response->ShortDebugString().c_str());
        } catch (std::exception& ex) {
            CFATAL_LOG("build pb response from json exception: %s", ex.what());
            return;
        } catch (...) {
            CFATAL_LOG("build pb reponse from json unknown error");
            return;
        }

        if (done) {
            done->Run();
        }
    }

    virtual void get(
            google::protobuf::RpcController* cntl_base,
            const bes::eyeserver::EyeServerRequest* request,
            bes::eyeserver::EyeServerResponse* response,
            google::protobuf::Closure* done) {
        CWARNING_LOG("eyeserver get start.");
        CWARNING_LOG("eyeserver request[%s]", request->ShortDebugString().c_str()); 
        
        const char* json_path = _json_file_get.c_str();
        if (load_data(json_path) < 0) {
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
            CWARNING_LOG("eyeserver response[%s]", response->ShortDebugString().c_str());
        } catch (std::exception& ex) {
            CFATAL_LOG("build pb response from json exception: %s", ex.what());
            return;
        } catch (...) {
            CFATAL_LOG("build pb reponse from json unknown error");
            return;
        }

        if (done) {
            done->Run();
        }
    }

private:
    bsl::string _json_response;
    bsl::string _json_file_set;
    bsl::string _json_file_get;
};

}
}

int main() {
    com_loadlog("./conf", "log.conf");
    comcfg::Configure conf;
    int ret = conf.load("./conf", "eyeserver_stub.conf");
    if (0 != ret)  {
        CFATAL_LOG("load conf failed");
        return ret;
    }

    baidu::rpc::Server server;

    stub::eyeserver::EyeServerService eyeserver_service;
    eyeserver_service.do_initialize(conf["response_dat_set"].to_cstr(), conf["response_dat_get"].to_cstr());

    if (server.AddService(&eyeserver_service, 
                          baidu::rpc::SERVER_DOESNT_OWN_SERVICE) != 0) {
        CFATAL_LOG("Fail to add service");
        return -1;
    }

    int32_t port = conf["server_port"].to_int32();
    baidu::rpc::ServerOptions options;
    if (server.Start(port, &options) != 0) {
        CFATAL_LOG("Fail to start EchoServer");
        return -1;
    }

    server.RunUntilAskedToQuit();
    return 0;
}

/* vim: set expandtab ts=4 sw=4 sts=4 tw=100: */
