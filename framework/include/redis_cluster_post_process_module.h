#pragma once
#include "remix_pub.h"
#include "filter_base_module.h"

#include "feedas_process_data.h"
#include "feedas_defines.h"
#include "feedas_gflags.h"

#include "data_manager_module.h"

namespace feed {
namespace feedas {

class RedisClusterPostProcessProcData : public im::remix::ModBaseProcData {
public:
    virtual int initialize(const im::remix::RemixConfUnit* module_conf_unit) {
        CTRACE_LOG("redis_cluster_post_process proc data initialize");
        return 0;
    }
}; // class RedisClusterPostProcessProcData

class RedisClusterPostProcessQueryCtx : public im::remix::ModBaseQueryContext {
public:
    virtual int init_context() {
        CDEBUG_LOG("redis_cluster_post_process query ctx init context succ");
        clear();
        return 0;
    }

    virtual int clear();
    
    void record_notice_log(im::remix::QueryContext* q_ctx);

    void record_monitor_items(im::remix::QueryContext* qctx);

}; // class RedisClusterPostProcessQueryCtx

class RedisClusterPostProcessModule : public im::remix::FilterModule {
public:
    RedisClusterPostProcessModule(const std::string& identifier): im::remix::FilterModule(identifier) {}

    DECLEAR_MODULE_PROC_DATA(RedisClusterPostProcessProcData)
    DECLEAR_MODULE_QUERY_CONTEXT(RedisClusterPostProcessQueryCtx)

    virtual im::remix::remix_ret_t register_conf();
    virtual im::remix::remix_ret_t register_dict();
    im::remix::remix_ret_t handle_data(
            im::remix::Environment* env,
            im::remix::QueryContext* q_ctx);
    virtual im::remix::remix_ret_t init_monitor_item();
    virtual im::remix::remix_ret_t record_debugpf_info(
            im::remix::Environment* env, im::remix::QueryContext* q_ctx);
    
    virtual bool should_ignore(
        im::remix::Environment* env,
        im::remix::QueryContext* q_ctx);
}; 

} // namespace feedas
} // namespace feed
