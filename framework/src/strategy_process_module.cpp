#include "strategy_process_module.h"
#include "data_manager_module.h"
#include "feedas_defines.h"
#include "feedas_ubmonitor.h"
#include "feedas_debugpf_api.h"
#include "feedas_gflags.h"
#include "feedas_thread_data.h"
#include "data_prepare.h"
#include "timeout_truncate.h"
#include "rtaserver_bid_client.h"
#include "smart_flow_util.h"
#define MOD_NAME "StrategyProcessModule"

namespace feed {
namespace feedas {
MODULE_REGISTER(StrategyProcessModule)

using im::remix::RemixConfUnit;
using im::remix::remix_ret_t;
using im::remix::Environment;
using im::remix::QueryContext;

remix_ret_t StrategyProcessModule::init_monitor_item() {
    CHECK_FUNC(ubmonitor::strategy_process_register_monitor(), 
            im::remix::REMIX_ERROR,
            "failed to regieter monitor for strategy_process");

    return im::remix::REMIX_GO_ON;
}

// 添加notice日志
void StrategyProcessQueryCtx::record_notice_log(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    bsl::string& notice_log = td.notice_log_buffer;

    if (g_switches_on(positionq_notice_print)) {
        notice_log.appendf("posq=%s ", td.positionq_list_str.c_str());
    }
    if (g_switches_on(positionq_ue_notice_print)) {
        notice_log.appendf("posq_ue=%s ", td.positionq_ue_list_str.c_str());
    }
    if (g_switches_on(positionq_eshow_notice_print)) {
        notice_log.appendf("posq_es=%s ", td.positionq_eshow_list_str.c_str());
    }

    notice_log.appendf("sa=(%d) ", stra_adv_size);

    if (g_switches_on(enable_boost_adv_num_notice_exp)) {
        notice_log.appendf("boost=(%u|%u|%u|%u) ", td.boost_adv_operation_num, td.boost_adv_normal_num,
        td.boost_adv_operation_add_delta_cpm_num, td.boost_adv_normal_add_delta_cpm_num);
    }

    if (g_switches_on(enable_truncate_advlist)) {
        notice_log.appendf("adv_trunc=(%d) ", TD(q_ctx).timeout_truncate_adv_num);
    }

    if (g_switches_on(inheritance_notice_exp)) {
        notice_log.appendf("inh_b=(%u|%u) ", td.inheritor_to_be_bound_num, td.inheritor_bound_num);
        notice_log.appendf("inh_d=(%u|%u|%u|%u|%u) ",
                td.inheritor_orphan_adv_num, td.inheritor_parent_filtered_adv_num,
                td.inheritor_parent_preempted_adv_num, td.inheritor_adv_dedup_num, td.being_inherited_adv_dedup_num);
    }

    if (g_switches_on(enable_rta_idea_bid)) {
        notice_log.appendf("bid_ip=%s ", td.rtaserver_bid_client.rtaserver_ip());
        notice_log.appendf("bid_status=%d ", td.rtaserver_bid_client.bid_status());
    }

    if (FLAGS_new_nl_platform) {
        notice_log.appendf("nl_advs=%d ", TD(q_ctx).nl_write_2_redis_count);
    }
    notice_log.appendf("stra=%s ", TD(q_ctx).stra_adv_stat.c_str());
    return;
}

// 添加监控项
void StrategyProcessQueryCtx::record_monitor_items(im::remix::QueryContext* qctx) {
    CHECK_NULL_VOID(qctx);
    FEEDAS_ADD_MONITOR(ubmonitor::STRATEGY_PROCESS_TIME, _mod_query_time.usec_elapsed());

    int src_id = TD(qctx).aspreq_data.src_id[0];
    
    if (1092 != src_id) {
        CDEBUG_LOG("src_id[%d] not 1092, only use all_adv_filter_monitor", src_id);
    } else {
        for (int i = 0; i < BS_ADV_COUNT; ++i) {
            // authentic adv filter monitor
            ubmonitor::add_monitor_item(TD(qctx).adv_filter_monitor[i][ORI_NUM], 
                    "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d", MOD_NAME, ubmonitor::ORI_KEY, src_id, i);
            ubmonitor::add_monitor_item(TD(qctx).adv_filter_monitor[i][DISLIKE_FLT_NUM], 
                    "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d", MOD_NAME, ubmonitor::DISLIKE_FLT_KEY, src_id, i);
            ubmonitor::add_monitor_item(TD(qctx).adv_filter_monitor[i][SHOW_WINFO_FLT_NUM], 
                    "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d", MOD_NAME, ubmonitor::SHOW_WINFO_FLT_KEY, src_id, i);
            ubmonitor::add_monitor_item(TD(qctx).adv_filter_monitor[i][UPIN_WINFO_FLT_NUM], 
                    "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d", MOD_NAME, ubmonitor::UPIN_WINFO_FLT_KEY, src_id, i);
            ubmonitor::add_monitor_item(TD(qctx).adv_filter_monitor[i][SHOW_USER_FLT_NUM], 
                    "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d", MOD_NAME, ubmonitor::SHOW_USER_FLT_KEY, src_id, i);
            ubmonitor::add_monitor_item(TD(qctx).adv_filter_monitor[i][UPIN_USER_FLT_NUM], 
                    "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d", MOD_NAME, ubmonitor::UPIN_USER_FLT_KEY, src_id, i);
            ubmonitor::add_monitor_item(TD(qctx).adv_filter_monitor[i][SHOW_IDEA_FLT_NUM], 
                    "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d", MOD_NAME, ubmonitor::SHOW_IDEA_FLT_KEY, src_id, i);
            ubmonitor::add_monitor_item(TD(qctx).adv_filter_monitor[i][UPIN_IDEA_FLT_NUM], 
                    "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d", MOD_NAME, ubmonitor::UPIN_IDEA_FLT_KEY, src_id, i);
            ubmonitor::add_monitor_item(TD(qctx).adv_filter_monitor[i][XBOX_IDEA_FLT_NUM], 
                    "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d", MOD_NAME, ubmonitor::XBOX_IDEA_FLT_KEY, src_id, i);
            ubmonitor::add_monitor_item(TD(qctx).adv_filter_monitor[i][XBOX_BRAND_FLT_NUM], 
                    "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d", MOD_NAME, ubmonitor::XBOX_BRAND_FLT_KEY, src_id, i);
            ubmonitor::add_monitor_item(TD(qctx).adv_filter_monitor[i][UPIN_PLAN_FLT_NUM], 
                    "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d", MOD_NAME, ubmonitor::UPIN_PLAN_FLT_KEY, src_id, i);
            ubmonitor::add_monitor_item(TD(qctx).adv_filter_monitor[i][BS_TRUNCATE_NUM], 
                    "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d", MOD_NAME, ubmonitor::BS_TRUNCATE_KEY, src_id, i);
            ubmonitor::add_monitor_item(TD(qctx).adv_filter_monitor[i][TRADE2_BL_FLT_NUM], 
                    "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d", MOD_NAME, ubmonitor::TRADE2_BL_FLT_KEY, src_id, i);
            ubmonitor::add_monitor_item(TD(qctx).adv_filter_monitor[i][USER_BL_FLT_NUM], 
                    "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d", MOD_NAME, ubmonitor::USER_BL_FLT_KEY, src_id, i);
            ubmonitor::add_monitor_item(TD(qctx).adv_filter_monitor[i][PLAN_BL_FLT_NUM], 
                    "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d", MOD_NAME, ubmonitor::PLAN_BL_FLT_KEY, src_id, i);
            ubmonitor::add_monitor_item(TD(qctx).adv_filter_monitor[i][IDEA_BL_FLT_NUM], 
                    "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d", MOD_NAME, ubmonitor::IDEA_BL_FLT_KEY, src_id, i);
            ubmonitor::add_monitor_item(TD(qctx).adv_filter_monitor[i][WINFO_BL_FLT_NUM], 
                    "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d", MOD_NAME, ubmonitor::WINFO_BL_FLT_KEY, src_id, i);
            ubmonitor::add_monitor_item(TD(qctx).adv_filter_monitor[i][SRC_URL_MINBID_FLT_NUM], 
                    "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d", MOD_NAME, ubmonitor::URL_MINBID_FLT_KEY, src_id, i);
            ubmonitor::add_monitor_item(TD(qctx).adv_filter_monitor[i][MINBID_FLT_NUM], 
                    "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d", MOD_NAME, ubmonitor::MINBID_FLT_KEY, src_id, i);
            ubmonitor::add_monitor_item(TD(qctx).adv_filter_monitor[i][CTR_FLT_NUM], 
                    "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d", MOD_NAME, ubmonitor::CTR_FLT_KEY, src_id, i);
            ubmonitor::add_monitor_item(TD(qctx).adv_filter_monitor[i][CPM_FLT_NUM], 
                    "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d",  MOD_NAME,  ubmonitor::CPM_FLT_KEY, src_id, i);
            ubmonitor::add_monitor_item(TD(qctx).adv_filter_monitor[i][USER_DEDUP_NUM], 
                    "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d",  MOD_NAME,  ubmonitor::USER_DEDUP_KEY, src_id, i);
            ubmonitor::add_monitor_item(TD(qctx).adv_filter_monitor[i][UNIT_DEDUP_NUM], 
                    "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d",  MOD_NAME,  ubmonitor::UNIT_DEDUP_KEY, src_id, i);
            ubmonitor::add_monitor_item(TD(qctx).adv_filter_monitor[i][PLAN_DEDUP_NUM], 
                    "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d",  MOD_NAME,  ubmonitor::PLAN_DEDUP_KEY, src_id, i);
            ubmonitor::add_monitor_item(TD(qctx).adv_filter_monitor[i][AS_TRUNCATE_NUM], 
                    "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d",  MOD_NAME,  ubmonitor::AS_TRUNCATE_KEY, src_id, i);
            ubmonitor::add_monitor_item(TD(qctx).adv_filter_monitor[i][ADV_REAMIN_NUM], 
                    "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d",  MOD_NAME,  ubmonitor::ADV_REAMIN_KEY, src_id, i);
            ubmonitor::add_monitor_item(TD(qctx).adv_filter_monitor[i][CONSTANT_SPEED_FLT_NUM], 
                    "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d",  MOD_NAME,  ubmonitor::CONSTANT_SPEED_FLT_KEY, src_id, i);
            ubmonitor::add_monitor_item(TD(qctx).adv_filter_monitor[i][OVER_CHARGE_FLT_NUM], 
                    "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d",  MOD_NAME,  ubmonitor::OVER_CHARGE_FLT_KEY, src_id, i);
            ubmonitor::add_monitor_item(TD(qctx).adv_filter_monitor[i][SUBJECT_DEDUP_NUM], 
                    "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d",  MOD_NAME,  ubmonitor::SUBJECT_DEDUP_KEY, src_id, i);
            ubmonitor::add_monitor_item(TD(qctx).adv_filter_monitor[i][BRAND_DEDUP_NUM], 
                    "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d",  MOD_NAME,  ubmonitor::BRAND_DEDUP_KEY, src_id, i);
            ubmonitor::add_monitor_item(TD(qctx).adv_filter_monitor[i][TITLE_DEDUP_NUM], 
                    "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d",  MOD_NAME,  ubmonitor::TITLE_DEDUP_KEY, src_id, i);
            ubmonitor::add_monitor_item(TD(qctx).adv_filter_monitor[i][UPIN_SUBJECT_FLT_NUM], 
                    "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d",  MOD_NAME,  ubmonitor::UPIN_SUBJECT_FLT_KEY, src_id, i);
            ubmonitor::add_monitor_item(TD(qctx).adv_filter_monitor[i][UPIN_BRAND_FLT_NUM], 
                    "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d",  MOD_NAME,  ubmonitor::UPIN_BRAND_FLT_KEY, src_id, i);
            ubmonitor::add_monitor_item(TD(qctx).adv_filter_monitor[i][ROIQ_THRD_FLT_NUM], 
                    "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d",  MOD_NAME,  ubmonitor::ROIQ_THRD_FLT_KEY, src_id, i);
            ubmonitor::add_monitor_item(TD(qctx).adv_filter_monitor[i][TOTAL_IDEA_LIMIT_FLT_NUM], 
                    "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d",  MOD_NAME,  ubmonitor::TOTAL_IDEA_LIMIT_FLT_KEY, src_id, i);
            ubmonitor::add_monitor_item(TD(qctx).adv_filter_monitor[i][MATCHTYPE_IDEA_LIMIT_FLT_NUM], 
                    "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d",  MOD_NAME,  ubmonitor::MATCHTYPE_IDEA_LIMIT_FLT_KEY, src_id, i);
            ubmonitor::add_monitor_item(TD(qctx).adv_filter_monitor[i][DYNAMIC_VCG_FLT_NUM], 
                    "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d",  MOD_NAME,  ubmonitor::DYNAMIC_VCG_FLT_KEY, src_id, i);
            ubmonitor::add_monitor_item(TD(qctx).adv_filter_monitor[i][BRAND_FREQ_CPM_FLT_NUM], 
                    "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d",  MOD_NAME,  ubmonitor::BRAND_FREQ_CPM_FLT_KEY, src_id, i);
		    ubmonitor::add_monitor_item(TD(qctx).adv_filter_monitor[i][PROCESS_MT_3_TO_1_FLT_NUM], 
                    "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d",  MOD_NAME,  ubmonitor::PROCESS_MT_3_TO_1_FLT_KEY, src_id, i);
            ubmonitor::add_monitor_item(TD(qctx).adv_filter_monitor[i][OC_BT_FLT_NUM],
                    "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d",  MOD_NAME,  ubmonitor::OC_BT_FLT_KEY, src_id, i);
            ubmonitor::add_monitor_item(TD(qctx).adv_filter_monitor[i][BUDGET_PACING_FLT_NUM],
                    "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d",  MOD_NAME,  ubmonitor::BUDGET_PACING_FLT_KEY, src_id, i);
            ubmonitor::add_monitor_item(TD(qctx).adv_filter_monitor[i][OC_VC_FLT_NUM],
                    "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d",  MOD_NAME,  ubmonitor::OC_VC_FLT_KEY, src_id, i);
            ubmonitor::add_monitor_item(TD(qctx).adv_filter_monitor[i][DISLIKE_TRADE2_FLT_NUM], 
                    "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d", MOD_NAME, ubmonitor::DISLIKE_TRADE2_FLT_KEY, src_id, i);
            ubmonitor::add_monitor_item(TD(qctx).adv_filter_monitor[i][DISLIKE_HIGH_LEVEL_TRADE2_FLT_NUM], 
                    "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d", MOD_NAME, ubmonitor::DISLIKE_HIGH_LEVEL_TRADE2_FLT_KEY, src_id, i);
            ubmonitor::add_monitor_item(TD(qctx).adv_filter_monitor[i][RICHQ_FLT_NUM], 
                    "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d", MOD_NAME, ubmonitor::RICHQ_FLT_KEY, src_id, i);
            ubmonitor::add_monitor_item(TD(qctx).adv_filter_monitor[i][RICHQ_IDEAID_FLT_NUM], 
                    "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d", MOD_NAME, ubmonitor::RICHQ_IDEAID_FLT_KEY, src_id, i);
            ubmonitor::add_monitor_item(TD(qctx).adv_filter_monitor[i][RICHQ_TITLE_FLT_NUM], 
                    "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d", MOD_NAME, ubmonitor::RICHQ_TRADEID_FLT_KEY, src_id, i);
            ubmonitor::add_monitor_item(TD(qctx).adv_filter_monitor[i][RICHQ_BRAND_FLT_NUM], 
                    "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d", MOD_NAME, ubmonitor::RICHQ_BRAND_FLT_KEY, src_id, i);
            ubmonitor::add_monitor_item(TD(qctx).adv_filter_monitor[i][RICHQ_TRADEID_FLT_NUM], 
                    "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d", MOD_NAME, ubmonitor::RICHQ_TRADEID_FLT_KEY, src_id, i);
            ubmonitor::add_monitor_item(TD(qctx).adv_filter_monitor[i][RICHQ_PICSIGN_FLT_NUM], 
                    "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d", MOD_NAME, ubmonitor::RICHQ_PICSIGN_FLT_KEY, src_id, i);
            ubmonitor::add_monitor_item(TD(qctx).adv_filter_monitor[i][RICHQ_USERID_FLT_NUM], 
                    "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d", MOD_NAME, ubmonitor::RICHQ_USERID_FLT_KEY, src_id, i);
            ubmonitor::add_monitor_item(TD(qctx).adv_filter_monitor[i][RICHQ_SUBJECT_FLT_NUM], 
                    "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d", MOD_NAME, ubmonitor::RICHQ_SUBJECT_FLT_KEY, src_id, i);
            ubmonitor::add_monitor_item(TD(qctx).adv_filter_monitor[i][UPIN_TITLE_SIM_FLT_NUM], 
                    "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d", MOD_NAME, ubmonitor::UPIN_TITLE_SIM_FLT_KEY, src_id, i);
            ubmonitor::add_monitor_item(TD(qctx).adv_filter_monitor[i][UPIN_TRADE2_FLT_NUM], 
                    "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d", MOD_NAME, ubmonitor::UPIN_TRADE2_FLT_KEY, src_id, i);
            ubmonitor::add_monitor_item(TD(qctx).adv_filter_monitor[i][SHOW_TRADE2_FLT_NUM], 
                    "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d", MOD_NAME, ubmonitor::SHOW_TRADE2_FLT_KEY, src_id, i);
            ubmonitor::add_monitor_item(TD(qctx).adv_filter_monitor[i][TOTAL_SAME_USER_IDEA_LIMIT_FLT_NUM],
                    "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d",  MOD_NAME, ubmonitor::TOTAL_SAME_USER_IDEA_LIMIT_FLT_KEY, src_id, i);
            ubmonitor::add_monitor_item(TD(qctx).adv_filter_monitor[i][MATCHTYPE_SAME_USER_IDEA_LIMIT_FLT_NUM],
                    "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d",  MOD_NAME, ubmonitor::MATCHTYPE_SAME_USER_IDEA_LIMIT_FLT_KEY, src_id, i);
            ubmonitor::add_monitor_item(TD(qctx).adv_filter_monitor[i][UPIN_MT_FLT_NUM], 
                    "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d", MOD_NAME, ubmonitor::UPIN_MT_FLT_KEY, src_id, i);
            ubmonitor::add_monitor_item(TD(qctx).adv_filter_monitor[i][CHANNEL_TRADE_BL_FLT_NUM],
                    "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d", MOD_NAME, ubmonitor::CHANNEL_TRADE_BL_FLT_KEY, src_id, i); 
            ubmonitor::add_monitor_item(TD(qctx).adv_filter_monitor[i][REFRESH_STATE_COUNT_BLK_FLT_NUM],
                    "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d", MOD_NAME, ubmonitor::REFRESH_STATE_COUNT_BLK_FLT_KEY, src_id, i); 
            ubmonitor::add_monitor_item(TD(qctx).adv_filter_monitor[i][DISLIKE_USERID_FLT_NUM],
                    "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d", MOD_NAME, ubmonitor::DISLIKE_USERID_FLT_KEY, src_id, i);
            ubmonitor::add_monitor_item(TD(qctx).adv_filter_monitor[i][TRADE2_DEDUP_NUM],
                    "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d",  MOD_NAME,  ubmonitor::TRADE2_DEDUP_KEY, src_id, i);
            ubmonitor::add_monitor_item(TD(qctx).adv_filter_monitor[i][OCPC_ANN_WHITE_LIST_DEL_NUM], 
                    "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d",  MOD_NAME,  ubmonitor::OCPC_ANN_WHITE_LIST_DEL_KEY, src_id, i);
            ubmonitor::add_monitor_item(TD(qctx).adv_filter_monitor[i][SRC_BID_TYPE_FLT_NUM], 
                    "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d",  MOD_NAME,  ubmonitor::SRC_BID_TYPE_FLT_KEY, src_id, i);
            ubmonitor::add_monitor_item(TD(qctx).adv_filter_monitor[i][CPM_ADV_VERSION_CONTROL_FLT_NUM], 
                    "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d",  MOD_NAME,  ubmonitor::CPM_ADV_VERSION_CONTROL_FLT_KEY, src_id, i);
            ubmonitor::add_monitor_item(TD(qctx).adv_filter_monitor[i][OCPC_PLUS_RELEVANCE_DEL_NUM], 
                    "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d",  MOD_NAME,  ubmonitor::OCPC_PLUS_RELEVANCE_DEL_KEY, src_id, i);
            ubmonitor::add_monitor_item(TD(qctx).adv_filter_monitor[i][UBMQ_TRUNCATE_NUM], 
                    "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d",  MOD_NAME,  ubmonitor::UBMQ_TRUNCATE_KEY, src_id, i);
            ubmonitor::add_monitor_item(TD(qctx).adv_filter_monitor[i][ADVQ_THRD_FLT_NUM], 
                    "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d",  MOD_NAME,  ubmonitor::ADVQ_THRD_FLT_KEY, src_id, i);
            ubmonitor::add_monitor_item(TD(qctx).adv_filter_monitor[i][RIGQ_MINBID_FLT_NUM], 
                    "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d",  MOD_NAME,  ubmonitor::RIGQ_MINBID_FLT_KEY, src_id, i);
            ubmonitor::add_monitor_item(TD(qctx).adv_filter_monitor[i][RIGQ_FLT_NUM], 
                    "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d",  MOD_NAME,  ubmonitor::RIGQ_FLT_KEY, src_id, i);
            ubmonitor::add_monitor_item(TD(qctx).adv_filter_monitor[i][RIGQ_CPM_FLT_NUM], 
                    "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d",  MOD_NAME,  ubmonitor::RIGQ_CPM_FLT_KEY, src_id, i);
            ubmonitor::add_monitor_item(TD(qctx).adv_filter_monitor[i][CLOSEQ_FLT_NUM], 
                    "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d",  MOD_NAME,  ubmonitor::CLOSEQ_FLT_KEY, src_id, i);
            ubmonitor::add_monitor_item(TD(qctx).adv_filter_monitor[i][PIC_TRANSFER_FLT_NUM], 
                    "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d",  MOD_NAME,  ubmonitor::PIC_TRANSFER_FLT_KEY, src_id, i);
            ubmonitor::add_monitor_item(TD(qctx).adv_filter_monitor[i][EPLAYQ_FLT_NUM], 
                    "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d",  MOD_NAME,  ubmonitor::EPLAYQ_FLT_KEY, src_id, i);
            ubmonitor::add_monitor_item(TD(qctx).adv_filter_monitor[i][OCPC_SEC_MINOBID_FLT_NUM], 
                    "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d",  MOD_NAME,  ubmonitor::OCPC_SEC_MINOBID_FLT_KEY, src_id, i);
            ubmonitor::add_monitor_item(TD(qctx).adv_filter_monitor[i][PARA_RIGQ_FLT_NUM],
                    "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d", MOD_NAME,  ubmonitor::PARA_RIGQ_FLT_KEY, src_id, i);
            ubmonitor::add_monitor_item(TD(qctx).adv_filter_monitor[i][PARA_POS_FLT_NUM],
                    "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d", MOD_NAME,  ubmonitor::PARA_POS_FLT_KEY, src_id, i);
            ubmonitor::add_monitor_item(TD(qctx).adv_filter_monitor[i][PARA_NID_FLT_NUM],
                    "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d", MOD_NAME,  ubmonitor::PARA_NID_FLT_KEY, src_id, i);
            ubmonitor::add_monitor_item(TD(qctx).adv_filter_monitor[i][FINAL_MT_FIL_NUM], 
                    "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d",  MOD_NAME,  ubmonitor::FINAL_MT_FIL_KEY, src_id, i);
            ubmonitor::add_monitor_item(TD(qctx).adv_filter_monitor[i][NOVEL_COMB_FLT_NUM],
                    "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d", MOD_NAME,  ubmonitor::NOVEL_COMB_FLT_KEY, src_id, i);
            ubmonitor::add_monitor_item(TD(qctx).adv_filter_monitor[i][PIC_BIG_TRANSFER_SMALL_FLT_NUM], 
                    "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d",  MOD_NAME,  ubmonitor::PIC_BIG_TRANSFER_SMALL_FLT_KEY, src_id, i);
        } 
    }
    
    ubmonitor::add_monitor_item(TD(qctx).all_adv_filter_monitor[ORI_NUM], 
            "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d", MOD_NAME, ubmonitor::ORI_KEY, src_id, 1000);
    ubmonitor::add_monitor_item(TD(qctx).all_adv_filter_monitor[DISLIKE_FLT_NUM], 
            "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d", MOD_NAME, ubmonitor::DISLIKE_FLT_KEY, src_id, 1000);
    ubmonitor::add_monitor_item(TD(qctx).all_adv_filter_monitor[SHOW_WINFO_FLT_NUM], 
            "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d", MOD_NAME, ubmonitor::SHOW_WINFO_FLT_KEY, src_id, 1000);
    ubmonitor::add_monitor_item(TD(qctx).all_adv_filter_monitor[UPIN_WINFO_FLT_NUM], 
            "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d", MOD_NAME, ubmonitor::UPIN_WINFO_FLT_KEY, src_id, 1000);
    ubmonitor::add_monitor_item(TD(qctx).all_adv_filter_monitor[SHOW_USER_FLT_NUM], 
            "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d", MOD_NAME, ubmonitor::SHOW_USER_FLT_KEY, src_id, 1000);
    ubmonitor::add_monitor_item(TD(qctx).all_adv_filter_monitor[UPIN_USER_FLT_NUM], 
            "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d", MOD_NAME, ubmonitor::UPIN_USER_FLT_KEY, src_id, 1000);
    ubmonitor::add_monitor_item(TD(qctx).all_adv_filter_monitor[SHOW_IDEA_FLT_NUM], 
            "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d", MOD_NAME, ubmonitor::SHOW_IDEA_FLT_KEY, src_id, 1000);
    ubmonitor::add_monitor_item(TD(qctx).all_adv_filter_monitor[UPIN_IDEA_FLT_NUM], 
            "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d", MOD_NAME, ubmonitor::UPIN_IDEA_FLT_KEY, src_id, 1000);
    ubmonitor::add_monitor_item(TD(qctx).all_adv_filter_monitor[XBOX_IDEA_FLT_NUM], 
            "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d", MOD_NAME, ubmonitor::XBOX_IDEA_FLT_KEY, src_id, 1000);
    ubmonitor::add_monitor_item(TD(qctx).all_adv_filter_monitor[XBOX_BRAND_FLT_NUM], 
            "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d", MOD_NAME, ubmonitor::XBOX_BRAND_FLT_KEY, src_id, 1000);
    ubmonitor::add_monitor_item(TD(qctx).all_adv_filter_monitor[UPIN_PLAN_FLT_NUM], 
            "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d", MOD_NAME, ubmonitor::UPIN_PLAN_FLT_KEY, src_id, 1000);
    ubmonitor::add_monitor_item(TD(qctx).all_adv_filter_monitor[BS_TRUNCATE_NUM], 
            "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d", MOD_NAME, ubmonitor::BS_TRUNCATE_KEY, src_id, 1000);
    ubmonitor::add_monitor_item(TD(qctx).all_adv_filter_monitor[TRADE2_BL_FLT_NUM], 
            "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d", MOD_NAME, ubmonitor::TRADE2_BL_FLT_KEY, src_id, 1000);
    ubmonitor::add_monitor_item(TD(qctx).all_adv_filter_monitor[USER_BL_FLT_NUM], 
            "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d", MOD_NAME, ubmonitor::USER_BL_FLT_KEY, src_id, 1000);
    ubmonitor::add_monitor_item(TD(qctx).all_adv_filter_monitor[PLAN_BL_FLT_NUM], 
            "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d", MOD_NAME, ubmonitor::PLAN_BL_FLT_KEY, src_id, 1000);
    ubmonitor::add_monitor_item(TD(qctx).all_adv_filter_monitor[IDEA_BL_FLT_NUM], 
            "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d", MOD_NAME, ubmonitor::IDEA_BL_FLT_KEY, src_id, 1000);
    ubmonitor::add_monitor_item(TD(qctx).all_adv_filter_monitor[WINFO_BL_FLT_NUM], 
            "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d", MOD_NAME, ubmonitor::WINFO_BL_FLT_KEY, src_id, 1000);
    ubmonitor::add_monitor_item(TD(qctx).all_adv_filter_monitor[SRC_URL_MINBID_FLT_NUM], 
            "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d", MOD_NAME, ubmonitor::URL_MINBID_FLT_KEY, src_id, 1000);
    ubmonitor::add_monitor_item(TD(qctx).all_adv_filter_monitor[MINBID_FLT_NUM], 
            "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d", MOD_NAME, ubmonitor::MINBID_FLT_KEY, src_id, 1000);
    ubmonitor::add_monitor_item(TD(qctx).all_adv_filter_monitor[CTR_FLT_NUM], 
            "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d", MOD_NAME, ubmonitor::CTR_FLT_KEY, src_id, 1000);
    ubmonitor::add_monitor_item(TD(qctx).all_adv_filter_monitor[CPM_FLT_NUM], 
            "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d",  MOD_NAME,  ubmonitor::CPM_FLT_KEY, src_id, 1000);
    ubmonitor::add_monitor_item(TD(qctx).all_adv_filter_monitor[USER_DEDUP_NUM], 
            "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d",  MOD_NAME,  ubmonitor::USER_DEDUP_KEY, src_id, 1000);
    ubmonitor::add_monitor_item(TD(qctx).all_adv_filter_monitor[UNIT_DEDUP_NUM], 
            "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d",  MOD_NAME,  ubmonitor::UNIT_DEDUP_KEY, src_id, 1000);
    ubmonitor::add_monitor_item(TD(qctx).all_adv_filter_monitor[PLAN_DEDUP_NUM], 
            "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d",  MOD_NAME,  ubmonitor::PLAN_DEDUP_KEY, src_id, 1000);
    ubmonitor::add_monitor_item(TD(qctx).all_adv_filter_monitor[AS_TRUNCATE_NUM], 
            "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d",  MOD_NAME,  ubmonitor::AS_TRUNCATE_KEY, src_id, 1000);
    ubmonitor::add_monitor_item(TD(qctx).all_adv_filter_monitor[ADV_REAMIN_NUM], 
            "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d",  MOD_NAME,  ubmonitor::ADV_REAMIN_KEY, src_id, 1000);
    ubmonitor::add_monitor_item(TD(qctx).all_adv_filter_monitor[CONSTANT_SPEED_FLT_NUM], 
            "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d",  MOD_NAME,  ubmonitor::CONSTANT_SPEED_FLT_KEY, src_id, 1000);
    ubmonitor::add_monitor_item(TD(qctx).all_adv_filter_monitor[OVER_CHARGE_FLT_NUM], 
            "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d",  MOD_NAME,  ubmonitor::OVER_CHARGE_FLT_KEY, src_id, 1000);
    ubmonitor::add_monitor_item(TD(qctx).all_adv_filter_monitor[SUBJECT_DEDUP_NUM], 
            "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d",  MOD_NAME,  ubmonitor::SUBJECT_DEDUP_KEY, src_id, 1000);
    ubmonitor::add_monitor_item(TD(qctx).all_adv_filter_monitor[BRAND_DEDUP_NUM], 
            "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d",  MOD_NAME,  ubmonitor::BRAND_DEDUP_KEY, src_id, 1000);
    ubmonitor::add_monitor_item(TD(qctx).all_adv_filter_monitor[TITLE_DEDUP_NUM], 
            "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d",  MOD_NAME,  ubmonitor::TITLE_DEDUP_KEY, src_id, 1000);
    ubmonitor::add_monitor_item(TD(qctx).all_adv_filter_monitor[UPIN_SUBJECT_FLT_NUM], 
            "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d",  MOD_NAME,  ubmonitor::UPIN_SUBJECT_FLT_KEY, src_id, 1000);
    ubmonitor::add_monitor_item(TD(qctx).all_adv_filter_monitor[UPIN_BRAND_FLT_NUM], 
            "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d",  MOD_NAME,  ubmonitor::UPIN_BRAND_FLT_KEY, src_id, 1000);
    ubmonitor::add_monitor_item(TD(qctx).all_adv_filter_monitor[ROIQ_THRD_FLT_NUM], 
            "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d",  MOD_NAME,  ubmonitor::ROIQ_THRD_FLT_KEY, src_id, 1000);
    ubmonitor::add_monitor_item(TD(qctx).all_adv_filter_monitor[TOTAL_IDEA_LIMIT_FLT_NUM], 
            "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d",  MOD_NAME,  ubmonitor::TOTAL_IDEA_LIMIT_FLT_KEY, src_id, 1000);
    ubmonitor::add_monitor_item(TD(qctx).all_adv_filter_monitor[MATCHTYPE_IDEA_LIMIT_FLT_NUM], 
            "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d",  MOD_NAME,  ubmonitor::MATCHTYPE_IDEA_LIMIT_FLT_KEY, src_id, 1000);
    ubmonitor::add_monitor_item(TD(qctx).all_adv_filter_monitor[DYNAMIC_VCG_FLT_NUM], 
            "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d",  MOD_NAME,  ubmonitor::DYNAMIC_VCG_FLT_KEY, src_id, 1000);
    ubmonitor::add_monitor_item(TD(qctx).all_adv_filter_monitor[BRAND_FREQ_CPM_FLT_NUM], 
            "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d",  MOD_NAME,  ubmonitor::BRAND_FREQ_CPM_FLT_KEY, src_id, 1000);
	ubmonitor::add_monitor_item(TD(qctx).all_adv_filter_monitor[PROCESS_MT_3_TO_1_FLT_NUM], 
            "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d",  MOD_NAME,  ubmonitor::PROCESS_MT_3_TO_1_FLT_KEY, src_id, 1000);
    ubmonitor::add_monitor_item(TD(qctx).all_adv_filter_monitor[OC_BT_FLT_NUM],
            "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d",  MOD_NAME,  ubmonitor::OC_BT_FLT_KEY, src_id, 1000);
    ubmonitor::add_monitor_item(TD(qctx).all_adv_filter_monitor[BUDGET_PACING_FLT_NUM],
            "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d",  MOD_NAME,  ubmonitor::BUDGET_PACING_FLT_KEY, src_id, 1000);
    ubmonitor::add_monitor_item(TD(qctx).all_adv_filter_monitor[OC_VC_FLT_NUM],
            "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d",  MOD_NAME,  ubmonitor::OC_VC_FLT_KEY, src_id, 1000);
    ubmonitor::add_monitor_item(TD(qctx).all_adv_filter_monitor[DISLIKE_TRADE2_FLT_NUM], 
            "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d", MOD_NAME, ubmonitor::DISLIKE_TRADE2_FLT_KEY, src_id, 1000);
    ubmonitor::add_monitor_item(TD(qctx).all_adv_filter_monitor[DISLIKE_HIGH_LEVEL_TRADE2_FLT_NUM], 
            "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d", MOD_NAME, ubmonitor::DISLIKE_HIGH_LEVEL_TRADE2_FLT_KEY, src_id, 1000);
    ubmonitor::add_monitor_item(TD(qctx).all_adv_filter_monitor[RICHQ_FLT_NUM], 
            "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d", MOD_NAME, ubmonitor::RICHQ_FLT_KEY, src_id, 1000);
    ubmonitor::add_monitor_item(TD(qctx).all_adv_filter_monitor[RICHQ_IDEAID_FLT_NUM], 
            "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d", MOD_NAME, ubmonitor::RICHQ_IDEAID_FLT_KEY, src_id, 1000);
    ubmonitor::add_monitor_item(TD(qctx).all_adv_filter_monitor[RICHQ_TITLE_FLT_NUM], 
            "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d", MOD_NAME, ubmonitor::RICHQ_TRADEID_FLT_KEY, src_id, 1000);
    ubmonitor::add_monitor_item(TD(qctx).all_adv_filter_monitor[RICHQ_BRAND_FLT_NUM], 
            "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d", MOD_NAME, ubmonitor::RICHQ_BRAND_FLT_KEY, src_id, 1000);
    ubmonitor::add_monitor_item(TD(qctx).all_adv_filter_monitor[RICHQ_TRADEID_FLT_NUM], 
            "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d", MOD_NAME, ubmonitor::RICHQ_TRADEID_FLT_KEY, src_id, 1000);
    ubmonitor::add_monitor_item(TD(qctx).all_adv_filter_monitor[RICHQ_PICSIGN_FLT_NUM], 
            "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d", MOD_NAME, ubmonitor::RICHQ_PICSIGN_FLT_KEY, src_id, 1000);
    ubmonitor::add_monitor_item(TD(qctx).all_adv_filter_monitor[RICHQ_USERID_FLT_NUM], 
            "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d", MOD_NAME, ubmonitor::RICHQ_USERID_FLT_KEY, src_id, 1000);
    ubmonitor::add_monitor_item(TD(qctx).all_adv_filter_monitor[RICHQ_SUBJECT_FLT_NUM], 
            "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d", MOD_NAME, ubmonitor::RICHQ_SUBJECT_FLT_KEY, src_id, 1000);
    ubmonitor::add_monitor_item(TD(qctx).all_adv_filter_monitor[UPIN_TITLE_SIM_FLT_NUM], 
            "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d", MOD_NAME, ubmonitor::UPIN_TITLE_SIM_FLT_KEY, src_id, 1000);
    ubmonitor::add_monitor_item(TD(qctx).all_adv_filter_monitor[UPIN_TRADE2_FLT_NUM], 
            "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d", MOD_NAME, ubmonitor::UPIN_TRADE2_FLT_KEY, src_id, 1000);
    ubmonitor::add_monitor_item(TD(qctx).all_adv_filter_monitor[SHOW_TRADE2_FLT_NUM], 
            "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d", MOD_NAME, ubmonitor::SHOW_TRADE2_FLT_KEY, src_id, 1000);
    ubmonitor::add_monitor_item(TD(qctx).all_adv_filter_monitor[TOTAL_SAME_USER_IDEA_LIMIT_FLT_NUM],
            "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d",  MOD_NAME, ubmonitor::TOTAL_SAME_USER_IDEA_LIMIT_FLT_KEY, src_id, 1000);
    ubmonitor::add_monitor_item(TD(qctx).all_adv_filter_monitor[MATCHTYPE_SAME_USER_IDEA_LIMIT_FLT_NUM],
            "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d",  MOD_NAME, ubmonitor::MATCHTYPE_SAME_USER_IDEA_LIMIT_FLT_KEY, src_id, 1000);
    ubmonitor::add_monitor_item(TD(qctx).all_adv_filter_monitor[UPIN_MT_FLT_NUM], 
            "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d", MOD_NAME, ubmonitor::UPIN_MT_FLT_KEY, src_id, 1000);
    ubmonitor::add_monitor_item(TD(qctx).all_adv_filter_monitor[CHANNEL_TRADE_BL_FLT_NUM],
            "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d", MOD_NAME, ubmonitor::CHANNEL_TRADE_BL_FLT_KEY, src_id, 1000); 
    ubmonitor::add_monitor_item(TD(qctx).all_adv_filter_monitor[REFRESH_STATE_COUNT_BLK_FLT_NUM],
            "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d", MOD_NAME, ubmonitor::REFRESH_STATE_COUNT_BLK_FLT_KEY, src_id, 1000); 
    ubmonitor::add_monitor_item(TD(qctx).all_adv_filter_monitor[DISLIKE_USERID_FLT_NUM],
            "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d", MOD_NAME, ubmonitor::DISLIKE_USERID_FLT_KEY, src_id, 1000);
    ubmonitor::add_monitor_item(TD(qctx).all_adv_filter_monitor[TRADE2_DEDUP_NUM],
            "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d",  MOD_NAME,  ubmonitor::TRADE2_DEDUP_KEY, src_id, 1000);
    ubmonitor::add_monitor_item(TD(qctx).all_adv_filter_monitor[OCPC_ANN_WHITE_LIST_DEL_NUM], 
            "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d",  MOD_NAME,  ubmonitor::OCPC_ANN_WHITE_LIST_DEL_KEY, src_id, 1000);
    ubmonitor::add_monitor_item(TD(qctx).all_adv_filter_monitor[SRC_BID_TYPE_FLT_NUM], 
            "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d",  MOD_NAME,  ubmonitor::SRC_BID_TYPE_FLT_KEY, src_id, 1000);
    ubmonitor::add_monitor_item(TD(qctx).all_adv_filter_monitor[CPM_ADV_VERSION_CONTROL_FLT_NUM], 
            "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d",  MOD_NAME,  ubmonitor::CPM_ADV_VERSION_CONTROL_FLT_KEY, src_id, 1000);
    ubmonitor::add_monitor_item(TD(qctx).all_adv_filter_monitor[OCPC_PLUS_RELEVANCE_DEL_NUM], 
            "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d",  MOD_NAME,  ubmonitor::OCPC_PLUS_RELEVANCE_DEL_KEY, src_id, 1000);
    ubmonitor::add_monitor_item(TD(qctx).all_adv_filter_monitor[UBMQ_TRUNCATE_NUM], 
            "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d",  MOD_NAME,  ubmonitor::UBMQ_TRUNCATE_KEY, src_id, 1000);
    ubmonitor::add_monitor_item(TD(qctx).all_adv_filter_monitor[ADVQ_THRD_FLT_NUM], 
            "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d",  MOD_NAME,  ubmonitor::ADVQ_THRD_FLT_KEY, src_id, 1000);
    ubmonitor::add_monitor_item(TD(qctx).all_adv_filter_monitor[RIGQ_MINBID_FLT_NUM], 
            "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d",  MOD_NAME,  ubmonitor::RIGQ_MINBID_FLT_KEY, src_id, 1000);
    ubmonitor::add_monitor_item(TD(qctx).all_adv_filter_monitor[RIGQ_FLT_NUM], 
            "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d",  MOD_NAME,  ubmonitor::RIGQ_FLT_KEY, src_id, 1000);
    ubmonitor::add_monitor_item(TD(qctx).all_adv_filter_monitor[RIGQ_CPM_FLT_NUM], 
            "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d",  MOD_NAME,  ubmonitor::RIGQ_CPM_FLT_KEY, src_id, 1000);
    ubmonitor::add_monitor_item(TD(qctx).all_adv_filter_monitor[CLOSEQ_FLT_NUM], 
            "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d",  MOD_NAME,  ubmonitor::CLOSEQ_FLT_KEY, src_id, 1000);
    ubmonitor::add_monitor_item(TD(qctx).all_adv_filter_monitor[PIC_TRANSFER_FLT_NUM], 
            "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d",  MOD_NAME,  ubmonitor::PIC_TRANSFER_FLT_KEY, src_id, 1000);
    ubmonitor::add_monitor_item(TD(qctx).all_adv_filter_monitor[EPLAYQ_FLT_NUM], 
            "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d",  MOD_NAME,  ubmonitor::EPLAYQ_FLT_KEY, src_id, 1000);
    ubmonitor::add_monitor_item(TD(qctx).all_adv_filter_monitor[OCPC_SEC_MINOBID_FLT_NUM], 
            "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d",  MOD_NAME,  ubmonitor::OCPC_SEC_MINOBID_FLT_KEY, src_id, 1000);
    ubmonitor::add_monitor_item(TD(qctx).all_adv_filter_monitor[PARA_RIGQ_FLT_NUM],
            "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d", MOD_NAME,  ubmonitor::PARA_RIGQ_FLT_KEY, src_id, 1000);
    ubmonitor::add_monitor_item(TD(qctx).all_adv_filter_monitor[PARA_POS_FLT_NUM],
            "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d", MOD_NAME,  ubmonitor::PARA_POS_FLT_KEY, src_id, 1000);
    ubmonitor::add_monitor_item(TD(qctx).all_adv_filter_monitor[PARA_NID_FLT_NUM],
            "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d", MOD_NAME,  ubmonitor::PARA_NID_FLT_KEY, src_id, 1000);
    ubmonitor::add_monitor_item(TD(qctx).all_adv_filter_monitor[FINAL_MT_FIL_NUM], 
            "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d",  MOD_NAME,  ubmonitor::FINAL_MT_FIL_KEY, src_id, 1000);
    ubmonitor::add_monitor_item(TD(qctx).all_adv_filter_monitor[NOVEL_COMB_FLT_NUM],
            "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d", MOD_NAME,  ubmonitor::NOVEL_COMB_FLT_KEY, src_id, 1000);
    ubmonitor::add_monitor_item(TD(qctx).all_adv_filter_monitor[PIC_BIG_TRANSFER_SMALL_FLT_NUM], 
            "%s.%s.HHTAGSsrcid.%dHHTAGSsubtype.%d",  MOD_NAME,  ubmonitor::PIC_BIG_TRANSFER_SMALL_FLT_KEY, src_id, 1000);
    return; 
} 
int StrategyProcessProcData::initialize(const RemixConfUnit* module_conf_unit) {
    CTRACE_LOG("strategy process proc data initialize");
    return 0;
}

remix_ret_t StrategyProcessModule::register_conf() {
    StrategyPluginManager* plugin_manager = StrategyPluginManager::instance();
    FEEDAS_REG_CONF(plugin_manager->strategy_plugin_conf(),  
            "./conf", "strategy_plugin.conf");
    FEEDAS_REG_CONF(plugin_manager->strategy_plugin_params_conf(), 
            "./conf/strategy_plugin_params", "strategy_plugin_params.conf");
    return im::remix::REMIX_GO_ON;
}

im::remix::remix_ret_t StrategyProcessModule::register_dict() {
    return im::remix::REMIX_GO_ON;
}

void StrategyProcessModule::add_adv_is_video_tag(im::remix::QueryContext* q_ctx) {
    if (!q_ctx) {
        return;
    }
    ThreadData& td = TD(q_ctx);
    adv_list_t& original_advlist = td.original_advlist;
    for (iterator iter = original_advlist.begin(); iter != original_advlist.end(); ++iter) {
        advt_data_t* adv = *iter;
        if (!adv) {
            continue;
        }
        if (td.video_mt_id_set.find(adv->mt_id) != td.video_mt_id_set.end()) {
            adv->is_video = true; 
        } else {
            adv->is_video = false; 
        }
    }
}

remix_ret_t StrategyProcessModule::handle_data(Environment* env, QueryContext* q_ctx) {
    MriLatencyTracer mri_tracer(&STRATEGY);

    CHECK_WARNING_RETURN_REMIX(q_ctx);
    CHECK_WARNING_RETURN_REMIX(env);

    TD(q_ctx).simulation_advlist.clone(&(TD(q_ctx).original_advlist));
    TD(q_ctx).bid_advlist.clone(&(TD(q_ctx).original_advlist));

    if (g_switches_on(auto_diagnose_pblog)) {
        TD(q_ctx).auto_diagnose_advlist.clone(&(TD(q_ctx).original_advlist));
        CDEBUG_LOG("auto_diagnose_advlist init succeed size[%d]",
                TD(q_ctx).auto_diagnose_advlist.size());
    }
    if (g_switches_on(stra_advlist_split) || g_switches_on(plugin_advlist_split)) {
        add_adv_is_video_tag(q_ctx); 
    } 

    StrategyProcessQueryCtx* curr_ctx = dynamic_cast<StrategyProcessQueryCtx*>(get_self_context(q_ctx));
    CHECK_WARNING_RETURN_REMIX(curr_ctx != NULL);
    curr_ctx->stra_adv_size = TD(q_ctx).original_advlist.size();

    if (FLAGS_besas_trochi_framework && g_switches_on(trochi_framework_strategy) && TD(q_ctx).trochi_index_conf) {

        StrategyPluginManager* plugin_manager = StrategyPluginManager::instance();
        CDEBUG_LOG("StrategyProcessModule TD.trochi_index=%u", TD(q_ctx).aspreq_data.bes_stra.trochi_index);
        if (plugin_manager->run_global_plugins(q_ctx, TD(q_ctx).original_advlist) != 0) {
            CWARNING_LOG("run global plugins failed");
        }

        TD(q_ctx).src_show_advlist.append_advlist(&(TD(q_ctx).original_advlist));
        CDEBUG_LOG("StrategyProcessModule copy src_show_advlist[%d]", TD(q_ctx).src_show_advlist.size());


    } else {
    SFTaskInitializer initializer;
    //运行gid级别的插件,run_level = GID_LEVEL
    traverse_global_plugins(q_ctx);
    
    TD(q_ctx).gid_finish = 1;

    traverse_src_plugins(q_ctx);

    }
    return im::remix::REMIX_GO_ON;
}

bool StrategyProcessModule::should_ignore(im::remix::Environment* env,
        im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx);
    CHECK_WARNING_RETURN(env);
    if (g_switches_on(tu_ignore_feedas_module)) {
        if (TD(q_ctx).aspreq_data.bes_stra.ignore_feedas_module & TU_IGNORE_STRATEGY) {
            CDEBUG_LOG("ignore_feedas_module is [%u], ignore strategy module",
                    TD(q_ctx).aspreq_data.bes_stra.ignore_feedas_module);
            return true;
        }
    }
    return false;
}

void StrategyProcessModule::traverse_global_plugins(QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    StrategyPluginManager* plugin_manager = StrategyPluginManager::instance();
    CDEBUG_LOG("StrategyProcessModule TD.gid=%lu", TD(q_ctx).gid);
    if (plugin_manager->run_all_plugins(q_ctx, TD(q_ctx).gid, TD(q_ctx).original_advlist) != 0) {
        CWARNING_LOG("run all plugins failed");
    }
}

void StrategyProcessModule::traverse_src_plugins(QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    StrategyPluginManager* plugin_manager = StrategyPluginManager::instance();
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    adv_list_t& original_advlist = td.original_advlist;
    std::set<uint64_t>& src_show_adv_set = td.src_show_adv_set;
    std::vector<int>& src_id_priority = td.src_id_priority;
    for (size_t i = 0; i < src_id_priority.size() && i < ThreadData::MAX_ADVLIST_NUM; i++) {
        int src_id = src_id_priority[i];
        td.src_priority_advlist[i]->append_advlist(&original_advlist);
        if (!g_switches_on(clear_simulation_on)){
            td.multi_simulation_advlist.clone(td.src_priority_advlist[i]);
        }
        for (adv_list_t::iterator it = td.src_priority_advlist[i]->begin();
                it != td.src_priority_advlist[i]->end();) {
            advt_data_t* adv = *it;
            if (g_switches_on(fix_pointer_problem)) {
                if (adv == NULL) {
                    CFATAL_LOG("adv is null");
                    return;
                }
            }
            if (src_show_adv_set.find(adv->idea_id) != src_show_adv_set.end()) {

                //为了处理多个src时，监控的src有误的情况
                //监控所用的adv的src_id应该是当前队列的src_id
                //但是又不能修改已经被曾经队列选走的广告的src

                //先把要删除的广告src保存起来，这个src是之前广告队列的src
                int src_id_previous = adv->src_id;
                //把当前要删的广告的src赋值成当前队列的src
                adv->src_id = src_id;
                DEBUG_RECORD_DELETED_ADV(adv, "src_show_adv");
                RECORD_ADV_MONITOR(q_ctx, adv, SRC_SHOW_ADV_NUM , -1);
                //监控完，再把广告的src修改回来，不影响已经被挑走的广告的src_id
                adv->src_id = src_id_previous;

                CDEBUG_LOG("src_id[%d] filter adv[%lu] for src_show_adv",
                        src_id, adv->idea_id);
                it = td.src_priority_advlist[i]->delete_adv(it, SRC_SHOW_ADV_NUM);
                continue;
            } else {
                adv->src_id = src_id;
                CDEBUG_LOG("adv ideaid[%lu]'s src_id:[%u]", adv->idea_id, adv->src_id); 
            }
            it++;
        }

        CDEBUG_LOG("StrategyProcessModule src_id=%d", src_id);
        td.src_priority_advlist[i]->print_advlist("before run_src_plugins");
        int ret = 0;
        const SrcInfoDesc* src_info = PD()->get_src_info_conf(src_id);
        if (g_switches_on(strategy_parent_conf) && src_info != NULL && src_info->has_parent_src_id()) {
            uint32_t parent_src_id = src_info->parent_src_id();
            ret = plugin_manager->run_parent_src_plugins(q_ctx, (uint64_t)parent_src_id, (uint64_t)src_id, 
                    *td.src_priority_advlist[i]);
        } else {
            ret = plugin_manager->run_src_plugins(q_ctx, (uint64_t)src_id, *td.src_priority_advlist[i]);
        }
        if (ret == 0) {
            for (adv_list_t::iterator iter = td.src_priority_advlist[i]->begin();
                    iter != td.src_priority_advlist[i]->end(); ++iter) {
                if (g_switches_on(clear_simulation_on)){
                    (*iter)->filter_id = 0;
                }
                TD(q_ctx).src_show_advlist.insert_adv(*iter);
                TD(q_ctx).src_show_adv_set.insert((*iter)->idea_id);
                CDEBUG_LOG("src_id[%d] add adv[%lu] to src_show_advlist and src_show_adv_set",
                    src_id, (*iter)->idea_id);
            }
        } else {
            CWARNING_LOG("run src plugins failed");
        }
        td.src_priority_advlist[i]->print_advlist("after run_src_plugins");
    }
}

} // namespace feedas
} // namespace feed
#undef MOD_NAME
