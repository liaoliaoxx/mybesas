#ifndef APP_ECOM_FEED_FEEDAS_STRATEGY_INCLUDE_DATA_PREPARE_H
#define APP_ECOM_FEED_FEEDAS_STRATEGY_INCLUDE_DATA_PREPARE_H 

#include "ums_process_module.h"
#include "remix_pub.h"
#include "feedas_process_data.h"
#include "feedas_adv_data.h"
#include "strategy_plugin_conf.yacl.h"
#include "strategy_plugin_dict.pb.h"
#include "strategy_plugin_manager.h"
#include "xbox_parallel_request_manager.h"
#include <xbuiltin/DictV2.h>
#include "bsq_level_weight_dict.pb.h"
#include "admit.h"

namespace feed {
namespace feedas {

typedef adv_list_t::iterator iterator;

enum OCPC_PRODUCT_EXP_SEEK_TYPE {
    OCPC_PRODUCT_EXP_UNIT = 1, //使用UNIT查询
    OCPC_PRODUCT_EXP_USER = 2, //使用USER查询
    OCPC_PRODUCT_EXP_TRADE2 = 3, //使用二级行业查询
    OCPC_PRODUCT_EXP_TRADE1 = 4, //使用一级行业查询
    OCPC_PRODUCT_EXP_DEFAULT = 5, //默认查询
};

enum ModelID {
    INTENTQ_MODEL = 0x01,
    FEEDCTRQ_MODEL = 0x02,
    FEEDROIQ_MODEL = 0x04,
    FEEDWCONVQ_MODEL = 0x08,
    FEEDSCVRQ_MODEL = 0x10,
    FEEDBES_ROIQ_MODEL = 0x20,
    FEEDROIQ_GENERAL_MODEL = 0x40,
    FEEDROIQ_FORM_MODEL = 0x80,
    FEEDROIQ_ACTIVATE_MODEL = 0x100,
    FEEDROIQ_OCPM_MODEL = 0x200,
    FEEDSTOREROIQ_MODEL = 0x400,
    FEEDROIQ_DEEP_MODEL = 0x800,
    FEEDROIQ_GAME_MODEL = 0x1000,
    FEEDROIQ_DEEP_GENERAL_MODEL = 0x2000,
    VIDEOROIQ_MODEL = 0x4000,
    FEEDROIQ_DNN_FORM_MODEL = 0x8000,
    FEEDROIQ_DNN_ACTIVATE_MODEL = 0x10000,
    FEEDBES_ROIHQ_MODEL = 0x20000,
    FEEDROIQ_DNN_ECOMMERCE_MODEL = 0x40000,
    FEEDROIQ_DNN_PAYTYPE_MODEL = 0x80000,
    BES_DEEPROIQ_MODEL = 0x100000,
    FEED_DISLIKEASNNQ_MODEL = 0x200000,
    UNIFIED_FEEDROIQ_ACTIVATE_MODEL = 0x400000,
    FEED_E2EQ_MODEL = 0x800000,
    UNIFIED_FEEDROIQ_FORM_MODEL = 0x1000000,
    FEEDPAYQ_MODEL = 0x2000000,
    UNIFIED_FEEDROIQ_CREDIT_MODEL = 0x8000000,
    FEEDPAYROIQ_MODEL = 0x10000000,
    BES_PAYDEEPROIQ_MODEL = 0x20000000,
    UNIFIED_FEEDROIQ_ASSIST_MODEL = 0x40000000,
    // LABELMODEL_CONVERT_MODEL = 0x80000000,
    // LABELMODEL_DELAY_MODEL = 0x100000000,
    UNIFIED_FEEDROIQ_LIVEVIDEO_MODEL = 0x200000000,
    BES_ASSISTQ_MODEL = 0x400000000,
    // LTVQ_MODEL = 0x800000000,
    BES_RAWDEEPROIQ_MODEL = 0x2000000000,
    LTVQ_MULTI_CLASS_MODEL = 0x4000000000,
    UNIFIED_FEEDROIQ_LTV_MODEL = 0x8000000000,
    UNIFIED_FEEDROIQ_LIVEVIDEO_DEEP_MODEL = 0x10000000000,
    ESHOW_CONVQ_MODEL = 0x40000000000,
    UNIFIED_FEEDROIQ_DXD_MODEL = 0x80000000000,
    UNIFIED_FEEDROIQ_TURNUP_MODEL = 0x100000000000,
    UNIFIED_FEEDROIQ_STORE_LINK_MODEL = 0x800000000000,
    UNIFIED_FEEDROIQ_NOVEL_MODEL = 0x1000000000000,
    UNIFIED_FEEDROIQ_GRADE_MODEL = 0x2000000000000,
    UNIFIED_FEEDROIQ_LIVEVIDEO_PROD_MODEL = 0x4000000000000,
    BES_REMAINDEEPROIQ_MODEL = 0x8000000000000,
    FEEDPAYROIQ_WX_GAME_MODEL = 0x10000000000000,
    BES_REMAINQ_MODEL = 0x20000000000000,
    BES_WINQ_MODEL = 0x40000000000000,
    BES_REMARKETQ_MODEL = 0x80000000000000,
};

enum MixcmdID {
    FEEDASQ_SUBCMD = 0x01,
    FEEDROIQ_FORM_SUBCMD = 0x02,
};

enum CacheType {
    QCACHE_TYPE = 0x01,
    PREDICTOR_CACHE_TYPE = 0x02,
};

enum DedupType {
    USERID_DEDUP = 0x01,
    PLANID_DEDUP = 0x02,
    UNITID_DEDUP = 0x04,
    SUBJECT_DEDUP = 0x08,
    BRAND_DEDUP = 0x10,
    TITLE_DEDUP = 0x20,
    TRADE2_DEDUP = 0x40,
    MT_BRAND_DEDUP = 0x80,
    ENTITY_DEDUP = 0x100,
    VIDEO_SIGN_DEDUP = 0x200,
    CSID_DEDUP = 0x400,
};

enum BlacklistStatus {
    TRADE2_BL_STATUS = 0x01,
    USER_BL_STATUS = 0x02,
    PLAN_BL_STATUS = 0x04,
    IDEA_BL_STATUS = 0x08,
    WINFO_BL_STATUS = 0x10,
    ENTITY_BL_STATUS = 0x20,
    CHEAT_BL_STATUS = 0x40,
    SUSPECT_PUNISH_STATUS = 0x800,
};

enum RoiFilterStatus {
    IDEA_ROI_FLT_STATUS = 0x01,
    PLAN_ROI_FLT_STATUS = 0x02,
    UNIT_ROI_FLT_STATUS = 0x04,
    USER_ROI_FLT_STATUS = 0x08,
};

enum AdDimension {
    UNITID_DIM = 1,
    PLANID_DIM = 2,
    USERID_DIM = 3,
    IDEAID_DIM = 4,
    TRADEID_DIM = 5,
    TRANS_TYPE_DIM = 6,
    DEEP_TRADEID_DIM = 7,
    BRAND_DIM = 8,
    APP_PKG_DIM = 9,
};

enum AdDimensionInherit {
    INHERIT_DEFAULT_DIM = 1,
    INHERIT_ENTITY_DIM = 2,
    INHERIT_USERID_DIM = 3,
    INHERIT_PLANID_DIM = 4,
};

enum InheritCtrqBlackDimension {
    INHERIT_CTRQ_BLACK_CMATCH_DIM = 1,
    INHERIT_CTRQ_BLACK_APPSID_DIM = 2,
    INHERIT_CTRQ_BLACK_TU_DIM = 3,
};

enum BesDeepCoefAppendDim {
    EFFP_APPSID_DIM = 1,
    DEEP_TU_DIM = 2,
};

enum BesDeepBidMode {
    BES_FULL_SHALLOW = 1,
    BES_FULL_DEEP = 2,
};

enum OcpcDeepCoecDim {
    DEEP_UNIT_DIM = 1,
    DEEP_TRANS_TYPE_DIM = 2,
    DEEP_PLAN_DIM = 3,
    DEEP_USER_DIM = 4,
};

enum ConvqType {
    ROIQ = 1,
    WCONVQ = 2,
    WCONVQ_EXP = 3,
    WCONVQ_EXP_SCOPE = 4,
    WCONVQ_ONLINE = 5,
};

enum AvgConvqSeekType {
    IDEAID_AVGCONVQ_SEEK = 0x01,
    UNITID_AVGCONVQ_SEEK = 0x02,
    PLANID_AVGCONVQ_SEEK = 0x04,
    USERID_AVGCONVQ_SEEK = 0x08,
    TRADEID_AVGCONVQ_SEEK = 0x10,
};

enum OcpcFeedbackDictType {
    SMALLFLOW_DICT = 1,
    FULLFLOW_DICT = 2,
};

enum AdvIdType {
    USERID_TYPE = 1,
    PLANID_TYPE = 2,
    UNITID_TYPE = 3,
    IDEAID_TYPE = 4,
};

enum MinbidRatioType {
    SRCMT_MINBID_RATIO = 0x01,
    OCPC_MINBID_RATIO = 0x08,
    OCPC_ROIQ_OPT_MINBID_RATIO = 0x10,
    NEW_ADV_MINBID_RATIO = 0x40,
};

enum CtrThrRatioType {
    SRCMT_CTR_THR_RATIO = 0x01,
    OCPC_SECOND_LEVEL_CTR_THR_RATIO = 0x08,
    PA_CTR_THR_RATIO = 0x10,
    OCPC_FIRST_LEVEL_CTR_THR_RATIO = 0x20,
    OCPC_ROIQ_OPT_CTR_THR_RATIO = 0x80,
    PROG_CTR_THR_RATIO = 0x100,
    NEW_ADV_CTR_THR_RATIO = 0x400,
};

enum MincpmRatioType {
    SRCMT_MINCPM_RATIO = 0x01,
    OCPC_SECOND_LEVEL_MINCPM_RATIO = 0x08,
    PA_MINCPM_RATIO = 0x10,
    OCPC_FIRST_LEVEL_MINCPM_RATIO = 0x20,
    USERID_CATEGORY_MINCPM_RATIO = 0x40,
    PROG_MINCPM_RATIO = 0x80,
    NEW_ADV_MINCPM_RATIO = 0x200,
};

enum SmartbidKeyType {
    SMARTBID_MTID_KEY = 1,
    SMARTBID_TRADE_KEY = 2,
    SMARTBID_USERID_KEY = 3,
    SMARTBID_USERID_DEFAULT_KEY = 4,
};

enum ocpc_common_tag_type {
    OCPC_HOLIDAY_PROMOTE_QUANTITY = 0x01,
    OCPC_LAB_MODE = 0x02,
    COLD_BOOT_UCF = 0x04,
    COLD_BOOT_UCF_XBOX = 0x08,
};

enum UserPreferenceCtrAdType {
    EXIT_AD_ID_TYPE_IDEA = 1,
    EXIT_AD_ID_TYPE_UNIT = 2,
    EXIT_AD_ID_TYPE_BRAND = 3,
    EXIT_AD_ID_TYPE_USER = 4,
    EXIT_AD_ID_TYPE_PLAN = 5,
    EXIT_AD_ID_TYPE_DISLIKE_TRADE1 = 6,
    EXIT_AD_ID_TYPE_DISLIKE_TRADE2 = 7,
    EXIT_AD_ID_TYPE_DISLIKE_TRADE3 = 8,
};

enum OcpcExploreStatus {
    HIT_WHITELIST = 1,
    SET_BID_AS_MINBID = 2,
};

enum AdcpmType {
    GLOBAL_RATIO = 1,
    ESHOW_NOT_OK_AND_SHOW = 2,
    ESHOW_NOT_OK_BUT_PASS = 3,
    RATIO_SDT_NOT_OK = 4,
    CAL_BY_FUNC = 5,
    MAX_ADCPM = 6,
    CAL_BY_RL = 7,
    BES_REMARKET_ADCPM = 8,
    BES_TU_PRICE_FAST = 9,
};

enum PreconvqUsageType {
    PRECONVQ_USAGE_TYPE_HIS = 1,
    PRECONVQ_USAGE_TYPE_THRD = 2,
};

enum FeedpayqUsageType {
    FEEDPAYQ_USAGE_TYPE_HIS = 1,
    FEEDPAYQ_USAGE_TYPE_BID = 2,
};

enum MtTransKeyType {
    DEFAULT_TRANS_KEY = 0,
    TRANS_KEY_VIDEO_SIGN = 1,
};

const uint32_t Q_FACTOR = 1000000;
const uint64_t LONG_Q_FACTOR = 1000000000000;
const uint32_t MAX_THR = 1000000;
const uint32_t DEFAULT_CTR_Q = 95000;
const uint32_t PC_TIEBA_DEFAULT_CTR_Q = 100;
const float DIFF_MIN = 0.0001;
const uint32_t USER_VECTOR_MAX_LEN = 128;
const uint32_t OCPC_EXCEPTION_ROIQ = 500000;
const char SSP_ACTIONTYPE_DOWNLOAD[] = "download";
const uint32_t DEFAULT_FEEDBACK_LEVEL = 0;
const uint32_t FEEDBACK_UNITID_ALL_BUDGET = 20;
const uint32_t WEEK_DAYS = 7;

const uint32_t SLOT_CACHEDEPTH = 1540;
const uint32_t SLOT_UNITID_CACHEDEPTH = 1541;
const uint32_t SLOT_UNITID_TU_CACHEDEPTH = 1542;
const uint32_t SLOT_TRANSTYPE_CACHEDEPTH = 1543;
const uint32_t SLOT_TRANSTYPE_TU_CACHEDEPTH = 1544;
const uint32_t SLOT_TRANSTYPE_USERID_CACHEDEPTH = 1545;
const uint32_t SLOT_TRANSTYPE_TU_USERID_CACHEDEPTH = 1546;
const float CACHE_AWARE_DIGIT_LOWER_BOUND = -10.0;
const float CACHE_AWARE_DIGIT_UP_BOUND = 10.0;

const uint32_t SLOT_COMPLELVEL = 1900;
const uint32_t SLOT_UNITID_COMPLELVEL = 1901;
const uint32_t SLOT_UNITID_TU_COMPLELVEL = 1902;
const uint32_t SLOT_TRANSTYPE_COMPLELVEL = 1903;
const uint32_t SLOT_TRANSTYPE_TU_COMPLELVEL = 1904;
const uint32_t SLOT_TRANSTYPE_USERID_COMPLELVEL = 1905;
const uint32_t SLOT_TRANSTYPE_TU_USERID_COMPLELVEL = 1906;
const uint32_t SLOT_MININGTYPE_COMPLELVEL = 1907;
const uint32_t SLOT_MININGTYPE_TU_COMPLELVEL = 1908;
const uint32_t SLOT_MININGTYPE_USERID_COMPLELVEL = 1909;
const uint32_t SLOT_MININGTYPE_TU_USERID_COMPLELVEL = 1910;

const uint32_t SLOT_CPM = 79;
const uint32_t SLOT_CPM_TU = 80;
const uint32_t SLOT_CPM_WOSID = 81;
const uint32_t SLOT_CPM_APPSID = 82;
const uint32_t SLOT_CPM_UA = 83;

const uint64_t MOCK_CTRQ_FEASIGN = 0;
const uint64_t MOCK_ROIQ_FEASIGN = 1;
const uint64_t MOCK_BIAS_FEASIGN = 2;

// 推荐理由词表
extern char REC_REASON_DICT[];
extern char REC_REASON_USER_DICT[];
extern char REC_REASON_LP_URL_DICT[];
extern char REC_REASON_THOMPSON_DATA_DICT[];

// one click lift redis
const char ONE_CLICK_LIFT_CACHE_PREFIX[] = "lift";
const char ONE_CLICK_LIFT_COMPATIBLE_APPROVAL_PREFIX[] = "lift_compatible_approval";

uint64_t factorial(uint32_t n);
double get_next_pv_prob(uint32_t refresh_count, uint32_t lambda);
uint32_t get_random_int(uint32_t lower, uint32_t upper);
uint32_t calc_rigq_mincpm(double rigq, uint32_t mincpm_base, 
        uint32_t adjust_interval, double factor_t);

uint32_t calc_mincpm_by_refresh_count(
        double mincpm_base, double factor_a, double factor_t, uint32_t session_refresh_num);

const ImageParams* get_img_params_by_src_id(
        const PluginParams* params,
        int src_id);
bool get_consume_info_v2(advt_data_t * adv,
        double & pass_consume_ratio, /*已经过去的可投放时间段预计消费*/
        double & all_day_consume_ratio, /*全天所有可投放时间段预计消费*/
        double & hour_before_consume_ratio, /*细分桶后当前小时前可投放时间段预计消费*/
        double & now_hour_consume_ratio);/*细分桶后当前小时内预计消费*/

bool is_video_mtid(uint32_t mt_id);
int get_charge_speed_by_model(advt_data_t * adv);
const MatchTypeParams* get_params_by_match_type(const PluginParams* params, uint32_t match_type);
const UserActivityParams* get_params_by_activity_level(
        const PluginParams* params, const std::string& level);
bool cpm_compare(advt_data_t* const & left, advt_data_t* const & right);
bool cvr_compare(advt_data_t* const & left, advt_data_t* const & right);
bool is_same_vector(const vector<double>* vec1,
        const vector<double>* vec2, double thr);
bool is_prog_user(QueryContext* q_ctx, advt_data_t* adv);
int get_adv_user_trade(QueryContext* q_ctx, advt_data_t* adv);
bool hit_cpm_app_version_filter(im::remix::QueryContext* q_ctx, const PluginParams* params, iterator& iter);
bool sim_cpm_compare(advt_data_t* const & left, advt_data_t* const & right);
bool hit_blacklist_mt(im::remix::QueryContext* q_ctx, bsl::string& adv_mts);
bool hit_refresh_state_count_blk(advt_data_t* adv, uint32_t src_id, aspreq_data_t& aspreq_data, uint32_t rank);
bool is_hit_whitelist_in_rank_control(advt_data_t* adv, uint32_t src_id, QueryContext* q_ctx, uint32_t rank);
int get_prog_comb_id(advt_data_t* adv, uint64_t& prog_comb_id);

bool is_hit_position_control_valid_refresh_state_list(const PluginParams* plugin_params, aspreq_data_t& aspreq_data);
bool is_hit_position_control_valid_refresh_num_list(const PluginParams* plugin_params, aspreq_data_t& aspreq_data);
bool is_hit_position_control_valid_position_list(const PluginParams* plugin_params, const PositionParams* params);
bool is_hit_position_control_whitelist(QueryContext* q_ctx, advt_data_t* adv, const PluginParams* plugin_params,
        const PositionParams* params, uint32_t rank, std::string monitor_name);

bool is_hit_pid_cid_blklist(QueryContext* q_ctx);

bool hit_position_control_blk(QueryContext* q_ctx, advt_data_t* adv, const PositionParams* params, uint32_t rank);
bool is_hit_whitelist_in_position_blk_control(QueryContext* q_ctx, advt_data_t* adv, 
        const PositionParams* params, uint32_t rank);

bool adv_risk_floor_control(advt_data_t* adv, int risk_val, uint32_t rank);

int replace_imageq_select_csid(advt_data_t* adv, const std::vector<dynamic_material_info>& material_list);

int process_imageq_common(im::remix::QueryContext* q_ctx, uint64_t gid,
        const PluginParams* params, adv_list_t* advlist, void* extra_params, int run_level);

int video_coldboot_support(QueryContext* q_ctx, adv_list_t* advlist);
int adv_coldboost(QueryContext* q_ctx, adv_list_t* advlist);
int set_request_winq(QueryContext* q_ctx);
uint32_t calib_imageq(const dynamic_material_info & mat, float default_ratio);
uint32_t calc_prog_pictype_weight(uint32_t pic_type);
uint32_t get_prog_pictype_weight_from_conf(uint32_t pic_type, QueryContext* q_ctx);
int copy_prog_adv_material(advt_data_t* adv, const dynamic_material_info & mat, im::remix::QueryContext* q_ctx);

int calc_q_key_and_priority(advt_data_t* adv, const dynamic_material_info & mat,
    bsl::string& key, uint32_t& priority, int xbox_version);
int calc_q_quality_key_and_priority(advt_data_t* adv, const dynamic_material_info & mat,
    bsl::string& key, uint32_t& priority, int xbox_version);

extern int convert_miniprogram_format(
        im::remix::QueryContext *q_ctx,
        bsl::var::IVar& newstyle_ivar,
        advt_data_t& adv_data,
        adrest_newstyle_info_t& newstyle_item,
        bsl::ResourcePool* p_resource_pool);

int mtq_recself_pk_process(advt_data_t* adv,
        std::vector<dynamic_material_info>& self_material_list,
        std::vector<dynamic_material_info>& recommend_material_list,
        const PluginParams* params);

int mtq_rec_pk_process(advt_data_t* adv,
        std::vector<dynamic_material_info>& recommend_material_list,
        const PluginParams* params);

bool is_need_imageq(advt_data_t* adv);
bool is_need_imageq_quality(advt_data_t* adv);
int merge_imageq_quality(advt_data_t* adv,
        dynamic_material_info & mat, const PluginParams* params);
bool first_stage_cond(advt_data_t* adv);
// 获取拼接pid的xbox key
int get_feed_mt_trans_key_with_pid(const PluginParams* params, const advt_data_t* adv,
                                   bsl::string& key);
int set_user_adjust_ratio(QueryContext* q_ctx, const PluginParams* params, iterator& iter);
int set_transfer_video_adjust_ratio(QueryContext* q_ctx, const PluginParams* params, iterator& iter);
int set_video_insight_adjust_ratio(QueryContext* q_ctx, iterator& iter);

int get_adcpm_feas(im::remix::QueryContext* q_ctx, advt_data_t* adv_data, std::map<std::string, std::string>& fea_key_value, std::vector<std::string>& adcpm_fea_vec);
uint64_t get_sign(const char *val, int slot);
std::map<int, uint64_t> get_sign_map(std::map<std::string, std::string>& fea_key_value, yacl::YaclConfPtr<AdcpmFeaSignConf>& fea_sign_conf);

int last_clk_adv_remove_adv_by_condition(im::remix::QueryContext* q_ctx, adv_list_t* _adv_list, const std::vector<double>* last_vec);
int filter_last_clk_adv_candidate(im::remix::QueryContext* q_ctx, adv_list_t* _adv_list, const std::vector<double>* last_title_vec, const std::vector<double>* last_video_vec);
int prepare_adv_title_vec_map(adv_list_t* advlist, im::remix::QueryContext* q_ctx, uint64_t& content_title_sign, uint64_t& video_title_sign);
int get_mtq_key(advt_data_t* adv, dynamic_material_info& mat, bsl::string& key);

// 推荐理由前置
int prepose_dynamic_rec_reason(QueryContext *q_ctx, advt_data_t& adv_data);
bool is_need_rec_reason(
        QueryContext *q_ctx,
        const std::string& conditions,
        advt_data_t& adv_data,
        std::set<uint64_t>& freq_control_set,
        const std::string& reason);
bool analyzing_condition(QueryContext *q_ctx, const std::string& conditions, advt_data_t& adv_data);
uint32_t recreason_thompson_opt(
        advt_data_t& adv_data,
        std::vector<thompson_opt_info_t>& thompson_opt_info_list,
        int confi_eshow,
        int confi_click,
        double epsilon,
        int material_info_size);
std::string select_recreason_thompson_opt_stra(
        advt_data_t& adv_data,
        std::vector<std::string>& candidate_recreason_list,
        std::vector<thompson_opt_info_t>& recreason_thompson_opt_info_list);

int set_video_quality_score_ratio(
        QueryContext* q_ctx,
        const PluginParams* params,
        iterator& iter,
        bsl::ResourcePool* p_pool = NULL);

int modify_videoid_from_bs(
        QueryContext* q_ctx,
        const PluginParams* params,
        iterator& iter);
int modify_videourl_from_bs(
        QueryContext* q_ctx,
        const PluginParams* params,
        iterator& iter);
int modify_duration_from_bs(
        QueryContext* q_ctx,
        const PluginParams* params,
        iterator& iter); 
int seek_video_content_tag(
        QueryContext* q_ctx,
        const PluginParams* params,
        iterator& iter);
int deserialize_json_if_bs_miss(
        QueryContext* q_ctx,
        const PluginParams* params,
        iterator& iter,
        bsl::ResourcePool* p_pool = NULL); 
int reset_autobid(
        QueryContext* q_ctx, 
        adv_list_t* advlist);
int set_enable_autobid(
        QueryContext* q_ctx,
        const PluginParams* params,
        adv_list_t* advlist);
int retreat_trade_adcpm_support(
        QueryContext* q_ctx,
        const PluginParams* params,
        adv_list_t* advlist);
int set_adjust_adcpm_ratio_beforehead(
        QueryContext* q_ctx,
        const PluginParams* params,
        adv_list_t* advlist);
int set_trace_adcpm_ratio(
        QueryContext* q_ctx,
        const PluginParams* params,
        adv_list_t* advlist);
int send_autobid_redis_mget(
        QueryContext* q_ctx,
        const PluginParams* params,
        adv_list_t* advlist);
int recv_autobid_and_process(
        QueryContext* q_ctx,
        const PluginParams* params,
        adv_list_t* advlist);
bool recv_autobid_redis(ThreadData& td);
bool need_update_autobid(
        advt_data_t* adv,
        uint64_t now_time,
        uint32_t &auto_bid,
        uint64_t last_change_time);
bool get_ad_allocated_ratio(advt_data_t* adv, double &ad_allocated_ratio);
bool get_personalized_ratio(advt_data_t* adv, float &personalized_ratio, uint32_t src_id);
bool need_autobid_explore(advt_data_t* adv);
int seek_game_category(iterator& iter);
int set_baseinfo(QueryContext* q_ctx, iterator& iter);
int set_buy_sell(QueryContext* q_ctx, iterator& iter);
int set_user_info(QueryContext* q_ctx, iterator& iter);
int set_iap_info(QueryContext* q_ctx, iterator& iter);
int prepare_buy_sell(QueryContext* q_ctx);
int seek_ad_app_pair(QueryContext* q_ctx, iterator& iter);
int check_clk_freq_status(QueryContext* q_ctx, iterator& iter);
int set_newtrade_userid_profile(QueryContext* q_ctx, const PluginParams* params, iterator& iter);

// one click lift
void send_one_click_lift_redis(
        QueryContext* q_ctx,
        const PluginParams* params,
        adv_list_t* advlist);
int recv_one_click_lift_and_process(
        QueryContext* q_ctx,
        adv_list_t* advlist);
bool recv_one_click_lift_redis(QueryContext* q_ctx);
bool get_one_click_lift_reference_ratio(QueryContext* q_ctx, advt_data_t* adv, bool use_entity_id_new, float& gap);
bool get_one_click_lift_personalized_ratio(
    QueryContext* q_ctx, advt_data_t* adv, float &personalized_ratio);

void read_agic_product_title(
        QueryContext* q_ctx,
        const PluginParams* params,
        adv_list_t* advlist);

// 根据userid判断是否查询开屏裁剪适配xbox
int set_bes_open_screen_flag_by_user(QueryContext* q_ctx, iterator& iter);

int set_bes_open_screen_size_adapt_status(QueryContext* q_ctx, iterator& iter, bsl::ResourcePool* p_pool = NULL);
int set_bes_adv_url_apk_videoid_from_json(QueryContext* q_ctx, iterator& iter);

int select_adv_with_max_Q(const vector<uint64_t>& candidate_unit_ids, const unordered_map<uint64_t, advt_data_t*>& unit_id2adv_item, advt_data_t*& adv_with_max_Q);
int reuse_inherited_Qs(const advt_data_t* bound_adv_being_inherited, advt_data_t* inheritor_adv);

int bes_compet_boost_shuaci_func(QueryContext* q_ctx, const PluginParams* params);
int set_bes_antou_adjust_ratio(QueryContext* q_ctx, const PluginParams* params, iterator& iter);

int add_video_notice_log_asq(QueryContext* q_ctx);

DECLARE_PLUGIN_FUNCTION(set_status)
DECLARE_PLUGIN_FUNCTION(bind_adv_and_inherit_Q)
DECLARE_PLUGIN_FUNCTION(set_video_tag)
DECLARE_PLUGIN_FUNCTION(ocpx_process_post_predictor)
DECLARE_PLUGIN_FUNCTION(send_rtaserver_async)
DECLARE_PLUGIN_FUNCTION(interact_with_predictor)
DECLARE_PLUGIN_FUNCTION(send_predictor_async) //send鍜宺ecv閰嶅悎浣跨敤
DECLARE_PLUGIN_FUNCTION(process_xbox_before_predictor)
DECLARE_PLUGIN_FUNCTION(interact_with_xbox)
DECLARE_PLUGIN_FUNCTION(interact_with_xbox_on_exciting)
DECLARE_PLUGIN_FUNCTION(set_video_mt_data);
DECLARE_PLUGIN_FUNCTION(early_trans_miniprogram_format)
DECLARE_PLUGIN_FUNCTION(process_video_mt_new_with_xbox);
DECLARE_PLUGIN_FUNCTION(process_ad_clk_seq);
DECLARE_PLUGIN_FUNCTION(process_newstyle_before_predictor);
DECLARE_PLUGIN_FUNCTION(process_imageq);
DECLARE_PLUGIN_FUNCTION(process_imageq_before_predictor);
DECLARE_PLUGIN_FUNCTION(process_image_fea_with_xbox);
DECLARE_PLUGIN_FUNCTION(process_image_fea_before_predict);
DECLARE_PLUGIN_FUNCTION(set_bes_adv_support_status);

DECLARE_PLUGIN_FUNCTION(send_customercenter_async);
DECLARE_PLUGIN_FUNCTION(send_antiService_async);
DECLARE_PLUGIN_FUNCTION(recv_antiService_async);
DECLARE_PLUGIN_FUNCTION(adjust_send_customercenter_async_order)
DECLARE_PLUGIN_FUNCTION(recv_customercenter_async);

DECLARE_PLUGIN_FUNCTION(send_smallapp_judge_async);
DECLARE_PLUGIN_FUNCTION(recv_smallapp_judge_async);
DECLARE_PLUGIN_FUNCTION(process_last_refresh2now);
DECLARE_PLUGIN_FUNCTION(process_session_start2now);
DECLARE_PLUGIN_FUNCTION(set_user_trade_new);
DECLARE_PLUGIN_FUNCTION(recv_predictor_async_new);

DECLARE_SET_STATUS_FUNCTION(set_local_ctrq)
DECLARE_SET_STATUS_FUNCTION(set_ctrq)
DECLARE_SET_STATUS_FUNCTION(set_local_clkq)
DECLARE_SET_STATUS_FUNCTION(set_local_clkq_version2)
DECLARE_SET_STATUS_FUNCTION(set_roi_status)
DECLARE_SET_STATUS_FUNCTION(set_bid_ratio)
DECLARE_SET_STATUS_FUNCTION(set_blacklist_status)
DECLARE_SET_STATUS_FUNCTION(set_pv_win_ratio)
DECLARE_SET_STATUS_FUNCTION(set_budget_info)
DECLARE_SET_STATUS_FUNCTION(set_multi_ratio)
DECLARE_SET_STATUS_FUNCTION(set_bes_multi_ratio)
DECLARE_SET_STATUS_FUNCTION(set_minbid)
DECLARE_SET_STATUS_FUNCTION(set_avg_roiq)
DECLARE_SET_STATUS_FUNCTION(set_roiq_thrd)
DECLARE_SET_STATUS_FUNCTION(set_convq_unable)
DECLARE_SET_STATUS_FUNCTION(set_avg_convq)
DECLARE_SET_STATUS_FUNCTION(set_ocpc_trans)
DECLARE_SET_STATUS_FUNCTION(set_oc_info)
DECLARE_SET_STATUS_FUNCTION(set_entity_info)
DECLARE_SET_STATUS_FUNCTION(set_ocpc_to_ocpm)
DECLARE_SET_STATUS_FUNCTION(set_cpm_unitid_type)
DECLARE_SET_STATUS_FUNCTION(set_andersen_style_transfer)
DECLARE_SET_STATUS_FUNCTION(set_userid_category)
DECLARE_SET_STATUS_FUNCTION(set_idea_cpm_discount)
DECLARE_SET_STATUS_FUNCTION(set_scvr)
DECLARE_SET_STATUS_FUNCTION(calc_e2e_cvrq)
DECLARE_SET_STATUS_FUNCTION(calc_feedroiq_labelmodel_roiq)
DECLARE_SET_STATUS_FUNCTION(set_ocpc_explore_whitelist)

DECLARE_SET_ADV_STATUS_FUNCTION(set_ctrq_correc_ratio)
DECLARE_SET_ADV_STATUS_FUNCTION(set_cookie_brand_ctrq_ratio)
DECLARE_SET_PV_STATUS_FUNCTION(set_src_id_priority)

DECLARE_SET_STATUS_FUNCTION(set_predictor_mt_id)
DECLARE_SET_STATUS_FUNCTION(set_scvrq_status)
DECLARE_SET_STATUS_FUNCTION(set_e2eq_status)
DECLARE_SET_STATUS_FUNCTION(set_unified_feedroiq_credit_status)
DECLARE_SET_STATUS_FUNCTION(set_unified_feedroiq_livevideo_status)
DECLARE_SET_STATUS_FUNCTION(set_unified_feedroiq_livevideo_deep_status)
DECLARE_SET_STATUS_FUNCTION(set_unified_feedroiq_livevideo_prod_status)
DECLARE_SET_STATUS_FUNCTION(set_unified_feedroiq_assist_status)
DECLARE_SET_STATUS_FUNCTION(set_unified_feedroiq_grade_status)
DECLARE_SET_STATUS_FUNCTION(set_unified_feedroiq_ltv_status)
DECLARE_SET_STATUS_FUNCTION(set_unified_feedroiq_novel_status)
DECLARE_SET_STATUS_FUNCTION(set_unified_feedroiq_status)
DECLARE_SET_STATUS_FUNCTION(set_feeddislikeasnnq_status)
DECLARE_SET_STATUS_FUNCTION(set_feedroiq_ocpm_status)
DECLARE_SET_STATUS_FUNCTION(set_bes_assistq_status)
DECLARE_SET_STATUS_FUNCTION(set_bes_tu_title_status)
DECLARE_SET_STATUS_FUNCTION(set_ocpc_manual_bidratio)
DECLARE_SET_STATUS_FUNCTION(set_ocpc_level_bid_ratio)
DECLARE_SET_STATUS_FUNCTION(set_ctrq_src_id_adjust)
DECLARE_SET_STATUS_FUNCTION(set_feedpayroiq_status)
DECLARE_SET_STATUS_FUNCTION(set_feedpayroiq_wx_game_status)
DECLARE_SET_STATUS_FUNCTION(set_unified_feedroiq_turnup_status)
DECLARE_PLUGIN_FUNCTION(bes_mt_transform_prepare);
DECLARE_PLUGIN_FUNCTION(bagging_asq_with_bsq);
DECLARE_PLUGIN_FUNCTION(set_q_info_from_cache);
DECLARE_PLUGIN_FUNCTION(set_adcpm_for_adx);
DECLARE_PLUGIN_FUNCTION(set_adcpm_for_adx_by_rl);
DECLARE_PLUGIN_FUNCTION(author_ad_integrate_filter);
DECLARE_PLUGIN_FUNCTION(process_assistq_dict_qvalue);
DECLARE_PLUGIN_FUNCTION(new_process_assistq_dict_qvalue);
DECLARE_PLUGIN_FUNCTION(process_assistq_before_predictor);
DECLARE_PLUGIN_FUNCTION(bagging_q_with_assistq);
DECLARE_PLUGIN_FUNCTION(adv_q_cache);
DECLARE_PLUGIN_FUNCTION(set_haokan_protected_user_tag);
DECLARE_PLUGIN_FUNCTION(replace_q_from_qcache);
DECLARE_PLUGIN_FUNCTION(process_rotation_mt);

DECLARE_SET_STATUS_FUNCTION(set_eshow_convq_status);
DECLARE_SET_STATUS_FUNCTION(set_unified_feedroiq_store_link_status)
DECLARE_PLUGIN_FUNCTION(recv_rtaserver_async);
}//feedas
}//feed

#endif
