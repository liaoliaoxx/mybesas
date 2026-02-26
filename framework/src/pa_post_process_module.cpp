#include "remix_transport.h"
#include "feedas_thread_data.h"
#include "data_manager_module.h"
#include "req_process_module.h"
#include "pa_post_process_module.h"
#include "feedas_ubmonitor.h"
#include "feedas_gflags.h"
#include "feedas_defines.h"
#include "feedas_debugpf_api.h"
#include "pb_to_json.h"
#include "feedas_fengsui.h"
#include "feed_traffic.pb.h"

namespace feed {
namespace feedas {

#define MOD_NAME "PaPostProcessModule"

MODULE_REGISTER(PaPostProcessModule);

using im::remix::remix_ret_t;
using im::remix::REMIX_GO_ON;
using im::remix::REMIX_ERROR;
using im::remix::Environment;

void PaPostProcessQueryCtx::record_notice_log(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    ThreadData& td = TD(q_ctx);
    bsl::string& notice_log = td.notice_log_buffer;

    return;
}

// 添加监控项
void PaPostProcessQueryCtx::record_monitor_items(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    ThreadData& td = TD(q_ctx);
    FEEDAS_ADD_MONITOR(ubmonitor::PA_POST_PROCESS_TIME, _mod_query_time.usec_elapsed());
    
    return;
}

int PaPostProcessQueryCtx::clear() {
    im::remix::ModBaseQueryContext::clear();
    
    return 0;
}

remix_ret_t PaPostProcessModule::register_conf() {
    PaPostProcessProcData* proc_data = get_proc_data();
    
    CWARNING_LOG("succ register pa_post_process_module conf");

    return REMIX_GO_ON;
}

remix_ret_t PaPostProcessModule::register_dict() {
    return REMIX_GO_ON;
}

remix_ret_t PaPostProcessModule::init_monitor_item() {
    CHECK_FUNC(ubmonitor::pa_post_process_register_monitor(),
            im::remix::REMIX_ERROR,
            "failed to register monitor for pa_post_process");
    return REMIX_GO_ON;
}

remix_ret_t PaPostProcessModule::handle_data(Environment* env, im::remix::QueryContext* q_ctx) {
    if (!FLAGS_enable_pastore_refactor || !g_switches_on(enable_pastore_refactor)) {
        CDEBUG_LOG("enable_pa_post_process is false, skip pa_post_process_module");
        return im::remix::REMIX_GO_ON;
    }
    if (q_ctx == nullptr || env == nullptr) {
        CFATAL_LOG("q_ctx[%p] or env[%p] is null, alloc message or dynamic cast failed", q_ctx, env);
        return im::remix::REMIX_ERROR;
    }
    MriLatencyTracer mri_tracer(&PAPOST);
    PaPostProcessProcData* proc_data = get_proc_data();
    PaPostProcessQueryCtx* self_ctx = get_self_context(q_ctx);
    if (proc_data == nullptr || self_ctx == nullptr) {
        CFATAL_LOG("proc_data or self_ctx is NULL!");
        return REMIX_ERROR;
    }
    
    PaAdrestProcessQueryCtx* pa_adrest_ctx = dynamic_cast<PaAdrestProcessQueryCtx*>(
            GET_MODULE_CONTEXT(q_ctx, PaAdrestProcessModule));
    if (pa_adrest_ctx == nullptr) {
        CFATAL_LOG("pa_adrest_ctx is NULL!");
        return REMIX_ERROR;
    }
 
    ThreadData& td = TD(q_ctx);
    adv_list_t& advlist = td.original_advlist;

    // 最终统一过滤无效的闪投&门店&原生架构融合广告
    pa_adrest_ctx->compact_adv_list(advlist);
   
    for (adv_list_t::iterator it = advlist.begin(); it != advlist.end(); ++it) {
        advt_data_t& adv = *(*it);
        // monitor内部会判断是否为闪投原生融合广告
        pa_adrest_ctx->get_monitor().record_final_adv(adv);
    }

    CDEBUG_LOG("end pa_post_process_module handle data");

    return REMIX_GO_ON;
}

im::remix::remix_ret_t PaPostProcessModule::record_debugpf_info(
        im::remix::Environment* env, im::remix::QueryContext* q_ctx) {
    UNUSED(env);
    CHECK_WARNING_RETURN_REMIX(env && q_ctx);
    PaPostProcessQueryCtx* self_ctx = get_self_context(q_ctx);

    return im::remix::REMIX_GO_ON;
}

bool PaPostProcessModule::should_ignore(im::remix::Environment* env,
        im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN_REMIX(env && q_ctx);
    if (!FLAGS_enable_pastore_refactor || !g_switches_on(enable_pastore_refactor)) {
        CDEBUG_LOG("FLAGS_enable_pa_post_process is off, not enabled");
        return true;
    }

    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq = td.aspreq_data;
    
    PaPreProcessQueryCtx* pa_pre_ctx = dynamic_cast<PaPreProcessQueryCtx*>(
            GET_MODULE_CONTEXT(q_ctx, PaPreProcessModule));
    if (pa_pre_ctx == NULL) {
        CDEBUG_LOG("invalid pa_pre_ctx, skip");
        return true;
    }

    if (g_switches_on(tu_ignore_feedas_module)) {
        if (aspreq.bes_stra.ignore_feedas_module & TU_IGNORE_PA_POST_PROCESS) {
            CDEBUG_LOG("ignore_feedas_module is [%u], ignore pa_post_process_module",
                    aspreq.bes_stra.ignore_feedas_module);
            return true;
        }
    }

    if (aspreq.is_pa_req == false) {
        CDEBUG_LOG("src_id[%d] not request pa", aspreq.src_id[0]);
        return true;
    }
    
    if (!pa_pre_ctx->is_valid_pa_flow()
            && !pa_pre_ctx->is_valid_store_flow()) {
        CDEBUG_LOG("flow is not valid, skip");
        return true;
    }

    CDEBUG_LOG("ignore check false, src_id[%d] request pa", aspreq.src_id[0]);

    return false;
}

#undef MOD_NAME

} // namespace feedas
} // namespace feed
