#include <base/string_printf.h>
#include <math.h>
#include "usercenter_process_module.h"
#include "upin_process_module.h"
#include "remix_transport.h"
#include "req_process_module.h"
#include "feedas_thread_data.h"
#include "data_manager_module.h"
#include "data_prepare.h"
#include "feedas_ubmonitor.h"
#include "feedas_gflags.h"
#include "base/string_splitter.h"
#include "feedas_defines.h"
#include "query_package.pb.h"
#include "feedas_fengsui.h"
#include "feedas_utils.h"
#include "time.h"
#include "feedas_debugpf_api.h"
#include <xbuiltin/DictV2.h>
#include "tu_expand_freq_control_dict.pb.h"
#include "changshang_freq_control_dict.pb.h"
#include "deeplink_user_freq.pb.h"
#include "user_tag_based_trade_eshow_ratio_dict.pb.h"
#include "tu_dict.pb.h"
#include "planid_dict.pb.h"
#include "feedproxy_process_module.h"
#include "top_entity_zhuida.pb.h"
#include <xbuiltin/DictV2.h>
#include "feedas_dict.h"
#define MOD_NAME "UserCenterProcessModule"

namespace feed {
namespace feedas {
MODULE_REGISTER(UserCenterProcessModule);

using im::remix::remix_ret_t;
using im::remix::REMIX_GO_ON;
using im::remix::REMIX_ERROR;
using im::remix::Environment;
using im::remix::QueryContext;

enum BesFreqType {
    BesFreqTypeCmatch = 0,
    BesFreqTypeTu = 1,
    BesFreqTypeAppsid = 2,
};

void UserCenterProcessQueryCtx::record_notice_log(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    ThreadData& td = TD(q_ctx);
    bsl::string& notice_log = td.notice_log_buffer;
    notice_log.appendf(" uc_ip=%s ", _usercenter_ip.c_str());
    notice_log.appendf("uc_st=%u|%u|%u|%u|%u|%u|%u|%u ",
            td.is_usercenter_succ, _usercenter_status,
            td.is_uc_freq_succ, _uc_ideaid_to_duration_map.size(),
            td._high_quality_advs.size(), _uc_ideaid_to_slot_duration_map.size(),
            _uc_ideaid_to_duration_map_v2.size(), _uc_ideaid_to_eshow_ratio_map.size());
    uint32_t hot_tag_total_tag_num = 0;
    std::map<uint64_t, uint32_t>::iterator freq_map_iter = _us_hot_tag_freq_control_map.begin();
    for (; freq_map_iter != _us_hot_tag_freq_control_map.end(); ++freq_map_iter) {
        if (freq_map_iter->first != 0) {
            hot_tag_total_tag_num += freq_map_iter->second;
        }
    }
    notice_log.appendf("uc_freq=%u|%u|%u|%u|%u|%u|%u|%u|%u|0|%u|0|%u|%u|%u|%u ",
            (uint32_t)_freq_session_advnum,
            (uint32_t)_upin_winfo_dedup_set.size(),
            (uint32_t)_upin_user_dedup_set.size(),
            (uint32_t)_upin_ideaid_dedup_set.size(),
            (uint32_t)_upin_planid_dedup_set.size(),
            (uint32_t)_upin_title_sign_dedup_set.size(),
            (uint32_t)_upin_query_dedup_set.size(),
            (uint32_t)_upin_brand_sign_dedup_set.size(),
            (uint32_t)_upin_match_type1_dedup_set.size(),
            (uint32_t)_upin_triggered_query_dedup_set.size(),
            (uint32_t)_upin_trade2_dedup_set.size(),
            (uint32_t)_upin_subject_dedup_set.size(),
            (uint32_t)_us_rec_reason_freq_control_set.size(),
            hot_tag_total_tag_num);

    if (g_switches_on(program_freq_control)) {
        notice_log.appendf("prog_freq=%u|%u|%u|%u|%u|%u|%u ",
                (uint32_t)_prog_brand_sign_dedup_set.size(),
                (uint32_t)_prog_subject_dedup_set.size(),
                (uint32_t)_prog_user_dedup_set.size(),
                (uint32_t)_prog_winfo_dedup_set.size(),
                (uint32_t)_prog_planid_dedup_set.size(),
                (uint32_t)_prog_ideaid_dedup_set.size(),
                (uint32_t)_prog_trade2_dedup_set.size());
    }

    if (g_switches_on(print_bes_high_quality_advs_info)) {
        notice_log.appendf("bes_hqa=%d", td.bes_high_quality_advs_info[0]);
        for (int i = 1; i < BHQ_INFO_NUM; ++i) {
            notice_log.appendf("|%d", td.bes_high_quality_advs_info[i]);
        }
        notice_log.appendf(" ");
    }
    
    // trueview rank notice
    if (g_switches_on(hit_trueview_to_notice)) {
        std::string notice_str = "";
        for (std::map<uint32_t, int>::iterator it = _trueview_rank_num_map.begin();
                it != _trueview_rank_num_map.end(); it++) {
            notice_str = notice_str + std::to_string(it->first) + ":" + std::to_string(it->second) + ",";
        }
        notice_log.appendf("tv_rk=%s ", notice_str.c_str());
    }

    return;
}
// 添加监控项
void UserCenterProcessQueryCtx::record_monitor_items(im::remix::QueryContext* q_ctx) {
    FEEDAS_ADD_MONITOR(ubmonitor::USERCENTER_PROCESS_TIME, _mod_query_time.usec_elapsed());
    if (g_switches_on(program_freq_control)) {
        ubmonitor::monitor_record_general_value(q_ctx, _prog_brand_sign_dedup_set.size() * 1.0, "prog_brand_sign_dedup_set_size", "program_idea");
        ubmonitor::monitor_record_general_value(q_ctx, _prog_subject_dedup_set.size() * 1.0, "prog_subject_dedup_set_size", "program_idea");
        ubmonitor::monitor_record_general_value(q_ctx, _prog_user_dedup_set.size() * 1.0, "prog_user_dedup_set_size", "program_idea");
        ubmonitor::monitor_record_general_value(q_ctx, _prog_winfo_dedup_set.size() * 1.0, "prog_winfo_dedup_set_size", "program_idea");
        ubmonitor::monitor_record_general_value(q_ctx, _prog_planid_dedup_set.size() * 1.0, "prog_planid_dedup_set_size", "program_idea");
        ubmonitor::monitor_record_general_value(q_ctx, _prog_ideaid_dedup_set.size() * 1.0, "prog_ideaid_dedup_set_size", "program_idea");
        ubmonitor::monitor_record_general_value(q_ctx, _prog_trade2_dedup_set.size() * 1.0, "prog_trade2_dedup_set_size", "program_idea");
    }
    return;
}

remix_ret_t UserCenterProcessModule::post_process(QueryContext* q_ctx) {
    if (q_ctx == NULL) {
        CFATAL_LOG("q_ctx is NULL");
        return REMIX_ERROR;
    }
    ThreadData& td = TD(q_ctx);
    uint32_t src_id = td.aspreq_data.src_id[0];

    UserCenterProcessQueryCtx* curr_ctx = get_self_context(q_ctx);
    CHECK_WARNING_RETURN_REMIX(curr_ctx != NULL);

    // ad 8hour clk seq: trade1/trade2/brand/title
    const std::string& set_ad_clk_seq_srcids = PD()->global_params_conf->set_ad_clk_seq_srcids();
    if (is_src_in_config(set_ad_clk_seq_srcids, src_id)) {
        CDEBUG_LOG("set_ad_clk_seq srcid[%u] is in set_ad_clk_seq_srcids", src_id);
        set_ad_clk_seq(q_ctx);
    } else {
        CDEBUG_LOG("set_ad_clk_seq srcid[%u] is not in set_ad_clk_seq_srcids", src_id);
    }

    // 填充去重广告集合
    BEGIN_FUNC_TIME_TRACKER(q_ctx, "fill_dedup_set");
    fill_dedup_set_prepare(q_ctx);
    if (fill_dedup_set(q_ctx) != 0) {
        CWARNING_LOG("fill_dedup_set failed");
        return im::remix::REMIX_ERROR;
    }
    END_FUNC_TIME_TRACKER(q_ctx, "fill_dedup_set");
    if (g_switches_on(upin_moveto_usercenter)) {
        if (g_switches_on(user_preference_trade2_freq_control)) {
            BEGIN_FUNC_TIME_TRACKER(q_ctx, "upin_fill_freq_control_trade_set");
            if (fill_freq_control_trade_set(q_ctx) != 0) {
                CWARNING_LOG("upin_fill_freq_control_trade_set failed");
                return im::remix::REMIX_ERROR;
            }

            END_FUNC_TIME_TRACKER(q_ctx, "upin_fill_freq_control_trade_set");
        }
        if (g_switches_on(user_trade_eshow_ratio_control)) {
            BEGIN_FUNC_TIME_TRACKER(q_ctx, "upin_fill_eshow_trade_ratio_control_set");
            if (fill_eshow_trade_ratio_control_set(q_ctx) != 0) {
                CWARNING_LOG("upin_fill_eshow_trade_ratio_control_set failed");
                return im::remix::REMIX_ERROR;
            }
            END_FUNC_TIME_TRACKER(q_ctx, "upin_fill_eshow_trade_ratio_control_set");
        } 
    }
    return REMIX_GO_ON;
}

void UserCenterProcessModule::set_ad_clk_seq(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    UserCenterProcessQueryCtx* curr_ctx = get_self_context(q_ctx);
    CHECK_NULL_VOID(curr_ctx);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    uint32_t src_id = aspreq_data.src_id[0];
    ThreadData& td = TD(q_ctx);

    uint32_t ad_clk_seq_num = 0;

    const feed::usercenter::FreqFeedSessionDict& freq_session = curr_ctx->_freq_session;
    uint32_t src_cmatch = 0;
    if (get_cmatch_by_src(src_cmatch, src_id) == 0) {
        CDEBUG_LOG("set_ad_clk_seq get_cmatch_by_src srcid[%u] is [%lu]", src_id, src_cmatch);
    }
    uint32_t src_infos_size = freq_session.src_infos_size();
    CDEBUG_LOG("set_ad_clk_seq src_infos_size = %u", src_infos_size);
    for (uint32_t i = 0; i < src_infos_size; ++i) {
        const feed::usercenter::SrcInfo& src_info = freq_session.src_infos(i);
        uint32_t cmatch = src_info.cmatch();
        if (!cmatch || src_cmatch != cmatch){
            CDEBUG_LOG("set_ad_clk_seq data of cmatch[%u] is filter", cmatch);
            continue;
        }
        uint32_t advs_size = src_info.advs_size();
        CDEBUG_LOG("set_ad_clk_seq advs_size = %u", advs_size);
        for (uint32_t j = 0; j < advs_size; ++j) {
            feed::usercenter::Adv adv = src_info.advs(j);
            if (ad_clk_seq_num == MAX_AD_CLK_SEQ_NUM) {
                CDEBUG_LOG("set_ad_clk_seq ad_clk_seq_num=[%u]", MAX_AD_CLK_SEQ_NUM);
                break;
            }
            if (adv.has_is_click() && adv.is_click()) {
                CDEBUG_LOG("set_ad_clk_seq [%u] is is_click", j);
                ad_clk_seq_num += 1;
                if (adv.has_userid()) {
                    uint32_t userid = adv.userid();
                    uint32_t trade1 = videoq_get_meg_trade1(userid);
                    uint32_t trade2 = videoq_get_meg_trade2(userid);
                    if (trade1 > 0) {
                        if ("" != td.trade1_clk_seq) {
                            td.trade1_clk_seq += "%02";
                        }
                        td.trade1_clk_seq += to_string(trade1);
                    }
                    if (trade2 > 0) {
                        if ("" != td.trade2_clk_seq) {
                            td.trade2_clk_seq += "%02";
                        }
                        td.trade2_clk_seq += to_string(trade2);
                    }
                }
                if (adv.has_brand()) {
                    const char* brand = adv.brand().c_str();
                    if ("" != td.brand_clk_seq) {
                        td.brand_clk_seq += "%02";
                    }
                    td.brand_clk_seq += brand;
                }
                if (adv.has_title()) {
                    const char* title = adv.title().c_str();
                    if ("" != td.word_clk_seq) {
                        td.word_clk_seq += "%02";
                    }
                    td.word_clk_seq += title;
                }
            }
        }
    }
    CDEBUG_LOG("set_ad_clk_seq trade1_clk_seq[%s], trade2_clk_seq[%s], brand_clk_seq[%s], word_clk_seq[%s]", 
        td.trade1_clk_seq.c_str(), td.trade2_clk_seq.c_str(),
        td.brand_clk_seq.c_str(), td.word_clk_seq.c_str());
}

char TU_EXPAND_FREQ_CONTROL_DICT[] = "tu_expand_freq_control_dict";
int UserCenterProcessModule::parse_tu_expand_freq_control(
        im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    UserCenterProcessQueryCtx *curr_ctx = get_self_context(q_ctx);
    CHECK_WARNING_RETURN(curr_ctx != NULL);

    ThreadData& td = TD(q_ctx);
    aspreq_data_t* asp_req = &(td.aspreq_data);
    CHECK_WARNING_RETURN(asp_req != NULL);
    const char* tu = asp_req->chargelog[0].tu;
    // 判断tu（key）是否有效
    if (tu == NULL || tu[0] == '\0'){
        CDEBUG_LOG("In parse_tu_expand_freq_control (UserCenterProcessModule) tu invalid");
        return -1;
    }

    CDEBUG_LOG("Step in parse_tu_expand_freq_control (UserCenterProcessModule)");

    feedas::dict::TuExpandFreqControlDict tu_expand_freq_control_dict_res;
    if (xbuiltin::RESULT_FOUND ==
            MDict::seek<TU_EXPAND_FREQ_CONTROL_DICT,
            dict::TuExpandFreqControlDict>(tu, &tu_expand_freq_control_dict_res)) {

        // 判断词典cmatch_expand填充是否符合要求（cmatch必填）
        int cmatch_expand_size = tu_expand_freq_control_dict_res.cmatch_expand_size();
        if (cmatch_expand_size != 0) {
            std::vector<uint32_t> &cmatch_expand_list = curr_ctx->_tu_expand_cmatch_expand_list;
            for (int idx = 0; idx < cmatch_expand_size; ++idx) {
                uint32_t tmp_cmatch_expand = tu_expand_freq_control_dict_res.cmatch_expand(idx);
                cmatch_expand_list.push_back(tmp_cmatch_expand);
                CDEBUG_LOG("In tu_expand_freq_control_dict (UserCenterProcessModule) "
                           "tu[%s] cmatch_expand[%d][%u]",
                            tu, idx, tmp_cmatch_expand);
            }
        } else {
            CDEBUG_LOG("In tu_expand_freq_control_dict (UserCenterProcessModule) cmatch_expand invalid");
            return -1;
        }

        // 使用appsid_expand及tu_expand标志位（appsid与tu二选一即可，都填时选择appsid）
        bool is_use_tu_expand_freq_control_appsid_expand = false;
        bool is_use_tu_expand_freq_control_tu_expand = false;

        // 判断词典appsid_expand填充是否符合要求（选择不填时需用*代替）
        int appsid_expand_size = tu_expand_freq_control_dict_res.appsid_expand_size();
        if (appsid_expand_size == 0) {
            CDEBUG_LOG("In tu_expand_freq_control_dict (UserCenterProcessModule) appsid_expand invalid");
            return -1;
        } else if (tu_expand_freq_control_dict_res.appsid_expand(0) == "*") {
            CDEBUG_LOG("In tu_expand_freq_control_dict (UserCenterProcessModule) tu[%s] appsid_expand NULL", tu);
        } else {
            std::vector<std::string> &appsid_expand_list = curr_ctx->_tu_expand_appsid_expand_list;
            for (int idx = 0; idx < appsid_expand_size; ++idx) {
                std::string tmp_appsid_expand = tu_expand_freq_control_dict_res.appsid_expand(idx);
                appsid_expand_list.push_back(tmp_appsid_expand);
                CDEBUG_LOG("In tu_expand_freq_control_dict (UserCenterProcessModule) "
                           "tu[%s] appsid_expand[%d][%s]",
                            tu, idx, tmp_appsid_expand.c_str());
            }
            is_use_tu_expand_freq_control_appsid_expand = true;
        }

        // 判断词典tu_expand填充是否符合要求（选择不填时需用*代替）
        int tu_expand_size = tu_expand_freq_control_dict_res.tu_expand_size();
        if (tu_expand_size == 0) {
            CDEBUG_LOG("In tu_expand_freq_control_dict (UserCenterProcessModule) tu_expand invalid");
            return -1;
        } else if (tu_expand_freq_control_dict_res.tu_expand(0) == "*") {
            CDEBUG_LOG("In tu_expand_freq_control_dict (UserCenterProcessModule) tu[%s] tu_expand NULL", tu);
        } else {
            std::vector<std::string> &tu_expand_list = curr_ctx->_tu_expand_tu_expand_list;
            for (int idx = 0; idx < tu_expand_size; ++idx) {
                std::string tmp_tu_expand = tu_expand_freq_control_dict_res.tu_expand(idx);
                tu_expand_list.push_back(tmp_tu_expand);
                CDEBUG_LOG("In tu_expand_freq_control_dict (UserCenterProcessModule) "
                           "tu[%s] tu_expand[%d][%s]",
                            tu, idx, tmp_tu_expand.c_str());
            }
            is_use_tu_expand_freq_control_tu_expand = true;
        }

        // 根据appsid_expand及tu_expand使用情况，判定最终使用情况及_tu_expand_bes_freq_type赋值
        if (is_use_tu_expand_freq_control_appsid_expand) {
            // appsid_expand存在，则仅使用appsid_expand
            is_use_tu_expand_freq_control_tu_expand = false;
            curr_ctx->_tu_expand_bes_freq_type = 2;
        } else {
            // appsid_expand不存在，若tu_expand存在则使用tu_expand，否则异常
            if (is_use_tu_expand_freq_control_tu_expand) {
                curr_ctx->_tu_expand_bes_freq_type = 1;
            } else {
                CDEBUG_LOG("In tu_expand_freq_control_dict (UserCenterProcessModule) "
                           "appsid_expand and tu_expand invalid");
                return -1;
            }
        }
        CDEBUG_LOG("In tu_expand_freq_control_dict (UserCenterProcessModule) "
                   "tu_expand_bes_freq_type[%u]",
                   curr_ctx->_tu_expand_bes_freq_type);

        // 判断词典freq_control_id填充是否符合要求（freq_control_id必填）
        std::string tu_expand_freq_control_id = tu_expand_freq_control_dict_res.freq_control_id();
        if (tu_expand_freq_control_id.size() != 0 &&
            tu_expand_freq_control_id != "\0" &&
            (tu_expand_freq_control_id == "winfoid" ||
             tu_expand_freq_control_id == "ideaid" ||
             tu_expand_freq_control_id == "planid" ||
             tu_expand_freq_control_id == "userid")) {
            curr_ctx->_tu_expand_freq_control_id = tu_expand_freq_control_id;
            CDEBUG_LOG("In tu_expand_freq_control_dict (UserCenterProcessModule) "
                       "tu_expand_freq_control_id[%s]",
                        tu_expand_freq_control_id.c_str());
        } else {
            CDEBUG_LOG("In tu_expand_freq_control_dict (UserCenterProcessModule) freq_control_id invalid");
            return -1;
        }

        // 词典time_interval填充（time_interval必睿瑄int32类型无需出错处理）
        curr_ctx->_tu_expand_time_interval = tu_expand_freq_control_dict_res.time_interval();
        CDEBUG_LOG("In tu_expand_freq_control_dict (UserCenterProcessModule) "
                   "tu_expand_time_interval[%u]",
                    curr_ctx->_tu_expand_time_interval);
                    
        // 确定词典查询无误后，设置标志位（初始值为false）
        curr_ctx->_is_use_tu_expand_freq_control = true;
        CDEBUG_LOG("FOUND: in tu_expand_freq_control_dict (UserCenterProcessModule) "
                         "tu[%s] cmatch_expand_size[%d] appsid_expand_size[%d] tu_expand_size[%d] "
                         "tu_expand_bes_freq_type[%u] freq_control_id[%s] time_interval[%u]",
                          tu, cmatch_expand_size, appsid_expand_size, tu_expand_size,
                          curr_ctx->_tu_expand_bes_freq_type, curr_ctx->_tu_expand_freq_control_id.c_str(),
                          curr_ctx->_tu_expand_time_interval);
    } else {
        CDEBUG_LOG("Not FOUND: in tu_expand_freq_control_dict (UserCenterProcessModule)");
        return -1;
    }
    return 0;
}

char CHANGSHANG_FREQ_CONTROL_DICT[] = "changshang_freq_control_dict";
int UserCenterProcessModule::parse_changshang_freq_control(
        im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    UserCenterProcessQueryCtx *curr_ctx = get_self_context(q_ctx);
    CHECK_WARNING_RETURN(curr_ctx != NULL);

    ThreadData& td = TD(q_ctx);
    aspreq_data_t* asp_req = &(td.aspreq_data);
    CHECK_WARNING_RETURN(asp_req != NULL);
    const char* tu = asp_req->chargelog[0].tu;
    // 判断tu（key）是否有效
    if (tu == NULL || tu[0] == '\0'){
        CDEBUG_LOG("In parse_changshang_freq_control (UserCenterProcessModule) tu invalid");
        return -1;
    }

    CDEBUG_LOG("Step in parse_changshang_freq_control (UserCenterProcessModule)");

    feedas::dict::ChangshangFreqControlDict dict_result;
    if (xbuiltin::RESULT_FOUND ==
            MDict::seek<CHANGSHANG_FREQ_CONTROL_DICT,
            dict::ChangshangFreqControlDict>(tu, &dict_result)) {

        // 判断词典changshang_bes_freq_type填充是否符合要求
        uint32_t changshang_bes_freq_type = dict_result.changshang_bes_freq_type();
        if (changshang_bes_freq_type == BesFreqTypeCmatch
              || changshang_bes_freq_type == BesFreqTypeTu
              || changshang_bes_freq_type == BesFreqTypeAppsid) {
            curr_ctx->_changshang_bes_freq_type = changshang_bes_freq_type;
            CDEBUG_LOG("In changshang_freq_control_dict (UserCenterProcessModule) changshang_bes_freq_type[%u]",
                        curr_ctx->_changshang_bes_freq_type);
        } else {
            CDEBUG_LOG("In changshang_freq_control_dict (UserCenterProcessModule) changshang_bes_freq_type invalid");
            return -1;
        }

        // 判断词典changshang_cmatch_expand填充是否符合要求（cmatch必填）
        int changshang_cmatch_expand_size = dict_result.changshang_cmatch_expand_size();
        if (changshang_cmatch_expand_size != 0) {
            std::vector<uint32_t> &changshang_cmatch_expand_list = curr_ctx->_changshang_cmatch_expand_list;
            for (int idx = 0; idx < changshang_cmatch_expand_size; ++idx) {
                uint32_t tmp_changshang_cmatch_expand = dict_result.changshang_cmatch_expand(idx);
                changshang_cmatch_expand_list.push_back(tmp_changshang_cmatch_expand);
                CDEBUG_LOG("In changshang_freq_control_dict (UserCenterProcessModule) "
                           "tu[%s] changshang_cmatch_expand[%d][%u]",
                            tu, idx, tmp_changshang_cmatch_expand);
            } 
        } else {
            CDEBUG_LOG("In changshang_freq_control_dict (UserCenterProcessModule) changshang_cmatch_expand invalid");
            return -1;
        }

        // 判断词典changshang_appsid_expand填充是否符合要求（选择不填时需用*代替）
        int changshang_appsid_expand_size = dict_result.changshang_appsid_expand_size();
        if (changshang_appsid_expand_size == 0) {
            CDEBUG_LOG("In changshang_freq_control_dict (UserCenterProcessModule) changshang_appsid_expand invalid");
            return -1;
        } else if (dict_result.changshang_appsid_expand(0) == "*") {
            // app_sid为*时，若changshang_bes_freq_type=2则非法
            if (curr_ctx->_changshang_bes_freq_type == BesFreqTypeAppsid) {
                CDEBUG_LOG("In changshang_freq_control_dict (UserCenterProcessModule) tu[%s] "
                           "changshang_appsid_expand NULL and changshang_bes_freq_type=2", tu);
                return -1;
            } else {
                CDEBUG_LOG("In changshang_freq_control_dict (UserCenterProcessModule) tu[%s] "
                           "changshang_appsid_expand NULL", tu);
            }
        } else {
            std::vector<std::string> &changshang_appsid_expand_list = curr_ctx->_changshang_appsid_expand_list;
            for (int idx = 0; idx < changshang_appsid_expand_size; ++idx) {
                std::string tmp_changshang_appsid_expand = dict_result.changshang_appsid_expand(idx);
                changshang_appsid_expand_list.push_back(tmp_changshang_appsid_expand);
                CDEBUG_LOG("In changshang_freq_control_dict (UserCenterProcessModule) "
                           "tu[%s] changshang_appsid_expand[%d][%s]",
                            tu, idx, tmp_changshang_appsid_expand.c_str());
            }
        }

        // 判断词典changshang_tu_expand填充是否符合要求（选择不填时需用*代替）
        int changshang_tu_expand_size = dict_result.changshang_tu_expand_size();
        if (changshang_tu_expand_size == 0) {
            CDEBUG_LOG("In changshang_freq_control_dict (UserCenterProcessModule) changshang_tu_expand invalid");
            return -1;
        } else if (dict_result.changshang_tu_expand(0) == "*") {
            // tu为*时，若changshang_bes_freq_type=1则非法
            if (curr_ctx->_changshang_bes_freq_type == BesFreqTypeTu) {
                CDEBUG_LOG("In changshang_freq_control_dict (UserCenterProcessModule) tu[%s] "
                           "changshang_tu_expand NULL and changshang_bes_freq_type=1", tu);
                return -1;
            } else {
                CDEBUG_LOG("In changshang_freq_control_dict (UserCenterProcessModule) tu[%s] "
                           "changshang_tu_expand NULL", tu);
            }
        } else {
            std::vector<std::string> &changshang_tu_expand_list = curr_ctx->_changshang_tu_expand_list;
            for (int idx = 0; idx < changshang_tu_expand_size; ++idx) {
                std::string tmp_changshang_tu_expand = dict_result.changshang_tu_expand(idx);
                changshang_tu_expand_list.push_back(tmp_changshang_tu_expand);
                CDEBUG_LOG("In changshang_freq_control_dict (UserCenterProcessModule) "
                           "tu[%s] changshang_tu_expand[%d][%s]",
                            tu, idx, tmp_changshang_tu_expand.c_str());
            } 
        } 

        // 词典time_interval填充（字段必填，uint32类型无需出错处理）
        curr_ctx->_changshang_upin_time_interval = dict_result.changshang_upin_time_interval();
        curr_ctx->_changshang_upin_userid_time_interval = dict_result.changshang_upin_userid_time_interval();
        curr_ctx->_changshang_upin_ideaid_time_interval = dict_result.changshang_upin_ideaid_time_interval();
        curr_ctx->_changshang_upin_planid_time_interval = dict_result.changshang_upin_planid_time_interval();
        curr_ctx->_changshang_upin_winfo_time_interval = dict_result.changshang_upin_winfo_time_interval();
        curr_ctx->_changshang_upin_title_time_interval = dict_result.changshang_upin_title_time_interval();
        curr_ctx->_changshang_upin_query_time_interval = dict_result.changshang_upin_query_time_interval();
        curr_ctx->_changshang_upin_subject_freq_time_interval =
            dict_result.changshang_upin_subject_freq_time_interval();
        CDEBUG_LOG("In changshang_freq_control_dict (UserCenterProcessModule) time_interval "
                   "upin[%u] userid[%u] ideaid[%u] planid[%u] winfo[%u] "
                   "title[%u] query[%u] subject[%u]",
                    curr_ctx->_changshang_upin_time_interval,
                    curr_ctx->_changshang_upin_userid_time_interval,
                    curr_ctx->_changshang_upin_ideaid_time_interval,
                    curr_ctx->_changshang_upin_planid_time_interval,
                    curr_ctx->_changshang_upin_winfo_time_interval,
                    curr_ctx->_changshang_upin_title_time_interval,
                    curr_ctx->_changshang_upin_query_time_interval,
                    curr_ctx->_changshang_upin_subject_freq_time_interval);

        // 确定词典查询无误后，设置标志位（初始值为false）
        curr_ctx->_is_use_changshang_freq_control = true;
        CDEBUG_LOG("found: in changshang_freq_control_dict (UserCenterProcessModule) "
                         "tu[%s] changshang_bes_freq_type[%u] "
                         "changshang_cmatch_expand_size[%d] "
                         "changshang_appsid_expand_size[%d] "
                         "changshang_tu_expand_size[%d] "
                         "time_interval: upin[%u] userid[%u] ideaid[%u] planid[%u] winfo[%u] "
                         "title[%u] query[%u] subject[%u]",
                          tu, curr_ctx->_changshang_bes_freq_type,
                          changshang_cmatch_expand_size, changshang_appsid_expand_size, changshang_tu_expand_size,
                          curr_ctx->_changshang_upin_time_interval,
                          curr_ctx->_changshang_upin_userid_time_interval,
                          curr_ctx->_changshang_upin_ideaid_time_interval,
                          curr_ctx->_changshang_upin_planid_time_interval,
                          curr_ctx->_changshang_upin_winfo_time_interval,
                          curr_ctx->_changshang_upin_title_time_interval,
                          curr_ctx->_changshang_upin_query_time_interval,
                          curr_ctx->_changshang_upin_subject_freq_time_interval);
    } else {
        CDEBUG_LOG("not found: in changshang_freq_control_dict (UserCenterProcessModule)");
        return -1;
    }
    return 0;
}

char BES_HIGH_QUALITY_ADVS_TU[] = "bes_high_quality_advs_tu";
int UserCenterProcessModule::make_usercenter_request(QueryContext* q_ctx,
        feed::usercenter::UserCenterRequest* usercenter_request) {
    if (q_ctx == NULL || usercenter_request == NULL) {
        CFATAL_LOG("q_ctx or usercenter request is null");
        return -1;
    }

    UserCenterProcessQueryCtx *curr_ctx = get_self_context(q_ctx);
    CHECK_WARNING_RETURN(curr_ctx != NULL);

    ThreadData& td = TD(q_ctx);
    aspreq_data_t* asp_req = &(td.aspreq_data);

    // set qid
    usercenter_request->set_qid(asp_req->qid_64);
    CDEBUG_LOG("set usercenter request searchid[%lu]", asp_req->qid_64);
    // set src_list
    int src_num = std::min(asp_req->src_num, MAX_SRC_NUM);
    for (int i = 0; i < src_num; ++i) {
        usercenter_request->add_src_list(asp_req->src_id[i]);
    }
    // cmd flow_type
    uint32_t src_id = asp_req->src_id[0];
    const SrcInfoDesc* src_info = PD()->get_src_info_conf(src_id);
    const SrcConf* src_conf = PD()->get_freq_control_src_conf(src_id);
    CHECK_STAT(src_info != NULL, -1, "src_info is null");
    CHECK_STAT(src_conf != NULL, -1, "src_conf is null");
    if (src_info->has_usercenter_cmd()) {
        usercenter_request->set_cmd(src_info->usercenter_cmd());
        CDEBUG_LOG("set usercenter request cmd[%u]", src_info->usercenter_cmd());
    }
    if (src_info->has_flow_type()) {
        usercenter_request->set_flow_type(src_info->flow_type());
        CDEBUG_LOG("set usercenter request flow_type[%lu]", src_info->flow_type());
    }

    // set cuid
    if (asp_req->mob_cuid[0] != 0) {
        usercenter_request->set_cuid(asp_req->mob_cuid);
        CDEBUG_LOG("set usercenter request cuid:%s", asp_req->mob_cuid);
    }

    // baidu id
    if (asp_req->baidu_id[0] != 0) {
        usercenter_request->set_baidu_id(asp_req->baidu_id);
        CDEBUG_LOG("set usercenter request baidu_id:%s", asp_req->baidu_id);
    }

    // device_id
    if (asp_req->device_id[0] != 0) {
        usercenter_request->set_device_id(asp_req->device_id);
        CDEBUG_LOG("set usercenter request devide_id:%s", asp_req->device_id);
    }

    // freq_cmatch_list
    uint32_t freq_src_size = src_conf->upin_dedup_src_size();
    CDEBUG_LOG("freq_control_conf src_id[%u] dedup_cmatch_size[%u]",
            src_id, freq_src_size);
    usercenter_request->clear_freq_cmatch_list();

    if (g_switches_on(changshang_freq_control)) {
        // 网盟流量厂商频控策略
        parse_changshang_freq_control(q_ctx);
    }

    if (g_switches_on(changshang_freq_control)
             && curr_ctx->_is_use_changshang_freq_control) {
        // 网盟流量厂商频控策略
        // 词典查询成功，向usercenter_request的freq_cmatch_list加入cmatch_expand
        uint32_t changshang_cmatch_expand_size = curr_ctx->_changshang_cmatch_expand_list.size();
        for (uint32_t idx = 0; idx < changshang_cmatch_expand_size; ++idx) {
            uint32_t cmatch_expand = curr_ctx->_changshang_cmatch_expand_list[idx];
            usercenter_request->add_freq_cmatch_list(cmatch_expand);
            CDEBUG_LOG("changshang_freq_control: add usercenter_request cmatch_expand[%u]", cmatch_expand);
        }
    } else if (g_switches_on(tu_expand_freq_control)) {
        // 切记将本cmatch填入tu_expand_freq_control_dict
        // 按tu扩展cmatchlist/appsidlist/tulist进行频控
        // 查询tu_expand_freq_control_dict词典，向Context添加对应值，查询成功则使用扩展频控逻辑
        parse_tu_expand_freq_control(q_ctx);
        if (curr_ctx->_is_use_tu_expand_freq_control) {
            // 词典查询成功，向usercenter_request的freq_cmatch_list加入新cmatch_expand
            uint32_t cmatch_expand_size = curr_ctx->_tu_expand_cmatch_expand_list.size();
            for (uint32_t cmatch_expand_idx = 0; cmatch_expand_idx < cmatch_expand_size; ++cmatch_expand_idx) {
                uint32_t cmatch_expand = curr_ctx->_tu_expand_cmatch_expand_list[cmatch_expand_idx];
                usercenter_request->add_freq_cmatch_list(cmatch_expand);
                CDEBUG_LOG("tu_expand_freq_control: add usercenter_request "
                                 "freq_cmatch_list cmatch_expand[%u]",
                                  cmatch_expand);
            }
        } else {
            // 词典查询失败，只添加原有cmatch
            if (freq_src_size < 1) {
                // set default freq_cmatch
                usercenter_request->add_freq_cmatch_list(asp_req->cmatch[0]);
                CDEBUG_LOG("add usercenter_request freq_cmatch_list cmatch[%u]", asp_req->cmatch[0]);
            }
            for (uint32_t i = 0; i < freq_src_size; ++i) {
                uint32_t cmatch = 0;
                if (get_cmatch_by_src(cmatch, src_conf->upin_dedup_src(i)) == 0) {
                    usercenter_request->add_freq_cmatch_list(cmatch);
                    CDEBUG_LOG("add usercenter_request freq_cmatch_list cmatch[%u]", cmatch);
                }
            }
        }
    } else {
        // 不使用扩展频控逻辑，只添加原有cmatch
        if (freq_src_size < 1) {
            // set default freq_cmatch
            usercenter_request->add_freq_cmatch_list(asp_req->cmatch[0]);
            CDEBUG_LOG("add usercenter_request freq_cmatch_list cmatch[%u]", asp_req->cmatch[0]);
        }
        for (uint32_t i = 0; i < freq_src_size; ++i) {
            uint32_t cmatch = 0;
            if (get_cmatch_by_src(cmatch, src_conf->upin_dedup_src(i)) == 0) {
                usercenter_request->add_freq_cmatch_list(cmatch);
                CDEBUG_LOG("add usercenter_request freq_cmatch_list cmatch[%u]", cmatch);
            }
        }
    }

    //
    if (g_switches_on(bes_use_high_quality_advs)) {
        if (xbuiltin::RESULT_FOUND == MDict::seek<BES_HIGH_QUALITY_ADVS_TU, dict::TuDict>
                   (td.aspreq_data.chargelog[0].tu)) {
            td.bes_high_quality_advs_info[BHQ_TU_HIT] = true; 
            CDEBUG_LOG("tu[%s] in BES_HIGH_QUALITY_ADVS_TU true", td.aspreq_data.chargelog[0].tu); 
        }
    }

    uint32_t show_list_size = src_conf->show_list_size();
    CDEBUG_LOG("freq_control_conf src_id[%u] show_list_size[%u]",
            src_id, show_list_size);
    usercenter_request->clear_show_cmatch_list();
    for (uint32_t idx = 0; idx < show_list_size; ++idx) {
        uint32_t cmatch = src_conf->show_list(idx);
        std::string async_showlist = PD()->global_params_conf->async_showlist();
        if (cmatch != 0 && td.bes_high_quality_advs_info[BHQ_TU_HIT]) {
            usercenter_request->add_show_cmatch_list(cmatch);
            CDEBUG_LOG("bes add usercenter_request show_cmatch_list cmatch[%u]", cmatch);
        } else {
            if (cmatch != 0 && asp_req->high_quality_async_pv_level == 1){
                usercenter_request->add_show_cmatch_list(cmatch);
                CDEBUG_LOG("add usercenter_request show_cmatch_list async_showlist  cmatch[%u]", cmatch);
            } else if (cmatch != 0 && asp_req->high_quality_async_pv_level != 1) {
                if (!is_src_in_config(async_showlist, cmatch)) {
                    usercenter_request->add_show_cmatch_list(cmatch);
                    CDEBUG_LOG("add usercenter_request show_cmatch_list cmatch[%u]", cmatch);
                }
            }
        }
    }
    if (g_switches_on(uc_agg_session_info)) {
        if (td.src_info != NULL) {
            const SrcParams& src_params = td.src_info->src_params();
            uint32_t session_cmatch_list_size = src_params.session_cmatch_list_size();
            CDEBUG_LOG("new src_conf src_id[%u] session_list_size[%u]",
                    src_id, session_cmatch_list_size);
            usercenter_request->clear_sess_cmatch_list();
            for (uint32_t idx = 0; idx < session_cmatch_list_size; ++idx) {
                uint32_t cmatch = src_params.session_cmatch_list(idx);
                if (cmatch != 0) {
                    usercenter_request->add_sess_cmatch_list(cmatch);
                    CDEBUG_LOG("new add usercenter_request session_cmatch_list cmatch[%u]", cmatch);
                }
                CDEBUG_LOG("lumeiyan cmatch[%u]", cmatch);
            }
        } else {
            const FeedSrcConf* src_conf = PD()->get_feed_src_conf(src_id);
            if (src_conf != NULL) {
                uint32_t session_cmatch_list_size = src_conf->session_cmatch_list_size();
                CDEBUG_LOG("feed_src_conf src_id[%u] session_list_size[%u]",
                        src_id, session_cmatch_list_size);
                usercenter_request->clear_sess_cmatch_list();
                for (uint32_t idx = 0; idx < session_cmatch_list_size; ++idx) {
                    uint32_t cmatch = src_conf->session_cmatch_list(idx);
                    if (cmatch != 0) {
                        usercenter_request->add_sess_cmatch_list(cmatch);
                        CDEBUG_LOG("add usercenter_request session_cmatch_list cmatch[%u]", cmatch);
                    }
                }
            }
        }
    }
    feed::usercenter::BesFreqSelect* bes_freq_select = usercenter_request->mutable_bes_freq_select(); 
    if (g_switches_on(changshang_freq_control)
            && curr_ctx->_is_use_changshang_freq_control) {
        // 网盟流量厂商频控策略
        // 词典查询成功，根据词典结果更改bes_freq_type，加入额外的appsid_expand及tu_expand
        uint32_t changshang_bes_freq_type = curr_ctx->_changshang_bes_freq_type;
        bes_freq_select->set_freq_type(changshang_bes_freq_type);
        CDEBUG_LOG("changshang_freq_control: set bes_freq_select[%u]", changshang_bes_freq_type);
        if (changshang_bes_freq_type == 1) {
            // 根据词典结果向bes_freq_select加入新tu_expand
            uint32_t changshang_tu_expand_size = curr_ctx->_changshang_tu_expand_list.size();
            for (uint32_t idx = 0; idx < changshang_tu_expand_size; ++idx) {
                std::string tu_expand = curr_ctx->_changshang_tu_expand_list[idx];
                bes_freq_select->add_tu(tu_expand.c_str());
                CDEBUG_LOG("changshang_freq_control: bes_freq_select add tu_expand[%s]", tu_expand.c_str());
            }
        } else if (changshang_bes_freq_type == 2) {
            // 根据词典结果向bes_freq_select加入新appsid_expand
            uint32_t changshang_appsid_expand_size = curr_ctx->_changshang_appsid_expand_list.size();
            for (uint32_t idx = 0; idx < changshang_appsid_expand_size; ++idx) {
                std::string appsid_expand = curr_ctx->_changshang_appsid_expand_list[idx];
                bes_freq_select->add_appsid(appsid_expand.c_str());
                CDEBUG_LOG("changshang_freq_control: bes_freq_select add appsid_expand[%s]", appsid_expand.c_str());
            }
        }
    } else if (g_switches_on(tu_expand_freq_control) && curr_ctx->_is_use_tu_expand_freq_control) {
        // 切记将本tu与appsid填入tu_expand_freq_control_dict
        // 根据词典结果更改freq_type，加入额外的appsid_expand及tu_expand
        uint32_t tu_expand_bes_freq_type = curr_ctx->_tu_expand_bes_freq_type;
        bes_freq_select->set_freq_type(tu_expand_bes_freq_type);
        CDEBUG_LOG("tu_expand_freq_control: set bes_freq_select[%u]", tu_expand_bes_freq_type);
        if (tu_expand_bes_freq_type == 1) {
            // 根据词典结果向bes_freq_select加入新tu_expand
            uint32_t tu_expand_size = curr_ctx->_tu_expand_tu_expand_list.size();
            for (uint32_t tu_expand_idx = 0; tu_expand_idx < tu_expand_size; ++tu_expand_idx) {
                std::string tu_expand = curr_ctx->_tu_expand_tu_expand_list[tu_expand_idx];
                bes_freq_select->add_tu(tu_expand.c_str());
                CDEBUG_LOG("tu_expand_freq_control: bes_freq_select add tu_expand[%s]", tu_expand.c_str());
            }
        } else if (tu_expand_bes_freq_type == 2) {
            // 根据词典结果向bes_freq_select加入新appsid_expand
            uint32_t appsid_expand_size = curr_ctx->_tu_expand_appsid_expand_list.size();
            for (uint32_t appsid_expand_idx = 0; appsid_expand_idx < appsid_expand_size; ++appsid_expand_idx) {
                std::string appsid_expand = curr_ctx->_tu_expand_appsid_expand_list[appsid_expand_idx];
                bes_freq_select->add_appsid(appsid_expand.c_str());
                CDEBUG_LOG("tu_expand_freq_control: bes_freq_select add appsid_expand[%s]", appsid_expand.c_str());
            }
        }
    } else {
        // 不使用扩展频控逻辑，只添加原有appsid和tu
	    bes_freq_select->set_freq_type(src_conf->bes_freq_type());
		int src_num = min(asp_req->src_num, MAX_SRC_NUM);
		for (int i = 0; i < src_num; ++i) {
			bes_freq_select->add_tu(asp_req->chargelog[i].tu);
			bes_freq_select->add_appsid(asp_req->chargelog[i].app_sid);
			CDEBUG_LOG("bes_freq_select add tu[%s] app_sid[%s] for chargelog[%d] src_id[%d]",
					   asp_req->chargelog[i].tu, asp_req->chargelog[i].app_sid, i, asp_req->src_id[i]);
		}
		CDEBUG_LOG("set bes_freq_select[%u]", bes_freq_select->freq_type());
    }
    usercenter_request->set_bes_level(asp_req->bes_stra.bes_level);
    if (td.asp_req_idl->has_from_router()
            && td.asp_req_idl->m_from_router()->has_router_fengsui_info()) {
        uint32_t fengsui_info_size = 0;
        const void* fengsui_info =
            td.asp_req_idl->m_from_router()->router_fengsui_info(&fengsui_info_size);
        if (fengsui_info) { 
            usercenter_request->set_fengsui_info((const char*)fengsui_info);
            usercenter_request->set_fengsui_info_size(fengsui_info_size);
            CDEBUG_LOG("fengsui_info[%s] fengsui_info_size[%u]",
                    (const char*)fengsui_info, fengsui_info_size);
        }
    }

    uint32_t dislike_cmatch_size = src_conf->dislike_cmatch_list_size();
    usercenter_request->clear_dislike_cmatch_list();
    for (uint32_t idx = 0; idx < dislike_cmatch_size; ++idx) {
        uint32_t cmatch = src_conf->dislike_cmatch_list(idx);
        if (cmatch != 0 ) {
            usercenter_request->add_dislike_cmatch_list(cmatch);
            CDEBUG_LOG("usercenter_request add dislike_cmatch_list cmatch[%u]", cmatch);
        }
    }

    if (g_switches_on(uc_funnel)) {
        usercenter_request->set_need_funnel_info(asp_req->need_funnel_info);
        CDEBUG_LOG("usercenter request add need_funnel_info[%d]", asp_req->need_funnel_info);
    }

    CDEBUG_LOG("usercenter_request[%s]", usercenter_request->DebugString().c_str());
    return 0;
}

void UserCenterProcessModule::set_usercenter_ovlexp(im::rpc::GSTRpcController* cntl,
        im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    CHECK_NULL_VOID(cntl);
    control_header::ovlexp_t * ovlexp_info = TD(q_ctx).ovlexp_info; 
    if (ovlexp_info != NULL && cntl != NULL) {
        size_t actual_size = ovlexp_info->save(TD(q_ctx).usercenter_ovlexp_buff,
                sizeof(TD(q_ctx).usercenter_ovlexp_buff));
        cntl->set_ovlexp_binary((void*)(TD(q_ctx).usercenter_ovlexp_buff), actual_size);
        if (ovlexp_info->module_params_size() > 0) {
            if (ovlexp_info->module_params(0).params_size() > 0) {
                CDEBUG_LOG("ovlexp params[0]: name[%s], value[%s], usercenter_ovlexp[%s]",
                        ovlexp_info->module_params(0).params(0).name(),
                        ovlexp_info->module_params(0).params(0).value(),
                        TD(q_ctx).usercenter_ovlexp_buff);
            }
        }
    } else {
        CDEBUG_LOG("set usercenter request ovlexp_info is null");
    }
}

int UserCenterProcessModule::parse_usercenter_response(QueryContext* q_ctx,
        feed::usercenter::UserCenterResponse* usercenter_response) {
    if (q_ctx == NULL || usercenter_response == NULL) {
        CFATAL_LOG("q_ctx or usercenter_response is NULL");
        return -1;
    }

    UserCenterProcessQueryCtx* curr_ctx = get_self_context(q_ctx);
    CHECK_WARNING_RETURN_REMIX(curr_ctx != NULL);
    curr_ctx->_usercenter_status = 
        usercenter_response->usercenter_status();
    if (curr_ctx->_usercenter_status != 0) {
        CWARNING_LOG("return usercenter_response error[%u]", curr_ctx->_usercenter_status);
        return -1;
    }

    // 解析频控session
    if (!g_switches_on(enable_freq_sess_intentserivce)
        && usercenter_response->has_freq_session()) {
        if (usercenter_response->freq_session().src_infos_size() > 0) {
            TD(q_ctx).is_uc_freq_succ = true;
        }
        if (parse_freq_session(q_ctx, &usercenter_response->freq_session()) == 0) {
            CDEBUG_LOG("parse_freq_session success");
            TD(q_ctx).is_uc_freq_succ = true;
        }
    }else{
        CDEBUG_LOG("usercenter_response doesn't have freq_session");
    }

    // 解析show session
    if (!g_switches_on(enable_show_sess_intentserivce)
        && usercenter_response->has_show_session() 
        && parse_asp_show_session(&(usercenter_response->show_session()), q_ctx) == 0) {
        if (TD(q_ctx).bes_high_quality_advs_info[BHQ_TU_HIT]) {
            bes_fill_show_set(q_ctx);
        } else {
            fill_show_set(q_ctx);
        }
    }

    if (!g_switches_on(enable_agg_sess_intentserivce)
        && g_switches_on(uc_agg_session_info)) {
        if (usercenter_response->has_agg_session_info()) {
            curr_ctx->_agg_session_info = usercenter_response->agg_session_info();
            CDEBUG_LOG("get agg_session_info success[%s]", curr_ctx->_agg_session_info.DebugString().c_str());
        }
    }

    // iqiyi user tag from uc
    if (g_switches_on(usercenter_get_iqiyi_user_tag)) {
        if (usercenter_response->offline_xbox_dicts().has_iqiyi_user_tag()) {
            curr_ctx->iqiyi_user_tag.CopyFrom(usercenter_response->offline_xbox_dicts().iqiyi_user_tag());
            CDEBUG_LOG("usercenter get iqiyi user tag succed. level_1[%s] level_2[%s] level_3[%s] level_4[%s]", 
            curr_ctx->iqiyi_user_tag.tag_level_1().c_str(),
            curr_ctx->iqiyi_user_tag.tag_level_2().c_str(),
            curr_ctx->iqiyi_user_tag.tag_level_3().c_str(),
            curr_ctx->iqiyi_user_tag.tag_level_4().c_str());
        }
    }

    // bes realtime total info from uc
    if (!g_switches_on(enable_agg_sess_intentserivce)
        && g_switches_on(uc_get_bes_realtime_total_profile)) {
        if (usercenter_response->has_bes_agg_info() && usercenter_response->bes_agg_info().has_bes_total_info()) {
            curr_ctx->_bes_realtime_total_info.CopyFrom(usercenter_response->bes_agg_info().bes_total_info());
            CDEBUG_LOG("usercenter get bes realtime total info succed. cmatch_total_info[%s] appsid_total_info[%s] tu_total_info[%s]",
                curr_ctx->_bes_realtime_total_info.cmatch_total_info().c_str(),
                curr_ctx->_bes_realtime_total_info.appsid_total_info().c_str(),
                curr_ctx->_bes_realtime_total_info.tu_total_info().c_str()
            );
        } else {
            CDEBUG_LOG("usercenter does not return bes realtime total info");
        }
    }

    // uas offline interests tags from uc
    if (usercenter_response->offline_xbox_dicts().has_uas_interests()) {
        curr_ctx->_uas_offline_interests.CopyFrom(usercenter_response->offline_xbox_dicts().uas_interests());
        CDEBUG_LOG("usercenter get uas offline interests succeed. level_2[%s] level_3[%s]", 
        curr_ctx->_uas_offline_interests.interest_level_2().c_str(),
        curr_ctx->_uas_offline_interests.interest_level_3().c_str());
    } else {
        CDEBUG_LOG("usercenter does not return uas offline interests");
    }
    
    // uas social relations from uc
    if (g_switches_on(uc_get_uas_social_relations)) {
        if (usercenter_response->offline_xbox_dicts().has_uas_social_relation()) {
            curr_ctx->_uas_social_relations.CopyFrom(usercenter_response->offline_xbox_dicts().uas_social_relation());
            CDEBUG_LOG("usercenter get uas social relations succeed. adj_level_1[%s]", 
            curr_ctx->_uas_social_relations.adj_level_1().c_str());
        } else {
            CDEBUG_LOG("usercenter does not return uas social relations");
        }
    }

    if (!g_switches_on(enable_bes_tag_intentserivce)) {
        if (usercenter_response->offline_xbox_dicts().bes_user_tags_size() > 0
                && PD()->global_params_conf->has_bes_target_tag_num_limit()) {
            uint32_t bes_target_tag_num_limit = PD()->global_params_conf->bes_target_tag_num_limit();
            uint32_t bes_user_tags_size = usercenter_response->offline_xbox_dicts().bes_user_tags_size(); 
            uint32_t bes_user_tags_len = std::min(bes_user_tags_size, bes_target_tag_num_limit);
            uint32_t shoubai_bes_overlap_ann_tag = 0;
            if (g_switches_on(enable_shoubai_bes_overlap_annq)) {
                shoubai_bes_overlap_ann_tag = PD()->global_params_conf->shoubai_bes_overlap_ann_tag();
            }
            for (uint32_t j = 0; j < bes_user_tags_len; ++j){
                TD(q_ctx).bes_target_tag_vec.push_back(usercenter_response->offline_xbox_dicts().bes_user_tags(j));
                CDEBUG_LOG("usercenter have bes_user_tag[%u] idx[%u]",
                        usercenter_response->offline_xbox_dicts().bes_user_tags(j), j);
                if (g_switches_on(enable_shoubai_bes_overlap_annq)) {
                    if (usercenter_response->offline_xbox_dicts().bes_user_tags(j) == shoubai_bes_overlap_ann_tag) {
                        TD(q_ctx).is_shoubai_bes_overlap_ann = true;
                        CDEBUG_LOG("is_shoubai_bes_overlap_ann is true, shoubai_bes_overlap_ann_tag[%u]",
                                shoubai_bes_overlap_ann_tag);
                    }
                }
            }
        }
        CDEBUG_LOG("usercenter bes_user_tag size[%u]", TD(q_ctx).bes_target_tag_vec.size());
    }

    //entity explore and exit
    if (!g_switches_on(enable_entity_intentserivce)
        && g_switches_on(entity_explore_and_exit) && usercenter_response->has_dislike_adv_agg_info()){
        if (parse_user_dislike_entity(q_ctx, &usercenter_response->dislike_adv_agg_info()) == 0) {
            CDEBUG_LOG("usercenter parse dislike entity succeed");
        }
    }

    return 0;
}

int UserCenterProcessModule::parse_user_dislike_entity(im::remix::QueryContext* q_ctx,
        const feed::usercenter::DislikeAdvAggInfo* dislike_entity) {
    CHECK_WARNING_RETURN(q_ctx != NULL && dislike_entity != NULL);
    ThreadData& td = TD(q_ctx);
    uint32_t entity_agg_size  = dislike_entity->dislike_adv_aggs_size();
    uint32_t entity_total_num = 0;
    uint32_t entity_num = 0;
    uint32_t state = 0;
    for (uint32_t i = 0; i < entity_agg_size; ++i){
        feed::usercenter::DislikeAdvAgg add_entity_list = dislike_entity->dislike_adv_aggs(i);
        if(add_entity_list.cmatch() != 0)
            continue;
        for (uint32_t j = 0; j < add_entity_list.dislike_adv_agg_items_size(); ++j){
            if (entity_total_num > ENTITY_EXPLORE_AND_EXIT_MAX_NUM_TOTAL){
                state = 1;
                break;
            }
            ++entity_total_num;
            feed::usercenter::DislikeAdvAggItem* entity_item = add_entity_list.mutable_dislike_adv_agg_items(j);
            if (NULL == entity_item)
                continue;
            uint64_t last_eshow_time = entity_item->last_eshow_time();
            uint32_t eshows = entity_item->eshows();
            std::string key = entity_item->key();
            std::vector<std::string> temp_vector;
            base::StringSplitter sp(key.c_str(), '_'); 
            while (sp) {
                std::string field1(sp.field(), sp.length());
                temp_vector.push_back(field1);
                ++sp;
            }
            if (temp_vector.size() != 2){
                continue;
            }
            try {
                uint32_t type  = boost::lexical_cast<uint32_t>(temp_vector[0].c_str());
                if (EXPLORE_KEY_TYPE_ENTITY != type)
                    continue;
                if (entity_num > ENTITY_EXPLORE_AND_EXIT_MAX_NUM){
                    state = 1;
                    break;
                }
                ++entity_num;
            } catch (const boost::bad_lexical_cast &e) {
                CWARNING_LOG("entity explore and exit exception:%s", e.what());
                continue;
            }
            
            std::string entity = temp_vector[1];
            
            CDEBUG_LOG("ready to add entity %s", entity_item->ShortDebugString().c_str());
            if (g_switches_on(reapeated_entity_eshow_to_ue_loss)) {
                uint64_t entity_sign = get_creat_sign64(entity.c_str());
                TD(q_ctx).entity_sign_eshow_times[entity_sign] = eshows;
                CDEBUG_LOG("entity_sign_eshow_times add entity [%s] entity_sign [%lu], eshows[%u]",
                        entity.c_str(), entity_sign, eshows);
            }

            uint64_t time_interval_entity = 0;
            time_interval_entity = get_entity_dedup_time_interval(eshows);
            CDEBUG_LOG("usercenter add entity time_interval_entity %u", time_interval_entity);
            if (g_switches_on(top_entity_zhuida)){
                time_interval_entity = get_entity_dedup_time_interval(eshows, entity);
            }
            uint64_t cur_time = TD(q_ctx).feedas_cur_time;
            if (cur_time < (last_eshow_time + time_interval_entity)){
                if (td.ue_related_filt_info_table.find(ENTITY_EXPLORE_AND_EXIT_TYPE) == 
                            td.ue_related_filt_info_table.end()) {
                    std::vector<std::string> filter_tags;
                    td.ue_related_filt_info_table[ENTITY_EXPLORE_AND_EXIT_TYPE] = filter_tags;
                } 
                uint64_t entity_sign = get_creat_sign64(entity.c_str());
                td.ue_related_filt_info_table[ENTITY_EXPLORE_AND_EXIT_TYPE].push_back(std::to_string(entity_sign));
                CDEBUG_LOG("usercenter add entity type[%u] entity [%s] entity_sign [%lu]",
                        ENTITY_EXPLORE_AND_EXIT_TYPE, entity.c_str(), entity_sign);
                if (g_switches_on(entity_zhuida_state)) {
                    td._zhuida_state_map[entity] = last_eshow_time + time_interval_entity;
                    CDEBUG_LOG("usercenter add zhuida_state to cache entity [%s] timestamp [%u]", 
                               entity.c_str(), td._zhuida_state_map[entity]);
                }
            }

            uint32_t user_intention_short_zhuida_eshow_limit = PD()->global_params_conf->user_intention_short_zhuida_eshow_limit();
            uint32_t user_intention_short_zhuida_seconds_delta = PD()->global_params_conf->user_intention_short_zhuida_seconds_delta();
            if (eshows > user_intention_short_zhuida_eshow_limit && cur_time - last_eshow_time < user_intention_short_zhuida_seconds_delta) {
                UserIntentionItem short_zhuida_item;
                short_zhuida_item.entity = entity;
                // eshows赋值给float show有NaN风险，临时用click_timestamp替代，不影响逻辑
                short_zhuida_item.click_timestamp = eshows;
                short_zhuida_item.show_timestamp = last_eshow_time;
                td.user_intention_short_zhuida_list.emplace_back(short_zhuida_item);
                CDEBUG_LOG("add user intention short zhuida: entity[%s] show[%u] show_timestamp[%llu]", 
                                 entity.c_str(), eshows, last_eshow_time);
            }
        }
        if (state == 1){
            break;
        }
    }

    CDEBUG_LOG("getting the user intention short zhuida list finished: [%u] items were added", td.user_intention_short_zhuida_list.size());
    std::sort(td.user_intention_short_zhuida_list.begin(), td.user_intention_short_zhuida_list.end(), user_intention_short_zhuida_cmp);

    return 0;
}

int UserCenterProcessModule::get_entity_dedup_time_interval(uint32_t eshows, string entity){
    uint32_t explore_num = entity_explore_num(eshows);
    if (g_switches_on(top_entity_zhuida)){
        explore_num = entity_explore_num(eshows, entity);
    }
    uint64_t max_exit_interval = PD()->global_params_conf->entity_exit_max_time();
    uint64_t base_exit_interval = PD()->global_params_conf->entity_exit_base_time(); 
    uint64_t time_interval = 0;
    CDEBUG_LOG("entity time explore num %u, max_interval %u base_interval %u",explore_num, max_exit_interval, base_exit_interval);
    if (explore_num < 1){
        CDEBUG_LOG("explore equel 0, time interval = 0");
        return time_interval;
    } else {
        time_interval = base_exit_interval;
        for (uint32_t i = 0; i < explore_num - 1; ++i){
            if (time_interval >= max_exit_interval){
                CDEBUG_LOG("entity exit time interval max");
                return max_exit_interval;
            }
            time_interval *= 2;
        }
        if (time_interval >= max_exit_interval)
            return max_exit_interval;
        return time_interval;
    }
}

int UserCenterProcessModule::get_entity_dedup_time_interval(uint32_t eshows){
    uint32_t explore_num = entity_explore_num(eshows);
    uint64_t max_exit_interval = PD()->global_params_conf->entity_exit_max_time();
    uint64_t base_exit_interval = PD()->global_params_conf->entity_exit_base_time(); 
    uint64_t time_interval = 0;
    CDEBUG_LOG("entity time explore num %u, max_interval %u base_interval %u",explore_num, max_exit_interval, base_exit_interval);
    if (explore_num < 1){
        CDEBUG_LOG("explore equel 0, time interval = 0");
        return time_interval;
    } else {
        time_interval = base_exit_interval;
        for (uint32_t i = 0; i < explore_num - 1; ++i){
            if (time_interval >= max_exit_interval){
                CDEBUG_LOG("entity exit time interval max");
                return max_exit_interval;
            }
            time_interval *= 2;
        }
        if (time_interval >= max_exit_interval)
            return max_exit_interval;
        return time_interval;
    }
}

int UserCenterProcessModule::get_entity_dedup_time_interval(uint32_t eshows, im::remix::QueryContext* q_ctx){
    uint32_t explore_num = entity_explore_num(eshows, q_ctx);
    uint64_t max_exit_interval = PD()->global_params_conf->entity_exit_max_time();
    uint64_t base_exit_interval = PD()->global_params_conf->entity_exit_base_time(); 
    uint64_t time_interval = 0;
    CDEBUG_LOG("entity time explore num %u, max_interval %u base_interval %u",explore_num, max_exit_interval, base_exit_interval);
    if (explore_num < 1){
        CDEBUG_LOG("explore equel 0, time interval = 0");
        return time_interval;
    } else {
        time_interval = base_exit_interval;
        for (uint32_t i = 0; i < explore_num - 1; ++i){
            if (time_interval >= max_exit_interval){
                CDEBUG_LOG("entity exit time interval max");
                return max_exit_interval;
            }
            time_interval *= 2;
        }
        if (time_interval >= max_exit_interval)
            return max_exit_interval;
        return time_interval;
    }
    return time_interval;
}

char TOP_ENTITY_ZHUIDA[] = "top_entity_zhuida";
int UserCenterProcessModule::entity_explore_num(uint32_t eshows, string entity){
    uint32_t explore_num = 0;
    uint32_t explore_min_num = PD()->global_params_conf->entity_explore_min_num();
    uint32_t explore_base_num = PD()->global_params_conf->entity_explore_base_num();
    uint32_t explore_max_times = PD()->global_params_conf->entity_explore_max_times();
    CDEBUG_LOG("entity time explore min_num %u, base_num %u max_times %u",explore_min_num, explore_base_num, explore_max_times);
    if (g_switches_on(top_entity_zhuida)) {
        feedas::dict::TopEntityZhuida top_entity_zhuida;
        if (xbuiltin::RESULT_FOUND == MDict::seek<TOP_ENTITY_ZHUIDA>(entity.c_str(), &top_entity_zhuida)){
            explore_base_num = top_entity_zhuida.thr();
            explore_min_num = top_entity_zhuida.min_num();
        }
        CDEBUG_LOG("entity explore base num from dict %u", explore_base_num);
        CDEBUG_LOG("entity explore min num from dict %u", explore_min_num);
    }
    if (eshows < explore_base_num){ 
        CDEBUG_LOG("eshows less than base num, no exit");
        return 0;
    }else{
        uint32_t total_num = explore_base_num;
        uint32_t i = 0;
        for (i = 1; i < explore_max_times; ++i){
            uint32_t num = explore_base_num/(i + 1);
            if (num < explore_min_num){
                num = explore_min_num;
                CDEBUG_LOG("entity explore num min");
            }
            if ((total_num <= eshows) && (eshows < (total_num + num))){
                CDEBUG_LOG("entity explore num t [%u]", i);
                return i;
            }
            total_num += num; 
        }
        CDEBUG_LOG("entity explore num max");
        return explore_max_times;
    }
}

int UserCenterProcessModule::entity_explore_num(uint32_t eshows){
    uint32_t explore_num = 0;
    uint32_t explore_min_num = PD()->global_params_conf->entity_explore_min_num();
    uint32_t explore_base_num = PD()->global_params_conf->entity_explore_base_num();
    uint32_t explore_max_times = PD()->global_params_conf->entity_explore_max_times();
    CDEBUG_LOG("entity time explore min_num %u, base_num %u max_times %u",explore_min_num, explore_base_num, explore_max_times);
    if (eshows < explore_base_num){ 
        CDEBUG_LOG("eshows less than base num, no exit");
        return 0;
    }else{
        uint32_t total_num = explore_base_num;
        uint32_t i = 0;
        for (i = 1; i < explore_max_times; ++i){
            uint32_t num = explore_base_num/(i + 1);
            if (num < explore_min_num){
                num = explore_min_num;
                CDEBUG_LOG("entity explore num min");
            }
            if ((total_num <= eshows) && (eshows < (total_num + num))){
                CDEBUG_LOG("entity explore num t [%u]", i);
                return i;
            }
            total_num += num; 
        }
        CDEBUG_LOG("entity explore num max");
        return explore_max_times;
    }
}

int UserCenterProcessModule::entity_explore_num(uint32_t eshows, im::remix::QueryContext* q_ctx){
    uint32_t explore_num = 0;
    uint32_t explore_min_num = PD()->global_params_conf->entity_explore_min_num();
    uint32_t explore_base_num = PD()->global_params_conf->entity_explore_base_num();
    uint32_t explore_max_times = PD()->global_params_conf->entity_explore_max_times();
    CDEBUG_LOG("entity time explore min_num %u, base_num %u max_times %u",explore_min_num, explore_base_num, explore_max_times);
    if (eshows < explore_base_num){ 
        CDEBUG_LOG("eshows less than base num, no exit");
        return 0;
    }else{
        uint32_t total_num = explore_base_num;
        uint32_t i = 0;
        for (i = 1; i < explore_max_times; ++i){
            uint32_t num = explore_base_num/(i + 1);
            if (num < explore_min_num){
                num = explore_min_num;
                CDEBUG_LOG("entity explore num min");
            }
            if ((total_num <= eshows) && (eshows < (total_num + num))){
                CDEBUG_LOG("entity explore num t [%u]", i);
                return i;
            }
            total_num += num; 
        }
        CDEBUG_LOG("entity explore num max");
        return explore_max_times;
    }
    return 0;
}

int UserCenterProcessModule::parse_freq_session(im::remix::QueryContext* q_ctx,
        const feed::usercenter::FreqFeedSessionDict* freq_session) {
    CHECK_WARNING_RETURN(q_ctx != NULL && freq_session != NULL);
    UserCenterProcessQueryCtx* curr_ctx = get_self_context(q_ctx);
    CHECK_WARNING_RETURN(curr_ctx != NULL);

    ThreadData& td = TD(q_ctx);
    aspreq_data_t* asp_req = &(td.aspreq_data);
    CHECK_WARNING_RETURN(asp_req != NULL);
    
    uint32_t src_id = asp_req->src_id[0];
    const SrcConf* src_conf = PD()->get_freq_control_src_conf(src_id);
    CHECK_WARNING_RETURN(src_conf != NULL);

    curr_ctx->_freq_session.Clear();
    uint32_t src_infos_num = freq_session->src_infos_size();
    CDEBUG_LOG("the size of freq_session is %u", src_infos_num);
    
    for (uint32_t i = 0; i < src_infos_num; ++i) {
        feed::usercenter::SrcInfo* add_src_info = curr_ctx->_freq_session.add_src_infos();
        CHECK_FATAL_RETURN(add_src_info);
        *add_src_info = freq_session->src_infos(i);
        for (uint32_t j = 0; j < add_src_info->advs_size(); ++j) {
            feed::usercenter::Adv* adv = add_src_info->mutable_advs(j);
            if (adv->has_subject_sign()) {
                bsl::string str_temp;
                str_temp.clear();
                str_temp.appendf("%lu", adv->subject_sign());
                adv->set_subject(str_temp.c_str());
                CDEBUG_LOG("subject_sign[%lu] trans to subject[%s]",
                        adv->subject_sign(), adv->subject().c_str());
            }
			uint32_t is_low_quality_control = 0;
			if (src_conf->has_is_low_quality_control()) {
				is_low_quality_control = src_conf->is_low_quality_control();
				CDEBUG_LOG("src_id[%u] is_low_quality_control[%u]",
						asp_req->src_id[0], is_low_quality_control);
			}   
			if (is_low_quality_control && adv->has_is_click() && adv->is_click()) {
				curr_ctx->_freq_click_cnt++;
				CDEBUG_LOG("[%s] click_cnt[%u]",asp_req->mob_cuid, curr_ctx->_freq_click_cnt);
			}
            if (g_switches_on(enable_uc_clk_unitid)) {
                if (adv->has_is_click() && adv->is_click() && adv->has_unitid()) {
                    uint64_t unitid = adv->unitid();
                    CDEBUG_LOG("the clicked unitid [%u] from usercenter", unitid);
                    td.clk_unitid_set.insert(to_string(unitid));
                }
            }
        }
    }

    if (freq_session->has_pv_nums()) {
        curr_ctx->_freq_session_pv_nums = freq_session->pv_nums();
        CDEBUG_LOG("freq_session pv_nums is %d", freq_session->pv_nums());
    }
    return 0;
}

int UserCenterProcessModule::parse_asp_show_session(
        const feed::usercenter::ShowSession* show_session,
        im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx != NULL && show_session != NULL);
    UserCenterProcessQueryCtx *curr_ctx = get_self_context(q_ctx);
    CHECK_WARNING_RETURN(curr_ctx != NULL);

    curr_ctx->_asp_show_session.Clear();
    uint32_t show_adv_size = show_session->show_adv_size();
    CDEBUG_LOG("show_session size[%u]", show_adv_size);
    for (uint32_t idx = 0; idx < show_adv_size; ++idx) {
        feed::usercenter::ShowAdv *show_adv = 
            curr_ctx->_asp_show_session.add_show_adv();
        *show_adv = show_session->show_adv(idx);
    }

    return 0;
}

int UserCenterProcessModule::fill_dedup_set(
        std::map<bsl::string, uint32_t> &dedup_table,
        uint32_t dedup_freq, uint32_t max_dedup_set_size,
        std::set<bsl::string> &word_dedup_set) {
    if (max_dedup_set_size <= 0) {
        CDEBUG_LOG("max_dedup_set_size[%u] <= 0", max_dedup_set_size);
        return 0;
    }

    std::vector<WordItem> words_list;
    for (std::map<bsl::string, uint32_t>::iterator it = dedup_table.begin();
            it != dedup_table.end(); ++it) {
        const char* word = it->first.c_str();
        uint32_t freq = it->second;
        if (freq < dedup_freq) {
            CDEBUG_LOG("word[%s] freq[%u] < dedup_freq[%u] continue", 
                word, freq, dedup_freq);
            continue;
        }
        words_list.push_back(WordItem(word, freq));
    }

    std::sort(words_list.begin(), words_list.end(), std::greater<WordItem>());
    uint32_t set_size = 0;
    for (std::vector<WordItem>::iterator it = words_list.begin();
            it != words_list.end() && set_size < max_dedup_set_size; ++it) {
        word_dedup_set.insert(it->word.c_str());
        CDEBUG_LOG("word[%s] freq[%u] insert", it->word.c_str(), it->freq);
        ++set_size;
    }

    return 0;
}

int UserCenterProcessModule::fill_dedup_set_prepare(im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    UserCenterProcessQueryCtx* curr_ctx = get_self_context(q_ctx);
    CHECK_WARNING_RETURN(curr_ctx != NULL);
    const feed::usercenter::FreqFeedSessionDict& freq_session = curr_ctx->_freq_session;
    uint32_t src_infos_size = freq_session.src_infos_size();
    
    CDEBUG_LOG("src_infos_size=[%u]", src_infos_size);

    bsl::string key;
    for (uint32_t i = 0; i < src_infos_size; ++i) {
        const feed::usercenter::SrcInfo& src_info = freq_session.src_infos(i);
        uint32_t cmatch = src_info.cmatch();
        if (!cmatch) {
            continue;
        }
        uint32_t advs_size = src_info.advs_size();
        for (uint32_t j = 0; j < advs_size; ++j) {
            const feed::usercenter::Adv &adv = src_info.advs(j);
            if (!adv.has_ideaid()) {
                continue;
            }
            key.clear();
            key.appendf("%u%lu", cmatch, adv.ideaid());
            if (adv.has_duration()) {
                // 填充 expose_duration
                curr_ctx->_uc_ideaid_to_duration_map.insert(
                        std::pair<uint64_t,uint64_t>(adv.ideaid(), adv.duration()));
                curr_ctx->_uc_ideaid_to_duration_map_v2.insert(
                        std::pair<std::string, uint64_t>(key.c_str(), adv.duration()));
                CDEBUG_LOG("uc_ideaid_to_duration_map insert ideaid[%lu] duration[%lu] "
                        "from cmatch[%u] src_inf[%u] adv[%u]",
                        adv.ideaid(), adv.duration(), cmatch, i, j);
                CDEBUG_LOG("uc_ideaid_to_duration_map_v2 insert key[%s] duration[%lu] "
                        "from cmatch[%u] src_inf[%u] adv[%u]",
                        key.c_str(), adv.duration(), cmatch, i, j);
            }
            if (adv.has_eshow_ratio()) {
                // 填充 eshow_ratio
                if (!g_switches_on(uc_ideaid_to_eshow_ratio_fix)) {
                    curr_ctx->_uc_ideaid_to_eshow_ratio_map.insert(
                            std::pair<std::string, float>(key.c_str(), adv.eshow_ratio()));
                    CDEBUG_LOG("uc_ideaid_to_eshow_ratio_map insert key[%s] eshow_ratio[%.2f] "
                            "from cmatch[%u] src_inf[%u] adv[%u]",
                            key.c_str(), adv.eshow_ratio(), cmatch, i, j);
                } else if (cmatch != 545) {
                    curr_ctx->_uc_ideaid_to_eshow_ratio_map.insert(
                            std::pair<std::string, float>(key.c_str(), adv.eshow_ratio()));
                }
            }
            if (adv.has_slot_duration()) {
                // 填充 expose_slot_duration
                curr_ctx->_uc_ideaid_to_slot_duration_map.insert(
                        std::pair<std::string, std::string>(key.c_str(), adv.slot_duration()));
                CDEBUG_LOG("uc_ideaid_to_slot_duration_map insert key[%s] slot_duration[%s] "
                        "from cmatch[%u] src_inf[%u] adv[%u]",
                        key.c_str(), adv.slot_duration().c_str(), cmatch, i, j);
            }
        }

    }
    CDEBUG_LOG("uc_ideaid_to_duration_map size[%u]", curr_ctx->_uc_ideaid_to_duration_map.size());
    CDEBUG_LOG("uc_ideaid_to_duration_map_v2 size[%u]", curr_ctx->_uc_ideaid_to_duration_map_v2.size());
    CDEBUG_LOG("uc_ideaid_to_eshow_ratio_map size[%u]", curr_ctx->_uc_ideaid_to_eshow_ratio_map.size());
    CDEBUG_LOG("uc_ideaid_to_slot_duration_map size[%u]", curr_ctx->_uc_ideaid_to_slot_duration_map.size());
    return 0;
}

char USER_TAG_BASED_TRADE_ESHOW_RATIO_DICT[] = "user_tag_based_trade_eshow_ratio_dict";
int UserCenterProcessModule::fill_eshow_trade_ratio_control_set(im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    UserCenterProcessQueryCtx* curr_ctx = get_self_context(q_ctx);
    CHECK_WARNING_RETURN(curr_ctx != NULL);
    UpinProcessQueryCtx* upin_ctx =
        dynamic_cast<UpinProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, UpinProcessModule));
    CHECK_WARNING_RETURN(upin_ctx != NULL);
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    uint32_t src_id = aspreq_data.src_id[0];
    const SrcConf* src_conf = PD()->get_freq_control_src_conf(src_id);
    if (NULL == src_conf) {
        CWARNING_LOG("src_id[%u] search freq_control_conf fail", src_id);
        return -1;
    }
    std::map<uint32_t, uint32_t> history_trade_count_map;
    std::vector<ShownAdTradeInfo>& shown_ad_trade_info = curr_ctx->_shown_ad_trade_info_list;

    if (!g_switches_on(dislike_trade_filter)) {
        if (shown_ad_trade_info.empty()) {
            CDEBUG_LOG("no history info");
            return 0;
        }
        CDEBUG_LOG("run dislike strategy when no history info");
    }
    for (std::vector<ShownAdTradeInfo>::iterator it = shown_ad_trade_info.begin();
            it != shown_ad_trade_info.end(); it++) {
        uint32_t trade = (*it).trade_id/100;
        history_trade_count_map[trade]++;
        CDEBUG_LOG("histroy trade count trade[%u]", trade);
    }
    const char* user_trade2_eshow_ratio_control_list = src_conf->user_trade2_eshow_ratio_control_list().c_str();
    int err = str_to_int_set(user_trade2_eshow_ratio_control_list, ',', upin_ctx->_upin_trade2_eshow_ratio_control_set);
    if (0 != err) {
        return 0;
    }
    
    if (upin_ctx->_upin_trade2_eshow_ratio_control_set.empty()) {
        CDEBUG_LOG("no conf trade info");
        return 0;
    }

    if (td._user_tag_of_trade2_set.empty()) {
        CDEBUG_LOG("no user tag and trade info");
        return 0;
    }

    for (std::set<std::string>::iterator it = td._user_tag_of_trade2_set.begin(); 
           it != td._user_tag_of_trade2_set.end(); it++) {
        std::string trade_tag_info = *it;
        if (trade_tag_info.length() < 4) {
            CDEBUG_LOG("trade info loss %s", trade_tag_info.c_str());
            continue;
        }
        std::string trade_and_tag = trade_tag_info.substr(0,4);
        try {
            uint32_t trade_tag = boost::lexical_cast<uint32_t>(trade_and_tag);
            uint32_t trade = trade_tag/100;
            uint32_t user_tag = trade_tag % 100;
            CDEBUG_LOG("trade[%u] tag[%u] info", trade, user_tag);

            if (!g_switches_on(dislike_trade_filter)) {
                if (history_trade_count_map.find(trade)
                        == history_trade_count_map.end()) {
                    CDEBUG_LOG("trade not in history eshow[%u]" , trade);
                    continue;
                }
                CDEBUG_LOG("run dislike strategy when trade not in history eshow");
            }

            float ratio_thr = 0.0;
            feedas::dict::UserTagBasedTradeEshowRatioDict user_tag_based_trade_eshow_ratio_rlt;
            if (xbuiltin::RESULT_FOUND == MDict::seek<USER_TAG_BASED_TRADE_ESHOW_RATIO_DICT>(user_tag,
                        &user_tag_based_trade_eshow_ratio_rlt)) {
                ratio_thr = user_tag_based_trade_eshow_ratio_rlt.ratio();
                CDEBUG_LOG("user tag[%u] and ratio thr[%.2f] ", user_tag, ratio_thr);
            }
            else {
                CDEBUG_LOG("user tag[%u] not in dict", user_tag);
                continue;
            }
            const double EPSILON = 1e-9;
            float eshow_ratio = 0.0;
            if (!g_switches_on(dislike_trade_filter)) {
                if (shown_ad_trade_info.size() == 0) {
                    CDEBUG_LOG("shown info size 0");
                    continue;
                }
            }

            if (g_switches_on(dislike_trade_filter)) {
                if (shown_ad_trade_info.size() != 0) {
                    eshow_ratio = float(history_trade_count_map[trade]) / float(shown_ad_trade_info.size()) ;
                }
                CDEBUG_LOG("compute eshow_ratio [%.2f]", eshow_ratio);
            } else {
                eshow_ratio = float(history_trade_count_map[trade]) / float(shown_ad_trade_info.size()) ; 
            }

            if ((eshow_ratio < ratio_thr) && fabs(eshow_ratio-ratio_thr) >= EPSILON ) {
                CDEBUG_LOG("eshow ratio under control eshow_ratio[%.2f] eshow_thr[%.2f]",
                        eshow_ratio, ratio_thr);
                continue;
            }
            else {
                for (std::set<uint32_t>::iterator it 
                        = upin_ctx->_upin_trade2_eshow_ratio_control_set.begin();
                    it != upin_ctx->_upin_trade2_eshow_ratio_control_set.end(); it++) {
                    if ((*it)/100 == trade) {
                        if (g_switches_on(ue_related_filter)) {
                            uint32_t filter_type = 0;
                            static const uint32_t FILTER_TRADE_MAX_LEN = 32;
                            char filter_trade[FILTER_TRADE_MAX_LEN] = {0};
                            int ret_value = 0;
                            ret_value = snprintf(filter_trade, FILTER_TRADE_MAX_LEN, "%u", (*it));
                            if (ret_value >= sizeof(filter_trade) || ret_value < 0){
                                CWARNING_LOG("filter trade size is more than [%u]", sizeof(filter_trade));
                            } else {
                                if (user_tag <= GAME_ESHOW_CONTROL_MAX_VALUE) {
                                    filter_type = CUID_LEVEL_BASED_ESHOW_CONTROL_TYPE;
                                } else if (user_tag <= DISLIKE_TRADE_EHSOW_CONTROL_MAX_VALUE) {
                                    filter_type = DISLIKE_TRADE_ESHOW_CONTROL_TYPE;
                                }
                                if (td.ue_related_filt_info_table.find(filter_type) == 
                                        td.ue_related_filt_info_table.end()) {
                                    std::vector<std::string> filter_tags;
                                    td.ue_related_filt_info_table[filter_type] = filter_tags;
                                }
                                td.ue_related_filt_info_table[filter_type].push_back(filter_trade);
                                CDEBUG_LOG("user preferce freq control add new type[%u] and trade [%s]" ,
                                        filter_type, filter_trade);
                            }
                         } else {
                            curr_ctx->_upin_trade2_dedup_set.insert((*it));
                            CDEBUG_LOG("user preferce freq control add new trade [%u]" , (*it));
                        }
                    }
                }
            }
        } catch (const boost::bad_lexical_cast &e) {
            CFATAL_LOG("exception:%s", e.what());
            continue;
        }
    }
    return 0;
}

int UserCenterProcessModule::fill_freq_control_trade_set(im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    UserCenterProcessQueryCtx* curr_ctx = get_self_context(q_ctx);
    CHECK_WARNING_RETURN(curr_ctx != NULL);
    UpinProcessQueryCtx* upin_ctx =
        dynamic_cast<UpinProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, UpinProcessModule));
    CHECK_WARNING_RETURN(upin_ctx != NULL);
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    uint32_t src_id = aspreq_data.src_id[0];
    const SrcConf* src_conf = PD()->get_freq_control_src_conf(src_id);
    std::set<uint32_t>& history_trade_set_for_user_pref = curr_ctx->_history_trade2_set_for_user_prefe_fq_ctrol;
    const char* user_pref_trade2_control_list = src_conf->user_pref_trade2_control_list().c_str();
    int err = str_to_int_set(user_pref_trade2_control_list, ',', upin_ctx->_upin_user_pref_trade2_control_set);
    if (0 != err) {
        CFATAL_LOG("src_id[%u] search freq_control_conf for trade2_control_list fail", src_id);
    }
    for (std::set<uint32_t>::iterator it = history_trade_set_for_user_pref.begin(); 
           it != history_trade_set_for_user_pref.end(); it++) {
        uint32_t trade2 = *it;
        if (td.user_preference_not_trade_set.find(trade2)
                    == td.user_preference_not_trade_set.end()) {
            CDEBUG_LOG("trade not in user prfer[%u]" , trade2);
            continue;
        }
        if (g_switches_on(user_preference_game_trade2_freq_control_only) 
                && (upin_ctx->_upin_user_pref_trade2_control_set.find(trade2)
                    == upin_ctx->_upin_user_pref_trade2_control_set.end())) {
            CDEBUG_LOG("trade not in user pref control list[%u]" , trade2);
            continue;
        }
        curr_ctx->_upin_trade2_dedup_set.insert(trade2);
        CDEBUG_LOG("user preferce freq control add new trade [%u]" , trade2);
    }
    return 0;
}

char REFRESH_STATE_RANK_TRUEVIEW_TIME_DICT[] = "refresh_state_rank_trueview_time_dict";
char REFRESH_STATE_POS_RANK_TRUEVIEW_TIME_DICT[] = "refresh_state_pos_rank_trueview_time_dict";
int UserCenterProcessModule::fill_dedup_set(im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    UserCenterProcessQueryCtx* curr_ctx = get_self_context(q_ctx);
    CHECK_WARNING_RETURN(curr_ctx != NULL);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    uint32_t src_id = aspreq_data.src_id[0];
    const SrcConf* src_conf = PD()->get_freq_control_src_conf(src_id);
    bool is_freq_control_os = false;

    if (g_switches_on(freq_control_os)) {
        std::string freq_control_os_srcids = PD()->global_params_conf->freq_control_os_srcids();
        is_freq_control_os = is_src_in_config(freq_control_os_srcids, src_id);
        CDEBUG_LOG("is_freq_control_os [%u], os_id [%u]", is_freq_control_os, aspreq_data.os_id);
    }

    if (NULL == src_conf) {
        CWARNING_LOG("src_id[%u] search freq_control_conf fail", src_id);
        return -1;
    }
    
    int upin_dedup_src_size = src_conf->upin_dedup_src_size();
    if (upin_dedup_src_size <= 0) {
        CWARNING_LOG("src_id[%u] search upin_dedup_src fail", src_id);
        return -1;
    }
    for (int i = 0; i < upin_dedup_src_size; ++i) {
        curr_ctx->_upin_dedup_src_set.insert(src_conf->upin_dedup_src(i));
        CDEBUG_LOG("src_id[%u] search upin_dedup_src[%d]", 
                src_id, src_conf->upin_dedup_src(i));
    }

    if (g_switches_on(changshang_freq_control)
          && curr_ctx->_is_use_changshang_freq_control) {
        // 网盟流量厂商频控策略upin_time_interval
        curr_ctx->_upin_time_interval = curr_ctx->_changshang_upin_time_interval;
        CDEBUG_LOG("changshang_freq_control: upin_time_interval[%u]",
                    curr_ctx->_upin_time_interval);
    } else {
        curr_ctx->_upin_time_interval = src_conf->upin_time_interval();
        CDEBUG_LOG("src_id[%u] search freq_control_conf for upin_ti[%u]",
                src_id, curr_ctx->_upin_time_interval);
    }

    if (g_switches_on(random_upin_freq_control_time)) {
        if (!FLAGS_bda_test) {
            if (src_conf->upin_random_time_range()) {
                curr_ctx->_upin_time_interval = std::rand() % src_conf->upin_random_time_range();
            }
        }
    }
    if (g_switches_on(upin_freq_control_random_by_day)) {
        if (src_conf->upin_random_freq_control()
                && src_conf->upin_random_time_slot_num() != 0) {
            uint32_t upin_random_time_range = 0;
            uint64_t cuid_sign = get_creat_sign64(aspreq_data.mob_cuid);
            uint32_t event_day = get_cur_day();
            CDEBUG_LOG("upin_freq_control_random_by_day event_day[%u]", event_day); 
            if (!FLAGS_bda_test) {
                upin_random_time_range = ((cuid_sign + event_day) % src_conf->upin_random_time_slot_num()) * src_conf->per_slot_time_interval() 
                    + src_conf->random_freq_control_base_time_interval(); 
            }
            curr_ctx->_upin_time_interval = upin_random_time_range;
            TD(q_ctx).upin_random_time_range = upin_random_time_range;
            CDEBUG_LOG("src_id[%u] search freq_control_conf for upin_ti[%u], cuid_sign[%lu]", 
                src_id, curr_ctx->_upin_time_interval, cuid_sign);
        }
    }

    // 冷启动流量放低整体 UC 频控
    if (g_switches_on(cold_boot_pv_upin_freq_control) && (TD(q_ctx)._cold_boot_info.cold_boot_tag() == COLD_BOOT_PV)) {
        curr_ctx->_upin_time_interval = src_conf->cold_boot_pv_upin_time_interval();
        CDEBUG_LOG("src_id[%u] hit cold boot pv, cold_boot_tag[%u] update _upin_time_interval[%u]",
                         src_id, TD(q_ctx)._cold_boot_info.cold_boot_tag(), curr_ctx->_upin_time_interval);
    }

    curr_ctx->_upin_user_dedup_freq = src_conf->upin_user_dedup_freq();
    curr_ctx->_upin_winfo_dedup_freq = src_conf->upin_winfo_dedup_freq();
    curr_ctx->_upin_planid_dedup_freq = src_conf->upin_planid_dedup_freq();
    curr_ctx->_upin_ideaid_dedup_freq = src_conf->upin_ideaid_dedup_freq();
    curr_ctx->_upin_query_dedup_freq = src_conf->upin_query_dedup_freq();
    CDEBUG_LOG("src_id[%u] search freq_control_conf for "
            "upin_user_dedup_freq[%u] upin_winfo_dedup_freq[%u] " 
            "upin_planid_dedup_freq[%u] upin_user_dedup_freq[%u] "
            "upin_query_dedup_freq[%u] ", 
            src_id, curr_ctx->_upin_user_dedup_freq, curr_ctx->_upin_winfo_dedup_freq,
            curr_ctx->_upin_planid_dedup_freq, curr_ctx->_upin_ideaid_dedup_freq,
            curr_ctx->_upin_query_dedup_freq);

    // ocpc plus dedup_freq
    curr_ctx->_ocpc_plus_upin_user_dedup_freq = src_conf->ocpc_plus_upin_user_dedup_freq();
    curr_ctx->_ocpc_plus_upin_winfo_dedup_freq = src_conf->ocpc_plus_upin_winfo_dedup_freq();
    curr_ctx->_ocpc_plus_upin_planid_dedup_freq = src_conf->ocpc_plus_upin_planid_dedup_freq();
    curr_ctx->_ocpc_plus_upin_ideaid_dedup_freq = src_conf->ocpc_plus_upin_ideaid_dedup_freq();
    CDEBUG_LOG("src_id[%u] search freq_control_conf for "
                "ocpc_plus_upin_user_dedup_freq[%u] ocpc_plus_upin_winfo_dedup_freq[%u] "
                "ocpc_plus_upin_planid_dedup_freq[%u] ocpc_plus_upin_ideaid_dedup_freq[%u] ",
                src_id, curr_ctx->_ocpc_plus_upin_user_dedup_freq, curr_ctx->_ocpc_plus_upin_winfo_dedup_freq,
                curr_ctx->_ocpc_plus_upin_planid_dedup_freq, curr_ctx->_ocpc_plus_upin_ideaid_dedup_freq);

    if (g_switches_on(changshang_freq_control)
          && curr_ctx->_is_use_changshang_freq_control) {
        // 网盟流量厂商频控策略upin_query_time_interval
        curr_ctx->_upin_query_freq_time_interval = curr_ctx->_changshang_upin_query_time_interval;
        CDEBUG_LOG("changshang_freq_control: upin_query_time_interval[%u]",
                    curr_ctx->_upin_query_freq_time_interval);
    } else {
        if (g_switches_on(freq_control_os) && aspreq_data.os_id == MOB_OS_ID_ANDROID && is_freq_control_os) {
            curr_ctx->_upin_query_freq_time_interval = src_conf->android_upin_query_time_interval();
            CDEBUG_LOG("src_id[%u] search freq_control_conf for android_upin_query_freq_time_interval[%u]"
                , src_id, curr_ctx->_upin_query_freq_time_interval);
        } else {
            curr_ctx->_upin_query_freq_time_interval = src_conf->upin_query_time_interval();
            CDEBUG_LOG("src_id[%u] search freq_control_conf for upin_query_freq_time_interval[%u]"
                , src_id, curr_ctx->_upin_query_freq_time_interval);
        }
    }


    if (g_switches_on(changshang_freq_control)
            && curr_ctx->_is_use_changshang_freq_control) {
        // 网盟流量厂商频控策略upin_winfo_time_interval
        curr_ctx->_upin_winfo_freq_time_interval = curr_ctx->_changshang_upin_winfo_time_interval;
        CDEBUG_LOG("changshang_freq_control: upin_winfo_freq_time_interval[%u]",
                    curr_ctx->_upin_winfo_freq_time_interval);
    } else if (g_switches_on(tu_expand_freq_control) &&
        curr_ctx->_is_use_tu_expand_freq_control &&
        curr_ctx->_tu_expand_freq_control_id == "winfoid") {
        curr_ctx->_upin_winfo_freq_time_interval = curr_ctx->_tu_expand_time_interval;
        CDEBUG_LOG("tu_expand_freq_control: upin_winfoid_freq_time_interval[%u]",
                    curr_ctx->_upin_winfo_freq_time_interval);
    } else {
        if (g_switches_on(freq_control_os) && aspreq_data.os_id == MOB_OS_ID_ANDROID && is_freq_control_os) {
            curr_ctx->_upin_winfo_freq_time_interval = src_conf->android_upin_winfo_time_interval();
            CDEBUG_LOG("src_id[%u] search freq_control_conf for android_upin_winfo_freq_time_interval[%u]"
                , src_id, curr_ctx->_upin_winfo_freq_time_interval);
        } else {
            curr_ctx->_upin_winfo_freq_time_interval = src_conf->upin_winfo_time_interval();
            CDEBUG_LOG("src_id[%u] search freq_control_conf for upin_winfo_freq_time_interval[%u]"
                , src_id, curr_ctx->_upin_winfo_freq_time_interval);
        }
    }

    // ocpc plus winfo
    if (g_switches_on(ocpc_plus_freq_control_winfo_dedup)) {
        curr_ctx->_ocpc_plus_upin_winfo_freq_time_interval = src_conf->ocpc_plus_upin_winfo_time_interval();
        CDEBUG_LOG("src_id[%u] search freq_control_conf for ocpc_plus_upin_winfo_freq_time_interval[%u]"
                , src_id, curr_ctx->_ocpc_plus_upin_winfo_freq_time_interval);
    }

    if (g_switches_on(changshang_freq_control)
            && curr_ctx->_is_use_changshang_freq_control) {
        // 网盟流量厂商频控策略upin_planid_time_interval
        curr_ctx->_upin_planid_freq_time_interval = curr_ctx->_changshang_upin_planid_time_interval;
        CDEBUG_LOG("changshang_freq_control: upin_planid_freq_time_interval[%u]",
                    curr_ctx->_upin_planid_freq_time_interval);
    } else if (g_switches_on(tu_expand_freq_control) &&
        curr_ctx->_is_use_tu_expand_freq_control &&
        curr_ctx->_tu_expand_freq_control_id == "planid") {
        curr_ctx->_upin_planid_freq_time_interval = curr_ctx->_tu_expand_time_interval;
        CDEBUG_LOG("tu_expand_freq_control: upin_planid_freq_time_interval[%u]",
                    curr_ctx->_upin_planid_freq_time_interval);
    } else {
        if (g_switches_on(freq_control_os) && aspreq_data.os_id == MOB_OS_ID_ANDROID && is_freq_control_os) {
            curr_ctx->_upin_planid_freq_time_interval = src_conf->android_upin_planid_time_interval();
            CDEBUG_LOG("src_id[%u] search freq_control_conf for android_upin_planid_freq_time_interval[%u]"
                , src_id, curr_ctx->_upin_planid_freq_time_interval);
        } else {
            curr_ctx->_upin_planid_freq_time_interval = src_conf->upin_planid_time_interval();
            CDEBUG_LOG("src_id[%u] search freq_control_conf for upin_planid_freq_time_interval[%u]"
                , src_id, curr_ctx->_upin_planid_freq_time_interval);
        }
    }

    // ocpc plus plan
    if (g_switches_on(ocpc_plus_freq_control_plan_dedup)) {
        curr_ctx->_ocpc_plus_upin_planid_freq_time_interval = src_conf->ocpc_plus_upin_planid_time_interval();
        CDEBUG_LOG("src_id[%u] search freq_control_conf for ocpc_plus_upin_planid_freq_time_interval[%u]"
                , src_id, curr_ctx->_ocpc_plus_upin_planid_freq_time_interval);
    }

    if (g_switches_on(upin_history_click_planid_time_interval)) {
        curr_ctx->_is_use_history_click_planid_time_interval = src_conf->is_use_history_click_planid_time_interval();
        if (curr_ctx->_is_use_history_click_planid_time_interval) {
            curr_ctx->_upin_history_click_planid_time_interval = src_conf->upin_history_click_planid_time_interval();
            CDEBUG_LOG("src_id[%u] search freq_control_conf for upin_history_click_planid_time_interval[%u]"
                    , src_id, curr_ctx->_upin_history_click_planid_time_interval);
        } else {
            curr_ctx->_upin_history_click_planid_time_interval = 0;
            CDEBUG_LOG("src_id[%u] search freq_control_conf for upin_history_click_planid_time_interval[%u]"
                    , src_id, curr_ctx->_upin_history_click_planid_time_interval);
        }
    }
    
    if (g_switches_on(dynamic_rec_reason) && g_switches_on(rec_reason_freq_filter)) {
        curr_ctx->_us_rec_reason_freq_time_interval = src_conf->us_rec_reason_freq_time_interval();
        CDEBUG_LOG("src_id[%u] search freq_control_conf for us_rec_reason_freq_time_interval[%u]",
                        src_id, curr_ctx->_us_rec_reason_freq_time_interval);
    }

    if (g_switches_on(enable_hot_tag)) {
        curr_ctx->_us_hot_tag_freq_time_interval = src_conf->us_hot_tag_freq_time_interval();
        curr_ctx->_us_hot_tag_max_eshows = src_conf->us_hot_tag_max_eshows();
        curr_ctx->_us_hot_tag_freq_control_threshold = src_conf->us_hot_tag_freq_control_threshold();
        CDEBUG_LOG("src_id[%u] search freq_control_conf for us_hot_tag_freq_time_interval[%u], max eshows[%u], threshold[%u]",
                        src_id, curr_ctx->_us_hot_tag_freq_time_interval, curr_ctx->_us_hot_tag_max_eshows, curr_ctx->_us_hot_tag_freq_control_threshold);
    }

                                       
    if (g_switches_on(changshang_freq_control)
            && curr_ctx->_is_use_changshang_freq_control) {
        // 网盟流量厂商频控策略upin_ideaid_time_interval
        curr_ctx->_upin_ideaid_freq_time_interval = curr_ctx->_changshang_upin_ideaid_time_interval;
        CDEBUG_LOG("changshang_freq_control: upin_ideaid_freq_time_interval[%u]",
                    curr_ctx->_upin_ideaid_freq_time_interval);
    } else if (g_switches_on(tu_expand_freq_control) &&
        curr_ctx->_is_use_tu_expand_freq_control &&
        curr_ctx->_tu_expand_freq_control_id == "ideaid") {
        curr_ctx->_upin_ideaid_freq_time_interval = curr_ctx->_tu_expand_time_interval;
        CDEBUG_LOG("tu_expand_freq_control: upin_ideaid_freq_time_interval[%u]",
                    curr_ctx->_upin_ideaid_freq_time_interval);
    } else {
        if (g_switches_on(freq_control_os) && aspreq_data.os_id == MOB_OS_ID_ANDROID && is_freq_control_os) {
            curr_ctx->_upin_ideaid_freq_time_interval = src_conf->android_upin_ideaid_time_interval();
            CDEBUG_LOG("src_id[%u] search freq_control_conf for android_upin_ideaid_freq_time_interval[%u]"
                , src_id, curr_ctx->_upin_ideaid_freq_time_interval);
        } else {
            curr_ctx->_upin_ideaid_freq_time_interval = src_conf->upin_ideaid_time_interval();
            CDEBUG_LOG("src_id[%u] search freq_control_conf for upin_ideaid_freq_time_interval[%u]"
                , src_id, curr_ctx->_upin_ideaid_freq_time_interval);
        }
    } 

    // ocpc plus idea
    if (g_switches_on(ocpc_plus_freq_control_idea_dedup)) {
        curr_ctx->_ocpc_plus_upin_ideaid_freq_time_interval = src_conf->ocpc_plus_upin_ideaid_time_interval();
        CDEBUG_LOG("src_id[%u] search freq_control_conf for ocpc_plus_upin_ideaid_freq_time_interval[%u]"
                , src_id, curr_ctx->_ocpc_plus_upin_ideaid_freq_time_interval);
    }

    if (g_switches_on(changshang_freq_control)
            && curr_ctx->_is_use_changshang_freq_control) {
        // 网盟髁砍?商频控策略upin_userid_time_interval
        curr_ctx->_upin_userid_freq_time_interval = curr_ctx->_changshang_upin_userid_time_interval;
        CDEBUG_LOG("changshang_freq_control: upin_userid_time_interval[%u]",
                    curr_ctx->_upin_userid_freq_time_interval);
    } else if (g_switches_on(tu_expand_freq_control) &&
        curr_ctx->_is_use_tu_expand_freq_control &&
        curr_ctx->_tu_expand_freq_control_id == "userid") {
        curr_ctx->_upin_userid_freq_time_interval = curr_ctx->_tu_expand_time_interval;
        CDEBUG_LOG("tu_expand_freq_control: upin_userid_freq_time_interval[%u]",
                    curr_ctx->_upin_userid_freq_time_interval);
    } else {
        if (g_switches_on(freq_control_os) && aspreq_data.os_id == MOB_OS_ID_ANDROID && is_freq_control_os) {
            curr_ctx->_upin_userid_freq_time_interval = src_conf->android_upin_userid_time_interval();
            CDEBUG_LOG("src_id[%u] search freq_control_conf for android_upin_userid_freq_time_interval[%u]"
                , src_id, curr_ctx->_upin_userid_freq_time_interval);
        } else {
            curr_ctx->_upin_userid_freq_time_interval = src_conf->upin_userid_time_interval();
            CDEBUG_LOG("src_id[%u] search freq_control_conf for upin_userid_freq_time_interval[%u]"
                , src_id, curr_ctx->_upin_userid_freq_time_interval);
        }
    } 

    // ocpc plus user
    if (g_switches_on(ocpc_plus_freq_control_user_dedup)) {
        curr_ctx->_ocpc_plus_upin_userid_freq_time_interval = src_conf->ocpc_plus_upin_userid_time_interval();
        CDEBUG_LOG("src_id[%u] search freq_control_conf for ocpc_plus_upin_userid_freq_time_interval[%u]"
                , src_id, curr_ctx->_ocpc_plus_upin_userid_freq_time_interval);
    }

    //curr_ctx->_upin_title_dedup_freq = src_conf->upin_title_dedup_freq();
    if (g_switches_on(changshang_freq_control)
          && curr_ctx->_is_use_changshang_freq_control) {
        // 网盟流量厂商频控策略upin_userid_time_interval
        curr_ctx->_upin_title_freq_time_interval = curr_ctx->_changshang_upin_title_time_interval;
        CDEBUG_LOG("changshang_freq_control: upin_title_time_interval[%u]",
                    curr_ctx->_upin_title_freq_time_interval);
    } else {
        if (g_switches_on(freq_control_os) && aspreq_data.os_id == MOB_OS_ID_ANDROID && is_freq_control_os) {
            curr_ctx->_upin_title_freq_time_interval = src_conf->android_upin_title_time_interval();
            CDEBUG_LOG("src_id[%u] search freq_control_conf for android_upin_title_freq_time_interval[%u]"
                    , src_id, curr_ctx->_upin_title_freq_time_interval);
        } else {
            curr_ctx->_upin_title_freq_time_interval = src_conf->upin_title_time_interval();
            CDEBUG_LOG("src_id[%u] search freq_control_conf for upin_title_freq_time_interval[%u]"
                    , src_id, curr_ctx->_upin_title_freq_time_interval);
        }
    }

    if (g_switches_on(upin_brand_freq_control)) {
        if (g_switches_on(freq_control_os) && aspreq_data.os_id == MOB_OS_ID_ANDROID && is_freq_control_os) {
            curr_ctx->_upin_brand_freq_time_interval = src_conf->android_upin_brand_freq_time_interval();
            CDEBUG_LOG("src_id[%u] search freq_control_conf for android_upin_brand_freq_time_interval[%u]"
                , src_id, curr_ctx->_upin_brand_freq_time_interval);
        } else {
            curr_ctx->_upin_brand_freq_time_interval = src_conf->upin_brand_freq_time_interval();
            CDEBUG_LOG("src_id[%u] search freq_control_conf for upin_brand_freq_time_interval[%u]"
                , src_id, curr_ctx->_upin_brand_freq_time_interval);
        }
    }

    if (g_switches_on(eshow_adv_num_freq_control)) {
        curr_ctx->_upin_brand_sign_freq_adv_num = src_conf->upin_brand_sign_freq_adv_num();
        CDEBUG_LOG("src_id[%u] search freq_control_conf for upin_brand_sign_freq_adv_num[%u]"
            , src_id, curr_ctx->_upin_brand_sign_freq_adv_num);
        curr_ctx->_upin_title_sign_freq_adv_num = src_conf->upin_title_sign_freq_adv_num();
        CDEBUG_LOG("src_id[%u] search freq_control_conf for upin_title_sign_freq_adv_num[%u]"
            , src_id, curr_ctx->_upin_title_sign_freq_adv_num);
        curr_ctx->_upin_ideaid_freq_adv_num = src_conf->upin_ideaid_freq_adv_num();
        CDEBUG_LOG("src_id[%u] search freq_control_conf for upin_ideaid_freq_adv_num[%u]"
            , src_id, curr_ctx->_upin_ideaid_freq_adv_num);
    }

    if (g_switches_on(program_freq_control)) {
        curr_ctx->_prog_brand_sign_freq_time_interval = src_conf->prog_brand_sign_freq_time_interval();
        CDEBUG_LOG("src_id[%u] search freq_control_conf for prog_brand_sign_freq_time_interval[%u]",
                src_id, curr_ctx->_prog_brand_sign_freq_time_interval);
        curr_ctx->_prog_subject_freq_time_interval = src_conf->prog_subject_freq_time_interval();
        CDEBUG_LOG("src_id[%u] search freq_control_conf for prog_subject_freq_time_interval[%u]",
                src_id, curr_ctx->_prog_subject_freq_time_interval);
        curr_ctx->_prog_user_freq_time_interval = src_conf->prog_user_freq_time_interval();
        CDEBUG_LOG("src_id[%u] search freq_control_conf for prog_user_freq_time_interval[%u]",
                src_id, curr_ctx->_prog_user_freq_time_interval);
        curr_ctx->_prog_winfo_freq_time_interval = src_conf->prog_winfo_freq_time_interval();
        CDEBUG_LOG("src_id[%u] search freq_control_conf for prog_winfo_freq_time_interval[%u]",
                src_id, curr_ctx->_prog_winfo_freq_time_interval);
        curr_ctx->_prog_planid_freq_time_interval = src_conf->prog_planid_freq_time_interval();
        CDEBUG_LOG("src_id[%u] search freq_control_conf for prog_planid_freq_time_interval[%u]",
                src_id, curr_ctx->_prog_planid_freq_time_interval);
        curr_ctx->_prog_ideaid_freq_time_interval = src_conf->prog_ideaid_freq_time_interval();
        CDEBUG_LOG("src_id[%u] search freq_control_conf for prog_ideaid_freq_time_interval[%u]",
                src_id, curr_ctx->_prog_ideaid_freq_time_interval);
        curr_ctx->_prog_trade2_freq_time_interval = src_conf->prog_trade2_freq_time_interval();
        CDEBUG_LOG("src_id[%u] search freq_control_conf for prog_trade2_freq_time_interval[%u]",
                src_id, curr_ctx->_prog_trade2_freq_time_interval);
    }

    if (g_switches_on(upin_subject_freq_control)) { 
        curr_ctx->_upin_subject_dedup_freq = src_conf->upin_subject_dedup_freq();
        CDEBUG_LOG("src_id[%u] search freq_control_conf for upin_subject_dedup_freq[%u]"
            , src_id, curr_ctx->_upin_subject_dedup_freq);
        if (g_switches_on(changshang_freq_control)
              && curr_ctx->_is_use_changshang_freq_control) {
            // 网盟流量厂商频控策略upin_subject_freq_time_interval
            curr_ctx->_upin_subject_freq_time_interval = curr_ctx->_changshang_upin_subject_freq_time_interval;
            CDEBUG_LOG("changshang_freq_control: upin_subject_freq_time_interval[%u]",
                        curr_ctx->_upin_subject_freq_time_interval);
        } else {
            if (g_switches_on(freq_control_os) && aspreq_data.os_id == MOB_OS_ID_ANDROID && is_freq_control_os) {
                curr_ctx->_upin_subject_freq_time_interval = src_conf->android_upin_subject_freq_time_interval();
                CDEBUG_LOG("src_id[%u] search freq_control_conf for android_upin_subject_freq_time_interval[%u]"
                    , src_id, curr_ctx->_upin_subject_freq_time_interval);
            } else {
                curr_ctx->_upin_subject_freq_time_interval = src_conf->upin_subject_freq_time_interval();
                CDEBUG_LOG("src_id[%u] search freq_control_conf for upin_subject_freq_time_interval[%u]"
                    , src_id, curr_ctx->_upin_subject_freq_time_interval);
            }
        }
    }

    if (g_switches_on(upin_csid_freq_control)) {
        curr_ctx->_upin_csid_dedup_freq = src_conf->upin_csid_dedup_freq();
        CDEBUG_LOG("src_id[%u] search freq_control_conf for upin_csid_dedup_freq[%u]"
            , src_id, curr_ctx->_upin_csid_dedup_freq);
        curr_ctx->_upin_csid_freq_time_interval = src_conf->upin_csid_freq_time_interval();
        CDEBUG_LOG("src_id[%u] search freq_control_conf for upin_csid_freq_time_interval[%u]"
            , src_id, curr_ctx->_upin_csid_freq_time_interval);
    }

    curr_ctx->_upin_video_sign_dedup_freq = src_conf->upin_video_sign_dedup_freq();
    CDEBUG_LOG("src_id[%u] search freq_control_conf for upin_video_sign_dedup_freq[%u]"
        , src_id, curr_ctx->_upin_video_sign_dedup_freq);
    curr_ctx->_upin_video_sign_freq_time_interval = src_conf->upin_video_sign_time_interval();
    CDEBUG_LOG("src_id[%u] search freq_control_conf for upin_video_sign_freq_time_interval[%u]"
        , src_id, curr_ctx->_upin_video_sign_freq_time_interval);

    curr_ctx->_upin_match_type1_freq_time_interval 
            = src_conf->upin_match_type1_freq_time_interval();
    curr_ctx->_upin_triggered_query_freq_time_interval 
            = src_conf->upin_triggered_query_freq_time_interval();

    CDEBUG_LOG("src_id[%u] search freq_control_conf for "
            "upin_match_type1_freq_time_interval[%u] "
            "upin_triggered_query_freq_time_interval[%u]",
            src_id, curr_ctx->_upin_match_type1_freq_time_interval,
            curr_ctx->_upin_triggered_query_freq_time_interval);

    curr_ctx->_upin_match_type1_dedup_freq 
            = src_conf->upin_match_type1_dedup_freq();
    curr_ctx->_upin_triggered_query_dedup_freq 
            = src_conf->upin_triggered_query_dedup_freq();

    CDEBUG_LOG("src_id[%u] search freq_control_conf for "
            "upin_match_type1_dedup_freq[%u] "
            "upin_triggered_query_dedup_freq[%u]",
            src_id, curr_ctx->_upin_match_type1_dedup_freq,
            curr_ctx->_upin_triggered_query_dedup_freq);

    curr_ctx->_upin_match_type1_dedup_set_size 
            = src_conf->upin_match_type1_dedup_set_size();
    curr_ctx->_upin_triggered_query_dedup_set_size 
            = src_conf->upin_triggered_query_dedup_set_size();

    CDEBUG_LOG("src_id[%u] search freq_control_conf for "
            "upin_match_type1_dedup_set_size[%u] "
            "upin_triggered_query_dedup_set_size[%u]",
            src_id, curr_ctx->_upin_match_type1_dedup_set_size,
            curr_ctx->_upin_triggered_query_dedup_set_size);

    if (g_switches_on(is_not_trueview)) {
        curr_ctx->_is_use_true_view = src_conf->is_use_true_view();
        curr_ctx->_true_view_time_length
            = src_conf->true_view_time_length();
        curr_ctx->_freq_control_time_interval_ratio
            = src_conf->freq_control_time_interval_ratio();
        CDEBUG_LOG("src_id[%d] is_transfer_pics_sign is [%d] true_view_time_length[%u] freq_control_time_interval_ratio[%f]", src_id,
            curr_ctx->_is_use_true_view, curr_ctx->_true_view_time_length, curr_ctx->_freq_control_time_interval_ratio);
    }

    if (g_switches_on(is_not_trueview_slot_duration)) {
        curr_ctx->_is_use_true_view_slot_duration = src_conf->is_use_true_view_slot_duration();
        curr_ctx->_gbdt_true_viewq_thr
            = src_conf->gbdt_true_viewq_thr();
        CDEBUG_LOG("src_id[%d] is_use_true_view_slot_duration is [%d] gbdt_true_viewq_thr[%u]", src_id,
            curr_ctx->_is_use_true_view_slot_duration, curr_ctx->_gbdt_true_viewq_thr);
        std::string true_view_osid_list = PD()->global_params_conf->true_view_osid_list();
        if (!is_src_in_config(true_view_osid_list, aspreq_data.os_id)) {
            curr_ctx->_is_use_true_view_slot_duration = false;
            CDEBUG_LOG("os_id [%d] not in true_view_osid_list", aspreq_data.os_id); 
        }
    }

    if (g_switches_on(video_dur_frep_control)) {
        curr_ctx->_video_duration_time_interval = src_conf->video_duration_time_interval();
        CDEBUG_LOG("src_id[%u] search freq_control_conf for video_duration_time_interval[%u]",
                src_id, curr_ctx->_video_duration_time_interval);
    }

    if (g_switches_on(freq_control_os) && aspreq_data.os_id == MOB_OS_ID_ANDROID && is_freq_control_os) {
        curr_ctx->_upin_trade2_freq_time_interval 
                = src_conf->android_upin_trade2_freq_time_interval(); 
        CDEBUG_LOG("src_id[%u] search freq_control_conf for "
                "and_upin_trade2_freq_time_interval[%u]", 
                src_id, curr_ctx->_upin_trade2_freq_time_interval);
    } else {
        curr_ctx->_upin_trade2_freq_time_interval
            = src_conf->upin_trade2_freq_time_interval();
    }
    curr_ctx->_upin_trade2_dedup_freq
        = src_conf->upin_trade2_dedup_freq();
    CDEBUG_LOG("src_id[%u] search freq_control_conf for "
            "upin_trade2_freq_time_interval[%u], upin_trade2_dedup_freq[%u]",
            src_id, curr_ctx->_upin_trade2_freq_time_interval,
            curr_ctx->_upin_trade2_dedup_freq);

    if (g_switches_on(user_preference_trade2_freq_control)) {
            curr_ctx->_user_preference_trade2_freq_time_interval
                = src_conf->user_preference_trade2_freq_time_interval();
            CDEBUG_LOG("src_id[%u] search user_preference_trade2_freq_control_conf for "
                "time_interval[%u]",
                    src_id, curr_ctx->_user_preference_trade2_freq_time_interval);
    }
    const char* trade2_control_list = src_conf->trade2_control_list().c_str();
    int err = str_to_int_set(trade2_control_list, ',', curr_ctx->_freq_control_trade2_set);
    if (0 != err) {
           CFATAL_LOG("src_id[%u] search freq_control_conf for trade2_control_list fail", src_id);
    }

    if (g_switches_on(trade_freq_control)) {
        curr_ctx->_trade2_dedup_freq
            = src_conf->trade2_dedup_freq();
        CDEBUG_LOG("src_id[%u] search freq_control_conf for trade2_dedup_freq[%u]",
            src_id, curr_ctx->_trade2_dedup_freq);
    }

    if (g_switches_on(crowd_remarket_eshow_freq) || g_switches_on(crowd_remarket_click_freq)) {
        CDEBUG_LOG("get crowd remark freq msg");
        get_bes_crowd_remark_freq_msg(q_ctx);
    }
    if (g_switches_on(bes_smart_crowd_freq_control) && TD(q_ctx).bes_target_tag_vec.size() > 0 ) {
        get_bes_smart_crowd_freq_msg(q_ctx);
    }

    uint64_t cur_time;
    if (FLAGS_bda_test && (g_switches_on(enable_intentservice_eshow2click) || g_switches_on(bes_smart_crowd_freq_control))) {
        cur_time = FREQ_NOW_BDA;
    } else {
        cur_time = TD(q_ctx).feedas_cur_time;
    }
    const feed::usercenter::FreqFeedSessionDict *freq_session = &curr_ctx->_freq_session;
    uint32_t src_infos_size = freq_session->src_infos_size();
    std::map<uint64_t, uint64_t> &uc_ideaid_to_duration_map=
            curr_ctx->_uc_ideaid_to_duration_map;
    std::map<std::string, uint64_t> &uc_ideaid_to_duration_map_v2=
            curr_ctx->_uc_ideaid_to_duration_map_v2;
    std::map<std::string, float> &uc_ideaid_to_eshow_ratio_map=
            curr_ctx->_uc_ideaid_to_eshow_ratio_map;
    uint32_t true_view_time_length = curr_ctx->_true_view_time_length;
    float true_view_eshow_ratio = curr_ctx->_true_view_eshow_ratio;
    
    CDEBUG_LOG("src_infos_size = %u", src_infos_size);

    for (uint32_t i = 0; i < src_infos_size; ++i) {
        const feed::usercenter::SrcInfo* src_info =
            &curr_ctx->_freq_session.src_infos(i);
        uint32_t cmatch = src_info->cmatch();
        if (!cmatch) {
            CWARNING_LOG("the %uth src_info in freq_session's src_infos has no cmatch", i);
            continue;
        }
        uint32_t src_id = 0;

        do {
            try {
                uint32_t src_info_size = PD()->src_info_conf->src_infos_size();
                for (uint32_t idx = 0; idx < src_info_size; ++idx) {
                    const SrcInfoDesc& src_info = PD()->src_info_conf->src_infos(idx);
                    if (src_info.inner_cmatch() != cmatch && src_info.outer_cmatch() != cmatch) {
                        continue;
                    }
                    src_id = src_info.src_id();
                    CDEBUG_LOG("get src_id[%u] by cmatch[%u] in src_info_conf", src_id, cmatch);
                    break;
                }
            } AS_EXCEPT_CATCH(-1)
        } while (0);

        if (g_switches_on(bes_add_cmatch_freq_control) && src_id == 0) {
            CDEBUG_LOG("cmatch[%u] in src_info_conf has no src_id", cmatch);
            continue;
        }

        if (src_id == 0) {
            CFATAL_LOG("cmatch[%u] in src_info_conf has no src_id", cmatch);
            continue;
        }
        uint32_t advs_size = src_info->advs_size();
        curr_ctx->_freq_session_advnum += advs_size;
        uint32_t pvs_size = src_info->pvs_size();

        for (uint32_t j = 0; j < pvs_size; ++j) {
            if (curr_ctx->_upin_dedup_src_set.find(src_id) == curr_ctx->_upin_dedup_src_set.end()) {
                CDEBUG_LOG("src_id[%u] not in upin_dedup_src, return", src_id);
                continue;
            }
            const feed::usercenter::Pv* pv = &src_info->pvs(j);
            if (!pv->has_search_time() || !pv->has_query() || pv->query().empty()) {
                CDEBUG_LOG("src_id[%u] pv[%u] has no search_time or query", src_id, j);
                continue;
            }
            uint64_t search_time = pv->search_time();
            if (cur_time - search_time > curr_ctx->_upin_time_interval) {
                CDEBUG_LOG("insert pv[%u] into query_dedup_set fail for : "
                        "cur[%lu], search_time[%lu], ti[%u]",
                        j, cur_time, search_time, curr_ctx->_upin_time_interval);
                continue;
            }
            const char* query = pv->query().c_str();
            uint32_t upin_query_dedup_freq = curr_ctx->_upin_query_dedup_freq;
            curr_ctx->_upin_query_dedup_table[query]++;
            CDEBUG_LOG("upin dedup query[%s] count[%u].", 
                    query, curr_ctx->_upin_query_dedup_table[query]);
            uint64_t query_freq_time_interval = curr_ctx->_upin_query_freq_time_interval;
            bool is_upin_query_in_freq_interval = 
                (cur_time - search_time < query_freq_time_interval);
            if (is_upin_query_in_freq_interval
                    && (curr_ctx->_upin_query_dedup_table[query] >= upin_query_dedup_freq)) {
                curr_ctx->_upin_query_dedup_set.insert(query);
                CDEBUG_LOG("insert upin dedup query[%s] in time interval[%d]",
                        query, is_upin_query_in_freq_interval);
            }
        }

        CDEBUG_LOG("cmatch[%u], advs_size[%u]", cmatch, advs_size);
        
        for (uint32_t j = 0; j < advs_size; ++j) {
            if ((!g_switches_on(bes_fix_freq_control) || !src_info->advs(j).has_click_time()) &&
                !src_info->advs(j).has_eshow_time()) {
                CDEBUG_LOG("src_infos[%u] advs[%u] has no eshow_time", i, j);
                continue;
            }
            uint64_t eshow_time = src_info->advs(j).eshow_time();
            uint64_t click_time = src_info->advs(j).click_time();
            CDEBUG_LOG("src_infos_all[%u] advs[%u] fail for: cur[%lu], eshow_time[%lu], ti[%u]",
                    i, j, cur_time, eshow_time, curr_ctx->_upin_time_interval);
            if ((!g_switches_on(bes_fix_freq_control) || cur_time - click_time/1000 > curr_ctx->_upin_time_interval) &&
                cur_time - eshow_time > curr_ctx->_upin_time_interval) {
                CDEBUG_LOG("src_infos[%u] advs[%u] fail for: cur[%lu], eshow_time[%lu], click_time[%lu], ti[%u]",
                        i, j, cur_time, eshow_time, click_time, curr_ctx->_upin_time_interval);
                continue;
            }

            // 设置用户中心停留时长门槛的初始值
            curr_ctx->_slot_true_view_time_length = src_conf->true_view_time_length_slot_duration_v2();
            bool is_click = false;
            if (src_info->advs(j).has_is_click() && src_info->advs(j).is_click() != 0) {
                is_click = true;
            }
            // get trueview tiem from dict by refresh state and adv rank
            if (g_switches_on(refresh_state_rank_trueview_time_dict)) {
                if (src_info->advs(j).has_is_click() == 0 || src_info->advs(j).is_click() == 0) {
                    if (src_info->advs(j).has_rank() && src_info->advs(j).has_refresh_state()) {
                        feedas::dict::RefreshStateRankTrueviewTimeDict tureview_res_dict;
                        if (MDict::seek<REFRESH_STATE_RANK_TRUEVIEW_TIME_DICT>(
                            src_info->advs(j).refresh_state(), src_info->advs(j).rank(), 
                            &tureview_res_dict) == xbuiltin::RESULT_FOUND) {
                            curr_ctx->_true_view_time_length = tureview_res_dict.trueview_time();
                            CDEBUG_LOG("adv refresh state[%u], rank[%u] tureview_time from dict[%u]",
                                src_info->advs(j).rank(), src_info->advs(j).refresh_state(), curr_ctx->_true_view_time_length);
                        }
                    } 
                    CDEBUG_LOG("adv refresh state[%u], rank[%u] tureview_time[%u]",
                                    src_info->advs(j).rank(), src_info->advs(j).refresh_state(), curr_ctx->_true_view_time_length);
                }
            }
            if (g_switches_on(refresh_state_pos_rank_trueview_time_dict)) {
                if (!is_click && src_info->advs(j).has_afd_floor() && src_info->advs(j).has_refresh_state() && src_info->advs(j).has_rank()) {
                    feedas::dict::RefreshStatePosRankTrueviewTimeDict tureview_res_dict;
                    if (MDict::seek<REFRESH_STATE_POS_RANK_TRUEVIEW_TIME_DICT>(
                        src_info->advs(j).refresh_state(), src_info->advs(j).afd_floor(), src_info->advs(j).rank(), 
                        &tureview_res_dict) == xbuiltin::RESULT_FOUND) {
                        true_view_time_length = tureview_res_dict.trueview_time();
                        curr_ctx->_true_view_time_length = tureview_res_dict.trueview_time();

                        // 设置用户中心停留时长的门槛，以基于楼层、刷新状态和rank为key，从词表中获取。
                        curr_ctx->_slot_true_view_time_length = tureview_res_dict.trueview_time();
                        CDEBUG_LOG("adv refresh state[%u], afd_floor[%u], rank[%u] tureview_time from dict[%u]",
                            src_info->advs(j).rank(), src_info->advs(j).afd_floor(), 
                            src_info->advs(j).refresh_state(), true_view_time_length);
                    }
                    CDEBUG_LOG("adv refresh state[%u], afd_floor[%u], rank[%u] tureview_time[%u]",
                        src_info->advs(j).refresh_state(), src_info->advs(j).afd_floor(), src_info->advs(j).rank(), true_view_time_length);
                }                        
            }
            //trueview识别(前链时长&& 曝光占比)
            bool adv_is_true_view = true; 
            if (g_switches_on(is_not_trueview) && curr_ctx->_is_use_true_view
                    && src_info->advs(j).has_ideaid()) {
                uint64_t ideaid = src_info->advs(j).ideaid();
                std::map<uint64_t, uint64_t>::iterator iter = uc_ideaid_to_duration_map.find(ideaid);
                if (iter != uc_ideaid_to_duration_map.end()) {
                    uint64_t duration_time = iter->second;
                    if (g_switches_on(enable_trueview_duration_down_limit)) {
                        const SrcConf* src_freq_conf = PD()->get_freq_control_src_conf(src_id);
                        uint64_t trueview_duration_down_limit = src_freq_conf->trueview_duration_down_limit();
                        if (duration_time < curr_ctx->_true_view_time_length && duration_time > trueview_duration_down_limit) {
                            CDEBUG_LOG("advs[%lu] is not true_view", ideaid);
                            adv_is_true_view = false;
                            if (g_switches_on(enable_freq_control_exposure_duration)) {
                                CDEBUG_LOG("advs[%lu] add to trueview exposure time set", ideaid);
                                TD(q_ctx)._trueview_exposure_time_set.insert(ideaid); 
                            }
                            if (g_switches_on(hit_trueview_to_notice)) {
                                uint32_t rank_key = src_info->advs(j).has_rank() ? src_info->advs(j).rank(): -1; 
                                if (curr_ctx->_trueview_rank_num_map.find(rank_key) == curr_ctx->_trueview_rank_num_map.end()) {
                                    curr_ctx->_trueview_rank_num_map[rank_key] = 0;
                                }
                                curr_ctx->_trueview_rank_num_map[rank_key] += 1;
                            }
                        }
                    } else if (duration_time < curr_ctx->_true_view_time_length) {
                        CDEBUG_LOG("advs[%lu] is not true_view", ideaid);
                        adv_is_true_view = false;
                        if (g_switches_on(enable_freq_control_exposure_duration)) {
                            CDEBUG_LOG("advs[%lu] add to trueview exposure time set", ideaid);
                            TD(q_ctx)._trueview_exposure_time_set.insert(ideaid); 
                        }
                        if (g_switches_on(hit_trueview_to_notice)) {
                            uint32_t rank_key = src_info->advs(j).has_rank() ? src_info->advs(j).rank(): -1; 
                            if (curr_ctx->_trueview_rank_num_map.find(rank_key) == curr_ctx->_trueview_rank_num_map.end()) {
                                curr_ctx->_trueview_rank_num_map[rank_key] = 0;
                            }
                            curr_ctx->_trueview_rank_num_map[rank_key] += 1;
                        }
                    }
                }
            }
            //trueview识别(slot 时长)
            if (g_switches_on(is_not_trueview_slot_duration) && curr_ctx->_is_use_true_view_slot_duration
                    && src_info->advs(j).has_ideaid()) {
                    uint64_t ideaid = src_info->advs(j).ideaid();
                    std::map<std::string, float> gbdt_trueviewq_fea_value_map;
                    int res = set_gbdt_trueviewq_fea_value(q_ctx, gbdt_trueviewq_fea_value_map, ideaid, cmatch);
                    if (res == 0) {
                        uint32_t trueviewq = predict_gbdt_trueviewq(q_ctx, gbdt_trueviewq_fea_value_map);
                        if (trueviewq < curr_ctx->_gbdt_true_viewq_thr) {
                            adv_is_true_view = false;
                            if (g_switches_on(enable_freq_control_exposure_duration)) {
                                CDEBUG_LOG("advs[%lu] add to trueview exposure time set", ideaid);
                                TD(q_ctx)._trueview_exposure_time_set.insert(ideaid); 
                            }
                            CDEBUG_LOG("advs[%lu] is not true_view_slot_duration", ideaid);
                        }
                    }
            }

            if (g_switches_on(enable_true_view_by_slot)) {
                uint64_t ideaid = src_info->advs(j).ideaid();
                if (!is_click) {
                    adv_is_true_view = is_true_view_by_slot_duration(q_ctx, ideaid, cmatch, src_conf->zero_slot_size(), src_conf->slot_true_view_time_threshold());
                }
            }

            if (g_switches_on(use_true_view_eshow_ratio)) {
                float true_view_eshow_ratio = src_conf->true_view_eshow_ratio();
                CDEBUG_LOG("src_id[%d] true_view_eshow_ratio[%f]", src_id, true_view_eshow_ratio);
                if (src_info->advs(j).has_eshow_ratio() && src_info->advs(j).eshow_ratio() < true_view_eshow_ratio) {
                    adv_is_true_view = false;
                    CDEBUG_LOG("adv ideadid[%u] eshow_ratio[%f] less than true_view_eshow_ratio[%f]",
                        src_info->advs(j).ideaid(), src_info->advs(j).eshow_ratio(), true_view_eshow_ratio);
                    if (g_switches_on(enable_freq_control_exposure_duration)) {
                        uint64_t ideaid = src_info->advs(j).ideaid();
                        CDEBUG_LOG("advs[%lu] add to trueview exposure time set", ideaid);
                        TD(q_ctx)._trueview_exposure_time_set.insert(ideaid); 
                    }
                }
            }
            fill_dedup_with_adv(q_ctx, src_id, j, src_info->advs(j), adv_is_true_view);

            if (g_switches_on(eshow_adv_num_freq_control)) {
                curr_ctx->_cur_cuid_eshow_adv_num += 1;
                CDEBUG_LOG("cur_cuid_eshow_adv_num is on[%u]",
                        curr_ctx->_cur_cuid_eshow_adv_num);
            }

            fill_match_type_dedup_set(curr_ctx);
            fill_upin_query_dedup_set(curr_ctx);

            if (TD(q_ctx).aspreq_data.is_asplog_session_fp_req_additional) {
                explore_detail_with_adv(q_ctx, src_id, j, src_info->advs(j));
            }
        }
    } 
    if (g_switches_on(trade_freq_control)) {
        std::vector<TradeFreqControlAdv> &trade_freq_control_advs = TD(q_ctx)._trade_freq_control_advs; 
        std::sort(trade_freq_control_advs.begin(), trade_freq_control_advs.end(),
                std::greater<TradeFreqControlAdv>());
        std::set<uint64_t> ideaid_set;
        uint32_t truncate_num =  0;
        uint32_t trade2_num_thr = curr_ctx->_trade2_dedup_freq;
        for (std::vector<TradeFreqControlAdv>::iterator it = trade_freq_control_advs.begin();
            it != trade_freq_control_advs.end(); ++it) {
            uint64_t ideaid = (*it).ideaid;
            uint32_t userid = (*it).userid;
            uint32_t trade2 = get_trade2(userid);
            CDEBUG_LOG("trade freq control use meg trade[%u]", trade2);
            bool is_in_ideaid_set = ideaid_set.find(ideaid) != ideaid_set.end();
            if (is_in_ideaid_set) {
                continue;
            }
            ideaid_set.insert(ideaid);
            truncate_num ++;
            if (truncate_num > trade2_num_thr) {
                break;
            }
            
            uint32_t trade1 = trade2/100;
            curr_ctx->_trade2_dedup_table[trade1]++;
            bool is_in_control_trade2 = curr_ctx->_freq_control_trade2_set.find(trade2)
                != curr_ctx->_freq_control_trade2_set.end();
            CDEBUG_LOG("trade_freq_control trade2[%u] count[%u]", trade2, curr_ctx->_trade2_dedup_table[trade1]);
            if (curr_ctx->_trade2_dedup_table[trade1] >= trade2_num_thr &&
                is_in_control_trade2) {
                std::set<uint32_t> &freq_control_trade2_set = curr_ctx->_freq_control_trade2_set;
                for (std::set<uint32_t>::iterator iter_trade = freq_control_trade2_set.begin(); 
                    iter_trade != freq_control_trade2_set.end(); ++iter_trade) {
                    uint32_t trade2 = *iter_trade;
                    curr_ctx->_upin_trade2_dedup_set.insert(trade2);
                    CDEBUG_LOG("upin_trade2_dedup_set insert trade2[%u]", trade2);
                }
            }
        }
    }

    return 0;
}

char BES_HIGH_QUALITY_PLANID[] = "bes_high_quality_planid";
int UserCenterProcessModule::bes_fill_show_set(im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    UserCenterProcessQueryCtx *curr_ctx = get_self_context(q_ctx);
    CHECK_WARNING_RETURN(curr_ctx != NULL);

    ThreadData& td = TD(q_ctx);
    uint64_t cur_time = td.feedas_cur_time;
    uint64_t show_interval =  PD()->global_params_conf->bes_high_quality_advs_show_interval();
    uint64_t eshow_interval = PD()->global_params_conf->bes_high_quality_advs_eshow_interval();
    uint64_t filter_switch = PD()->global_params_conf->bes_high_quality_filter_switch();
    set<int> match_type_black_list;
    parse_string_into_int_set(PD()->global_params_conf->bes_high_quality_match_type_black_list(),
                    match_type_black_list);
    std::set<uint64_t> idea_id_set;
    uint32_t show_adv_size = curr_ctx->_asp_show_session.show_adv_size();
    for (uint32_t idx = 0; idx < show_adv_size; ++idx) {
        const feed::usercenter::ShowAdv *show_adv =
            &curr_ctx->_asp_show_session.show_adv(idx);
        if (show_adv->has_idea_id() && show_adv->has_winfo_id() &&
                show_adv->has_plan_id() && show_adv->has_match_type() && show_adv->has_show_time()) {
            td.bes_high_quality_advs_info[BHQ_SHOW_NUM]++;
            if (!((1 << BHQ_SHOW_TIME_FILTER) & filter_switch)) {
                if (cur_time > show_adv->show_time() + show_interval) {
                    td.bes_high_quality_advs_info[BHQ_SHOW_TIME_FILTER]++;
                    CDEBUG_LOG("BHQ_SHOW_TIME_FILTER [%lu]" , show_adv->idea_id());
                    continue;
                }
            }
            if (!((1 << BHQ_ESHOW_TIME_FILTER) & filter_switch)) {
                if (show_adv->has_eshow_time()) {
                    td.bes_high_quality_advs_info[BHQ_ESHOW_NUM]++;
                    if (cur_time < show_adv->eshow_time() + eshow_interval) {
                        td.bes_high_quality_advs_info[BHQ_ESHOW_TIME_FILTER]++;
                        CDEBUG_LOG("BHQ_ESHOW_TIME_FILTER [%lu]" , show_adv->idea_id());
                        continue;
                    }
                }
            }
            if (!((1 << BHQ_MATCH_TYPE_FILTER) & filter_switch)) {
                if (g_switches_on(bes_high_quality_match_type_black_list)) {
                    if (match_type_black_list.count(show_adv->match_type()) != 0) {
                            td.bes_high_quality_advs_info[BHQ_MATCH_TYPE_FILTER]++;
                            CDEBUG_LOG("BHQ_MATCH_TYPE_FILTER [%lu] in black_list" , show_adv->idea_id());
                                continue;
                    }
                } else {
                    if (show_adv->match_type() == MATCH_TYPE_LBS_BIZ_RGN ||
                        show_adv->match_type() == MATCH_TYPE_LBS_PLACE ||
                        show_adv->match_type() == MATCH_TYPE_SEARCH_QUERY_WIDE ||
                        show_adv->match_type() == MATCH_TYPE_KAIWU ||
                        show_adv->match_type() == MATCH_TYPE_RT_PRODUCT ||
                        show_adv->match_type() == MATCH_TYPE_RT ||
                        show_adv->match_type() == MATCH_TYPE_SKU ||
                        show_adv->match_type() == MATCH_TYPE_RT_TAG ||
                        show_adv->match_type() == MATCH_TYPE_LBS_CIRCLE) {
                        td.bes_high_quality_advs_info[BHQ_MATCH_TYPE_FILTER]++;
                        CDEBUG_LOG("BHQ_MATCH_TYPE_FILTER [%lu]" , show_adv->idea_id());
                        continue;
                    }
                }
            }
            if (!((1 << BHQ_PLANID_FILTER) & filter_switch)) {
                    if (xbuiltin::RESULT_FOUND != MDict::seek<BES_HIGH_QUALITY_PLANID, dict::PlanidDict>
                            (show_adv->plan_id())) {
                        td.bes_high_quality_advs_info[BHQ_PLANID_FILTER]++;
                        CDEBUG_LOG("BHQ_PLANID_FILTER [%lu]" , show_adv->idea_id());
                        continue;
                    }
            }
            if (!((1 << BHQ_DEDUP_FILTER) & filter_switch)) {
                if (idea_id_set.find(show_adv->idea_id()) != idea_id_set.end()) {
                    td.bes_high_quality_advs_info[BHQ_DEDUP_FILTER]++;
                    CDEBUG_LOG("BHQ_DEDUP_FILTER [%lu]" , show_adv->idea_id());
                    continue;
                }
            }
            idea_id_set.insert(show_adv->idea_id());
            td.bes_high_quality_advs_info[BHQ_REQUEST_NUM]++;
            td._high_quality_advs.push_back(HighQualityAdvItem(show_adv->idea_id(),
                        show_adv->match_type(), show_adv->winfo_id(),
                        show_adv->plan_id()%4, show_adv->show_time()));
            CDEBUG_LOG("BHQ insert show_adv[%u]: ideaid[%lu] match_type[%u] winfoid[%lu] planid[%lu]",
                    idx, show_adv->idea_id(), show_adv->match_type(), show_adv->winfo_id(),
                    show_adv->plan_id());
        }
    }
    return 0;
}

int UserCenterProcessModule::fill_show_set(im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    UserCenterProcessQueryCtx *curr_ctx = get_self_context(q_ctx);
    CHECK_WARNING_RETURN(curr_ctx != NULL);

    ThreadData& td = TD(q_ctx);
    uint32_t show_adv_size = curr_ctx->_asp_show_session.show_adv_size();
    for (uint32_t idx = 0; idx < show_adv_size; ++idx) {
        const feed::usercenter::ShowAdv *show_adv =
            &curr_ctx->_asp_show_session.show_adv(idx);
        if (show_adv->has_idea_id() && show_adv->has_winfo_id() &&
                show_adv->has_plan_id() && show_adv->has_match_type()) {
            td._high_quality_advs.push_back(HighQualityAdvItem(show_adv->idea_id(),
                        show_adv->match_type(), show_adv->winfo_id(),
                        show_adv->plan_id()%4, show_adv->show_time()));
            CDEBUG_LOG("insert show_adv[%u]: ideaid[%lu] match_type[%u] winfoid[%lu] planid[%lu] showtime[%lu]",
                    idx, show_adv->idea_id(), show_adv->match_type(), show_adv->winfo_id(),
                    show_adv->plan_id(), show_adv->show_time());
        }
    }
    return 0;
}

int UserCenterProcessModule::set_gbdt_trueviewq_fea_value(im::remix::QueryContext* q_ctx,
    std::map<std::string, float> &gbdt_trueviewq_fea_value_map,
    uint64_t ideaid,
    uint32_t cmatch) { 
    CHECK_WARNING_RETURN(q_ctx != NULL);
    UserCenterProcessQueryCtx* curr_ctx = get_self_context(q_ctx);
    CHECK_WARNING_RETURN(curr_ctx != NULL);
    std::map<std::string, std::string> &uc_ideaid_to_slot_duration_map =
        curr_ctx->_uc_ideaid_to_slot_duration_map;
    bsl::string key;
    key.appendf("%u%lu", cmatch, ideaid);
    std::map<std::string, std::string>::iterator iter = uc_ideaid_to_slot_duration_map.find(key.c_str());
    if (iter == uc_ideaid_to_slot_duration_map.end()){
        return -1;
    }
    std::string slot_duration = iter->second;
    std::vector<std::string> temp_vector;
    base::StringSplitter sp(slot_duration.c_str(), ',');        
    while (sp) {
        std::string field1(sp.field(), sp.length());
        temp_vector.push_back(field1);
        ++sp;
    }
    size_t slot_size= temp_vector.size();
    if (slot_size != 12){
        return -1;
    }
    for (size_t i = 1; i < 12; ++i) {
        key.clear();
        key.appendf("slot%d_time", i-1);
        try {
            gbdt_trueviewq_fea_value_map.insert(std::pair<std::string, float>(key.c_str(),
                        boost::lexical_cast<float>(temp_vector[i].c_str())));
        } catch (const boost::bad_lexical_cast &e) {
            CWARNING_LOG("slot[%zu][%s] exception:%s", i, temp_vector[i].c_str(), e.what());
            continue;
        }
        CDEBUG_LOG("adv[%lu] %s is [%s]", ideaid, key.c_str(), temp_vector[i].c_str());
    }
    CDEBUG_LOG("adv[%lu] cmatch is [%u]", ideaid, cmatch);
    gbdt_trueviewq_fea_value_map.insert(std::pair<std::string, float>("cmatch", static_cast<float>(cmatch)));
    CDEBUG_LOG("adv[%lu] cmatch is [%lu]", ideaid, cmatch);
    return 0;
}

uint32_t UserCenterProcessModule::predict_gbdt_trueviewq(im::remix::QueryContext* q_ctx,
           std::map<std::string, float> &gbdt_trueviewq_fea_value_map){
   CHECK_WARNING_RETURN(q_ctx != NULL);
   uint32_t gbdt_trueviewq_model_id = PD()->global_params_conf->gbdt_trueviewq_model_id();
   if (PD()->gbdt_trueviewq_model_map.count(gbdt_trueviewq_model_id) <= 0) {
        CWARNING_LOG("gbdt_trueviewq_model_id[%d] not be loaded", gbdt_trueviewq_model_id);
        return 0;
   }
   GbdtModel* _gbdt_trueviewq_model = PD()->gbdt_trueviewq_model_map[gbdt_trueviewq_model_id];
   CDEBUG_LOG("model_id[%u] get success.", gbdt_trueviewq_model_id);
   uint32_t fea_num = 0;
   uint32_t pv_num = 0;
   float fea_buf[MAX_GBDT_FEA_NUM] = {0.0};
   float pv_buf[MAX_GBDT_PV_NUM] = {0.0};
   if (_gbdt_trueviewq_model->fea_extract(
        fea_buf,
        pv_buf,
        &fea_num,
        &pv_num,
        gbdt_trueviewq_fea_value_map) != 0) {
        CFATAL_LOG("gbdt_roiq_model, fea extract failed");
        return -1;
   }
   CDEBUG_LOG("adv fea_extract success.fea_num[%u] pv_num[%u]",
        fea_num, pv_num );
   double gbdt_trueviewq = 0;
   if (_gbdt_trueviewq_model->predict(
        fea_buf,
        pv_buf,
        fea_num,
        pv_num,
        &gbdt_trueviewq) != 0) {
        gbdt_trueviewq = 0;
        CWARNING_LOG("gbdt_trueviewq_model, predict failed");
        return -1;
   }
   int32_t gbdt_trueviewq_pred = (int32_t)(gbdt_trueviewq * Q_FACTOR);
   CDEBUG_LOG("adv gbdt_trueviewq_predict success, ori_gbdt_trueviewq[%d]", gbdt_trueviewq_pred);
   return gbdt_trueviewq_pred;
}

char CROWD_REMARKET_IMEI_USERID_DICT[] = "crowd_remarket_imei_userid_dict";
char CROWD_REMARKET_USERID_FREQ_DICT[] = "crowd_remarket_userid_freq_dict";
int UserCenterProcessModule::get_bes_crowd_remark_freq_msg(im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    ThreadData& td = TD(q_ctx);
    std::string imei("-");
    if (strlen(td.aspreq_data.device_id) > 0 && td.aspreq_data.device_id[0] != '\0') {
        imei = td.aspreq_data.device_id;
    } 
    feedas::dict::CrowdRemarketImeiUseridFreqDict imei_freq_userids_res;
    if (xbuiltin::RESULT_FOUND == MDict::seek<CROWD_REMARKET_IMEI_USERID_DICT,
            feedas::dict::CrowdRemarketImeiUseridFreqDict>(imei.c_str(), &imei_freq_userids_res)) {
        CDEBUG_LOG("find imei[%s] in imei_userid_dict", imei.c_str());
        td.bes_crowd_remark_need_freq = true;
        for (uint32_t i = 0; i < imei_freq_userids_res.userid_size(); ++i) {
            uint32_t user_id = imei_freq_userids_res.userid(i);
            feedas::dict::CrowdRemarketClickFreqDict eshow_or_click_freq_res;
            if (xbuiltin::RESULT_FOUND == MDict::seek<CROWD_REMARKET_USERID_FREQ_DICT,
                    feedas::dict::CrowdRemarketClickFreqDict>(user_id, &eshow_or_click_freq_res)) {
                CDEBUG_LOG("find userid[%u] eshow or click freq msg", user_id);
                uint32_t eshow_count = eshow_or_click_freq_res.eshow_count();
                uint32_t eshow_freq_time_interval = eshow_or_click_freq_res.eshow_freq_time_interval();
                uint32_t click_count = eshow_or_click_freq_res.click_count();
                uint32_t click_freq_time_interval = eshow_or_click_freq_res.click_freq_time_interval();
                if (td.bes_crowd_remark_freq_msg_map.find(user_id) == td.bes_crowd_remark_freq_msg_map.end()) {
                    CDEBUG_LOG("set userid[%u] eshow count[%u] time[%u] and click[%u] time[%u] to map", 
                            user_id, eshow_count, eshow_freq_time_interval, click_count, click_freq_time_interval);
                    td.bes_crowd_remark_freq_msg_map[user_id] = std::vector<uint32_t>();
                    td.bes_crowd_remark_freq_msg_map[user_id].push_back(click_count);
                    td.bes_crowd_remark_freq_msg_map[user_id].push_back(click_freq_time_interval);
                    td.bes_crowd_remark_freq_msg_map[user_id].push_back(eshow_count);
                    td.bes_crowd_remark_freq_msg_map[user_id].push_back(eshow_freq_time_interval);
                }
            }
        }
    }
    return 0;
}

char CROWD_TAG_CLICK_FREQ_DICT[] = "crowd_tag_click_freq_dict";
int UserCenterProcessModule::get_bes_smart_crowd_freq_msg(im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    ThreadData& td = TD(q_ctx);
    for (size_t i = 0; i < td.bes_target_tag_vec.size(); ++i) {
        uint32_t tmp_bes_target_tag_vec = td.bes_target_tag_vec[i];
        td.bes_freq_control_tag[tmp_bes_target_tag_vec] = 0; 
        const feed::feedas::new_dict::z::AutoMediaMiningtypeUseridDict::V* dict_result_ptr = NULL;
        const feed::feedas::new_dict::z::CrowdTagClickFreqDict::V* eshow_or_click_freq_res = NULL; 
        dict_result_ptr = AutoMediaMiningtypeUseridDict::seek(tmp_bes_target_tag_vec);
        eshow_or_click_freq_res = CrowdTagClickFreqDict::seek(tmp_bes_target_tag_vec);
        if (dict_result_ptr != NULL && eshow_or_click_freq_res != NULL) {
            td.bes_crowd_tag_need_freq = true;
            CDEBUG_LOG("in automedia_miningtype_userid_dict (UserCenter) "
                        "found bes_target_tag[%u]",
                        tmp_bes_target_tag_vec);
            uint32_t user_id_size = dict_result_ptr->user_id_size();  //根据tag查询词典，获取userid_list
            for (int idx = 0; idx < user_id_size; ++idx) {
                uint64_t tmp_user_id = dict_result_ptr->user_id(idx);  //获取userid
                td.automedia_userid_tag[tmp_user_id].insert(tmp_bes_target_tag_vec);
            }
            uint32_t eshow_count = eshow_or_click_freq_res->eshow_count();
            uint32_t eshow_freq_time_interval = eshow_or_click_freq_res->eshow_freq_time_interval();
            uint32_t click_count = eshow_or_click_freq_res->click_count();
            uint32_t click_freq_time_interval = eshow_or_click_freq_res->click_freq_time_interval();
            if (td.bes_crowd_tag_freq_msg_map.find(tmp_bes_target_tag_vec) == td.bes_crowd_tag_freq_msg_map.end()) {
                CDEBUG_LOG("set tag[%u] eshow count[%u] time[%u] and click[%u] time[%u] to map", 
                        tmp_bes_target_tag_vec, eshow_count, eshow_freq_time_interval, click_count, click_freq_time_interval);
                td.bes_crowd_tag_freq_msg_map[tmp_bes_target_tag_vec].emplace_back(click_count);
                td.bes_crowd_tag_freq_msg_map[tmp_bes_target_tag_vec].emplace_back(click_freq_time_interval);
                td.bes_crowd_tag_freq_msg_map[tmp_bes_target_tag_vec].emplace_back(eshow_count);
                td.bes_crowd_tag_freq_msg_map[tmp_bes_target_tag_vec].emplace_back(eshow_freq_time_interval);
            }
        }
    }
    return 0;
}

bool UserCenterProcessModule::bes_smart_crowd_freq(im::remix::QueryContext* q_ctx, const feed::usercenter::Adv &adv) {
    if (q_ctx == NULL) {
        CWARNING_LOG("q_ctx is NULL!");
        return false;
    }
    UserCenterProcessQueryCtx *curr_ctx = get_self_context(q_ctx);
    if (curr_ctx == NULL) {
        CWARNING_LOG("curr_ctx is NULL!");
        return false;
    }
    ThreadData& td = TD(q_ctx);
    uint64_t userid = 0;
    if (adv.has_userid()) {
        userid = adv.userid(); 
    } else {
        return false;
    }
    if (td.automedia_userid_tag.find(userid) == td.automedia_userid_tag.end()) {
        return false;
    }
    uint64_t click_time_interval = 0;
    uint64_t show_time_interval = 0;
    time_t now;
    if (FLAGS_bda_test) {
        now = FREQ_NOW_BDA;
    } else {
        now = td.feedas_cur_time;
    }
    if (g_switches_on(fix_freq_control_new)) {
        if (adv.has_click_time()) {
            uint64_t click_time = adv.click_time();
            click_time_interval = now - click_time/1000;
            if ((now + SECOND_ONE_HOUR * 8)/SECOND_ONE_DAY != (click_time + SECOND_ONE_HOUR * 8 * 1000)/SECOND_ONE_DAY_MS) {
                return false;
            }
        }

        if (adv.has_eshow_time()) {
            uint64_t eshow_time = adv.eshow_time();
            show_time_interval = now - eshow_time;
            if ((now + SECOND_ONE_HOUR * 8)/SECOND_ONE_DAY != (eshow_time + SECOND_ONE_HOUR * 8)/SECOND_ONE_DAY) {
                return false;
            }
        }
    } else {
        if (adv.has_click_time()) {
            uint64_t click_time = adv.click_time();
            click_time_interval = now - click_time/1000;
            if (now/SECOND_ONE_DAY != click_time/SECOND_ONE_DAY_MS) {
                return false;
            }
        } 
        if (adv.has_eshow_time()) {
            uint64_t eshow_time = adv.eshow_time();
            show_time_interval = now - eshow_time;
            if (now/SECOND_ONE_DAY != eshow_time/SECOND_ONE_DAY) {
                return false;
            }
        }
    }
    bool is_filter_user = false;
    const std::unordered_set<uint32_t>& user_tag_set = td.automedia_userid_tag[userid];
    for(std::unordered_set<uint32_t>::const_iterator tag_iter = user_tag_set.begin(); tag_iter != user_tag_set.end(); ++tag_iter) {
        uint32_t tmp_tag = *tag_iter;
        if (td.bes_crowd_tag_freq_msg_map.find(tmp_tag) != td.bes_crowd_tag_freq_msg_map.end()) {
            CDEBUG_LOG("user[%lu] tag[%u] need freq", userid, tmp_tag);
            if (td.bes_crowd_tag_freq_msg_map[tmp_tag].size() != 4) {
                continue;
            }

            uint32_t click_count = td.bes_crowd_tag_freq_msg_map[tmp_tag][0];
            uint32_t click_freq_time_interval = td.bes_crowd_tag_freq_msg_map[tmp_tag][1];
            uint32_t eshow_count = td.bes_crowd_tag_freq_msg_map[tmp_tag][2];
            uint32_t eshow_freq_time_interval = td.bes_crowd_tag_freq_msg_map[tmp_tag][3];
            if (click_count > 0 && curr_ctx->_upin_tag_click_dedup_table[tmp_tag] >= click_count) {
                CDEBUG_LOG("bes_smart_crowd_freq clk_cnt[%u] click_freq_limit[%u], "
                        "click_freq_time[%u]", curr_ctx->_upin_tag_click_dedup_table[tmp_tag], 
                        click_count, click_freq_time_interval);
                td.bes_freq_control_tag[tmp_tag] = 1; 
                is_filter_user = true;
                continue;
            } else if (eshow_count > 0 && curr_ctx->_upin_tag_eshow_dedup_table[tmp_tag] >= eshow_count) {
                CDEBUG_LOG("bes_smart_crowd_freq eshow_cnt[%u] eshow_freq_limit[%u], "
                                "eshow_freq_time[%u]", curr_ctx->_upin_tag_eshow_dedup_table[tmp_tag], 
                                eshow_count, eshow_freq_time_interval);
                td.bes_freq_control_tag[tmp_tag] = 2; 
                is_filter_user = true;
                continue;
            }
            if (click_count > 0 && adv.has_is_click() && adv.is_click() 
                && adv.has_click_time() && click_time_interval < click_freq_time_interval) {
                curr_ctx->_upin_tag_click_dedup_table[tmp_tag]++;
                if (curr_ctx->_upin_tag_click_dedup_table[tmp_tag] >= click_count) {
                    CDEBUG_LOG("bes_smart_crowd_freq clk_cnt[%u] click_freq_limit[%u], "
                            "click_time[%u] click_freq_time[%u]", curr_ctx->_upin_tag_click_dedup_table[tmp_tag], 
                            click_count, click_time_interval, click_freq_time_interval);
                    td.bes_freq_control_tag[tmp_tag] = 1; 
                    is_filter_user = true;
                    continue;
                }
            }
            if (eshow_count > 0) {
                if (adv.has_eshow_time()) {
                    if (show_time_interval < eshow_freq_time_interval) {
                        curr_ctx->_upin_tag_eshow_dedup_table[tmp_tag]++;
                        if (curr_ctx->_upin_tag_eshow_dedup_table[tmp_tag] >= eshow_count) {
                            CDEBUG_LOG("bes_smart_crowd_freq eshow_cnt[%u] eshow_freq_limit[%u], "
                                    "eshow_time[%u] eshow_freq_time[%u]", curr_ctx->_upin_tag_eshow_dedup_table[tmp_tag], 
                                    eshow_count, show_time_interval, eshow_freq_time_interval);
                            td.bes_freq_control_tag[tmp_tag] = 2; 
                            is_filter_user = true;
                            continue;
                        }
                    }
                } else if (adv.has_is_click() && adv.is_click() && adv.has_click_time()) {
                    if (click_time_interval < eshow_freq_time_interval) {
                        curr_ctx->_upin_tag_eshow_dedup_table[tmp_tag]++;
                        if (curr_ctx->_upin_tag_eshow_dedup_table[tmp_tag] >= eshow_count) {
                            CDEBUG_LOG("bes_smart_crowd_freq eshow_cnt[%u] eshow_freq_limit[%u], "
                                    "click_time[%u] eshow_freq_time[%u]", curr_ctx->_upin_tag_eshow_dedup_table[tmp_tag], 
                                    eshow_count, click_time_interval, eshow_freq_time_interval);
                            td.bes_freq_control_tag[tmp_tag] = 2; 
                            is_filter_user = true;
                            continue;
                        }
                    }
                }
            }
        }
    }
    return is_filter_user;
}

bool UserCenterProcessModule::bes_crowd_remarket_freq(im::remix::QueryContext* q_ctx, 
        uint32_t userid, uint64_t show_time_interval, bool is_click) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    UserCenterProcessQueryCtx *curr_ctx = get_self_context(q_ctx);
    CHECK_WARNING_RETURN(curr_ctx != NULL);

    ThreadData& td = TD(q_ctx);
    if (td.bes_crowd_remark_need_freq && 
            td.bes_crowd_remark_freq_msg_map.find(userid) != td.bes_crowd_remark_freq_msg_map.end()) {
        CDEBUG_LOG("userid[%u] need freq", userid);
        if (td.bes_crowd_remark_freq_msg_map[userid].size() != 4) {
            CDEBUG_LOG("userid freq msg count not equal 4.");
            return false;
        }
        uint32_t click_count = td.bes_crowd_remark_freq_msg_map[userid][0];
        uint32_t click_freq_time_interval = td.bes_crowd_remark_freq_msg_map[userid][1];
        uint32_t eshow_count = td.bes_crowd_remark_freq_msg_map[userid][2];
        uint32_t eshow_freq_time_interval = td.bes_crowd_remark_freq_msg_map[userid][3];
        if (g_switches_on(crowd_remarket_click_freq) && is_click) {
            curr_ctx->_upin_user_click_dedup_table[userid]++;
            if (curr_ctx->_upin_user_click_dedup_table[userid] >= click_count &&
                    show_time_interval < click_freq_time_interval) {
                CDEBUG_LOG("need click freq. clk_cnt[%u] click_freq_limit[%u], "
                        "click_time[%u] click_freq_time[%u]", curr_ctx->_upin_user_click_dedup_table[userid], 
                        click_count, show_time_interval, click_freq_time_interval);
                return true;
            }
        }

        if (g_switches_on(crowd_remarket_eshow_freq)) {
            if (curr_ctx->_upin_user_dedup_table[userid] >= eshow_count && 
                    show_time_interval < eshow_freq_time_interval) {
                CDEBUG_LOG("need eshow freq. eshow_cnt[%u] eshow_freq_limit[%u], "
                        "eshow_time[%u] eshow_freq_time[%u]", curr_ctx->_upin_user_dedup_table[userid], 
                        eshow_count, show_time_interval, eshow_freq_time_interval);
                return true;
            }
        }
    }
    return false;
}


char DEEPLINK_USER_FREQ_DICT[] = "deeplink_user_freq_dict";
char DEEPLINK_COMPANY_FREQ_DICT[] = "deeplink_same_company_freq_dict";
char DEEPLINK_USER_LIST_FREQ_DICT[] = "deeplink_user_list_freq_dict";
char DEEPLINK_PLAN_WINFO_FREQ_USER_DICT[] = "deeplink_plan_winfo_freq_user_dict";
char DEEPLINK_NOVEL_COMPANY_FREQ_DICT[] = "deeplink_novel_same_company_freq_dict";
char DEEPLINK_NOVEL_USER_LIST_FREQ_DICT[] = "deeplink_novel_user_list_freq_dict";
char DEEPLINK_FIRST_INTERACTIVE_USER_DICT[] = "deeplink_first_interactive_user_dict";
char VERTICAL_SRCID_TO_GROUP_DICT[] = "vertical_srcid_to_group_dict";
char VERTICAL_COMPANY_FREQ_DICT[] = "vertical_company_freq_dict";
char VERTICAL_USER_LIST_FREQ_DICT[] = "vertical_user_list_freq_dict";

int UserCenterProcessModule::fill_dedup_with_adv(
        im::remix::QueryContext* q_ctx,
        uint32_t src_id, uint32_t idx,
        const feed::usercenter::Adv &adv,
        bool adv_is_true_view) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    UserCenterProcessQueryCtx* curr_ctx = get_self_context(q_ctx);
    CHECK_WARNING_RETURN(curr_ctx != NULL);

    if (curr_ctx->_upin_dedup_src_set.find(src_id)
            == curr_ctx->_upin_dedup_src_set.end()) {
        CDEBUG_LOG("asplog_src_id[%u] not in upin_dedup_src_set, return", src_id);
        return -1;
    }
    
    if (g_switches_on(enable_intentservice_eshow2click) && adv.is_click() && adv.has_click_time()) {
        curr_ctx->_upin_asp_log_time = adv.click_time()/1000;
        CDEBUG_LOG("click adv freq use click_time[%lu]", curr_ctx->_upin_asp_log_time);
    } else {
        curr_ctx->_upin_asp_log_time = adv.eshow_time();
    }
    uint64_t asp_log_time = curr_ctx->_upin_asp_log_time;
    uint64_t cur_time = TD(q_ctx).feedas_cur_time;
    // 定义广告曝光时间间隔
    uint64_t show_time_interval = cur_time - asp_log_time;

    ThreadData& td = TD(q_ctx);
    const std::string& novel_ue_independent_srcids = PD()->global_params_conf->novel_ue_independent_srcids();
    const std::string& vertical_uv_dedup_srcids = PD()->global_params_conf->vertical_uv_dedup_srcids();
    uint64_t winfoid = 0;
    uint64_t ideaid = 0;
    uint64_t planid = 0;
    uint64_t unitid = 0;
    uint32_t userid = 0;
    // 不是真实曝光 而未过滤掉的adv
    feed::usercenter::Adv adv_is_not_true_view;
    if (adv.has_winfoid()) {
        winfoid = adv.winfoid();
        uint32_t upin_winfo_dedup_freq = curr_ctx->_upin_winfo_dedup_freq;
        curr_ctx->_upin_winfo_dedup_table[winfoid]++;
        CDEBUG_LOG("src_id[%u] adv[%u] winfoid[%lu] count[%u]", 
                src_id, idx, winfoid, curr_ctx->_upin_winfo_dedup_table[winfoid]);
        uint64_t winfo_freq_time_interval = curr_ctx->_upin_winfo_freq_time_interval;
        if (g_switches_on(is_not_trueview) && !adv_is_true_view) {
            winfo_freq_time_interval = static_cast<uint64_t>(winfo_freq_time_interval * curr_ctx->_freq_control_time_interval_ratio);
            CDEBUG_LOG("src_id[%u] adv[%u] winfoid[%lu] winfo_freq_time_interval[%lu]",
                src_id, idx, winfoid, winfo_freq_time_interval);
        }
        bool is_upin_winfo_in_freq_interval = show_time_interval < winfo_freq_time_interval;
        if (is_upin_winfo_in_freq_interval
                && (curr_ctx->_upin_winfo_dedup_table[winfoid] >= upin_winfo_dedup_freq)) {
            curr_ctx->_upin_winfo_dedup_set.insert(winfoid);
            CDEBUG_LOG("src_id[%u] adv[%u] insert winfoid[%lu] in time interval[%d]",
                    src_id, idx, winfoid, is_upin_winfo_in_freq_interval);
        }
        // 如果adv_is_true_view=false，该广告未真实曝光，则需要记录该广告的信息
        if (g_switches_on(is_not_trueview) && !adv_is_true_view &&
                !is_upin_winfo_in_freq_interval && show_time_interval < curr_ctx->_upin_winfo_freq_time_interval) {
            adv_is_not_true_view.set_winfoid(winfoid);
            CDEBUG_LOG("src_id[%u] adv_is_not_true_view[%u] winfoid[%lu] show_time_interval[%lu] "\
                    "winfo_freq_time_interval[%lu]",
                    src_id, idx, winfoid, show_time_interval, winfo_freq_time_interval);
        }

        if (g_switches_on(ocpc_plus_freq_control_winfo_dedup)) {
            uint32_t ocpc_plus_upin_winfo_dedup_freq = curr_ctx->_ocpc_plus_upin_winfo_dedup_freq;
            curr_ctx->_ocpc_plus_upin_winfo_dedup_table[winfoid]++;
            CDEBUG_LOG("src_id[%u] adv[%u] ocpc_plus_winfoid[%lu] count[%u]",
                       src_id, idx, winfoid, curr_ctx->_ocpc_plus_upin_winfo_dedup_table[winfoid]);
            uint64_t ocpc_plus_winfo_freq_time_interval = curr_ctx->_ocpc_plus_upin_winfo_freq_time_interval;
            bool is_ocpc_plus_upin_winfo_in_freq_interval = show_time_interval < ocpc_plus_winfo_freq_time_interval;
            if (is_ocpc_plus_upin_winfo_in_freq_interval
                    && (curr_ctx->_ocpc_plus_upin_winfo_dedup_table[winfoid] >= ocpc_plus_upin_winfo_dedup_freq)) {

                curr_ctx->_ocpc_plus_upin_winfo_dedup_set.insert(winfoid);
                CDEBUG_LOG("src_id[%u] adv[%u] insert ocpc_plus_winfoid[%lu] in time interval[%d]",
                           src_id, idx, winfoid, is_ocpc_plus_upin_winfo_in_freq_interval);
            }
        }
        
        if (g_switches_on(program_freq_control)) {
            if (show_time_interval < curr_ctx->_prog_winfo_freq_time_interval) {
                curr_ctx->_prog_winfo_dedup_set.insert(adv.winfoid());
                CDEBUG_LOG("insert prog_winfo[%lu] into prog_winfo_dedup_set", adv.winfoid());
            }
        }

        // bes plan winfo freq: winfo freq
        if (adv.has_is_click() && adv.is_click()) {
            if (adv.has_userid()) {
                uint32_t userid = adv.userid();
                bool nature_day_freq = false;

                // 自然日频控
                // 开关enable_intentservice_eshow2click打开后使用click_time作为频控依据
                // 意图中台回传的eshow_time单位是s, click_time单位是ms
                if (g_switches_on(enable_intentservice_eshow2click) && adv.has_click_time()) {
                    uint64_t click_time = adv.click_time();
                    time_t now;
                    if (FLAGS_bda_test) {
                        now = FREQ_NOW_BDA;
                        CDEBUG_LOG("bda now[%u]", now);
                    } else {
                        now = time(0);
                    }
                    if (g_switches_on(bes_fix_freq_control)) {
                        if ((now + SECOND_ONE_HOUR * 8)/SECOND_ONE_DAY == (click_time + SECOND_ONE_HOUR * 8 * 1000)/SECOND_ONE_DAY_MS) {
                            nature_day_freq = true;
                            CDEBUG_LOG("src_id[%lu] userid[%lu] winfoid[%llu] click_time[%llu] nature_day_freq[%u]",
                                            src_id, userid, winfoid, click_time, nature_day_freq);
                        }
                    } else if (now/SECOND_ONE_DAY == click_time/SECOND_ONE_DAY_MS) {
                        nature_day_freq = true;
                        CDEBUG_LOG("src_id[%u] userid[%u] winfoid[%u] now[%u] click_time[%u] nature_day_freq[%u]",
                                            src_id, userid, winfoid, now, click_time, nature_day_freq);
                    }
                } else if (g_switches_on(bes_fix_freq_control) && adv.has_eshow_time()) {
                    uint64_t eshow_time = adv.eshow_time();
                    time_t now = time(0);
                    // 判断点击时间是否和当前时间是同一天
                    if ((now + SECOND_ONE_HOUR * 8)/SECOND_ONE_DAY == (eshow_time + SECOND_ONE_HOUR * 8)/SECOND_ONE_DAY) {
                        nature_day_freq = true;
                        CDEBUG_LOG("src_id[%lu] userid[%lu] winfoid[%llu] click time is today, set nature_day_freq[%u]", src_id, userid, winfoid, nature_day_freq);
                    }
                } else if (!g_switches_on(enable_intentservice_eshow2click) && g_switches_on(user_deeplink_nature_day) && adv.has_eshow_time()) {
                    uint64_t eshow_time = adv.eshow_time();
                    time_t now = time(0);
                    // 判断点击时间是否和当前时间是同一天
                    if (now/SECOND_ONE_DAY == eshow_time/SECOND_ONE_DAY) {
                        nature_day_freq = true;
                        CDEBUG_LOG("src_id[%u] userid[%u] winfoid[%u] click time is today, set nature_day_freq[%u]", src_id, userid, winfoid, nature_day_freq);
                    }
                }

                // 判断广告所属user是否需要做winfo维度频控
                // 条件1：userid命中plan_winfo频控词典
                // 条件2：词典配置的频控维度为winfo维度
                if (!g_switches_on(user_deeplink_nature_day) || (g_switches_on(user_deeplink_nature_day) && nature_day_freq)) {
                    feedas::dict::DeeplinkPlanWinfoFreqUserDict plan_winfo_freq_user_res;
                    if (xbuiltin::RESULT_FOUND == MDict::seek<DEEPLINK_PLAN_WINFO_FREQ_USER_DICT,
                            feedas::dict::DeeplinkPlanWinfoFreqUserDict>(src_id, userid, &plan_winfo_freq_user_res)) {
                        if (plan_winfo_freq_user_res.freq_type() == BES_USER_WINFO_FREQ) {
                            curr_ctx->_upin_winfo_dedup_set.emplace(winfoid);
                            CDEBUG_LOG("src_id[%u] userid[%u] winfoid[%u] freq_type[%u] add to winfo_dedup_set", src_id, userid, winfoid, BES_USER_WINFO_FREQ);
                        } else {
                            CDEBUG_LOG("src_id[%u] userid[%u] winfoid[%u] freq_type[%u], not winfo freq", src_id, userid, winfoid, plan_winfo_freq_user_res.freq_type());
                        }
                    }// end seek dict
                } // end nature_day_freq

                CDEBUG_LOG("src_id[%u] userid[%u]  winfoid[%u] bes winfo freq", src_id, userid, winfoid);

            } // end has_userid
        } // end deeplink_plan_winfo_freq

    } else {
        CDEBUG_LOG("src_id[%u] adv[%u] has no winfoid", src_id, idx);
    }

    if (adv.has_ideaid()) {
        ideaid = adv.ideaid();
        uint32_t upin_ideaid_dedup_freq = curr_ctx->_upin_ideaid_dedup_freq;

        curr_ctx->_upin_ideaid_dedup_table[ideaid]++;
        CDEBUG_LOG("src_id[%u] adv[%u] ideaid[%lu] count[%u]", 
                src_id, idx, ideaid, curr_ctx->_upin_ideaid_dedup_table[ideaid]);

        uint64_t ideaid_freq_time_interval = curr_ctx->_upin_ideaid_freq_time_interval;
        if (g_switches_on(is_not_trueview) && !adv_is_true_view) {
            ideaid_freq_time_interval = static_cast<uint64_t>(ideaid_freq_time_interval * curr_ctx->_freq_control_time_interval_ratio);
            CDEBUG_LOG("src_id[%u] adv[%u] ideaid[%lu] ideaid_freq_time_interval[%lu]",
                src_id, idx, ideaid, ideaid_freq_time_interval);
        }
        bool is_upin_ideaid_in_freq_interval = show_time_interval < ideaid_freq_time_interval;
        bool is_upin_ideaid_in_freq_num = curr_ctx->_cur_cuid_eshow_adv_num < curr_ctx->_upin_ideaid_freq_adv_num; 
        if (is_upin_ideaid_in_freq_interval
                && (!g_switches_on(eshow_adv_num_freq_control) || is_upin_ideaid_in_freq_num)
                && (curr_ctx->_upin_ideaid_dedup_table[ideaid] >= upin_ideaid_dedup_freq)) {
            curr_ctx->_upin_ideaid_dedup_set.insert(ideaid);
            CDEBUG_LOG("src_id[%u] adv[%u] insert ideaid[%lu] in time interval[%d]",
                    src_id, idx, ideaid, is_upin_ideaid_in_freq_interval);
        }
        if (g_switches_on(multarget_weight_price)) {
            if (TD(q_ctx)._latest_freq_control_idea.timestamp < asp_log_time) {
                TD(q_ctx)._latest_freq_control_idea.timestamp = asp_log_time;
                TD(q_ctx)._latest_freq_control_idea.ideaid = ideaid;
            }
            CDEBUG_LOG("latest ideaid[%lu] timestamp[%lu]", TD(q_ctx)._latest_freq_control_idea.ideaid, TD(q_ctx)._latest_freq_control_idea.timestamp);
        }
        
        if (g_switches_on(is_not_trueview) && !adv_is_true_view &&
                !is_upin_ideaid_in_freq_interval && show_time_interval < curr_ctx->_upin_ideaid_freq_time_interval) {
            adv_is_not_true_view.set_ideaid(ideaid);
            CDEBUG_LOG("src_id[%u] adv_is_not_true_view[%u] ideaid[%lu] show_time_interval[%lu] "\
                    "ideaid_freq_time_interval[%lu]",
                    src_id, idx, ideaid, show_time_interval, ideaid_freq_time_interval);
        }

        if (g_switches_on(ocpc_plus_freq_control_idea_dedup)) {
            uint32_t ocpc_plus_upin_ideaid_dedup_freq = curr_ctx->_ocpc_plus_upin_ideaid_dedup_freq;
            curr_ctx->_ocpc_plus_upin_ideaid_dedup_table[ideaid]++;
            CDEBUG_LOG("src_id[%u] adv[%u] ocpc_plus_ideaid[%lu] count[%u]",
                       src_id, idx, ideaid, curr_ctx->_ocpc_plus_upin_ideaid_dedup_table[ideaid]);
            uint64_t ocpc_plus_ideaid_freq_time_interval = curr_ctx->_ocpc_plus_upin_ideaid_freq_time_interval;
            bool is_ocpc_plus_upin_ideaid_in_freq_interval = show_time_interval < ocpc_plus_ideaid_freq_time_interval;
            if (is_ocpc_plus_upin_ideaid_in_freq_interval
                && (curr_ctx->_ocpc_plus_upin_ideaid_dedup_table[ideaid] >= ocpc_plus_upin_ideaid_dedup_freq)) {

                curr_ctx->_ocpc_plus_upin_ideaid_dedup_set.insert(ideaid);
                CDEBUG_LOG("src_id[%u] adv[%u] insert ocpc_plus_ideaid[%lu] in time interval[%d]",
                           src_id, idx, ideaid, is_ocpc_plus_upin_ideaid_in_freq_interval);
            }
        }

        if (is_upin_ideaid_in_freq_interval) {
            TD(q_ctx)._history_ideaid_table[ideaid]++;
            CDEBUG_LOG("src_id[%u] adv[%u] richq ideaid[%lu] count[%u]", 
                    src_id, idx, ideaid, TD(q_ctx)._history_ideaid_table[ideaid]);
        } else {
            CDEBUG_LOG("src_id[%u] adv[%u] richq ideaid[%lu] beyond control time", 
                    src_id, idx, ideaid);
        } 
        
        if (g_switches_on(program_freq_control)) {
            if (show_time_interval < curr_ctx->_prog_ideaid_freq_time_interval) {
                curr_ctx->_prog_ideaid_dedup_set.insert(adv.ideaid());
                CDEBUG_LOG("insert prog_ideaid[%lu] into prog_ideaid_dedup_set", adv.ideaid());
            }
        }

    } else {
        CDEBUG_LOG("src_id[%u] adv[%u] has no ideaid", src_id, idx);
    }

    if (adv.has_planid()) {
        planid = adv.planid();
        uint32_t upin_planid_dedup_freq = curr_ctx->_upin_planid_dedup_freq;

        curr_ctx->_upin_planid_dedup_table[planid]++;
        CDEBUG_LOG("src_id[%u] adv[%u] planid[%lu] count[%u]", 
                src_id, idx, planid, curr_ctx->_upin_planid_dedup_table[planid]);

        uint64_t planid_freq_time_interval = curr_ctx->_upin_planid_freq_time_interval;
        if (g_switches_on(is_not_trueview) && !adv_is_true_view) {
            planid_freq_time_interval = static_cast<uint64_t>(planid_freq_time_interval * curr_ctx->_freq_control_time_interval_ratio);
            CDEBUG_LOG("src_id[%u] adv[%u] planid[%lu] planid_freq_time_interval[%lu]",
                src_id, idx, planid, planid_freq_time_interval);
        }
        bool is_upin_planid_in_freq_interval = show_time_interval < planid_freq_time_interval;
        if (is_upin_planid_in_freq_interval
                && (curr_ctx->_upin_planid_dedup_table[planid] >= upin_planid_dedup_freq)) {
            curr_ctx->_upin_planid_dedup_set.insert(planid);
            CDEBUG_LOG("src_id[%u] adv[%u] insert planid[%lu] in time interval[%d]",
                    src_id, idx, planid, is_upin_planid_in_freq_interval);
        }

        if (g_switches_on(is_not_trueview) && !adv_is_true_view &&
                !is_upin_planid_in_freq_interval && show_time_interval < curr_ctx->_upin_planid_freq_time_interval) {
            adv_is_not_true_view.set_planid(planid);
            CDEBUG_LOG("src_id[%u] adv_is_not_true_view[%u] planid[%lu] show_time_interval[%lu] "\
                    "planid_freq_time_interval[%lu]",
                    src_id, idx, planid, show_time_interval, planid_freq_time_interval);
        }

        if (g_switches_on(ocpc_plus_freq_control_plan_dedup)) {
            uint32_t ocpc_plus_upin_planid_dedup_freq = curr_ctx->_ocpc_plus_upin_planid_dedup_freq;
            curr_ctx->_ocpc_plus_upin_planid_dedup_table[planid]++;
            CDEBUG_LOG("src_id[%u] adv[%u] ocpc_plus_planid[%lu] count[%u]",
                       src_id, idx, planid, curr_ctx->_ocpc_plus_upin_planid_dedup_table[planid]);
            uint64_t ocpc_plus_planid_freq_time_interval = curr_ctx->_ocpc_plus_upin_planid_freq_time_interval;
            bool is_ocpc_plus_upin_planid_in_freq_interval = show_time_interval < ocpc_plus_planid_freq_time_interval;
            if (is_ocpc_plus_upin_planid_in_freq_interval
                && (curr_ctx->_ocpc_plus_upin_planid_dedup_table[planid] >= ocpc_plus_upin_planid_dedup_freq)) {

                curr_ctx->_ocpc_plus_upin_planid_dedup_set.insert(planid);
                CDEBUG_LOG("src_id[%u] adv[%u] insert ocpc_plus_planid[%lu] in time interval[%d]",
                           src_id, idx, planid, is_ocpc_plus_upin_planid_in_freq_interval);
            }
        }
        
        if (g_switches_on(program_freq_control)) {
            if (show_time_interval < curr_ctx->_prog_planid_freq_time_interval) {
                curr_ctx->_prog_planid_dedup_set.insert(adv.planid());
                CDEBUG_LOG("insert prog_planid[%lu] into prog_planid_dedup_set", adv.planid());
            }
        }

        // bes plan winfo freq: plan freq
        if (adv.has_is_click() && adv.is_click()) {
            if (adv.has_userid()) {
                uint32_t userid = adv.userid();
                bool nature_day_freq = false;

                // 自然日频控
                // 开关enable_intentservice_eshow2click打开后使用click_time作为频控依据
                // 意图中台回传的eshow_time单位是s, click_time单位是ms
                if (g_switches_on(enable_intentservice_eshow2click) && adv.has_click_time()) {
                    uint64_t click_time = adv.click_time();
                    time_t now;
                    if (FLAGS_bda_test) {
                        now = FREQ_NOW_BDA;
                        CDEBUG_LOG("bda now[%u]", now);
                    } else {
                        now = time(0);
                    }
                    if (g_switches_on(bes_fix_freq_control)) {
                        if ((now + SECOND_ONE_HOUR * 8)/SECOND_ONE_DAY == (click_time + SECOND_ONE_HOUR * 8 * 1000)/SECOND_ONE_DAY_MS) {
                            nature_day_freq = true;
                            CDEBUG_LOG("src_id[%lu] userid[%lu] planid[%llu] click_time[%u] nature_day_freq[%u]",
                                            src_id, userid, planid, click_time, nature_day_freq);
                        }
                    } else if (now/SECOND_ONE_DAY == click_time/SECOND_ONE_DAY_MS) {
                        nature_day_freq = true;
                        CDEBUG_LOG("src_id[%u] userid[%u] planid[%u] now[%u] click_time[%u] nature_day_freq[%u]",
                                            src_id, userid, planid, now, click_time, nature_day_freq);
                    }
                } else if (g_switches_on(bes_fix_freq_control) && adv.has_eshow_time()) {
                    uint64_t eshow_time = adv.eshow_time();
                    time_t now = time(0);
                    // 判断点击时间是否和当前时间是同一天
                    if ((now + SECOND_ONE_HOUR * 8)/SECOND_ONE_DAY == (eshow_time + SECOND_ONE_HOUR * 8)/SECOND_ONE_DAY) {
                        nature_day_freq = true;
                        CDEBUG_LOG("src_id[%lu] userid[%lu] planid[%llu] click time is today, set nature_day_freq[%u]", src_id, userid, planid, nature_day_freq);
                    }
                } else if (!g_switches_on(enable_intentservice_eshow2click) && g_switches_on(user_deeplink_nature_day) && adv.has_eshow_time()) {
                    uint64_t eshow_time = adv.eshow_time();
                    time_t now = time(0);
                    // 判断点击时间是否和当前时间是同一天
                    if (now/SECOND_ONE_DAY == eshow_time/SECOND_ONE_DAY) {
                        nature_day_freq = true;
                        CDEBUG_LOG("src_id[%u] userid[%u] planid[%u] click time is today, set nature_day_freq[%u]", src_id, userid, planid, nature_day_freq);
                    }
                }

                // 判断广告所属user是否需要做plan维度频控
                // 条件1：userid命中plan_winfo频控词典
                // 条件2：词典配置的频控维度为plan维度
                if (!g_switches_on(user_deeplink_nature_day) || (g_switches_on(user_deeplink_nature_day) && nature_day_freq)) {
                    feedas::dict::DeeplinkPlanWinfoFreqUserDict plan_winfo_freq_user_res;
                    if (xbuiltin::RESULT_FOUND == MDict::seek<DEEPLINK_PLAN_WINFO_FREQ_USER_DICT,
                            feedas::dict::DeeplinkPlanWinfoFreqUserDict>(src_id, userid, &plan_winfo_freq_user_res)) {
                        if (plan_winfo_freq_user_res.freq_type() == BES_USER_PLAN_FREQ) {
                            curr_ctx->_upin_planid_dedup_set.emplace(planid);
                            CDEBUG_LOG("src_id[%u] userid[%u] planid[%u] freq_type[%u] add to planid_dedup_set", src_id, userid, planid, BES_USER_PLAN_FREQ);
                        } else {
                            CDEBUG_LOG("src_id[%u] userid[%u] planid[%u] freq_type[%u], not planid freq", src_id, userid, planid, plan_winfo_freq_user_res.freq_type());
                        }
                    } // end seek dict
                } // end nature_day_freq

                CDEBUG_LOG("src_id[%u] userid[%u]  planid[%u] bes plan freq", src_id, userid, planid);

            } // end has_userid
        } // end deeplink_plan_winfo_freq

    } else {
        CDEBUG_LOG("src_id[%u] adv[%u] has no planid", src_id, idx);
    }

    if (adv.has_userid()) {
        userid = adv.userid(); 
        uint32_t upin_user_dedup_freq = curr_ctx->_upin_user_dedup_freq;
        curr_ctx->_upin_user_dedup_table[userid]++;
        CDEBUG_LOG("src_id[%u] adv[%u] userid[%u] count[%u]", 
                src_id, idx, userid, curr_ctx->_upin_user_dedup_table[userid]);

        uint64_t userid_freq_time_interval = curr_ctx->_upin_userid_freq_time_interval;
        uint32_t deeplink_userid_freq_time_interval = 0;
        bool nature_day_freq = false;
        bool need_same_company_freq = false;
        bool hit_same_company_freq = false;
        aspreq_data_t& asp_req = TD(q_ctx).aspreq_data;
        ThreadData& td = TD(q_ctx);
        bool deeplink_user_freq_srcs = false;
        std::string deeplink_freq_srcids = PD()->global_params_conf->enable_deeplink_freq_srcids();
        
        for (int i = 0; i < td.aspreq_data.src_num; i++) {
            int src_id = td.aspreq_data.src_id[i];
            if (is_src_in_config(deeplink_freq_srcids, src_id) &&
                    g_switches_on(enable_novel_deeplink_freq)) {
                CDEBUG_LOG("src_id[%d] in deeplink_freq_srcids[%s]",
                        src_id, deeplink_freq_srcids.c_str());
                deeplink_user_freq_srcs = true;
                break;
            }
        }
        // get userid freq time interval
        if (g_switches_on(deeplink_user_freq) && adv.has_is_click() && adv.is_click()) {
            // 自然日频控
            // 开关enable_intentservice_eshow2click打开后使用click_time作为频控依据
            // 意图中台回传的eshow_time单位是s, click_time单位是ms
            if (g_switches_on(enable_intentservice_eshow2click) && adv.has_click_time()) {
                uint64_t click_time = adv.click_time();
                time_t now;
                if (FLAGS_bda_test) {
                    now = FREQ_NOW_BDA;
                    CDEBUG_LOG("bda now[%u]", now);
                } else {
                    now = time(0);
                }
                if (g_switches_on(bes_fix_freq_control)) {
                    if ((now + SECOND_ONE_HOUR * 8)/SECOND_ONE_DAY == (click_time + SECOND_ONE_HOUR * 8 * 1000)/SECOND_ONE_DAY_MS) {
                        nature_day_freq = true;
                        CDEBUG_LOG("srcid[%lu] userid[%lu] click_time[%llu] nature_day_freq[%u]",
                                        src_id, userid, click_time, nature_day_freq);
                    }
                } else if (now/SECOND_ONE_DAY == click_time/SECOND_ONE_DAY_MS) {
                    nature_day_freq = true;
                    CDEBUG_LOG("srcid[%u] userid[%u] now[%u] click_time[%u] nature_day_freq[%u]",
                                        src_id, userid, now, click_time, nature_day_freq);
                }
            } else if (g_switches_on(bes_fix_freq_control) && adv.has_eshow_time()) {
                uint64_t eshow_time = adv.eshow_time();
                time_t now = time(0);
                // 判断点击时间是否和当前时间是同一天
                if ((now + SECOND_ONE_HOUR * 8)/SECOND_ONE_DAY == (eshow_time + SECOND_ONE_HOUR * 8)/SECOND_ONE_DAY) {
                    nature_day_freq = true;
                    CDEBUG_LOG("userid[%lu] click time is today, set nature_day_freq[%lu]", userid, nature_day_freq);
                }
            } else if (!g_switches_on(enable_intentservice_eshow2click) && g_switches_on(user_deeplink_nature_day) && adv.has_eshow_time()) {
                uint64_t eshow_time = adv.eshow_time();
                time_t now = time(0);
                // 判断点击时间是否和当前时间是同一天
                if (now/SECOND_ONE_DAY == eshow_time/SECOND_ONE_DAY) {
                    nature_day_freq = true;
                    CDEBUG_LOG("userid[%u] click time is today, set nature_day_freq[%u]", userid, nature_day_freq);
                }
            }
            // 同公司userid去重
            if (nature_day_freq && g_switches_on(same_company_deeplink_freq)) {
                if (g_switches_on(enable_novel_deeplink_freq) && 
                        (is_src_in_config(novel_ue_independent_srcids, src_id) || is_src_in_config(vertical_uv_dedup_srcids, src_id)) ){ 
                    if (!g_switches_on(enable_vertical_uv_freq_dedup)) {
                        const feed::feedas::new_dict::z::DeeplinkNovelCompanyFreqDict::V* res = NULL;
                        if ((res = DeeplinkNovelCompanyFreqDict::seek(userid)) != NULL) {
                            deeplink_userid_freq_time_interval = res->freq_time_interval();
                            need_same_company_freq = res->need_same_company_freq();
                            CDEBUG_LOG("novel user[%u] company[%s] freq_time[%u] need_same_company_freq[%u]",
                                        userid, res->company().c_str(), deeplink_userid_freq_time_interval, need_same_company_freq);
                            if (need_same_company_freq) {
                                // read userid_list from dict according to company
                                const feed::feedas::new_dict::z::DeeplinkNovelUserListFreqDict::V* userid_list_res = NULL;
                                if ((userid_list_res = DeeplinkNovelUserListFreqDict::seek(res->company().c_str())) != NULL) {
                                    for (int i = 0; i < userid_list_res->userid_list().size(); ++i) {
                                        curr_ctx->_userid_list.emplace_back(userid_list_res->userid_list(i));
                                        CDEBUG_LOG("novel push company[%s] userid[%u] in userid_list", res->company().c_str(), userid_list_res->userid_list(i));
                                    }
                                }
                                hit_same_company_freq = true;
                                CDEBUG_LOG("novel hit_same_company_freq set true");
                            }
                        }
                    } else {
                        const feed::feedas::new_dict::z::VerticalSrcidToGroupDict::V* group_res = NULL;
                        //get vc group_name by srcid,such as tb、novel、jili and so on
                        if ((group_res = VerticalSrcidToGroupDict::seek(src_id)) != NULL) {
                            CDEBUG_LOG("get vertical group_name[%s]", group_res->group().c_str()); 
                            const feed::feedas::new_dict::z::VerticalCompanyFreqDict::V* res = NULL;
                            if ((res = VerticalCompanyFreqDict::seek(group_res->group().c_str(), userid)) != NULL) {
                                deeplink_userid_freq_time_interval = res->freq_time_interval();
                                need_same_company_freq = res->need_same_company_freq();
                                CDEBUG_LOG("vertical user[%u] company[%s] freq_time[%u] need_same_company_freq[%u]",
                                    userid, res->company().c_str(), deeplink_userid_freq_time_interval, need_same_company_freq);
                                if (need_same_company_freq) {
                                    // read userid_list from dict according to company
                                    const feed::feedas::new_dict::z::VerticalUserListFreqDict::V* userid_list_res = NULL;
                                    if ((userid_list_res = VerticalUserListFreqDict::seek(group_res->group().c_str(), res->company().c_str())) != NULL) {
                                        for (int i = 0; i < userid_list_res->userid_list().size(); ++i) {
                                            curr_ctx->_userid_list.emplace_back(userid_list_res->userid_list(i));
                                            CDEBUG_LOG("vertical push company[%s] userid[%u] in userid_list", res->company().c_str(), userid_list_res->userid_list(i));
                                        }
                                        hit_same_company_freq = true;
                                        CDEBUG_LOG("vertical hit_same_company_freq set true");
                                    }
                                }
                            }
                        }
                    }
                } else {
                    CDEBUG_LOG("not novel srcids");
                    feedas::dict::DeeplinkCompanyFreqDict res;
                    if (xbuiltin::RESULT_FOUND == MDict::seek<DEEPLINK_COMPANY_FREQ_DICT,
                            feedas::dict::DeeplinkCompanyFreqDict>(userid, &res)) {
                        std::string company = res.company();
                        deeplink_userid_freq_time_interval = res.freq_time_interval();
                        need_same_company_freq = res.need_same_company_freq();
                        CDEBUG_LOG("user[%u] company[%s] freq_time[%u] need_same_company_freq[%u]",
                                    userid, company.c_str(), deeplink_userid_freq_time_interval, need_same_company_freq);
                        if (need_same_company_freq) {
                            // read userid_list from dict according to company
                            feedas::dict::DeeplinkUserListFreqDict userid_list_res;
                            if (xbuiltin::RESULT_FOUND == MDict::seek<DEEPLINK_USER_LIST_FREQ_DICT,
                                    feedas::dict::DeeplinkUserListFreqDict>(company.c_str(), &userid_list_res)) {
                                for (int i = 0; i < userid_list_res.userid_list().size(); ++i) {
                                    curr_ctx->_userid_list.push_back(userid_list_res.userid_list(i));
                                    CDEBUG_LOG("push company[%s] userid[%u] in userid_list", company.c_str(), userid_list_res.userid_list(i));
                                }
                            }
                            hit_same_company_freq = true;
                            CDEBUG_LOG("hit_same_company_freq set true");
                        }
                    }
                }
            } else { 
                std::string appsid = asp_req.chargelog[0].app_sid;
                std::string tu = asp_req.chargelog[0].tu;
                feedas::dict::DeeplinkUserFreqDict user_freq_time_interval_res;
                if (xbuiltin::RESULT_FOUND == MDict::seek<DEEPLINK_USER_FREQ_DICT,
                        feedas::dict::DeeplinkUserFreqDict>(src_id, appsid.c_str(), tu.c_str(), userid, &user_freq_time_interval_res)) {
                    deeplink_userid_freq_time_interval = user_freq_time_interval_res.freq_time_interval();
                    CDEBUG_LOG("src_id[%u] appsid[%s] tu[%s] hit dict, user[%u] time interval[%u]",
                            src_id, appsid.c_str(), tu.c_str(), userid, deeplink_userid_freq_time_interval);
                } else if (xbuiltin::RESULT_FOUND == MDict::seek<DEEPLINK_USER_FREQ_DICT,
                        feedas::dict::DeeplinkUserFreqDict>(src_id, appsid.c_str(), "0", userid, &user_freq_time_interval_res)) {
                    deeplink_userid_freq_time_interval = user_freq_time_interval_res.freq_time_interval();
                    CDEBUG_LOG("src_id[%u] appsid[%s] tu[0] hit dict, user[%u] time interval[%u]",
                        src_id, appsid.c_str(), userid, deeplink_userid_freq_time_interval);
                } else if (xbuiltin::RESULT_FOUND == MDict::seek<DEEPLINK_USER_FREQ_DICT,
                        feedas::dict::DeeplinkUserFreqDict>(src_id, "0", "0", userid, &user_freq_time_interval_res)) {
                    deeplink_userid_freq_time_interval = user_freq_time_interval_res.freq_time_interval();
                    CDEBUG_LOG("src_id[%u] appsid[0] tu[0] hit dict, user[%u] time interval[%u]",
                            src_id, userid, deeplink_userid_freq_time_interval);
                }
            }
        }
        
        if (g_switches_on(deeplink_first_interactive_control)) {
            time_t now_time;
            struct tm _tm;
            struct tm * timeinfo = NULL;
            time(&now_time);
            timeinfo = (g_switches_on(use_localtime_r) ? localtime_r(&now_time, &_tm) : localtime(&now_time));
            //计算当前时间为当天的多少秒
            uint64_t cur_day_diff_time = timeinfo->tm_hour * 60 * 60 + timeinfo->tm_min * 60 + timeinfo->tm_sec;
            if (FLAGS_bda_test) {
                cur_day_diff_time = 1000000;
            }
            bool is_deeplink_ads_in_first_interactive_control = show_time_interval < cur_day_diff_time;
            CDEBUG_LOG("show_time_interval[%lu] cur_day_diff_time[%lu]",
                    show_time_interval, cur_day_diff_time);
            if (is_deeplink_ads_in_first_interactive_control) {
                CDEBUG_LOG("user_id[%u] match deeplink_ads first_interactive_control", userid);
                //get app_pkg in dict
                auto* deeplink_user_app_map_ptr = DeeplinkFirstInteractiveUserDict::seek(userid);
                if (deeplink_user_app_map_ptr != NULL) {
                    const std::string& app_pkg = deeplink_user_app_map_ptr->app_pkg().c_str();
                    CDEBUG_LOG("user_id[%u] deeplink app_pkg[%s] add one eshow", userid, app_pkg.c_str());
                    if (g_switches_on(deeplink_first_interactive_add_clk_control)) {
                        curr_ctx->_deeplink_app_interactive_map_new[app_pkg.c_str()].first++;
                        CDEBUG_LOG("user_id[%u] has_is_click[%u], is_click[%u]",
                                userid, adv.has_is_click(), adv.is_click());
                        if (adv.has_is_click() && adv.is_click()) {
                            curr_ctx->_deeplink_app_interactive_map_new[app_pkg.c_str()].second++;
                        }
                    } else {
                        curr_ctx->_deeplink_app_interactive_map[app_pkg.c_str()]++;
                    }
                }
            }
        }

        if (g_switches_on(ocpc_deep_freq_control)) {
            time_t now_time;
            struct tm _tm;
            struct tm * timeinfo = NULL;
            time(&now_time);
            timeinfo = (g_switches_on(use_localtime_r) ? localtime_r(&now_time, &_tm) : localtime(&now_time));
            //计算当前时间为当天的多少秒
            uint64_t ocpc_deep_freq_time_interval = timeinfo->tm_hour * 60 * 60 + timeinfo->tm_min * 60 + timeinfo->tm_sec;
            if (FLAGS_bda_test) {
                ocpc_deep_freq_time_interval = 1000000;
            }
            bool is_ocpc_deep_in_freq_interval = show_time_interval < ocpc_deep_freq_time_interval;
            CDEBUG_LOG("show_time_interval[%lu], ocpc_deep_freq_time_interval[%lu]", 
                    show_time_interval, ocpc_deep_freq_time_interval);
            if (is_ocpc_deep_in_freq_interval) {
                CDEBUG_LOG("user_id[%u] match ocpc_deep_freq_time_interval[%lu]", 
                        userid, ocpc_deep_freq_time_interval);
                //eshow add 1;
                curr_ctx->_ocpc_deep_user_dedup_map[userid].first++;
                if (adv.has_is_click() && adv.is_click()) {
                    curr_ctx->_ocpc_deep_user_dedup_map[userid].second++;
                    CDEBUG_LOG("ocpc_deep_freq_control userid[%u] add one click", userid);
                }
            }
        }

        if (g_switches_on(is_not_trueview) && !adv_is_true_view) {
            userid_freq_time_interval = static_cast<uint64_t>(userid_freq_time_interval * curr_ctx->_freq_control_time_interval_ratio);
            CDEBUG_LOG("src_id[%u] adv[%u] userid[%u] userid_freq_time_interval[%lu]",
                src_id, idx, userid, userid_freq_time_interval);
        }
        bool imei_user_need_freq = false;
        if (TD(q_ctx).bes_crowd_remark_need_freq && 
                (g_switches_on(crowd_remarket_eshow_freq) || g_switches_on(crowd_remarket_click_freq))) {
            CDEBUG_LOG("imei_user_need_freq func");
            imei_user_need_freq = bes_crowd_remarket_freq(q_ctx, userid, show_time_interval, adv.is_click());
        }
        bool tag_need_freq = false;
        if (g_switches_on(bes_smart_crowd_freq_control) && TD(q_ctx).bes_crowd_tag_need_freq
            && (adv.has_click_time() || adv.has_eshow_time())) {
            tag_need_freq = bes_smart_crowd_freq(q_ctx, adv);
            CDEBUG_LOG("bes_smart_crowd_freq tag_need_freq[%d]", tag_need_freq);

            // 对device_id->tag进行频控，如果tag命中频控策略, 需要将tag下所有userid都加入频控黑名单
            if (tag_need_freq) {
                const feed::feedas::new_dict::z::AutoMediaMiningtypeUseridDict::V* dict_result_ptr = NULL;
                const std::unordered_map<uint32_t, uint32_t>& bes_freq_control_tag = td.bes_freq_control_tag;
                for (auto pair : bes_freq_control_tag) {
                    uint32_t tmp_tag = pair.first;
                    if (pair.second == 0) {
                        CDEBUG_LOG("bes_smart_crowd_freq_control->tag[%u] need_freq[0], need pass !!!",
                                tmp_tag);
                        continue;
                    }

                    dict_result_ptr = AutoMediaMiningtypeUseridDict::seek(tmp_tag);
                    if (dict_result_ptr != NULL) {
                        uint32_t user_id_size = dict_result_ptr->user_id_size();
                        CDEBUG_LOG("bes_smart_crowd_freq_control->tag[%u] need_freq[%u]", 
                                tmp_tag, pair.second);
                        for (int idx = 0; idx < user_id_size; ++idx) {
                            uint64_t tmp_user_id = dict_result_ptr->user_id(idx);  //获取userid
                            if (curr_ctx->_upin_user_dedup_set.find(tmp_user_id) == curr_ctx->_upin_user_dedup_set.end()) {
                                curr_ctx->_upin_user_dedup_set.insert(tmp_user_id);
                                CDEBUG_LOG("bes_smart_crowd_freq_control->tag[%u] need_freq[%u], "
                                        "upin_user_dedup_set add userid[%llu]", 
                                        tmp_tag, pair.second, tmp_user_id);
                            }
                        }
                    }
                }
            }
        }

        bool is_upin_user_in_freq_interval = show_time_interval < userid_freq_time_interval;
        bool is_deeplink_user_in_freq_interval = show_time_interval < deeplink_userid_freq_time_interval;
        if (is_upin_user_in_freq_interval && (curr_ctx->_upin_user_dedup_table[userid] >= upin_user_dedup_freq) || 
                (g_switches_on(deeplink_user_freq) && is_deeplink_user_in_freq_interval &&
                 !g_switches_on(user_deeplink_nature_day)) ||
                (g_switches_on(user_deeplink_nature_day) && nature_day_freq && is_deeplink_user_in_freq_interval &&
                    ((g_switches_on(same_company_deeplink_freq) && hit_same_company_freq) || !need_same_company_freq)) ||
                ((g_switches_on(crowd_remarket_click_freq) || g_switches_on(crowd_remarket_click_freq)) && imei_user_need_freq)) {
            curr_ctx->_upin_user_dedup_set.insert(userid);
            CDEBUG_LOG("insert _upin_user_dedup_set userid[%lu]", userid);

            // add userid_list to _upin_user_dedup_set
            CDEBUG_LOG("put userid[%u] in set", userid);
            for (std::vector<uint64_t>::iterator it = curr_ctx->_userid_list.begin(); it != curr_ctx->_userid_list.end(); ++it) {
                curr_ctx->_upin_user_dedup_set.insert((*it));
                CDEBUG_LOG("put userid[%u] in set", (*it));
            }
            
            CDEBUG_LOG("userid[%u] nature_day_freq[%u] hit_same_company_freq[%u] need_same_company_freq[%u]", 
                      userid, nature_day_freq, hit_same_company_freq, need_same_company_freq);
            CDEBUG_LOG("src_id[%u] adv[%u] insert userid[%u] in time interval[%d]",
                    src_id, idx, userid, is_upin_user_in_freq_interval);
            CDEBUG_LOG("userid[%u] deeplink_userid_freq_time_interval[%u], is_deeplink_user_in_freq_interval[%u]", 
                    userid, deeplink_userid_freq_time_interval, is_deeplink_user_in_freq_interval);
        } else if (g_switches_on(enable_novel_deeplink_freq) && g_switches_on(same_company_deeplink_freq) &&
                    g_switches_on(user_deeplink_nature_day) && 
                    (is_src_in_config(novel_ue_independent_srcids, src_id) || is_src_in_config(vertical_uv_dedup_srcids, src_id)) &&
                    nature_day_freq && is_deeplink_user_in_freq_interval && hit_same_company_freq) {
            curr_ctx->_upin_user_dedup_set.emplace(userid);
            CDEBUG_LOG("enter novel same company dedup");
            CDEBUG_LOG("insert _upin_user_dedup_set userid[%lu]", userid);

            // add userid_list to _upin_user_dedup_set
            CDEBUG_LOG("put userid[%u] in set", userid);
            for (std::vector<uint64_t>::iterator it = curr_ctx->_userid_list.begin(); it != curr_ctx->_userid_list.end(); ++it) {
                curr_ctx->_upin_user_dedup_set.emplace((*it));
                CDEBUG_LOG("put userid[%u] in set", (*it));
            }

            CDEBUG_LOG("userid[%u] nature_day_freq[%u] hit_same_company_freq[%u] need_same_company_freq[%u]", 
                      userid, nature_day_freq, hit_same_company_freq, need_same_company_freq);
            CDEBUG_LOG("src_id[%u] adv[%u] insert userid[%u] in time interval[%d]",
                    src_id, idx, userid, is_upin_user_in_freq_interval);
            CDEBUG_LOG("userid[%u] deeplink_userid_freq_time_interval[%u], is_deeplink_user_in_freq_interval[%u]", 
                    userid, deeplink_userid_freq_time_interval, is_deeplink_user_in_freq_interval);
        }

        if (g_switches_on(is_not_trueview) && !adv_is_true_view &&
                !is_upin_user_in_freq_interval && show_time_interval < curr_ctx->_upin_userid_freq_time_interval) {
            adv_is_not_true_view.set_userid(userid);
            CDEBUG_LOG("src_id[%u] adv_is_not_true_view[%u] userid[%u] show_time_interval[%lu] "\
                    "userid_freq_time_interval[%lu]",
                    src_id, idx, userid, show_time_interval, userid_freq_time_interval);
        }

        if (g_switches_on(ocpc_plus_freq_control_user_dedup)) {
            uint32_t ocpc_plus_upin_user_dedup_freq = curr_ctx->_ocpc_plus_upin_user_dedup_freq;
            curr_ctx->_ocpc_plus_upin_user_dedup_table[userid]++;
            CDEBUG_LOG("src_id[%u] adv[%u] ocpc_plus_userid[%u] count[%u]",
                       src_id, idx, userid, curr_ctx->_ocpc_plus_upin_user_dedup_table[userid]);
            uint64_t ocpc_plus_userid_freq_time_interval = curr_ctx->_ocpc_plus_upin_userid_freq_time_interval;
            bool is_ocpc_plus_upin_userid_in_freq_interval = show_time_interval < ocpc_plus_userid_freq_time_interval;
            if (is_ocpc_plus_upin_userid_in_freq_interval
                && (curr_ctx->_ocpc_plus_upin_user_dedup_table[userid] >= ocpc_plus_upin_user_dedup_freq)) {

                curr_ctx->_ocpc_plus_upin_user_dedup_set.insert(userid);
                CDEBUG_LOG("src_id[%u] adv[%u] insert ocpc_plus_userid[%lu] in time interval[%d]",
                           src_id, idx, userid, is_ocpc_plus_upin_userid_in_freq_interval);
            }
        }

        uint32_t trade2 = get_trade2(userid);
        CDEBUG_LOG("trade freq control v2 use meg trade[%u]", trade2);
        uint64_t trade2_dedup_freq = curr_ctx->_upin_trade2_dedup_freq;
        uint64_t trade2_time_interval = curr_ctx->_upin_trade2_freq_time_interval; 
        if (g_switches_on(is_not_trueview) && !adv_is_true_view) {
                trade2_time_interval = static_cast<uint64_t>(trade2_time_interval * curr_ctx->_freq_control_time_interval_ratio);
                CDEBUG_LOG("src_id[%u] adv[%u] trade2[%u] trade2_time_interval[%lu]",
                    src_id, idx, trade2, trade2_time_interval);
        }

        bool is_in_time_interval = show_time_interval < trade2_time_interval;
        if (is_in_time_interval) {
                curr_ctx->_upin_trade2_dedup_table[trade2]++;
                CDEBUG_LOG("src_id[%u] adv[%u] trade2[%u] count[%u]", 
                        src_id, idx, trade2, curr_ctx->_upin_trade2_dedup_table[trade2]);
        } else {
                CDEBUG_LOG("src_id[%u] adv[%u] trade2[%u] beyond time interval", 
                        src_id, idx, trade2);
        }
        bool is_in_control_trade2 = curr_ctx->_freq_control_trade2_set.find(trade2)
                != curr_ctx->_freq_control_trade2_set.end();
            CDEBUG_LOG("src_id[%u] adv[%u] trade2[%u] is in control trade[%d]",
                    src_id, idx, trade2, is_in_control_trade2);
        if (curr_ctx->_upin_trade2_dedup_table[trade2] >= trade2_dedup_freq
                    && is_in_control_trade2) {
                curr_ctx->_upin_trade2_dedup_set.insert(trade2);
                CDEBUG_LOG("src_id[%u] adv[%u] insert trade2[%u]", 
                        src_id, idx, trade2);
        }

        if (g_switches_on(user_preference_trade2_freq_control)) {
            uint32_t trade2 = get_trade2(userid);
            uint64_t user_pref_trade_time_interval = curr_ctx->_user_preference_trade2_freq_time_interval;
            CDEBUG_LOG("user_pref_trade_time_interval[%lu]", user_pref_trade_time_interval);
            if (FLAGS_bda_test) {
                cur_time = 1556007566;
                CDEBUG_LOG("bda nodiff cur_time[%lu] for user pref fq ctrol", cur_time);
            }
            bool is_in_time_interval = show_time_interval < user_pref_trade_time_interval;
            if (is_in_time_interval) {
                curr_ctx->_history_trade2_set_for_user_prefe_fq_ctrol.insert(trade2);
                CDEBUG_LOG("user pref trade set src_id[%u] adv[%u] insert trade2[%u]",src_id, idx, trade2);
            } else {
                CDEBUG_LOG("not in time interval");
            }
        }

        if (g_switches_on(user_trade_eshow_ratio_control)) {
            uint32_t trade2 = g_switches_on(esh_cntrl_use_meg_trade) ? get_meg_trade2(userid) : get_trade2(userid);
            CDEBUG_LOG("eshow control use meg trade[%u]", trade2);
            ShownAdTradeInfo ad_trade_info;
            ad_trade_info.trade_id = trade2;
            ad_trade_info.time = asp_log_time;
            curr_ctx->_shown_ad_trade_info_list.push_back(ad_trade_info);
            CDEBUG_LOG("insert adinfo into _shown_adinfo_list: tradeid[%u] timeid[%lu]",
                    trade2, asp_log_time);
        }

        if (g_switches_on(trade_freq_control) && adv.has_ideaid()) {
            uint64_t ideaid = adv.ideaid();
            TD(q_ctx)._trade_freq_control_advs.push_back(TradeFreqControlAdv(ideaid, userid, asp_log_time));
            CDEBUG_LOG("upin trade_freqcontrol insert ideaid[%lu] userid[%u]",
                ideaid, userid);
        }

        if (g_switches_on(program_freq_control)) {
            if (show_time_interval < curr_ctx->_prog_user_freq_time_interval) {
                curr_ctx->_prog_user_dedup_set.insert(adv.userid());
                CDEBUG_LOG("insert prog_userid[%u] into prog_user_set", adv.userid());
            }
            if (show_time_interval < curr_ctx->_prog_trade2_freq_time_interval) {
                curr_ctx->_prog_trade2_dedup_set.insert(trade2);
                CDEBUG_LOG("insert prog_trade2[%u] into prog_trade2_set", trade2);
            }
        }
        if (g_switches_on(enable_upin_data_quit_boost_support)) {
            if (TD(q_ctx).user_eshow_map.find(userid) == TD(q_ctx).user_eshow_map.end()) {
                TD(q_ctx).user_eshow_map[userid] = 0; 
                TD(q_ctx).user_click_map[userid] = 0;
            } 
            TD(q_ctx).user_eshow_map[userid] += 1;
            if (adv.has_is_click() && adv.is_click()) {
                TD(q_ctx).user_click_map[userid] += 1;
            }
            CDEBUG_LOG("enable usercenter data quit boost support userid[%lu] " 
                "eshow[%d] click[%d] on cuid[%lu]",
                userid, TD(q_ctx).user_eshow_map[userid], 
                TD(q_ctx).user_click_map[userid], TD(q_ctx).aspreq_data.mob_cuid[0]);
        }
    } else {
        CDEBUG_LOG("src_id[%u] adv[%u] has no userid", src_id, idx);
    }

    {
        ShownAdInfo adinfo;
        adinfo.user_id = userid;
        adinfo.plan_id = planid;
        adinfo.winfo_id = winfoid;
        adinfo.idea_id = ideaid;
        adinfo.time = asp_log_time;
        if (g_switches_on(enable_pat_clk_product)) {
            if(adv.has_is_click()) {
                adinfo.is_click = adv.is_click();
                CDEBUG_LOG("usercenter data adinfo is_click is [%d]", adinfo.is_click);
            } else {
                adinfo.is_click = false;
                CDEBUG_LOG("usercenter data adinfo is_click is false");
            }
        }
        if (adv.has_pa_feed_adv_info()) {
            uint32_t product_list_size = adv.pa_feed_adv_info().product_list_size();
            if (product_list_size > 0) {
                for (uint32_t i = 0; i < product_list_size; ++i) {
                    uint64_t product_id = adv.pa_feed_adv_info().product_list(i);
                    adinfo.product_list.push_back(product_id);
                    CDEBUG_LOG("adinfo product_list push_back product_id[%lu]", product_id);
                }
            }
        } else {
            CDEBUG_LOG("src_id[%u] adv[%u] has no pa_feed_adv_info", src_id, idx);
        }
        curr_ctx->_shown_adinfo_list.push_back(adinfo);
        CDEBUG_LOG("insert adinfo into _shown_adinfo_list: userid[%u] planid[%lu]"
                " winfoid[%lu] ideaid[%lu]", userid, planid, winfoid, ideaid);
    }

    if (g_switches_on(dynamic_rec_reason) && g_switches_on(rec_reason_freq_filter)) {
        if (adv.has_rec_reason_sign()) {
            uint64_t rec_reason_freq_time_interval = curr_ctx->_us_rec_reason_freq_time_interval;
            bool is_us_rec_reason_in_freq_interval = show_time_interval < rec_reason_freq_time_interval;
            uint64_t us_rec_reason_sign = adv.rec_reason_sign();
            if (is_us_rec_reason_in_freq_interval) {
                if (idx == 0 && us_rec_reason_sign != 0) {
                    // last pv adv with rec_reason recommened to this user, so in this pv, do not append rec_reason
                    curr_ctx->_us_lastad_has_rec_reason = true;
                }
                curr_ctx->_us_rec_reason_freq_control_set.insert(us_rec_reason_sign);
                CDEBUG_LOG("src_id[%u] adv[%u] freq rec_reason_sign[%lu] goto rec_reason_dedup_map", 
                        src_id, idx, us_rec_reason_sign);
            } else {
                CDEBUG_LOG("src_id[%u] adv[%u] not in rec_reason interval | skip_rec_reason", 
                        src_id, idx);
            }
        } else {
            CDEBUG_LOG("src_id[%u] adv[%u] has no rec_reason | ideaid", src_id, idx);
        }
    } else {
        CDEBUG_LOG("rec_reason switches not on");
    }

    if (g_switches_on(enable_hot_tag)) {
        if (adv.has_hot_tag_sign()) {
            uint64_t hot_tag_freq_time_interval = curr_ctx->_us_hot_tag_freq_time_interval;
            bool is_us_hot_tag_in_freq_interval = show_time_interval < hot_tag_freq_time_interval;
            uint64_t us_hot_tag_sign = adv.hot_tag_sign();
            if (is_us_hot_tag_in_freq_interval) {
                curr_ctx->_us_hot_tag_freq_control_map[us_hot_tag_sign] += 1;
                CDEBUG_LOG("src_id[%u] adv[%u] freq hot_tag_sign[%lu] goto hot_tag_dedup_map",
                        src_id, idx, us_hot_tag_sign);
            } else {
                CDEBUG_LOG("src_id[%u] adv[%u] not in hot_tag interval | skip_hot_tag",
                        src_id, idx);
            }
        } else {
            CDEBUG_LOG("src_id[%u] adv[%u] has no hot_tag", src_id, idx);
        }
    } else {
        CDEBUG_LOG("hot_tag switches not on");
    }

    if (g_switches_on(send_entity_click_to_proxy)) {
        if (adv.has_entity()) {
            std::string us_entity = adv.entity();
            if(adv.has_is_click()) {
                curr_ctx->_upin_entity_eshow_click_vec.emplace_back(us_entity, asp_log_time, adv.is_click());
                CDEBUG_LOG("usercenter entity info, entity[%s], eshow_time[%lu], click[%d]",
                       us_entity.c_str(), asp_log_time, adv.is_click() == true ? 1 : 0);    
            }else{
                curr_ctx->_upin_entity_eshow_click_vec.emplace_back(us_entity, asp_log_time, 0);
                CDEBUG_LOG("usercenter entity info, entity[%s], eshow_time[%lu], click no exist",
                       us_entity.c_str(), asp_log_time);  
            }  
        }
    }

    if (adv.has_title_sign()) {
        uint64_t title_freq_time_interval = curr_ctx->_upin_title_freq_time_interval;
        bool is_upin_title_in_freq_interval = show_time_interval < title_freq_time_interval;
        bool is_upin_title_in_freq_num = curr_ctx->_cur_cuid_eshow_adv_num < curr_ctx->_upin_title_sign_freq_adv_num;
        uint64_t upin_title_sign = adv.title_sign();

        if (g_switches_on(entity_density_limit)) {
            curr_ctx->_upin_title_sign_eshow_time_vec.push_back(
                                pair<uint64_t, uint64_t>(upin_title_sign, asp_log_time));
            CDEBUG_LOG("entity density limit title_sign[%u], eshow_time[%u]",
                       upin_title_sign, asp_log_time);
        }


        if (is_upin_title_in_freq_interval
                && (!g_switches_on(eshow_adv_num_freq_control) || is_upin_title_in_freq_num)) {
            curr_ctx->_upin_title_sign_dedup_set.insert(upin_title_sign);
            CDEBUG_LOG("insert upin_title_sign[%lu] into upin_title_sign_dedup_set", upin_title_sign);
        } else {
            CDEBUG_LOG("src_id[%u] adv[%u] title_sign[%lu] not in time interval", src_id, idx, upin_title_sign);
        }
        if (g_switches_on(is_not_trueview) && !adv_is_true_view &&
                !is_upin_title_in_freq_interval && show_time_interval < curr_ctx->_upin_title_freq_time_interval) {
            adv_is_not_true_view.set_title_sign(upin_title_sign);
            CDEBUG_LOG("src_id[%u] adv_is_not_true_view[%u] upin_title_sign[%lu] show_time_interval[%lu] "\
                    "title_freq_time_interval[%lu]",
                    src_id, idx, upin_title_sign, show_time_interval, title_freq_time_interval);
        }
    } else {
        CDEBUG_LOG("src_id[%u] adv[%u] has no title_sign", src_id, idx);
    }

    if (adv.has_brand_sign()) {
        if (g_switches_on(upin_brand_freq_control)) {
            uint64_t brand_freq_time_interval = curr_ctx->_upin_brand_freq_time_interval;
            if (g_switches_on(is_not_trueview) && !adv_is_true_view) {
                brand_freq_time_interval = static_cast<uint64_t>(brand_freq_time_interval * curr_ctx->_freq_control_time_interval_ratio);
                CDEBUG_LOG("src_id[%u] adv[%u] brand_sign[%lu] brand_freq_time_interval[%lu]",
                src_id, idx, adv.brand_sign(), brand_freq_time_interval);
            }

            bool is_upin_brand_in_freq_interval = show_time_interval < brand_freq_time_interval;

            bool is_upin_brand_in_freq_num = curr_ctx->_cur_cuid_eshow_adv_num < curr_ctx->_upin_brand_sign_freq_adv_num; 

             uint64_t upin_brand_sign = adv.brand_sign();
            if (is_upin_brand_in_freq_interval
                    && (!g_switches_on(eshow_adv_num_freq_control) || is_upin_brand_in_freq_num)) {
                curr_ctx->_upin_brand_sign_dedup_set.insert(upin_brand_sign);
                CDEBUG_LOG("insert upin_brand_sign[%lu] into upin_brand_sign_dedup_set", upin_brand_sign);
            } else {
                CDEBUG_LOG("src_id[%u] adv[%u] brand_sign[%lu] not in time interval", src_id, idx, upin_brand_sign);
            }
            if (g_switches_on(is_not_trueview) &&
                    !adv_is_true_view &&
                    !is_upin_brand_in_freq_interval && show_time_interval < curr_ctx->_upin_brand_freq_time_interval) {
                adv_is_not_true_view.set_brand_sign(upin_brand_sign);
                CDEBUG_LOG("src_id[%u] adv_is_not_true_view[%u] upin_brand_sign[%lu] show_time_interval[%lu] "\
                        "brand_freq_time_interval[%lu]",
                        src_id, idx, upin_brand_sign, show_time_interval, brand_freq_time_interval);
            }
        }
        if (g_switches_on(program_freq_control)) {
            if (show_time_interval < curr_ctx->_prog_brand_sign_freq_time_interval) {
                curr_ctx->_prog_brand_sign_dedup_set.insert(adv.brand_sign());
                CDEBUG_LOG("insert prog_brand_sign[%lu] into prog_brand_sign_dedup_set", adv.brand_sign());
            }
        }
    } else {
        CDEBUG_LOG("src_id[%u] adv[%u] has no brand_sign", src_id, idx);
    }

    if (adv.has_subject() && !adv.subject().empty()) {
        if (g_switches_on(upin_subject_freq_control)) {
            const char *subject = adv.subject().c_str();
            uint32_t upin_subject_dedup_freq = curr_ctx->_upin_subject_dedup_freq;
            curr_ctx->_upin_subject_dedup_table[subject]++;
            CDEBUG_LOG("src_id[%u] adv[%u] subject[%s] count[%u]",
                    src_id, idx, subject, curr_ctx->_upin_subject_dedup_table[subject]);
            uint64_t subject_freq_time_interval = curr_ctx->_upin_subject_freq_time_interval;
            if (g_switches_on(is_not_trueview) && !adv_is_true_view) {
                subject_freq_time_interval = static_cast<uint64_t>(subject_freq_time_interval * curr_ctx->_freq_control_time_interval_ratio);
                CDEBUG_LOG("src_id[%u] adv[%u] subject[%lu] winfo_freq_time_interval[%lu]",
                    src_id, idx, subject, subject_freq_time_interval);
            }
            
            bool is_upin_subject_in_freq_interval = show_time_interval < subject_freq_time_interval;
            if (is_upin_subject_in_freq_interval
                    && (curr_ctx->_upin_subject_dedup_table[subject] >= upin_subject_dedup_freq)) {
                curr_ctx->_upin_subject_dedup_set.insert(subject);
                CDEBUG_LOG("src_id[%u] adv[%u] is_upin_subject_in_freq_interval[%u] "
                        "subject_dedup_table_count[%u] insert subject[%s]", 
                        src_id, idx, is_upin_subject_in_freq_interval,
                        curr_ctx->_upin_subject_dedup_table[subject], subject);
            } else {            
                CDEBUG_LOG("src_id[%u] adv[%u] is_upin_subject_in_freq_interval[%u] "
                        "subject_dedup_table_count[%u] not insert subject[%s]",
                        src_id, idx, is_upin_subject_in_freq_interval,
                        curr_ctx->_upin_subject_dedup_table[subject], subject);
            }
            if (g_switches_on(is_not_trueview) &&
                    !adv_is_true_view &&
                    !is_upin_subject_in_freq_interval && show_time_interval < curr_ctx->_upin_subject_freq_time_interval) {
                adv_is_not_true_view.set_subject(subject);
                CDEBUG_LOG("src_id[%u] adv_is_not_true_view[%u] subject[%s] show_time_interval[%lu] "\
                        "subject_freq_time_interval[%lu]",
                        src_id, idx, subject, show_time_interval, subject_freq_time_interval);
            }
        }

        const char *subject = adv.subject().c_str();

        if (g_switches_on(program_freq_control)) {
            if (show_time_interval < curr_ctx->_prog_subject_freq_time_interval) {
                curr_ctx->_prog_subject_dedup_set.insert(adv.subject().c_str());
                CDEBUG_LOG("insert prog_subject[%s] into prog_subject_dedup_set", adv.subject().c_str());
            }
        }

    } else {
        CDEBUG_LOG("src_id[%u] adv[%u] has no subject", src_id, idx);
    }


    if (g_switches_on(upin_csid_freq_control)) {
        uint32_t csid_list_size = adv.csids_size();
        if (csid_list_size > 0) {
            for (uint32_t i = 0; i < csid_list_size; ++i) {
                uint64_t cs_id = adv.csids(i);
                uint32_t csid_dedup_freq = curr_ctx->_upin_csid_dedup_freq;
                uint32_t csid_time_interval = curr_ctx->_upin_csid_freq_time_interval; 
                bool is_in_time_interval = show_time_interval < csid_time_interval;
                if (is_in_time_interval) {
                    curr_ctx->_upin_csid_dedup_table[cs_id]++;
                    CDEBUG_LOG("src_id[%u] adv[%u] cs_id[%u] count[%u]", 
                            src_id, idx, cs_id, curr_ctx->_upin_csid_dedup_table[cs_id]);
                } else {
                    CDEBUG_LOG("src_id[%u] adv[%u] cs_id[%u] beyond time interval", 
                            src_id, idx, cs_id);
                }
                if (curr_ctx->_upin_csid_dedup_table[cs_id] >= csid_dedup_freq) {
                    curr_ctx->_upin_csid_dedup_set.insert(cs_id);
                    CDEBUG_LOG("src_id[%u] adv[%u] insert cs_id[%u]",
                            src_id, idx, cs_id);
                }
            }
        } else {
            CDEBUG_LOG("src_id[%u] adv[%u] has no cs_id", src_id, idx);
        }
    }

    if (adv.has_video_sign()) {
        uint32_t upin_video_sign_freq =  curr_ctx->_upin_video_sign_dedup_freq;
        uint64_t video_sign_time_interval = curr_ctx->_upin_video_sign_freq_time_interval;
        bool is_upin_video_sign_in_freq_interval = show_time_interval < video_sign_time_interval;
        uint64_t upin_video_sign = adv.video_sign();
        if (is_upin_video_sign_in_freq_interval) {
            curr_ctx->_upin_video_sign_dedup_table[upin_video_sign]++;
            CDEBUG_LOG("src_id[%u] adv[%u] upin_video_sign[%lu] count[%u]", 
                src_id, idx, upin_video_sign, curr_ctx->_upin_video_sign_dedup_table[upin_video_sign]);
        } else {
            CDEBUG_LOG("src_id[%u] adv[%u] upin_video_sign[%lu] beyond time interval", 
                src_id, idx, upin_video_sign);   
        }
        
        if (curr_ctx->_upin_video_sign_dedup_table[upin_video_sign] >= upin_video_sign_freq){
            curr_ctx->_upin_video_sign_dedup_set.insert(upin_video_sign);
            CDEBUG_LOG("insert video_sign[%lu] into upin_video_sign_dedup_set", upin_video_sign);
        }
    }

    if (g_switches_on(richq_rl)) {
        fill_history_rl_adv_data_list(TD(q_ctx)._history_rl_adv_data_list, adv);
    }

    HistoryAdvData history_adv_data;
    if (adv.has_is_click()) {   
        history_adv_data.is_click = true;
        CDEBUG_LOG("click_confirmed[%d]", adv.is_click() == true ? 1 : 0);
    }
    else {
        history_adv_data.is_click = false;
        CDEBUG_LOG("is_click is not exist");
    }

    if (adv.has_userid()) {
        uint32_t userid = adv.userid();
        uint32_t trade2 = get_trade2(userid);
        CDEBUG_LOG("userid to trade2 userid[%u] trade2[%u]", adv.userid(), trade2);
        std::map<uint64_t, uint32_t> &ideaid_trade2_map = TD(q_ctx)._ideaid_trade2_map;
        ideaid_trade2_map.insert(std::pair<uint64_t, uint32_t>(adv.ideaid(), trade2));
        if (adv.has_is_click()) {
            TD(q_ctx)._trade2_is_click.insert(trade2);
            CDEBUG_LOG("trade2_is_click userid[%u] trade2[%u]", adv.userid(), trade2);
        }
    }
    TD(q_ctx)._histroy_adv_data_list2.emplace_back(history_adv_data);
    CDEBUG_LOG("histroy_adv_data_list2'size[%u]", TD(q_ctx)._histroy_adv_data_list2.size());

    if (g_switches_on(video_dur_frep_control) && adv.has_video_duration()) {
        uint32_t video_duration = adv.video_duration();
        uint32_t video_duration_time_interval = curr_ctx->_video_duration_time_interval;
        bool is_video_duration_in_freq_interval = show_time_interval < video_duration_time_interval;
        if (is_video_duration_in_freq_interval) {
            if (video_duration > 15) {
                curr_ctx->_video_duration_15s_cnt++;
            }
            if (video_duration > 30) {
                curr_ctx->_video_duration_30s_cnt++;
            }
        }
        CDEBUG_LOG("more than 15s cnt[%u], 30s cnt[%u]", 
                curr_ctx->_video_duration_15s_cnt, curr_ctx->_video_duration_30s_cnt);
    }  


    // 如果有非真实曝光的广告，并且没有走频控逻辑，则添加到set集合中
    if (g_switches_on(is_not_trueview) && adv_is_not_true_view.ByteSize() > 0) {
            curr_ctx->_uc_adv_is_not_true_view_list.push_back(adv_is_not_true_view);
            CDEBUG_LOG("adv_is_not_true_view insert src_id[%u] adv_not_true[%u]", src_id, idx);
    }
    fill_dedup_table(curr_ctx, adv);

    return 0;
}

int UserCenterProcessModule::explore_detail_with_adv(
        im::remix::QueryContext* q_ctx,
        uint32_t src_id, uint32_t idx,
        const feed::usercenter::Adv &adv) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    UserCenterProcessQueryCtx* curr_ctx = get_self_context(q_ctx);
    CHECK_WARNING_RETURN(curr_ctx != NULL);
    uint32_t own_src_id = TD(q_ctx).aspreq_data.src_id[0]; 
    if (src_id == own_src_id) {
        return -1;
    }
    uint64_t asp_log_time = curr_ctx->_upin_asp_log_time;
    uint64_t winfoid = adv.winfoid();
    uint64_t ideaid = adv.ideaid();
    uint64_t planid = adv.planid();
    uint32_t match_type = adv.match_type();
    TD(q_ctx)._high_quality_advs.push_back(HighQualityAdvItem(ideaid, match_type, winfoid, planid%4, asp_log_time));
    CDEBUG_LOG("pl adv ideaid[%u], matchtype[%u], winfoid[%u], bucket[%u]", ideaid, match_type, winfoid, planid%4);
    return 0;
}

int UserCenterProcessModule::fill_match_type_dedup_set(
        UserCenterProcessQueryCtx* curr_ctx) {

    CHECK_WARNING_RETURN(curr_ctx != NULL);
    
    CDEBUG_LOG("fill_dedup_set match_type1");
    fill_dedup_set(
        curr_ctx->_upin_match_type1_dedup_table,
        curr_ctx->_upin_match_type1_dedup_freq,
        curr_ctx->_upin_match_type1_dedup_set_size,
        curr_ctx->_upin_match_type1_dedup_set
    );

    CDEBUG_LOG("fill_dedup_set triggered query");
    fill_dedup_set(
        curr_ctx->_upin_triggered_query_dedup_table,
        curr_ctx->_upin_triggered_query_dedup_freq,
        curr_ctx->_upin_triggered_query_dedup_set_size,
        curr_ctx->_upin_triggered_query_dedup_set
    );

    return 0;
}

int UserCenterProcessModule::fill_upin_query_dedup_set(
        UserCenterProcessQueryCtx* curr_ctx) {

    CHECK_WARNING_RETURN(curr_ctx != NULL);
    std::set<bsl::string> &upin_match_type1_dedup_set
        = curr_ctx->_upin_match_type1_dedup_set;
    std::set<bsl::string> &upin_triggered_query_dedup_set
        = curr_ctx->_upin_triggered_query_dedup_set;
    std::set<bsl::string> &upin_query_dedup_set
        = curr_ctx->_upin_query_dedup_set;

    for (std::set<bsl::string>::iterator it = upin_match_type1_dedup_set.begin();
            it != upin_match_type1_dedup_set.end(); ++it) {
        upin_query_dedup_set.insert(it->c_str()); 
        CDEBUG_LOG("upin_query_dedup_set match_type1 insert query[%s]", it->c_str());
    }

    for (std::set<bsl::string>::iterator it = upin_triggered_query_dedup_set.begin();
            it != upin_triggered_query_dedup_set.end(); ++it) {
        upin_query_dedup_set.insert(it->c_str());
        CDEBUG_LOG("upin_query_dedup_set triggered_query insert query[%s]", it->c_str());
    }

    return 0;
}

uint32_t UserCenterProcessModule::get_trade2(uint32_t userid) {
    const new_dict::z::UserTrade::V* res_trade = NULL;
    if (g_switches_on(use_user_trade_precise)) {
        if (!(res_trade = UserTrade::seek(userid))) {
            return 0;
        }
    }
    return res_trade->trade2();
}
uint32_t UserCenterProcessModule::videoq_get_meg_trade2(uint32_t userid) {
    const NewMegUserTrade::ValueType* trade_dict = NewMegUserTrade::seek(userid);
    if (trade_dict != NULL) {
        CDEBUG_LOG("get_meg_trade2 for ad_seq_clk[%u]", trade_dict->trade2());
        return trade_dict->trade2();
    } 
    return 0;
}
uint32_t UserCenterProcessModule::videoq_get_meg_trade1(uint32_t userid) {
    const NewMegUserTrade::ValueType* trade_dict = NewMegUserTrade::seek(userid);
    if (trade_dict != NULL) {
        CDEBUG_LOG("get_meg_trade1 for ad_seq_clk[%u]", trade_dict->trade1());
        return trade_dict->trade1();
    }
    return 0;
}
uint32_t UserCenterProcessModule::get_meg_trade2(uint32_t userid) {
    feedas::dict::UserTrade res_trade;
    if (xbuiltin::RESULT_FOUND !=
            MDict::seek<MEG_USER_TRADE_DICT,
            dict::UserTrade>(userid, &res_trade)) {
        return 0;
    }
    return res_trade.trade2();
}

uint32_t UserCenterProcessModule::get_trade1(uint32_t userid) {
    const new_dict::z::UserTrade::V* res_trade = NULL;
    if (g_switches_on(use_user_trade_precise)) {
        if (!(res_trade = UserTrade::seek(userid))) {
            return 0;
        }
    }
    return res_trade->trade1();
}

uint32_t UserCenterProcessModule::get_meg_trade1(uint32_t userid) {
    feedas::dict::UserTrade res_trade;
    if (xbuiltin::RESULT_FOUND !=
            MDict::seek<MEG_USER_TRADE_DICT,
            dict::UserTrade>(userid, &res_trade)) {
        return 0;
    }
    return res_trade.trade1();
}

int UserCenterProcessModule::fill_history_rl_adv_data_list(
        std::vector<RLAdvData> &rl_adv_data_list,
        const feed::usercenter::Adv &adv) {
    RLAdvData rl_adv_data;

    if (adv.has_eshow_time()) {
        uint64_t eshow_time = adv.eshow_time();
        rl_adv_data.eshow_timestamp = eshow_time;
        CDEBUG_LOG("eshow_time[%lu]", rl_adv_data.eshow_timestamp);
    }

    if (adv.has_userid()) {
        uint32_t userid = adv.userid();
        uint32_t trade2 = get_trade2(userid);
        uint32_t trade1 = trade2 / 100;
        rl_adv_data.userid = userid;
        rl_adv_data.trade1 = trade1;
        CDEBUG_LOG("userid[%u] trade1[%u]", rl_adv_data.userid, rl_adv_data.trade1);
    }

    if (adv.has_title()) {
        const char* title = adv.title().c_str();
        uint32_t title_sign_tmp[2];
        creat_sign_fs64((char*)title, strlen(title), &title_sign_tmp[0], &title_sign_tmp[1]);
        rl_adv_data.title_sign = ((uint64_t)(title_sign_tmp[0]) << 32) | title_sign_tmp[1];
        CDEBUG_LOG("title_sign[%lu]", rl_adv_data.title_sign);
    }

    rl_adv_data_list.push_back(rl_adv_data);
    return 0;
}

int UserCenterProcessModule::fill_dedup_table(
        uint64_t current_time, uint64_t show_time, uint64_t time_inerval,  
        const char* word, std::map<bsl::string, uint32_t> &dedup_table) {
    if (!word) {
        CDEBUG_LOG("word is null");
        return -1;
    }
    if ((current_time - show_time) > time_inerval) {
        CDEBUG_LOG("out of time interval[%lu]", time_inerval);
        return -1;
    }
    dedup_table[word]++;
    return 0;
}

int UserCenterProcessModule::fill_dedup_table(
        UserCenterProcessQueryCtx* curr_ctx,
        const feed::usercenter::Adv &adv) {
    CHECK_WARNING_RETURN(curr_ctx != NULL);

    uint64_t ideaid = adv.has_ideaid() ? adv.ideaid() : 0;
    uint32_t match_type = adv.has_match_type() ? adv.match_type() : 0;
    const char *word = adv.has_word() && !adv.word().empty() ? adv.word().c_str() : "";
    const char *triggered_query =
        adv.has_triggered_query() && !adv.triggered_query().empty() ? adv.triggered_query().c_str() : "";
    uint64_t show_time = curr_ctx->_upin_asp_log_time;
    uint64_t current_time = time(NULL);
    int err = 0;

    if (match_type == 0 || word[0] == '\0' || triggered_query[0] == '\0') {
        CDEBUG_LOG("match_type[%u] or word[%s] or triggered_query[%s] equals default val",
                match_type, word, triggered_query);
        return -1;
    }
 
    CDEBUG_LOG("match_type[%u]", match_type);

    if (match_type == MATCH_TYPE_QUERY) {
        err = fill_dedup_table(current_time, show_time,
                curr_ctx->_upin_match_type1_freq_time_interval,
                word, curr_ctx->_upin_match_type1_dedup_table);
        CDEBUG_LOG("adv[%u] match_type[%u] word[%s] is insert[%d]",
                ideaid, match_type, word, !err);
    }

    if (match_type == MATCH_TYPE_PACKAGE) {
        err = fill_dedup_table(current_time, show_time,
                curr_ctx->_upin_triggered_query_freq_time_interval,
                triggered_query, curr_ctx->_upin_triggered_query_dedup_table);
        CDEBUG_LOG("adv[%u] match_type[%u] triggered_query[%s] is insert[%d]",
                ideaid, match_type, triggered_query, !err);
    }
    return 0;
}

int compute_length(uint64_t id) {
    int flag = 0;
    while (id)
    {
        id/=10;
        flag++;
    }
    return flag;
}

bool user_intention_short_zhuida_cmp(const UserIntentionItem& left, const UserIntentionItem& right) {
    if (left.click_timestamp != right.click_timestamp) {
        return left.click_timestamp > right.click_timestamp;
    }

    return left.show_timestamp > right.show_timestamp;
}
/**
* 根据slot停留时长判断是否trueview, 例如 slot_duration: "v1,0,0,0,0,0,0,0,0,0,0,367"
* 前面N个slot都是0，而且总时长小于阈值，判断不是trueview
**/
bool UserCenterProcessModule::is_true_view_by_slot_duration(im::remix::QueryContext* q_ctx, uint64_t ideaid, uint32_t cmatch, uint32_t zero_slot_size, uint32_t slot_true_view_time_threshold) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    CDEBUG_LOG("adv[%lu] cmatch is [%u]", ideaid, cmatch);
    UserCenterProcessQueryCtx* curr_ctx = get_self_context(q_ctx);
    CHECK_WARNING_RETURN(curr_ctx != NULL);
    std::map<std::string, std::string> &uc_ideaid_to_slot_duration_map =
        curr_ctx->_uc_ideaid_to_slot_duration_map;
    bsl::string key;
    key.appendf("%u%lu", cmatch, ideaid);
    std::map<std::string, std::string>::iterator iter = uc_ideaid_to_slot_duration_map.find(key.c_str());
    if (iter == uc_ideaid_to_slot_duration_map.end()){
        return  true;
    }
    std::string slot_duration = iter->second;
    std::vector<std::string> temp_vector;
    temp_vector.reserve(12);
    base::StringSplitter sp(slot_duration.c_str(), ',');
    while (sp) {
        std::string field1(sp.field(), sp.length());
        temp_vector.emplace_back(field1);
        ++sp;
    }
    size_t slot_size= temp_vector.size();
    if (slot_size != 12){
        return true;
    }
    uint32_t slot_time_all = 0;
    for (size_t i = 1; i < 12; ++i) {
        try {
            uint32_t slot_time = boost::lexical_cast<uint32_t>(temp_vector[i].c_str());
            if (i <= zero_slot_size && slot_time != 0) {
                CDEBUG_LOG("adv[%lu] slot[%lu] slot_time[%u] true view", ideaid, i, slot_time);
                return true;
            }
            slot_time_all += slot_time;
        } catch (const boost::bad_lexical_cast& e) {
            CWARNING_LOG("exception:%s", e.what());
            return true;
        }
        CDEBUG_LOG("adv[%lu] %s is [%s]", ideaid, key.c_str(), temp_vector[i].c_str());
    }
    CDEBUG_LOG("slot_time_all[%lu] slot_true_view_time_threshold [%u]", slot_time_all, slot_true_view_time_threshold);
    // 前端有部分情况打点都为0，排除这种
    if (slot_time_all == 0) {
        CDEBUG_LOG("adv[%lu] all zero. ", ideaid);
        return true;
    }
    if (slot_time_all < slot_true_view_time_threshold) {
        CDEBUG_LOG("adv[%lu] not true view", ideaid);
        return false;
    }
    CDEBUG_LOG("adv[%lu] true view", ideaid);
    return true;
}

} // namespace feedas
} // namespace feed
#undef MOD_NAME
