#include "pat_module.h"
#include "pat_client.h"
#include "feedas_ubmonitor.h"
#include "feedas_fengsui.h"

namespace feed {
namespace feedas {
#define PARTITION_COUNT (64)
static bool check_shard_count(im::gst::GSTransportEndpoint* endpoint);

MODULE_REGISTER(PatProcessModule)

int PatProcessQueryCtx::init_context(){
    clear();
    return 0;
}

int PatProcessQueryCtx::clear(){
    im::remix::PbrpcModQueryContext::clear();
    if (FLAGS_besas_enable_main_sf) {
        PROTOBUF_CLEAR_PTR(im::feedpat::interface::FeedpatRequest, _pat_request);
        for (int i = 0; i < MAX_PAT_SHARD_NUM; ++i) {
            if (_pat_response[i]) {
                PROTOBUF_CLEAR_PTR(im::feedpat::interface::FeedpatResponse, _pat_response[i]);
            }
            if (_pat_cntl[i]) {
                delete _pat_cntl[i];
                _pat_cntl[i] = nullptr;
            }
        }
    }
    return 0;
}

// 添加监控项
void PatProcessQueryCtx::record_monitor_items(im::remix::QueryContext* q_ctx){
    CHECK_NULL_VOID(q_ctx);
    ThreadData& td = TD(q_ctx);
    PatClient* pat_client = td.pat_client;
    CHECK_NULL_VOID(pat_client);
    PatClientCtx* ctx = pat_client->get_self_context();
    CHECK_NULL_VOID(ctx);
    ctx->record_monitor_items(q_ctx, _mod_query_time);
}

// 打印notice日志
void PatProcessQueryCtx::record_notice_log(im::remix::QueryContext* q_ctx){
    CHECK_NULL_VOID(q_ctx);
    ThreadData& td = TD(q_ctx);
    PatClient* pat_client = td.pat_client;
    CHECK_NULL_VOID(pat_client);
    PatClientCtx* ctx = pat_client->get_self_context();
    CHECK_NULL_VOID(ctx);
    ctx->record_notice_log(q_ctx);
}

int PatProcessProcData::initialize(const im::remix::RemixConfUnit* module_conf_unit){
    return 0;
}

im::remix::remix_ret_t PatProcessModule::prepare_request(
            im::remix::Environment *env,
            im::remix::QueryContext *q_ctx){
    CHECK_FATAL_RETURN_REMIX(env != NULL);
    CHECK_FATAL_RETURN_REMIX(q_ctx != NULL);
    MriLatencyTracer mri_tracer(&PAT_REQ);
    ThreadData& td = TD(q_ctx);
    PatClient* pat_client = td.pat_client;
    CHECK_FATAL_RETURN_REMIX(pat_client != NULL);
    return pat_client->prepare_request(env, q_ctx, this->get_self_context(q_ctx),
            _request_message_name, _response_message_name);
}

im::remix::remix_ret_t PatProcessModule::handle_response(
            im::remix::Environment *env,
            im::remix::QueryContext *q_ctx) {
    CHECK_FATAL_RETURN_REMIX(env != NULL);
    CHECK_FATAL_RETURN_REMIX(q_ctx != NULL);
    MriLatencyTracer mri_tracer(&PAT_PARSE);
    ThreadData& td = TD(q_ctx);
    PatProcessQueryCtx* curr_ctx = dynamic_cast<PatProcessQueryCtx*>(this->get_self_context(q_ctx)); 
    CHECK_FATAL_RETURN_REMIX(curr_ctx != NULL);
    PatClient* pat_client = td.pat_client;
    CHECK_FATAL_RETURN_REMIX(pat_client != NULL);
    im::remix::remix_ret_t res = pat_client->handle_response(env, q_ctx, curr_ctx);
    return res;
}

im::remix::remix_ret_t PatProcessModule::create_rpc_channel(
        im::remix::Environment *env,
        im::remix::QueryContext *q_ctx){
    CHECK_FATAL_RETURN_REMIX(env != NULL);
    CHECK_FATAL_RETURN_REMIX(q_ctx != NULL);
    ThreadData& td = TD(q_ctx);
    PatClient* pat_client = td.pat_client;
    CHECK_FATAL_RETURN_REMIX(pat_client != NULL);
    return pat_client->create_rpc_channel(env, q_ctx, this->get_self_context(q_ctx), _service_name);
}

int PatProcessModule::expect_run_time() {
    return PatClient::expect_run_time(_service_name);
}

im::remix::remix_ret_t PatProcessModule::init_monitor_item() {
    return PatClient::init_monitor_item();
}
bool PatProcessModule::should_ignore(im::remix::Environment* env,
        im::remix::QueryContext* q_ctx){
    if (env == NULL || q_ctx == NULL) {
        return true;
    }
    ThreadData& td = TD(q_ctx);

    if (FLAGS_besas_trochi_framework && g_switches_on(trochi_framework) && td.trochi_index_conf) {
        if (td.trochi_index_conf->downstream_param().ignore_feedpat()) {
            CDEBUG_LOG("trochi[%u] skip feedpat", td.aspreq_data.bes_stra.trochi_index);
            return true;
        }
    }

    if (g_switches_on(enable_request_pat)) {
        PatClient* pat_client = td.pat_client;
        if (pat_client == NULL) {
            return true;
        }
        bool res = pat_client->should_ignore(env, q_ctx);
        if (!res) {
            CDEBUG_LOG("not ignore PatProcessModule");
        }
        return res;
    }
    return true;
}

int PatProcessModule::initialize_service(const im::remix::RemixConfUnit* module_conf_unit) {
    CHECK_FATAL_RETURN(module_conf_unit != nullptr);
    return im::remix::PbrpcBaseModule::initialize_service(module_conf_unit);
}

int PatProcessModule::enable_transport() {

    if (FLAGS_enable_feedpat_gst_checker) {

        auto *pat_transport = im::remix::RemixTransport::instance().get_transport(_service_name);
        CHECK_FATAL_RETURN(pat_transport != nullptr);

        CDEBUG_LOG("get transport[%s]", pat_transport->get_name().c_str());
        pat_transport->set_endpoint_validate_callback(check_shard_count);

    }

    return im::remix::PbrpcBaseModule::enable_transport();
}

static bool check_shard_count(im::gst::GSTransportEndpoint* endpoint) {
    char partition_count_value[PARTITION_COUNT] = { 0 };
    if (endpoint->get_instance_tag_value("shard_count",
                partition_count_value, sizeof(partition_count_value)) == false) {
        CWARNING_LOG("failed to get partition_count value from endpoint[%s]",
                endpoint->get_tag_string().c_str());
        return false;
    }
    int partition_count = atoi(partition_count_value);
    if (partition_count != endpoint->get_partition_count()) {
        return false;
    }

    return true;
}



}
}



/* vim: set expandtab ts=4 sw=4 sts=4 tw=100: */
