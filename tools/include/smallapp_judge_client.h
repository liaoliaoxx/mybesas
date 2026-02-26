/***************************************************************************
 * 
 * Copyright (c) 2020 Baidu.com, Inc. All Rights Reserved
 * 
 **************************************************************************/
 
 
 
/**
 * @file include/smallapp_judge.h
 * @author zhangshijing01@baidu.com
 * @date 2020/05/26 17:00:00
 * @brief 
 *  
 **/

#ifndef  BAIDU_NATIVE_ADS_FEEDAS_TOOLS_INCLUDE_SMALLAPP_JUDGE_CLIENT_H
#define  BAIDU_NATIVE_ADS_FEEDAS_TOOLS_INCLUDE_SMALLAPP_JUDGE_CLIENT_H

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
#include "sp_common/common.pb.h"
#include "sp_ssproxy/ssproxy.pb.h"

namespace feed {
namespace feedas {

class adv_list_t;
class advt_data_t;

class SmallappJudgeClient {

public:
    
    SmallappJudgeClient() {}
    ~SmallappJudgeClient() {}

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
    sp::pkg::ssproxy::SsproxyMetaRequest* _request;
    sp::pkg::ssproxy::SsproxyMetaResponse* _response;
    im::rpc::GSTRpcController* _controller;
    im::rpc::GSTRpcChannel* _channel;
    int _status;
    static im::gst::GSTransportManager _gst_mgr;
};

}
}

#endif  //BAIDU_NATIVE_ADS_FEEDAS_TOOLS_INCLUDE_SMALLAPP_JUDGE_CLIENT_H

/* vim: set expandtab ts=4 sw=4 sts=4 tw=100: */
