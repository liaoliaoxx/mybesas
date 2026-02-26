#ifndef APP_ECOM_FEED_FEEDAS_FEEDAS_STRATEGY_PRICE_H
#define APP_ECOM_FEED_FEEDAS_FEEDAS_STRATEGY_PRICE_H

#include "remix_pub.h"
#include "feedas_process_data.h"
#include "feedas_adv_data.h"
#include "prepare.h"
#include "strategy_plugin_conf.yacl.h"
#include "strategy_plugin_dict.pb.h"
#include "strategy_plugin_manager.h"
#include "dynamic_ads.pb.h"
#include "promote_quantity_price_ratio_dict.pb.h"
#include "xbox_parallel_request_manager.h"
#include "ocpc_feedback_price_ratio_dict.pb.h"

namespace feed {
namespace feedas {

using im::remix::QueryContext;

typedef adv_list_t::iterator iterator;

DECLARE_PLUGIN_FUNCTION(cut_price)
DECLARE_PLUGIN_FUNCTION(calc_vcg_price)
DECLARE_PLUGIN_FUNCTION(calc_mincpm_price)
DECLARE_PLUGIN_FUNCTION(ocpc_price_adjust)
DECLARE_PLUGIN_FUNCTION(calc_tax)
DECLARE_PLUGIN_FUNCTION(ctr_revise)
DECLARE_PLUGIN_FUNCTION(set_ocpc_to_ocpm_af_price)
DECLARE_PLUGIN_FUNCTION(revise_ocpm_price_by_ctrq)
DECLARE_PLUGIN_FUNCTION(revise_ocpm_price_by_ctrq_with_dict)
DECLARE_PLUGIN_FUNCTION(andersen_selfimg_edit)
DECLARE_PLUGIN_FUNCTION(revise_ocpm_price_by_scvr_with_dict)
DECLARE_PLUGIN_FUNCTION(revise_ocpm_price_common)
DECLARE_PLUGIN_FUNCTION(bes_adjust_price)
DECLARE_PLUGIN_FUNCTION(min_price_adjust)
DECLARE_PLUGIN_FUNCTION(bes_price_upper_lower_limits)
DECLARE_PLUGIN_FUNCTION(promote_quantity_price_ratio_adjust)
DECLARE_PLUGIN_FUNCTION(calc_gsp_bes)
DECLARE_PLUGIN_FUNCTION(calc_gfp_bes)
DECLARE_PLUGIN_FUNCTION(calc_first_price)
DECLARE_PLUGIN_FUNCTION(bes_coldboot_support_new)
DECLARE_PLUGIN_FUNCTION(bes_coldboot_cpmdelta_support)
DECLARE_PLUGIN_FUNCTION(remarket_audience_support_new)
DECLARE_PLUGIN_FUNCTION(bes_unit_support)
DECLARE_PLUGIN_FUNCTION(bes_all_support)
DECLARE_PLUGIN_FUNCTION(bes_cache_diversity)
DECLARE_PLUGIN_FUNCTION(one_click_lift_should_take_effect)
DECLARE_PLUGIN_FUNCTION(one_click_inherit_should_take_effect)
DECLARE_PLUGIN_FUNCTION(bes_extra_support)
DECLARE_PLUGIN_FUNCTION(bes_price_limits)
DECLARE_PLUGIN_FUNCTION(bes_fc_support)
DECLARE_PLUGIN_FUNCTION(appsid_crowd_adcpm_support)
DECLARE_PLUGIN_FUNCTION(async_redis_installed_filter)
DECLARE_PLUGIN_FUNCTION(bes_jinrong_adcpm_limit)
DECLARE_PLUGIN_FUNCTION(bes_profit_promotion)
DECLARE_PLUGIN_FUNCTION(bes_winq_extract)
DECLARE_PLUGIN_FUNCTION(bes_winq_support)
//根据参数获取调价系数
DECLARE_PLUGIN_FUNCTION(bes_mvp_save_money)
DECLARE_PLUGIN_FUNCTION(bes_mvp_cost_money)
// 报价策略
DECLARE_PLUGIN_FUNCTION(bes_adcpm_strategy)
DECLARE_PLUGIN_FUNCTION(bes_adcpm_strategy_all)
DECLARE_PLUGIN_FUNCTION(calc_gsp_vc)
DECLARE_PLUGIN_FUNCTION(bes_compet_vivo_boost)
DECLARE_PLUGIN_FUNCTION(bes_huawei_sug_boost)
DECLARE_PLUGIN_FUNCTION(bes_adcpm_ratio_exit)
DECLARE_PLUGIN_FUNCTION(bes_jinrong_boost_support)
//激励图集
DECLARE_PLUGIN_FUNCTION(bes_check_encourage_pics)
//adcpm divid barrel
DECLARE_PLUGIN_FUNCTION(bes_tu_user_adcpmdividbarrel)
DECLARE_PLUGIN_FUNCTION(bes_media_accelerate_coldboost_plugin)

bool compare_by_boost_cpm_for_sort(advt_data_t* const & left, advt_data_t* const & right);

int verify_price_boundary(advt_data_t* cur_adv);

bool refresh_cpm_compare(advt_data_t* const & left, advt_data_t* const & right);

bool multarget_cpm_compare(advt_data_t* const & left, advt_data_t* const & right);
bool adcpm_compare(advt_data_t* const & left, advt_data_t* const & right);

bool ctrq_roiq_compare(advt_data_t* const & left, advt_data_t* const & right);
int calc_online_profit(advt_data_t* adv_data, int cur_winq, float tac_ratio, float cur_coef);

int get_user_type_refresh_state_position_ratio(QueryContext* q_ctx, const std::string& monitor_name,
        const std::string& second_monitor_name, uint32_t user_type, const std::string& user_value,
        int src_id, const std::string& refresh_state, int position, double& adjust_ratio_by_user_type);

uint32_t calc_multarget_gsp_price(double gsp_score, advt_data_t *cur_adv);

bool multarget_weight_compare(advt_data_t* const & left, advt_data_t* const & right);

std::map<std::string, uint64_t>get_sign_map (std::map<std::string, std::string> fea_key_value, 
        yacl::YaclConfPtr<FeaSignConf> &fea_sign_conf);

std::string refresh_count_qt0(std::string refresh_count);

int andersen_editimg_blacklist(advt_data_t* adv);

int andersen_selfimg_change(QueryContext* q_ctx, advt_data_t* adv, bsl::var::Dict& change_dict);

bool rank_control(
        QueryContext* q_ctx,
        const PluginParams* params,
        advt_data_t* adv, 
        uint32_t src_id, 
        aspreq_data_t& aspreq_data, 
        uint32_t rank);

bool calc_bes_adcpm(advt_data_t* adv_data);
int bes_support_random(uint32_t i);
bool get_bes_support_under_cpm(advt_data_t* adv_data, const std::vector<double>& cpm_thr_list);
bool get_bes_near_under_cpm(advt_data_t* adv_data, const std::vector<double>& cpm_thr_list);

int bes_adx_strategy_control(QueryContext* q_ctx, adv_list_t* advlist);

bool find_parent(advt_data_t* adv, unordered_map<uint64_t, advt_data_t*>& winning_unitid2adv_item, 
        unordered_set<const advt_data_t*>& advs_to_be_deleted);
int reuse_inherited_value_final(const advt_data_t* bound_adv_being_inherited, advt_data_t* inheritor_adv);

} // namespace feedas
} // namespace feed
#endif
