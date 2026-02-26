/***************************************************************************
 * 
 * Copyright (c) 2018 Baidu.com, Inc. All Rights Reserved
 * 
 **************************************************************************/
 
 
 
/**
 * @file include/predictor_model.h
 * @author wuzeqi(com@baidu.com)
 * @date 2024/08/12 15:50:51
 * @brief 
 *  
 **/

#ifndef  BAIDU_NATIVE_ADS_FEEDAS_TOOLS_INCLUDE_ANTI_SERVICE_H
#define  BAIDU_NATIVE_ADS_FEEDAS_TOOLS_INCLUDE_ANTI_SERVICE_H

#include <string>
#include <vector>
#include "remix_pub.h"
#include "GSTransport.h"
#include "GSTransportManager.h"
#include "GSTransportUtil.h"
#include "GSTRpcChannel.h"
#include "GSTRpcController.h"
#include "hulu/pbrpc/pbrpc.h"
#include "bsl/pool.h"
#include "hulu/pbrpc/common.h"
#include "strategy_plugin_conf.yacl.h"
#include "ad_anti_service.pb.h"



namespace feed {
namespace feedas {

class adv_list_t;
class adv_data_t;
class AntiServiceClient{
public:
    AntiServiceClient() {};
    ~AntiServiceClient() {};

    //初始化相关的配置
    int init(im::remix::RemixComMempool* mempool);

    int finalize();

    //发送请求
    int send(im::remix::QueryContext* q_ctx, adv_list_t* advlist, const PluginParams* params);

    //接收返回结果
    int recv(im::remix::QueryContext* q_ctx, adv_list_t* advlist, const PluginParams* params);

    //构造请求
    int make_request(im::remix::QueryContext* q_ctx, adv_list_t* advlist, const PluginParams* params);

    //解析返回
    int parse_response(im::remix::QueryContext* q_ctx, adv_list_t* advlist, const PluginParams* params);

    //清理线程数据
    void clear();

    static int proc_init(const char*);
    static int proc_finalize();

private:

    //int set_ovlexp(im::remix::QueryContext* q_ctx);
    ad_anti_service::AdAntiRequestProto* _request;
    ad_anti_service::AdAntiResponseProto* _response;
    im::rpc::GSTRpcController* _controller;
    im::rpc::GSTRpcChannel* _channel;
    int _status;
    std::vector<int> adv_ids;
    static im::gst::GSTransportManager _gst_mgr;
};
} // namespace feedas
} // namespace feed
#endif
