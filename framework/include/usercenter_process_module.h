#ifndef APP_ECOM_FEED_FEEDAS_USERCENTER_PROCESS_MODULE_H
#define APP_ECOM_FEED_FEEDAS_USERCENTER_PROCESS_MODULE_H

#include <boost/bind.hpp>
#include <boost/function.hpp>
#include <xbuiltin/DictV2.h>

#include "remix_pub.h"
#include "pbrpc_base_module.h"
#include "usercenter_interface.pb.h"
#include "usercenter_interface.pbz.h"
#include "feed_service.pb.h"
#include "common_data_struct.h"
#include "feedas_process_data.h"

#include "upin_data.h"
#include "upin_long_status.pb.h"
#include "feedas_utils.h"

namespace feed {
namespace feedas {

const int MAX_AD_CLK_SEQ_NUM = 10;

class UserCenterProcessProcData : public im::remix::ModBaseProcData {
public:
    virtual int initialize(const im::remix::RemixConfUnit* module_conf_unit) {
        CTRACE_LOG("usercenter process proc data initialize");
        return 0;
    }


}; // class UserCenterProcessProcData

class UserCenterProcessQueryCtx : public im::remix::PbrpcModQueryContext {
public:
    UserCenterProcessQueryCtx() {}
    virtual ~UserCenterProcessQueryCtx() {}
    virtual int init_context() {
        CTRACE_LOG("usercenter process query ctx init context");
        
        clear();
        return 0;
    }

    virtual int clear() {
        im::remix::PbrpcModQueryContext::clear();
        _usercenter_ip.clear();
        _usercenter_status = 0;
        PROTOBUF_CLEAR(feed::usercenter::FreqFeedSessionDict, _freq_session);
        _freq_session_pv_nums = 0;

        // clear set
        _prog_brand_sign_dedup_set.clear();
        _prog_subject_dedup_set.clear();
        _prog_user_dedup_set.clear();
        _prog_winfo_dedup_set.clear();
        _prog_planid_dedup_set.clear();
        _prog_ideaid_dedup_set.clear();
        _prog_trade2_dedup_set.clear();
        _upin_dedup_src_set.clear();
        _freq_control_trade2_set.clear();
        _upin_winfo_dedup_set.clear();
        _upin_user_dedup_set.clear();
        _upin_query_dedup_set.clear();
        _upin_ideaid_dedup_set.clear();
        _upin_planid_dedup_set.clear();
        _upin_subject_dedup_set.clear();
        _upin_csid_dedup_set.clear();
        _upin_video_sign_dedup_set.clear();
        _upin_match_type1_dedup_set.clear();
        _upin_triggered_query_dedup_set.clear();
        _upin_title_sign_dedup_set.clear();
        _upin_title_sign_eshow_time_vec.clear();
        _upin_userid_eshow_time_vec.clear();
        _upin_ideaid_eshow_time_vec.clear();
        _upin_entity_eshow_time_vec.clear();
        _upin_entity_eshow_click_vec.clear();
        _upin_brand_sign_dedup_set.clear();
        _us_rec_reason_freq_control_set.clear();
        _us_hot_tag_freq_control_map.clear();
        _upin_trade2_dedup_set.clear();
        _history_trade2_set_for_user_prefe_fq_ctrol.clear();

        // clear table
        _trueview_rank_num_map.clear();
        _upin_trade2_dedup_table.clear();
        _trade2_dedup_table.clear();
        _upin_winfo_dedup_table.clear();
        _upin_user_dedup_table.clear();
        _upin_user_click_dedup_table.clear();
        _upin_tag_click_dedup_table.clear();
        _upin_tag_eshow_dedup_table.clear();
        _upin_planid_dedup_table.clear();
        _upin_ideaid_dedup_table.clear();
        _upin_query_dedup_table.clear();
        _upin_match_type1_dedup_table.clear();
        _upin_triggered_query_dedup_table.clear();
        _upin_subject_dedup_table.clear();
        _upin_csid_dedup_table.clear();
        _upin_video_sign_dedup_table.clear();
        _uc_tag_history_eshow_table.clear();
        
        //independent freq control for program ideas
        _prog_brand_sign_freq_time_interval = 0;
        _prog_subject_freq_time_interval = 0;
        _prog_user_freq_time_interval = 0;
        _prog_winfo_freq_time_interval = 0;
        _prog_planid_freq_time_interval = 0;
        _prog_ideaid_freq_time_interval = 0;
        _prog_trade2_freq_time_interval = 0;
        _us_lastad_has_rec_reason = false;

        _cur_cuid_eshow_adv_num = 0;
        _upin_brand_sign_freq_adv_num = 0;
        _upin_title_sign_freq_adv_num = 0;
        _upin_ideaid_freq_adv_num = 0;
        _upin_time_interval = 0;
        _upin_asp_log_time = 0;
        _upin_query_freq_time_interval = 0;
        _upin_winfo_freq_time_interval = 0;
        _upin_planid_freq_time_interval = 0;
        _upin_ideaid_freq_time_interval = 0;
        _upin_userid_freq_time_interval = 0;
        _upin_title_freq_time_interval = 0;
        _upin_brand_freq_time_interval = 0;
        _upin_subject_freq_time_interval = 0;
        _upin_csid_freq_time_interval = 0;
        _upin_video_sign_freq_time_interval = 0;
        _upin_match_type1_freq_time_interval = 0;
        _upin_triggered_query_freq_time_interval = 0;
        _upin_trade2_freq_time_interval = 0;
        _upin_history_click_planid_time_interval = 0;
        _us_rec_reason_freq_time_interval = 0;
        _us_hot_tag_freq_time_interval = 0;
        _us_hot_tag_max_eshows = 0;
        _us_hot_tag_freq_control_threshold = 0;
        _user_preference_trade2_freq_time_interval = 0;
        _true_view_time_length = 0;
        _slot_true_view_time_length = 0;
        _freq_control_time_interval_ratio = 0;
        _true_view_eshow_ratio = 0;
        _gbdt_true_viewq_thr = 0;
        _video_duration_time_interval = 0;
        _upin_user_dedup_freq = 0;
        _upin_winfo_dedup_freq = 0;
        _upin_planid_dedup_freq = 0;
        _upin_ideaid_dedup_freq = 0;
        _upin_query_dedup_freq = 0;
        _upin_subject_dedup_freq = 0;
        _upin_csid_dedup_freq = 0;
        _upin_video_sign_dedup_freq = 0;
        _upin_match_type1_dedup_freq = 0;
        _upin_triggered_query_dedup_freq = 0;
        _upin_trade2_dedup_freq = 0;
        _trade2_dedup_freq = 0;

        _upin_match_type1_dedup_set_size = 0;
        _upin_triggered_query_dedup_set_size = 0;

         _freq_click_cnt = 0;

        _video_duration_15s_cnt = 0;
        _video_duration_30s_cnt = 0;

        _is_use_history_click_planid_time_interval = false;
        _is_use_true_view = false;
        _is_use_true_view_slot_duration = false;
        _freq_session_advnum = 0;
        _ocpc_plus_upin_winfo_dedup_set.clear();
        _ocpc_plus_upin_user_dedup_set.clear();
        _ocpc_plus_upin_ideaid_dedup_set.clear();
        _ocpc_plus_upin_planid_dedup_set.clear();
        _ocpc_plus_upin_user_dedup_freq = 0;
        _ocpc_plus_upin_winfo_dedup_freq = 0;
        _ocpc_plus_upin_planid_dedup_freq = 0;
        _ocpc_plus_upin_ideaid_dedup_freq = 0;
        _ocpc_plus_upin_userid_freq_time_interval = 0;
        _ocpc_plus_upin_winfo_freq_time_interval = 0;
        _ocpc_plus_upin_ideaid_freq_time_interval = 0;
        _ocpc_plus_upin_planid_freq_time_interval = 0;
        _ocpc_plus_upin_winfo_dedup_table.clear();
        _ocpc_plus_upin_user_dedup_table.clear();
        _ocpc_plus_upin_planid_dedup_table.clear();
        _ocpc_plus_upin_ideaid_dedup_table.clear();
        _uc_ideaid_to_duration_map.clear();
        _ocpc_deep_user_dedup_map.clear();
        _deeplink_app_interactive_map.clear();
        _deeplink_app_interactive_map_new.clear();
        _uc_ideaid_to_duration_map_v2.clear();
        _uc_ideaid_to_eshow_ratio_map.clear();
        _uc_ideaid_to_slot_duration_map.clear();
        PROTOBUF_CLEAR(feed::usercenter::ShowSession, _asp_show_session);
        PROTOBUF_CLEAR(feed::usercenter::AggSessionInfo, _agg_session_info);
        _agg_session_info_pbz = NULL;
        _shown_adinfo_list.clear();
        _shown_ad_trade_info_list.clear();
        _uc_adv_is_not_true_view_list.clear();
        PROTOBUF_CLEAR(feed::usercenter::IqiyiUserTag, iqiyi_user_tag);
        PROTOBUF_CLEAR(feed::usercenter::BesTotalInfo, _bes_realtime_total_info);
        PROTOBUF_CLEAR(feed::usercenter::UasInterestsOffline, _uas_offline_interests);
        PROTOBUF_CLEAR(feed::usercenter::UasSocialRelation, _uas_social_relations);

        _is_use_tu_expand_freq_control = false;
        _tu_expand_cmatch_expand_list.clear();
        _tu_expand_appsid_expand_list.clear();
        _tu_expand_tu_expand_list.clear();
        _tu_expand_freq_control_id.clear();
        _tu_expand_time_interval = 0;
        _tu_expand_bes_freq_type = 0;

        _is_use_changshang_freq_control = false;
        _changshang_bes_freq_type = 0;
        _changshang_cmatch_expand_list.clear();
        _changshang_appsid_expand_list.clear();
        _changshang_tu_expand_list.clear();
        _changshang_upin_time_interval = 0;
        _changshang_upin_userid_time_interval = 0;
        _changshang_upin_ideaid_time_interval = 0;
        _changshang_upin_planid_time_interval = 0;
        _changshang_upin_winfo_time_interval = 0;
        _changshang_upin_title_time_interval = 0;
        _changshang_upin_query_time_interval = 0;
        _changshang_upin_subject_freq_time_interval = 0;
        _changshang_upin_reserved1_time_interval = 0;
        _changshang_upin_reserved2_time_interval = 0;
        _changshang_upin_reserved3_time_interval = 0;

        _same_company_user_map.clear();
        _userid_list.clear();
        feed::usercenter::UserCenterRequest temp_req;
        _uc_req.Swap(&temp_req);
        _parse_res_done = false;
        _fill_req_done = false;

        return 0;
    }

    void record_notice_log(im::remix::QueryContext* q_ctx);
    // 添加监控项
    void record_monitor_items(im::remix::QueryContext* qctx);

    uint32_t get_freq_session_pv_nums() {
        return _freq_session_pv_nums;
    };
    std::map<uint32_t, std::pair<uint32_t, uint32_t>>& get_ocpc_deep_user_dedup_map() {
        return _ocpc_deep_user_dedup_map;
    }
    std::map<std::string, uint32_t>& get_deeplink_app_interactive_map() {
        return _deeplink_app_interactive_map;
    }
    std::map<std::string, std::pair<uint32_t, uint32_t>>& get_deeplink_app_interactive_map_new() {
        return _deeplink_app_interactive_map_new;
    }
    std::map<std::string, uint32_t>& get_uc_tag_history_eshow_table() {
        return _uc_tag_history_eshow_table;
    }
    std::set<uint64_t>& get_upin_winfo_dedup_set() {
        return _upin_winfo_dedup_set;
    }
    std::set<uint32_t>& get_upin_user_dedup_set() {
        return _upin_user_dedup_set;
    }
    std::set<uint64_t>& get_upin_ideaid_dedup_set() {
        return _upin_ideaid_dedup_set;
    }
    std::set<uint64_t>& get_upin_planid_dedup_set() {
        return _upin_planid_dedup_set;
    }
    std::set<uint64_t>& get_ocpc_plus_upin_winfo_dedup_set() {
        return _ocpc_plus_upin_winfo_dedup_set;
    }
    std::set<uint32_t>& get_ocpc_plus_upin_user_dedup_set() {
        return _ocpc_plus_upin_user_dedup_set;
    }
    std::set<uint64_t>& get_ocpc_plus_upin_ideaid_dedup_set() {
        return _ocpc_plus_upin_ideaid_dedup_set;
    }
    std::set<uint64_t>& get_ocpc_plus_upin_planid_dedup_set() {
        return _ocpc_plus_upin_planid_dedup_set;
    }
    std::set<bsl::string>& get_upin_query_dedup_set() {
        return _upin_query_dedup_set;
    }
    std::set<bsl::string>& get_upin_subject_dedup_set() {
        return _upin_subject_dedup_set;
    }
    std::set<uint64_t>& get_upin_csid_dedup_set() {
        return _upin_csid_dedup_set;
    }
    std::set<uint64_t>& get_upin_video_sign_dedup_set() {
        return _upin_video_sign_dedup_set;
    }
    std::set<uint64_t>& get_upin_title_sign_dedup_set() {
        return _upin_title_sign_dedup_set;
    }
    std::vector<std::pair<uint64_t, uint64_t> >& get_upin_title_sign_eshow_time_vec() {
        return _upin_title_sign_eshow_time_vec;
    }
    std::vector<std::pair<uint32_t, uint64_t> >& get_upin_userid_eshow_time_vec() {
        return _upin_userid_eshow_time_vec;
    }
    std::vector<std::pair<uint64_t, uint64_t> >& get_upin_ideaid_eshow_time_vec() {
        return _upin_ideaid_eshow_time_vec;
    }
    std::vector<std::pair<std::string, uint64_t> >& get_upin_entity_eshow_time_vec() {
        return _upin_entity_eshow_time_vec;
    }
    std::vector<EntityEshowClickItem>& get_upin_entity_eshow_click_vec() {
        return _upin_entity_eshow_click_vec;
    }  
    std::set<uint64_t>& get_upin_brand_sign_dedup_set() {
        return _upin_brand_sign_dedup_set;
    }
    std::set<uint64_t>& get_us_rec_reason_freq_control_set() {
        return _us_rec_reason_freq_control_set;
    }
    bool get_us_lastad_has_rec_reason() {
        return _us_lastad_has_rec_reason;
    }
    std::map<uint64_t, uint32_t>& get_us_hot_tag_freq_control_map() {
        return _us_hot_tag_freq_control_map;
    }
    uint32_t get_hot_tag_max_eshows() {
        return _us_hot_tag_max_eshows;
    }
    uint32_t get_hot_tag_freq_control_threshold() {
        return _us_hot_tag_freq_control_threshold;
    }
    std::set<bsl::string>& get_upin_match_type1_dedup_set() {
        return _upin_match_type1_dedup_set;
    }
    std::set<bsl::string>& get_upin_triggered_query_dedup_set() {
        return _upin_triggered_query_dedup_set;
    }
    std::set<uint32_t>& get_upin_trade2_dedup_set() {
        return _upin_trade2_dedup_set;
    }  
    std::set<uint32_t>& get_history_trade2_set_for_user_prefe_fq_ctrol() {
        return _history_trade2_set_for_user_prefe_fq_ctrol;
    }
    std::vector<ShownAdInfo>& get_shown_adinfo_list() {
        return _shown_adinfo_list;
    }
    std::vector<ShownAdTradeInfo>& get_shown_ad_tarde_info_list() {
        return _shown_ad_trade_info_list;
    }

    feed::usercenter::AggSessionInfo& get_agg_session_info_pb() {
        return _agg_session_info;
    }
    feed::usercenter::BesTotalInfo& get_bes_realtime_total_info() {
        return _bes_realtime_total_info;
    }
    feed::usercenter::UasInterestsOffline& get_uas_offline_interests() {
        return _uas_offline_interests;
    }
    feed::usercenter::UasSocialRelation& get_uas_social_relations() {
        return _uas_social_relations;
    }
    //adv is true view set
    std::vector<feed::usercenter::Adv>& get_uc_adv_is_not_true_view_list(){
        return _uc_adv_is_not_true_view_list;
    }
    uint32_t get_freq_click_cnt() {
        return _freq_click_cnt;
    };
    uint32_t get_video_duration_15s_cnt() {
        return _video_duration_15s_cnt;
    };
    uint32_t get_video_duration_30s_cnt() {
        return _video_duration_30s_cnt;
    };
    std::set<uint64_t>& get_prog_brand_sign_dedup_set() {
        return _prog_brand_sign_dedup_set;
    }
    std::set<std::string>& get_prog_subject_dedup_set() {
        return _prog_subject_dedup_set;
    }
    std::set<uint32_t>& get_prog_user_dedup_set() {
        return _prog_user_dedup_set;
    }
    std::set<uint64_t>& get_prog_winfo_dedup_set() {
        return _prog_winfo_dedup_set;
    }
    std::set<uint64_t>& get_prog_planid_dedup_set() {
        return _prog_planid_dedup_set;
    }
    std::set<uint64_t>& get_prog_ideaid_dedup_set() {
        return _prog_ideaid_dedup_set;
    }
    std::set<uint32_t>& get_prog_trade2_dedup_set() {
        return _prog_trade2_dedup_set;
    }


    // 交互的usercenter ip
    std::string _usercenter_ip;
    uint32_t _usercenter_status;

    // usercenter freq session
    feed::usercenter::FreqFeedSessionDict _freq_session;
    uint32_t _freq_session_pv_nums;
    // usercenter ideaid to duration map
    std::map<uint64_t, uint64_t> _uc_ideaid_to_duration_map;
    //ocpc deep freq control info <userid , <shows, clicks>>
    std::map<uint32_t, std::pair<uint32_t, uint32_t>> _ocpc_deep_user_dedup_map;
    std::map<std::string, uint32_t> _deeplink_app_interactive_map;
    std::map<std::string, std::pair<uint32_t, uint32_t>> _deeplink_app_interactive_map_new;
    // usercenter ideaid to slot duration map
    std::map<std::string,std::string> _uc_ideaid_to_slot_duration_map;
    // usercenter ideaid to duration map
    std::map<std::string, uint64_t> _uc_ideaid_to_duration_map_v2;
    // usercenter ideaid to eshow ratio map
    std::map<std::string, float> _uc_ideaid_to_eshow_ratio_map;
    // uc asp show session
    feed::usercenter::ShowSession _asp_show_session;
    // uc agg info and session info
    feed::usercenter::AggSessionInfo _agg_session_info;
    const feed::usercenter::AggSessionInfoZ* _agg_session_info_pbz;
    // uc bes realtime total info
    feed::usercenter::BesTotalInfo _bes_realtime_total_info;
    // uc uas offline interest tags
    feed::usercenter::UasInterestsOffline _uas_offline_interests;
    // uc uas social relations
    feed::usercenter::UasSocialRelation _uas_social_relations;
    // adv dedup set
    std::set<uint64_t> _prog_brand_sign_dedup_set;
    std::set<std::string> _prog_subject_dedup_set;
    std::set<uint32_t> _prog_user_dedup_set;
    std::set<uint64_t> _prog_winfo_dedup_set;
    std::set<uint64_t> _prog_planid_dedup_set;
    std::set<uint64_t> _prog_ideaid_dedup_set;
    std::set<uint32_t> _prog_trade2_dedup_set;
    std::set<uint32_t> _upin_dedup_src_set;
    std::set<uint32_t> _freq_control_trade2_set;
    std::set<uint64_t> _upin_winfo_dedup_set;
    std::set<uint32_t> _upin_user_dedup_set;
    std::set<bsl::string> _upin_query_dedup_set;
    std::set<uint64_t> _upin_ideaid_dedup_set;
    std::set<uint64_t> _upin_planid_dedup_set;
    std::set<bsl::string> _upin_subject_dedup_set;
    std::set<uint64_t> _upin_csid_dedup_set;
    std::set<uint64_t> _upin_video_sign_dedup_set;
    std::set<bsl::string> _upin_match_type1_dedup_set;
    std::set<bsl::string> _upin_triggered_query_dedup_set;
    std::set<uint64_t> _upin_title_sign_dedup_set;
    std::vector<std::pair<uint64_t, uint64_t> > _upin_title_sign_eshow_time_vec;
    std::vector<std::pair<uint32_t, uint64_t> > _upin_userid_eshow_time_vec;
    std::vector<std::pair<uint64_t, uint64_t> > _upin_ideaid_eshow_time_vec;
    std::vector<std::pair<std::string, uint64_t> > _upin_entity_eshow_time_vec;
    std::set<uint64_t> _upin_brand_sign_dedup_set;
    std::vector<EntityEshowClickItem> _upin_entity_eshow_click_vec;
    std::set<uint64_t> _us_rec_reason_freq_control_set;
    std::map<uint64_t, uint32_t> _us_hot_tag_freq_control_map;
    bool _us_lastad_has_rec_reason;
    std::set<uint32_t> _upin_trade2_dedup_set;
    std::set<uint32_t> _history_trade2_set_for_user_prefe_fq_ctrol;

    std::map<uint32_t, int> _trueview_rank_num_map; 
    std::map<uint32_t, uint32_t> _upin_trade2_dedup_table;
    std::map<uint32_t, uint32_t> _trade2_dedup_table;
    std::map<uint64_t, uint32_t> _upin_winfo_dedup_table;
    std::map<uint32_t, uint32_t> _upin_user_dedup_table;
    std::map<uint32_t, uint32_t> _upin_user_click_dedup_table;
    std::unordered_map<uint32_t, uint32_t> _upin_tag_click_dedup_table;
    std::unordered_map<uint32_t, uint32_t> _upin_tag_eshow_dedup_table;
    std::map<uint64_t, uint32_t> _upin_planid_dedup_table;
    std::map<uint64_t, uint32_t> _upin_ideaid_dedup_table;
    std::map<bsl::string, uint32_t> _upin_query_dedup_table;
    std::map<bsl::string, uint32_t> _upin_match_type1_dedup_table;
    std::map<bsl::string, uint32_t> _upin_triggered_query_dedup_table;
    std::map<bsl::string, uint32_t> _upin_subject_dedup_table;
    std::map<uint64_t, uint32_t> _upin_csid_dedup_table;

    std::map<uint64_t, uint32_t> _upin_video_sign_dedup_table;
    
    // tag维度下用户的历史信息
    
    ////历史展现
    std::map<std::string, uint32_t> _uc_tag_history_eshow_table;

    // tag维度下用户的历史信息
    uint32_t _prog_brand_sign_freq_time_interval = 0;
    uint32_t _prog_subject_freq_time_interval = 0;
    uint32_t _prog_user_freq_time_interval = 0;
    uint32_t _prog_winfo_freq_time_interval = 0;
    uint32_t _prog_planid_freq_time_interval = 0;
    uint32_t _prog_ideaid_freq_time_interval = 0;
    uint32_t _prog_trade2_freq_time_interval = 0;

    uint32_t _cur_cuid_eshow_adv_num = 0;
    uint32_t _upin_brand_sign_freq_adv_num = 0;
    uint32_t _upin_title_sign_freq_adv_num = 0;
    uint32_t _upin_ideaid_freq_adv_num = 0;
    uint32_t _upin_time_interval;
    uint32_t _upin_asp_log_time;
    uint32_t _upin_query_freq_time_interval;
    uint32_t _upin_winfo_freq_time_interval;
    uint32_t _upin_planid_freq_time_interval;
    uint32_t _upin_ideaid_freq_time_interval;
    uint32_t _upin_userid_freq_time_interval;
    uint32_t _upin_title_freq_time_interval;
    uint32_t _upin_brand_freq_time_interval;
    uint32_t _upin_subject_freq_time_interval;
    uint32_t _upin_csid_freq_time_interval;
    uint32_t _upin_video_sign_freq_time_interval;
    uint32_t _upin_match_type1_freq_time_interval;
    uint32_t _upin_triggered_query_freq_time_interval;
    uint32_t _upin_trade2_freq_time_interval;
    uint64_t _user_preference_trade2_freq_time_interval;
    uint32_t _upin_history_click_planid_time_interval;
    uint32_t _us_rec_reason_freq_time_interval;
    uint32_t _us_hot_tag_freq_time_interval;
    uint32_t _us_hot_tag_max_eshows;
    uint32_t _us_hot_tag_freq_control_threshold;
    uint32_t _true_view_time_length;
    uint32_t _slot_true_view_time_length;
    float _freq_control_time_interval_ratio;
    float _true_view_eshow_ratio;
    uint32_t _gbdt_true_viewq_thr;
    uint32_t _video_duration_time_interval;

    uint32_t _upin_user_dedup_freq;
    uint32_t _upin_winfo_dedup_freq;
    uint32_t _upin_planid_dedup_freq;
    uint32_t _upin_ideaid_dedup_freq;
    uint32_t _upin_query_dedup_freq;
    uint32_t _upin_subject_dedup_freq;
    uint32_t _upin_csid_dedup_freq;
    uint32_t _upin_video_sign_dedup_freq;
    uint32_t _upin_match_type1_dedup_freq;
    uint32_t _upin_triggered_query_dedup_freq;
    uint32_t _upin_trade2_dedup_freq;
    uint32_t _trade2_dedup_freq;

    uint32_t _upin_match_type1_dedup_set_size;
    uint32_t _upin_triggered_query_dedup_set_size;

    uint32_t _freq_click_cnt;
    uint32_t _video_duration_15s_cnt;
    uint32_t _video_duration_30s_cnt;

    bool _is_use_history_click_planid_time_interval;
    bool _is_use_true_view;
    bool _is_use_true_view_slot_duration;
    uint32_t _freq_session_advnum;

    // 按tu扩展cmatchlist/appsidlist/tulist进行频控
    bool _is_use_tu_expand_freq_control;  //查词典标志位
    std::vector<uint32_t> _tu_expand_cmatch_expand_list;  //tu扩展cmatch频控列表
    std::vector<std::string> _tu_expand_appsid_expand_list;  //tu扩展appsid频控列表
    std::vector<std::string> _tu_expand_tu_expand_list;  //tu扩展tu频控列表
    std::string _tu_expand_freq_control_id;  //频控维度标识
    uint32_t _tu_expand_time_interval;  //频控时间
    uint32_t _tu_expand_bes_freq_type;  //返回频控信息标识appsid或tu

    // 厂商流量按tu扩展cmatch/appsid/tu进行频控
    bool _is_use_changshang_freq_control;  //查词典标志位
    uint32_t _changshang_bes_freq_type;  //频控信息标识
    std::vector<uint32_t> _changshang_cmatch_expand_list;  //tu扩展cmatch频控列表
    std::vector<std::string> _changshang_appsid_expand_list;  //tu扩展appsid频控列表
    std::vector<std::string> _changshang_tu_expand_list;  //tu扩展tu频控列表
    uint32_t _changshang_upin_time_interval;  //总频控时间
    uint32_t _changshang_upin_userid_time_interval;  //userid频控时间
    uint32_t _changshang_upin_ideaid_time_interval;  //ideaid频控时间
    uint32_t _changshang_upin_planid_time_interval;  //planid频控时间
    uint32_t _changshang_upin_winfo_time_interval;  //winfo频控时间
    uint32_t _changshang_upin_title_time_interval;  //title频控时间
    uint32_t _changshang_upin_query_time_interval;  //query频控时间
    uint32_t _changshang_upin_subject_freq_time_interval;  //subject频控时间
    uint32_t _changshang_upin_reserved1_time_interval;  //预留字段1频控时间
    uint32_t _changshang_upin_reserved2_time_interval;  //预留字段2频控时间
    uint32_t _changshang_upin_reserved3_time_interval;  //预留字段3频控时间

    // ocpc plus upin
    std::set<uint64_t> _ocpc_plus_upin_winfo_dedup_set;
    std::set<uint32_t> _ocpc_plus_upin_user_dedup_set;
    std::set<uint64_t> _ocpc_plus_upin_ideaid_dedup_set;
    std::set<uint64_t> _ocpc_plus_upin_planid_dedup_set;
    
    uint32_t _ocpc_plus_upin_user_dedup_freq;
    uint32_t _ocpc_plus_upin_winfo_dedup_freq;
    uint32_t _ocpc_plus_upin_planid_dedup_freq;
    uint32_t _ocpc_plus_upin_ideaid_dedup_freq;

    uint32_t _ocpc_plus_upin_userid_freq_time_interval;
    uint32_t _ocpc_plus_upin_winfo_freq_time_interval;
    uint32_t _ocpc_plus_upin_ideaid_freq_time_interval;
    uint32_t _ocpc_plus_upin_planid_freq_time_interval;

    std::map<uint64_t, uint32_t> _ocpc_plus_upin_winfo_dedup_table;
    std::map<uint32_t, uint32_t> _ocpc_plus_upin_user_dedup_table;
    std::map<uint64_t, uint32_t> _ocpc_plus_upin_planid_dedup_table;
    std::map<uint64_t, uint32_t> _ocpc_plus_upin_ideaid_dedup_table;

    std::vector<ShownAdInfo> _shown_adinfo_list;
    std::vector<ShownAdTradeInfo> _shown_ad_trade_info_list;

    // adv is true view set
    std::vector<feed::usercenter::Adv> _uc_adv_is_not_true_view_list;

   // 同公司频控
    std::map<std::string, bool> _same_company_user_map; 
    std::vector<uint64_t> _userid_list;
    
    //此处新增uc_req以便迁移uc数据，保证最小代码nodiff情况的数据迁移速度，后续推全完成后清理uc代码时可删除
    feed::usercenter::UserCenterRequest _uc_req;
    // 当迁移处于中间状态时，保证parse_res和fill_req一定在最后执行
    bool _parse_res_done;
    bool _fill_req_done;

    feed::usercenter::IqiyiUserTag iqiyi_user_tag;
    const feed::usercenter::IqiyiUserTag get_iqiyi_user_tag() {
        return iqiyi_user_tag;
    }
}; // class UserCenterProcessQueryCtx

class UserCenterProcessModule : public im::remix::PbrpcBaseModule {
public:
    UserCenterProcessModule(const std::string& identifier): PbrpcBaseModule(identifier) {}

    DECLEAR_MODULE_PROC_DATA(UserCenterProcessProcData)
    DECLEAR_MODULE_QUERY_CONTEXT(UserCenterProcessQueryCtx)

    // usercenter 已合并至 intentservice
    virtual im::remix::remix_ret_t prepare_request(im::remix::Environment* env, im::remix::QueryContext* q_ctx) {
        return im::remix::REMIX_GO_ON;
    }
    virtual im::remix::remix_ret_t handle_response(im::remix::Environment* env, im::remix::QueryContext* q_ctx) {
        return im::remix::REMIX_GO_ON;
    }
    virtual bool should_ignore(im::remix::Environment* env, im::remix::QueryContext* ctx) {
        return true;
    }
    virtual im::remix::remix_ret_t create_rpc_channel(im::remix::Environment *env, im::remix::QueryContext *q_ctx) {
        return im::remix::REMIX_GO_ON;
    }

    DECLARE_RPC_SEND_REQUEST_METHOD(feed::usercenter::UserCenterService_Stub,
            UserCenterRpc,
            feed::usercenter::UserCenterRequest,
            feed::usercenter::UserCenterResponse);

    int parse_tu_expand_freq_control(im::remix::QueryContext* q_ctx);
    int parse_changshang_freq_control(im::remix::QueryContext* q_ctx);
    int get_entity_dedup_time_interval(uint32_t eshows);
    int get_entity_dedup_time_interval(uint32_t eshows, string entity);
    int get_entity_dedup_time_interval(uint32_t eshows, im::remix::QueryContext* q_ctx);
    int bes_fill_show_set(im::remix::QueryContext* q_ctx);
    int fill_show_set(im::remix::QueryContext* q_ctx);
    im::remix::remix_ret_t post_process(im::remix::QueryContext* q_ctx);
    int make_usercenter_request(im::remix::QueryContext* q_ctx, feed::usercenter::UserCenterRequest* usercenter_request);
private:
    int parse_usercenter_response(im::remix::QueryContext* q_ctx, feed::usercenter::UserCenterResponse* usercenter_response);
    int parse_user_dislike_entity(im::remix::QueryContext* q_ctx, const feed::usercenter::DislikeAdvAggInfo* dislike_entity);
    int entity_explore_num(uint32_t eshows);
    int entity_explore_num(uint32_t eshows, string entity);
    int entity_explore_num(uint32_t eshows, im::remix::QueryContext* q_ctx);
    int parse_freq_session(im::remix::QueryContext* q_ctx, const feed::usercenter::FreqFeedSessionDict* freq_session);
    int parse_asp_show_session(const feed::usercenter::ShowSession* show_session, im::remix::QueryContext* q_ctx);
    int fill_dedup_set(std::map<bsl::string, uint32_t> &dedup_table,
            uint32_t dedup_freq, uint32_t max_dedup_set_size, std::set<bsl::string> &word_dedup_set);
    int fill_dedup_set_prepare(im::remix::QueryContext* q_ctx);
    int fill_dedup_set(im::remix::QueryContext* q_ctx);
    int set_gbdt_trueviewq_fea_value(im::remix::QueryContext* q_ctx,
            std::map<std::string, float> &gbdt_trueviewq_fea_value_map,
            uint64_t ideaid, uint32_t cmatch);
    int fill_freq_control_trade_set(im::remix::QueryContext* q_ctx);
    int fill_eshow_trade_ratio_control_set(im::remix::QueryContext* q_ctx);
    uint32_t predict_gbdt_trueviewq(im::remix::QueryContext* q_ctx,
            std::map<std::string, float> &gbdt_trueviewq_fea_value_map);
    int fill_dedup_with_freq_session(im::remix::QueryContext* q_ctx, uint32_t src_id, uint32_t idx,
            const feed::usercenter::Adv &adv, bool adv_is_true_view);
    int fill_dedup_with_adv(im::remix::QueryContext* q_ctx, uint32_t src_id, uint32_t idx,
            const feed::usercenter::Adv &adv, bool adv_is_true_view);
    bool bes_crowd_remarket_freq(im::remix::QueryContext* q_ctx, 
            uint32_t userid, uint64_t show_time_interval, bool is_click);
    bool bes_smart_crowd_freq(im::remix::QueryContext* q_ctx, const feed::usercenter::Adv &adv);
    int get_bes_smart_crowd_freq_msg(im::remix::QueryContext* q_ctx);
    int get_bes_crowd_remark_freq_msg(im::remix::QueryContext* q_ctx);
    int explore_detail_with_adv(im::remix::QueryContext* q_ctx,
            uint32_t src_id, uint32_t idx, const feed::usercenter::Adv &adv);
    int fill_match_type_dedup_set(UserCenterProcessQueryCtx* curr_ctx);
    int fill_upin_query_dedup_set(UserCenterProcessQueryCtx* curr_ctx);
    uint32_t get_trade2(uint32_t userid);
    uint32_t get_meg_trade2(uint32_t userid);
    uint32_t get_trade1(uint32_t userid);
    uint32_t get_meg_trade1(uint32_t userid);
    uint32_t videoq_get_meg_trade2(uint32_t userid);
    uint32_t videoq_get_meg_trade1(uint32_t userid);
    int fill_history_rl_adv_data_list(std::vector<RLAdvData> &rl_adv_data_list, const feed::usercenter::Adv &adv);
    int fill_dedup_table(uint64_t current_time, uint64_t show_time, uint64_t time_inerval,
            const char* word, std::map<bsl::string, uint32_t> &dedup_table);
    int fill_dedup_table(UserCenterProcessQueryCtx* curr_ctx, const feed::usercenter::Adv &adv);
    void set_usercenter_ovlexp(im::rpc::GSTRpcController* cntl, im::remix::QueryContext* q_ctx);
    int fill_to_filt_tags(im::remix::QueryContext* q_ctx);
    void set_ad_clk_seq(im::remix::QueryContext* q_ctx);
    bool is_true_view_by_slot_duration(im::remix::QueryContext* q_ctx, uint64_t ideaid, uint32_t cmatch, uint32_t zero_slot_size, uint32_t slot_true_view_time_threshold);
   
}; // class UserCenterProcessQueryCtx

int compute_length(uint64_t id);
bool user_intention_short_zhuida_cmp(const UserIntentionItem& left, const UserIntentionItem& right);

} // namespace feedas
} // namespace feed

#endif
