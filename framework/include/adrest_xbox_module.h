// Copyright (C) 2018 Baidu.com, Inc. All rights reserved

#ifndef APP_ECOM_FEED_FEEDAS_INCLUDE_ADREST_XBOX_MODULE_H
#define APP_ECOM_FEED_FEEDAS_INCLUDE_ADREST_XBOX_MODULE_H
#include "remix_pub.h"
#include "filter_base_module.h"
#include "feedas_adv_data.h"
#include "feedas_gflags.h"
#include "xbox_parallel_request_manager.h"
#include "adrest_process_module.h"
#include "data_prepare.h"

namespace feed {
namespace feedas {

// const uint32_t Q_FACTOR = 1000000;

class ProgramNewParllelRequest : public XboxParallelRequest {
    public:
        ProgramNewParllelRequest() :
            _key_size(0),
            _adv_list(NULL),
            _q_ctx(NULL) {}
        ~ProgramNewParllelRequest() {}
        int fill_request(xbox::XboxHandle* handler);
        int parse_response(xbox::XboxHandle* handler);
        int set_data(im::remix::QueryContext* ctx);
    private:
        int _key_size;
        adv_list_t* _adv_list;
        im::remix::QueryContext* _q_ctx;
};

class FeedAdrestXboxProcData : public im::remix::ModBaseProcData{
public:
    virtual int initialize(const im::remix::RemixConfUnit *module_conf_unit) {
        CTRACE_LOG("feed adrest xbox get profile data initialize");
        return 0;
    }
private:
    friend class FeedAdrestXboxModule;
};

class FeedAdrestXboxQueryCtx : public im::remix::ModBaseQueryContext {
public:
    FeedAdrestXboxQueryCtx() {}
    ~FeedAdrestXboxQueryCtx() {}

    void record_notice_log(im::remix::QueryContext* q_ctx);
    void record_monitor_items(im::remix::QueryContext* q_ctx);
    
    int init_context() {
        CTRACE_LOG("feed adrest xbox query ctx init context");
        clear();
        return 0;
    }
    
    int clear() {
        CTRACE_LOG("feed adrest xbox get profile query ctx clear");
        im::remix::ModBaseQueryContext::clear();
        return 0;
    }
private:
    friend class FeedAdrestXboxModule;

};

class FeedAdrestXboxModule : public im::remix::FilterModule {
public:
    FeedAdrestXboxModule(const std::string& identifier) : FilterModule(identifier) {}
    
    DECLEAR_MODULE_PROC_DATA(FeedAdrestXboxProcData);
    DECLEAR_MODULE_QUERY_CONTEXT(FeedAdrestXboxQueryCtx);
    
    virtual im::remix::remix_ret_t register_conf();
    virtual im::remix::remix_ret_t register_dict();
    im::remix::remix_ret_t handle_data(
        im::remix::Environment* env,
        im::remix::QueryContext* q_ctx);
    virtual im::remix::remix_ret_t init_monitor_item();
        
    virtual bool should_ignore(
        im::remix::Environment* env,
        im::remix::QueryContext* q_ctx);
    
    int program_new_xbox(im::remix::QueryContext* q_ctx,
            XboxParallelRequestManager& xbox_man, ProgramNewParllelRequest& xbox_request);
};


}
}
#endif  // INCLUDE/FEEDADREST_PROFILE_MODULE_H

/* vim: set ts=4 sw=4 sts=4 tw=100 */
