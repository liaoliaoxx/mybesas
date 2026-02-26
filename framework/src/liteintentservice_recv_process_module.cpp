#include "liteintentservice_recv_process_module.h"

namespace feed {
namespace feedas {

MODULE_REGISTER(LiteIntentServiceRecvProcessModule);

//===================LiteIntentServiceRecvProcessProcData 区域================
int LiteIntentServiceRecvProcessProcData::initialize(const im::remix::RemixConfUnit *module_conf_unit) {
    return 0;
}

int LiteIntentServiceRecvProcessProcData::reload(const im::remix::RemixConfUnit *module_conf_unit) {
    return 0;
}

//===================LiteIntentServiceRecvProcessQueryContext 区域================
int LiteIntentServiceRecvProcessQueryCtx::init_context() {
    CDEBUG_LOG("lite intentservice recv process query ctx init context");
    clear();
    return 0;
}

int LiteIntentServiceRecvProcessQueryCtx::prepare_context(bsl::mempool *mempool) {
    return 0;
}

int LiteIntentServiceRecvProcessQueryCtx::clear() {
    ModBaseQueryContext::clear();
    CDEBUG_LOG("lite intentservice recv process query ctx clear");
    return 0;
}

void LiteIntentServiceRecvProcessQueryCtx::record_notice_log(im::remix::QueryContext* q_ctx) {
    return;
}

void LiteIntentServiceRecvProcessQueryCtx::record_monitor_items(im::remix::QueryContext* qctx) {
    return;
}

//===================LiteIntentServiceRecvProcess区域================
im::remix::remix_ret_t LiteIntentServiceRecvProcessModule::register_conf() {
    return im::remix::REMIX_GO_ON;
}

im::remix::remix_ret_t LiteIntentServiceRecvProcessModule::register_dict() {
    return im::remix::REMIX_GO_ON;
}

im::remix::remix_ret_t LiteIntentServiceRecvProcessModule::init_monitor_item() {
    return im::remix::REMIX_GO_ON;
}

bool LiteIntentServiceRecvProcessModule::should_ignore(im::remix::Environment* env,
        im::remix::QueryContext* q_ctx) {
    if (q_ctx == NULL) {
        return true;
    }
    if (g_switches_on(skip_lite_intent) && TD(q_ctx).adv_cache_type != 0) {
        if (!g_switches_on(besas_enable_main_sf)) {
            // 如果用sf框架，则不需要再在response process module中wait response，可全部托管给sf框架
            TD(q_ctx).skip_lite_intent = true;
        }
        CDEBUG_LOG("use cache results, ignore lite intent module");
        return true;
    }
    return false;
}

im::remix::remix_ret_t LiteIntentServiceRecvProcessModule::handle_data(
        im::remix::Environment *env, im::remix::QueryContext *q_ctx) {

    CHECK_FATAL_RETURN_REMIX(env != NULL && q_ctx != NULL);

    MriLatencyTracer mri_tracer(&LITE_INTENT_RECV);

    TD(q_ctx).lite_intent_service_client.async_recv_response(env, q_ctx);
    return im::remix::REMIX_GO_ON;
}

} // feedas
} // feed
