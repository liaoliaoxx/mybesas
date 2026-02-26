/***********************************************************************
 * 
 * Copyright (c) 2018 Baidu.com, Inc. All Rights Reserved
 *
 ***********************************************************************/


/**
 * @file    new_predictor_stub.cpp
 * @author  bianfeifei(bianfeifei@baidu.com)
 * @date    2020.3.13
 * @brief   stub for new predictor
 *
 *
 **/

#include <iostream>
#include <fstream>
#include <string>
#include <baidu/rpc/server.h>

#include "bsl/string.h"
#include "stub_json_getter.h"
#include "Configure.h"
#include "com_log.h"
#include "google/protobuf/message.h"
#include "json_to_pb.h"
#include "predictor_api.pb.h"
#include "predictor_interface.pb.h"

using ::feed::predictor::api::ApiService;
using ::feed::predictor::api::RequestInnerData;
using ::feed::predictor::api::ResponseData;

namespace feed {
    
class ApiServiceImpl : public ApiService {
public:
    ApiServiceImpl() { };
    virtual ~ApiServiceImpl() { };

    int do_initialize(const char* content_file) {
        if (content_file == NULL) {
            return -1;
        }
        _content_file = std::string(content_file);
        return 0;
    }

    int load_data(std::map<std::string, std::string>& content_map) {
        std::ifstream file(_content_file.c_str());
        std::string line;
        while (getline(file, line, '\n')) {
            if (line.empty()) {
                continue;
            }

            std::string::size_type pos = 0;
            if ((pos = line.find('\t', pos)) == std::string::npos) {
                continue;
            }
                
            std::string cmd(line.substr(0, pos));
            std::string json(line.substr(pos + 1));
            content_map.insert(std::pair<std::string, std::string>(cmd, json));
        }
    
        return 0;
    }
    virtual void inference(::google::protobuf::RpcController* controller,
            const RequestInnerData* request,
            ResponseData* response,
            ::google::protobuf::Closure* done) {
        
        CWARNING_LOG("recv reqeust search_id[%llu], request=%s", request->search_id(), request->DebugString().c_str());
        std::map<std::string, std::string> content_map;
        load_data(content_map);
        if (content_map.end() == content_map.find(request->cmd())) {
            CWARNING_LOG("no content for cmd [%s].", request->cmd().c_str());
        } else {
            std::string error;
            std::string json(content_map.at(request->cmd()));
            CWARNING_LOG("content=[%s].", json.c_str());
            if (!JsonToProtoMessage(json, response, &error)) {
                CWARNING_LOG("json to protobuf failed, json is [%s], error [%s]",
                        json.c_str(), error.c_str());
                return;
            }

            jgt::JsonGet parser;
            int ret;
            bsl::var::IVar& response_json = parser.setjson(json.c_str(), ret);
            if (!response_json["results"].is_null() && response_json["results"].is_array()) {
                bsl::var::IVar& results = response_json["results"];
                size_t res_result_size = response->results_size();
                for (size_t result_idx = 0; result_idx < results.size() && result_idx < res_result_size; ++result_idx) {
                    bsl::var::IVar& result_item = results[result_idx];
                    feed::predictor::api::ResInstance* res_instance = response->mutable_results(result_idx);
                    if (!result_item["instance_results"].is_null() && result_item["instance_results"].is_array()) {
                        bsl::var::IVar& instances = result_item["instance_results"];
                        size_t res_instance_result_size = res_instance->instance_results_size();
                        for (size_t instance_idx = 0; instance_idx < instances.size() && 
                                instance_idx < res_instance_result_size; ++instance_idx) {
                            bsl::var::IVar& instance_item = instances[instance_idx];
                            feed::predictor::api::ResQuality* quality_item = res_instance->mutable_instance_results(instance_idx);
                            if (!instance_item["reserved"].is_null() && instance_item["reserved"].is_string()) {
                                std::string reserved_str = instance_item["reserved"].c_str();
                                feed::predictor::api::UserEmbeddingData user_embedding_data;
                                if (JsonToProtoMessage(reserved_str, &user_embedding_data, &error)) {
                                    std::string serialize_data;
                                    if (user_embedding_data.SerializeToString(&serialize_data)) {
                                        //instance_item["reserved"] = serialize_data.c_str();
                                        quality_item->set_reserved(serialize_data.c_str());
                                        CWARNING_LOG("serialize success");
                                    } else  {
                                        CWARNING_LOG("serialize failed");
                                    } 
                                } else {
                                    CWARNING_LOG("json to protobuf failed, json is [%s], error [%s]",
                                        reserved_str.c_str(), error.c_str());
                                }
                                 
                            } else {
                                CWARNING_LOG("has no reserved");
                            }
                            CWARNING_LOG("content=[%s].", json.c_str());
                        }
                    }
                }
            }
            CWARNING_LOG("recv response search_id[%llu], response=%s", request->search_id(), response->DebugString().c_str());
        }

        if (done) {
            done->Run();
        }
    }

private:
    std::string _content_file;
};

}

int main() {
    com_loadlog("./conf", "log.conf");

    comcfg::Configure conf;
    int ret = conf.load("./conf", "new_predictor.conf");
    if (0 != ret)  {
        CFATAL_LOG("load conf failed.");
        return ret;
    }
    
    feed::ApiServiceImpl api_service_impl;
    api_service_impl.do_initialize(conf["content_file"].to_cstr());

    baidu::rpc::Server server;
    if (0 != server.AddService(&api_service_impl, 
                baidu::rpc::SERVER_DOESNT_OWN_SERVICE)) {
        CFATAL_LOG("add service failed.");
        return -1;
    }

    baidu::rpc::ServerOptions options;
    if (server.Start(conf["port"].to_int32(), &options) != 0) {
        CFATAL_LOG("start server failed.");
        return -1;
    }

    server.RunUntilAskedToQuit();
    return 0;
}

/* vim: set expandtab ts=4 sw=4 sts=4 tw=100: */
