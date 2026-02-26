/***************************************************************************
 * 
 * Copyright (c) 2019 Baidu.com, Inc. All Rights Reserved
 * 
 **************************************************************************/
 
 
 
/**
 * @file litesearch_redis_process_module.h
 * @author work(com@baidu.com)
 * @date 2019/11/30 08:49:50
 * @brief 
 *  
 **/




#ifndef  __LITESEARCH_REDIS_PROCESS_MODULE_H_
#define  __LITESEARCH_REDIS_PROCESS_MODULE_H_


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

#include "remix_pub.h"
#include "feedas_process_data.h"
#include "feedas_defines.h"
#include "feedas_thread_data.h"
#include "baidu/rpc/redis.h"
#include "cache_redis_client.h"
#include "feedas_ubmonitor.h"


namespace feed {
namespace feedas {
   
class LiteSearchRedisProcessProcData: public im::remix::ModBaseProcData {

public:
    virtual int initialize(const im::remix::RemixConfUnit *module_conf_unit);
    virtual int reload(const im::remix::RemixConfUnit *module_conf_unit);

public:

};

class LiteSearchRedisProcessQueryCtx : public im::remix::ModBaseQueryContext {
public:

public:
    virtual int init_context();
    virtual int prepare_context(bsl::mempool *mempool);
    virtual int clear();
    void record_notice_log(im::remix::QueryContext* q_ctx);
    void record_monitor_items(im::remix::QueryContext* q_ctx);
    int _is_request_redis_status;
    int _res_advs_num;
    int _proxy_res_advs_num;
    std::string _tu_group;
    bool _is_bes_nores;
    std::unordered_set<uint64_t> _idea_map;
    bool _is_multi_level;
    std::vector<uint32_t> _level_res_num;
    bool _req_suuc;
};

class LiteSearchRedisProcessModule : public im::remix::FilterModule { 
public:
    LiteSearchRedisProcessModule(const std::string& identifier): FilterModule(identifier) {}

    DECLEAR_MODULE_PROC_DATA(LiteSearchRedisProcessProcData)
    DECLEAR_MODULE_QUERY_CONTEXT(LiteSearchRedisProcessQueryCtx)

    virtual im::remix::remix_ret_t handle_data(
            im::remix::Environment* env,
            im::remix::QueryContext *q_ctx);

    void post_process(im::remix::QueryContext *q_ctx);

    virtual im::remix::remix_ret_t init_monitor_item();
    bool should_ignore(im::remix::Environment* env,
            im::remix::QueryContext* q_ctx);
    int parse_adv_response(im::remix::QueryContext* q_ctx,
            const bsl::string& redis_key, baidu::rpc::RedisResponse* redis_response);
    int parse_multi_level_adv_response(im::remix::QueryContext* q_ctx,
        const std::vector<bsl::string>& redis_keys, baidu::rpc::RedisResponse* redis_response);
    uint32_t get_redis_ttl_by_src(im::remix::QueryContext *q_ctx);
    bool generate_redis_key(ThreadData &td);
    bool generate_mget_redis_key(ThreadData &td);
    bool generate_mget_redis_key_new(ThreadData &td);
    void parse_one_key(im::remix::QueryContext* q_ctx,
            const LiteSearchRedisCache& redis_advs,
            std::vector<HighQualityAdvItem> &advs_from_redis,
            std::vector<HighQualityAdvItem> &rta_advs_from_redis,
            bool is_bes_ceplayq_req);
    int parse_adv_response_package(im::remix::QueryContext* q_ctx);
    
    bool force_attribution_redis_async_call(ThreadData &td);
    
private:

};

}
}





#endif  //__LITESEARCH_REDIS_PROCESS_MODULE_H_

/* vim: set expandtab ts=4 sw=4 sts=4 tw=100: */
