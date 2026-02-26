/***************************************************************************
 * 
 * Copyright (c) 2018 Baidu.com, Inc. All Rights Reserved
 * 
 **************************************************************************/
 
 
 
/**
 * @file include/redis_process_module.h
 * @author hewu(com@baidu.com)
 * @date 2018-11-15 11:47:52
 * @brief  interact with redis cache service
 *
 **/

#ifndef  APP_ECOM_FEED_FEEDAS_REDIS_PROCESS_MODULE_H
#define  APP_ECOM_FEED_FEEDAS_REDIS_PROCESS_MODULE_H

#include "remix_pub.h"
#include "filter_base_module.h"
#include "feedas_process_data.h"
#include "feedas_defines.h"
#include "feedas_thread_data.h"
#include "baidu/rpc/redis.h"
#include "cache_redis_client.h"
#include "redis_info.pb.h"
#include "feedas_ubmonitor.h"
#include "ums_process_module.h"

namespace feed {
namespace feedas {
    
//===================RedisProcessProcData 区域================
class RedisProcessProcData: public im::remix::ModBaseProcData {

public:
    virtual int initialize(const im::remix::RemixConfUnit *module_conf_unit);
    virtual int reload(const im::remix::RemixConfUnit *module_conf_unit);

// 数据成员定义区域
public:

};

//===================RedisProcessQueryContext 区域================
class RedisProcessQueryCtx : public im::remix::ModBaseQueryContext {
public:
    std::vector<bsl::string>& get_no_metainfo_id_vec() {
        return _no_metainfo_id_vec;
    }

public:
    virtual int init_context();
    virtual int prepare_context(bsl::mempool *mempool);
    virtual int clear();
    // 添加notice日志
    void record_notice_log(im::remix::QueryContext* q_ctx);
    // 添加监控项
    void record_monitor_items(im::remix::QueryContext* qctx);
    bool _is_ums_cache;
    bool _is_adv_cache;
    bool _is_qcache;
    bool _is_filter_cache;
    bool _is_detail_page_title_cache;
    bool _is_zhuida_cache;
    bool _is_metainfo_cache;
    bool _is_predictor_cache;
    // 记录没有metainfo的id
    std::vector<bsl::string> _no_metainfo_id_vec;
};

//===================RedisProcess区域================
class RedisProcessModule : public im::remix::FilterModule { 
public:
    RedisProcessModule(const std::string& identifier): FilterModule(identifier) {}

    DECLEAR_MODULE_PROC_DATA(RedisProcessProcData)
    DECLEAR_MODULE_QUERY_CONTEXT(RedisProcessQueryCtx)

    virtual im::remix::remix_ret_t handle_data(
            im::remix::Environment* env,
            im::remix::QueryContext *q_ctx);

    virtual im::remix::remix_ret_t register_conf();
    virtual im::remix::remix_ret_t register_dict();
    virtual im::remix::remix_ret_t init_monitor_item();
    bool should_ignore(im::remix::Environment* env,
            im::remix::QueryContext* q_ctx);
    int parse_adv_response(im::remix::QueryContext* q_ctx,
        const std::string& redis_key, baidu::rpc::RedisResponse* redis_response);
    int parse_cache_info(im::remix::QueryContext* q_ctx,
        const bsl::string& redis_key, baidu::rpc::RedisResponse* redis_response);
    int fill_predictor_cache_read_map(im::remix::QueryContext* q_ctx,
        redis::PredictorCacheRedisItem& predictor_cache_redis_item);
    int parse_predictor_cache_info(im::remix::QueryContext* q_ctx,
        const bsl::string& redis_key, const baidu::rpc::RedisResponse& redis_response);
    int parse_detail_page_title_redis_response(im::remix::QueryContext* q_ctx,
            baidu::rpc::RedisResponse* redis_response);
    int parse_zhuida_redis_response(im::remix::QueryContext* q_ctx,
            baidu::rpc::RedisResponse* redis_response);
    int parse_ums_redis_response(im::remix::QueryContext* q_ctx,
            baidu::rpc::RedisResponse* redis_response);
    int parse_ums_info(const std::vector<std::string> & ums_term_vec,
            vector<ums_common_item>& ums_common_item_list);
    int fetch_metainfo_with_upload_list(im::remix::QueryContext* q_ctx);
    int parse_feed_upload_list(im::remix::QueryContext* q_ctx);
    int parse_feed_upload_list_tmp(im::remix::QueryContext* q_ctx);
    int parse_news_show_clk(im::remix::QueryContext* q_ctx);
    int parse_async_news_show_clk(im::remix::QueryContext* q_ctx);

private:
// =============请勿定义数据成员==========

};

}
}

#endif  //APP_ECOM_FEED_FEEDAS_REDIS_PROCESS_MODULE_H

/* vim: set expandtab ts=4 sw=4 sts=4 tw=100: */
