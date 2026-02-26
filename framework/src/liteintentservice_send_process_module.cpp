#include "liteintentservice_send_process_module.h"

namespace feed {
namespace feedas {

MODULE_REGISTER(LiteIntentServiceSendProcessModule);

//===================LiteIntentServiceSendProcessProcData 区域================
int LiteIntentServiceSendProcessProcData::initialize(const im::remix::RemixConfUnit *module_conf_unit) {
    return 0;
}

int LiteIntentServiceSendProcessProcData::reload(const im::remix::RemixConfUnit *module_conf_unit) {
    return 0;
}

//===================LiteIntentServiceSendProcessQueryCtx 区域================
int LiteIntentServiceSendProcessQueryCtx::init_context() {
    CDEBUG_LOG("lite intentservice send query ctx init context");

    clear();
    return 0;
}

int LiteIntentServiceSendProcessQueryCtx::prepare_context(bsl::mempool *mempool) {
    return 0;
}

int LiteIntentServiceSendProcessQueryCtx::clear() {
    ModBaseQueryContext::clear();
    if (FLAGS_besas_enable_main_sf) {
        PROTOBUF_CLEAR_PTR(im::goldengate::intent::IntentAllRequest, _liteintentservice_request);
        PROTOBUF_CLEAR_PTR(im::goldengate::intent::IntentAllResponse, _liteintentservice_response);
    } else {
        _liteintentservice_response = nullptr;
        _liteintentservice_request = nullptr;
    }
    if (_liteintentservice_cntl) {
        delete _liteintentservice_cntl;
        _liteintentservice_cntl = nullptr;
    }
    CDEBUG_LOG("lite intentservice send process query ctx clear");
    return 0;
}

void LiteIntentServiceSendProcessQueryCtx::record_notice_log(im::remix::QueryContext* q_ctx) {
    return;
}

void LiteIntentServiceSendProcessQueryCtx::record_monitor_items(im::remix::QueryContext* qctx) {
    return;
}

//===================LiteIntentServiceSendProcess区域================
im::remix::remix_ret_t LiteIntentServiceSendProcessModule::register_conf() {
    return im::remix::REMIX_GO_ON;
}

im::remix::remix_ret_t LiteIntentServiceSendProcessModule::register_dict() {
    return im::remix::REMIX_GO_ON;
}

im::remix::remix_ret_t LiteIntentServiceSendProcessModule::init_monitor_item() {
    return im::remix::REMIX_GO_ON;
}

bool LiteIntentServiceSendProcessModule::should_ignore(im::remix::Environment* env,
        im::remix::QueryContext* q_ctx) {
    return false;
}

im::remix::remix_ret_t LiteIntentServiceSendProcessModule::handle_data(
        im::remix::Environment* env, im::remix::QueryContext* q_ctx) {
    CHECK_FATAL_RETURN_REMIX(env != NULL && q_ctx != NULL);

    MriLatencyTracer mri_tracer(&LITE_INTENT_SEND);

    ThreadData& td = TD(q_ctx);
    td.lite_intent_service_client.async_send_request(env, q_ctx);
    return im::remix::REMIX_GO_ON;
}

} // namespace feedas
} // namespace feed
