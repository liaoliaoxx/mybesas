#ifndef APP_ECOM_FEED_FEEDAS_FEEDAS_STRATEGY_FILTER_H
#define APP_ECOM_FEED_FEEDAS_FEEDAS_STRATEGY_FILTER_H

#include <cstdlib>
#include <ctime>
#include "remix_pub.h"
#include "feedas_process_data.h"
#include "feedas_adv_data.h"
#include "strategy_plugin_conf.yacl.h"
#include "strategy_plugin_dict.pb.h"
#include "strategy_plugin_manager.h"

namespace feed {
namespace feedas {

typedef adv_list_t::iterator iterator;

int is_filter_new_user_add(
        advt_data_t * adv,
        double new_user_advq_thr,
        double new_user_ctr_thr,
        double new_user_clkq_thr);

enum NEW_USER_ESHOW_TYPE {
    TOTAL_DAY_TYPE = 1,
    TOTAL_ACTIVE_TYPE = 2,
    RECENT_ACTIVE_TYPE = 3
};

enum NEW_USER_STRATEGY_TYPE {
    CTRQ_FLT = 1,
    CPM = 2,
    RANDOM = 3
};

bool find_category_in_whitelist(const string& category, vector<string>& category_vec);

int boost_adv_resort(adv_list_t* advlist);

int dynamic_position_thr_by_refresh_state (im::remix::QueryContext* q_ctx,
    const PositionParams* params);

bool is_stop_promotion_with_pos_show_ratio_thr (im::remix::QueryContext* q_ctx, const PluginParams* plugin_params,
    const PositionParams* params, advt_data_t* adv, std::string monitor_name);

int dynamic_pos_control_by_special_refresh_state_and_refresh_num (
        im::remix::QueryContext* q_ctx, const PluginParams* plugin_params, const PositionParams* params);

int process_position_entry_control(im::remix::QueryContext* q_ctx, const PluginParams* params,
        std::set<uint32_t>& position_promotion_not_allowed_set);

bool pro_pos_condition(im::remix::QueryContext* q_ctx, const PluginParams* plugin_params,
        const PositionParams* params, iterator& iter, 
        uint32_t rank, std::string monitor_name);

int get_user_city_level(im::remix::QueryContext* q_ctx);

bool process_position_control_by_positionq(im::remix::QueryContext* q_ctx, const PluginParams* plugin_params,
        const PositionParams* params, iterator& iter, 
        uint32_t rank, const std::string& monitor_name);

int dynamic_pos_control_by_feed_async_ad (im::remix::QueryContext* q_ctx,
        const PositionParams* params);

int process_position_monitor_print(im::remix::QueryContext* q_ctx, const PluginParams* params,
        adv_list_t* advlist);

int general_special_refresh_state_position_entry_control(im::remix::QueryContext* q_ctx, const PluginParams* params,
        const std::string& sp_refresh_bottom_not_allow_position_list,
        const std::string& sp_refresh_state_list, int min_interval_floor, std::string& monitor_name, 
        std::string& second_monitor_name, std::set<uint32_t>& position_promotion_not_allowed_set);

int filter_cache_write(im::remix::QueryContext* q_ctx, advt_data_t* adv, QCacheItem& q_cache_item);

DECLARE_PLUGIN_FUNCTION(blacklist_status_filter)
DECLARE_PLUGIN_FUNCTION(set_ocpc_minobid)
DECLARE_PLUGIN_FUNCTION(write_advs_2_redis)
DECLARE_PLUGIN_FUNCTION(thr_filter)
DECLARE_PLUGIN_FUNCTION(thr_filter_new)
DECLARE_PLUGIN_FUNCTION(as_sort_advlist_cal)
DECLARE_PLUGIN_FUNCTION(roi_status_filter)
DECLARE_PLUGIN_FUNCTION(roiq_thrd_filter)  
DECLARE_PLUGIN_FUNCTION(process_3pic_1pic)
DECLARE_PLUGIN_FUNCTION(process_3pic_big_pic)
DECLARE_PLUGIN_FUNCTION(pic_transfer_filter)
DECLARE_PLUGIN_FUNCTION(mt_filter)
DECLARE_PLUGIN_FUNCTION(user_tag_deviceid_blacklist_filter)
DECLARE_PLUGIN_FUNCTION(active_blacklist_filter)
DECLARE_PLUGIN_FUNCTION(wechat_filter)
DECLARE_PLUGIN_FUNCTION(bes_newstyle_mt_filter)
DECLARE_PLUGIN_FUNCTION(newstyle_mt_filter)
DECLARE_PLUGIN_FUNCTION(channel_trade_filter)
DECLARE_PLUGIN_FUNCTION(bid_type_filter)
DECLARE_PLUGIN_FUNCTION(app_version_filter)
DECLARE_PLUGIN_FUNCTION(video_ad_sim_filter)
DECLARE_PLUGIN_FUNCTION(bes_process_3pic_1pic)
DECLARE_PLUGIN_FUNCTION(process_cache_redis);
DECLARE_PLUGIN_FUNCTION(bes_mt_transform_filter);
DECLARE_PLUGIN_FUNCTION(openscreen_mt_transform_filter);
DECLARE_PLUGIN_FUNCTION(nl_cvr_filter);
DECLARE_PLUGIN_FUNCTION(nl_cvr_ratio_filter);
DECLARE_PLUGIN_FUNCTION(bes_feeddnnbesq_request_status_filter);
DECLARE_PLUGIN_FUNCTION(ctr_and_cpm_filter)
DECLARE_PLUGIN_FUNCTION(process_position)
DECLARE_PLUGIN_FUNCTION(process_position_lite)
DECLARE_PLUGIN_FUNCTION(new_user_add_filter)
DECLARE_PLUGIN_FUNCTION(feedbes_ocpc_dl_filter)
DECLARE_PLUGIN_FUNCTION(closeq_filter)
DECLARE_PLUGIN_FUNCTION(eplayq_filter)
DECLARE_PLUGIN_FUNCTION(intentkeyword_roi_filter)
DECLARE_PLUGIN_FUNCTION(para_adv_relevant_filter)
DECLARE_PLUGIN_FUNCTION(control_cpa_filter)
DECLARE_PLUGIN_FUNCTION(refresh_state_count_filter)
DECLARE_PLUGIN_FUNCTION(trade2_block_filter)
DECLARE_PLUGIN_FUNCTION(unit_roi_filter)
DECLARE_PLUGIN_FUNCTION(user_roi_filter)
DECLARE_PLUGIN_FUNCTION(mul_roi_filter)
DECLARE_PLUGIN_FUNCTION(deeproiq_filter)
DECLARE_PLUGIN_FUNCTION(zero_deeproiq_filter)
DECLARE_PLUGIN_FUNCTION(remain_deeproiq_filter)
DECLARE_PLUGIN_FUNCTION(bes_antiq_filter)
DECLARE_PLUGIN_FUNCTION(bes_vvq_filter)
DECLARE_PLUGIN_FUNCTION(unit_ctr_filter)
DECLARE_PLUGIN_FUNCTION(cvr_filter);
DECLARE_PLUGIN_FUNCTION(user_ctr_filter)
DECLARE_PLUGIN_FUNCTION(nl_cache_redis);
DECLARE_PLUGIN_FUNCTION(bes_device_filter);
DECLARE_PLUGIN_FUNCTION(iqiyi_deeplink_filter);
DECLARE_PLUGIN_FUNCTION(new_adv_eshow_filter)
DECLARE_PLUGIN_FUNCTION(reachq_threshold_filter)
DECLARE_PLUGIN_FUNCTION(preconvq_threshold_filter)
DECLARE_PLUGIN_FUNCTION(feed_async_ad_user_category_filter)
DECLARE_PLUGIN_FUNCTION(bes_rta_tag_filter)
DECLARE_PLUGIN_FUNCTION(pic_big_transfer_small_filter)
DECLARE_PLUGIN_FUNCTION(dislike_clk_count_filter);
DECLARE_PLUGIN_FUNCTION(dislike_trade1_probility_filter);
DECLARE_PLUGIN_FUNCTION(k12_whitelist_filter);
DECLARE_PLUGIN_FUNCTION(refresh_trade2_control_filter)
DECLARE_PLUGIN_FUNCTION(cuid_refresh_control_ad_filter)
DECLARE_PLUGIN_FUNCTION(topview_trade_filter);
DECLARE_PLUGIN_FUNCTION(liveroom_filter);
DECLARE_PLUGIN_FUNCTION(liveroom_freq_filter);
DECLARE_PLUGIN_FUNCTION(assistq_filter);
DECLARE_PLUGIN_FUNCTION(bes_appsid_transtype_filter);
DECLARE_PLUGIN_FUNCTION(bes_tu_mingtou_protect_filter);
DECLARE_PLUGIN_FUNCTION(product_roi_filter);
DECLARE_PLUGIN_FUNCTION(encourage_pics_blacklist_filter)
DECLARE_PLUGIN_FUNCTION(deviceid_null_filter)
DECLARE_PLUGIN_FUNCTION(antou_freq_control_filter)
DECLARE_PLUGIN_FUNCTION(redis_installed_filter)
DECLARE_PLUGIN_FUNCTION(bes_media_url_filter)
} // namespace feedas
} // namespace feed
#endif
