#ifndef BAIDU_NATIVE_ADS_FEEDAS_FRAMEWORK_INCLUDE_LITEINTENTSERVICE_RECV_PROCESS_MODULE_H
#define BAIDU_NATIVE_ADS_FEEDAS_FRAMEWORK_INCLUDE_LITEINTENTSERVICE_RECV_PROCESS_MODULE_H

#include "data_manager_module.h"
#include "feedas_process_data.h"
#include "feedas_defines.h"
#include "filter_base_module.h"
#include "feedas_thread_data.h"
#include "remix_pub.h"

namespace feed {
namespace feedas {
    
//===================LiteIntentServiceRecvProcessProcData 区域================
class LiteIntentServiceRecvProcessProcData: public im::remix::ModBaseProcData {

public:
    virtual int initialize(const im::remix::RemixConfUnit *module_conf_unit);
    virtual int reload(const im::remix::RemixConfUnit *module_conf_unit);

// 数据成员定义区域
public:

};

//===================LiteIntentServiceRecvProcessQueryCtx 区域================
class LiteIntentServiceRecvProcessQueryCtx : public im::remix::ModBaseQueryContext {
public:

public:
    virtual int init_context();
    virtual int prepare_context(bsl::mempool *mempool);
    virtual int clear();
    // 添加notice日志
    void record_notice_log(im::remix::QueryContext* q_ctx);
    // 添加监控项
    void record_monitor_items(im::remix::QueryContext* qctx);
};

//===================LiteIntentServiceRecvProcessModule区域================
class LiteIntentServiceRecvProcessModule : public im::remix::FilterModule { 
public:
    LiteIntentServiceRecvProcessModule(const std::string& identifier): FilterModule(identifier) {}

    DECLEAR_MODULE_PROC_DATA(LiteIntentServiceRecvProcessProcData)
    DECLEAR_MODULE_QUERY_CONTEXT(LiteIntentServiceRecvProcessQueryCtx)

    virtual im::remix::remix_ret_t handle_data(
            im::remix::Environment* env, im::remix::QueryContext* q_ctx);

    virtual im::remix::remix_ret_t register_conf();
    virtual im::remix::remix_ret_t register_dict();
    virtual im::remix::remix_ret_t init_monitor_item();
    bool should_ignore(im::remix::Environment* env, im::remix::QueryContext* q_ctx);

private:
// =============请勿定义数据成员==========

};

} // feedas
} // feed

#endif // BAIDU_NATIVE_ADS_FEEDAS_FRAMEWORK_INCLUDE_LITEINTENTSERVICE_RECV_PROCESS_MODULE_H
