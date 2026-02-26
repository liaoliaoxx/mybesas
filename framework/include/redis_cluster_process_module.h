/***************************************************************************
 * 
 * Copyright (c) 2021 Baidu.com, Inc. All Rights Reserved
 * 
 **************************************************************************/
 
 
 
/**
 * @file include/redis_cluster_process_module.h
 * @author songxiaoming(com@baidu.com)
 * @date 2021-01-30 10:47:52
 * @brief call redis cache cluster service
 *
 **/

#ifndef  APP_ECOM_FEED_FEEDAS_REDIS_CLUSTER_PROCESS_MODULE_H
#define  APP_ECOM_FEED_FEEDAS_REDIS_CLUSTER_PROCESS_MODULE_H

#include "remix_pub.h"
#include "filter_base_module.h"
#include "feedas_process_data.h"
#include "feedas_defines.h"
#include "feedas_thread_data.h"
#include "baidu/rpc/redis.h"
#include "cache_redis_client.h"
#include "redis_info.pb.h"
#include "feedas_ubmonitor.h"

namespace feed {
namespace feedas {
    
//===================RedisProcessProcData 区域================
class RedisClusterProcessProcData: public im::remix::ModBaseProcData {

public:
    virtual int initialize(const im::remix::RemixConfUnit *module_conf_unit);
    virtual int reload(const im::remix::RemixConfUnit *module_conf_unit);

// 数据成员定义区域
public:

};

//===================RedisProcessQueryContext 区域================
class RedisClusterProcessQueryCtx : public im::remix::ModBaseQueryContext {

public:
    virtual int init_context();
    virtual int prepare_context(bsl::mempool *mempool);
    virtual int clear();
    // 添加notice日志
    void record_notice_log(im::remix::QueryContext* q_ctx);
    // 添加监控项
    void record_monitor_items(im::remix::QueryContext* qctx);
    baidu::rpc::Controller _redis_cluster_controller;
    baidu::rpc::Controller _redis_get_cluster_controller; 
    baidu::rpc::RedisRequest _redis_request;
    baidu::rpc::RedisRequest _redis_get_request;
    baidu::rpc::RedisResponse _redis_response;
    baidu::rpc::RedisResponse _redis_get_response;
    bool _is_bes_pv_cache;
    std::string _time_of_day;
    int64_t _redis_cluster_elapse;
    int64_t _redis_get_cluster_elapse;
    std::string _pv_key;
    bool _bes_pv_cache_send_succ;
    bool _bes_pv_redis_get_send_succ;
    bool _bes_pv_redis_parse_succ;
};

//===================RedisProcess区域================
class RedisClusterProcessModule : public im::remix::UpstreamBaseModule {
public:
    RedisClusterProcessModule(const std::string& identifier): UpstreamBaseModule(identifier) {}

    DECLEAR_MODULE_PROC_DATA(RedisClusterProcessProcData)
    DECLEAR_MODULE_QUERY_CONTEXT(RedisClusterProcessQueryCtx)

    virtual im::remix::remix_ret_t register_conf() { return im::remix::REMIX_GO_ON; }
    virtual im::remix::remix_ret_t register_dict() { return im::remix::REMIX_GO_ON; }
    virtual im::remix::remix_ret_t init_monitor_item();
    virtual im::remix::remix_ret_t record_debugpf_info(
            im::remix::Environment* env, im::remix::QueryContext* q_ctx) { return im::remix::REMIX_GO_ON; }

    virtual im::remix::remix_ret_t prepare_request(im::remix::Environment* env, im::remix::QueryContext* q_ctx);
    virtual im::remix::remix_ret_t handle_response(im::remix::Environment* env, im::remix::QueryContext* q_ctx);
    im::remix::remix_ret_t handle_sync_response(im::remix::Environment* env, im::remix::QueryContext* q_ctx);

    virtual bool should_ignore(im::remix::Environment* env, im::remix::QueryContext* q_ctx);
    bool parse_bes_pv_response(im::remix::QueryContext* q_ctx,
        const std::string& redis_key, const baidu::rpc::RedisResponse& redis_response);
    bool cal_bes_pv_group(im::remix::QueryContext* q_ctx);
    virtual int expect_run_time();
// not use
public:
    virtual im::remix::remix_ret_t create_rpc_channel(im::remix::Environment *env, im::remix::QueryContext *q_ctx) {
        return im::remix::REMIX_GO_ON;
    }
    virtual im::remix::remix_ret_t send_request(im::remix::QueryContext *q_ctx) {
        return im::remix::REMIX_GO_ON;
    }
    virtual im::remix::remix_ret_t wait_response(im::remix::QueryContext *q_ctx) {
        return im::remix::REMIX_GO_ON;
    }
    virtual void close_rpc_channel(im::remix::QueryContext *q_ctx) {}
private:
// =============请勿定义数据成员==========

};

}
}

#endif  //APP_ECOM_FEED_FEEDAS_REDIS_CLUSTER_PROCESS_MODULE_H

/* vim: set expandtab ts=4 sw=4 sts=4 tw=100: */
