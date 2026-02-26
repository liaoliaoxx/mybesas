#ifndef APP_ECOM_FEED_FEEDAS_FEEDAS_STRATEGY_DEDUP_H
#define APP_ECOM_FEED_FEEDAS_FEEDAS_STRATEGY_DEDUP_H

#include "remix_pub.h"
#include "feedas_process_data.h"
#include "feedas_adv_data.h"
#include "strategy_plugin_conf.yacl.h"
#include "strategy_plugin_dict.pb.h"
#include "strategy_plugin_manager.h"

namespace feed {
namespace feedas {

typedef adv_list_t::iterator iterator;

int is_hit_trade_dedup(advt_data_t * adv,
        double ctr_thr,
        std::vector<std::string> trade2_vector,
        std::set<uint32_t> trade2_dedup_set);

int is_hit_trade_datu_dedup(advt_data_t * adv,
        std::set<uint32_t> datu_trade2_dedup_set,
        std::vector<std::string> trade2_vector,
        std::vector<std::string> mt_id_vector);

int set_dedup_whitelist_status(advt_data_t* adv, int src_id);

DECLARE_PLUGIN_FUNCTION(cpm_transfer)
DECLARE_PLUGIN_FUNCTION(inheritance_dedup)
DECLARE_PLUGIN_FUNCTION(cal_multarget_weight_price)
DECLARE_PLUGIN_FUNCTION(dedup_video_split_and_truncate)
DECLARE_PLUGIN_FUNCTION(dedup_proc)
DECLARE_PLUGIN_FUNCTION(mt_dedup)
DECLARE_PLUGIN_FUNCTION(live_ads_dedup)
DECLARE_PLUGIN_FUNCTION(dedup_proc_quality)
DECLARE_PLUGIN_FUNCTION(dna_next_pv_cpm_revise)
DECLARE_PLUGIN_FUNCTION(program_adv_dedup);
DECLARE_PLUGIN_FUNCTION(apk_name_dedup_filter);
} // namespace feedas
} // namespace feed
#endif
