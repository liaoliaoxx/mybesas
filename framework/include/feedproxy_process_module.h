#ifndef APP_ECOM_FEED_FEEDAS_FEEDPROXY_PROCESS_MODULE_H
#define APP_ECOM_FEED_FEEDAS_FEEDPROXY_PROCESS_MODULE_H

#include <boost/bind.hpp>
#include <boost/function.hpp>

#include "remix_pub.h"
#include "pbrpc_base_module.h"
#include "feedproxy_interface.pb.h"
#include "feed_service.pb.h"
#include "feedas_adv_data.h"
#include "feed_ideaid_title_map.pb.h"
#include "feed_intent_title_map.pb.h"
#include "ocpc_api_dict.pb.h"
#include "common_data_struct.h"
#include "kaiwu_process_module.h"
#include "usercenter_process_module.h"
#include "pa_pre_process_module.h"
#include "feed_attention_class_weight_dict.pb.h"
#include "automedia_miningtype_userid_dict.pb.h"
#include "xbox_parallel_request_manager.h"

namespace feed {
namespace feedas {

//OCPC广告实验标记
enum OCPC_PRODUCT_EXP_TAG_TYPE {
    OCPC_PRODUCT_EXP_REVERSE_UNIT       = 21, //反向实验,UNIT提供信息
    OCPC_PRODUCT_EXP_REVERSE_TRADE2     = 22, //TRADE2
    OCPC_PRODUCT_EXP_REVERSE_TRADE1     = 23, //TRADE1
    OCPC_PRODUCT_EXP_REVERSE_DEFAULT    = 24, //默认值
    OCPC_PRODUCT_EXP_REVERSE_ORIBID     = 25, //反向实验,使用原始bid 
    OCPC_PRODUCT_EXP_ZERO_START_UNIT_AT = 31, //零启动实验,暗投圈unit
    OCPC_PRODUCT_EXP_ZERO_START_UNIT_MT = 32, //零启动实验,明投圈unit
    OCPC_PRODUCT_EXP_ZERO_START_USER_AT = 33, //零启动实验,暗投圈user
    OCPC_PRODUCT_EXP_ZERO_START_USER_MT = 34, //零启动实验,明投圈user
};

// pv 标记，同步tianlu的标记字段[liyueyang]
enum pv_tag{
    COLD_BOOT_PV = 1
};

const uint32_t TRUNCATE_TYPE_LEVEL1 = 1;
const uint32_t TRUNCATE_TYPE_LEVEL2 = 2;

const uint32_t KAIWU_GENDER_IS_MALE = 5207;
const uint32_t KAIWU_GENDER_IS_FEMALE = 5208;

const uint32_t SET_GENDER_MALE = 2;
const uint32_t SET_GENDER_FEMALE = 1;

// agepoint_id [0, 67]->[13, 80]
const uint32_t agetpoint_id_min = 0;
const uint32_t agetpoint_id_max = 67;
const uint32_t agetpoint_id_base = 13;

typedef boost::function<IntentInfo*()> IntentInfoFunc;
typedef boost::function<UserIntentionItemInfo*()> UserIntentionItemInfoFunc;

#define SET_ADV_FILTER_NUM(adv_filter_type)\
{\
    if (PROXY_##adv_filter_type < proxy_filter_info.adv_filter_num_size() && \
            match_type < BS_ADV_COUNT) {\
        td.adv_filter_monitor[match_type][adv_filter_type] = proxy_filter_info.adv_filter_num(PROXY_##adv_filter_type);\
    }\
}\


class FeedProxyProcessProcData : public im::remix::ModBaseProcData {
public:
    virtual int initialize(const im::remix::RemixConfUnit* module_conf_unit) {
        CTRACE_LOG("feedproxy process proc data initialize");
        return 0;
    }
}; // class FeedProxyProcessProcData

struct intent_trigger_info_size_t {
    uint32_t query_list_size;
    uint32_t package_list_size;
    uint32_t search_keyword_list_size;
    uint32_t intent_keyword_size;
    uint64_t query_handle_time;
    uint64_t package_handle_time;

    intent_trigger_info_size_t() {
        clear();
    }
    void clear() {
        memset(this, 0, sizeof(intent_trigger_info_size_t));
    }
};

class FeedProxyProcessQueryCtx : public im::remix::PbrpcModQueryContext {
public:
    FeedProxyProcessQueryCtx() : _proxy_cntl(nullptr) {}
    virtual int init_context() {
        CTRACE_LOG("feedproxy process query ctx init context");

        clear();
        return 0;
    }

    virtual int clear() {
        im::remix::PbrpcModQueryContext::clear();
        _proxy_ip.clear();
        _is_proxy_valid = false;
        _proxy_res_adv_num = 0;
        _proxy_begin_timestamp = 0;
        _proxy_end_timestamp = 0;
        _proxy_req_begin_time = 0;
        _proxy_req_end_time = 0;
        _bs_intent_trigger_size_t.clear();
        _querylist_truncate_info_t.clear();
        _package_truncate_info_t.clear();
        if (_proxy_cntl) {
            delete _proxy_cntl;
            _proxy_cntl = nullptr;
        }
        return 0;
    }

    bool is_proxy_valid() const {
        return _is_proxy_valid;
    }
    
    void record_notice_log(im::remix::QueryContext* q_ctx);
    // 添加监控项
    void record_monitor_items(im::remix::QueryContext* qctx);

    // 交互的proxy ip
    std::string _proxy_ip;

    bool _is_proxy_valid;

    //返回广告数
    uint32_t _proxy_res_adv_num;

    //与feedproxy交互的时间戳
    uint64_t _proxy_begin_timestamp;
    uint64_t _proxy_end_timestamp;
    uint64_t _proxy_req_begin_time;
    uint64_t _proxy_req_end_time;

    intent_trigger_info_size_t _bs_intent_trigger_size_t;
    truncate_info_t _querylist_truncate_info_t;
    truncate_info_t _package_truncate_info_t;

    im::rpc::GSTRpcController* _proxy_cntl;
}; // class FeedProxyProcessQueryCtx

class IntentServiceProcessQueryCtx;
class PaPreProcessQueryCtxr;
class PaBdrpProcessQueryCtx;
class FeedProxyProcessModule : public im::remix::PbrpcBaseModule {
public:
    FeedProxyProcessModule(const std::string& identifier): PbrpcBaseModule(identifier) {}

    DECLEAR_MODULE_PROC_DATA(FeedProxyProcessProcData)
    DECLEAR_MODULE_QUERY_CONTEXT(FeedProxyProcessQueryCtx)

    //重写create_rpc_channel以支持实验平台
    virtual im::remix::remix_ret_t create_rpc_channel(
            im::remix::Environment *env,
            im::remix::QueryContext *q_ctx);


    virtual im::remix::remix_ret_t register_conf();
    virtual int expect_run_time();
    virtual im::remix::remix_ret_t register_dict();
    virtual im::remix::remix_ret_t init_monitor_item();
    virtual im::remix::remix_ret_t prepare_request(im::remix::Environment* env, im::remix::QueryContext* q_ctx);
    virtual im::remix::remix_ret_t handle_response(im::remix::Environment* env, im::remix::QueryContext* q_ctx);
    virtual im::remix::remix_ret_t record_debugpf_info(
            im::remix::Environment* env, im::remix::QueryContext* q_ctx);
    virtual bool should_ignore(im::remix::Environment* env, im::remix::QueryContext* ctx);

    virtual im::remix::remix_ret_t send_request(im::remix::QueryContext *q_ctx);

    void add_getui_iad_ex(im::remix::QueryContext* q_ctx);

    int initialize_service(const im::remix::RemixConfUnit* module_conf_unit);
    virtual int enable_transport();

private:
    void tu_ignore_bs_trigger(im::remix::QueryContext* q_ctx);
    void make_feedproxy_request(im::remix::QueryContext* q_ctx, 
            feed::feedproxy::FeedProxyRequest* feedproxy_request);
    im::remix::remix_ret_t make_upin_info_request(im::remix::QueryContext* q_ctx, 
            feed::feedproxy::FeedProxyRequest* feedproxy_request, 
            UpinProcessQueryCtx* upin_ctx, 
            KaiwuProcessQueryCtx* kaiwu_ctx);
    im::remix::remix_ret_t make_freq_control_info_request(im::remix::QueryContext* q_ctx,
            feed::feedproxy::FeedProxyRequest* feedproxy_request,
            UpinProcessQueryCtx* upin_ctx, UserCenterProcessQueryCtx* uc_ctx,
            KaiwuProcessQueryCtx* kaiwu_ctx);
    im::remix::remix_ret_t make_bs_request(im::remix::QueryContext* q_ctx,
            feed::feedproxy::FeedProxyRequest* feedproxy_request,
            UpinProcessQueryCtx* upin_ctx, UserCenterProcessQueryCtx* uc_ctx,
            KaiwuProcessQueryCtx* kaiwu_ctx);
    im::remix::remix_ret_t make_pamixer_request(im::remix::QueryContext* q_ctx, 
            feed::feedproxy::FeedProxyRequest* feedproxy_request, 
            UpinProcessQueryCtx* upin_ctx, 
            KaiwuProcessQueryCtx* kaiwu_ctx);
    im::remix::remix_ret_t make_geed_request(im::remix::QueryContext* q_ctx, 
            feed::feedproxy::FeedProxyRequest* feedproxy_request, 
            UpinProcessQueryCtx* upin_ctx, 
            KaiwuProcessQueryCtx* kaiwu_ctx);
    im::remix::remix_ret_t make_cache_info(im::remix::QueryContext* q_ctx,
            feed::feedproxy::FeedProxyRequest* feedproxy_request);
    im::remix::remix_ret_t make_filter_q_cache_info(im::remix::QueryContext* q_ctx,
            feed::feedproxy::FeedProxyRequest* feedproxy_request);

    void add_intent_info_bs_list_new(im::remix::QueryContext* q_ctx, 
            IntentInfoFunc intent_info_bs_func, 
            const std::vector<IntentInfoAs>& info_list);
    void add_vertical_info(im::remix::QueryContext* q_ctx, IntentInfoFunc intent_info_bs_func);
    void add_user_intention_to_bs_request(const std::vector<UserIntentionItem>& user_intention_list, 
            UserIntentionItemInfoFunc user_intention_item_info_bs_func, 
            std::string type_info);

    int parse_mt_comp_response(im::remix::QueryContext* q_ctx);

    int as_proxy_interactive_directly(im::remix::QueryContext* q_ctx, KaiwuProcessQueryCtx* kaiwu_ctx,
                            IntentServiceProcessQueryCtx* intent_ctx,
                            PaPreProcessQueryCtx* pa_pre_ctx,
                            PaBdrpProcessQueryCtx* pa_bdrp_ctx,
                            bool is_transfer_pics_sign,
                            const std::set<uint32_t>& auto_media_mining_type_set,
                            uint32_t& adv_num_bs_mtq,
                            bool is_realtime_cuid_sequence,
                            uint32_t lookalike_crowds_ids_len_limit,
                            std::unordered_map<uint64_t, idea_bid_t>& rta_bid_map,
                            std::map<std::pair<bsl::string, advt_data_t*>, uint32_t>& antou_freq_control_keys,
                            const std::array<const char*, 4>& device_ids);

    int parse_feedproxy_response(im::remix::QueryContext* q_ctx, 
            feed::feedproxy::FeedProxyResponse* feedproxy_response);

    bool is_one_click_lift(im::remix::QueryContext* q_ctx, advt_data_t* adv);
    
    // 解析闪投程序化创意信息
    int parse_pa_program_idea(const GeneralTransInfo& general_trans_info, advt_data_t *const p_adv);
    int parse_pa_info( im::remix::QueryContext* q_ctx,
            const feed::feedproxy::PaStoreResInfo& pastore_info, advt_data_t *const p_adv);
    int parse_pa_info(im::remix::QueryContext* q_ctx,
            const bes::proxy::AdvData* adv_item, advt_data_t *const p_adv);
    int append_huitu_ic_tpl(im::remix::QueryContext* q_ctx, advt_data_t *p_adv);
    int parse_store_info( const feed::feedproxy::PaStoreResInfo& pastore_info, advt_data_t *const p_adv);
    int parse_store_info(const bes::proxy::AdvData* adv_item, advt_data_t *const p_adv);
    // int parse_pa_mt_requirement(const pa::dsp::interface::MtRequirement& mt_req, PaMtRequirement& adv_mt_req);
    int pa_get_all_merge_title(
        std::string const& content, std::unordered_map<uint64_t, std::string>& all_merge_title_content_map);
    int parse_pa_huitu_index(const feed::HuituIndex& trans_huitu_index, pa_huitu_index_t& adv_huitu_index);
    int parse_pa_huitu(const feed::Huitu& trans_huitu, pa_huitu_t& adv_huitu);
    int parse_pa_image_pkg(const feed::ImagePkg& trans_image_pkg, pa_image_pkg_t& adv_image_pkg);

    void set_feedproxy_ovlexp(im::rpc::GSTRpcController* cntl, im::remix::QueryContext* q_ctx);

    int parse_smart_title_info(advt_data_t* adv);    
    const GlobalMatchTypeParams* get_globalparams_by_match_type(const GlobalSrcIdConf* params, const uint32_t match_type);

    void get_bidword_size_of_multiSources(
        im::remix::QueryContext* q_ctx,
        const conf::SrcConfig* src_config,
        uint32_t& cur_num_of_intent_query_bidword,
        uint32_t& cur_num_of_intent_title_bidword, 
        uint32_t& cur_num_of_bidword_from_goldengate);

    void add_query_profile_to_query_list(
        const std::string& query_profile_str,
        std::vector<IntentInfoAs>& query_list);

    void add_query_profile_to_query_list_and_queryprofile_list(
        const std::string& query_profile_str,
        std::vector<IntentInfoAs>& query_list,
        std::vector<IntentInfoAs>& queryprofile_list);

    void add_query_profile_to_query_list_and_queryprofile_list_with_branchid_process(
        const std::string& query_profile_str,
        std::vector<IntentInfoAs>& query_list,
        std::vector<IntentInfoAs>& queryprofile_list,
        bsl::hashmap<std::string, cs_intent_query_info_t>& idx_process_query_list);


    void merge_intent_bidword_and_goldengate_bidword(
        std::vector<IntentInfoAs>& query_list,
        std::vector<UserIntentRewriteItem>& intent_bidword_list,
        uint32_t num_of_intent_bidword,
        uint32_t num_of_goldengate_bidword);

    void merge_intent_bidword_and_goldengate_bidword_with_branchid_process(
        std::vector<IntentInfoAs>& query_list,
        std::vector<UserIntentRewriteItem>& intent_bidword_list,
        uint32_t num_of_intent_bidword,
        uint32_t num_of_goldengate_bidword,
        bsl::hashmap<std::string, cs_intent_query_info_t>& idx_process_query_list);

    void merge_intent_bidword_of_query_and_title_to_goldengate_bidword_with_branchid_process(
        std::vector<IntentInfoAs>& query_list,
        std::vector<UserIntentRewriteItem>& intent_query_bidword_list,
        std::vector<UserIntentRewriteItem>& intent_title_bidword_list,
        uint32_t num_of_intent_query_bidword,
        uint32_t num_of_intent_title_bidword,
        uint32_t num_of_goldengate_bidword,
        bsl::hashmap<std::string, cs_intent_query_info_t>& idx_process_query_list);

    uint32_t add_bidword_into_query_list(
        std::vector<IntentInfoAs>& query_list,
        std::vector<UserIntentRewriteItem>& intent_bidword_list,
        uint32_t count_of_intent_bidword,
        uint32_t num_of_intent_bidword,
        bsl::hashmap<std::string, cs_intent_query_info_t>& idx_process_query_list);

    void add_one_bidword(
        const char* query,
        int branch,
        int rank,
        bsl::hashmap<std::string, cs_intent_query_info_t>& idx_process_query_list,
        std::vector<IntentInfoAs>& cpm_query_list);

    void cpm_merge_bidword_with_branchid_process(
        std::vector<IntentInfoAs>& query_list,
        std::vector<UserIntentRewriteItem>& intent_query_bidword_list,
        std::vector<UserIntentRewriteItem>& intent_title_bidword_list,
        bsl::hashmap<std::string, cs_intent_query_info_t>& idx_process_query_list,
        std::vector<IntentInfoAs>& cpm_query_list);
    

    std::vector<IntentInfoAs> intent_trigger_select_key(std::vector<IntentInfoAs>& input_key_list,
            const uint32_t src_id, const uint32_t match_type);
    std::vector<IntentInfoAs> keylist_random_select(std::vector<IntentInfoAs>& input_key_list,
            const uint32_t key_select_num, const uint32_t random_type);
    bool merge_lookalike_by_kw_otpa(
            const std::vector<kaiwu::kaiwu4nad::UserProfile>& kw_lookalike_crowds,
            feed::feedproxy::FeedInfo* feed_info);
    bool merge_lookalike_by_kw_otpa_new(
            im::remix::QueryContext* q_ctx,
            const std::vector<kaiwu::kaiwu4nad::UserProfile>& kw_lookalike_crowds,
            feed::feedproxy::FeedInfo* feed_info);

    void merge_jianfang_ad_userid_list(im::remix::QueryContext* q_ctx,
            feed::feedproxy::CommonInfo* jianfang_common_info,
            ThreadData& thread_data);
    void merge_personal_diversity_info(ThreadData& td, 
            feed::feedproxy::CommonInfo& common_info,
            UserCenterProcessQueryCtx& uc_ctx);
    int entity_explore_num(uint32_t eshows, uint32_t explore_base_num,
            uint32_t explore_min_num, uint32_t explore_max_times);
    int get_entity_dedup_time_interval(uint32_t eshows, uint32_t explore_base_num, uint32_t explore_min_num,
            uint32_t explore_max_times, uint64_t max_exit_interval, uint64_t base_exit_interval);
    void parse_user_short_term_entity_to_exit(im::remix::QueryContext* q_ctx, ThreadData& td,
            const std::string& entity, uint64_t entity_sign, uint64_t last_eshow_time, uint32_t eshows);

    void add_kt_feature(im::remix::QueryContext* q_context, feed::feedproxy::PamixerInfo* pamixer_info);
    void add_ad_filter(im::remix::QueryContext* q_context, feed::feedproxy::PamixerInfo* pamixer_info);
    void add_shown_adinfo(im::remix::QueryContext* q_context, feed::feedproxy::PamixerInfo* pamixer_info);
    void set_shown_adinfo(pa::dsp::interface::AdFilter_ShownAdFilter_ShownAd* ad, ShownAdInfo& adinfo);
    void add_kaiwu_features(im::remix::QueryContext* q_context, feed::feedproxy::PamixerInfo* pamixer_info);
    void add_intent_keywords(im::remix::QueryContext* q_context, feed::feedproxy::PamixerInfo* pamixer_info);
    void add_as_intent_keywords(im::remix::QueryContext* q_context, feed::feedproxy::PamixerInfo* pamixer_info);
    void add_search_keyword(im::remix::QueryContext* q_context, feed::feedproxy::PamixerInfo* pamixer_info);
    void add_upin_interest(im::remix::QueryContext* q_context, feed::feedproxy::PamixerInfo* pamixer_info);
    int get_gs_wise_term_list(im::remix::QueryContext *q_ctx, char* session_buf, int buf_len, int need_num);
    int get_gs_wise_session_seq(im::remix::QueryContext *q_ctx, char* session_buf, int buf_len);
    void parse_adv_filter_info(im::remix::QueryContext* q_ctx, uint32_t match_type, feed::feedproxy::AdvFilterInfo adv_filter_info);
    void parse_richq_shitu_info(im::remix::QueryContext* q_ctx, feed::feedproxy::RichqShituInfo richq_shitu_info);
    void normalize_title(const std::string& ori_title, std::string& normalized_title, 
            const uint32_t mt_id);
    void parse_ue_filt_info(ThreadData& td, const feed::feedproxy::ShituInfo& shitu_info);

    // 打包前卡广告
    int pack_qianka_adv(im::remix::QueryContext* q_ctx, feed::feedproxy::FeedProxyResponse* feedproxy_response);    

    bool is_legal_uas_edu(const uint64_t uas_edu);
    uint32_t get_kaiwu_edu_from_uas(const uint64_t uas_edu);
    
    void execute_global_bid_adjustment(im::remix::QueryContext* q_ctx, advt_data_t* adv);
}; // class FeedProxyProcessModule

} // namespace feedas
} // namespace feed

#endif
