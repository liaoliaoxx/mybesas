/***************************************************************************
 * 
 * Copyright (c) 2019 Baidu.com, Inc. All Rights Reserved
 * 
 **************************************************************************/
 
 
 
/**
 * @file include/customer_center.h
 * @author menjunyi(com@baidu.com)
 * @date 2019/07/17 18:00:00
 * @brief 
 *  
 **/

#ifndef  BAIDU_NATIVE_ADS_FEEDAS_TOOLS_INCLUDE_CUSTOMER_CENTER_CLIENT_H
#define  BAIDU_NATIVE_ADS_FEEDAS_TOOLS_INCLUDE_CUSTOMER_CENTER_CLIENT_H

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
#include "customercenter_interface.pb.h"
#include "strategy_plugin_conf.yacl.h"

namespace feed {
namespace feedas {

class adv_list_t;
class advt_data_t;

class CustomerCenterClient {

public:
    
    CustomerCenterClient() {}
    ~CustomerCenterClient() {}

    //初始化CustomerCenter相关的配置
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
    int set_ovlexp(im::remix::QueryContext* q_ctx);

    feed::customercenter::CustomerCenterRequest* _request;
    feed::customercenter::CustomerCenterResponse* _response;
    im::rpc::GSTRpcController* _controller;
    im::rpc::GSTRpcChannel* _channel;
    int _status;
    static im::gst::GSTransportManager _gst_mgr;
};

}
}

#endif  //BAIDU_NATIVE_ADS_FEEDAS_TOOLS_INCLUDE_CUSTOMER_CENTER_CLIENT_H

/* vim: set expandtab ts=4 sw=4 sts=4 tw=100: */
