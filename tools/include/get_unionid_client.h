/***************************************************************************
 *
 * Copyright (c) 2019 Baidu.com, Inc. All Rights Reserved
 *
 **************************************************************************/
/**
 * @file ssnlogic_client_unionid.h
 * @author wangyangruis@baidu.com
 * @date 2020-10-28 10:25:26
 * @brief
 *
 **/

#ifndef BAIDU_NATIVE_ADS_FEEDAS_TOOLS_INCLUDE_GET_UNIONID_CLIENT_H
#define BAIDU_NATIVE_ADS_FEEDAS_TOOLS_INCLUDE_GET_UNIONID_CLIENT_H

#include <baidu/rpc/channel.h>
#include <string>
namespace feed {
namespace feedas {

class GetUnionIdClient {
public:
    static GetUnionIdClient* getInstance() {
        static GetUnionIdClient theSingleton;
        return &theSingleton;
    }
    int load_conf(const std::string& conf_path, const std::string& conf_name);
    int init();
    int get_unionid(uint64_t qid, uint64_t userids, std::string& unionid);
private:
    std::string gen_otp_token();
    
private:
    GetUnionIdClient() {
        _unionid_connection_timeout_ms = 0;
        _unionid_timeout_ms = 0;
        _connection_max_retry = 0;
    }
    ~GetUnionIdClient() {}
    baidu::rpc::Channel _channel;
    std::string _unionid_connection_type;
    std::string _unionid_server;
    std::string _unionid_rpc_strategy;
    uint32_t _unionid_connection_timeout_ms;
    uint32_t _unionid_timeout_ms;
    uint32_t _connection_max_retry;
};

}
}
#endif  //BAIDU_PASSPORT_SSNLOGIC_CLIENT_UNIONID_H

/* vim: set expandtab ts=4 sw=4 sts=4 tw=100 */