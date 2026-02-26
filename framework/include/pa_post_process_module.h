#pragma once

#include <openssl/evp.h>
#include "remix_pub.h"
#include "upstream_base_module.h"
#include "data_manager_module.h"
#include "feedas_process_data.h"
#include "pa_pre_process_module.h"
#include "pa_adrest_process_module.h"
#include "feedas_defines.h"
#include "feedas_gflags.h"

namespace feed {
namespace feedas {

class PaPostProcessProcData : public im::remix::ModBaseProcData {
public:
    virtual int initialize(const im::remix::RemixConfUnit* module_conf_unit) {
        CTRACE_LOG("pa_post_process proc data initialize");
        return 0;
    }
}; // class PaPostProcessProcData

class PaPostProcessQueryCtx : public im::remix::ModBaseQueryContext {
public:
    virtual int init_context() {
        if (FLAGS_enable_pastore_refactor) {
            clear();
        }

        CDEBUG_LOG("pa_post_process query ctx init context succ");
        return 0;
    }

    virtual int clear();
    
    void record_notice_log(im::remix::QueryContext* q_ctx);
    // Ìí¼Ó¼à¿ØÏî
    void record_monitor_items(im::remix::QueryContext* qctx);

}; // class PaPostProcessQueryCtx

class PaPostProcessModule : public im::remix::FilterModule {
public:
    PaPostProcessModule(const std::string& identifier): im::remix::FilterModule(identifier) {}

    DECLEAR_MODULE_PROC_DATA(PaPostProcessProcData)
    DECLEAR_MODULE_QUERY_CONTEXT(PaPostProcessQueryCtx)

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
