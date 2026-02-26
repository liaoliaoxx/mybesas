#pragma once
#include "filter_base_module.h"
#include "feedas_defines.h"
#include "data_manager_module.h"

namespace feed {
namespace feedas {

class PdsUserqRecvProcData : public im::remix::ModBaseProcData {
public:
    virtual int initialize(const im::remix::RemixConfUnit* module_conf_unit) {
        CTRACE_LOG("PdsUserq process prod data initialized");
        return 0;
    }
    virtual int reload(const im::remix::RemixConfUnit *module_conf_unit) {
        return 0;
    }

private:
}; // class PdsUserqRecvProcData

class PdsUserqRecvQueryCtx : public im::remix::ModBaseQueryContext {
public:
    virtual int init_context() {
        CTRACE_LOG("pdsuserq process query ctx init context");

        clear();
        return 0;
    }

    virtual int clear() {
        im::remix::ModBaseQueryContext::clear();
        _pdsuserq_tm = 0;
        return 0;
    }
    
    void record_notice_log(im::remix::QueryContext* q_ctx);
    // Ìí¼Ó¼à¿ØÏî
    void record_monitor_items(im::remix::QueryContext* qctx);

    uint64_t _pdsuserq_tm;
};

class PdsUserqRecvModule : public im::remix::FilterModule {
public:
    PdsUserqRecvModule(const std::string& identifier): FilterModule(identifier) {}

    DECLEAR_MODULE_PROC_DATA(PdsUserqRecvProcData)
    DECLEAR_MODULE_QUERY_CONTEXT(PdsUserqRecvQueryCtx)

    virtual im::remix::remix_ret_t handle_data(
            im::remix::Environment* env,
            im::remix::QueryContext *q_ctx);

    virtual im::remix::remix_ret_t register_conf();
    virtual im::remix::remix_ret_t register_dict();
    virtual im::remix::remix_ret_t init_monitor_item();
    bool should_ignore(im::remix::Environment* env,
            im::remix::QueryContext* q_ctx);

private:

}; // class PdsUserqRecvModule


} // namespace feedas
} // namespace feed

