/***************************************************************************
 * 
 * Copyright (c) 2023 Baidu.com, Inc. All Rights Reserved
 * 
 **************************************************************************/
/**
 * @file nearline_process_module.h
 * @author zhiyicheng@baidu.com
 * @date 2023/11/09 10:56:50
 * @brief parse nearline cache
 *  
 **/
#ifndef  __NEARLINE_PROCESS_MODULE_H_
#define  __NEARLINE_PROCESS_MODULE_H_

#include "feedas_process_data.h"
#include "feedas_defines.h"
#include "feedas_thread_data.h"
#include "remix_pub.h"
#include "baidu/rpc/redis.h"
#include "cache_redis_client.h"
#include "feedas_ubmonitor.h"

namespace feed {
namespace feedas {
   
class NearLineProcessProcData: public im::remix::ModBaseProcData {

public:
    virtual int initialize(const im::remix::RemixConfUnit *module_conf_unit);
    virtual int reload(const im::remix::RemixConfUnit *module_conf_unit);

public:

};

class NearLineProcessQueryCtx : public im::remix::ModBaseQueryContext {
public:

public:
    virtual int init_context();
    virtual int prepare_context(bsl::mempool *mempool);
    virtual int clear();
    void record_notice_log(im::remix::QueryContext* q_ctx);
    void record_monitor_items(im::remix::QueryContext* q_ctx);
    int _is_nearline_flow;
    int _res_advs_num;
};

class NearLineProcessModule : public im::remix::FilterModule { 
public:
    NearLineProcessModule(const std::string& identifier): FilterModule(identifier) {}

    DECLEAR_MODULE_PROC_DATA(NearLineProcessProcData)
    DECLEAR_MODULE_QUERY_CONTEXT(NearLineProcessQueryCtx)

    virtual im::remix::remix_ret_t handle_data(
            im::remix::Environment* env,
            im::remix::QueryContext *q_ctx);

    virtual im::remix::remix_ret_t init_monitor_item();
    bool should_ignore(im::remix::Environment* env,
            im::remix::QueryContext* q_ctx);
    int parse_adv_response_package(im::remix::QueryContext* q_ctx);
    
private:

};

}
}

#endif  //__NEARLINE_PROCESS_MODULE_H_

