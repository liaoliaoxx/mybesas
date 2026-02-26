#ifndef APP_ECOM_FEED_FEEDAS_FEEDAS_STRATEGY_ADMIT_H
#define APP_ECOM_FEED_FEEDAS_FEEDAS_STRATEGY_ADMIT_H 

#include "remix_pub.h"
#include "feedas_process_data.h"
#include "feedas_adv_data.h"
#include "strategy_plugin_conf.yacl.h"
#include "strategy_plugin_dict.pb.h"
#include "strategy_plugin_manager.h"

//这个阶段主要存放一些过滤插件，并且这些过滤插件不依赖后面的逻辑，可以直接对广告进行过滤，如果依赖观星等数据
//请把过滤插件放到filter阶段
//请仔细阅读admit.cpp中的过滤插件规范
namespace feed {
namespace feedas {
using im::remix::QueryContext;

typedef adv_list_t::iterator iterator;
int set_blacklist_status(QueryContext* q_ctx, iterator& iter);
int set_roi_status(QueryContext* q_ctx, const PluginParams* params, iterator& iter);
int set_channel_trade_blacklist_state(QueryContext* q_ctx, const PluginParams* params, iterator& iter);
int set_entity_info(QueryContext* q_ctx, const PluginParams* params, iterator& iter);

DECLARE_PLUGIN_FUNCTION(blacklist_status_admit)
DECLARE_PLUGIN_FUNCTION(trade2_block_admit)
DECLARE_PLUGIN_FUNCTION(antou_entity_userid_filter_admit)
DECLARE_PLUGIN_FUNCTION(roi_status_admit)
DECLARE_PLUGIN_FUNCTION(vc_adv_user_click_control_admit)
DECLARE_PLUGIN_FUNCTION(flow_adv_whitelist_admit)
DECLARE_PLUGIN_FUNCTION(user_eshow_control_admit)

}//feedas
}//feed

#endif
