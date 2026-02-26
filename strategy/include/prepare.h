#ifndef APP_ECOM_FEED_FEEDAS_FEEDAS_STRATEGY_PREPARE_H
#define APP_ECOM_FEED_FEEDAS_FEEDAS_STRATEGY_PREPARE_H 

#include "remix_pub.h"
#include "feedas_process_data.h"
#include "feedas_adv_data.h"
#include "strategy_plugin_conf.yacl.h"
#include "strategy_plugin_dict.pb.h"
#include "bes_feedback_ctrq.pb.h"
#include "strategy_plugin_manager.h"

namespace feed {
namespace feedas {
using im::remix::QueryContext;

typedef adv_list_t::iterator iterator;

DECLARE_PLUGIN_FUNCTION(mt_revise_multi_src)
DECLARE_PLUGIN_FUNCTION(set_status_mul_src)
DECLARE_PLUGIN_FUNCTION(pv_dedup)
DECLARE_PLUGIN_FUNCTION(transfer_ratio)
DECLARE_PLUGIN_FUNCTION(set_thr_ratio)
DECLARE_PLUGIN_FUNCTION(set_thr_ratio_cpm_adv)
DECLARE_PLUGIN_FUNCTION(set_tu_userid_q_bucket)
DECLARE_PLUGIN_FUNCTION(andersen_transfer_ctrq)
DECLARE_PLUGIN_FUNCTION(andersen_style_transfer)
DECLARE_PLUGIN_FUNCTION(select_mining_type)
DECLARE_PLUGIN_FUNCTION(set_ocpc_to_ocpm_mul_src)
DECLARE_PLUGIN_FUNCTION(bes_coldboot_adv_quit)
DECLARE_PLUGIN_FUNCTION(bes_adjust_for_sort)
DECLARE_PLUGIN_FUNCTION(select_idea_srcid)
DECLARE_PLUGIN_FUNCTION(kan_ocpcfeedback_reach_adjust_coe)
DECLARE_PLUGIN_FUNCTION(set_ad_candidate_info)
DECLARE_PLUGIN_FUNCTION(set_video_coldboot_support)
DECLARE_PLUGIN_FUNCTION(bes_boost_exit)
DECLARE_PLUGIN_FUNCTION(bes_boost_set_status_new)
DECLARE_PLUGIN_FUNCTION(bes_boost_cpm_support)
DECLARE_PLUGIN_FUNCTION(set_haokan_long_play_floor_control)
DECLARE_PLUGIN_FUNCTION(live_ctrq_with_assistq);
DECLARE_PLUGIN_FUNCTION(feedasq_support_with_historyq);
DECLARE_PLUGIN_FUNCTION(bes_adcpm_set_status);
DECLARE_PLUGIN_FUNCTION(set_bes_rta_adjust_ratio);
DECLARE_PLUGIN_FUNCTION(bes_boost_feedback)
DECLARE_PLUGIN_FUNCTION(mt_comp_set_status)
DECLARE_PLUGIN_FUNCTION(cal_mock_cvrq)
DECLARE_PLUGIN_FUNCTION(effective_interaction_set_status)
DECLARE_PLUGIN_FUNCTION(persuit_comp_set_status)


uint64_t convert_q(double ctrq, double q_t_value);
int adj_search_for_mt_comp(const uint32_t comp_level, const std::string& tu, float* x);
int is_long_tail_flow(QueryContext* q_ctx, const PluginParams* params);
float get_adv_quality_ue_loss(advt_data_t* adv, const PluginParams* params);
float get_adv_quality_ue_loss_by_user_level(advt_data_t* adv, const PluginParams* params, uint32_t person_level);
float get_repeated_entity_eshowed_ue_loss(im::remix::QueryContext* q_ctx, advt_data_t* adv, const PluginParams* params);
void update_bes_boost_bucket(advt_data_t& adv_data, const vector<pair<uint32_t, uint32_t>>& bucket_bid_vec, 
        const vector<pair<uint32_t, uint64_t>>& bucket_cpm_vec);

void update_bes_boost_bucket_new(advt_data_t& adv_data, const uint32_t boost_bit, const uint32_t select_qvalue,
        vector<pair<uint32_t, uint32_t>>& bucket_bid_vec, vector<pair<uint32_t, uint64_t>>& bucket_cpm_vec);
void bes_boost_data_init(advt_data_t& adv_data, const uint32_t boost_bit, const uint32_t boost_exit_status);
bool check_is_hit_comp_dict(advt_data_t& adv_data, int deviceid_pv, uint64_t pv_limit, uint64_t deeproiq_thr, uint64_t roiq_thr, uint32_t obid_thr);
bool check_is_hit_revert_comp_dict(advt_data_t& adv_data, int deviceid_pv, uint64_t pv_limit, uint64_t deeproiq_thr, uint64_t roiq_thr, uint32_t obid_thr);
int besctrq_calibrate(QueryContext* q_ctx, advt_data_t* adv);
}//feedas
}//feed

#endif
