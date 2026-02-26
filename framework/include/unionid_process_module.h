/***************************************************************************
 * 
 * Copyright (c) 2019 Baidu.com, Inc. All Rights Reserved
 * 
 **************************************************************************/
 
/**
 * @file unionid_process_module.h
 * @author wangyangrui(com@baidu.com)
 * @date 2020/10/327 08:49:50
 * @brief 
 *  
 **/
#ifndef  __UNIONID_PROCESS_MODULE_H_
#define  __UNIONID_PROCESS_MODULE_H_

#include "remix_pub.h"
#include "feedas_process_data.h"
#include "feedas_defines.h"
#include "feedas_thread_data.h"
#include "baidu/rpc/redis.h"
#include "cache_redis_client.h"
#include "feedas_ubmonitor.h"

namespace feed {
namespace feedas {
   
class UnionidProcessProcData: public im::remix::ModBaseProcData {

public:
    virtual int initialize(const im::remix::RemixConfUnit *module_conf_unit);
    virtual int reload(const im::remix::RemixConfUnit *module_conf_unit);

};

//===================RedisProcessQueryContext ò================
class UnionidProcessQueryCtx : public im::remix::ModBaseQueryContext {

public:
    virtual int init_context();
    virtual int prepare_context(bsl::mempool *mempool);
    virtual int clear();
    void record_notice_log(im::remix::QueryContext* q_ctx);
    void record_monitor_items(im::remix::QueryContext* q_ctx);
    bool is_need_request;
    bool request_success;
    uint32_t _feed_rta_req_user_size;

    uint32_t get_feed_rta_req_user_size() {
        return _feed_rta_req_user_size;
    }
};

class UnionidProcessModule : public im::remix::FilterModule { 
public:
    UnionidProcessModule(const std::string& identifier): FilterModule(identifier) {}

    DECLEAR_MODULE_PROC_DATA(UnionidProcessProcData)
    DECLEAR_MODULE_QUERY_CONTEXT(UnionidProcessQueryCtx)

    virtual im::remix::remix_ret_t handle_data(
            im::remix::Environment* env,
            im::remix::QueryContext *q_ctx);

    void post_process(im::remix::QueryContext *q_ctx);

    virtual im::remix::remix_ret_t init_monitor_item();
    bool should_ignore(im::remix::Environment* env,
            im::remix::QueryContext* q_ctx);
private:
    
};

}
}





#endif  //__LITESEARCH_REDIS_PROCESS_MODULE_H_

/* vim: set expandtab ts=4 sw=4 sts=4 tw=100: */
