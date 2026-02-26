#include "el_string.h"
#include "feedas_utils.h"
#include "feedas_thread_data.h"
#include "data_manager_module.h"
#include "feedas_ubmonitor.h"
#include "req_process_module.h"
#include "upin_process_module.h"
#include "data_prepare.h"
#include "feedas_gflags.h"
#include "feedas_debugpf_api.h"
#include "ul_sign.h"
#include "intent_xbox.pb.h"
#include "strategy_plugin_dict.pb.h"
#include "strategy_xbox.pb.h"
#include "xbox_freq_control.pb.h"
#include "xbox_async_next_req.pb.h"
#include "xbox_haokan_cuid_tag.pb.h"
#include "xbox_brand_freq_control.pb.h"
#include "user_tag_based_trade_eshow_ratio_dict.pb.h"
#include "strategy_plugin_manager.h"
#include <xbuiltin/DictV2.h>
#include "base/string_splitter.h"
#include "feedas_fengsui.h"
#include "bsl/var/GbkJsonDeserializer.h"
#include "usercenter_process_module.h"
#define MOD_NAME "UpinProcessModule"

namespace feed {
namespace feedas {

MODULE_REGISTER(UpinProcessModule);

static const size_t MAX_DT_DEVICEINFO_SIZE = 64;

//此处代码沿用predict,SESS_SEQBUF_SIZE=1024*8 < FEEDAS_LINE_SIZE*4 = 4096*4;
//此处谨慎修改长度值
static const int SESS_SEQBUF_SIZE = 1024 * 8;

static const uint32_t MAX_VIDEO_TIME = 180; 
static const uint32_t MIN_VIDEO_TIME = 7; 

using im::remix::remix_ret_t;
using im::remix::Environment;
using im::remix::QueryContext;

bool occasion_sort_by_start_time(const video_occasion_t& item1, const video_occasion_t& item2) {
    return item1.start_time < item2.start_time;
}

bool att_term_sort_by_rank_score(const attention_rank_item& item1, const attention_rank_item& item2) {
    return item1.rank_score > item2.rank_score;
}

void UpinProcessQueryCtx::record_notice_log(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);

    // 日志
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    bsl::string& notice_log = TD(q_ctx).notice_log_buffer;

    if (g_switches_on(write_index_log)) {
        record_index_log(q_ctx);
    }

    return;
}

void UpinProcessQueryCtx::record_index_log(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);

    INDEX_LOG(TD(q_ctx),g_index_name(upin_upin_user_dedup_set), _upin_user_dedup_set.size());
    INDEX_LOG(TD(q_ctx),g_index_name(upin_upin_ideaid_dedup_set), _upin_ideaid_dedup_set.size());
    INDEX_LOG(TD(q_ctx),g_index_name(upin_upin_planid_dedup_set), _upin_planid_dedup_set.size());

    INDEX_LOG(TD(q_ctx),g_index_name(upin_upin_trade2_dedup_set), _upin_trade2_dedup_set.size());

    INDEX_LOG(TD(q_ctx),g_index_name(upin_history_search_query), _history_search_query.size());

    INDEX_LOG(TD(q_ctx),g_index_name(upin_dt_interest_vector), wise_dt_attr_info.dt_interest_vector.size());
    INDEX_LOG(TD(q_ctx),g_index_name(upin_dt_intent_vector), wise_dt_attr_info.dt_intent_vector.size());
}

// 添加监控项
void UpinProcessQueryCtx::record_monitor_items(im::remix::QueryContext* qctx) {
    CHECK_NULL_VOID(qctx);

    // ubmonitor
    FEEDAS_ADD_MONITOR(ubmonitor::UPIN_USERID_DEDUP_NUM, _upin_user_dedup_set.size());
    FEEDAS_ADD_MONITOR(ubmonitor::UPIN_IDEAID_DEDUP_NUM, _upin_ideaid_dedup_set.size());
    FEEDAS_ADD_MONITOR(ubmonitor::UPIN_PLANID_DEDUP_NUM, _upin_planid_dedup_set.size());

    FEEDAS_ADD_MONITOR(ubmonitor::UPIN_PROCESS_TIME, _mod_query_time.usec_elapsed());

    int src_id = TD(qctx).aspreq_data.src_id[0];
    ubmonitor::add_monitor_item(wise_dt_attr_info.dt_interest_vector.size(), "%s.%s.HHTAGSsrcid.%d", 
            MOD_NAME, ubmonitor::DT_INTEREST, src_id);
    ubmonitor::add_monitor_item(wise_dt_attr_info.dt_intent_vector.size(), "%s.%s.HHTAGSsrcid.%d", 
            MOD_NAME, ubmonitor::DT_INTENT, src_id);
    ubmonitor::add_monitor_item(_upin_user_dedup_set.size(), "%s.%s.HHTAGSsrcid.%d", 
            MOD_NAME, ubmonitor::UPIN_USER_SET, src_id);
    ubmonitor::add_monitor_item(_upin_ideaid_dedup_set.size(), "%s.%s.HHTAGSsrcid.%d", 
            MOD_NAME, ubmonitor::UPIN_IDEA_SET, src_id);
    ubmonitor::add_monitor_item(_upin_planid_dedup_set.size(), "%s.%s.HHTAGSsrcid.%d", 
            MOD_NAME, ubmonitor::UPIN_PLAN_SET, src_id);

    return;
}
    
im::remix::remix_ret_t UpinProcessModule::prepare_request(
        im::remix::Environment* env,
        im::remix::QueryContext* q_ctx) {
    return im::remix::REMIX_GO_ON;
}

im::remix::remix_ret_t UpinProcessModule::handle_response(
        im::remix::Environment *env,
        im::remix::QueryContext *q_ctx) {
    return im::remix::REMIX_GO_ON;
}

im::remix::remix_ret_t UpinProcessModule::init_monitor_item() {
    CHECK_FUNC(ubmonitor::upin_process_register_monitor(), 
            im::remix::REMIX_ERROR,
            "failed to register monitor for upin_process");
    return im::remix::REMIX_GO_ON;
}

im::remix::remix_ret_t UpinProcessModule::register_dict() {
    return im::remix::REMIX_GO_ON;
}

int UpinProcessModule::expect_run_time() {
    uint32_t upin_expect_run_time = PD()->global_params_conf->upin_expect_run_time();
    CDEBUG_LOG("get upin expect_run_time: %u ms", upin_expect_run_time);
    if (upin_expect_run_time > 0) {
        CDEBUG_LOG("return upin expect_run_time[%u] by setting", upin_expect_run_time);
        return upin_expect_run_time;
    } else {
        CDEBUG_LOG("return upin expect_run_time by transport get_read_timeout");
        return RawBufferBaseModule::expect_run_time();
    }
}

im::remix::remix_ret_t UpinProcessModule::create_rpc_channel(
        im::remix::Environment *env,
        im::remix::QueryContext *q_ctx) {
    return im::remix::REMIX_GO_ON;
}

bool UpinProcessModule::should_ignore(im::remix::Environment* env,
        im::remix::QueryContext* q_ctx) {
    CDEBUG_LOG("upin module offline");
    return true;
}


} // namespace feedas
} // namespace feed
#undef MOD_NAME
