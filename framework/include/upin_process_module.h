#ifndef APP_ECOM_FEED_FEEDAS_UPIN_PROCESS_MODULE_H
#define APP_ECOM_FEED_FEEDAS_UPIN_PROCESS_MODULE_H

#include "remix_pub.h"
#include "raw_buffer_base_module.h"
#include "upin_data.h"
#include "feedas_defines.h"
#include "ut_age_id_dict.pb.h"
#include "feedas_gflags.h"
#include "feedas_utils.h"
#include "upin_long_status.pb.h"
#include "xbox_parallel_request_manager.h"
#include "feed_aod.pb.h"
#include "video_feature.pb.h"
#include "src_info_conf.yacl.h"
#include "usercenter_interface.pb.h"
#include "haokan_interest_feature.pb.h"
#include "long_term_fea_xbox.pb.h"
#include "user_model_attention.pb.h"

namespace feed {
namespace feedas {

class UpinProcessProcData : public im::remix::ModBaseProcData {
public:
    virtual int initialize(const im::remix::RemixConfUnit *module_conf_unit) {
        CTRACE_LOG("upin process proc data initialize");

        if (module_conf_unit->get_conf_int("max_history_query",
                _conf_max_history_query) != 0) {
            CWARNING_LOG("failed to load max_history_query");
            return -1;
        }
        if (module_conf_unit->get_conf_cstr("search_history_table",
                _conf_search_history_table, sizeof(_conf_search_history_table))
                != 0) {
            CWARNING_LOG("failed to load search_history_table");
            return -1;
        }

        if (FLAGS_enable_long_term_fea) {
            if (module_conf_unit->get_conf_cstr("long_term_fea",
                    _conf_long_term_fea, sizeof(_conf_long_term_fea))
                != 0) {
                CWARNING_LOG("failed to load long_term_fea");
                return -1;
            }
        }
        else {
            _conf_long_term_fea[0] = '\0';
        }

        if (FLAGS_xbox_freq_control) {
            if (module_conf_unit->get_conf_cstr("UserSession",
                        _conf_xbox_freq_control_table, sizeof(_conf_xbox_freq_control_table))
                    != 0) {
                CWARNING_LOG("failed to load xbox_freq_control_table");
                return -1;
            }
        }

        if (FLAGS_user_preference_trade2_freq_control) {
            if (module_conf_unit->get_conf_cstr("intent_ann_1",
                        _conf_user_preference_trade2_freq_control_table, 
                        sizeof(_conf_user_preference_trade2_freq_control_table)) != 0){
                CWARNING_LOG("failed to load user_preference_trade2_freq_control_table");
                return -1;
            }
        }

        if (FLAGS_xbox_async_next_req) {
            if (module_conf_unit->get_conf_cstr("Async_Req_Next",
                        _conf_xbox_async_next_req_table, sizeof(_conf_xbox_async_next_req_table))
                    != 0) {
                CWARNING_LOG("failed to load xbox_async_next_req_table");
                return -1;
            }
        }
        
        if (FLAGS_xbox_brand_freq_control) {
            if (module_conf_unit->get_conf_cstr("UserSessionBrand",
                        _conf_xbox_brand_freq_control_table, sizeof(_conf_xbox_brand_freq_control_table))
                    != 0) {
                CWARNING_LOG("failed to load xbox_brand_freq_control_table");
                return -1;
            }
        }

        if (FLAGS_enable_video_feature) {
            if (module_conf_unit->get_conf_cstr("video_feature_table",
                    _conf_video_feature_table, sizeof(_conf_video_feature_table))
                    != 0) {
                CWARNING_LOG("failed to load video_feature_table");
                return -1;
            }
        }
        if (FLAGS_enable_feed_online_interest_feature) {
            if (module_conf_unit->get_conf_cstr("feed_query_to_interest_table",
                    _conf_feed_query_to_interest_table, 
                    sizeof(_conf_feed_query_to_interest_table)) != 0) {
                CWARNING_LOG("failed to load feed_query_to_interest_table");
                return -1;
            }
        }

        return 0;
    }

    int get_conf_max_history_query() {
        return _conf_max_history_query;
    }
    const char * get_conf_search_history_table() {
        return _conf_search_history_table;
    }    

    const char * get_conf_long_term_fea() {
        return _conf_long_term_fea;
    }
    
    const char * get_conf_xbox_freq_control_table() {
        return _conf_xbox_freq_control_table;
    }

    const char * get_conf_xbox_async_next_req_table() {
        return _conf_xbox_async_next_req_table;
    }

    const char * get_conf_user_preference_trade2_freq_control_table() {
        return _conf_user_preference_trade2_freq_control_table;
    }
    
    const char * get_conf_xbox_brand_freq_control_table() {
        return _conf_xbox_brand_freq_control_table;
    }
    const char * get_conf_video_feature_table() {
        return _conf_video_feature_table;
    }

    const char * get_conf_feed_query_to_interest_table() {
        return  _conf_feed_query_to_interest_table;
    }

private:
    int _conf_max_history_query;
    char _conf_search_history_table[50];
    char _conf_xbox_freq_control_table[50];
    char _conf_user_preference_trade2_freq_control_table[50];
    char _conf_xbox_async_next_req_table[50];
    char _conf_xbox_brand_freq_control_table[50];
    char _conf_video_feature_table[50];
    char _conf_feed_query_to_interest_table[50];
    char _conf_long_term_fea[50];

    friend class UpinProcessModule;

};

class UpinProcessQueryCtx : public im::remix::RawBufferModQueryContext {
public:
    UpinProcessQueryCtx() {}
    ~UpinProcessQueryCtx() {}

    // ??印notice??志
    void record_notice_log(im::remix::QueryContext* q_ctx);
    void record_index_log(im::remix::QueryContext* q_ctx);
    // ???蛹?????
    void record_monitor_items(im::remix::QueryContext* qctx);

    virtual int init_context() {
        CTRACE_LOG("upin process query ctx init context");

        clear();
        return 0;
    }

    virtual int clear() {
        CTRACE_LOG("upin process query ctx clear");
        RawBufferModQueryContext::clear();
        _upin_user_dedup_set.clear();
        _upin_ideaid_dedup_set.clear();
        _upin_planid_dedup_set.clear();

        _upin_trade2_dedup_set.clear();

        _upin_user_pref_trade2_control_set.clear();
        _upin_trade2_eshow_ratio_control_set.clear();

        wise_dt_attr_info.dt_interest_vector.clear();
        wise_dt_attr_info.dt_applist.clear();
        //wise_dt_attr_info.kaiwu_interest_vector.clear();
        wise_dt_attr_info.dt_intent_vector.clear();
        wise_dt_attr_info.update_time = 0;
        wise_dt_attr_info.age_id = 0;
        wise_dt_attr_info.age_weight = 0;
        wise_dt_attr_info.gender_id = 0;
        wise_dt_attr_info.gender_weight = 0;
        wise_dt_attr_info.age_v2_confidence = UINT32_MAX;
        wise_dt_attr_info.gender_confidence = UINT32_MAX;
        wise_dt_attr_info.marriage_confidence = 0;
        wise_dt_attr_info.edu_confidence = 0;
        wise_dt_attr_info.trade_id = UINT64_MAX;
        wise_dt_attr_info.income_id = UINT64_MAX;
        wise_dt_attr_info.agepoint_id=UINT64_MAX;
        wise_dt_attr_info.asset_id=UINT64_MAX;
        wise_dt_attr_info.educational_level_id=UINT64_MAX;
        wise_dt_attr_info.job_id=UINT64_MAX;
        wise_dt_attr_info.consumption_id=UINT64_MAX;
        wise_dt_attr_info.car_level_id=UINT64_MAX;
        wise_dt_attr_info.house_level_code=UINT64_MAX;
        wise_dt_attr_info.house_level_rank=UINT64_MAX;
        //学生阶段
        wise_dt_attr_info.stage_id = UINT64_MAX;
        wise_dt_attr_info.marriage_id = UINT64_MAX;
        wise_dt_attr_info.constellation_id = UINT64_MAX;
        wise_dt_attr_info.query_profile[0] = '\0'; 
        wise_dt_attr_info.dt_deviceinfo.clear();
        wise_dt_attr_info.dt_consum_intent_list.clear();
        wise_dt_attr_info.video_profile_weekday_clks.clear();
        wise_dt_attr_info.video_profile_daytime_clks.clear();
        wise_dt_attr_info.video_profile_gapday_clks.clear();
        wise_dt_attr_info.video_profile_truncate.clear();
        wise_dt_attr_info.video_profile_truncate_tag.clear();
        wise_dt_attr_info.dt_applist_new.clear();
        wise_dt_attr_info.dt_applist_hfreq_vector.clear();
        wise_dt_attr_info.dt_applist_lfreq_vector.clear();

        _history_search_query.clear();

        _video_feature.clear();
        _haokan_interest_vec.clear();
        _feed_interest_vec.clear();
        _feed_online_interest_vec.clear();

        _long_term_fea_search = "";
        _long_term_fea_browse = "";
        _long_term_fea_ad = "";

        wise_dt_attr_info.acg_v2_baixin_r0 = -1.0;
        wise_dt_attr_info.acg_v2_baixin_r1 = -1.0;
        wise_dt_attr_info.acg_v2_an_fraudv1_r0 = -1.0;
        wise_dt_attr_info.acg_v2_an_fraudv1_r1 = -1.0;
        wise_dt_attr_info.acg_v2_an_fraudv2_r0 = -1.0;
        wise_dt_attr_info.acg_v2_an_fraudv2_r1 = -1.0;
        wise_dt_attr_info.acg_v2_an_fraudv2_r2 = -1.0;
        wise_dt_attr_info.acg_v2_jiexin_score = -1.0;
        wise_dt_attr_info.acg_v2_paipaidai_score = -1.0;
        wise_dt_attr_info.acg_v2_wx_score = -1.0;
        wise_dt_attr_info.acg_v2_za_score = -1.0;
        wise_dt_attr_info.acg_v2_person_credit = -1.0;
        wise_dt_attr_info.acg_v2_high_consumer = -1.0;
        wise_dt_attr_info.acg_v2_job_stable = -1.0;
        wise_dt_attr_info.acg_v2_za_fraud = -1.0;
        wise_dt_attr_info.acg_v2_small_break = -1.0;
        wise_dt_attr_info.acg_v2_after_mid_break = -1.0;
        wise_dt_attr_info.acg_v2_mid_break = -1.0;

        return 0;
    }

    wise_dt_attr_info_t& get_wise_dt_attr_info() {
        return wise_dt_attr_info;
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
    std::set<uint32_t>& get_upin_trade2_dedup_set() {
        return _upin_trade2_dedup_set;
    }  

    std::vector<std::string> get_history_search_query() {
        return _history_search_query;
    }
    std::vector<std::string>* get_history_search_query_mod() {
        return &_history_search_query;
    }
    video_feature_t& get_video_feature() {
        return _video_feature;
    }

    std::vector<haokan_interest_t>& get_haokan_interest_feature() {
        return _haokan_interest_vec;
    }
    
    std::vector<haokan_interest_t>& get_feed_interest_feature() {
        return _feed_interest_vec;
    }

    std::vector<haokan_interest_t>& get_feed_online_interest_feature() {
        return _feed_online_interest_vec;
    }

    const bsl::string& get_long_term_fea_search() {
        return _long_term_fea_search;
    }

    const bsl::string& get_long_term_fea_browse() {
        return _long_term_fea_browse;
    }

    const bsl::string& get_long_term_fea_ad() {
        return _long_term_fea_ad;
    }

    void set_long_term_fea_search(const char* str) {
        _long_term_fea_search = str;
    }

    void set_long_term_fea_browse(const char* str) {
        _long_term_fea_browse = str;
    }

    void set_long_term_fea_ad(const char* str) {
        _long_term_fea_ad = str;
    }
   
public:

    // ranker????去??????
    std::set<uint32_t> _upin_user_dedup_set;
    std::set<uint64_t> _upin_ideaid_dedup_set;
    std::set<uint64_t> _upin_planid_dedup_set;

    std::set<uint32_t> _upin_trade2_dedup_set;

    // user pref 
    std::set<uint32_t> _upin_user_pref_trade2_control_set;
    std::set<uint32_t> _upin_trade2_eshow_ratio_control_set;

    wise_dt_attr_info_t wise_dt_attr_info;

    // ?没???去7?7??(??????????8?8小时)????????息. ? ??xbox?时?????
    std::vector<std::string> _history_search_query;

    // -------- 一????要实?? end ---------------
    video_feature_t _video_feature;
    std::vector<haokan_interest_t> _haokan_interest_vec;
    std::vector<haokan_interest_t> _feed_interest_vec;
    std::vector<haokan_interest_t> _feed_online_interest_vec;

    // 长期特征搜索
    bsl::string _long_term_fea_search;
    // 长期特征浏览
    bsl::string _long_term_fea_browse;
    // 长期特征广告
    bsl::string _long_term_fea_ad;

    friend class UpinProcessModule;
    friend class UserCenterProcessModule;
    friend class UpinData;
};

class UpinProcessModule : public im::remix::RawBufferBaseModule { 
public:
    UpinProcessModule(const std::string& identifier) :
       im::remix::RawBufferBaseModule(identifier) {}

    DECLEAR_MODULE_PROC_DATA(UpinProcessProcData)
    DECLEAR_MODULE_QUERY_CONTEXT(UpinProcessQueryCtx)

    virtual im::remix::remix_ret_t create_rpc_channel(
            im::remix::Environment *env,
            im::remix::QueryContext *q_ctx);

    virtual int expect_run_time();

    virtual im::remix::remix_ret_t prepare_request(
        im::remix::Environment *env,
        im::remix::QueryContext *q_ctx);

    virtual im::remix::remix_ret_t handle_response(
        im::remix::Environment *env,
        im::remix::QueryContext *q_ctx);

    virtual im::remix::remix_ret_t init_monitor_item();

    virtual im::remix::remix_ret_t register_dict();
    virtual bool should_ignore(im::remix::Environment* env, im::remix::QueryContext* ctx);
};

} // namespace feedas
} // namespace feed

#endif
