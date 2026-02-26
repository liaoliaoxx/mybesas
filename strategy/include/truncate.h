#ifndef APP_ECOM_FEED_FEEDAS_FEEDAS_STRATEGY_TRUNCATE_H
#define APP_ECOM_FEED_FEEDAS_FEEDAS_STRATEGY_TRUNCATE_H

#include "remix_pub.h"
#include "feedas_process_data.h"
#include "feedas_adv_data.h"
#include "strategy_plugin_conf.yacl.h"
#include "strategy_plugin_dict.pb.h"
#include "strategy_plugin_manager.h"

namespace feed {
namespace feedas {

typedef adv_list_t::iterator iterator;
DECLARE_PLUGIN_FUNCTION(show_control)
DECLARE_PLUGIN_FUNCTION(default_show_control)
DECLARE_PLUGIN_FUNCTION(feed_async_truncate)
DECLARE_PLUGIN_FUNCTION(post_set_status)
DECLARE_PLUGIN_FUNCTION(ocpc_plus_postpro)
DECLARE_PLUGIN_FUNCTION(set_rrate_price)
DECLARE_PLUGIN_FUNCTION(cache_and_filter_advs)
DECLARE_PLUGIN_FUNCTION(novel_adv_combine)
DECLARE_PLUGIN_FUNCTION(query_title_sim_revise)

int pack_adv_to_multi_src(
        im::remix::QueryContext *q_ctx,
        adv_list_t* advlist,
        int src_idx);

bool check_show_mt(
        im::remix::QueryContext *q_ctx, 
        int src_id, 
        iterator& iter);

double speed_regularize(double ori_charge_speed);

const int get_src_id_req_index(im::remix::QueryContext *q_ctx, int src_id);

int set_mt_src_info(im::remix::QueryContext *q_ctx,
        const PluginParams* params,
        std::map<uint32_t, uint32_t>& mt_src_into);
bool compare_by_query_title_sim_price(advt_data_t* const & left, advt_data_t* const & right);
} // namespace feedas
} // namespace feed
#endif
