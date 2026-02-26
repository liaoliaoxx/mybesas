/***************************************************************************
 * 
 * Copyright (c) 2016 Baidu.com, Inc. All Rights Reserved
 * 
 **************************************************************************/
 
 
 
/**
 * @file include/data_manager_module.h
 * @author fangyanwu(com@baidu.com)
 * @date 2016/11/29 13:10:10
 * @brief 
 *  
 **/

#ifndef  APP_ECOM_FEED_FEEDAS_DATA_MANAGER_MODULE_H
#define  APP_ECOM_FEED_FEEDAS_DATA_MANAGER_MODULE_H

#include <query_env.h>
#include <mempool.h>
#include "remix_pub.h"
#include "filter_base_module.h"
#include "feedas_process_data.h"
#include "feedas_defines.h"
#include "feedas_thread_data.h"
#include "mri/trace.h"
#include "feedas_carrier.h"

namespace feed {
namespace feedas {

//===================DataManagerProcData 区域================
class DataManagerProcData : public im::remix::ModBaseProcData {

public:

    virtual int initialize(const im::remix::RemixConfUnit *module_conf_unit);
    virtual int reload(const im::remix::RemixConfUnit *module_conf_unit);


// 数据成员定义区域
public:
};

//===================DataManagerQueryContext 区域================
class DataManagerQueryCtx : public im::remix::ModBaseQueryContext {
public:
    virtual int init_context();
    virtual int prepare_context(bsl::mempool *mempool);

    virtual int clear();

    ThreadData _thread_data;
    QueryContextMsg sf_main_stage_msg;
    std::vector<QueryContextMsg*> sf_main_stage_msg_vec; 
};

//===================DataManager区域================
class DataManagerModule : public im::remix::FilterModule { 
public:
    DataManagerModule(const std::string& identifier): FilterModule(identifier) {}

    DECLEAR_MODULE_PROC_DATA(DataManagerProcData)
    DECLEAR_MODULE_QUERY_CONTEXT(DataManagerQueryCtx)

    im::remix::remix_ret_t handle_data(im::remix::Environment* env, im::remix::QueryContext* q_ctx) {
        if (FLAGS_enable_cputime_trace) {
            ThreadData& td = TD(q_ctx);
            td.main_search_thread_cputime = thread_cputime_us();
            CDEBUG_LOG("feedas enable_cputime_trace[%ld]", td.main_search_thread_cputime);
        }
        return im::remix::REMIX_GO_ON;
    }

    virtual im::remix::remix_ret_t register_conf();
    virtual im::remix::remix_ret_t register_dict();



private:
// =============请勿定义数据成员==========

};


}
}


#endif  //APP_ECOM_FEED_FEEDAS_DATA_MANAGER_MODULE_H

/* vim: set expandtab ts=4 sw=4 sts=4 tw=100: */
