/***************************************************************************
 * 
 * Copyright (c) 2019 Baidu.com, Inc. All Rights Reserved
 * 
 **************************************************************************/
 
 
 
/**
 * @file ../include/litekaiwu_process_module.h
 * @author work(xuxueyi@baidu.com)
 * @date 2019/10/16 15:35:27
 * @brief 
 *  
 **/




#ifndef  APP_ECOM_FEED_FEEDAS_LITEKAIWU_PROCESS_MODULE_H_
#define  APP_ECOM_FEED_FEEDAS_LITEKAIWU_PROCESS_MODULE_H_

#include "remix_pub.h"
#include "pbrpc_module_data.h"
#include "pbrpc_base_module.h"
#include "kaiwu4nad_service.pb.h"
#include "feedas_defines.h"
#include "dmp_service.pb.h"
#include "kaiwu_process_module.h"

namespace feed {
namespace feedas{

class LiteKaiwuProcessProcData : public im::remix::ModBaseProcData {
public:
    LiteKaiwuProcessProcData() {}
    ~LiteKaiwuProcessProcData() {}

    int initialize(const im::remix::RemixConfUnit* module_conf_unit);

private:

};

class LiteKaiwuProcessQueryCtx : public im::remix::PbrpcModQueryContext {
public:
    LiteKaiwuProcessQueryCtx() {}
    ~LiteKaiwuProcessQueryCtx() {}
    const std::string& get_lite_kaiwu_ip() const {
        return _lite_kaiwu_ip;
    }
    int init_context();
    int clear();

    //notice日志
    void record_notice_log(im::remix::QueryContext* q_ctx);
    // ubmonitor 监控
    void record_monitor_items(im::remix::QueryContext* qctx);

    //index日志
    void record_index_log(im::remix::QueryContext* q_ctx);
    std::string _lite_kaiwu_ip;
    bool _is_lite_kaiwu_valid;


    friend class LiteKaiwuProcessModule;
};

class LiteKaiwuProcessModule : public im::remix::PbrpcBaseModule {
public:
    explicit LiteKaiwuProcessModule(const std::string& identifier)
        : im::remix::PbrpcBaseModule(identifier) {}

    DECLEAR_MODULE_PROC_DATA(LiteKaiwuProcessProcData)
    DECLEAR_MODULE_QUERY_CONTEXT(LiteKaiwuProcessQueryCtx)

    // 模块已下线
    virtual im::remix::remix_ret_t prepare_request(im::remix::Environment *env, im::remix::QueryContext *q_ctx) {
        return im::remix::REMIX_GO_ON;
    }
    virtual im::remix::remix_ret_t handle_response(im::remix::Environment *env, im::remix::QueryContext *q_ctx) {
        return im::remix::REMIX_GO_ON;
    }
    virtual bool should_ignore(im::remix::Environment* env, im::remix::QueryContext* q_ctx) {
        return true;
    }

    int parse_response(im::remix::QueryContext* q_ctx, uap::proto::dmp::DMPResponse* response);

    DECLARE_RPC_SEND_REQUEST_METHOD(uap::proto::dmp::DMPService_Stub, search,
            uap::proto::dmp::DMPRequest, uap::proto::dmp::DMPResponse)
public:

};

}
}

#endif  //____/INCLUDE/LITEKAIWU_PROCESS_MODULE_H_

/* vim: set expandtab ts=4 sw=4 sts=4 tw=100: */
