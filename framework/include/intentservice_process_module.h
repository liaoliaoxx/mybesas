// Copyright (c) 2019 Baidu.com, Inc. All Rights Reserved

#ifndef APP_ECOM_FEED_FEEDAS_INTENTSERVICE_PROCESS_MODULE_H
#define APP_ECOM_FEED_FEEDAS_INTENTSERVICE_PROCESS_MODULE_H

#include "remix_pub.h"
#include "pbrpc_module_data.h"
#include "pbrpc_base_module.h"
#include "kaiwu4nad_service.pb.h"
#include "intent_service.pb.h"
#include "feedas_defines.h"
#include "feedas_gflags.h"
#include "upin_data.h"
#include "usercenter_interface.pb.h"
#include "usercenter_process_module.h"

static constexpr uint32_t INTENT_MAX_RECORDS_SIZE = 20;

namespace feed {
namespace feedas {

#define CHECK_AND_SET_FIELD(SRC_MSG, SRC_FIELD, DST_PTR, DST_FIELD) \
do {                                                                \
    if (SRC_MSG.has_##SRC_FIELD()) {                                \
        DST_PTR->set_##DST_FIELD(SRC_MSG.SRC_FIELD());              \
    }                                                               \
} while (0)

#define CHECK_AND_SET_REPEATED_FIELD(SRC_MSG, SRC_FIELD, DST_PTR, DST_FIELD) \
do {                                                                        \
    for (int macro_iterator = 0;                                            \
            macro_iterator < SRC_MSG.SRC_FIELD##_size();                    \
            ++macro_iterator) {                                                 \
        DST_PTR->add_##DST_FIELD(SRC_MSG.SRC_FIELD(macro_iterator));        \
    }                                                                       \
} while (0)

#define CHECK_POINTER_NULL(ptr)\
do {                                          \
    if (ptr == NULL) {                        \
        CFATAL_LOG("This pointer is null");   \
        return -1;                            \
    }                                         \
} while (0)
typedef uap::proto::dmp::UserFeature::UserProfile::ProfileTag::OpenidProperty::PaProperty PaProperty_Old;
enum kaiwu_education {
    KAIWU_EDU_PROF_EMPTY = 0,
    KAIWU_EDU_PROF_GAOZHONG = 571,
    KAIWU_EDU_PROF_DAZHUAN = 426,
    KAIWU_EDU_PROF_DAXUE = 427,
};

enum kaiwu_gender {
    KAIWU_GENDER_MALE = 5207,
    KAIWU_GENDER_FEMALE = 5208,
};

enum FreqType {
    FREQ_TYPE_DEFAULT = 0,
    FREQ_TYPE_TU = 1,
    FREQ_TYPE_APPSID = 2,
};

enum pid_zhixiashi {
    BEIJING = 1,
    SHANGHAI = 2,
    TIANJIN = 3,
    CHONGQING = 33,
};

enum IdmIndex {
    IDM_CUID    = 0,
    IDM_BAIDUID = 1,
    IDM_IMEI    = 2,
    IDM_IDFA    = 3,
    IDM_OAID    = 4,
    IDM_MAC,
    IDM_COUNT,
};

struct kaiwu_query_t {
    char query[FEED_MAX_QUERY_LEN];
    int32_t weight;
};

struct kaiwu_ei_query_list_info_t{
    char query[FEED_MAX_QUERY_LEN];
    uint32_t weight;
    uint64_t behavior_source;
    uint32_t timestamp;
    kaiwu_ei_query_list_info_t() {
        query[0] = '\0';
        weight = 0;
        behavior_source = 0;
        timestamp = 0;
    }
};

struct kaiwu_interest_t {
    uint64_t id;
    uint32_t weight;
};

struct kaiwu_wise_query_t {
    uint32_t timestamp;
    char query[FEED_MAX_QUERY_LEN];
};

struct getui_item {
    char name[MAX_FILE_NAME_LEN];
    uint64_t id;
    char category[MAX_FILE_NAME_LEN];
    getui_item() {
        name[0] = '\0';
        id = 0;
        category[0] = '\0';
    }
};

struct getui_app_info_t {
    int clear_all() {
        _getui_act_days.clear();
        _getui_notact_days.clear();
        _getui_unknown_days.clear();
        return 0;
    };
    
    uint64_t app_id;
    std::vector<uint64_t> _getui_act_days;
    std::vector<uint64_t> _getui_notact_days;
    std::vector<uint64_t> _getui_unknown_days;
    float _getui_app_idf;
};

struct app_active_score_t{
    uint64_t app_id;
    float score;

    int clear_all(){
        app_id = 0;
        score = 0.0f;
        return 0;
    }

    // 按score逆序排序
    bool operator<(const app_active_score_t& other) const {
        return score > other.score;
    }
};

struct kaiwu_attr_t {
    int clear_all() {
        kaiwu_query_list.clear();
        kaiwu_partial_query_list.clear();
        kaiwu_qp_intent_list.clear();
        kaiwu_ei_query_list_info_list.clear();
        kaiwu_interest_list.clear();
        PROTOBUF_CLEAR(uap::utility::ei_transformer::mizong::UserLocations, kaiwu_user_locations);
        lt_intent_crowds_vector.clear();
        kaiwu_search_query_list.clear();
        kaiwu_30day_wise_query_list.clear();
        kaiwu_rest_ei_query_list_info_list.clear();
        return 0;
    };

    vector<kaiwu_query_t> kaiwu_query_list;
    //query list中仅搜索的数据
    vector<kaiwu_query_t> kaiwu_search_query_list;
    vector<kaiwu_query_t> kaiwu_partial_query_list;
    //query list中30天搜索词
    vector<kaiwu_wise_query_t> kaiwu_30day_wise_query_list;
    // 开物潜在意图1
    vector<kaiwu_query_t> kaiwu_qp_intent_list;
    vector<kaiwu_ei_query_list_info_t> kaiwu_ei_query_list_info_list;//ei_query_list to asplog
    vector<dt_interest_t> kaiwu_interest_list;//feedbs会使用
    uap::utility::ei_transformer::mizong::UserLocations kaiwu_user_locations;
    std::vector<dt_interest_t> lt_intent_crowds_vector;//feedbs从开物读取，不要从wise_dt_attr_info中读取
    std::vector<kaiwu_ei_query_list_info_t> kaiwu_rest_ei_query_list_info_list;//kaiwu_ei_query_list_info_list有个数的截断，这里是剩下的
};

class IntentServiceProcessProcData : public im::remix::ModBaseProcData {
public:
    IntentServiceProcessProcData() {}
    ~IntentServiceProcessProcData() {}

    int initialize(const im::remix::RemixConfUnit* module_conf_unit);

private:

};

struct IntentCommonProfileRes {
    void insert_field_kv(const std::string& k, const std::string& v) {
        if (intent_common_profile_map.count(k)) {
            CFATAL_LOG("Field[%s] exists!", k.c_str());
        }
        intent_common_profile_map.insert({k, v});
        CDEBUG_LOG("k[%s],v[%s] insert to intent_common_profile_map succ", k.c_str(), v.c_str());
    }

    void record_field_parse_succ(uint32_t idx) {
        int counter_size = 1, order = idx;
        if (idx > 64) {
            counter_size = idx / 64;
            order = idx % 64;
            if (order > 0) {
                counter_size += 1;
            }
        }
        
        if (counter_size > INTENT_MAX_RECORDS_SIZE) {
            CWARNING_LOG("counter_size[%d] is more than MAX_SIZE[%u]", 
                    counter_size, INTENT_MAX_RECORDS_SIZE);
            return;
        }

        int diff = counter_size - parse_succ_records.size();
        if (diff > 0) {
            for (int i = 0; i < diff; ++i) {
                parse_succ_records.emplace_back(0);
            }
        }
        
        if (counter_size - 1 < parse_succ_records.size()) {
            parse_succ_records[counter_size - 1] |= (1 << (order - 1)); // idx start from 1
        }
    }

    std::string get_field_value(const std::string& field_name) {
        auto it = intent_common_profile_map.find(field_name);
        if (it != intent_common_profile_map.end()) {
            CDEBUG_LOG("field_name[%s] find value[%s] succ", field_name.c_str(), it->second.c_str());
            return it->second;
        }
        return "-";
    }

    const char* print_debug_info() {
        bsl::string debug_str = "";
        for (auto iter = intent_common_profile_map.begin(); iter != intent_common_profile_map.end(); ++iter) {
            debug_str.appendf("%s:%s,", iter->first.c_str(), iter->second.c_str());
        }
        return debug_str.c_str();
    }

    void clear() {
        parse_succ_records.clear();
        intent_common_profile_map.clear();
    }

    std::vector<uint64_t> parse_succ_records;
    std::unordered_map<std::string, std::string> intent_common_profile_map;
};

class IntentServiceProcessQueryCtx : public im::remix::PbrpcModQueryContext {
public:
    IntentServiceProcessQueryCtx() : _intentservice_request(nullptr), _intentservice_response(nullptr), _intentservice_cntl(nullptr) {}
    ~IntentServiceProcessQueryCtx() {}
    int init_context();
    int clear();
    const std::string& get_intentservice_ip() const {
        return _intentservice_ip;
    }
    bool is_intentservice_valid() const {
        return _is_intentservice_valid;
    }
    IntentCommonProfileRes& get_intent_common_profile_res() {
        return _intent_common_profile_res;
    }

    // 打印notice日志
    void record_notice_log(im::remix::QueryContext* qctx);
    // 添加监控项
    void record_monitor_items(im::remix::QueryContext* qctx);

    // 添加指标测试
    void record_index_log(im::remix::QueryContext* qctx);

    // intentservice
    im::goldengate::intent::IntentAllResponse* _intentservice_response;
    im::goldengate::intent::IntentAllRequest* _intentservice_request;
    im::rpc::GSTRpcController* _intentservice_cntl;

    std::string _intentservice_ip;
    bool _is_intentservice_valid;
    kaiwu_attr_t _kaiwu_attr;
    uint64_t _kaiwu_education;
    //appid
    std::vector<kaiwu::kaiwu4nad::AppItem> _app_infos;
    //lookalike
    std::vector<kaiwu::kaiwu4nad::UserProfile> _looklike_crowds;
    //pa_user_profile
    std::vector<kaiwu::kaiwu4nad::UserProfile> _pa_user_profile;
    std::vector<kaiwu::kaiwu4nad::Haokan> _hao_kan_list;
    std::vector<kaiwu::kaiwu4nad::EIQueryItem> _pa_kt_list;
    //user_query
    std::vector<kaiwu::kaiwu4nad::QueryItem> _pa_user_query;
    im::goldengate::intent::DMPResponse* _intent_dmp_info;
    // getui_info
    std::vector<uint64_t> _getui_applist;
    std::vector<getui_item> _getui_attribute;
    std::vector<getui_item> _getui_device;
    std::vector<getui_item> _getui_interest;
    std::vector<float> _getui_user_vector;
    std::vector<getui_app_info_t> _getui_applist_info;    
    std::vector<app_active_score_t> _getui_applist_with_active_scores;    
    std::vector<std::vector<uint64_t>> _getui_applist_active_clusters;    
    std::vector<uint32_t> _use_idm_result;
    IntentCommonProfileRes _intent_common_profile_res;
    std::vector<LocationInfo> freq_locs_home;
    std::vector<LocationInfo> freq_locs_company;
    bsl::string freqlocs_add_confidence_str;

    bool _ignore_dmp;
    bool _has_set_ignore_dmp;
    bool _ignore_intent4uc;
    bool _ignore_uas;
    // UAS数据能否随Intent请求获取到
    bool _has_set_uas_compatible;
    bool _uas_compatible;
};

class IntentServiceProcessModule : public im::remix::PbrpcBaseModule {
public:
    explicit IntentServiceProcessModule(const std::string& identifier)
        : im::remix::PbrpcBaseModule(identifier) {}

    DECLEAR_MODULE_PROC_DATA(IntentServiceProcessProcData)
    DECLEAR_MODULE_QUERY_CONTEXT(IntentServiceProcessQueryCtx)

    im::remix::remix_ret_t prepare_request(
                im::remix::Environment *env,
                im::remix::QueryContext *q_ctx);
    im::remix::remix_ret_t handle_response(
                im::remix::Environment *env,
                im::remix::QueryContext *q_ctx);
    int make_intentservice_resquest(im::remix::QueryContext* q_ctx,
            im::goldengate::intent::IntentAllRequest* req);
    void clean_intentservice_request(im::remix::QueryContext *q_ctx,
        im::goldengate::intent::IntentAllRequest *req);

    int parse_response(im::remix::QueryContext* q_ctx);

    int make_entity_request(im::remix::QueryContext* q_ctx, im::goldengate::intent::IntentAllRequest* req);
    int parse_entity_response(im::remix::QueryContext* q_ctx);
    int make_invest_will_request(im::remix::QueryContext* q_ctx, im::goldengate::intent::IntentAllRequest* req);
    int parse_invest_will_response(im::remix::QueryContext* q_ctx);
    int make_bes_user_profile_request(im::remix::QueryContext* q_ctx, im::goldengate::intent::IntentAllRequest* req); 
    int parse_bes_user_profile_response(im::remix::QueryContext* q_ctx);
    int parse_haokan_interaction_response(im::remix::QueryContext* q_ctx);
    int make_dmp_request(im::remix::QueryContext* q_ctx, im::goldengate::intent::IntentAllRequest* req);
    int parse_common_profile(im::remix::QueryContext* q_ctx, const im::goldengate::intent::IntentAllResponse* res);
    int parse_uc_als_res(im::remix::QueryContext* q_ctx);
    int uc2intentservice(im::remix::QueryContext* q_ctx, im::goldengate::intent::IntentAllRequest* req);
    int parse_agg_session_info(im::remix::QueryContext* q_ctx);
    int parse_video_agg_session_info(im::remix::QueryContext* q_ctx);
    int parse_video_agg_session_feas(im::remix::QueryContext* q_ctx);
    int video_agg_session_setadv(feed::usercenter::SessionItem* item, const im::goldengate::intent::Adv* adv);
    int video_agg_session_getfeas(const std::vector<const im::goldengate::intent::Adv*>& adv_vec, im::remix::QueryContext* q_ctx);
    int parse_splay_profile(const std::vector<const im::goldengate::intent::Adv*>& adv_vec, im::remix::QueryContext* q_ctx);
    int parse_bes_agg_info(im::remix::QueryContext* q_ctx);
    int parse_user_dislike_entity(im::remix::QueryContext* q_ctx);
    int parse_user_intention_ad(im::remix::QueryContext* q_ctx);
    int replace_dmp_location_to_intent_service(
                uap::utility::ei_transformer::mizong::Location& location,
                im::remix::QueryContext* q_ctx);

    int make_behavior_request(im::remix::QueryContext* q_ctx, im::goldengate::intent::IntentAllRequest* req);
    int parse_fc_query(im::remix::QueryContext* q_ctx, const im::goldengate::intent::BehaviorResponse& bev_res);
    int parse_bes_appstore_search_query(im::remix::QueryContext* q_ctx, const im::goldengate::intent::BehaviorResponse& bev_res); // appstore query
    int parse_bes_win_lose_info(im::remix::QueryContext* q_ctx, const im::goldengate::intent::BehaviorResponse& bev_res);
    int parse_operators(im::remix::QueryContext* q_ctx, const im::goldengate::intent::UserProfileResponse& user_profile); // 运营商
    int parse_behavior_realtime_ad(im::remix::QueryContext* q_ctx, const im::goldengate::intent::BehaviorResponse& bev_res); // 实时广告
    int parse_behavior_query_and_ad(im::remix::QueryContext* q_ctx, const im::goldengate::intent::BehaviorResponse& bev_res); // 用户搜索词和长期点击、完播、转化广告
    int parse_half_year_clk_titles(im::remix::QueryContext* q_ctx, const im::goldengate::intent::BehaviorResponse& bev_res);
    int parse_behavior_response(im::remix::QueryContext* q_ctx);
    int parse_user_understand_xbox_signal(im::remix::QueryContext* q_ctx, const im::goldengate::intent::UserTagResponse& user_tag);
    int parse_bes_user_action_info(im::remix::QueryContext* q_ctx, const im::goldengate::intent::UserProfileResponse& user_profile);
    int parse_agile_card_feedback(im::remix::QueryContext* query_ctx, const im::goldengate::intent::BehaviorResponse& bev_res);    
    int agile_feedback_type_handle(im::remix::QueryContext* query_ctx, const im::goldengate::intent::AgileCardAdv& agile_adv);
    void check_set_agile_card_client_id(im::goldengate::intent::FlowInfo& flow_info);
    int make_ad_jianfang_behavior_request(im::remix::QueryContext* q_ctx, im::goldengate::intent::IntentAllRequest* req);
    int make_video_session_request(im::remix::QueryContext* q_ctx, im::goldengate::intent::IntentAllRequest* req);
    int parse_ad_jianfang_behavior_response(im::remix::QueryContext* q_ctx);
    void parse_ad_jianfang_behavior_use_entity(ThreadData& td,
            const im::goldengate::intent::AdExposeInfo& ad_expose_info,
            const uint32_t& time_delta, const uint32_t& entity_thr, const float& percent_thr,
            const std::set<uint32_t>& trade_set);

    void make_user_intention_item(const im::goldengate::intent::IntentEntityItem&, UserIntentionItem&);
    void make_user_intent_query_bidword_item(const im::goldengate::intent::IntentRewriteItem&, feed::feedas::UserIntentRewriteItem&);

    void make_user_intent_title_bidword_item(const im::goldengate::intent::IntentRewriteItem&, feed::feedas::UserIntentRewriteItem&);

    int parse_ei_query_list_info(const im::goldengate::intent::DMPResponse* dmp_response,
                            kaiwu_attr_t& kaiwu_attr, im::remix::QueryContext* q_ctx);
    int parse_idm_response(const im::goldengate::intent::idm::IDMResponse* idm_response,
                            im::remix::QueryContext* q_ctx);
    int parse_new_ei_query_list_info(const im::goldengate::intent::DMPResponse* dmp_response,
                            kaiwu_attr_t& kaiwu_attr, im::remix::QueryContext* q_ctx);
    int parse_user_basic_tag(const im::goldengate::intent::DMPResponse* dmp_response,
                            kaiwu_attr_t& kaiwu_attr, im::remix::QueryContext* q_ctx);
    int parse_user_locations(const im::goldengate::intent::DMPResponse* dmp_response,
                            kaiwu_attr_t& kaiwu_attr, im::remix::QueryContext* q_ctx);
    int parse_user_realtime_locations(const im::goldengate::intent::sinan::LocationResponse& location_response,
                            im::remix::QueryContext* q_ctx);
    int parse_cca_iploc(const im::goldengate::intent::IntentAllResponse* intent_all_response,
                            im::remix::QueryContext* q_ctx);
    int parse_other_cca_iploc(const im::goldengate::intent::IntentAllResponse* intent_all_response,
                            im::remix::QueryContext* q_ctx);
    int parse_app_info(const im::goldengate::intent::DMPResponse* dmp_response,
            im::remix::QueryContext* q_ctx);
    int parse_looklike_crowds(const im::goldengate::intent::DMPResponse& dmp_response,
                im::remix::QueryContext* q_ctx);
    int parse_new_looklike_crowds(const im::goldengate::intent::DMPResponse& dmp_response,
                im::remix::QueryContext* q_ctx);
    int parse_new_mini_app_feature(const im::goldengate::intent::DMPResponse& dmp_response,
                im::remix::QueryContext* q_ctx);
    int parse_haokan_list(const im::goldengate::intent::DMPResponse& dmp_response,
                im::remix::QueryContext* q_ctx);
    int parse_pa_kt_list(const im::goldengate::intent::DMPResponse& dmp_response,
                im::remix::QueryContext* q_ctx);
    int parse_pa_user_query(const im::goldengate::intent::DMPResponse& dmp_response,
                im::remix::QueryContext* q_ctx);
    int parse_getui_info(const im::goldengate::intent::GetuiResponse* getui_response,
            im::remix::QueryContext* q_ctx);

    int fill_flow_info(im::remix::QueryContext* q_ctx,
            im::goldengate::intent::IntentAllRequest* intentservice_request);
    int fill_intent_uas_info(im::remix::QueryContext *q_ctx,
            const aspreq_data_t &asp_req,
            im::goldengate::intent::IntentAllRequest *req);

    int fill_idm_request(im::remix::QueryContext* q_ctx,
            im::goldengate::intent::IntentAllRequest* intentservice_request);
    int set_feature_to_location(const uap::proto::interface::UserLocationFeatureItem& loc_feature_item, 
        uap::utility::ei_transformer::mizong::Location* loc);
    int set_pa_user_profile_openid_property(kaiwu::kaiwu4nad::UserProfile& pa_user_profile,
            const uap::proto::interface::BusinessTagProperty& property);
    virtual im::remix::remix_ret_t create_rpc_channel(
            im::remix::Environment *env,
            im::remix::QueryContext *q_ctx);
    void set_return_expids(im::remix::QueryContext* q_ctx, im::goldengate::intent::IntentAllResponse* intentservice_response);
    int set_lookalike_item(kaiwu::kaiwu4nad::UserProfile*lal_crowd, const
            uap::proto::interface::UserBusinessTagItem& tag_item, int source);
    virtual int expect_run_time();
    virtual im::remix::remix_ret_t init_monitor_item();
    void set_ovlexp(im::rpc::GSTRpcController* cntl, im::remix::QueryContext* q_ctx);
    bool should_ignore(im::remix::Environment* env,
            im::remix::QueryContext* ctx);
    bool ignore_dmp(im::remix::QueryContext* q_ctx);
    bool set_ignore_dmp(im::remix::QueryContext* q_ctx);

    bool ignore_intent4uc(im::remix::QueryContext* q_ctx);
    bool set_uas_compatible(im::remix::QueryContext* q_ctx);
    bool uas_compatible(const ThreadData &td) const;

    bool is_in_tuappsid_whitelist(im::remix::QueryContext* ctx);
    void pick_adv(const im::goldengate::intent::Adv& intent_adv, feed::usercenter::Adv* adv);
    bool bes_expose_filter(const feed::usercenter::UserCenterRequest& _uc_req, const im::goldengate::intent::Adv& adv);
    int parse_freq_session(im::remix::QueryContext* q_ctx);
    int parse_asp_show_session(im::remix::QueryContext* q_ctx, uint32_t cmd);
    int parse_bes_user_tag(im::remix::QueryContext* q_ctx);
    int parse_videoq_emb(im::remix::QueryContext* q_ctx);
    int parse_videoq_advs(im::remix::QueryContext* q_ctx);
    int parse_videoq_embdict(im::remix::QueryContext* q_ctx);
    int parse_realtime_cuid_sequence(im::remix::QueryContext* q_ctx);
    int realtime_cuid_sequence_getfeas(const std::vector<const im::goldengate::intent::Adv*>& adv_vec, im::remix::QueryContext* q_ctx);
    int parse_video_entity_profile(im::remix::QueryContext* q_ctx);
    int parse_video_mmdict_profile(im::remix::QueryContext* q_ctx);
    void parse_video_mmdict_profile_map(const ::google::protobuf::RepeatedPtrField< ::std::string>& items, 
        const int max_size, std::unordered_map<std::string, std::string>& item_map);
    int parse_video_content_tag_profile(im::remix::QueryContext* q_ctx);
    
    int parse_interest_7_30_180_response(im::remix::QueryContext* q_ctx);
    int get_us_interest_feature(const im::goldengate::intent::TagItem& interest_info,
                std::string& us_interest_conv_click, uint32_t start_timestamp, bool is_click);
    int us_interest_conv_click_substr(std::string& us_interest_conv_click);
    int parse_user_short_term_entity_to_exit(im::remix::QueryContext* q_ctx, ThreadData& td, 
            const std::string& entity, uint64_t entity_sign, uint64_t last_eshow_time, uint32_t eshows,
            UserCenterProcessModule& uc_module);
    int parse_user_id_show_map(im::remix::QueryContext* q_ctx);
    virtual im::remix::remix_ret_t record_debugpf_info(im::remix::Environment* env, im::remix::QueryContext* q_ctx);
    // 声明RpcService的Stub和Method, 生成send函数
    DECLARE_RPC_SEND_REQUEST_METHOD(im::goldengate::intent::IntentService_Stub,
            get_intent_all,
            im::goldengate::intent::IntentAllRequest,
            im::goldengate::intent::IntentAllResponse)
    // 判断是否命中厂商意图预取流量uas、rewrite、idm上移sa
    bool hit_intent_prefetch_kpi_opt
    (im::remix::QueryContext* q_ctx);
    //增加请求意图成功数鹰眼打点
    int add_intent_succ_mri_log(im::remix::QueryContext *q_ctx, bool gst_succ);
    int parse_user_freq_locations(const im::goldengate::intent::sinan::LocationResponse& location_response,
                            im::remix::QueryContext* q_ctx);

private:
    int fill_flow_info_new(im::remix::QueryContext* q_ctx,
            im::goldengate::intent::FlowInfo* flow_info);
    int fill_location_request(im::remix::QueryContext *q_ctx,
            im::goldengate::intent::sinan::LocationRequest* location_request);

public:

    // Module 禁止成员变量
};

} // namespace feedas
} // namespace feed

#endif  // APP_ECOM_FEED_FEEDAS_INTENTSERVICE_PROCESS_MODULE_H

/* vim: set ts=4 sw=4 sts=4 tw=100 et: */
