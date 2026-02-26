#ifndef APP_ECOM_FEED_FEEDAS_FEEDAS_STRATEGY_CALC_SCORE_H
#define APP_ECOM_FEED_FEEDAS_FEEDAS_STRATEGY_CALC_SCORE_H

#include "remix_pub.h"
#include "feedas_process_data.h"
#include "feedas_adv_data.h"
#include "strategy_plugin_conf.yacl.h"
#include "strategy_plugin_dict.pb.h"
#include "strategy_plugin_manager.h"

namespace feed {
namespace feedas {

typedef adv_list_t::iterator iterator;

DECLARE_PLUGIN_FUNCTION(calc_eplay_score)
DECLARE_PLUGIN_FUNCTION(calc_eshow_score)
DECLARE_PLUGIN_FUNCTION(bes_calc_multarget_score)
DECLARE_PLUGIN_FUNCTION(bind_adv_and_inherit)
DECLARE_PLUGIN_FUNCTION(bind_adv_and_inherit_only_q)
DECLARE_PLUGIN_FUNCTION(mt_comp_exit)

int bes_calc_adv_score(advt_data_t*, QueryContext*, const PluginParams* params);
int calc_assistq_cpm(advt_data_t*, QueryContext*, const PluginParams* params);
int calc_recallq_cpm(advt_data_t*, QueryContext*, const PluginParams* params);
int calc_deeproiq_cpm(advt_data_t*, QueryContext*, const PluginParams* params);
int calc_eplayq_cpm(advt_data_t*, QueryContext*, const PluginParams* params);
int bes_scene_unify_ratio(advt_data_t*, QueryContext*);
int suppress_multarget_score(advt_data_t*, QueryContext*);
int bes_multarget_pricesort_score(advt_data_t* cur_adv);
void bes_unify_rank_init(advt_data_t* cur_adv, const uint32_t unify_rank_bit);

int mt_comp_acb_control(advt_data_t *, QueryContext*, const PluginParams* params, uint32_t acb_thr);

// one click inherit
bool set_inherit_ctrq_black_status(QueryContext* q_ctx);
bool is_plan_consume_exceeds_thr(advt_data_t* adv);
void select_adv_with_max_sort_score(advt_data_t* adv, const unordered_map<uint64_t, advt_data_t*>& unit_id2adv_item, 
    advt_data_t*& adv_with_max_sort_score);
void select_adv_with_max_sort_score_coe(advt_data_t* adv, const unordered_map<uint64_t, advt_data_t*>& unit_id2adv_item, 
    advt_data_t*& adv_with_max_sort_score);
int reuse_inherited_value(const advt_data_t* bound_adv_being_inherited, advt_data_t* inheritor_adv);
int reuse_inherited_q(const advt_data_t* parent_adv, advt_data_t* child_adv);
int bind_adv_and_inherit_base(QueryContext* q_ctx, uint64_t gid, const PluginParams* params, 
    adv_list_t* advlist, void* extra_params, int run_level);
void candidate_unit_ids_filter(advt_data_t* adv, const unordered_map<uint64_t, advt_data_t*>& unit_id2adv_item);

} // namespace feedas
} // namespace feed
#endif
