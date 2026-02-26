
/***************************************************************************
 *
 * Copyright (c) 2019 Baidu.com, Inc. All Rights Reserved
 *
 **************************************************************************/
/**
 * @file ssnlogic_client_unionid.h
 * @author passport(dubaokai@baidu.com)
 * @date 2019-09-25 10:25:26
 * @brief
 *
 **/

#include <gflags/gflags.h>
#include "get_unionid_client.h"
#include <zlib.h>
#include "Configure.h"
#include <base/base64.h>
#include <rapidjson_1.0/writer.h>
#include <rapidjson_1.0/stringbuffer.h>
#include <rapidjson_1.0/document.h>
#include "query_env.h"

namespace feed {
namespace feedas {
// 请求用户侧unionid服务所需要的key
const std::string otp_key = "mCmhKKzVbJMVXZU4aXs7gaI4k6a5EvXsVofTzOxc";

int GetUnionIdClient::load_conf(const std::string& conf_path, const std::string& conf_name) {
    comcfg::Configure get_unionid_client_conf;
    int ret = get_unionid_client_conf.load(conf_path.c_str(), conf_name.c_str());
    if (ret != 0) {
        CFATAL_LOG("load get_unionid_client conf failed. path[%s] name[%s] ret[%d]",
                conf_path.c_str(), conf_name.c_str(), ret);
        return -1;
    }
    try {
        _unionid_connection_type = get_unionid_client_conf["connection_type"].to_cstr();
        CWARNING_LOG("load conf: _unionid_connection_type[%u]", _unionid_connection_type);

        _unionid_connection_timeout_ms = get_unionid_client_conf["unionid_connection_timeout_ms"].to_uint32();
        CWARNING_LOG("load conf: _connection_timeout_ms[%u]", _unionid_connection_timeout_ms);

        _unionid_timeout_ms = get_unionid_client_conf["unionid_timeout_ms"].to_uint32();
        CWARNING_LOG("load conf: _unionid_timeout_ms[%u]", _unionid_timeout_ms);

        _connection_max_retry = get_unionid_client_conf["connection_max_retry"].to_uint32();
        CWARNING_LOG("load conf: _connection_max_retry[%u]", _connection_max_retry);

        _unionid_server = get_unionid_client_conf["unionid_server"].to_cstr();
        CWARNING_LOG("load conf: _unionid_server[%s]", _unionid_server.c_str());

        _unionid_rpc_strategy = get_unionid_client_conf["unionid_rpc_strategy"].to_cstr();
        CWARNING_LOG("load conf: _unionid_rpc_strategy[%s]", _unionid_rpc_strategy.c_str());
        return 0;
    } catch (bsl::Exception& e) {
        CFATAL_LOG("catch exception when loading get_unionid_client_conf. msg[%s]", e.what());
        return -1;
    } catch (...) {
        CFATAL_LOG("catch unknown exception when loading get_unionid_client_conf.");
        return -1;
    }
    return -1;

}

int GetUnionIdClient::init() {
    
    baidu::rpc::ChannelOptions options;
    options.protocol = baidu::rpc::PROTOCOL_HTTP;
    options.connection_type = _unionid_connection_type;
    options.connect_timeout_ms = _unionid_connection_timeout_ms;
    options.timeout_ms = _unionid_timeout_ms;
    options.max_retry = _connection_max_retry;

    if (0 != _channel.Init(_unionid_server.c_str(), _unionid_rpc_strategy.c_str(), &options)) {
        CWARNING_LOG("GetUnionIdClient init failed, server_conf[%s], strategy[%s]", 
                _unionid_server.c_str(),
                _unionid_rpc_strategy.c_str());
        return -1;
    }
    return 0;
}

std::string GetUnionIdClient::gen_otp_token() {
    uint32_t cur_time = (uint32_t)time(NULL);
    // make otp
    char otp_tmp[64] = {'\0'};
    snprintf(otp_tmp, sizeof(otp_tmp), "%u&%s", 
            cur_time, otp_key.c_str());
    
    uLong otp_crc = crc32(0L, Z_NULL, 0);
    otp_crc = crc32(otp_crc, (unsigned const char*)otp_tmp, strlen(otp_tmp));
    // make token
    char raw_token[128] = {'\0'};
    snprintf(raw_token, sizeof(raw_token), "%d&%d&%u&%u", 1, 1, cur_time, otp_crc);
    const std::string input(raw_token);
    std::string base64_str;
    base::Base64Encode(input, &base64_str);
    CDEBUG_LOG("get otp token base64[%s]", base64_str.c_str());
    return base64_str;
}

int GetUnionIdClient::get_unionid(uint64_t qid, uint64_t userid, std::string& unionid) {
    try {
        // 样例 : http://127.0.0.1:8080/id?type=dxmid&action=encode&userid=9872653564789&apid=dev&token=AQABAHIse10AAAAAcAOZGQ
        bsl::string url("http://127.0.0.1:8080/id?type=dxmid&action=encode");
        url.appendf("&userid=%llu", userid);
        url.appendf("&apid=dev");
        url.appendf("&token=%s", gen_otp_token().c_str());
        CDEBUG_LOG("request dxm http url[%s]", url.c_str());
        
        baidu::rpc::Controller cntl;
        cntl.http_request().uri() = url.c_str();
        cntl.set_log_id(qid);
        {
            ::im::gst::QueryEnvCaptureGuard query_env;
            _channel.CallMethod(NULL, &cntl, NULL, NULL, NULL);
        }
        if (cntl.Failed()) {
            CWARNING_LOG("talk with unionid server failed! rpc ErrorCode[%d] msg[%s]", 
                    cntl.ErrorCode(), 
                    cntl.ErrorText().c_str());
            return -1;
        }
        if (cntl.ErrorCode() == baidu::rpc::EHTTP ||
                cntl.http_response().status_code() != baidu::rpc::HTTP_STATUS_OK) {
            CWARNING_LOG("talk with unionid server failed! rpc ErrorCode[%d] msg[%s]", 
                cntl.ErrorCode(),
                cntl.ErrorText().c_str());
            return -1;
        }
        
        CDEBUG_LOG("get response from unionid_server success");
        // parse json reponse
        rapidjson::Document doc;
        doc.Parse(cntl.response_attachment().to_string().c_str());
        CDEBUG_LOG("response is [%s]", cntl.response_attachment().to_string().c_str());
        if (doc.HasParseError()) {
            CWARNING_LOG("failed to parse json: %s", cntl.response_attachment().to_string().c_str());
            return -1;
        }

        if (doc.IsObject() && doc.HasMember("errno") && doc["errno"].IsInt()) {
            if (doc["errno"].GetInt() != 0) {
                CDEBUG_LOG("failed to parse json field[errno]");
                return -1;
            }
        }
        if (!doc.HasMember("encoding")) {
            CWARNING_LOG("failed to parse json field[encoding]");
            return -1;
        }
        const rapidjson::Value &sub_encod = doc["encoding"];
        if (!sub_encod.IsObject()) {
            CWARNING_LOG("failed to parse json field[encoding]");
            return -1;
        }
        if (!sub_encod.HasMember("unionid") || !sub_encod["unionid"].IsString()) {
            CWARNING_LOG("failed to parse json field[unionid]");
            return -1;
        }
        unionid = sub_encod["unionid"].GetString();
        CDEBUG_LOG("get union_id[%s] from server", unionid.c_str());
        
    } catch (const bsl::Exception &cre) {
        CWARNING_LOG("new bsl except msg:%s", cre.what());
        CWARNING_LOG("new bsl except stack:%s", cre.stack());
    } catch (const std::exception &cre) {
        CWARNING_LOG("new std except msg:%s", cre.what());
    } catch (...) {
        CWARNING_LOG("new other except");
    }
    
    return 0;
}

}
}
/* vim: set expandtab ts=4 sw=4 sts=4 tw=100: */
