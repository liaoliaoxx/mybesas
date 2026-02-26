#include "filter.h"
#include "data_manager_module.h"
#include "strategy_plugin_manager.h"
#include "req_process_module.h"
#include "upin_process_module.h"
#include "strategy_process_module.h"
#include "time.h"
#include "upin_data.h"
#include "feedas_gflags.h"
#include "predictor_api.h"
#include "feedas_debugpf_api.h"
#include "feedas_ubmonitor.h"
#include "feedas_dict.h"
#include <math.h>
#include <time.h>
#include <xbuiltin/DictV2.h>
#include "data_prepare.h"
#include "feedas_bvar.h"
#include "price.h"
#include "cuid_level_adv_tag_based_thr_adj.pb.h"
#include "redis_process_module.h"
#include "bsl/var/GbkJsonDeserializer.h"
#include "nl_redis_cache_info.pb.h"
#include "bes_userid_app_package_dict.pb.h"
#include "bes_mt_cpm_thr_dict.pb.h"
#include "cache_redis_client_manager.h"
#include "user_category_whitelist.pb.h"
#include "feedas_utils.h"
#include "feedproxy_process_module.h"
#include "k12_whitelist_unitid_srcid.pb.h"
#include "baidu/rpc/policy/gzip_compress.h"
#include "redis_helper.h"
#include "bes_near_line_pblog.pb.h"
#include "feedas_defines.h"
#include "nl_redis_writer.h"
#include "bes/nl/handler.h"
#include "bes/nl/manager.h"
#include "calc_score.h"

namespace feed {
namespace feedas {
using im::remix::QueryContext;

static const uint32_t LIVE_VIDEO_ONLINE = 1;
static const uint32_t VIDEO_POSTER_EXT_SRC = 1092; // 请求视频横版封面的src
static const uint32_t INSTANCE_GROUP_NUM = 4; // 库的数量
static const uint32_t VERTI_VIDEO_MT = 16532; // 竖版视频mt_id
static const uint32_t VERTI_VIDEO_DOWNLOAD_MT = 16538; // 竖版视频下载mt_id
static const uint32_t HOUR = 3600;
static const uint32_t DAY = 86400;
static const uint32_t SHOUBAI_FACTOR = 1092;

enum CITY_LEVEL {
    LEVEL1    = 1,
    LEVEL2    = 2,
    LEVEL3    = 3,
};


// blacklist
char BAIJIAHAO_BALCKLIST[] = "baijiahao_blacklist";
// 百家号文内广告相关性过滤
int para_adv_relevant_filter(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    uint32_t para_position_min = params->para_position_min();

    CDEBUG_LOG("step into para_adv_relevant_filter");
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;

    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        advt_data_t* adv = *iter;
        bool hit_blacklist = false;
        uint32_t hit_all = 1;
        if (BaiJiaHaoBlackList::seek(aspreq_data.article_nid, adv->unit_id) != NULL) {
            hit_blacklist = true;
        } else if (BaiJiaHaoBlackList::seek(aspreq_data.article_nid, hit_all) != NULL) {
            hit_blacklist = true;
        }
        if (0 < para_position_min) {
            CDEBUG_LOG("filter adv[%lu] for ad_position[0] thr[%u]",
                    adv->idea_id, para_position_min);
            RECORD_ADV_MONITOR(q_ctx, adv, PARA_POS_FLT_NUM, -1);
            DEBUG_RECORD_DELETED_ADV(adv, "para_pos filter");
            iter = advlist->delete_adv(iter, PARA_POS_FLT_NUM);
        } else if (hit_blacklist) {
            CDEBUG_LOG("filter adv[%lu] for nid_blacklist nid[%s] unitid[%lu]",
                    adv->idea_id, aspreq_data.article_nid, adv->unit_id);
            RECORD_ADV_MONITOR(q_ctx, adv, PARA_NID_FLT_NUM, -1);
            DEBUG_RECORD_DELETED_ADV(adv, "para_nid filter");
            iter = advlist->delete_adv(iter, PARA_NID_FLT_NUM);
        } else {
            iter++;
        }
    }

    return 0;
}

char BES_RTA_USERID_TAG_DICT[] = "bes_rta_userid_tag_dict";
int bes_rta_tag_filter(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    if (q_ctx == NULL || advlist == NULL) {
        CWARNING_LOG("q_ctx or advlist is null");
        return -1;
    }
    const feed::feedas::new_dict::z::BesRtaUseridTagDict::V* res_ptr = NULL;
    ThreadData& td = TD(q_ctx);
    std::vector<uint32_t> bes_target_tag_vec = td.bes_target_tag_vec;
    std::set<uint32_t> bes_target_tag_set;
    bes_target_tag_set.clear();
    for (size_t i = 0; i < bes_target_tag_vec.size(); ++i) {
        bes_target_tag_set.insert(bes_target_tag_vec[i]);
    }
    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        advt_data_t* adv = *iter;
        if ((res_ptr = BesRtaUseridTagDict::seek(
                adv->user_id, (uint32_t)adv->is_rta)) != NULL) {
            bool is_hit_tag = false;
            if (bes_target_tag_vec.size() > 0) {
                for (size_t index = 0; index < res_ptr->user_tag_list_size(); ++index) {
                    uint32_t user_tag = res_ptr->user_tag_list(index);
                    if (bes_target_tag_set.find(user_tag) != bes_target_tag_set.end()) {
                        is_hit_tag = true;
                        CDEBUG_LOG("user_tag[%u] is_hit[%u]",
                                user_tag, is_hit_tag);
                        break;
                    }
                }
            } 
            CDEBUG_LOG("userid[%lu] is_rta[%d] user_tag_size[%u] td_tag_size[%u] is_hit_tag[%u]",
                             adv->user_id, adv->is_rta, res_ptr->user_tag_list_size(),
                             TD(q_ctx).bes_target_tag_vec.size(), is_hit_tag);
            if (!is_hit_tag) {
                iter = advlist->delete_adv(iter, BES_RTA_TAG_FLT);
            } else {
                iter++;
            }
        } else {
            iter++;
        }
    }
    return 0;
}

int bes_media_url_filter(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    if (q_ctx == NULL || advlist == NULL) {
        CWARNING_LOG("q_ctx or advlist is null");
        return -1;
    }
    ThreadData& td = TD(q_ctx);

    aspreq_data_t& aspreq_data = td.aspreq_data;
    uint32_t cmatch = aspreq_data.cmatch[0];
    const char* app_sid = td.aspreq_data.chargelog[0].app_sid;
    const char* tu = aspreq_data.chargelog[0].tu;
    const std::string& jimuyu_url_mts = PD()->global_params_conf->jimuyu_url_mts();

    std::tuple<uint32_t, const char*, const char*> keys[] = {
        {cmatch, app_sid, tu},
        {cmatch, app_sid, "*"},
    };

    uint32_t flow_control = 0;
    if (g_switches_on(bes_media_jimuyu_url_control) && 
        td.aspreq_data.os_id == MOB_OS_ID_ANDROID && 
        BesMediaUrlFlowControlDict::seek_any(keys, [&](const auto* item) {
            flow_control = item->flow_control();
            return true;
        })) {
            CDEBUG_LOG("bes_media_url_filter: cmatch[%u] appsid[%s] tu[%s] find flow_control[%u]",
                cmatch, app_sid, tu, flow_control);
            if (flow_control == 0) {
                return 0;
            }
    } else {
        CDEBUG_LOG("bes_media_url_filter: not hit BesMediaUrlFlowControlDict");
        return 0;
    }

    if (g_switches_on(disable_jimuyu_url_check) && flow_control == 2) {
        CDEBUG_LOG("bes_media_url_filter: cmatch[%u] appsid[%s] tu[%s] "\
            "find flow_control[%u] disable_jimuyu_url_check",
            cmatch, app_sid, tu, flow_control);
        return 0;
    }

    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        advt_data_t* adv = *iter;
        uint32_t mt_id = adv->mt_id;
        if (is_mt_in_config(jimuyu_url_mts, adv->mt_id) && 
            adv->jimuyu_url.empty()) {
            CDEBUG_LOG("userid[%u] mtid[%u] tu[%s] no jumuyu_url",
                adv->user_id, mt_id, tu);
            DEBUG_RECORD_DELETED_ADV(adv, "jumuyu_url ad filter");
            RECORD_ADV_MONITOR(q_ctx, adv, JIMUYU_URL_FIL_NUM, -1);
            iter = advlist->delete_adv(iter, JIMUYU_URL_FIL_NUM);
        } else {
            ++iter;
        }
    }
    CDEBUG_LOG("pass bes_media_url_filter");
    return 0;
}

char BES_USERID_APP_PACKAGE_DICT[] = "bes_userid_app_package_dict";
int iqiyi_deeplink_filter(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    if (q_ctx == NULL || advlist == NULL) {
        CWARNING_LOG("q_ctx or advlist is null");
        return -1;
    }
    const feed::feedas::new_dict::z::BesUseridAppPackageDict::V* res_ptr = NULL;
    ThreadData& td = TD(q_ctx);
    const char* app_sid = td.aspreq_data.chargelog[0].app_sid;
    const char* tu = td.aspreq_data.chargelog[0].tu;
    bool is_hit_wl = false;
    if ((res_ptr = BesUseridAppPackageDict::seek(
            app_sid, tu, 0)) != NULL) {
        is_hit_wl = true;
    } else if ((res_ptr = BesUseridAppPackageDict::seek(
            app_sid, "0", 0)) != NULL) {
        is_hit_wl = true;
    }

    if (is_hit_wl && res_ptr != NULL) {
        try {
            bsl::ResourcePool* p_resource_pool = REQ_RP(q_ctx);
            bsl::var::JsonDeserializer jd(*p_resource_pool);
            for (iterator iter = advlist->begin(); iter != advlist->end();) {
                advt_data_t* adv = *iter;
                bsl::var::IVar& json_dict = jd.deserialize(adv->mt_json);
                if (!json_dict["na_url"].is_null() && strlen(json_dict["na_url"].c_str())) {
                    if ((res_ptr = BesUseridAppPackageDict::seek(
                            app_sid, tu, adv->user_id)) != NULL) {
                        adv->package_name_for_iqiyi = res_ptr->package_name().c_str();
                        CDEBUG_LOG("bes add appname_for_iqy appsid[%s] tu[%s] user_id[%u] package_name[%s]",
                                 app_sid, tu, adv->user_id, res_ptr->package_name().c_str());
                        iter++;
                    } else if ((res_ptr = BesUseridAppPackageDict::seek(
                            app_sid, "0", adv->user_id)) != NULL) {
                        adv->package_name_for_iqiyi = res_ptr->package_name().c_str();
                        CDEBUG_LOG("bes add appname_for_iqy appsid[%s] tu[%s] user_id[%u] package_name[%s]",
                            app_sid, tu, adv->user_id, res_ptr->package_name().c_str());
                        iter++;
                    } else {
                        DEBUG_RECORD_DELETED_ADV((*iter), "iqiyi deeplink filter");
                        RECORD_ADV_MONITOR(q_ctx, *iter, IQIYI_DEEPLINK_FLT_NUM, -1);
                        iter = advlist->delete_adv(iter, IQIYI_DEEPLINK_FLT_NUM);
                    }
                } else {
                    iter++;
                }
            }
        
        } catch (const bsl::Exception &cre) {
            CWARNING_LOG("bsl except msg:%s", cre.what());
            CWARNING_LOG("bsl except stack:%s", cre.stack());
            return -1;
        } catch (const std::exception &cre) {
            CWARNING_LOG("std except msg:%s", cre.what());
            return -1;
        } catch (...) {
            CWARNING_LOG("other except");
            return -1;
        }
    }
    return 0;
}

// 激励图集 黑名单过滤
char BES_USER_MT_BLACKLIST_DICT[] = "bes_user_mt_blacklist_dict";
int encourage_pics_blacklist_filter(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;

    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        advt_data_t* adv = *iter;
 
        if (BesUserMtBlackListDict::seek(adv->user_id, adv->mt_id, aspreq_data.cmatch[0]) != NULL) {
            CDEBUG_LOG("userid[%u] mtid[%u] cmatch[%u] in encourage_pics_blacklist, "
                "filter adv[%lu] unitid[%lu], userid[%u], mtid[%u], cmatch[%u]",
                adv->user_id, adv->mt_id, aspreq_data.cmatch[0],
                adv->idea_id, adv->unit_id, adv->user_id, adv->mt_id, aspreq_data.cmatch[0]);
            DEBUG_RECORD_DELETED_ADV(adv, "encourage pics blacklist ad filter");
            RECORD_ADV_MONITOR(q_ctx, adv, ENCOURAGE_PICS_BLACKLIST_FIL_NUM, -1);
            iter = advlist->delete_adv(iter, ENCOURAGE_PICS_BLACKLIST_FIL_NUM);
        } else {
            ++iter;
        }
    }
    return 0;

}

int blacklist_status_filter(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    if (g_switches_on(blacklist_status_admit_on)){
        return 0;
    }
    CHECK_STAT((advlist != NULL), -1, "advlist is null");

    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        advt_data_t* adv = *iter;

        if (adv->blacklist_status & TRADE2_BL_STATUS) {
            CDEBUG_LOG("filter adv[%lu] for blacklist_status[%u] trade2[%u]", 
                    adv->idea_id, adv->blacklist_status, adv->trade2);
            RECORD_ADV_MONITOR(q_ctx, adv, TRADE2_BL_FLT_NUM, -1);
            DEBUG_RECORD_DELETED_ADV(adv, "trade2 blacklist");
            iter = advlist->delete_adv(iter, TRADE2_BL_FLT_NUM);
        } else if (adv->blacklist_status & ENTITY_BL_STATUS) {
            CDEBUG_LOG("filter adv[%lu] for blacklist_status[%u] entity_id[%u]",
                    adv->idea_id, adv->blacklist_status, adv->entity_id);
            DEBUG_RECORD_DELETED_ADV(adv, "entity_id blacklist");
            RECORD_ADV_MONITOR(q_ctx, adv, ENTITY_BL_FLT_NUM, -1);
            iter = advlist->delete_adv(iter, ENTITY_BL_FLT_NUM);
        } else if (adv->blacklist_status & USER_BL_STATUS) {
            CDEBUG_LOG("filter adv[%lu] for blacklist_status[%u] user_id[%u]", 
                    adv->idea_id, adv->blacklist_status, adv->user_id);
            DEBUG_RECORD_DELETED_ADV(adv, "user_id blacklist");
            RECORD_ADV_MONITOR(q_ctx, adv, USER_BL_FLT_NUM, -1);
            iter = advlist->delete_adv(iter, USER_BL_FLT_NUM);
        } else if (adv->blacklist_status & PLAN_BL_STATUS) {
            CDEBUG_LOG("filter adv[%lu] for blacklist_status[%u] plan_id[%lu]", 
                    adv->idea_id, adv->blacklist_status, adv->plan_id);
            DEBUG_RECORD_DELETED_ADV(adv, "plan_id blacklist");
            RECORD_ADV_MONITOR(q_ctx, adv, PLAN_BL_FLT_NUM, -1);
            iter = advlist->delete_adv(iter, PLAN_BL_FLT_NUM);
        } else if (adv->blacklist_status & IDEA_BL_STATUS) { 
            CDEBUG_LOG("filter adv[%lu] for blacklist_status[%u] idea_id[%lu]", 
                    adv->idea_id, adv->blacklist_status, adv->idea_id);
            DEBUG_RECORD_DELETED_ADV(adv, "idea_id blacklist");
            RECORD_ADV_MONITOR(q_ctx, adv, IDEA_BL_FLT_NUM, -1);
            iter = advlist->delete_adv(iter, IDEA_BL_FLT_NUM);
        } else if (adv->blacklist_status & WINFO_BL_STATUS) { 
            CDEBUG_LOG("filter adv[%lu] for blacklist_status[%u] winfo_id[%lu]", 
                    adv->idea_id, adv->blacklist_status, adv->winfo_id);
            DEBUG_RECORD_DELETED_ADV(adv, "winfo_id blacklist");
            RECORD_ADV_MONITOR(q_ctx, adv, WINFO_BL_FLT_NUM, -1);
            iter = advlist->delete_adv(iter, WINFO_BL_FLT_NUM);
        } else if (adv->blacklist_status & CHEAT_BL_STATUS) {
             CDEBUG_LOG("filter adv[%lu] for blacklist_status[%u] is_cheat[%u]",
                     adv->idea_id, adv->blacklist_status, adv->is_cheat);
             DEBUG_RECORD_DELETED_ADV(adv, "cheat blacklist");
             RECORD_ADV_MONITOR(q_ctx, adv, CHEAT_BL_FLT_NUM, -1);
             iter = advlist->delete_adv(iter, CHEAT_BL_FLT_NUM);
        } else if (adv->blacklist_status & SUSPECT_PUNISH_STATUS) {
            CDEBUG_LOG("filter adv[%lu] for blacklist_status[%u] is_hit_suspect_punish[%u]",
                    adv->idea_id, adv->blacklist_status, adv->is_hit_suspect_punish);
            DEBUG_RECORD_DELETED_ADV(adv, "suspect punish");
            RECORD_ADV_MONITOR(q_ctx, adv, SUSPECT_PUNISH_FLT_NUM, -1);
            iter = advlist->delete_adv(iter, SUSPECT_PUNISH_FLT_NUM);
        } else {
            iter++;
        }
    }
    return 0;
}

char K12_UNITID_SRCID_WHITELIST[] = "k12_whitelist_unitid_srcid"; 

/**
 * @brief k12 过滤白名单
 * @return 
 */
int k12_whitelist_filter(QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    uint32_t src_id = 0;
    //使用run_level来获取srcid,插件能在gid和多广告位队列两种级别自适应
    src_id = get_src_by_run_level(q_ctx, gid, run_level);

    std::set<uint32_t> k12_whitelist_srcid_set;
    std::string para_str = PD()->global_params_conf->k12_whitelist_srcids();
    parse_string_into_uint_set(para_str, k12_whitelist_srcid_set);

    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        advt_data_t* adv = *iter;

        // 非k12转化类型10的跳过
        if (!(adv->bid_type == OCPC_BID_TYPE && adv->trans_type == TRANS_TYPE_K12)) {
            CDEBUG_LOG("skip adv[%lu] unitid[%lu], not k12 transtype 10", adv->idea_id, adv->unit_id);
            ++iter;
            continue;
        }

        // 在unitid、srcid词表中
        bool in_k12_whitelist_unitid_srcids = false;
        if (K12WhitelistUnitidSrcid::seek(adv->unit_id, src_id) != NULL) {
            in_k12_whitelist_unitid_srcids = true;
        }

        // 在k12_whitelist_srcids中
        bool in_k12_whitelist_srcids = false;
        if (k12_whitelist_srcid_set.count(src_id) > 0) {
            in_k12_whitelist_srcids = true;
        }
        
        CDEBUG_LOG("adv[%lu] unitid[%lu] for k12 in_k12_white_unitid_srcids[%u] in_k12_white_srcids[%u]", 
            adv->idea_id, adv->unit_id, in_k12_whitelist_unitid_srcids, in_k12_whitelist_srcids);

        // 不在任何白名单中则过滤掉
        if (!(in_k12_whitelist_unitid_srcids || in_k12_whitelist_srcids)) {
            CDEBUG_LOG("filter adv[%lu] unitid[%lu] for k12 whitelist", adv->idea_id, adv->unit_id);
            DEBUG_RECORD_DELETED_ADV(adv, "k12 whitelist filter");
            RECORD_ADV_MONITOR(q_ctx, adv, K12_WHITELIST_FIL_NUM, -1);
            iter = advlist->delete_adv(iter, K12_WHITELIST_FIL_NUM);
        } else {
            ++iter;
        }

    }

    return 0;
}

int liveroom_filter(QueryContext* q_ctx,
        uint64_t,
        const PluginParams*,
        adv_list_t* advlist,
        void*, int) {
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    if (!g_switches_on(enable_unified_feedroiq_liveroom_filter)) {
        return 0;
    }
    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        advt_data_t* adv = *iter;
        if (adv->is_live_room_ad && adv->live_room.live_status != LIVE_VIDEO_ONLINE) {
            CDEBUG_LOG("filter liveroom. ideaid[%lu] userid[%u] roiq[%u]. transtype[%u]",
                adv->idea_id, adv->user_id, adv->roiq, adv->trans_type);
            DEBUG_RECORD_DELETED_ADV(adv, "liveroom filter");
            RECORD_ADV_MONITOR(q_ctx, adv, LIVEROOM_FLT_NUM, -1);
            iter = advlist->delete_adv(iter, LIVEROOM_FLT_NUM);
        } else {
            ++iter;
            CDEBUG_LOG("skip liveroom. ideaid[%lu] userid[%u]. transtype[%u], filter adv",
                adv->idea_id, adv->user_id, adv->trans_type);
        }
    }

    return 0;
}

int liveroom_freq_filter(QueryContext* q_ctx,
        uint64_t,
        const PluginParams*,
        adv_list_t* advlist,
        void*, int) {
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    auto& uid2ts = aspreq_data.uid2ts;
    auto& room2ts = aspreq_data.room2ts;
    CDEBUG_LOG("liveroom. uid2ts_size[%d]. room2ts_size[%d]. ",
            uid2ts.size(), room2ts.size());
    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        advt_data_t* adv = *iter;
        if (!adv->is_live_room_ad || 
                (room2ts.find(adv->live_room.live_room_id) == room2ts.end() && 
                 uid2ts.find(adv->live_room.live_room_anchor_id) == uid2ts.end())) {
            ++iter;
            continue;
        }

        CDEBUG_LOG("filter liveroom by freq. "
                "ideaid[%lu] userid[%u] roiq[%u]. transtype[%u]", 
                adv->idea_id, adv->user_id, adv->roiq, adv->trans_type);
        DEBUG_RECORD_DELETED_ADV(adv, "liveroom freq filter");
        RECORD_ADV_MONITOR(q_ctx, adv, LIVEROOM_FREQ_FLT_NUM, -1);
        iter = advlist->delete_adv(iter, LIVEROOM_FREQ_FLT_NUM);
    }

    return 0;
}

int channel_trade_filter(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level){
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;

    for (iterator iter = advlist->begin(); iter != advlist->end();) {
         advt_data_t* adv = *iter;
         if (adv->channel_trade_blk_status == 1){
             CDEBUG_LOG("filter adv[%lu] for channel_id[%s] trade[%u]",
                     adv->idea_id, aspreq_data.channel_id, adv->trade1);
             DEBUG_RECORD_DELETED_ADV(adv, "channel_trade blacklist");
             RECORD_ADV_MONITOR(q_ctx, adv, CHANNEL_TRADE_BL_FLT_NUM, -1);
             iter = advlist->delete_adv(iter, CHANNEL_TRADE_BL_FLT_NUM);
         } else {
             iter++;
         }
    }
    return 0;
}

// 在某些刷新方式与刷次下，对某些行业/主体/账户进行过滤
int refresh_state_count_filter(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    uint32_t src_id = 0;
    //使用run_level来获取srcid,插件能在gid和多广告位队列两种级别自适应
    src_id = get_src_by_run_level(q_ctx, gid, run_level);
    
    uint32_t rank = 1;
    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        advt_data_t* adv = *iter;
        CHECK_STAT((adv != NULL), -1, "adv is null");
        
        // Attention!!! this filter function is high-risk control strategy
        // forbid all adv jump this filter strategy, please contact owner
        CDEBUG_LOG("src_id[%u], adv[%lu], rank[%u] in badcase_filter", src_id, adv->idea_id, rank);
        CDEBUG_LOG("src_id[%u], adv[%lu], rank[%u] rank_control_enabled in badcase filter strategy", 
                src_id, adv->idea_id, rank);
        if (rank_control(q_ctx, params, adv, src_id, aspreq_data, rank)) {
            CDEBUG_LOG("adv[%lu] hit rank_control list in badcase filter strategy for src_id[%u], "
                "refresh_state[%s], session_refresh_num[%s], trade2[%u], entity_id[%u], user_id[%u], rank[%u]", 
                adv->idea_id, src_id, aspreq_data.refresh_state, aspreq_data.session_refresh_num, adv->trade2, 
                adv->entity_id, adv->user_id, rank);
            DEBUG_RECORD_DELETED_ADV(adv, "refresh_state_count blacklist");
            RECORD_ADV_MONITOR(q_ctx, adv, REFRESH_STATE_COUNT_BLK_FLT_NUM, -1);
            iter = advlist->delete_adv(iter, REFRESH_STATE_COUNT_BLK_FLT_NUM);
        } else {
            ++iter;
            ++rank;
        }
    }

    return 0;
}

char CUID_REFRESH_CONTROL_AD_FILTER[] = "cuid_refresh_control_ad_filter";
int cuid_refresh_control_ad_filter(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    CHECK_STAT((params != NULL), -1, "params is null");
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");

    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    string cmatch_white_list = params->cmatch_white_list();
    if (!is_src_in_config(cmatch_white_list, aspreq_data.cmatch[0])) {
        CDEBUG_LOG("cmatch[%u] not in cuid_refresh_control cmatch_white_list[%s]", 
            aspreq_data.cmatch[0], cmatch_white_list.c_str());
        return 0;
    } 
    uint32_t comp_cmatch_base = params->comp_cmatch();
    double cpm_diff_thr = params->cpm_diff_thr();

    bsl::string& notice_log = td.notice_log_buffer;

    bool has_next_refresh = false;
    uint32_t hour_refresh_num = 0;
    if (g_switches_on(enable_refresh_count_as_pred)) {
        uint32_t hour_refresh_num_pred = td.hour_refresh_num_pred;
        uint32_t refresh_num_diff_thr = params->refresh_num_diff_thr();
        uint32_t refresh_count = 0;
        if (aspreq_data.refresh_count[0] != '-') {
            convert_to_uint32(td.aspreq_data.refresh_count, &(refresh_count)); 
            CDEBUG_LOG("cuid_refresh refresh_count[%u]", refresh_count);
        }
        int refresh_diff = hour_refresh_num_pred - refresh_count;
        if (refresh_diff >= 0 && refresh_diff >= refresh_num_diff_thr) {
            has_next_refresh = true;
        }
        CDEBUG_LOG("refresh_count[%u] hour_refresh_num_pred[%u] diff[%d]", 
                refresh_count, hour_refresh_num_pred, refresh_diff);
    } 


    const feed::feedas::new_dict::z::IdeaCmatchCPMDict::V* cmatch_cpm_a_ptr = NULL;
    const feed::feedas::new_dict::z::IdeaCmatchCPMDict::V* cmatch_cpm_base_ptr = NULL;
    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        advt_data_t* adv = *iter;
        if ((cmatch_cpm_a_ptr = NewIdeaCmatchCPMDict::seek(adv->idea_id, aspreq_data.cmatch[0])) == NULL) {
            CDEBUG_LOG("could not found idea[%lu] cmatch[%u] cpm", adv->idea_id, aspreq_data.cmatch[0]);
            ++iter;
            continue;
        }
        if ((cmatch_cpm_base_ptr = NewIdeaCmatchCPMDict::seek(adv->idea_id, comp_cmatch_base)) == NULL) {
            CDEBUG_LOG("could not found idea[%lu] base_cmatch[%u] cpm", adv->idea_id, comp_cmatch_base);
            ++iter;
            continue;
        }
        double cpm_diff = cmatch_cpm_base_ptr->cpm() - cmatch_cpm_a_ptr->cpm();
        if (has_next_refresh && cpm_diff >= cpm_diff_thr) {
            double prob = uniform();
            double rand_thr = params->cuid_refresh_rand_thr();
            if (prob <= rand_thr) {
                DEBUG_RECORD_DELETED_ADV(adv, "refresh_control ad filter");
                RECORD_ADV_MONITOR(q_ctx, adv, REFRESH_CONTROL_ADV_FLT_NUM, -1);
                iter = advlist->delete_adv(iter, REFRESH_CONTROL_ADV_FLT_NUM);
                CDEBUG_LOG("idea_id[%lu] is delete for cmatch[%u] cpm_diff_thr cpm_diff[%f]",
                    adv->idea_id, aspreq_data.cmatch[0], cpm_diff);
            } else {
                ++iter;
            }
        } else {
            ++iter;
        }
    }
    return 0;
}

int refresh_trade2_control_filter(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    CHECK_STAT((params != NULL), -1, "params is null");
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");

    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    string cmatch_white_list = params->cmatch_white_list();
    if (!is_src_in_config(cmatch_white_list, aspreq_data.cmatch[0])) {
        CDEBUG_LOG("cmatch[%u] not in refresh_trade2 cmatch_white_list[%s]", 
            aspreq_data.cmatch[0], cmatch_white_list.c_str());
        return 0;
    } 

    uint32_t refresh_num_lower_bound = params->refresh_num_lower_bound();
    uint32_t refresh_count_num = 0;
    sscanf(TD(q_ctx).aspreq_data.refresh_count, "%u", &refresh_count_num);
    if (refresh_num_lower_bound > refresh_count_num) {
        CDEBUG_LOG("refresh_num_lower_bound[%u] is bigger than session_refresh_num[%u]", 
            refresh_num_lower_bound, aspreq_data.session_refresh_num);
        return 0;
    }
    uint32_t refresh_trade2_not_click_thr = params->refresh_trade2_not_click_thr();
    string refresh_control_trade2_block_list = params->refresh_control_trade2_block_list();

    std::map<uint32_t, uint32_t>& refresh_trade2_not_clk_map = td.refresh_trade2_not_clk_map;
    std::map<uint32_t, uint32_t>& refresh_trade2_clk_map = td.refresh_trade2_clk_map;
    std::map<uint32_t, uint32_t> trade2_filter_map;
    uint32_t trade2_max_filter_num = 1;
    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        advt_data_t* adv = *iter;
        uint32_t trade2 = adv->trade2;
        if (is_src_in_config(refresh_control_trade2_block_list, trade2)) {
            CDEBUG_LOG("trade2[%u] in refresh_control_trade2_block_list[%s]", 
                    trade2, refresh_control_trade2_block_list.c_str());
            ++iter;
            continue;
        }
        // when trade2 eshow bigger than thr and not clk
        // remove trade2 adv number by trade2_max_filter_num
        if (refresh_trade2_not_clk_map.find(trade2) != refresh_trade2_not_clk_map.end() &&
            refresh_trade2_not_clk_map[trade2] > refresh_trade2_not_click_thr) {
            if (refresh_trade2_not_click_thr > 0) {
                trade2_max_filter_num = refresh_trade2_not_clk_map[trade2] / refresh_trade2_not_click_thr;
                CDEBUG_LOG("trade2_max_filter_num[%u] trade2_not_clk[%u] not_click_thr[%u]", 
                    trade2_max_filter_num, refresh_trade2_not_clk_map[trade2], refresh_trade2_not_click_thr);
            }
            if (trade2_filter_map.find(trade2) == trade2_filter_map.end()) {
                trade2_filter_map[trade2] = 0;
            }
            if (refresh_trade2_clk_map.find(trade2) == refresh_trade2_clk_map.end() && 
                    trade2_filter_map[trade2] < trade2_max_filter_num) {
                CDEBUG_LOG("remove adv[%lu] trade2[%u] not_clk_num[%u]", 
                    adv->idea_id, trade2, refresh_trade2_not_clk_map[trade2]);
                DEBUG_RECORD_DELETED_ADV((*iter), "refresh_trade2_control_filter");
                RECORD_ADV_MONITOR(q_ctx, *iter, REFRESH_TRADE2_CONTROL_FLT_NUM, -1);
                iter = advlist->delete_adv(iter, REFRESH_TRADE2_CONTROL_FLT_NUM);
                trade2_filter_map[trade2] += 1;
            } else {
                ++iter;
            }
        } else {
            ++iter;
        }
    }
    return 0;
}

int video_quality_score_filter(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level){
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    srand((unsigned)time(NULL));
    const uint32_t RANDOM_MAX_TP = 10000;

    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        advt_data_t* adv = *iter;
        bool del_flag = false;
        if (adv->hit_video_quality_score) {
            if (adv->video_quality_score < 
                    params->min_video_quality_score_t1() * adv->min_video_quality_score_w){
                del_flag = true;
            } else if (adv->video_quality_score < 
                    params->min_video_quality_score_t2() * adv->min_video_quality_score_w){
                float tp = params->min_video_quality_score_tp();
                float random = double(rand() % RANDOM_MAX_TP) / RANDOM_MAX_TP; 
                if (g_switches_on(enable_video_quality_score_filter_xinxin)) {
                    random = 0.5; //fix random for xinxin nodiff
                }
                if (random < tp){
                    del_flag = true;;
                }
                CDEBUG_LOG("adv[%lu] vqs[%d] m_vqs_w[%f] for tp[%f] random[%f]",
                        adv->idea_id, adv->video_quality_score, adv->min_video_quality_score_w, tp, random);
            }

        }

        if (del_flag) {
            CDEBUG_LOG("gid[%lu] filter adv[%lu] for video_quality_score_filter[%d] m_vqs_w[%f]",
                 gid, adv->idea_id, adv->video_quality_score, adv->min_video_quality_score_w);
            RECORD_ADV_MONITOR(q_ctx, adv, VIDEO_QUALITY_SCORE_FIT_NUM, -1);
            DEBUG_RECORD_DELETED_ADV(adv, "video_quality_score_filter filter");
            iter = advlist->delete_adv(iter, VIDEO_QUALITY_SCORE_FIT_NUM);
        } else {
            CDEBUG_LOG("gid[%lu] not filter adv[%lu] for video_quality_score_filter[%d] m_vqs_w[%f]",
                 gid, adv->idea_id, adv->video_quality_score, adv->min_video_quality_score_w);
            iter++;
        }
    }
    return 0;
}
int video_cpv_filter(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level){
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;

    for (iterator iter = advlist->begin(); iter != advlist->end();) {
         advt_data_t* adv = *iter;
 
         if (adv->bid_type == CPV_BID_TYPE
                 && (!aspreq_data.ad_auto_play || !aspreq_data.ad_enable_cpv)) { 
             CDEBUG_LOG("process_cpv_idea_exp cpv ideal:%lu  mt_id:%u filter",
                     adv->idea_id, adv->mt_id);
             RECORD_ADV_MONITOR(q_ctx, adv, VIDEO_MT_EXP_IDEA_FLT_NUM, -1);
             DEBUG_RECORD_DELETED_ADV(adv, "video mt exp idea flt");
             iter = advlist->delete_adv(iter, VIDEO_MT_EXP_IDEA_FLT_NUM);
         } else {
             iter++;
         }
    }
   return 0;
}

int bid_type_filter(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    uint32_t src_id = 0;
    //使用run_level来获取srcid,插件能在gid和多广告位队列两种级别自适应
    src_id = get_src_by_run_level(q_ctx, gid, run_level);

    const ShowSrcExpConf* show_src_exp_conf = PD()->get_show_control_src_exp_conf(src_id);
    if (show_src_exp_conf) {
        uint32_t filter_bid_type_size = show_src_exp_conf->filter_bid_type_size();
        if (0 == filter_bid_type_size) {
            CDEBUG_LOG("src_id[%u] no bid_type need filter", src_id);
        } else {
            for (iterator iter = advlist->begin(); iter != advlist->end();) {
                advt_data_t* adv = *iter;
                bool is_filter_bid_type = false;
                for (uint32_t i = 0; i < filter_bid_type_size; ++i) {
                    if (adv->bid_type == show_src_exp_conf->filter_bid_type(i)) {
                        is_filter_bid_type = true;
                        CDEBUG_LOG("src_id[%u] adv[%lu] hit filter_bid_type[%u], success",
                                src_id, adv->idea_id, adv->bid_type);
                        break;
                    }
                }
                if (is_filter_bid_type) {
                    CDEBUG_LOG("src_id[%u] filter adv[%lu] for is_filter_bid_type[%d] bid_type[%u]",
                            src_id, adv->idea_id, is_filter_bid_type, adv->bid_type);
                    RECORD_ADV_MONITOR(q_ctx, adv, SRC_BID_TYPE_FLT_NUM, -1);
                    DEBUG_RECORD_DELETED_ADV(adv, "bid_type filter");
                    iter = advlist->delete_adv(iter, SRC_BID_TYPE_FLT_NUM);
                } else {
                    ++iter;
                }
            }
        }
    } else {
        CDEBUG_LOG("src_id[%u] is no exists in show_src_exp_conf", src_id);
    }

    return 0;
}

int app_version_filter(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    uint32_t src_id = 0;
    //使用run_level来获取srcid,插件能在gid和多广告位队列两种级别自适应
    src_id = get_src_by_run_level(q_ctx, gid, run_level);

    const ShowSrcExpConf* show_src_exp_conf = PD()->get_show_control_src_exp_conf(src_id);
    if (show_src_exp_conf) {
        if (!show_src_exp_conf->has_cpm_adv_version_control()) {
            CDEBUG_LOG("src_id[%u] no cpm_adv_app_version need control", src_id);
        } else {
            bool need_cpm_adv_version_control = false;
            std::string cpm_adv_version_control = show_src_exp_conf->cpm_adv_version_control();
            std::vector<std::string> version_control_vec;
            boost::split(version_control_vec, cpm_adv_version_control, boost::is_any_of("."));

            char app_version[NORMAL_BUFFER_LEN] = {0};
            snprintf(app_version, NORMAL_BUFFER_LEN, "%s", TD(q_ctx).aspreq_data.app_version);
            std::vector<std::string> app_version_vec;
            boost::split(app_version_vec, app_version, boost::is_any_of("."));

            if (version_control_vec.size() < 1) {
                CDEBUG_LOG("version_control format wrong, need version_control");
                need_cpm_adv_version_control = true;
            } else if (app_version_vec.size() < 2 || app_version_vec.size() < version_control_vec.size()) {
                CDEBUG_LOG("app_version format wrong, need version_control");
                need_cpm_adv_version_control = true;
            } else {
                for (int i = 0; i < version_control_vec.size() && i < app_version_vec.size(); ++i) {
                    uint32_t version_control_num = 1;
                    std::stringstream version_control_num_ss;
                    version_control_num_ss << version_control_vec[i];
                    version_control_num_ss >> version_control_num;
                    uint32_t app_version_num = 0;
                    std::stringstream app_version_num_ss;
                    app_version_num_ss << app_version_vec[i];
                    app_version_num_ss >> app_version_num;
                    if (app_version_num < version_control_num) {
                        CDEBUG_LOG("version_index[%d] app_version_num[%u] is less than "
                                "version_control_num[%u], need version_control", 
                                i, app_version_num, version_control_num);
                        need_cpm_adv_version_control = true;
                        break;
                    } else if (app_version_num > version_control_num) {
                        CDEBUG_LOG("version_index[%d] app_version_num[%u] is bigger than "
                                "version_control_num[%u], not need version_control", 
                                i, app_version_num, version_control_num);
                        need_cpm_adv_version_control = false;
                        break;
                    }
                }
            }
            
            if (need_cpm_adv_version_control) {
                for (iterator iter = advlist->begin(); iter != advlist->end();) {
                    advt_data_t* adv = *iter;
                    if (adv->bid_type == CPM_BID_TYPE) {
                        CDEBUG_LOG("src_id[%u] filter adv[%lu] for app_version[%s] "
                                "cpm_adv_version_control[%s] bid_type[%u]", 
                                src_id, adv->idea_id, app_version, 
                                cpm_adv_version_control.c_str(), adv->bid_type);
                        RECORD_ADV_MONITOR(q_ctx, adv, CPM_ADV_VERSION_CONTROL_FLT_NUM, -1);
                        DEBUG_RECORD_DELETED_ADV(adv, "cpm_adv_app_version filter");
                        iter = advlist->delete_adv(iter, CPM_ADV_VERSION_CONTROL_FLT_NUM);
                    } else {
                        ++iter;
                    }
                }
            }
        }
    } else {
        CDEBUG_LOG("src_id[%u] is no exists in show_src_exp_conf", src_id);
    }

    return 0;
}

int set_ocpc_minobid(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((advlist != NULL && params != NULL),
            -1, "advlist or params is null");
    uint32_t src_id = 0;
    //使用run_level来获取srcid,插件能在gid和多广告位队列两种级别自适应
    src_id = get_src_by_run_level(q_ctx, gid, run_level);

    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
        advt_data_t* adv = *iter;
        if (adv->bid_type == OCPC_BID_TYPE &&
                adv->ocpc_level == OCPC_SECOND_LEVEL) {
            adv->minobid = params->ocpc_sec_minobid();
            CDEBUG_LOG("ocpc_sec_adv[%u] set minobid[%u] from params", adv->idea_id, adv->minobid);
        }
    }
    return 0;
}

// bes 判断adv->bid >= adv->minbid * adv->bid_ratio，返回1->跳过minbid的过滤
char BES_SKIP_MINBID_FILTER_DICT[] = "bes_skip_minbid_filter_dict";
int bes_minbid_pass(
        QueryContext* q_ctx,
        const PluginParams* params,
        iterator& iter) {
    
    CHECK_STAT((q_ctx != NULL && params != NULL), -1, "q_ctx or params is null");
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    advt_data_t* adv = *iter;
    
    int need_adjust_bes_minbid = 0;
    int bes_minbid_pass_flag = 0;
    // 只对bes流量生效并且判断对哪些广告生效
    // 本功能对cpc广告生效
    if (adv->bid_type == CPC_BID_TYPE) {
        need_adjust_bes_minbid = 1;
        CDEBUG_LOG("adv[%lu] is cpc adv, need adjust minbid",
                adv->idea_id);
    }
    // 本功能对ocpc第一阶段广告生效
    if (adv->bid_type == OCPC_BID_TYPE && adv->ocpc_level == OCPC_FIRST_LEVEL) {
        need_adjust_bes_minbid = 1;
        CDEBUG_LOG("adv[%lu] is ocpc_first_level adv, need adjust minbid",
                adv->idea_id);
    }
    CDEBUG_LOG("adv[%lu], need_adjust_bes_minbid[%d]",
            adv->idea_id, need_adjust_bes_minbid);
    if (need_adjust_bes_minbid && params->is_set_bes_minbid_pass()) {
        CDEBUG_LOG("adv[%lu], bes_minbid_fix and is_set_bes_minbid_pass is open",
                adv->idea_id);
        if (adv->bid >= (uint32_t)(adv->minbid * adv->bid_ratio)) {
            bes_minbid_pass_flag = 1;
            CDEBUG_LOG("adv[%lu],bid[%u],minbid[%u],bid_ratio[%f],bes_minbid_pass_flag[%d]",
                    adv->idea_id, adv->bid(), adv->minbid, adv->bid_ratio, bes_minbid_pass_flag);
        }
    }
    // 冷启动广告跳过minbid过滤
    if (g_switches_on(bes_coldboot_support) && adv->is_bes_cold_boot) {
        bes_minbid_pass_flag = 1;
        CDEBUG_LOG("set coldboot ads[%lu] bes minbid pass flag 1", adv->unit_id);
    }
    // bes流量跳过minbid过滤
    if (g_switches_on(bes_skip_minbid_filter) && params->is_skip_bes_minbid_flt()) {
        bes_minbid_pass_flag = 1;
        CDEBUG_LOG("bes adv[%lu] skip minbid filter", adv->idea_id);
    }
    // appsid_tu whiltelist skip minbid filter
    if (g_switches_on(bes_is_skip_minbid_filter) && params->is_skip_bes_appsid_tu_minbid_filter()) {
        uint32_t cmatch = aspreq_data.cmatch[0];
        const char* app_sid = aspreq_data.chargelog[0].app_sid;
        const char* tu = aspreq_data.chargelog[0].tu;
        if (BesSkipMinbidFilterDict::seek(cmatch, app_sid, tu) != NULL) {
            bes_minbid_pass_flag = 1;
            CDEBUG_LOG("besas : cmatch[%u] app_sid[%s] tu[%s] in bes_skip_minbid_filter_dict, skip minbid filter",
                cmatch, app_sid, tu);
        } else if (BesSkipMinbidFilterDict::seek(cmatch, app_sid, "*") != NULL) {
            bes_minbid_pass_flag = 1;
            CDEBUG_LOG("besas : cmatch[%u] app_sid[%s] in bes_skip_minbid_filter_dict, skip minbid filter",
                cmatch, app_sid);
        } else if (BesSkipMinbidFilterDict::seek(cmatch, "*", "*") != NULL) {
            bes_minbid_pass_flag = 1;
            CDEBUG_LOG("besas : cmatch[%u] in bes_skip_minbid_filter_dict, skip minbid filter",
                cmatch);
        }
    } else if (g_switches_on(bes_shop_skip_minbid_filter) && params->has_bes_appsid_skip_minbid_filter()) { // 商店流量跳过minbid过滤
        const string& bes_appsid_skip_minbid = params->bes_appsid_skip_minbid_filter();
        CDEBUG_LOG("feedas: get params bes_appsid_skip_minbid[%s]", bes_appsid_skip_minbid.c_str());
        if (is_string_in_config(bes_appsid_skip_minbid, aspreq_data.chargelog[0].app_sid)) {
            bes_minbid_pass_flag = 1;
            CDEBUG_LOG("feedas: appsid[%s] in bes_appsid_skip_minbid, skip minbid filter",
                aspreq_data.chargelog[0].app_sid);
        }
    }

    CDEBUG_LOG("adv[%lu], bes_minbid_pass_flag[%d]", adv->idea_id, bes_minbid_pass_flag);
    return bes_minbid_pass_flag;
}


char BES_MT_CPM_THR_DICT[] = "bes_mt_cpm_thr_dict";
int mt_cpm_thr_filter(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
 
    CHECK_STAT((advlist != NULL && params != NULL && q_ctx != NULL),
            -1, "advlist or params or q_ctx is null");
 
    CDEBUG_LOG("mt_cpm_thr_filter start");
 
    // get req info
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    const char* app_sid = aspreq_data.chargelog[0].app_sid;
    const char* tu = aspreq_data.chargelog[0].tu;
 
    // get cpm thr
    double video_cpm_thr = 0.0;
    double pic_cpm_thr = 0.0;
    const feed::feedas::new_dict::z::BesMtCpmThrDict::V* bes_mt_cpm_thr_res_ptr = NULL;
    if ((bes_mt_cpm_thr_res_ptr = BesMtCpmThrDict::seek(tu)) != NULL) {
        video_cpm_thr = bes_mt_cpm_thr_res_ptr->video_cpm_thr();
        pic_cpm_thr = bes_mt_cpm_thr_res_ptr->pic_cpm_thr();
        // adjust mincpm to 0
        aspreq_data.min_cpm = 0;
        CDEBUG_LOG("bes_mt_cpm_thr seek tu, video_cpm_thr[%0.1f], pic_cpm_thr[%0.1f]",
                video_cpm_thr, pic_cpm_thr);
    } else if ((bes_mt_cpm_thr_res_ptr = BesMtCpmThrDict::seek(
                    app_sid)) != NULL) {
        video_cpm_thr = bes_mt_cpm_thr_res_ptr->video_cpm_thr();
        pic_cpm_thr = bes_mt_cpm_thr_res_ptr->pic_cpm_thr();
        // adjust mincpm to 0
        aspreq_data.min_cpm = 0;
        CDEBUG_LOG("bes_mt_cpm_thr seek app_sid, video_cpm_thr[%0.1f], pic_cpm_thr[%0.1f]",
                video_cpm_thr, pic_cpm_thr);
    }
 
    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        advt_data_t* adv = *iter;
 
        // check if video mt
        bool is_video_mt = false;
        if (adv->mt_id == SB_WAP_BIG_PIC_VIDEO_STYLENO || 
            adv->mt_id == APP_DOWNLOAD_BIG_PIC_VIDEO_STYLENO || 
            adv->mt_id == SB_ERECT_VIDEO_SYTLENO || 
            adv->mt_id == SB_ERECT_VIDEO_DOWNLOAD_STYLENO) {
            is_video_mt = true;
            CDEBUG_LOG("adv[%lu] is video mt[%u]", adv->idea_id, adv->mt_id);
        } else {
            CDEBUG_LOG("adv[%lu] is picture mt[%u]", adv->idea_id, adv->mt_id);
        }
 
        // calc cpm
        double cpm = adv->pricesort_q * adv->bid;
        if (adv->bid_type == CPM_BID_TYPE 
                && adv->ocpm_level != FROM_OCPC_SECOND_LEVEL) {
            cpm = adv->bid * (Q_FACTOR / 10000);
            CDEBUG_LOG("cpm_adv[%lu] calc cpm[%0.1f]", adv->idea_id, cpm);
        }
 
        CDEBUG_LOG("adv[%lu] calc cpm[%0.1f]", adv->idea_id, cpm);
        
        // judge
        bool need_filtered = false;
        if (is_video_mt && cpm < video_cpm_thr) {
            need_filtered = true;
        }
        else if (!is_video_mt && cpm < pic_cpm_thr) {
            need_filtered = true;
        }
        
        // filter adv
        if (need_filtered) {
                RECORD_ADV_MONITOR(q_ctx, adv, MT_CPM_THRD_FLT_NUM, -1);
                DEBUG_RECORD_DELETED_ADV(adv, "mt cpm thr filter");
                iter = advlist->delete_adv(iter, MT_CPM_THRD_FLT_NUM);
                continue;
        }
        ++iter;
    }
 
    return 0;
}

char ADJUST_ADLOAD_COE_BY_ARPU_LEVEL[] = "adjust_adload_coe_by_arpu_level";
char PLACE_ADLOAD_CPM_RATIO_DICT[] = "place_adload_cpm_ratio_dict";
int read_cpm_thr_coe_based_arpu_level(
        QueryContext* q_ctx,
        int src_id) {
    CHECK_STAT((q_ctx != NULL), -1 , "q_ctx is null");

    ThreadData& td = TD(q_ctx);
    std::string wildcard = "*";
    std::string refresh_state = td.aspreq_data.refresh_state;
    std::string session_refresh = td.aspreq_data.session_refresh;
    int feed_arpu_level = td.feed_charge_level;
    double adload_ratio_coe = 1.0;
    int ori_src_id = src_id;
    const char* placeid = td.aspreq_data.place_id;

    if (g_switches_on(adjust_cpm_thr_coe_add_shoubai_version)) {
        int shoubai_version = 0;
        if (td.aspreq_data.baidulite == 1) {
            // 手百极速版 
            shoubai_version = 1;
        }
        // 低2位标识手百版本（主版本or极速版），高位标识src_id
        src_id = src_id * 100 + shoubai_version;
    }

    const feed::feedas::new_dict::z::AdjustAdloadCoeByArpuLevel::V* res_ptr = NULL; 
    if ((res_ptr = AdjustAdloadCoeByArpuLevel::seek(src_id, refresh_state.c_str(), 
                    session_refresh.c_str(), feed_arpu_level)) != NULL) {
        adload_ratio_coe = res_ptr->ratio_coe();
    } else if((res_ptr = AdjustAdloadCoeByArpuLevel::seek(src_id, refresh_state.c_str(),
                    wildcard.c_str(), feed_arpu_level)) != NULL) {
        adload_ratio_coe = res_ptr->ratio_coe();
    } else if ((res_ptr = AdjustAdloadCoeByArpuLevel::seek(src_id, wildcard.c_str(),
                    session_refresh.c_str(), feed_arpu_level)) != NULL) {
        adload_ratio_coe = res_ptr->ratio_coe();
    } else if ((res_ptr = AdjustAdloadCoeByArpuLevel::seek(src_id, wildcard.c_str(),
                    wildcard.c_str(), feed_arpu_level)) != NULL) {
        adload_ratio_coe = res_ptr->ratio_coe();
    }

    // place adload adjust by dict
    if (g_switches_on(enable_placeid_adload_adjust)) {
        const feed::feedas::new_dict::z::PlaceAdloadCpmRatioDict::V* place_ratio_res_ptr = NULL;
        CDEBUG_LOG("before placeid_adload_adjust, placeid[%s], adload_ratio_coe[%0.2lf]", placeid, adload_ratio_coe);
        if ((place_ratio_res_ptr = PlaceAdloadCpmRatioDict::seek(placeid)) != NULL) {
            adload_ratio_coe *= place_ratio_res_ptr->adload_cpm_ratio();
        }
        CDEBUG_LOG("after placeid_adload_adjust, placeid[%s], adload_ratio_coe[%0.2lf]", placeid, adload_ratio_coe);
    }

    td.cpm_thr_adjust_coe_by_arpu = adload_ratio_coe;
    CDEBUG_LOG("src_id[%d] r_state[%s] r_session[%s] arpu_level[%d] adload_ratio_coe[%lf]",
            src_id, refresh_state.c_str(), session_refresh.c_str(), feed_arpu_level, adload_ratio_coe);

    // monitor
    ubmonitor::monitor_record_general_value(q_ctx, adload_ratio_coe, "cpm_thr_coe_by_arpu",
            "adload_adjust");
    return 0;
}

int get_user_type_cpm_thr_adjust_coe(
        QueryContext* q_ctx,
        double& user_type_cpm_thr_adjust_coe) {
    CHECK_STAT((q_ctx != NULL), -1 , "q_ctx is null");

    ThreadData& td = TD(q_ctx);
    int src_id = TD(q_ctx).aspreq_data.src_id[0];

    static const std::string monitor_name = "adload_adjust";
    static const std::string second_monitor_name = "cpm_thr_taskuser";

    int shoubai_version = 0;
    if (td.aspreq_data.baidulite == 1) {
        // 手百极速版 
        shoubai_version = 1;
    }
    src_id = src_id * 100 + shoubai_version;

    UmsProcessQueryCtx* ums_ctx =
        dynamic_cast<UmsProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, UmsProcessModule));
    if (ums_ctx == NULL) {
        CWARNING_LOG( "UmsProcessQueryCtx is null");
        return -1;
    }
    const ums_attr_t& ums_attr = ums_ctx->get_ums_attr_t();

    double adjust_coe_by_task_user = 1.0;
    int fun_ret = 1;

    //基于任务系统用户标识，调节大盘adload, cpm_thr
    //position=0 表示大盘adload控制，大于0则标识具体楼层adload控制
    fun_ret = get_user_type_refresh_state_position_ratio(q_ctx,
            monitor_name, second_monitor_name, LITE_TASKUSER_NEWUSER,
            ums_attr.lite_taskuser_is_active_df, src_id, td.aspreq_data.refresh_state,
            0, adjust_coe_by_task_user);
    if (fun_ret == 0) {
        user_type_cpm_thr_adjust_coe *= adjust_coe_by_task_user;
    } else if (fun_ret != 1) {
        CWARNING_LOG( "Search user_type_refresh_state_position_ratio error!");
    }

    CDEBUG_LOG("user_type_cpm_thr_adjust_coe[%.2f], adjust_coe_by_task_user[%.2f]",
            user_type_cpm_thr_adjust_coe, adjust_coe_by_task_user);

    //针对付费调起用户，调节大盘adload, cpm_thr
    if (g_switches_on(enable_parse_is_external_invoke)) {
        double adjust_coe_by_external_invoke = 1.0;
        static const std::string second_monitor_name_invoke = "cpm_thr_invoke";

        fun_ret = get_user_type_refresh_state_position_ratio(q_ctx,
                monitor_name, second_monitor_name_invoke, USER_GROWTH_DRAW,
                td.aspreq_data.is_external_invoke, src_id, td.aspreq_data.refresh_state,
                0, adjust_coe_by_external_invoke);
        if (fun_ret == 0) {
            user_type_cpm_thr_adjust_coe *= adjust_coe_by_external_invoke;
        } else if (fun_ret != 1) {
            CWARNING_LOG( "Search user_type_refresh_state_position_ratio error!");
        }
        CDEBUG_LOG("user_type_cpm_thr_adjust_coe[%.2f], adjust_coe_by_external_invoke[%.2f]",
                user_type_cpm_thr_adjust_coe, adjust_coe_by_external_invoke);

    }
    // 根据user_type调整cpm_thr的逻辑存在问题, 需要同时修改max_cpm_thr才能生效
    // 所以将user_type_cpm_thr_adjust_coe 叠加到 cpm_thr_adjust_coe_by_arpu
    if (g_switches_on(enable_user_type_adjust_cpm_fix)) {
        CDEBUG_LOG("before adjust by user_type adload_ratio_coe[%lf]", td.cpm_thr_adjust_coe_by_arpu);
        td.cpm_thr_adjust_coe_by_arpu *= user_type_cpm_thr_adjust_coe;
        CDEBUG_LOG("after adjust by user_type, adload_ratio_coe[%lf]", td.cpm_thr_adjust_coe_by_arpu);
    }

    // monitor
    ubmonitor::monitor_record_general_value(q_ctx, user_type_cpm_thr_adjust_coe, "cpm_thr_user_type",
            "adload_adjust");
    return 0;
}

int calc_boost_cpm_and_resort(
        adv_list_t* advlist, QueryContext* q_ctx) {
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    
    ThreadData& td = TD(q_ctx);
    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
        advt_data_t* adv = *iter;
        CDEBUG_LOG("adv[%lu] unitid[%lu] boost_id[%u] boost_type[%u] is_boost_budget[%u]", 
            adv->idea_id, adv->unit_id, adv->boost_info.boost_id, adv->boost_info.boost_type, adv->boost_info.is_boost_budget);
	
	    adv->boost_cpm_delta = adv->pricesort_score * adv->boost_info.boost_unit_score;
        if (g_switches_on(record_boost_delta_cpm)) {
	        adv->boost_cpm_delta_start = adv->boost_cpm_delta; 
        } 
        adv->boost_cpm_for_sort = adv->pricesort_score + adv->boost_cpm_delta;
            CDEBUG_LOG("boost adv[%lu] unitid[%lu] get boost_cpm_for_sort[%.3f] by multarget_pricesort_score[%.3f] boost_cpm_delta[%.3f]", 
                    adv->idea_id, adv->unit_id, adv->boost_cpm_for_sort, adv->multarget_pricesort_score, adv->boost_cpm_delta);

        if (g_switches_on(enable_boost_adv_num_notice_exp)) {
            td.boost_adv_operation_num += adv->boost_info.boost_type == BOOST_COLD_BOOT;
            td.boost_adv_normal_num += adv->boost_info.boost_type == BOOST_EXPAND;
        }
    }
    advlist->sort(compare_by_boost_cpm_for_sort);
    return 0; 
}

int boost_adv_resort(
        adv_list_t* advlist) {
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    // 计算 boost_cpm_for_sort，冷启广告加boost_cpm_delta(有quota限制)
    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
        advt_data_t* adv = *iter;
        CDEBUG_LOG("adv[%lu] unitid[%lu] boost_id[%u] boost_type[%u] is_boost_budget[%u]", 
            adv->idea_id, adv->unit_id, adv->boost_info.boost_id, adv->boost_info.boost_type, adv->boost_info.is_boost_budget);
       
        if (adv->add_delta_cpm_adv != 0) {
            adv->boost_cpm_for_sort = adv->pricesort_score + adv->boost_cpm_delta;
            CDEBUG_LOG("boost adv[%lu] unitid[%lu] get boost_cpm_for_sort[%.3f] by multarget_pricesort_score[%.3f] boost_cpm_delta[%.3f]", 
                    adv->idea_id, adv->unit_id, adv->boost_cpm_for_sort, adv->multarget_pricesort_score, adv->boost_cpm_delta);
        } else {
	        adv->boost_cpm_for_sort = adv->pricesort_score;
	    }
    }
    advlist->sort(compare_by_boost_cpm_for_sort); 
    advlist->print_advlist("boost_adv_resort");
    return 0; 
}

int boost_adv_tag_add_delta_cpm(
        adv_list_t* advlist,
        uint32_t boost_add_cpm_delta_adv_num,
        uint32_t expand_boost_add_cpm_delta_adv_num,
        QueryContext* q_ctx) {
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");

    ThreadData& td = TD(q_ctx);
    if (boost_add_cpm_delta_adv_num <= 0 && expand_boost_add_cpm_delta_adv_num <= 0) {
        CDEBUG_LOG("boost_add_cpm_delta_adv_num[%u] or expand_boost_add_cpm_delta_adv_num[%u] <= 0", boost_add_cpm_delta_adv_num, expand_boost_add_cpm_delta_adv_num); 
    }
    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
        advt_data_t* adv = *iter;
        CDEBUG_LOG("adv[%lu] unitid[%lu] boost_id[%u] boost_type[%u] is_boost_budget[%u]", 
            adv->idea_id, adv->unit_id, adv->boost_info.boost_id, adv->boost_info.boost_type, adv->boost_info.is_boost_budget);
        
        if (adv->boost_info.is_boost_budget 
                && adv->bid_type == OCPC_BID_TYPE
                && adv->ocpc_level == OCPC_SECOND_LEVEL) {
            if (adv->boost_info.boost_type == BOOST_COLD_BOOT && boost_add_cpm_delta_adv_num > 0) {
                adv->add_delta_cpm_adv = 1;
                --boost_add_cpm_delta_adv_num;

                if (g_switches_on(enable_boost_adv_num_notice_exp)) {
                    ++td.boost_adv_operation_add_delta_cpm_num;
                }
            }

            if (adv->boost_info.boost_type == BOOST_EXPAND && expand_boost_add_cpm_delta_adv_num > 0) {
                adv->add_delta_cpm_adv = 1;
                --expand_boost_add_cpm_delta_adv_num;

                if (g_switches_on(enable_boost_adv_num_notice_exp)) {
                    ++td.boost_adv_normal_add_delta_cpm_num;
                }
            }

            CDEBUG_LOG("boost adv[%lu] unitid[%lu] boost_add_cpm_delta_adv_num[%u] expand_boost_add_cpm_delta_adv_num[%u], get boost_cpm_for_sort[%.3f] by multarget_pricesort_score[%.3f] boost_cpm_delta[%.3f]", 
                adv->idea_id, adv->unit_id, boost_add_cpm_delta_adv_num, expand_boost_add_cpm_delta_adv_num, adv->boost_cpm_for_sort, adv->multarget_pricesort_score, adv->boost_cpm_delta);
        
        }
    }
    advlist->print_advlist("boost_adv_tag_add_delta_cpm");
    return 0;
}

int filter_cache_write(im::remix::QueryContext* q_ctx, advt_data_t* adv, QCacheItem& q_cache_item) {
    if (NULL == q_ctx || NULL == adv) {
        CFATAL_LOG("q_ctx or adv is null");
        return -1;
    }
    ThreadData& td = TD(q_ctx);

    if (g_switches_on(enable_add_q_cache_monitor)) {
        if (td.filter_cache_unit_monitor_set.find(adv->unit_id) != td.filter_cache_unit_monitor_set.end()) {
            CDEBUG_LOG("filter cache write, filter_cache_unit_monitor_set find unit_id[%lu]", adv->unit_id);
            td.filt_cache_write_unit_num++;
        }
        if (td.filter_cache_idea_monitor_set.find(adv->com_idea_id) != td.filter_cache_idea_monitor_set.end()) {
            CDEBUG_LOG("filter cache write, filter_cache_idea_monitor_set find idea_id[%lu]", adv->com_idea_id);
            td.filt_cache_write_idea_num++;
        }
    }

    int cache_type = td.cache_type;
    CDEBUG_LOG("filter_cache_write cache_type is [%d]", cache_type);
    if (cache_type == CACHE_FLT_UNIT && td.cur_unit_set.find(adv->unit_id) == td.cur_unit_set.end()) {
        q_cache_item.unit_id = adv->unit_id;
        td.cur_unit_set.insert(q_cache_item.unit_id);
        CDEBUG_LOG("filter_cache_write add unit_id[%d]", adv->unit_id);
    } else if (cache_type == CACHE_FLT_IDEA) {
        q_cache_item.unit_id = adv->unit_id;
        q_cache_item.idea_id = adv->com_idea_id != 0 ? adv->com_idea_id : adv->idea_id;
        td.cur_idea_set.insert(q_cache_item.idea_id);
        CDEBUG_LOG("filter_cache_write add idea_id[%d] unit_id[%d]", 
                q_cache_item.idea_id, q_cache_item.unit_id);
    }
    td.filter_cache_write.emplace_back(q_cache_item);
    return 0;
}


char BASE_MINCPM_DICT[] = "base_mincpm_dict";
int thr_filter_new(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {

    CHECK_STAT((advlist != NULL && params != NULL),
            -1, "advlist or params is null");

    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;

    uint32_t src_id = aspreq_data.src_id[0];
    uint32_t cmatch = aspreq_data.cmatch[0];
    uint32_t trochi_index = aspreq_data.bes_stra.trochi_index;
    const char* app_sid = aspreq_data.chargelog[0].app_sid;
    const char* tu = aspreq_data.chargelog[0].tu;

    uint32_t skip_with_boost_type = PD()->global_params_conf->bes_support_pass_thr_filter();
    uint32_t skip_with_unify_rank_type = PD()->global_params_conf->bes_rank_type_limit();
    std::unordered_set<uint32_t> skip_with_mining_type;

    load_str_to_set(&skip_with_mining_type,
            PD()->global_params_conf->bes_thr_filter_pass_miningtype_list().c_str());

    uint64_t mincpm = 0;
    std::tuple<uint32_t, uint32_t, const char*> keys[] = {
        {1, trochi_index, tu},
        {1, trochi_index, app_sid},
        {1, trochi_index, "*"},
        {2, cmatch, tu},
        {2, cmatch, app_sid},
        {2, cmatch, "*"},
        {3, 0, tu},
        {3, 0, app_sid},
        {3, 0, "*"},
    };

    if (BaseMincpmDict::seek_any(keys, [&mincpm] (const auto* item) {
            mincpm = item->mincpm();
            return true;
        })) {
        CDEBUG_LOG("trochi_index[%u] cmatch[%u] appsid[%s] tu[%s] mincpm[%llu]",
                trochi_index, cmatch, app_sid, tu, mincpm);
    } else {
        CDEBUG_LOG("trochi_index[%u] cmatch[%u] appsid[%s] tu[%s] miss",
                trochi_index, cmatch, app_sid, tu);
        return 0;
    }

    for (auto iter = advlist->begin(); iter != advlist->end(); iter++) {
        advt_data_t* adv = *iter;
        if (adv == nullptr) continue;
        // 跳过逻辑
        bool skip_flag = false;

        // boost扶持
        if ((skip_with_boost_type & adv->bes_support_type_new) > 0) {
            skip_flag = true;
            CDEBUG_LOG("bes_support_v3->adv[%lu] bes_support_type_new[%u] pass filter",
                    adv->idea_id, adv->bes_support_type_new);
        }
        // 人+场景
        if ((skip_with_unify_rank_type & adv->bes_unify_rank.unify_rank_type) > 0) {
            skip_flag = true;
            CDEBUG_LOG("bes_rank_type_pass_thr_flt, adv[%llu] rank_type[%u] pass thr filter", 
                        adv->idea_id, adv->bes_unify_rank.unify_rank_type);
        }
        // 再营销
        if (skip_with_mining_type.count(adv->mining_type)) {
            skip_flag = true;
            CDEBUG_LOG("bes_thr_filter_pass_miningtype, adv[%lu] mining_type[%u], pass filter",
                        adv->unit_id, adv->mining_type);
        }

        if (skip_flag) {
            continue;
        }

        bes_multarget_pricesort_score(adv);

        CDEBUG_LOG("adv[%u] bid[%.2f] minbid[%u], cpm[%.2f] mincpm[%llu]", 
                    adv->user_id, static_cast<double>(adv->bid), adv->minbid, adv->multarget_pricesort_score, mincpm);

        double compare_value = adv->multarget_pricesort_score;

        if (g_switches_on(apply_adcpm_ratio_to_mincpm)) {
            compare_value = compare_value * adv->ad_cpm_ratio;
            CDEBUG_LOG("apply adcpm_ratio[%.2f] to mincpm, modify cpm to [%.2f]", 
                        adv->ad_cpm_ratio(), compare_value);
        }

        if (static_cast<uint64_t>(compare_value) < mincpm) {
            CDEBUG_LOG("adv[%u] cpm less then mincpm", adv->user_id);
            DEBUG_RECORD_DELETED_ADV(adv, "thr_filter");
            RECORD_ADV_MONITOR(q_ctx, adv, MINCPM_FLT_NUM, -1);

            EXPAND_ASN_DELETE_NEW(iter, advlist, MINCPM_FLT_NUM);
            continue;
        }

        if (adv->bid < adv->minbid) {
            adv->recall_for_mincpm = true;
            CDEBUG_LOG("adv[%u] bid less than minbid[%u], but cpm fit", adv->user_id, adv->minbid);

            if (g_switches_on(modify_bid_to_minbid)) {
                adv->bid = adv->minbid;
            }
        }
    }

    advlist->compact_list();
    advlist->sort(multarget_cpm_compare);

    return 0;
}

char BES_CTR_THR_DICT[] = "bes_ctr_thr_dict";
char BES_INSURE_CPM_THR_DICT[] = "bes_insure_cpm_thr_dict";
char BES_CPM_THR_DICT[] = "bes_cpm_thr_dict";
char CUID_LEVEL_ADV_TAG_BASED_THR_DICT[] = "cuid_level_adv_tag_based_thr_adj_dict";
extern char GAME_USER_SUPPORT_DICT[];
int thr_filter(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {

    CHECK_STAT((advlist != NULL && params != NULL),
            -1, "advlist or params is null");
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;

    CDEBUG_LOG("bef thr_filter adv sort by mulscore");
    
    if (!g_switches_on(disable_boost_info) && g_switches_on(boost_adv_cpm_sort)) {
        calc_boost_cpm_and_resort(advlist, q_ctx);
        boost_adv_tag_add_delta_cpm(
                advlist, params->boost_add_cpm_delta_adv_num(), params->expand_boost_add_cpm_delta_adv_num(), q_ctx);
        boost_adv_resort(advlist);
    } else {
        advlist->sort(multarget_cpm_compare); 
        advlist->print_advlist("thr_filter");
    }

    int src_id = TD(q_ctx).aspreq_data.src_id[0];
    int32_t lvl_src_id = get_src_by_run_level(q_ctx, gid, run_level);

    uint32_t rank = 1;
    
    uint32_t ocpc_adv_remain = 0;
    uint32_t ocpc_lab_adv_remain = 0;
    int minbid_ocpc_flt_num = 0;
    int minbid_ocpc_lab_flt_num = 0;
    int ctr_ocpc_flt_num = 0;
    int ctr_ocpc_lab_flt_num = 0;
    int cpm_ocpc_flt_num = 0;
    int cpm_ocpc_lab_flt_num = 0;
    int minobid_ocpc_flt_num = 0;
    int minobid_ocpc_lab_flt_num = 0;

    uint32_t program_idea_adv_remain = 0;
    int minbid_program_idea_adv_flt_num = 0;
    int ctr_program_idea_adv_flt_num = 0;
    int cpm_program_idea_adv_flt_num = 0;
    int minobid_program_idea_adv_flt_num = 0;
    
    int below_ctr_threshold_advs_num = 0;
    iterator below_ctr_threshold_adv_iter = advlist->end();
    std::srand((unsigned)time(NULL));
    std::set<uint32_t> bes_thr_filter_pass_miningtype_set;
    
    CacheItem cache_item;
    cache_item.timestamp = get_us_time();

    // 获得bes跳过thr_filter过滤插件的mining_type, 这个会配置人群再营销的mining_type, 这部分广告都会跳过过滤插件
    if (g_switches_on(bes_thr_filter_pass_miningtype)) {
        if (PD()->global_params_conf->has_bes_thr_filter_pass_miningtype_list()) {
            std::string bes_thr_filter_pass_miningtype_list = 
                PD()->global_params_conf->bes_thr_filter_pass_miningtype_list();
            bes_thr_filter_pass_miningtype_set.clear();
            parse_string_into_uint_set(bes_thr_filter_pass_miningtype_list, bes_thr_filter_pass_miningtype_set);
            CDEBUG_LOG("global_params->bes_thr_filter_pass_miningtype_set size[%u]",
                    bes_thr_filter_pass_miningtype_set.size());
        }
    }

    const uint32_t bes_support_pass_thr_filter = PD()->global_params_conf->bes_support_pass_thr_filter();
    const uint32_t bes_rank_type_limit = PD()->global_params_conf->bes_rank_type_limit();


    double user_type_cpm_thr_adjust_coe = 1.0;
    
    // read cpm_thr adjust coe by arpu_level
    if (g_switches_on(adjust_cpm_thr_by_arpu_level)) {
        read_cpm_thr_coe_based_arpu_level(q_ctx, (int)lvl_src_id);
    }

    // 根据 用户类型-流量场景-刷新场景, 调节大盘adload, cpm_thr
    if (g_switches_on(ums_add_lite_taskuser_newuser)) {
        get_user_type_cpm_thr_adjust_coe(q_ctx, user_type_cpm_thr_adjust_coe);
    }

    adv_list_t minbid_flt_advlist("minbid_flt_advlist");
 
    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        advt_data_t* adv = *iter;
        double ctr_thr = 0.0;
        double exp_ctr_thr = 0.0;
        double cpm_thr = 0.0;

        /****** bes-boost跳过过滤插件 ******/
        if ((!g_switches_on(bes_support_v3)) && g_switches_on(bes_support_v2) && 
            (bes_support_pass_thr_filter & adv->bes_support_type_new > 0)) {
            CDEBUG_LOG("adv[%lu] bes_support_type_new[%u] bes_support_pass_thr_filter[%u], pass filter",
                    adv->idea_id, adv->bes_support_type_new, bes_support_pass_thr_filter);
            iter++;
            rank++;
            continue;
        }

        if (g_switches_on(bes_support_v3) &&
                ((bes_support_pass_thr_filter & adv->bes_support_type_new) > 0)) {
            CDEBUG_LOG("bes_support_v3->adv[%lu] bes_support_type_new[%u] bes_support_pass_thr_filter[%u], pass filter",
                    adv->idea_id, adv->bes_support_type_new, bes_support_pass_thr_filter);
            iter++;
            rank++;
            continue;
        }
        /****** bes-boost跳过过滤插件 ******/


        // 针对特定的mining_type跳过过滤插件
        if (g_switches_on(bes_thr_filter_pass_miningtype)) {
            if (bes_thr_filter_pass_miningtype_set.find(adv->mining_type) != bes_thr_filter_pass_miningtype_set.end()) {
                CDEBUG_LOG("bes_thr_filter_pass_miningtype, adv[%lu] mining_type[%u], pass filter",
                        adv->unit_id, adv->mining_type);
                iter++;
                rank++;
                continue;
            } else {
                CDEBUG_LOG("bes_thr_filter_pass_miningtype, not find, goon");
            }
        }
        // 针对bes_冷启动广告跳过过滤插件
        if (g_switches_on(bes_thr_filter_pass_coldboot)) {
            if (adv->is_bes_cold_boot) {
                CDEBUG_LOG("bes_thr_filter_pass_coldboot, adv[%lu] is_bes_cold_boot[%u], pass filter",
                        adv->unit_id, adv->is_bes_cold_boot);
                iter++;
                rank++;
                continue;
            } else {
                CDEBUG_LOG("bes_thr_filter_pass_coldboot, not find, goon");
            }
        }

        // 人+场景跳过过滤插件
        if (g_switches_on(bes_unify_rank_skip_thr_filter)) {
            if (g_switches_on(enable_bes_rank_type_limit)) {
                if (adv->bes_unify_rank.unify_rank_type > 0 && 
                    ((bes_rank_type_limit & adv->bes_unify_rank.unify_rank_type) > 0)) {
                    CDEBUG_LOG("bes_rank_type_pass_thr_flt, adv[%llu] rank_type[%u] pass thr filter", 
                        adv->idea_id, adv->bes_unify_rank.unify_rank_type);
                    iter++;
                    rank++;
                    continue;
                } else {
                    CDEBUG_LOG("bes_rank_type_pass_thr_flt not find, goon");
                }
            } else {
                if (adv->bes_unify_rank.unify_rank_type > 0) {
                    CDEBUG_LOG("bes_unify_rank_pass_thr_flt, adv[%llu] rank_type[%u] pass thr filter", 
                            adv->idea_id, adv->bes_unify_rank.unify_rank_type);
                    iter++;
                    rank++;
                    continue;
                } else {
                    CDEBUG_LOG("bes_unify_rank_pass_thr_flt not find, goon");
                }
            }
        }

        /****** bes流量跳过过滤插件 ******/

        // One-click inheritance strategy, after the Tengnuo relationship is confirmed, the ad skips the thr_filter
        if (g_switches_on(enable_one_click_inherit) && is_inheritor(adv))  { 
            CDEBUG_LOG("one_click_inherit, ideaid[%lu] skip thr_filter", (*iter)->idea_id);
            iter++;
            rank++;
            continue;
        }
    
        // seek match_type for ctr_thr, cpm_thr
        {
            aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
            if (g_switches_on(bes_ctr_cpm_thr)) {
                CHECK_STAT(aspreq_data.src_num >= 1, -1, "src_num is invalid");

                uint32_t cmatch = aspreq_data.cmatch[0];
                const char* app_sid = aspreq_data.chargelog[0].app_sid;
                const char* tu = aspreq_data.chargelog[0].tu;
                uint32_t match_type = adv->match_type; 
                CDEBUG_LOG("bes ctr_cpm_thr, cmatch[%d] app_sid[%s] tu[%s] match_type[%d]", cmatch, app_sid, tu, match_type);
                const feed::feedas::new_dict::z::BesCtrThrDict::V* bes_ctr_thr_res_ptr = NULL;
                const feed::feedas::new_dict::z::BesCpmThrDict::V* bes_cpm_thr_res_ptr = NULL;

                if ((bes_ctr_thr_res_ptr = NewBesCtrThrDict::seek(
                            cmatch, app_sid, tu, match_type)) != NULL) {
                    ctr_thr = bes_ctr_thr_res_ptr->ctr_thr();
                    CDEBUG_LOG("bes_ctr_thr seek cmatch, app_sid, tu, match_type, adv[%lu], ctr_thr[%0.1f]",
                            adv->idea_id, ctr_thr);
                } else if ((bes_ctr_thr_res_ptr = NewBesCtrThrDict::seek(
                            cmatch, app_sid, tu, 0)) != NULL) {
                    ctr_thr = bes_ctr_thr_res_ptr->ctr_thr();
                    CDEBUG_LOG("bes_ctr_thr seek cmatch, app_sid, tu, adv[%lu], ctr_thr[%0.1f]",
                                adv->idea_id, ctr_thr);
                } else if ((bes_ctr_thr_res_ptr = NewBesCtrThrDict::seek(
                            cmatch, app_sid, "0", 0)) != NULL) {
                    ctr_thr = bes_ctr_thr_res_ptr->ctr_thr();
                    CDEBUG_LOG("bes_ctr_thr seek cmatch, app_sid, adv[%lu], ctr_thr[%0.1f]",
                            adv->idea_id, ctr_thr);
                } else if ((bes_ctr_thr_res_ptr = NewBesCtrThrDict::seek(
                            cmatch, "0", "0", 0)) != NULL) {
                    ctr_thr = bes_ctr_thr_res_ptr->ctr_thr();
                    CDEBUG_LOG("bes_ctr_thr seek cmatch, adv[%lu], ctr_thr[%0.1f]",
                            adv->idea_id, ctr_thr);
                } else {
                    CDEBUG_LOG("seek bes_ctr_thr dict not found");
                    ctr_thr = params->ctr_thr();
                    if (g_switches_on(exp_ctr_thr)) {
                        exp_ctr_thr = params->exp_ctr_thr();
                        CDEBUG_LOG("seek adv[%lu] seek exp_ctr_thr[%0.1f] by default",
                                adv->idea_id, exp_ctr_thr);
                    }
                }
                
                if ((bes_cpm_thr_res_ptr = NewBesCpmThrDict::seek(
                            cmatch, app_sid, tu, adv->match_type)) != NULL) {
                            cpm_thr = bes_cpm_thr_res_ptr->cpm_thr();
                            CDEBUG_LOG("bes_cpm_thr seek cmatch, app_sid, tu, match_type, adv[%lu], cpm_thr[%0.1f]",
                                    adv->idea_id, cpm_thr);
                } else if ((bes_cpm_thr_res_ptr = NewBesCpmThrDict::seek(
                            cmatch, app_sid, tu, 0)) != NULL) {
                    cpm_thr = bes_cpm_thr_res_ptr->cpm_thr();
                    CDEBUG_LOG("bes_cpm_thr seek cmatch, app_sid, tu, adv[%lu], cpm_thr[%0.1f]",
                            adv->idea_id, cpm_thr);
                } else if ((bes_cpm_thr_res_ptr = NewBesCpmThrDict::seek(
                            cmatch, app_sid, "0", 0)) != NULL) {
                    cpm_thr = bes_cpm_thr_res_ptr->cpm_thr();
                    CDEBUG_LOG("bes_cpm_thr seek cmatch, app_sid, adv[%lu], cpm_thr[%0.1f]",
                            adv->idea_id, cpm_thr);
                } else if ((bes_cpm_thr_res_ptr = NewBesCpmThrDict::seek(
                            cmatch, "0", "0", 0)) != NULL) {
                    cpm_thr = bes_cpm_thr_res_ptr->cpm_thr();
                    CDEBUG_LOG("bes_cpm_thr seek cmatch, adv[%lu], cpm_thr[%0.1f]",
                            adv->idea_id, cpm_thr);
                } else {
                    CDEBUG_LOG("seek bes_cpm_thr dict not found");
                    cpm_thr = params->cpm_thr();
                    CDEBUG_LOG("seek adv[%lu] seek cpm_thr[%0.1f] by default",
                            adv->idea_id, cpm_thr);
                }
            }
        }
        
        
        // adjust cpm_thr by arpu_level
        if (g_switches_on(adjust_cpm_thr_by_arpu_level)) {
            CDEBUG_LOG("before adjust by arpu cpm_thr[%lf]", cpm_thr);
            cpm_thr *= TD(q_ctx).cpm_thr_adjust_coe_by_arpu;
            CDEBUG_LOG("after adjust by arpu cpm_thr[%lf]", cpm_thr);
        }

        // adjust cpm_thr by user_type
        if (!g_switches_on(enable_user_type_adjust_cpm_fix) && g_switches_on(ums_add_lite_taskuser_newuser)) {
            CDEBUG_LOG("before adjust by user_type cpm_thr[%lf]", cpm_thr);
            cpm_thr *= user_type_cpm_thr_adjust_coe; 
            CDEBUG_LOG("after adjust by user_type cpm_thr[%lf]", cpm_thr);
        }

        adv->mincpm = cpm_thr;
        if (g_switches_on(exp_ctr_thr)) {
            if (adv->is_authentic_q == 0) {
                ctr_thr = exp_ctr_thr;
            }
            CDEBUG_LOG("seek adv[%lu] is_authentic[%u], ctr_thr[%0.1f], ctr[%u]",
                    adv->idea_id, adv->is_authentic_q, ctr_thr, adv->ctrq);
        }
        double cpm = adv->pricesort_q * adv->bid;
        // cpm特殊处理
        if (adv->bid_type == CPM_BID_TYPE 
                && adv->ocpm_level != FROM_OCPC_SECOND_LEVEL) {
            cpm = adv->bid * (Q_FACTOR / 10000);
            CDEBUG_LOG("cpm_adv[%lu] calc cpm[%0.1f]", adv->idea_id, cpm);
        }

        // 记录初始化cpm_thr和ctr_thr作为base_thr
        double base_cpm_thr = cpm_thr;
        double base_ctr_thr = ctr_thr;

        adv->mincpm = cpm_thr;

        double pre_ctr_thr = ctr_thr; // 保存旧值

        if (adv->delivery_status == ACCELERATE_DELIVERY) {
            if (adv->orig_ctrq< ctr_thr && adv->orig_ctrq >= ctr_thr) {
                adv->is_accelerate_successful = true;
            }
        }

        adv->minbid = (uint32_t)(adv->minbid * adv->minbid_ratio);
        ctr_thr = (uint32_t)(ctr_thr * adv->ctr_thr_ratio);
        cpm_thr = (uint32_t)(cpm_thr * adv->mincpm_ratio);
        adv->mincpm = cpm_thr;
        CDEBUG_LOG("after thr_ratio: adv[%lu] src_id[%u] "
            "minbid[%u] ctr_thr[%0.0f] mincpm[%0.0f] "
            "minbid_ratio[%0.3f] ctr_thr_ratio[%0.3f] mincpm_ratio[%0.3f] "
            "cpm_thr_ratio[%0.3f]", 
            adv->idea_id, src_id, adv->minbid, ctr_thr, cpm_thr,
            adv->minbid_ratio, adv->ctr_thr_ratio, adv->mincpm_ratio, adv->cpm_thr_ratio);

        /*start--cpm广告门槛处理逻辑*/
        if (adv->bid_type == CPM_BID_TYPE) {
			ctr_thr = params->cpm_adv_ctr_thr();
            cpm_thr = params->cpm_adv_cpm_thr();
            if (cpm_thr <= 0) {
                cpm_thr = params->cpm_adv_cpm_thr_default();
                CDEBUG_LOG("cpm_adv[%lu] use cpm_adv_cpm_thr_default[%0.0f]", 
                        adv->idea_id, cpm_thr);
            }
            adv->mincpm = cpm_thr;
            CDEBUG_LOG("after cpm_adv_abs_thr:cpm_adv[%lu] ctr_thr[%0.0f] mincpm[%0.0f]", 
                    adv->idea_id, ctr_thr, cpm_thr);
        }
        /*end--cpm广告门槛处理逻辑*/

        // trade tag based thr adj
        if (g_switches_on(user_trade_tag_based_thr_stra)){
            float ctr_ratio = 1.0;
            float cpm_ratio = 1.0;
            uint32_t trade = adv->trade1;
            if (TD(q_ctx).user_trade_tag_based_ctr_thr_ratio_map.find(trade) !=
                    TD(q_ctx).user_trade_tag_based_ctr_thr_ratio_map.end()) {
                ctr_ratio = TD(q_ctx).user_trade_tag_based_ctr_thr_ratio_map[trade];
            }
            if (TD(q_ctx).user_trade_tag_based_cpm_thr_ratio_map.find(trade) !=
                    TD(q_ctx).user_trade_tag_based_cpm_thr_ratio_map.end()) {
                cpm_ratio = TD(q_ctx).user_trade_tag_based_cpm_thr_ratio_map[trade];
            }
            ctr_ratio = (ctr_ratio < 0) ? 1 : ctr_ratio;
            cpm_ratio = (cpm_ratio < 0) ? 1 : cpm_ratio;
            if (g_switches_on(cuid_level_and_adv_tag_based_thr_adj)){
                const std::string defalut_key = "DEFAULT";
                uint32_t meg_trade2 = adv->meg_trade2;
                static const uint32_t MAX_LEN = 32;
                char trade2_str[MAX_LEN] = {0};
                snprintf(trade2_str, MAX_LEN, "%u", meg_trade2);
                uint32_t cuid_level = TD(q_ctx)._ums_advanced_user;
                const feed::feedas::new_dict::z::CuidLevelAdvTagBasedThrAdjDict::V* ratio_rlt_ptr = NULL;
                if ((ratio_rlt_ptr = NewCuidLevelAdvTagBasedThrAdjDict::seek(trade2_str,
                            cuid_level)) != NULL) {
                    ctr_ratio = ratio_rlt_ptr->ctr_ratio();
                    cpm_ratio = ratio_rlt_ptr->cpm_ratio();
                    CDEBUG_LOG("set thr according level[%u] tag[%s]",
                            cuid_level, trade2_str);
                } else if ((ratio_rlt_ptr = NewCuidLevelAdvTagBasedThrAdjDict::seek(defalut_key.c_str(), 
                                cuid_level)) != NULL) {
                    ctr_ratio = ratio_rlt_ptr->ctr_ratio();
                    cpm_ratio = ratio_rlt_ptr->cpm_ratio();
                    CDEBUG_LOG("set thr according level[%u] tag[%s]",
                            cuid_level, defalut_key.c_str());
                } else {
                    CDEBUG_LOG("can not found thr key level[%u] tag[%s] and tag[%s]",
                                cuid_level, trade2_str, defalut_key.c_str());
                }
                ctr_ratio = (ctr_ratio < 0) ? 1 : ctr_ratio;
                cpm_ratio = (cpm_ratio < 0) ? 1 : cpm_ratio;
            }
            ctr_thr = ctr_thr * ctr_ratio;
            cpm_thr = cpm_thr * cpm_ratio;
            adv->mincpm = cpm_thr;
            CDEBUG_LOG("trade[%u] ctr ratio[%.2f] cpm ratio[%.2f] "
                    "ctr_thr[%.2f] cpm_thr[%.2f]",
                    trade, ctr_ratio, cpm_ratio, ctr_thr, cpm_thr);
        }
        // end of trade tag based thr adj

        if (g_switches_on(ocpc_reshow) && adv->need_reshow) {
            ctr_thr = PD()->global_params_conf->reshow_ctr_thr();
            cpm_thr = PD()->global_params_conf->reshow_cpm_thr();
            CDEBUG_LOG("reshow adv[%lu] ctr_thr[%.2f] cpm_thr[%.2f]", adv->idea_id, ctr_thr, cpm_thr);
        }


        // 冷启动独立索引调低门槛
        if (g_switches_on(cold_boot_pv_thr_ratio_adjust) &&
                TD(q_ctx)._cold_boot_info.cold_boot_tag() == COLD_BOOT_PV) {
            float cbpv_cpm_ratio = PD()->global_params_conf->cold_boot_pv_cpm_thr_ratio();
            float cbpv_ctr_ratio = PD()->global_params_conf->cold_boot_pv_ctr_thr_ratio();
            float cbpv_minbid_ratio = PD()->global_params_conf->cold_boot_pv_minbid_thr_ratio();
            CDEBUG_LOG("ideaid[%lu] hit cold_boot_tag pv, " \
                                "cpm_thr_ratio[%.2f], ctr_thr_ratio[%.2f], minbid_ratio[%.2f]",
                             adv->idea_id, cbpv_cpm_ratio, cbpv_ctr_ratio, cbpv_minbid_ratio);
            cpm_thr = cbpv_cpm_ratio > 1e-6 ? (cpm_thr * cbpv_cpm_ratio) : cpm_thr;
            ctr_thr = cbpv_ctr_ratio > 1e-6 ? (ctr_thr * cbpv_ctr_ratio) : ctr_thr;
            adv->minbid = cbpv_minbid_ratio > 1e-6 ? (uint32_t)(adv->minbid * cbpv_minbid_ratio) : adv->minbid;
            CDEBUG_LOG("ideaid[%lu] hit cold_boot_tag set cpm_thr[%.2f], ctr_thr[%.2f], minbid[%u]",
                             adv->idea_id, cpm_thr, ctr_thr, adv->minbid);
        }

        // boost框架门槛调整
        if (g_switches_on(boost_strategy_thr_flt)) {
	        if (g_switches_on(enable_boost_unit_score) && adv->add_delta_cpm_adv) {
		        float adjust_thr_ratio = (1 + adv->boost_info.boost_unit_score) >= 1e6 ? (1 + adv->boost_info.boost_unit_score) : 1;
                cpm_thr = cpm_thr / adjust_thr_ratio;
                ctr_thr = ctr_thr / adjust_thr_ratio;
                adv->minbid = (uint32_t)(adv->minbid / adjust_thr_ratio);
                CDEBUG_LOG("idea_id[%lu] fnl boost cpm_thr[%.2f], ctr_thr[%.2f], minbid[%u]", 
                                	adv->idea_id, cpm_thr, ctr_thr, adv->minbid);
	        }	
            CDEBUG_LOG("idea_id[%lu] fnl boost cpm_thr[%.2f], ctr_thr[%.2f], minbid[%u]", 
                            adv->idea_id, cpm_thr, ctr_thr, adv->minbid);
        }

        // monitor
        ubmonitor::monitor_record_general_value(q_ctx, cpm_thr, "final_cpm_thr",
                "adload_adjust");
        ubmonitor::monitor_record_general_value(q_ctx, ctr_thr, "final_ctr_thr",
                "adload_adjust");

        // 修改ctr_thr和cpm_thr的操作在此之前
        adv->ctr_thr = ctr_thr;
        adv->cpm_thr = cpm_thr;
        adv->mincpm = adv->cpm_thr;
        CDEBUG_LOG("adv[%u] ctr_thr[%.2f] mincpm[%.2f] bid[%u] minbid[%u]",
                    adv->user_id, adv->ctr_thr, adv->mincpm, adv->bid(), adv->minbid);
        
        // update adv->minbid before this
        uint32_t adv_minbid = adv->minbid;

        // bes minbid修复,判断adv->bid >= adv->minbid * adv->bid_ratio，返回1->跳过minbid的过滤
        int hit_bes_minbid_pass = 0; 
        hit_bes_minbid_pass = bes_minbid_pass(q_ctx, params, iter);

        QCacheItem q_cache_item;
        if (g_switches_on(filter_cache_info)) {
            q_cache_item.timestamp = get_us_time();
            CDEBUG_LOG("q_cache_item timestamp[%ld]", q_cache_item.timestamp);
        }

        if (g_switches_on(iap_support_v1)) {
            if (td.iap_media_info_ptr != nullptr) {
                if (adv->bid_type != CPM_BID_TYPE && adv->ocpm_level != FROM_OCPC_SECOND_LEVEL) {
                    if (adv->iap_trade > 0 && adv->iap_level >= td.iap_media_info_ptr->skip_minbid_level() 
                            && adv->bid < adv->minbid) {
                        adv->bid = adv->minbid;
                        adv->pricesort_score = adv->pricesort_q * adv->bid;
                        adv->multarget_pricesort_score = adv->pricesort_q * adv->bid - adv->ue_loss;
                        CDEBUG_LOG("adv[%u] skip minbid");
                    }
                }
            }
        }

        if (g_switches_on(buy_sell_mvp_tadcpm)) {
            if (adv->bes_mvp_tadcpm_ptr != nullptr) {
                if (adv->bid_type != CPM_BID_TYPE && adv->ocpm_level != FROM_OCPC_SECOND_LEVEL) {
                    if (adv->roiq >= adv->bes_mvp_tadcpm_ptr->roiq_thr()
                            && adv->bid < adv->minbid) {
                        adv->bid = adv->minbid;
                        bes_multarget_pricesort_score(adv);
                        CDEBUG_LOG("adv[%u] skip minbid", adv->user_id);
                    }
                }
            }
        }

        //cpv ad filter
        if ((adv->bid_type == CPV_BID_TYPE) && (adv->bid < params->cpvminbid())){
            CDEBUG_LOG("filter adv[%lu] src_id[%u] for bid[%u] < cpvminbid[%u]",
                adv->idea_id, src_id, adv->bid(), params->cpvminbid());
            DEBUG_RECORD_DELETED_ADV(adv, "cpvminbid filter");
            RECORD_ADV_MONITOR(q_ctx, adv, MINBID_FLT_NUM, -1);
            if (g_switches_on(refresh_count_cache_minbid)) {
                cache_item.ideaid_list.emplace_back(adv->idea_id);
                cache_item.unitid_list.emplace_back(adv->unit_id);
                CDEBUG_LOG("insert adv to cache minbid, ideaid[%lu], unitid[%lu]",
                                 adv->idea_id, adv->unit_id);
            }
            if (g_switches_on(cpm_filter)) {
                CDEBUG_LOG("step1: filter_cache_write cpm filter");
                filter_cache_write(q_ctx, adv, q_cache_item);
            }
            iter = advlist->delete_adv(iter, MINBID_FLT_NUM);
        } else if ((!params->recall_advs_from_minbid_filter())
                && !(adv->bid_type == CPV_BID_TYPE) && (adv->bid < adv_minbid && !hit_bes_minbid_pass)) {  // minbid filter
            CDEBUG_LOG("filter into adv[%lu] src_id[%u] for bid[%u] < minbid[%u]",
                adv->idea_id, src_id, adv->bid(), adv_minbid);
            if (adv_minbid == adv->url_minbid) {// url_minbid filter
                CDEBUG_LOG("filter adv[%lu] src_id[%u] for bid[%u] < url_minbid[%u]",
                adv->idea_id, src_id, adv->bid(), adv->url_minbid);
                DEBUG_RECORD_DELETED_ADV(adv, "url_minbid filter");
                RECORD_ADV_MONITOR(q_ctx, adv, SRC_URL_MINBID_FLT_NUM, -1);
                if (g_switches_on(minbid_filter)) {
                     CDEBUG_LOG("step2: filter_cache_write minbid filter");
                     filter_cache_write(q_ctx, adv, q_cache_item);
                }
                iter = advlist->delete_adv(iter, SRC_URL_MINBID_FLT_NUM);
            } else {
                CDEBUG_LOG("filter adv[%lu] src_id[%u] for bid[%u] < minbid[%u]",
                    adv->idea_id, src_id, adv->bid(), adv_minbid);
                DEBUG_RECORD_DELETED_ADV(adv, "minbid filter");
                RECORD_ADV_MONITOR(q_ctx, adv, MINBID_FLT_NUM, -1);
                if (g_switches_on(refresh_count_cache_minbid)) {
                    cache_item.ideaid_list.emplace_back(adv->idea_id);
                    cache_item.unitid_list.emplace_back(adv->unit_id);
                    CDEBUG_LOG("insert adv to cache minbid, ideaid[%lu], unitid[%lu]",
                                     adv->idea_id, adv->unit_id);
                }
                if (g_switches_on(minbid_filter)) {
                    CDEBUG_LOG("step5: filter_cache_write cpm filter");
                    filter_cache_write(q_ctx, adv, q_cache_item);
                }
                // remind: 670 & 671 recall_advs_from_minbid_filter 开，实际minbid为1
                EXPAND_ASN_DELETE(iter, advlist, MINBID_FLT_NUM);
                // minbid ocpc and ocpc_lab flt statistics
                if (adv->ocpc_level == OCPC_SECOND_LEVEL && adv->bid_type == OCPC_BID_TYPE) {
                    minbid_ocpc_flt_num++;
                } 
                if (adv->match_type == MATCH_TYPE_OCPC_ANN) {
                    minbid_ocpc_lab_flt_num++;
                }
                if (g_switches_on(program_adv_filter_remain_monitor)) {
                    // minbid program idea adv flt statistics
                    if (adv->is_program_idea) {
                        minbid_program_idea_adv_flt_num++;
                    }
                }
            }
        } else if (adv->ctrq < adv->ctr_thr) {  // ctr filter
            CDEBUG_LOG("filter adv[%lu] for src_id[%u] ctr[%u] < ctr_thr[%0.1f]",
                    adv->idea_id, src_id, adv->ctrq, adv->ctr_thr);
            {
                DEBUG_RECORD_DELETED_ADV(adv, "ctr filter");
                RECORD_ADV_MONITOR(q_ctx, adv, CTR_FLT_NUM, -1);
                if (g_switches_on(ctr_filter)) {
                    CDEBUG_LOG("step7: filter_cache_write cpm filter");
                    filter_cache_write(q_ctx, adv, q_cache_item);
                }
                iter = advlist->delete_adv(iter, CTR_FLT_NUM);
            }
            // ctr ocpc and ocpc_lab flt statistics
            if (adv->ocpc_level == OCPC_SECOND_LEVEL && adv->bid_type == OCPC_BID_TYPE) {
                ctr_ocpc_flt_num++;
            } 
            if (adv->match_type == MATCH_TYPE_OCPC_ANN) {
                ctr_ocpc_lab_flt_num++;
            }
            if (g_switches_on(program_adv_filter_remain_monitor)) {
                // ctr program idea adv flt statistics
                if (adv->is_program_idea) {
                    ctr_program_idea_adv_flt_num++;
                }
            }
        } else if (cpm < adv->cpm_thr) {  // cpm filter
            CDEBUG_LOG("filter adv[%lu] for src_id[%u] ctr[%u] bid[%u] cpm[%0.1f] < cpm_thr[%0.1f]",
                   adv->idea_id, src_id, adv->ctrq, adv->bid(), cpm, adv->cpm_thr);
            bool is_need_filter = true;
            if (g_switches_on(fix_qimao_cache) && TD(q_ctx)._ls_cache_info.cache_priority == FIRST_PRIORITY) {
                float qimao_lowest_cpm_thr = 0;
                uint32_t cmatch = TD(q_ctx).aspreq_data.cmatch[0];
                const char* app_sid = TD(q_ctx).aspreq_data.chargelog[0].app_sid;
                const char* tu = TD(q_ctx).aspreq_data.chargelog[0].tu;
                const feed::feedas::new_dict::z::BesCpmThrDict::V* bes_cpm_thr_res_ptr = NULL;
                if ((bes_cpm_thr_res_ptr = BesCpmThrDict::seek(
                            cmatch, app_sid, tu, adv->match_type)) != NULL) {
                    qimao_lowest_cpm_thr = bes_cpm_thr_res_ptr->cpm_thr();
                    CDEBUG_LOG("bes_cpm_thr seek cmatch, app_sid, tu, match_type, adv[%lu], cpm_thr[%0.1f]",
                            adv->idea_id, cpm_thr);
                } else if ((bes_cpm_thr_res_ptr = BesCpmThrDict::seek(
                            cmatch, app_sid, tu, 0)) != NULL) {
                    qimao_lowest_cpm_thr = bes_cpm_thr_res_ptr->cpm_thr();
                    CDEBUG_LOG("bes_cpm_thr seek cmatch, app_sid, tu, adv[%lu], cpm_thr[%0.1f]",
                            adv->idea_id, cpm_thr);
                } else if ((bes_cpm_thr_res_ptr = BesCpmThrDict::seek(
                            cmatch, app_sid, "0", 0)) != NULL) {
                    qimao_lowest_cpm_thr = bes_cpm_thr_res_ptr->cpm_thr();
                    CDEBUG_LOG("bes_cpm_thr seek cmatch, app_sid, adv[%lu], cpm_thr[%0.1f]",
                            adv->idea_id, cpm_thr);
                } else if ((bes_cpm_thr_res_ptr = BesCpmThrDict::seek(
                            cmatch, "0", "0", 0)) != NULL) {
                    qimao_lowest_cpm_thr = bes_cpm_thr_res_ptr->cpm_thr();
                    CDEBUG_LOG("bes_cpm_thr seek cmatch, adv[%lu], cpm_thr[%0.1f]",
                            adv->idea_id, cpm_thr);
                } else {
                    CDEBUG_LOG("seek bes_cpm_thr dict not found");
                    qimao_lowest_cpm_thr = params->cpm_thr();
                    CDEBUG_LOG("seek adv[%lu] seek cpm_thr[%0.1f] by default",
                            adv->idea_id, cpm_thr);
                }
                if (cpm > qimao_lowest_cpm_thr) {
                    is_need_filter = false;
                    TD(q_ctx)._ls_cache_info.cpm_filter_idea_set.insert(adv->idea_id);
                    CDEBUG_LOG("insert cpm filter adv[%lu] by idea_id", adv->idea_id);
                }
            }
            if (is_need_filter) {
                DEBUG_RECORD_DELETED_ADV(adv, "cpm filter");
                if (g_switches_on(refresh_count_cache_mincpm)) {
                    cache_item.ideaid_list.emplace_back(adv->idea_id);
                    cache_item.unitid_list.emplace_back(adv->unit_id);
                    CDEBUG_LOG("insert adv to cache mincpm, ideaid[%lu], unitid[%lu]",
                                     adv->idea_id, adv->unit_id);
                }
                RECORD_ADV_MONITOR(q_ctx, adv, CPM_FLT_NUM, -1);
                if (g_switches_on(cpm_filter)) {
                    CDEBUG_LOG("step14: filter_cache_write cpm filter");
                    filter_cache_write(q_ctx, adv, q_cache_item);
                }
                iter = advlist->delete_adv(iter, CPM_FLT_NUM);
                // cpm ocpc and ocpc_lab flt statistics
                if (adv->ocpc_level == OCPC_SECOND_LEVEL && adv->bid_type == OCPC_BID_TYPE) {
                    cpm_ocpc_flt_num++;
                } 
                if (adv->match_type == MATCH_TYPE_OCPC_ANN) {
                    cpm_ocpc_lab_flt_num++;
                }
                if (g_switches_on(program_adv_filter_remain_monitor)) {
                    // cpm program idea adv flt statistics
                    if (adv->is_program_idea) {
                        cpm_program_idea_adv_flt_num++;
                    }
                }
            } else {
                iter++;
            }
        } else if (g_switches_on(rigq_cpm_thr) && adv->rigq > 0 &&
                   cpm < adv->rigq_mincpm_thr) { // rigq cpm filter        
            CDEBUG_LOG("filter adv[%lu] src_id[%u] for cpm[%0.1f] < rigq_mincpm_thr[%0.1f]",
                adv->idea_id, src_id, cpm, adv->rigq_mincpm_thr);
            DEBUG_RECORD_DELETED_ADV(adv, "rigq cpm filter");
            RECORD_ADV_MONITOR(q_ctx, adv, RIGQ_CPM_FLT_NUM, -1);
            if (g_switches_on(roiq_filter)) {
                CDEBUG_LOG("step17: filter_cache_write cpm filter");
                filter_cache_write(q_ctx, adv, q_cache_item);
            }
            iter = advlist->delete_adv(iter, RIGQ_CPM_FLT_NUM);
        } else {
            // 取消或降低minbid限制后，pvr会增长，但是acp下跌
            // 针对minbid完全过滤的情况，暂存minbid过滤掉的广告，若过滤之后队列为空，则从minbid队列中捞回
            if (params->recall_advs_from_minbid_filter()) {
                if (!(adv->bid_type == CPV_BID_TYPE) && (adv->bid < adv_minbid && !hit_bes_minbid_pass)) {  // minbid filter
                    CDEBUG_LOG("recall_advs_from_minbid_filter src_id[%u] adv[%lu] for bid[%u] < minbid[%u]",
                        src_id, adv->idea_id, adv->bid(), adv_minbid);
                    
                    minbid_flt_advlist.insert_adv(adv);
                    iter = advlist->remove_adv(iter);
                    continue;
                }
            }

            if (adv->ocpc_level == OCPC_SECOND_LEVEL && adv->bid_type == OCPC_BID_TYPE) {
                ocpc_adv_remain++;
            } 
            if (adv->match_type == MATCH_TYPE_OCPC_ANN) {
                ocpc_lab_adv_remain++;
            }
            if (g_switches_on(program_adv_filter_remain_monitor)) {
                if (adv->is_program_idea) {
                    program_idea_adv_remain++;
                }
            }
            iter++;
            rank++;
        }
    }

    // 剩下的广告比较少，从minbid捞回
    int recall_advs_min_thr = params->recall_advs_min_thr();
    CDEBUG_LOG("adv_list->size[%d] minbid_flt_advlist.size[%d] recall_advs_min_thr[%d]",
        advlist->size(), minbid_flt_advlist.size(), recall_advs_min_thr);
    if (advlist->size() <= recall_advs_min_thr && !(minbid_flt_advlist.empty())) {
        int recall_minbid_params_size = params->recall_minbid_params_size();
        for (int idx = 0; idx < recall_minbid_params_size; ++idx) {
            uint32_t minbid = params->recall_minbid_params(idx).minbid();
            uint32_t ocpc_minbid = params->recall_minbid_params(idx).ocpc_minbid();
            CDEBUG_LOG("minbid[%u], ocpc_minbid[%u]", minbid, ocpc_minbid);

            for (iterator iter = minbid_flt_advlist.begin(); iter != minbid_flt_advlist.end();) {
                advt_data_t* adv = *iter;
                if (adv->ocpc_level == OCPC_SECOND_LEVEL && adv->bid_type == OCPC_BID_TYPE) {
                    if (adv->bid < ocpc_minbid) {
                        ++iter;
                        continue;
                    }

                    if (g_switches_on(recall_adv_set_bid_as_minbid)) {
                        adv->minbid = adv->bid;
                        CDEBUG_LOG("ideaid[%lu] set bid[%u] as minbid", adv->idea_id, adv->bid());
                    } else {
                        adv->minbid = ocpc_minbid;
                    }

                    ++ocpc_adv_remain;
                } else {
                    if (adv->bid < minbid) {
                        ++iter;
                        continue;
                    }

                    if (g_switches_on(recall_adv_set_bid_as_minbid)) {
                        adv->minbid = adv->bid;
                        CDEBUG_LOG("ideaid[%lu] set bid[%u] as minbid", adv->idea_id, adv->bid());
                    } else {
                        adv->minbid = minbid;
                    }
                }

                CDEBUG_LOG("recall ideaid[%lu] bid[%u] minbid[%u]", adv->idea_id, adv->bid(), adv->minbid);

                advlist->insert_adv(adv);
                adv->is_recall_from_minbid_filter = true;
                iter = minbid_flt_advlist.remove_adv(iter);

                if (adv->match_type == MATCH_TYPE_OCPC_ANN) {
                    ++ocpc_lab_adv_remain;
                }

                if (g_switches_on(program_adv_filter_remain_monitor)) {
                    if (adv->is_program_idea) {
                        ++program_idea_adv_remain;
                    }
                }
            }

                
            if (params->recall_once() && !advlist->empty()) {
                CDEBUG_LOG("recall once, advlist->size[%d]", advlist->size());
                break;
            } else if (advlist->size() > recall_advs_min_thr) {
                CDEBUG_LOG("advlist->size[%d] recall_advs_min_thr[%d]", advlist->size(), recall_advs_min_thr);
                break;
            }
        }
    }

    // 删除minbid队列中的广告
    for (iterator iter = minbid_flt_advlist.begin(); iter != minbid_flt_advlist.end();) {
        advt_data_t* adv = *iter;

        CDEBUG_LOG("minbid_filter ideaid[%lu] bid[%u] minbid[%u]", adv->idea_id, adv->bid(), adv->minbid);
        DEBUG_RECORD_DELETED_ADV(adv, "minbid filter");
        RECORD_ADV_MONITOR(q_ctx, adv, MINBID_FLT_NUM, -1);
        if (g_switches_on(refresh_count_cache_minbid)) {
            cache_item.ideaid_list.emplace_back(adv->idea_id);
            cache_item.unitid_list.emplace_back(adv->unit_id);
            CDEBUG_LOG("insert adv to cache minbid, ideaid[%lu], unitid[%lu]",
                            adv->idea_id, adv->unit_id);
        }

        QCacheItem q_cache_item;
        if (g_switches_on(filter_cache_info)) {
            q_cache_item.timestamp = get_us_time();
            CDEBUG_LOG("q_cache_item timestamp[%ld]", q_cache_item.timestamp);
        }

        if (g_switches_on(minbid_filter)) {
            CDEBUG_LOG("step5: filter_cache_write cpm filter");
            filter_cache_write(q_ctx, adv, q_cache_item);
        }
        iter = minbid_flt_advlist.delete_adv(iter, MINBID_FLT_NUM);
        // minbid ocpc and ocpc_lab flt statistics
        if (adv->ocpc_level == OCPC_SECOND_LEVEL && adv->bid_type == OCPC_BID_TYPE) {
            ++minbid_ocpc_flt_num;
        } 
        if (adv->match_type == MATCH_TYPE_OCPC_ANN) {
            ++minbid_ocpc_lab_flt_num;
        }
        if (g_switches_on(program_adv_filter_remain_monitor)) {
            // minbid program idea adv flt statistics
            if (adv->is_program_idea) {
                ++minbid_program_idea_adv_flt_num;
            }
        }
    }

    if (g_switches_on(refresh_count_cache_mincpm_or_minbid)) {
        if (g_switches_on(off_cache_by_lowcpm)) {
            TD(q_ctx).cache_info.emplace_back(cache_item);
            CDEBUG_LOG("append new cache info into redis");
        } else {
            size_t cache_info_size = TD(q_ctx).cache_info.size();
            //将新cache的ad添加到TD(q_ctx).cache_info[-1]
            if (cache_info_size == 0) {
                TD(q_ctx).cache_info.emplace_back(cache_item);
                CDEBUG_LOG("append new cache info into redis");
            } else {
                CacheItem& last_item = TD(q_ctx).cache_info[cache_info_size - 1];
                for (std::list<uint64_t>::iterator it = cache_item.ideaid_list.begin();
                     it != cache_item.ideaid_list.end(); ++it) {
                    last_item.ideaid_list.emplace_back(*it);
                }

                for (std::list<uint64_t>::iterator it = cache_item.unitid_list.begin();
                     it != cache_item.unitid_list.end(); ++it) {
                    last_item.unitid_list.emplace_back(*it);
                }
                CDEBUG_LOG("merge new cache info into redis");
            }
        }
    }

    int cpm_ocpc_adv_remain_num = ocpc_adv_remain;
    int cpm_ocpc_lab_adv_remain_num = ocpc_lab_adv_remain;
    int ctr_ocpc_adv_remain_num = ocpc_adv_remain + cpm_ocpc_flt_num;
    int ctr_ocpc_lab_adv_remain_num = ocpc_lab_adv_remain + cpm_ocpc_lab_flt_num;
    int minbid_ocpc_adv_remain_num = ocpc_adv_remain + cpm_ocpc_flt_num + ctr_ocpc_flt_num;
    int minbid_ocpc_lab_adv_remain_num = ocpc_lab_adv_remain + cpm_ocpc_lab_flt_num + ctr_ocpc_lab_flt_num;

    TD(q_ctx).ocpc_adv_remain_statistics[MINBID_FLT_REMAIN_NUM][OCPC_REMAIN] += minbid_ocpc_adv_remain_num;
    TD(q_ctx).ocpc_adv_remain_statistics[MINBID_FLT_REMAIN_NUM][OCPC_LAB_REMAIN] += minbid_ocpc_lab_adv_remain_num;
    TD(q_ctx).ocpc_adv_remain_statistics[CTR_FLT_REMAIN_NUM][OCPC_REMAIN] += ctr_ocpc_adv_remain_num;
    TD(q_ctx).ocpc_adv_remain_statistics[CTR_FLT_REMAIN_NUM][OCPC_LAB_REMAIN] += ctr_ocpc_lab_adv_remain_num;
    TD(q_ctx).ocpc_adv_remain_statistics[CPM_FLT_REMAIN_NUM][OCPC_REMAIN] += cpm_ocpc_adv_remain_num;
    TD(q_ctx).ocpc_adv_remain_statistics[CPM_FLT_REMAIN_NUM][OCPC_LAB_REMAIN] += cpm_ocpc_lab_adv_remain_num;
    TD(q_ctx).ocpc_adv_remain_statistics[MINOBID_FLT_REMAIN_NUM][OCPC_REMAIN] += minobid_ocpc_flt_num;
    TD(q_ctx).ocpc_adv_remain_statistics[MINOBID_FLT_REMAIN_NUM][OCPC_LAB_REMAIN] += minobid_ocpc_lab_flt_num;

    if (g_switches_on(program_adv_filter_remain_monitor)) {
        int cpm_program_idea_adv_remain_num = program_idea_adv_remain;
        int ctr_program_idea_adv_remain_num = program_idea_adv_remain + cpm_program_idea_adv_flt_num;
        int minbid_program_idea_adv_remain_num = program_idea_adv_remain + cpm_program_idea_adv_flt_num + ctr_program_idea_adv_flt_num;
        TD(q_ctx).ocpc_adv_remain_statistics[MINBID_FLT_REMAIN_NUM][PROGRAM_IDEA_REMAIN] += minbid_program_idea_adv_remain_num;
        TD(q_ctx).ocpc_adv_remain_statistics[CTR_FLT_REMAIN_NUM][PROGRAM_IDEA_REMAIN] += ctr_program_idea_adv_remain_num;
        TD(q_ctx).ocpc_adv_remain_statistics[CPM_FLT_REMAIN_NUM][PROGRAM_IDEA_REMAIN] += cpm_program_idea_adv_remain_num;
        TD(q_ctx).ocpc_adv_remain_statistics[MINOBID_FLT_REMAIN_NUM][PROGRAM_IDEA_REMAIN] += minobid_program_idea_adv_flt_num;
    }
    return 0;
}

int as_sort_advlist_cal(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((q_ctx != NULL), -1, "invalid q_ctx");
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    CHECK_STAT((params != NULL), -1, "params is null"); 
    ThreadData& td = TD(q_ctx);
    baidu::feedas::bes_near_line_pblog::BesNearLinePblog* as_sort_advlist_ptr = td.as_sort_advlist_pblog;
    if (params == NULL) {
        CWARNING_LOG("params is null");
        return -1;
    }
    uint32_t sort_advlist_truncate_num = params->sort_advlist_truncate_num();
    int adv_rank = 0;
    CDEBUG_LOG("as_sort_adv start.");
    if (sort_advlist_truncate_num > 0) {
        for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
            advt_data_t* adv = *iter;
            if (!adv) {
                continue;
            }
            baidu::feedas::bes_near_line_pblog::NearLineAdv* add_adv = as_sort_advlist_ptr->add_near_line_adv();
            add_adv->set_user_id(adv->user_id);
            add_adv->set_plan_id(adv->plan_id);
            add_adv->set_unit_id(adv->unit_id);
            add_adv->set_idea_id(adv->idea_id);
            add_adv->set_ctrq(adv->ctrq);
            add_adv->set_roiq(adv->roiq);
            add_adv->set_bid(adv->bid);
            add_adv->set_ad_cpm(adv->multarget_pricesort_score);
            add_adv->set_rank(adv_rank);
            adv_rank++;
            if (adv_rank == sort_advlist_truncate_num) {
                break;
            }
        }
        CDEBUG_LOG("ori_adv_num=%u, sort_advlist_count=%u, sort_advlist_truncate_num=%u", 
                advlist->size(), adv_rank, sort_advlist_truncate_num);
    }
    return 0;
}

int write_advs_2_redis(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {

    if (!FLAGS_new_nl_platform){
        CDEBUG_LOG("write_advs_2_redis plugin is NOT execute");
        return 0;
    }
    CHECK_STAT((advlist != NULL), -1, "write_advs_2_redis, advlist is null");

    ThreadData& td = TD(q_ctx);

    CHECK_STAT((td._write_handler != NULL), -1, "write_advs_2_redis, td._write_handler is null");

    auto& nl_conf = bes::nearline::StraManager<bes::nearline::NLHandler<NearlineRedisWriter>>::instance().get_nl_stra_conf();
    auto stra_conf_size = nl_conf->stra_confs_size();
    CHECK_STAT((stra_conf_size != 0), -1, "write_advs_2_redis, nl_conf stra_confs_size is 0");

    NearlineRedisWriter fl(q_ctx, advlist);
    fl.reserve();
    fl.process_nearline_advitems();
    std::vector<bool> write_succeed_symbols;
    write_succeed_symbols.resize(stra_conf_size);
    for(auto stra_idx = 0; stra_idx < stra_conf_size; ++stra_idx) {
        auto& stra_conf = nl_conf->stra_confs(stra_idx);
        if (stra_conf.stra_type() != bes::nearline::NEARLINE_ADV_DATA) {
            continue;
        }
        int ret = td._write_handler->nl_flow_admit_single_stra(stra_idx, fl);
        if (ret != 0) {
        } else {
            if (td._write_handler->nl_write_nearline_device_result_single_stra(stra_idx, fl) < 0) {
                CWARNING_LOG("write_handler.nl_write_nearline_device_result_single_stra failed, stra_idx:[%u], stra_type:[%u]",
                                  stra_idx, stra_conf.stra_type());
            } else {
                write_succeed_symbols[stra_idx] = true;
                td.nl_write_2_redis_count = fl.get_write_redis_adv_size();
            }
        }
    }
    fl.clear();
    
    for(auto stra_idx = 0; stra_idx < stra_conf_size; ++stra_idx) {
        if (write_succeed_symbols[stra_idx]) {
            {
                im::gst::QueryEnvCaptureGuard g;
                td._write_handler->join(stra_idx);
            }

            if (td._write_handler->is_failed(stra_idx) || td._write_handler->is_nil(stra_idx)) {
                CWARNING_LOG("join failed");
            }
        }
    }

    return 0;
}

int roi_status_filter(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    if (g_switches_on(roi_status_admit_on)){
        return 0;
    }
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    
    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        advt_data_t* adv = *iter;
        if ((params->support_accelerate_delivery() == 1)
                && (adv->delivery_status == ACCELERATE_DELIVERY)) {
            if (adv->roi_status & IDEA_ROI_FLT_STATUS
                    || adv->roi_status & UNIT_ROI_FLT_STATUS
                    || adv->roi_status & PLAN_ROI_FLT_STATUS
                    || adv->roi_status & USER_ROI_FLT_STATUS) {
                adv->is_accelerate_successful = true;
            }
            CDEBUG_LOG("skip filter adv[%lu] for roi_status[%u] delivery_status[%u]",
                    adv->idea_id, adv->roi_status, adv->delivery_status);
            iter++;
            continue;
        }

        if (adv->roi_status & IDEA_ROI_FLT_STATUS) {
            CDEBUG_LOG("filter adv[%lu] for roi_status[%u] idea_id[%lu]",
                    adv->idea_id, adv->roi_status, adv->idea_id);
            DEBUG_RECORD_DELETED_ADV(adv, "ideaid roi filter");
            RECORD_ADV_MONITOR(q_ctx, adv, IDEA_ROI_FLT_NUM, -1);
            iter = advlist->delete_adv(iter, IDEA_ROI_FLT_NUM);
        } else if (adv->roi_status & UNIT_ROI_FLT_STATUS) {
            CDEBUG_LOG("filter adv[%lu] for roi_status[%u] unit_id[%lu]",
                    adv->idea_id, adv->roi_status, adv->unit_id);
            DEBUG_RECORD_DELETED_ADV(adv, "unitid roi filter");
            RECORD_ADV_MONITOR(q_ctx, adv, UNIT_ROI_FLT_NUM, -1);
            iter = advlist->delete_adv(iter, UNIT_ROI_FLT_NUM);
        } else if (adv->roi_status & PLAN_ROI_FLT_STATUS) {
            CDEBUG_LOG("filter adv[%lu] for roi_status[%u] plan_id[%lu]",
                    adv->idea_id, adv->roi_status, adv->plan_id);
            DEBUG_RECORD_DELETED_ADV(adv, "planid roi filter");
            RECORD_ADV_MONITOR(q_ctx, adv, PLAN_ROI_FLT_NUM, -1);
            iter = advlist->delete_adv(iter, PLAN_ROI_FLT_NUM);
        } else if (adv->roi_status & USER_ROI_FLT_STATUS) {
            CDEBUG_LOG("filter adv[%lu] for roi_status[%u] user_id[%u]",
                    adv->idea_id, adv->roi_status, adv->user_id);
            DEBUG_RECORD_DELETED_ADV(adv, "userid roi filter");
            RECORD_ADV_MONITOR(q_ctx, adv, USER_ROI_FLT_NUM, -1);
            iter = advlist->delete_adv(iter, USER_ROI_FLT_NUM);
        } else {
            CDEBUG_LOG("no filter adv[%lu] for roi_status[%u] idea_id[%lu]",
                    adv->idea_id, adv->roi_status, adv->idea_id);
            iter++;
        }
    }
    return 0;
}
int roiq_thrd_filter(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        advt_data_t* adv = *iter;
        CDEBUG_LOG("roiq_thrd: adv[%lu], roiq_thrd[%u], roiq[%u]",
                adv->idea_id, adv->roiq_thrd, adv->roiq);
        if (adv->roiq < adv->roiq_thrd) {
            if ((params->support_accelerate_delivery() == 1)
                    && (adv->delivery_status == ACCELERATE_DELIVERY)) {
                CDEBUG_LOG("skip filter adv[%lu] for roiq_thrd[%u] "
                        "roiq[%u] delivery_status[%u]",
                        adv->idea_id, adv->roiq_thrd, adv->roiq, adv->delivery_status);
                adv->is_accelerate_successful = true;
                iter++;
                continue;
            } else {
                CDEBUG_LOG("filter adv[%lu] for roiq_thrd[%u] roiq[%u]",
                        adv->idea_id, adv->roiq_thrd, adv->roiq);
                DEBUG_RECORD_DELETED_ADV(adv, "ideaid roiq thrd filter");
                RECORD_ADV_MONITOR(q_ctx, adv, ROIQ_THRD_FLT_NUM, -1);
                iter = advlist->delete_adv(iter, ROIQ_THRD_FLT_NUM);
                continue;
            }
        }
        ++iter;
    }
    return 0;
}


bool pic3_transform_allowed_by_user(advt_data_t* adv) {
    if (adv == NULL) {
        return false;
    }

    bool allowed = true;    
    if (g_switches_on(pic3_transform_full_flow)) {
        allowed = (bool)adv->pic3_transform_allowed;
        CDEBUG_LOG("now pic3 transform is full flow");
    }

    if (g_switches_on(pic3_transform_part_flow)) {
        if (adv->pic3_pic1_whitelist_status) {
            allowed = (bool)adv->pic3_transform_allowed;
        }
        CDEBUG_LOG("now pic3 transform is partial flow");
    }

    CDEBUG_LOG("adv[%lu] pic3 transform allowed status:[%u]",
            adv->idea_id, adv->pic3_transform_allowed);
    
    return allowed;
}

bool is_pic3_blacklist_can_peitu(advt_data_t* adv_data) {
    if (adv_data == NULL) {
        CWARNING_LOG("adv data is null");
        return false;
    }
    
    if (adv_data->andersen_status == 0) {
        CDEBUG_LOG("user not allowed peitu");
        return false;
    }
    
    if (adv_data->pic3_pic1_peitu_status == 0) {
        CDEBUG_LOG("ideaid not has peitu");
        return false;
    }
    
    CDEBUG_LOG("adv[%lu] pic3 can peitu", adv_data->idea_id);
    return true;
}

// 样式处理
int process_3pic_1pic(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((advlist != NULL), -1, "advlist is null");

    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        advt_data_t* adv = *iter;

        // 开关打开，则策略后移
        //命中黑名单，从当前广告队列中删除该广告
        if (adv->mt_id == SB_WAP_MULTI_PIC_STYLENO &&
                adv->pic3_pic1_blacklist_status == 1) {
            if (is_pic3_blacklist_can_peitu(adv)) {
                CDEBUG_LOG("adv[%lu] has peitu, not del adv", adv->idea_id);
                iter++;            
            } else {
                CDEBUG_LOG("adv[%lu] hit blacklist", adv->idea_id);
                DEBUG_RECORD_DELETED_ADV((*iter), "hit blacklist");
                RECORD_ADV_MONITOR(q_ctx, *iter, PROCESS_MT_3_TO_1_FLT_NUM, -1);
                iter = advlist->delete_adv(iter, PROCESS_MT_3_TO_1_FLT_NUM);
            }
        //check whether transform pic3 is not allowed by user
        } else if (g_switches_on(magic_is_open) &&
                adv->mt_id == SB_WAP_MULTI_PIC_STYLENO &&
                params->magic_is_open() &&
                !pic3_transform_allowed_by_user(adv)) {
            CDEBUG_LOG("adv[%lu] transform isn't allowed by user", adv->idea_id);
            DEBUG_RECORD_DELETED_ADV((*iter), "3pic transform isn't allowed by user");
            RECORD_ADV_MONITOR(q_ctx, *iter, PROCESS_MT_3_TO_1_FLT_NUM, -1);
            iter = advlist->delete_adv(iter, PROCESS_MT_3_TO_1_FLT_NUM);
        } else if (FLAGS_program_idea && g_switches_on(program_idea)) {
            
            //防止程序化的套图被三转单
            if ((adv->is_program_idea || adv->is_program_idea_to_normal || (g_switches_on(prog_super_framework) && adv->is_prog_adv)) //是程序化idea 
                    && adv->is_picture_set ) { 
                CDEBUG_LOG("program idea[%lu] transform isn't allowed", adv->idea_id);
                DEBUG_RECORD_DELETED_ADV((*iter), "program idea[%lu] transform isn't allowed");
                RECORD_ADV_MONITOR(q_ctx, *iter, PROGRAM_IDEA_SET_FLT_NUM, -1);
                iter = advlist->delete_adv(iter, PROGRAM_IDEA_SET_FLT_NUM);
            } else {
                iter++;
            }
        
        } else{
            iter++;
        }
    }
    return 0;
}

// pic3 to big pic
int process_3pic_big_pic(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    
    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        advt_data_t* adv = *iter;

        // mt transfer at  post process
        // black_list 
        if (adv->mt_id == SB_WAP_MULTI_PIC_STYLENO &&
                adv->pic3_pic1_blacklist_status == 1) {
            CDEBUG_LOG("adv[%lu] hit blacklist", adv->idea_id);
            DEBUG_RECORD_DELETED_ADV((*iter), "hit blacklist");
            RECORD_ADV_MONITOR(q_ctx, *iter, PROCESS_MT_3_TO_1_FLT_NUM, -1);
            iter = advlist->delete_adv(iter, PROCESS_MT_3_TO_1_FLT_NUM);
        //check pic3 to pic big is ready
        } else if (g_switches_on(pic3_to_big_pic_new) &&
                adv->mt_id == SB_WAP_MULTI_PIC_STYLENO && 
                adv->pic3_pic_big_status == 0) {
            CDEBUG_LOG("adv[%lu] big pic url is not ready, del", adv->idea_id);
            DEBUG_RECORD_DELETED_ADV((*iter), "big pic is not ready");
            RECORD_ADV_MONITOR(q_ctx, *iter, PROCESS_MT_3_TO_1_FLT_NUM, -1);
            iter = advlist->delete_adv(iter, PROCESS_MT_3_TO_1_FLT_NUM);
        //check whether transform pic3 is not allowed by user
        } else if (g_switches_on(magic_is_open) &&
                adv->mt_id == SB_WAP_MULTI_PIC_STYLENO &&
                params->magic_is_open() &&
                !pic3_transform_allowed_by_user(adv)) {
            CDEBUG_LOG("adv[%lu] transform isn't allowed by user", adv->idea_id);
            DEBUG_RECORD_DELETED_ADV((*iter), "3pic transform isn't allowed by user");
            RECORD_ADV_MONITOR(q_ctx, *iter, PROCESS_MT_3_TO_1_FLT_NUM, -1);
            iter = advlist->delete_adv(iter, PROCESS_MT_3_TO_1_FLT_NUM);
        } else if (FLAGS_program_idea && g_switches_on(program_idea)) {
            // 跳过程序化创意的三转大
            if ((adv->is_program_idea || adv->is_program_idea_to_normal || 
                        (g_switches_on(prog_super_framework) && adv->is_prog_adv))) {
                bool is_del = false;
                if (g_switches_on(refix_del_big_pic) &&
                        (adv->mt_id == SB_WAP_MULTI_PIC_STYLENO ||
                         adv->mt_id == APP_DOWNLOAD_MULTI_PIC_STYLENO)) {
                    CDEBUG_LOG("program mt_id is multi_pic[%u], del!", adv->mt_id);
                    is_del = true;
                } else if (!g_switches_on(refix_del_big_pic) &&
                    (adv->mt_id == SB_WAP_BIG_PIC_STYLENO ||
                    adv->mt_id == APP_DOWNLOAD_LARGE_PIC_STYLENO)) {
                    is_del = true;
                }
                if (is_del) {
                    CDEBUG_LOG("program idea[%lu] transform isn't allowed", adv->idea_id);
                    DEBUG_RECORD_DELETED_ADV((*iter), "program idea[%lu] transform isn't allowed");
                    RECORD_ADV_MONITOR(q_ctx, *iter, PROGRAM_IDEA_BIG_FLT_NUM, -1);
                    iter = advlist->delete_adv(iter, PROGRAM_IDEA_BIG_FLT_NUM);
                } else {
                    iter++;
                }
            } else {
                iter++;
            }
        } else{
            iter++;
        }
    }
    return 0;
}

// bes 判断媒体请求白名单(mt_white_list)是否有多图(3176)
bool bes_mtw_has_multipic(QueryContext* q_ctx) {

    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");

    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;

    for (size_t i = 0; i < aspreq_data.mt_whitelist.size(); i++) {
        if (aspreq_data.mt_whitelist[i] == SB_WAP_MULTI_PIC_STYLENO) {
            CDEBUG_LOG("bes has SB_WAP_MULTI_PIC_STYLENO [%u], no need tranfer", aspreq_data.mt_whitelist[i]);
            return true;
        }
    }
    return false;
}

// bes 判断媒体请求白名单(mt_white_list)是否有单图(3177)
bool bes_mtw_has_singlepic(QueryContext* q_ctx) {
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    for (size_t i = 0; i < aspreq_data.mt_whitelist.size(); i++) {
        if (aspreq_data.mt_whitelist[i] == SB_WAP_SINGLE_PIC_STYLENO) {
            CDEBUG_LOG("bes mt_white_list has single pic -> SB_WAP_SINGLE_PIC_STYLENO[%u]",
                    aspreq_data.mt_whitelist[i]);
            return true;
        }
    }
    return false;
}



// bes 三图转单图样式处理插件
int bes_process_3pic_1pic(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((advlist != NULL), -1, "advlist is null");

    // 当请求不是bes请求 或 媒体物料白名单包含多图，屏蔽该插件
    if (bes_mtw_has_multipic(q_ctx)) {
        return 0;
    }

    // 当打开开关时，函数会判断媒体请求白名单是否有单图，如果没有单图，则会过滤所有的三图物料(不做三图转单图)
    bool bes_mtw_has_single_pic = false;
    if (bes_mtw_has_singlepic(q_ctx)) {
        CDEBUG_LOG("DYNC_bes_3pic_1pic_filter_fix is on");
        bes_mtw_has_single_pic = true;
    }

    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        advt_data_t* adv = *iter;
        //命中黑名单，从当前广告队列中删除该广告
        if (adv->mt_id == SB_WAP_MULTI_PIC_STYLENO &&
                adv->pic3_pic1_blacklist_status == 1) {
            if (is_pic3_blacklist_can_peitu(adv)) {
                CDEBUG_LOG("adv[%lu] has peitu, not del adv", adv->idea_id);
                iter++;            
            } else {
                CDEBUG_LOG("adv[%lu] hit blacklist", adv->idea_id);
                DEBUG_RECORD_DELETED_ADV((*iter), "hit blacklist");
                RECORD_ADV_MONITOR(q_ctx, *iter, PROCESS_MT_3_TO_1_FLT_NUM, -1);
                iter = advlist->delete_adv(iter, PROCESS_MT_3_TO_1_FLT_NUM);
            }
        // 判断如果媒体请求物料白名单没有单图时，且确认不做三图转大图，将三图物料全部过滤
        } else if (adv->mt_id == SB_WAP_MULTI_PIC_STYLENO &&
                !bes_mtw_has_single_pic) {
            CDEBUG_LOG("adv[%lu] mt[%u] bes_mtw_has_single_pic[%u]",
                    adv->idea_id, adv->mt_id, bes_mtw_has_single_pic);
            DEBUG_RECORD_DELETED_ADV((*iter), "bes mt_whitelist haven't 3177(SB_WAP_SINGLE_PIC_STYLENO)");
            RECORD_ADV_MONITOR(q_ctx, *iter, PROCESS_MT_3_TO_1_FLT_NUM, -1);
            iter = advlist->delete_adv(iter, PROCESS_MT_3_TO_1_FLT_NUM);
        //check whether transform pic3 is not allowed by user
        } else if (g_switches_on(magic_is_open) &&
                adv->mt_id == SB_WAP_MULTI_PIC_STYLENO &&
                params->magic_is_open() &&
                !pic3_transform_allowed_by_user(adv)) {
            CDEBUG_LOG("adv[%lu] transform isn't allowed by user", adv->idea_id);
            DEBUG_RECORD_DELETED_ADV((*iter), "3pic transform isn't allowed by user");
            RECORD_ADV_MONITOR(q_ctx, *iter, PROCESS_MT_3_TO_1_FLT_NUM, -1);
            iter = advlist->delete_adv(iter, PROCESS_MT_3_TO_1_FLT_NUM);
        } else if (FLAGS_program_idea && g_switches_on(program_idea)) {
            //防止程序化的套图被三转单
            if ((adv->is_program_idea || adv->is_program_idea_to_normal || 
                        (g_switches_on(prog_super_framework) && adv->is_prog_adv)) && 
                    adv->is_picture_set ) { 
                CDEBUG_LOG("program idea[%lu] transform isn't allowed", adv->idea_id);
                DEBUG_RECORD_DELETED_ADV((*iter), "program idea[%lu] transform isn't allowed");
                RECORD_ADV_MONITOR(q_ctx, *iter, PROGRAM_IDEA_SET_FLT_NUM, -1);
                iter = advlist->delete_adv(iter, PROGRAM_IDEA_SET_FLT_NUM);
            } else {
                iter++;
            }
        } else{
            iter++;
        }
    }
    return 0;
}



int bes_mt_transform_filter(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {

    CHECK_STAT(q_ctx != NULL, -1, "invalid q_ctx");
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    CDEBUG_LOG("bes_mt_transform filter");

    ThreadData& td = TD(q_ctx);
    int src_id = td.aspreq_data.src_id[0];
    bool is_pa_not_skip_bes_mt_trans = false;
    const std::string& pa_not_skip_bes_mt_trans_srcids = PD()->global_params_conf->pa_not_skip_bes_mt_trans_srcids();
    if (g_switches_on(pa_not_skip_bes_mt_trans)) {
        is_pa_not_skip_bes_mt_trans = is_src_in_config(pa_not_skip_bes_mt_trans_srcids, src_id);
    }
    
    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        advt_data_t* adv = *iter;
        if (g_switches_on(bes_mt_trans_update)) {
            if (!adv->bes_trans_skip_mt_witelist && is_mt_in_config(TD(q_ctx).aspreq_data.mt_whitelist_new, adv->mt_id)) {
                iter++;
                continue;
            } else if (g_switches_on(bes_mt_trans_skip_shantou_shichang) && adv->ad_type == PA_PRODUCT_AD_TYPE) {
                if (adv->bes_trans_skip_mt_witelist && is_pa_not_skip_bes_mt_trans) {
                    CDEBUG_LOG("adv[%llu] ad_type[%d] not skip bes mt trans", adv->idea_id, adv->ad_type);
                } else {
                    CDEBUG_LOG("mt_trans skip shantou shichang for adv[%llu]", adv->idea_id);
                    iter++;
                    continue;
                }
            } else {
                CDEBUG_LOG("skip mt whitelist for adv[%lu]", adv->idea_id);
            }
        } else {
            if (is_mt_in_config(TD(q_ctx).aspreq_data.mt_whitelist_new, adv->mt_id)) {
                iter++;
                continue;
            }
        }
        if (adv->bes_mt_transform_candidate.size() == 0) {
            DEBUG_RECORD_DELETED_ADV((*iter), "bes mt trans filter");
            RECORD_ADV_MONITOR(q_ctx, *iter, BES_MT_TRANS_FLT_NUM, -1);
            iter = advlist->delete_adv(iter, BES_MT_TRANS_FLT_NUM);
            continue;
        }
        iter++;
    }
    return 0;
}

int openscreen_mt_transform_filter(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* /*params*/,
        adv_list_t* advlist,
        void* /*extra_params*/, int run_level) {
    
    CHECK_STAT(q_ctx != NULL, -1, "invalid q_ctx");
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    CDEBUG_LOG("openscreen_mt_transform filter");

    // if src_id=1244 but place_id is not topview, then skip openscreen_mt_transform_filter
    if (g_switches_on(topview_add_pic_mt)) {
        uint32_t src_id = get_src_by_run_level(q_ctx, gid, run_level);
        std::string topview_floor_ctrl_srcids = PD()->global_params_conf->topview_floor_ctrl_srcids();
        if(is_src_in_config(topview_floor_ctrl_srcids, src_id) && !TD(q_ctx).aspreq_data.is_topview_placeid) {
            CDEBUG_LOG("srcid[%u] place_id[%s] is not topview, skip openscreen_mt_transform_filter", 
                src_id, TD(q_ctx).aspreq_data.place_id);
            return 0;
        }
    }
        
    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        if ((*iter)->openscreen_mt_transform_flag == 0) {
            if ((*iter)->openscreen_mt_type != 0) {
                iter++;
                continue;
            }
        }
        // Filter when image url is empty, or video url is empty, or mt_id,width,height is 0
        std::string pic_url = (*iter)->openscreen_mt_transform_candidate.pic_url;
        std::string video_url = (*iter)->openscreen_mt_transform_candidate.video_url;
        uint32_t mt_id = (*iter)->openscreen_mt_transform_candidate.mt_id;
        uint32_t pic_width = (*iter)->openscreen_mt_transform_candidate.pic_width;
        uint32_t pic_height = (*iter)->openscreen_mt_transform_candidate.pic_height;
        uint32_t openscreen_mt_type = (*iter)->openscreen_mt_transform_candidate.openscreen_mt_type;
        if (pic_url == "" || pic_url == "-" || mt_id == 0 || pic_width == 0 || pic_height == 0 
                    || (openscreen_mt_type == OPENSCREEN_VIDEO_TYPE && (video_url == "" || video_url == "-"))) {
            DEBUG_RECORD_DELETED_ADV((*iter), "openscreen mt trans filter");
            RECORD_ADV_MONITOR(q_ctx, *iter, OPENSCREEN_MT_TRANS_FLT_NUM, -1);
            iter = advlist->delete_adv(iter, OPENSCREEN_MT_TRANS_FLT_NUM);
            continue;
        }
        if (g_switches_on(topview_add_pic_mt) && TD(q_ctx).aspreq_data.is_topview_placeid) {
            if (pic_width > pic_height) {
                CDEBUG_LOG("topview ideaid[%lu] mt transform failed by width[%u]>height[%u]",
                        (*iter)->idea_id, pic_width, pic_height);
                DEBUG_RECORD_DELETED_ADV((*iter), "openscreen mt trans filter");
                RECORD_ADV_MONITOR(q_ctx, *iter, OPENSCREEN_MT_TRANS_FLT_NUM, -1);
                iter = advlist->delete_adv(iter, OPENSCREEN_MT_TRANS_FLT_NUM);
                continue;
            }
        }
        iter++;
    }
    return 0;
}


int bes_feeddnnbesq_request_status_filter(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {

    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    CDEBUG_LOG("bes_feeddnnbesq_request_status filter");

    bool bes_feeddnnbesq_request_succ = false;
    (void) gid;
    (void) params;
    (void) extra_params;
    (void) run_level; 
    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        advt_data_t* adv = *iter;
        if (adv->is_bes_request_feeddnnbesq_succ) {
            bes_feeddnnbesq_request_succ = true;
            break;
        }
        iter++;
    }
    if (!bes_feeddnnbesq_request_succ) {
        return 0;
    }
    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        advt_data_t* adv = *iter;
        
        if (!adv->is_bes_request_feeddnnbesq_succ) {
            CDEBUG_LOG("adv[%lu] is filtered for requesting feeddnnbesq failed", adv->idea_id);
            DEBUG_RECORD_DELETED_ADV((*iter), "bes_feeddnnbesq_request_status filter");
            RECORD_ADV_MONITOR(q_ctx, *iter, BES_FEEDDNNBESQ_REQUEST_STATUS_FLT_NUM, -1);
            iter = advlist->delete_adv(iter, BES_FEEDDNNBESQ_REQUEST_STATUS_FLT_NUM);
            continue;
        }
        iter++;
    }

    return 0;
}



int pic_transfer_filter(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((advlist != NULL), -1, "advlist is null");

    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        advt_data_t* adv = *iter;
        if (adv->hit_pic_transfer_blacklist) {
            DEBUG_RECORD_DELETED_ADV(adv, "pic transfer");
            RECORD_ADV_MONITOR(q_ctx, adv, PIC_TRANSFER_FLT_NUM, -1);
            iter = advlist->delete_adv(iter, PIC_TRANSFER_FLT_NUM);
            CDEBUG_LOG("filter adv[%lu] for hit pic transfer blacklist", adv->idea_id);
            continue;
        }
        iter++;
    }
    return 0;
}

//根据src返回程序化竖版视频封面帧替换时查找的key
int get_program_title_id_by_frame_replace_type_in_adv(
        QueryContext* q_ctx,
        advt_data_t* adv,
        uint64_t& program_title_id) {
    CHECK_STAT(q_ctx != NULL, -1, "invalid q_ctx");
    CHECK_STAT(adv != NULL, -1, "adv is NULL");

    ThreadData& td = TD(q_ctx);
    uint32_t prog_poster_replace_type = td.program_poster_replace_type;
    switch (prog_poster_replace_type) {
        case VERTICAL_VIDEO_VERTICAL_TO_HORIZON:
            program_title_id = adv->program_title_id;
            break;
        case VERTICAL_VIDEO_VERTICAL_TO_SQUARE:
            program_title_id = VERTICAL_VIDEO_FRAME_TO_SQUARE_PROG_TITLE_ID;
            break;
        default:
            program_title_id = 0;
            break;
    }
    CDEBUG_LOG("cur prog_poster_replace_type[%u] and prog_poster_replace_program_title_id[%lu] in filter",
            prog_poster_replace_type, program_title_id);

    return 0;
}

extern char PROGRAM_IDEA_VIDEO_MT_POSTER_EXT_DICT[];
int prog_vertical_video_frame_replace(
        QueryContext* q_ctx,
        adv_list_t* advlist,
        iterator& iter) {
    CHECK_STAT(q_ctx != NULL, -1, "invalid q_ctx");
    CHECK_STAT(advlist != NULL, -1, "advlist is NULL");

    advt_data_t* adv = *iter;
    uint64_t program_title_id = 0;
    get_program_title_id_by_frame_replace_type_in_adv(q_ctx, adv, program_title_id);
    const feed::feedas::new_dict::z::ProgramIdeaVideoMtPosterExtDict::V* result_ptr = NULL;
    if (adv->pic_csid64.size() > 0 && (result_ptr = NewProgramIdeaVideoMtPosterExtDict::seek(adv->idea_id, program_title_id, 
            adv->pic_csid64[0])) != NULL) {
        //csid replace 
        //此处除了和自定义adv一样给poster_ext_csid赋值之外，还要替换到pic_csid64中是为了在mtq处理阶段会将
        //pic_csid64打印到曝光视图中用于离线训练模型，所以也需要在此处先替换以下，下面的
        //pro_pic和pro_video同理
        adv->poster_ext_csid = result_ptr->csid_ext();
        adv->pic_csid64[0] = result_ptr->csid_ext();
        
        //url replace
        adv->poster_ext_url = result_ptr->poster_ext().c_str();
        adv->pro_pic.clear();
        adv->pro_pic.emplace_back(result_ptr->poster_ext().c_str());
        
        //底图等赋值
        adv->bottom_pic = result_ptr->bottom_pic().c_str();
        adv->cover_tag = result_ptr->cover_tag();
        adv->width_heigth_ratio = result_ptr->width_heigth_ratio();
        adv->right_margin_ratio = result_ptr->right_margin_ratio();
        
        iter++;
        CDEBUG_LOG("program portrate video adv[%lu] replaced horizon frame with ext_url[%s] "
                "ext_csid[%lu] bottom_pic[%s] cover_tag[%u] width_heigth_ratio[%f] right_margin_ratio[%f] "
                "in prog_vertical_video_frame_replace", adv->idea_id, result_ptr->poster_ext().c_str(), result_ptr->csid_ext(), 
                adv->bottom_pic.c_str(), adv->cover_tag, adv->width_heigth_ratio, adv->right_margin_ratio);
    } else if (g_switches_on(enable_auto_v2h_pic_prog)) {
        // skip prog idea v2h frame replace & fix field
        if (g_switches_on(fix_v2h_prog_auto)) {
            adv->poster_replace_type = VERTI_VIDEO_VERTI_TO_HORI_AUTO;
        } else {
            ThreadData& td = TD(q_ctx);
            td.program_poster_replace_type = VERTICAL_VIDEO_V2H_AUTO;
        }
        iter++;
        CDEBUG_LOG("program portrate video adv[%lu] use v2h pic auto generation strategy", adv->idea_id);
    } else {
        CDEBUG_LOG("program portrate video adv[%lu] dont find horizon frame, delete this adv in "
                "prog_vertical_video_frame_replace", adv->idea_id);
        DEBUG_RECORD_DELETED_ADV(adv, "prog_verti_video frame replace fail in filter");
        RECORD_ADV_MONITOR(q_ctx, adv, PROG_VERTI_VIDEO_FRAME_REPLACE_FAIL_NUM, -1);
        iter = advlist->delete_adv(iter, PROG_VERTI_VIDEO_FRAME_REPLACE_FAIL_NUM);
    }
    
    return 0;
}

// 给adv赋值竖转横相关的底图 封面等信息
bool add_video_mt_poster_ext_info(
        advt_data_t* adv, 
        std::string poster_ext,
        uint64_t csid_ext,
        std::string bottom_pic,
        uint32_t cover_tag,
        float width_heigth_ratio,
        float right_margin_ratio) {
    CHECK_STAT(adv != NULL, -1, "adv is NULL");
    adv->poster_ext_url = poster_ext;
    adv->poster_ext_csid = csid_ext;
    // 二期新加的字段
    adv->bottom_pic = bottom_pic;
    adv->cover_tag = cover_tag;
    adv->width_heigth_ratio = width_heigth_ratio;
    adv->right_margin_ratio = right_margin_ratio;

    return true;
}

char V2H_AUTO_PIC_BLACKLIST[] = "v2h_auto_pic_blacklist"; 
int mt_filter(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    uint32_t src_id = 0;
    //使用run_level来获取srcid,插件能在gid和多广告位队列两种级别自适应
    src_id = get_src_by_run_level(q_ctx, gid, run_level);

    const ShowSrcExpConf* show_src_exp_conf = PD()->get_show_control_src_exp_conf(src_id);
    if (show_src_exp_conf) {
        uint32_t show_mt_size = show_src_exp_conf->show_mt_size();
        if (0 == show_mt_size) {
            CDEBUG_LOG("src_id[%u] no show_mt", src_id);
            return 0;
        }
        for (iterator iter = advlist->begin(); iter != advlist->end();) {
            advt_data_t* adv = *iter;
            bool is_usable_mt = false;
            for (uint32_t i = 0; i < show_mt_size; ++i) {
                if (adv->mt_id == show_src_exp_conf->show_mt(i)) {
                    is_usable_mt = true;
                    CDEBUG_LOG("src_id[%u] adv[%lu] hit show_mt[%d], success",
                            src_id, adv->idea_id, adv->mt_id);
                    break;
                }
            }
            // 好看非沉浸式可展示mt
            if (!is_usable_mt && !TD(q_ctx).aspreq_data.is_chenjin) {
                const MtStrategyDesc* mt_strategy_desc = PD()->get_mt_strategy_desc("non_chenjin_show_mt");
                if (mt_strategy_desc
                        && is_src_in_config(mt_strategy_desc->src_id_list(), src_id)
                        && is_mt_in_config(mt_strategy_desc->mt_id_list(), adv->mt_id)) {
                    is_usable_mt = true;
                    CDEBUG_LOG("src_id[%d] mt_id[%d] in mt_strategy_conf non_chenjin_show_mt", 
                            src_id, adv->mt_id);
                }

            }
            
            // topview skip specified mt
            if (!is_usable_mt && TD(q_ctx).aspreq_data.is_topview_placeid 
                    && adv->openscreen_mt_transform_flag == 1) {
                is_usable_mt = true;
                CDEBUG_LOG("topview adv[%lu] mt_id[%d] passed mt_filter", 
                    adv->idea_id, adv->mt_id);
            }

            // The specified style is not available in the speed version
            if (g_switches_on(enable_baidulite_mt_control)
                    && TD(q_ctx).aspreq_data.baidulite) {
                const ShowSrcExpDesc* show_src_desc_conf = PD()->get_show_control_src_exp_desc(src_id);
                if (show_src_desc_conf) {
                    std::string baidulite_mt_blacklist = show_src_desc_conf->baidulite_mt_blacklist();
                    if (is_filter_id_in_config(show_src_desc_conf->baidulite_mt_blacklist(), adv->mt_id)) {
                        is_usable_mt = false;
                    }
                    CDEBUG_LOG("src_id[%d] baidulite[%d] mt[%d] baidulite_mt_blacklist[%s] is_usable_mt[%d]", 
                            src_id, TD(q_ctx).aspreq_data.baidulite, adv->mt_id,
                            baidulite_mt_blacklist.c_str(), is_usable_mt);
                }
            }
 
            if (!is_usable_mt) {
                CDEBUG_LOG("src_id[%u] filter adv[%lu] for is_usable_mt[%d] mt[%d]",
                        src_id, adv->idea_id, is_usable_mt, adv->mt_id);
                RECORD_ADV_MONITOR(q_ctx, adv, SRC_MT_FLT_NUM, -1);
                DEBUG_RECORD_DELETED_ADV(adv, "mt filter");
                iter = advlist->delete_adv(iter, SRC_MT_FLT_NUM);
            } else {
                ++iter;
            }
        }
    } else {
        CDEBUG_LOG("src_id[%u] is no exists in show_src_exp_conf", src_id);
    }
    
    /*
    为支持竖版视频在横版场景投放，增加对特定src和mt做物料校验
    1.判断是否【二期】暗投
    2.是否原明投
    3.是否原暗投
    以上3中情况都没命中，则过滤
     */
    std::string prog_verti_video_frame_trans_srcids = "";
    if (PD()->global_params_conf->has_prog_verti_video_frame_trans_srcids()) {
        prog_verti_video_frame_trans_srcids = PD()->global_params_conf->prog_verti_video_frame_trans_srcids();
    }
    CDEBUG_LOG("prog_verti_video_frame_trans_srcids[%s]", prog_verti_video_frame_trans_srcids);

    std::string verti_video_frame_trans_srcids = "";
    if (PD()->global_params_conf->has_verti_video_frame_trans_srcids()) {
        verti_video_frame_trans_srcids = PD()->global_params_conf->verti_video_frame_trans_srcids();
    }
    CDEBUG_LOG("verti_video_frame_trans_srcids[%s]", verti_video_frame_trans_srcids);

    std::string use_v2h_material_xbox_srcids = "";
    if (PD()->global_params_conf->has_use_v2h_material_xbox_srcids()) {
        use_v2h_material_xbox_srcids = PD()->global_params_conf->use_v2h_material_xbox_srcids();
    }
    CDEBUG_LOG("use_v2h_material_xbox_srcids[%s]", use_v2h_material_xbox_srcids);

    if (g_switches_on(add_heng_pic_to_videomt)) {  
        for (iterator iter = advlist->begin(); iter != advlist->end();) {
            advt_data_t* adv = *iter;
            if (adv == NULL) {
                CDEBUG_LOG("adv is NULL");
                iter++;
                continue;
            } 
            if (g_switches_on(enable_prog_video_poster_ext)
                    && adv->is_program_idea
                    && is_src_in_config(prog_verti_video_frame_trans_srcids, src_id)
                    && is_vertical_video_mt(adv->mt_id)) {
                CDEBUG_LOG("start replace portrate video frame with horizon frame for program portrate "
                        "video adv[%lu]", adv->idea_id);
                //非法程序化竖版视频广告兜底过滤
                if (adv->pic_csid64.size() == 0 || adv->pro_pic.size() == 0 || adv->pro_video.size() != 4) {
                    CDEBUG_LOG("program portrate video adv[%lu] has no csid64 or video size dont match, "
                            "delete this adv", adv->idea_id);
                    DEBUG_RECORD_DELETED_ADV(adv, "prog_verti_video frame replace fail in filter");
                    RECORD_ADV_MONITOR(q_ctx, adv, PROG_VERTI_VIDEO_FRAME_REPLACE_FAIL_NUM, -1);
                    iter = advlist->delete_adv(iter, PROG_VERTI_VIDEO_FRAME_REPLACE_FAIL_NUM);
                    continue;
                }

                if (g_switches_on(program_verti_video_transfer_type)) {
                    prog_vertical_video_frame_replace(q_ctx, advlist, iter);
                } else {
                    const feed::feedas::new_dict::z::ProgramIdeaVideoMtPosterExtDict::V* result_ptr = NULL;
                    if (adv->pic_csid64.size() > 0
                        && (result_ptr = NewProgramIdeaVideoMtPosterExtDict::seek(adv->idea_id, adv->program_title_id, 
                            adv->pic_csid64[0])) != NULL) {
                        //csid replace 
                        //此处除了和自定义adv一样给poster_ext_csid赋值之外，还要替换到pic_csid64中是为了在mtq处理阶段会将
                        //pic_csid64打印到曝光视图中用于离线训练模型，所以也需要在此处先替换以下，下面的
                        //pro_pic和pro_video同理
                        adv->poster_ext_csid = result_ptr->csid_ext();
                        adv->pic_csid64[0] = result_ptr->csid_ext();
                        
                        //url replace
                        adv->poster_ext_url = result_ptr->poster_ext().c_str();
                        adv->pro_pic.clear();
                        adv->pro_pic.emplace_back(result_ptr->poster_ext().c_str());
                        adv->pro_video[2] = result_ptr->poster_ext().c_str();
                        
                        //底图等赋值
                        adv->bottom_pic = result_ptr->bottom_pic().c_str();
                        adv->cover_tag = result_ptr->cover_tag();
                        adv->width_heigth_ratio = result_ptr->width_heigth_ratio();
                        adv->right_margin_ratio = result_ptr->right_margin_ratio();
                        
                        iter++;
                        CDEBUG_LOG("program portrate video adv[%lu] replaced horizon frame with ext_url[%s] "
                                "ext_csid[%lu] bottom_pic[%s] cover_tag[%u] width_heigth_ratio[%f] right_margin_ratio[%f]",
                                adv->idea_id, result_ptr->poster_ext().c_str(), result_ptr->csid_ext(), adv->bottom_pic.c_str(), 
                                adv->cover_tag, adv->width_heigth_ratio, adv->right_margin_ratio);
                    } else {
                        CDEBUG_LOG("program portrate video adv[%lu] dont find horizon frame, delete this adv", 
                                adv->idea_id);
                        DEBUG_RECORD_DELETED_ADV(adv, "prog_verti_video frame replace fail in filter");
                        RECORD_ADV_MONITOR(q_ctx, adv, PROG_VERTI_VIDEO_FRAME_REPLACE_FAIL_NUM, -1);
                        iter = advlist->delete_adv(iter, PROG_VERTI_VIDEO_FRAME_REPLACE_FAIL_NUM);
                    }
                }
                continue;
            }
            bool need_filtered = false;
            adv_filter_type filter_reason = VIDEOMT_POSTER_EXT_FLT_NUM;
            
            // 实现接入srcid可配置功能
            if (is_src_in_config(verti_video_frame_trans_srcids, src_id)
                && is_vertical_video_mt(adv->mt_id)){
                    // 判断是否是dpa商品库竖转横广告物料
                    if (adv->is_pa_prod_vv2h) {
                        try {
                            bsl::ResourcePool* p_resource_pool = REQ_RP(q_ctx);
                            bsl::var::JsonDeserializer jd(*p_resource_pool);
                            bsl::var::IVar& json_dict = jd.deserialize(adv->mt_json);
                            // 若是dpa商品库物料且已收到透传的底图和封面，不过滤
                            if (!json_dict["bottomPicture"].is_null()
                                && !json_dict["horizontalCover"].is_null()) {
                                ++iter; 
                                CDEBUG_LOG("adv[%lu] is is_pa_prod_vv2h[%u] dont delete, continue",
                                    adv->idea_id, adv->is_pa_prod_vv2h);
                                continue;  
                            }
                        } catch (const bsl::Exception &cre) {
                            CWARNING_LOG("bsl except msg:%s", cre.what());
                            CWARNING_LOG("bsl except stack:%s", cre.stack());
                        } catch (...) {
                            CWARNING_LOG("other except");
                        }
                    }            
                    // 是否新暗投
                    if (is_src_in_config(use_v2h_material_xbox_srcids, src_id)) {
                        if (adv->poster_ext_url != ""
                                    && adv->bottom_pic != "") {
                                CDEBUG_LOG("xbox pic sign check success csid[%lu] ext_url[%s] ext_csid[%lu]"
                                " bottom_pic[%s] cover_tag[%u] width_heigth_ratio[%f]"
                                " right_margin_ratio[%f] start_clip_ratio[%f] end_clip_ratio[%f]",
                                adv->pic_csid64[0], adv->poster_ext_url.c_str(), adv->poster_ext_csid,
                                adv->bottom_pic.c_str(), adv->cover_tag, adv->width_heigth_ratio,
                                adv->right_margin_ratio, adv->start_clip_ratio, adv->end_clip_ratio);
                                ++iter;
                                continue;
                        }
                    }

                    // 判断是否明投
                    if (g_switches_on(add_heng_pic_video_mingtou)) {    
                        if (adv->vertical_video_horizon_media_mingshi) {
                            // 在线合成覆盖明投部分
                            adv->poster_replace_type = VERTI_VIDEO_VERTI_TO_HORI_AUTO;
                            CDEBUG_LOG("adv[%lu] horizon_media_mingshi use"
                                       " auto bottom and cover picture", adv->idea_id);
                            // 明投或程序化创意直接跳过，不过滤
                            ++iter; 
                            CDEBUG_LOG("adv[%lu] is horizon_media_mingshi[%u] dont delete, continue",
                                adv->idea_id, adv->vertical_video_horizon_media_mingshi);
                            continue;
                        }
                    }

                    // 判断是否暗投
                    need_filtered = true;
                    // 黑名单跳过自动合成
                    bool use_auto_pic = true;
                    if (g_switches_on(enable_v2h_auto_pic_blacklist)) {
                        if (V2hAutoPicBlacklist::seek(
                                adv->idea_id, 0, 0) != NULL) {
                            CDEBUG_LOG("adv[%lu] hit v2h auto pic blacklist", adv->idea_id);
                            use_auto_pic = false;
                        }
                    }
                    // 接入自动生成封面帧
                    if (g_switches_on(enable_auto_v2h_pic) && use_auto_pic) {
                        need_filtered = false;
                        adv->poster_replace_type = VERTI_VIDEO_VERTI_TO_HORI_AUTO;
                        CDEBUG_LOG("adv[%lu] use auto bottom and cover picture", adv->idea_id);
                    }
            }

            if (need_filtered) {
                CDEBUG_LOG("src_id[%u] filter adv[%lu] for poster_ext invalid mt[%d]",
                        src_id, adv->idea_id, adv->mt_id);
                RECORD_ADV_MONITOR(q_ctx, adv, filter_reason, -1);
                DEBUG_RECORD_DELETED_ADV(adv, "video mt poster_exp filter");
                iter = advlist->delete_adv(iter, filter_reason);
                continue;
            }
            ++iter; 
        }
    }

    return 0;
}    

char FEED_IDEAID_VIDEO_DICT[] = "feed_ideaid_video_dict";
int src_video_idea_filter(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((q_ctx != NULL && params != NULL), -1, "q_ctx or params is null");
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    uint32_t src_id = 0;
    //使用run_level来获取srcid,插件能在gid和多广告位队列两种级别自适应
    src_id = get_src_by_run_level(q_ctx, gid, run_level);

    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        advt_data_t* adv = *iter;
        const feed::feedas::new_dict::z::FeedIdeaidVideoDict::V* res_ptr = NULL; 

        if ((res_ptr = FeedIdeaidVideoDict::seek(
                    adv->idea_id)) != NULL) {
            bool is_src_filter = 1 == res_ptr->is_filter();
            CDEBUG_LOG("src_video_idea_filter");
            if (is_src_filter) {
                CDEBUG_LOG("filter adv[%lu] for src_id[%u] by src_video_idea_filter",
                        adv->idea_id, src_id);
                DEBUG_RECORD_DELETED_ADV(adv, "src_video_idea_filter");
                RECORD_ADV_MONITOR(q_ctx, adv, VIDEO_MT_EXP_IDEA_FLT_NUM, -1);
                iter = advlist->delete_adv(iter, VIDEO_MT_EXP_IDEA_FLT_NUM);
                continue;
            }
        }

        iter++;
    }

    return 0;
}

int64_t get_version_express_num(const char* version_str) {
    int64_t rel = 0;
    try{
        std::vector<std::string> src_vector;
        std::string version_std_str = version_str;
        boost::split(src_vector, version_std_str, boost::is_any_of("."));
        CDEBUG_LOG("version str[%s], src vector size is [%u]", version_str, src_vector.size());
        int64_t r = 100*100*100*100;
        for (int i = 0; i < src_vector.size(); i++) {
            CDEBUG_LOG("version char[%s]", src_vector[i].c_str());
            rel += atoi(src_vector[i].c_str()) * r;
            r /= 100;//每一位版本号当做100进制处理，方便比较大小
        }
    } catch (const bsl::Exception &cre) {
        CWARNING_LOG("bsl except msg:%s", cre.what());
        CWARNING_LOG("bsl except stack:%s", cre.stack());
        return -1;
    } catch (const std::exception &cre) {
        CWARNING_LOG("std except msg:%s", cre.what());
        return -1;
    } catch (...) {
        CWARNING_LOG("other except");
        return -1;
    }
    CDEBUG_LOG("version str[%s], express num[%lld]", version_str, rel);
    return rel;
}

// 变现侧下发设备id过滤
char USER_TAG_DEVICEID_BLACKLIST[] = "user_tag_deviceid_blacklist";
char USER_TAG_DEVICEID_BLACKLIST_SMALL[] = "user_tag_deviceid_blacklist_small";
int user_tag_deviceid_blacklist_filter(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) { 
    CHECK_STAT((q_ctx != NULL && params != NULL), -1, "q_ctx or params is null");
    CDEBUG_LOG("user_tag_deviceid_blacklist_filter");

    (void) params;
    (void) extra_params;

    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    const char* device_id = aspreq_data.device_id;
    const char* imei = aspreq_data.imei;
    const char* oaid = aspreq_data.oaid;
    const char* idfa = aspreq_data.idfa;

    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        advt_data_t* adv = *iter;
        if (!adv || adv->user_tag == 0) {
            iter++;
            continue;
        }

        std::tuple<uint32_t, const char*> keys[] = {
            {adv->user_tag, imei},
            {adv->user_tag, oaid},
            {adv->user_tag, idfa},
        };

        // user_tag, device_id
        // user_tag 由 BuySellUseridTag 词表获得, 同一个app下客户对应同一 user_tag
        if (g_switches_on(active_blacklist_small)) {
            if (UserTagDeviceidBlacklistSmall::seek_any(keys, [&](const auto* item) {
                    CDEBUG_LOG("user_id[%u] unit_id[%u] user_tag[%u] hit user_tag_deviceid_blacklist", 
                        adv->user_id, adv->unit_id, adv->user_tag);
                    return true;
                })) {
                CDEBUG_LOG("delete adv[%lu] by user_tag_deviceid_blacklist_filter", adv->idea_id);
                DEBUG_RECORD_DELETED_ADV(adv, "user_tag_deviceid_blacklist_filter");
                RECORD_ADV_MONITOR(q_ctx, adv, USER_TAG_DEVICEID_BLACKLIST_FIL_NUM, -1);
                iter = advlist->delete_adv(iter, USER_TAG_DEVICEID_BLACKLIST_FIL_NUM);
                continue; 
            }
        }
        
        if (UserTagDeviceidBlacklist::seek_any(keys, [&](const auto* item) {
                CDEBUG_LOG("user_id[%u] user_tag[%u] device_id[%s] hit user_tag_deviceid_blacklist", 
                    adv->user_id, adv->user_tag, device_id);
                return true;
            })) {
            CDEBUG_LOG("delete adv[%lu] by user_tag_deviceid_blacklist_filter", adv->idea_id);
            DEBUG_RECORD_DELETED_ADV(adv, "user_tag_deviceid_blacklist_filter");
            RECORD_ADV_MONITOR(q_ctx, adv, USER_TAG_DEVICEID_BLACKLIST_FIL_NUM, -1);
            iter = advlist->delete_adv(iter, USER_TAG_DEVICEID_BLACKLIST_FIL_NUM);
            continue; 
        }
        CDEBUG_LOG("user_id[%u] unit_id[%u] user_tag[%u] pass user_tag_deviceid_blacklist", 
                adv->user_id, adv->unit_id, adv->user_tag);
        iter++;
    }
    return 0;
}

int active_blacklist_filter(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) { 
    CHECK_STAT((q_ctx != NULL && params != NULL), -1, "q_ctx or params is null");
    CDEBUG_LOG("start active_blacklist_filter");

    (void) params;
    (void) extra_params;

    ThreadData& td = TD(q_ctx);
    const std::unordered_set<uint32_t> &userids = td.active_blacklist_userids;

    if (userids.size() == 0){
        CDEBUG_LOG("active blacklist is empty");
        return 0;
    }

    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        advt_data_t* adv = *iter;
        if (adv == nullptr) {
            iter++;
            continue;
        }
        if (userids.find(adv->user_id) != userids.end()) {
            CDEBUG_LOG("delete adv[%lu] by active_blacklist_filter", adv->idea_id);
            DEBUG_RECORD_DELETED_ADV(adv, "active_blacklist_filter");
            RECORD_ADV_MONITOR(q_ctx, adv, ACTIVE_BLACKLIST_FIL_NUM, -1);
            iter = advlist->delete_adv(iter, ACTIVE_BLACKLIST_FIL_NUM);
            continue;
        }
        else {
            CDEBUG_LOG("adv[%lu] pass active_blacklist_filter", adv->idea_id);
            iter++;
        }
    }

    CDEBUG_LOG("finish active_blacklist_filter");
    return 0;
}

// 微信小程序过滤相关
char WECHAT_MODE_DICT[] = "wechat_mode_dict";
char WECHAT_FIELD_APPEND[] = "wechat_field_append";
char WECHAT_SKIP_MODE_DICT[] = "wechat_skip_mode_dict";
int wechat_filter(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((q_ctx != NULL && params != NULL), -1, "q_ctx or params is null");
    CDEBUG_LOG("wechat_filter");

    if (!g_switches_on(support_wechat_miniapp)) {
        CDEBUG_LOG("switch is off, dont need to execute wechat filter");
        return 0;
    }

    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    uint32_t src_id = 0;

    const char* app_sid = aspreq_data.chargelog[0].app_sid;
    const char* tu = aspreq_data.chargelog[0].tu;
    uint32_t cmatch = aspreq_data.cmatch[0];
    //使用run_level来获取srcid,插件能在gid和多广告位队列两种级别自适应
    src_id = get_src_by_run_level(q_ctx, gid, run_level);
    
    // 常量, 对应微信的appbit位和64位bitmap的索引偏移
    static const uint32_t WECHAT_APPBIT_ANDROID = 37;
    static const uint32_t WECHAT_APPBIT_IOS = 20;
    static const uint32_t REALTIME_APP_IAD_ID_POS_SHIFT = 6;
    static const uint64_t REALTIME_APP_IAD_ID_POS_MASK = 0x3f;
    // 计算最终索引和偏移
    uint32_t wechat_appbit = aspreq_data.os_id == MOB_OS_ID_ANDROID ? 
            WECHAT_APPBIT_ANDROID : WECHAT_APPBIT_IOS;
    uint32_t bit_idx = wechat_appbit & REALTIME_APP_IAD_ID_POS_MASK;
    uint32_t iad_ex_idx = wechat_appbit >> REALTIME_APP_IAD_ID_POS_SHIFT; 

    uint32_t &media_support_ability = aspreq_data.media_support_ability;
    const std::string &sdk_version = aspreq_data.sdk_version;
    const std::string &sdk_old_version = aspreq_data.os_id == MOB_OS_ID_ANDROID ?
            PD()->global_params_conf->sdk_wechat_android_old_version() :
            PD()->global_params_conf->sdk_wechat_ios_old_version();

    // 是否安装微信 | 下发msa | 下发appid | sdk老版本
    bool wechat_flag = iad_ex_idx < aspreq_data.iad_ex_list.size()
            && aspreq_data.iad_ex_list[iad_ex_idx] & (1ul << bit_idx);
    bool msa_flag = (WECHAT_SDK_MSA & media_support_ability) > 0;
    bool appid_flag = (WECHAT_APPID & media_support_ability) > 0;
    bool sdk_flag = compare_app_version_prefex(sdk_version.c_str(), sdk_old_version.c_str()) <= 0;

    CDEBUG_LOG("before filter, media support ability[%u], flags[%u%u%u%u]", media_support_ability,
            wechat_flag, msa_flag, appid_flag, sdk_flag);

    if (g_switches_on(wechat_skip_media_judge)) {
        std::tuple<uint32_t, const char*, const char*, int32_t> keys[] = {
            {cmatch, app_sid, tu, 0},
            {cmatch, app_sid, "*", td.bes_adcpm_flow_type},
            {cmatch, app_sid, "*", -1},
            {cmatch, "*", "*", td.bes_adcpm_flow_type},
            {cmatch, "*", "*", -1},
        };

        if (WechatSkipModeDict::seek_any(keys, [&msa_flag, &appid_flag] (const auto* item) {
                msa_flag |= item->msa_flag();
                appid_flag |= item->appid_flag();
                return true;
            })) {
            CDEBUG_LOG("cmatch[%u] appsid[%s] tu[%s] tu_type[%u] flag[%u%u]", 
                    cmatch, app_sid, tu, td.bes_adcpm_flow_type, msa_flag, appid_flag);
        }
    }


    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        advt_data_t* adv = *iter;

        // 不局限于trans_type = 49 词表命中的都认为是微信小程序调起
        if (g_switches_on(general_wechat_miniapp)) {
            std::tuple<uint32_t, uint32_t> keys[] = {
                {adv->user_id, adv->idea_id},
                {adv->user_id, 0},
            };
            if (WechatFieldAppend::seek_any(keys, [&adv](const auto* item) {
                    adv->wechat_field_append_ptr = item;
                    return true;
                })) {
                CDEBUG_LOG("userid[%u] ideaid[%llu] add wechat field: hostid[%s] pagepath[%s] version[%u] name [%s]", 
                        adv->user_id, adv->idea_id,
                        adv->wechat_field_append_ptr->hostid().c_str(),
                        adv->wechat_field_append_ptr->pagepath().c_str(),
                        adv->wechat_field_append_ptr->version(),
                        adv->wechat_field_append_ptr->name().c_str());
            } else {
                CDEBUG_LOG("userid[%u] ideaid[%llu] miss dict", adv->user_id, adv->idea_id);
            }
        }

        if (adv->wechat_field_append_ptr == nullptr && !is_wechat_miniapp(adv)) {
            iter++;
            continue;
        }
        bool flag = false;
        // 微信小程序预算必须安装微信
        if (!wechat_flag){
            CDEBUG_LOG("wechat adv[%lu] but not install wechat", adv->idea_id);
            media_support_ability |= WECHAT_FILTER_1;
            flag = true;
        }
        // 微信小程序调起还需要
        else {
            uint32_t is_filter = 0x0;
            // 1.媒体支持:上游下发msa + appid(sdk老版本不支持, 所以对老版本不校验appid) 
            // a.下发msa (msa_flag)
            // b.(appid开关关闭 || 下发appid(appid_flag) || sdk开关关闭 || sdk老版本(sdk_flag))
            // 取反得到if逻辑
            // skip_sdk_version_check 开关打开后 sdk版本校验会被废除，保证所有触达的流量都能下发wxappid
            if (!msa_flag || (g_switches_on(wechat_appid) && !appid_flag
                && (g_switches_on(sdk_version) && !sdk_flag || g_switches_on(skip_sdk_version_check)))) {
                CDEBUG_LOG("wechat adv[%lu] but media not support", adv->idea_id);
                media_support_ability |= WECHAT_FILTER_2;
                is_filter |= 0x1;
            }
            // 2.检索端支持:携带附加样式物料
            // comp_info为空说明不携带
            else if (adv->comp_info.empty() && adv->wechat_field_append_ptr == nullptr) {
                CDEBUG_LOG("wechat adv[%lu] but besas not support", adv->idea_id);
                media_support_ability |= WECHAT_FILTER_3;
                is_filter |= 0x2;
            }

            // 缺一都会走fallback逻辑, 判断是否删除广告
            if (is_filter > 0) {
                const feed::feedas::new_dict::z::WechatModeDict::V* res_ptr = nullptr;
                res_ptr = WechatModeDict::seek(adv->user_id);
                if (res_ptr == nullptr) {
                    res_ptr = WechatModeDict::seek(0);
                }
                if (res_ptr != nullptr) {
                    // mode 代表广告主容忍哪些情况的fallback
                    uint32_t tolerant = res_ptr->mode();
                    flag = is_filter & ~tolerant;
                    CDEBUG_LOG("wechat adv[%lu] to be filterd but userid[%lu] tolerate[%u], then filter[%u]", 
                        adv->idea_id, adv->user_id, tolerant, flag);
                }
                else {
                    flag = true;
                }
            }
        }
        if (flag) {
            CDEBUG_LOG("delete adv[%lu] by wechat_filter", adv->idea_id);
            DEBUG_RECORD_DELETED_ADV(adv, "wechat_filter");
            RECORD_ADV_MONITOR(q_ctx, adv, WECHAT_FLT_NUM, -1);
            iter = advlist->delete_adv(iter, WECHAT_FLT_NUM);
            continue;
        }
        else {
            CDEBUG_LOG("wechat adv[%lu] pass wechat_filter", adv->idea_id);
            iter++;
        }
    }
    return 0;
}

int app_version_video_idea_filter(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((q_ctx != NULL && params != NULL), -1, "q_ctx or params is null");
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    uint32_t src_id = 0;
    //使用run_level来获取srcid,插件能在gid和多广告位队列两种级别自适应
    src_id = get_src_by_run_level(q_ctx, gid, run_level);

    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        advt_data_t* adv = *iter;
        const feed::feedas::new_dict::z::FeedIdeaidVideoDict::V* res_ptr = NULL; 

        if ((res_ptr = FeedIdeaidVideoDict::seek(
                    adv->idea_id)) != NULL) {
            CDEBUG_LOG("app_version_video_idea_filter");
            //计算版本过滤
            int64_t conf_version_number = 0;
            std::string version_conf = "";
            int64_t src_version_number = get_version_express_num(aspreq_data.tieba_info.app_version);
            if (aspreq_data.os_id == MOB_OS_ID_IPHONE && adv->cpv_ios_version != "") {
                version_conf = adv->cpv_ios_version.c_str();
                CDEBUG_LOG("adv[%lu], ios app version conf: %s", adv->idea_id, version_conf.c_str());
                conf_version_number = get_version_express_num(version_conf.c_str());
            } else if (aspreq_data.os_id == MOB_OS_ID_ANDROID && adv->cpv_android_version != "") {
                version_conf = adv->cpv_android_version.c_str();
                CDEBUG_LOG("adv[%lu], android app version conf: %s", adv->idea_id, version_conf.c_str());
                conf_version_number = get_version_express_num(version_conf.c_str());
            }

            CDEBUG_LOG("version conf is [%s],src version number is [%lld]", version_conf.c_str(), src_version_number);
            //源版本解析出问题会小于0,源版本解析出问题会过滤, 配置版本解析出问题选择不过滤
            bool is_version_filter = false;
            if (src_version_number <= 0) {
                is_version_filter = true;
            } else if (conf_version_number <= 0) {
                is_version_filter = false;
            } else {
                is_version_filter = src_version_number < conf_version_number;
            }
            if (is_version_filter) {
                CDEBUG_LOG("filter adv[%lu] for src_id[%u] by app_version_video_idea_filter",
                        adv->idea_id, src_id);
                DEBUG_RECORD_DELETED_ADV(adv, "app_version_video_idea_filter");
                RECORD_ADV_MONITOR(q_ctx, adv, VIDEO_MT_EXP_IDEA_FLT_NUM, -1);
                iter = advlist->delete_adv(iter, VIDEO_MT_EXP_IDEA_FLT_NUM);
                continue;
            }
        }

        iter++;
    }

    return 0;
}

char BES_NEWSTYLE_MT_WHITELIST_DICT[] = "bes_newstyle_mt_whitelist_dict";
int bes_newstyle_mt_filter(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    (void) params;
    (void) extra_params;
    
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    uint32_t src_id = get_src_by_run_level(q_ctx, gid, run_level);
    const char* tu = aspreq_data.chargelog[0].tu;
    for (iterator iter = advlist->begin(); iter != advlist->end(); ) {
        advt_data_t* adv = *iter;
        // reset is_filtered
        std::vector<adrest_newstyle_info_t>::iterator it = adv->adrest_newstyle_list.begin();
        for (; it != adv->adrest_newstyle_list.end(); it++) {
            adrest_newstyle_info_t& newstyle_item = *it;
            newstyle_item.is_filtered = true;
            CDEBUG_LOG("reset adv[%lu] newstyle_item[%u] status[%u] successed",
                                adv->idea_id, newstyle_item.newstyle_id, newstyle_item.is_filtered);
        }
        // read bes newstyle whitelist
        bool is_filter = true;
        uint32_t mt_id = adv->mt_id;
        const feed::feedas::new_dict::z::BesNewstyleMtWhitelistDict::V* res_ptr = NULL;
        if ((res_ptr = BesNewstyleMtWhitelistDict::seek(src_id, tu, mt_id)) != NULL) {
            uint32_t truncate_num = res_ptr->truncate_num();
            int newstyle_mt_size = res_ptr->newstyle_mt_list_size();
            for (int i = 0; (i < newstyle_mt_size) && (truncate_num > 0); ++i) {
                std::vector<adrest_newstyle_info_t>::iterator newstyle_it = adv->adrest_newstyle_list.begin();
                for (; (newstyle_it != adv->adrest_newstyle_list.end()) && (truncate_num > 0); ++newstyle_it) {
                    adrest_newstyle_info_t& newstyle_item = *newstyle_it;
                    if (newstyle_item.newstyle_id != res_ptr->newstyle_mt_list(i)) {
                        continue;
                    }
                    newstyle_item.is_filtered = false;
                    is_filter = false;
                    --truncate_num;
                    CDEBUG_LOG("tu[%s] adv[%lu] newstyle_item[%u] is_filtered[%u] hit bes newstyle whitelist",
                                        tu, adv->idea_id, newstyle_item.newstyle_id, newstyle_item.is_filtered);
                }
            }
        } else if ((res_ptr = BesNewstyleMtWhitelistDict::seek(src_id, "*", mt_id)) != NULL) {
            uint32_t truncate_num = res_ptr->truncate_num();
            int newstyle_mt_size = res_ptr->newstyle_mt_list_size();
            for (int i = 0; (i < newstyle_mt_size) && (truncate_num > 0); ++i) {
                std::vector<adrest_newstyle_info_t>::iterator newstyle_it = adv->adrest_newstyle_list.begin();
                for (; (newstyle_it != adv->adrest_newstyle_list.end()) && (truncate_num > 0); ++newstyle_it) {
                    adrest_newstyle_info_t& newstyle_item = *newstyle_it;
                    if (newstyle_item.newstyle_id != res_ptr->newstyle_mt_list(i)) {
                        continue;
                    }
                    newstyle_item.is_filtered = false;
                    is_filter = false;
                    --truncate_num;
                    CDEBUG_LOG("src[%u] adv[%lu] newstyle_item[%u] is_filtered[%u] hit bes newstyle whitelist",
                                        src_id, adv->idea_id, newstyle_item.newstyle_id, newstyle_item.is_filtered);
                }
            }
        } else {
            CDEBUG_LOG("src[%u] tu[%s] adv[%lu] not hit bes newstyle whitelist", src_id, tu, adv->idea_id);
        }

        iter++;
    }
    return 0;
}

int newstyle_mt_filter(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    uint32_t src_id = 0;
    //使用run_level来获取srcid,插件能在gid和多广告位队列两种级别自适应
    src_id = get_src_by_run_level(q_ctx, gid, run_level);
    if (g_switches_on(enable_bes_call_to_action)) {
        return 0;
    }

    if (g_switches_on(update_newstyle_mt_filter)) {
        const MtInfoExperInfo* exper = PD()->get_src_mt_newstyle_conf(src_id);
        if (exper != NULL) {
            // 遍历广告队列
            for (iterator iter = advlist->begin(); iter != advlist->end(); ) {
                advt_data_t* adv = *iter;
                
                // 多广告位请求, 之前的策略流程会修改组件状态
                // 此处重置状态
                if (g_switches_on(fix_src_mt_newstyle)) {
                    std::vector<adrest_newstyle_info_t>::iterator it = adv->adrest_newstyle_list.begin();
                    for (; it != adv->adrest_newstyle_list.end(); it++) {
                        adrest_newstyle_info_t& newstyle_item = *it;
                        newstyle_item.is_filtered = true;
                        CDEBUG_LOG("reset adv[%lu] newstyle_item[%u] status[%u] successed",
                                adv->idea_id, newstyle_item.newstyle_id, newstyle_item.is_filtered);
                    }
                }

                // 读组件白名单
                bool has_valid_comp_material = false;
                const MtInfo* mt_info = PD()->get_mt_info(exper, adv->mt_id);
                if (mt_info != NULL) {
                    uint32_t truncate_num = mt_info->truncate_num();
                    CDEBUG_LOG("adv[%lu] src[%u] mt[%u] newstyle_truncate_num[%u]",
                            adv->idea_id, src_id, adv->mt_id, truncate_num);

                    int news_conf_size = mt_info->newstyle_id_size();
                    for (int conf_index = 0; (truncate_num >= 1) && conf_index < news_conf_size; ++conf_index) {
                        std::vector<adrest_newstyle_info_t>::iterator newstyle_it =
                                adv->adrest_newstyle_list.begin();
                        for (; (truncate_num >= 1) && newstyle_it != adv->adrest_newstyle_list.end(); newstyle_it++) {
                            adrest_newstyle_info_t& newstyle_item = *newstyle_it;
                            if (newstyle_item.newstyle_id == mt_info->newstyle_id(conf_index)) {
                                newstyle_item.is_filtered = false;
                                has_valid_comp_material = true;
                                --truncate_num;
                                CDEBUG_LOG("adv[%lu] src[%u] mt[%u] newstyle_id[%u] is not filtered",
                                        adv->idea_id, src_id, adv->mt_id, newstyle_item.newstyle_id);
                            }
                        }
                    }
                }
                // 将post中降级逻辑前移至此，漏斗前置
                if (g_switches_on(move_downgrade_to_filter)) {
                    // 该广告不允许降级，删除该广告
                    if (!adv->comp_info.empty() && !has_valid_comp_material &&
                        adv->ad_type != PA_PRODUCT_AD_TYPE &&
                        adv->ad_type != PA_CAMPAIGN_AD_TYPE &&
                        (!g_switches_on(add_store_product) || (adv->ad_type != STORE_PRODUCT_AD_TYPE
                        && adv->ad_type != PA_ECOMMENCE_STORE_CREATIVE_AD_TYPE
                        && adv->ad_type != PA_ECOMMENCE_STORE_PRODUCT_AD_TYPE))){

                        if (!(adv->open_flag & OPEN_FLAG_COMP_DEGRADE)) {
                            RECORD_ADV_MONITOR(q_ctx, adv, OPEN_FLAG_NO_DEGRADE_FLT_NUM, -1);
                            DEBUG_RECORD_DELETED_ADV(adv, "open_flag no degrade filter");
                            iter = advlist->delete_adv(iter, OPEN_FLAG_NO_DEGRADE_FLT_NUM);
                            CDEBUG_LOG("remove adv[%lu] mt_id[%u] for open_flag no degrade",
                                    adv->idea_id, adv->mt_id);
                            continue;
                        }
                    }
                }
                iter++;
            }
        }

    } else {
 
        const ShowSrcExpConf* show_src_exp_conf = PD()->get_show_control_src_exp_conf(src_id);
        if (show_src_exp_conf) {
            for (iterator iter = advlist->begin(); iter != advlist->end(); iter++) {
                advt_data_t* adv = *iter;
                std::vector<adrest_newstyle_info_t>::iterator newstyle_it =
                    adv->adrest_newstyle_list.begin();
                for (; newstyle_it != adv->adrest_newstyle_list.end(); newstyle_it++) {
                    adrest_newstyle_info_t& newstyle_item = *newstyle_it;
                    if (!show_src_exp_conf->has_newstyle_show_mt_list()) {
                        newstyle_item.is_filtered = true;
                        CDEBUG_LOG("adv[%lu] src_id[%u] not set newstyle_show_mt_list, "
                            "newstyle[%d] json_id[%lu] is_filtered[%u]", adv->idea_id, src_id,
                            newstyle_item.newstyle_id, newstyle_item.json_id,
                            newstyle_item.is_filtered);
                        continue;
                    }
                    std::string newstyle_show_mt_list = show_src_exp_conf->newstyle_show_mt_list();
                    if (!is_mt_in_config(newstyle_show_mt_list, newstyle_item.newstyle_id)) {
                        newstyle_item.is_filtered = true;
                        CDEBUG_LOG("src_id[%u] adv[%lu] json_id[%lu] newstyle[%u] not in "
                                "newstyle_show_mt_list[%s] is_filtered[%u]", src_id, adv->idea_id,
                                newstyle_item.json_id, newstyle_item.newstyle_id,
                                newstyle_show_mt_list.c_str(), newstyle_item.is_filtered);
                        continue;
                    }
                    newstyle_item.is_filtered = false;
                    CDEBUG_LOG("src_id[%u] adv[%lu] newstyle[%u] json_id[%lu] is_filtered[%u]",
                            src_id, adv->idea_id, newstyle_item.newstyle_id, newstyle_item.json_id,
                            newstyle_item.is_filtered);
                }
            }
        } else {
            CDEBUG_LOG("src_id[%u] is no exists in show_src_exp_conf", src_id);
        }
    }
    return 0;
}

char CITY_LEVEL_DICT[] = "city_level";
int get_user_city_level(QueryContext* q_ctx) {
    
    int p_id = TD(q_ctx).aspreq_data.region_idx[0];
    int c_id = TD(q_ctx).aspreq_data.region_idx[1];
    if (p_id == -1 || c_id == -1){
        CDEBUG_LOG("pid  or cid does not exist!");
        return -1;
    }
    
    // seek dict
    const feed::feedas::new_dict::z::CityLevelMap::V* city_level_ptr = NULL;
    if ((city_level_ptr = CityLevelMap::seek(p_id, c_id)) != NULL){
        CDEBUG_LOG("p_id[%u], c_id[%u] hit the city_level",
                p_id, c_id);
        return city_level_ptr->level();
    } else {
        CDEBUG_LOG("p_id[%u], c_id[%u] does not hit the city_level",
                p_id, c_id);
        return 0;
    }
    return 0;
}

int change_position_ctr_thr(
        QueryContext* q_ctx, 
        const PositionParams* params,
        double & ctr_thr) {
    // get user infomation
    uint32_t city_level = 0;
    city_level = get_user_city_level(q_ctx);
    CDEBUG_LOG("get city level: [%u]", city_level);
    
    // change the postion ctr thr
    double city_level1_crt_ratio = 
            params->city_level1_crt_ratio() > 0 ? params->city_level1_crt_ratio() : 1.0;
    double city_level2_crt_ratio = 
            params->city_level2_crt_ratio() > 0 ? params->city_level2_crt_ratio() : 1.0;
    double city_level3_crt_ratio = 
            params->city_level3_crt_ratio() > 0 ? params->city_level3_crt_ratio() : 1.0;
    
    CDEBUG_LOG("city_level_crt_ratio: [%0.3f], [%0.3f], [%0.3f]",
                     city_level1_crt_ratio, city_level2_crt_ratio, city_level3_crt_ratio);
    
    switch (city_level) {
    case LEVEL1:
        ctr_thr = ctr_thr * city_level1_crt_ratio;
        CDEBUG_LOG("level 1 crt_thr: [%0.3f]", ctr_thr);
        break;
    case LEVEL2:
        ctr_thr = ctr_thr * city_level2_crt_ratio;
        CDEBUG_LOG("level 2 crt_thr: [%0.3f]", ctr_thr);
        break;
    case LEVEL3:
        ctr_thr = ctr_thr * city_level3_crt_ratio;
        CDEBUG_LOG("level 3 crt_thr: [%0.3f]", ctr_thr);
        break;
    default:
        ctr_thr = ctr_thr * 1.0;
        CDEBUG_LOG("unknow level crt_thr: [%0.3f]", ctr_thr);
        break;
    }
    return 0;
}

// 特殊(上拉)刷新方式下，对ctr、cpm进位门槛进行打折
int dynamic_position_thr_by_refresh_state (
        QueryContext* q_ctx,
        const PositionParams* params) {
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    CHECK_STAT((params != NULL), -1, "params is null");
    ThreadData& td = TD(q_ctx);
    
    if (td.is_position_promotion_special_refresh_state
      && params->has_special_refresh_state_clk_discount_ratio()) {
        if (td.user_clk_ratio <= 0) {
            td.user_clk_ratio = 1.0;
        }
        double ori_user_clk_ratio = td.user_clk_ratio;
        td.user_clk_ratio *= params->special_refresh_state_clk_discount_ratio();
        CDEBUG_LOG("position[%u], clk_discount_ratio[%lf], ori_user_clk_ratio[%lf], user_clk_ratio[%lf]",
                 params->position(), params->special_refresh_state_clk_discount_ratio(), ori_user_clk_ratio, 
                 td.user_clk_ratio);
    }

    return 0;
}

// 判断当前pid是否是命中楼层展现比例上限的特殊pid_list
bool is_specail_pid_with_position_show_ratio_thr (
        QueryContext* q_ctx,
        const PositionParams* params) {
    CHECK_STAT((q_ctx != NULL), false, "q_ctx is null");
    CHECK_STAT((params != NULL), false, "params is null");
    ThreadData& td = TD(q_ctx);

    int p_id = td.aspreq_data.region_idx[0]; // 省份id
    std::string pos_control_sp_pid = params->dyn_pos_control_specail_pid_list();
    try {
        std::string p_id_str = boost::lexical_cast<std::string>(p_id);
        base::StringSplitter sp_pid(pos_control_sp_pid.c_str(), ',');
        while (sp_pid) {
            std::string tmp_pid_str(sp_pid.field(), sp_pid.length());
            // 判断是否命中特殊pid列表
            if (tmp_pid_str == p_id_str) {
                CDEBUG_LOG("special pid[%s]", p_id_str.c_str());
                return true;
            }
            ++sp_pid;
        }
    
    } catch (...) {
        CWARNING_LOG("dyn_pos_control params pos_control_sp_pid[%s], pid[%d] split or transfer error",
                pos_control_sp_pid.c_str(), p_id);
        return false;
    }

    CDEBUG_LOG("pid[%d] is not in specail_pid_list[%s]", p_id, pos_control_sp_pid.c_str());
    return false;
}

// 设置下拉刷新方式下，楼层展现比例上限
int set_dyn_position_max_show_ratio_thr (
        QueryContext* q_ctx,
        const PositionParams* params,
        bool is_first_session_refresh_num) {
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    CHECK_STAT((params != NULL), -1, "params is null");
    ThreadData& td = TD(q_ctx);

    int p_id = td.aspreq_data.region_idx[0]; // 省份id
    std::string pos_specail_pid_str = params->dyn_pos_control_specail_pid_list();
    // 首刷的楼层展现比例上限
    double pos_show_ratio_thr = params->dyn_pos_control_show_ratio_thr();
    if (!is_first_session_refresh_num) {
        // 非首刷的楼层展现比例上限
        pos_show_ratio_thr = params->dyn_pos_control_show_ratio_thr_by_refresh_num();
    }
    
    if (params->has_dyn_pos_control_specail_pid_list()
            && is_specail_pid_with_position_show_ratio_thr(q_ctx, params)) {
        // 特殊省份pid下，首刷的楼层展现比例上限
        pos_show_ratio_thr = params->dyn_pos_control_show_ratio_thr_by_pid();
        if (!is_first_session_refresh_num) {
            // 特殊省份pid下，非首刷的楼层展现比例上限
            pos_show_ratio_thr = params->dyn_pos_control_show_ratio_thr_by_pid_and_refresh_num();
        }
    }
    td.pos_show_ratio_thr = pos_show_ratio_thr;
    
    CDEBUG_LOG("set_pos_show_ratio_thr ratio1[%.3lf] ratio2[%.3lf] "
            "pid_list[%s] ratio3[%.3lf] ratio4[%.3lf] final_show_ratio[%.3lf] "\
            "is_first_refresh_num[%u] pid[%d]",
            params->dyn_pos_control_show_ratio_thr(), 
            params->dyn_pos_control_show_ratio_thr_by_refresh_num(),
            pos_specail_pid_str.c_str(),
            params->dyn_pos_control_show_ratio_thr_by_pid(),
            params->dyn_pos_control_show_ratio_thr_by_pid_and_refresh_num(),
            td.pos_show_ratio_thr,
            (uint32_t)is_first_session_refresh_num,
            p_id);
    return 0;
}

// 基于（下拉）刷新方式 & 刷次对楼层展现比例&进位门槛进行调整
int dynamic_pos_control_by_special_refresh_state_and_refresh_num (
        QueryContext* q_ctx,
        const PluginParams* plugin_params,
        const PositionParams* params) {
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    CHECK_STAT((params != NULL), -1, "params is null");
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;

    CDEBUG_LOG("position[%u] dyn_pos_control_by_sp_refresh_state_and_num is [%u]",
            params->position(), params->is_set_dyn_pos_control_special_refresh_info());
    if (params->is_set_dyn_pos_control_special_refresh_info() != 1) {
        return 0;
    }

    if (g_switches_on(enable_idea_gr_pos_whitelist_ubmq_revise)
            && params->position() > plugin_params->dynamic_pos_control_by_special_refresh_max_pos()) {
        CDEBUG_LOG("pos[%u] bigger than dynamic_pos_control_by_special_refresh_max_pos[%u] so skip",
                params->position(), plugin_params->dynamic_pos_control_by_special_refresh_max_pos());
        return 0;
    }

    bool is_special_refresh_state_valid = false;
    bool is_special_session_refresh_num_invalid = false;
    std::string special_refresh_state_valid_str = params->dyn_pos_control_special_refresh_state_valid();
    std::string special_session_refresh_num_invalid_str = params->dyn_pos_control_special_session_refresh_num_invalid();
    CDEBUG_LOG("dyn_pos_control params special_refresh_state_valid[%s], special_session_refresh_num_invalid[%s],"\
            " refresh_state[%s], session_refresh[%s]",
        special_refresh_state_valid_str.c_str(), special_session_refresh_num_invalid_str.c_str(),
        aspreq_data.refresh_state, aspreq_data.session_refresh);

    try {
        base::StringSplitter sp_rstate(special_refresh_state_valid_str.c_str(), ',');
        while (sp_rstate) {
            std::string refresh_state(sp_rstate.field(), sp_rstate.length());
            // 判断是否命中特殊刷新方式(下拉刷新）
            if (refresh_state == aspreq_data.refresh_state) {
                is_special_refresh_state_valid = true;
                CDEBUG_LOG("special refresh_state[%s]", aspreq_data.refresh_state);
                break;
            }
            ++sp_rstate;
        }
        if (!is_special_refresh_state_valid) {
            CDEBUG_LOG("refresh_state[%s] is not in valid sp refresh_state", aspreq_data.refresh_state);
            // 非下拉刷新方式下的show_ratio
            td.pos_show_ratio_thr = params->dyn_pos_control_show_ratio_thr_other();
            CDEBUG_LOG("is_special_refresh_state_valid[%u], td.pos_show_ratio_thr[%.3lf]",
                    (uint32_t)is_special_refresh_state_valid, td.pos_show_ratio_thr);
            return 0;
        }

        base::StringSplitter sp_rnum(special_session_refresh_num_invalid_str.c_str(), ',');
        while (sp_rnum) {
            std::string refresh_num(sp_rnum.field(), sp_rnum.length());
            if (refresh_num == "-") { // 对session_refresh为空情况进行特殊处理
                refresh_num.clear();
            }
            // 判断是否命中特殊session内刷新次数（首刷）
            if (refresh_num == aspreq_data.session_refresh) {
                is_special_session_refresh_num_invalid = true;
                CDEBUG_LOG("special session_refresh_num[%s]", aspreq_data.session_refresh);
                break;
            }
            ++sp_rnum;
        }
    
    } catch (...) {
        CWARNING_LOG("dyn_pos_control params special_refresh_state_valid[%s], special_session_refresh_num_invalid[%s] split error",
                special_refresh_state_valid_str.c_str(), special_session_refresh_num_invalid_str.c_str());
        return -1;
    }
    CDEBUG_LOG("is_special_refresh_state_valid[%u], is_special_session_refresh_num_invalid[%u]",
            (uint32_t)is_special_refresh_state_valid, (uint32_t)is_special_session_refresh_num_invalid);
    
    td.is_pull_down_refresh_state = is_special_refresh_state_valid;
    td.is_first_session_refresh_num = is_special_session_refresh_num_invalid;

    // 针对下拉 & 非首刷单独设置进位门槛
    if (is_special_refresh_state_valid && !is_special_session_refresh_num_invalid) {
        double dicount_ratio = params->dyn_pos_control_discount_ratio_by_special_refresh_info();
        double ori_user_clk_ratio = td.user_clk_ratio;
        td.user_clk_ratio *= dicount_ratio;
        
        CDEBUG_LOG("dyn pos thr dicount_ratio[%lf], ori_user_clk_ratio[%lf], user_clk_ratio[%lf]",
                dicount_ratio, ori_user_clk_ratio, td.user_clk_ratio);
    }

    // 下拉刷新方式下，分地区、刷次来设置楼层展现比例上限
    if (is_special_refresh_state_valid) {
        set_dyn_position_max_show_ratio_thr(
                q_ctx, params, is_special_session_refresh_num_invalid);
    }

    return 0;
}

// 根据用户消费调整楼层展现比例阈值
char POSITION_SHOW_RATIO_COE[] = "position_show_ratio_coe";
int adjust_position_show_ratio_thr_by_charge_level (
        QueryContext* q_ctx,
        const PositionParams* params) {
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    CHECK_STAT((params != NULL), -1, "params is null");
    ThreadData& td = TD(q_ctx);
       
    int src_id = td.aspreq_data.src_id[0];
    uint32_t adv_position = params->position();
    int feed_charge_level = td.feed_charge_level;
    double show_ratio_coe = 1.0;

    const feed::feedas::new_dict::z::PositionShowRatioCoe::V* show_ratio_coe_item_ptr = NULL;
    if ((show_ratio_coe_item_ptr = PositionShowRatioCoe::seek(
                src_id, adv_position, feed_charge_level)) != NULL) {
        show_ratio_coe = show_ratio_coe_item_ptr->ratio_coe();
        CDEBUG_LOG("show_ratio_coe src_id[%d] pos[%u] charge_level[%d] show_ratio_coe[%lf] "\
                "ori_show_ratio_thr[%lf]", src_id, adv_position, feed_charge_level, 
                show_ratio_coe, td.pos_show_ratio_thr);
    } else {
        CDEBUG_LOG("show_ratio_coe src_id[%d] pos[%u] charge_level[%d] not hit",
                src_id, adv_position, feed_charge_level);
        return 0;
    }

    td.pos_show_ratio_thr *= show_ratio_coe;
    return 0;
}

// 根据active_level调整arpu_level后查show_ratio_coe
int adjust_position_show_ratio_thr_by_adjust_charge_level(
    QueryContext* q_ctx,
    const PositionParams* params) {
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    CHECK_STAT((params != NULL), -1, "params is null");
    ThreadData& td = TD(q_ctx);

    int src_id = td.aspreq_data.src_id[0];
    uint32_t adv_position = params->position();

    // 解析当前active_level对应的调整后的arpu_level
    int feed_active_level = td.feed_eshow_level;
    int arpu_after_decrease = 8;
    if (params->has_arpu_after_decrease_by_active_level()) {
        std::string arpu_after_decrease_by_active_level_str = params->arpu_after_decrease_by_active_level();
        CDEBUG_LOG("cur pos[%u] has set arpu_after_decrease_by_active_level_str[%s] and feed_active_level[%d]", 
                params->position(), arpu_after_decrease_by_active_level_str.c_str(), feed_active_level);
        std::vector<std::string> arpu_after_decrease_by_active_level_vec;
        string_split(arpu_after_decrease_by_active_level_vec, arpu_after_decrease_by_active_level_str.c_str(), ',');
        if (feed_active_level < 0 || feed_active_level >= arpu_after_decrease_by_active_level_vec.size()) {
            CWARNING_LOG("feed_active_level[%d] is invalid and arpu_after_decrease_by_active_level_vec size[%u]", 
                    feed_active_level, arpu_after_decrease_by_active_level_vec.size());
        } else {
            try {
                arpu_after_decrease = boost::lexical_cast<int>(
                        arpu_after_decrease_by_active_level_vec[feed_active_level]);
                CDEBUG_LOG("feed_active_level[%d] is valid and get arpu_after_decrease[%d]", 
                        feed_active_level, arpu_after_decrease);
            } catch (const boost::bad_lexical_cast &e) {
                CWARNING_LOG("exception:%s", e.what());
                arpu_after_decrease = 8;
            }
        }
    }

    int feed_charge_level = td.feed_charge_level;
    int feed_charge_level_adjust = std::min(feed_charge_level, arpu_after_decrease);
    td.feed_charge_level_adjust_by_active_level = feed_charge_level_adjust;
    CDEBUG_LOG("ori feed_charge_level[%d] arpu_after_decrease[%d] and feed_charge_level_adjust[%d]", 
            feed_charge_level, arpu_after_decrease, feed_charge_level_adjust);
    
    double show_ratio_coe = 1.0;
    const feed::feedas::new_dict::z::PositionShowRatioCoe::V* show_ratio_coe_item_ptr = NULL;
    if ((show_ratio_coe_item_ptr = PositionShowRatioCoe::seek(
                src_id, adv_position, feed_charge_level_adjust)) != NULL) {
        show_ratio_coe = show_ratio_coe_item_ptr->ratio_coe();
        CDEBUG_LOG("show_ratio_by_adjust_arpu src_id[%d] pos[%u] adjust_charge_level[%d] show_ratio_coe[%lf] "\
                "ori_show_ratio_thr[%lf]", src_id, adv_position, feed_charge_level_adjust, 
                show_ratio_coe, td.pos_show_ratio_thr);
    } else {
        CDEBUG_LOG("show_ratio_by_adjust_arpu src_id[%d] pos[%u] adjust_charge_level[%d] not hit",
                src_id, adv_position, feed_charge_level_adjust);
        return 0;
    }

    td.pos_show_ratio_thr *= show_ratio_coe;
    return 0;
}

// 根据频道channel_id调整楼层展现比例阈值
char POSITION_SHOW_RATIO_BY_CHANNELID_COE[] = "position_show_ratio_by_channelid_coe";
int adjust_position_show_ratio_thr_by_channel_id (
        QueryContext* q_ctx,
        const PositionParams* params) {
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    CHECK_STAT((params != NULL), -1, "params is null");
    ThreadData& td = TD(q_ctx);

    int src_id = td.aspreq_data.src_id[0];
    uint32_t position = params->position();
    std::string channel_id = td.aspreq_data.channel_id;
    double show_ratio_coe = 1.0;

    const feed::feedas::new_dict::z::PositionShowRatioByChannelid::V* show_ratio_coe_item_ptr = NULL;
    if ((show_ratio_coe_item_ptr = PositionShowRatioByChannelid::seek(
                src_id, position, channel_id.c_str())) != NULL) {
        show_ratio_coe = show_ratio_coe_item_ptr->ratio_coe();
        CDEBUG_LOG("show_ratio_coe src_id[%d] pos[%u] channel_id[%s] show_ratio_coe[%lf] "\
            "ori_show_ratio_thr[%lf]", src_id, position, channel_id.c_str(),
            show_ratio_coe, td.pos_show_ratio_thr);
    } else {
        CDEBUG_LOG("show_ratio_coe src_id[%d] pos[%u] channel_id[%s] not hit",
            src_id, position, channel_id.c_str());
        return 0;
    }

    td.pos_show_ratio_thr *= show_ratio_coe;
    return 0;
}

int adjust_position_show_ratio_thr_by_app_version (
        QueryContext* q_ctx,
        const PositionParams* params) {
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    CHECK_STAT((params != NULL), -1, "params is null");
    ThreadData& td = TD(q_ctx);

    double show_ratio_coe = 1.0;
    if (td.aspreq_data.baidulite) {
        show_ratio_coe = params->position_show_ratio_coe_lite();   
        CDEBUG_LOG("cur position_show_ratio_coe_lite[%lf] for lite_version in position[%u]", 
                show_ratio_coe, params->position());
    }

    td.pos_show_ratio_thr *= show_ratio_coe;
    return 0;
}

// 下拉刷新方式下，根据广告mt调节show_ratio
int adjust_position_show_ratio_by_adv_mtid (
        QueryContext* q_ctx, 
        const PositionParams* params, 
        advt_data_t* adv) {
    CHECK_STAT((adv != NULL), -1, "adv is null");
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    CHECK_STAT((params != NULL), -1, "params is null");
    
    ThreadData& td = TD(q_ctx);
    std::string adv_mtid_blk_list = "";
    double show_ratio_coe = 1.0;

    // 根据是否是session内首刷，使用不同的mtid列表
    if (td.is_first_session_refresh_num
            && params->has_pos_first_session_refresh_mtid_blk_list()) {
        adv_mtid_blk_list = params->pos_first_session_refresh_mtid_blk_list();
        show_ratio_coe = params->pos_first_session_refresh_mtid_show_ratio_coe();
    } else if (params->has_pos_other_session_refresh_mtid_blk_list()){
        adv_mtid_blk_list = params->pos_other_session_refresh_mtid_blk_list();
        show_ratio_coe = params->pos_other_session_refresh_mtid_show_ratio_coe();
    }
    
    if (is_src_in_config(adv_mtid_blk_list, adv->mt_id)) {
        td.pos_show_ratio_thr *= show_ratio_coe;
    }
    
    CDEBUG_LOG("adv[%lu] mt[%u] mt_blk_list[%s] show_ratio_thr[%lf] show_ratio_coe[%lf]"\
            " is_pull_down_refresh_state[%u] is_first_session_refresh[%u]",
            adv->idea_id, 
            adv->mt_id,
            adv_mtid_blk_list.c_str(),
            td.pos_show_ratio_thr,
            show_ratio_coe,
            (uint32_t)td.is_pull_down_refresh_state, 
            (uint32_t)td.is_first_session_refresh_num);
    return 0;
}

// ?????????Ż?
int adjust_position_show_ratio_thr_by_first_screen_optimize (
        QueryContext* q_ctx,
        const PositionParams* params,
        advt_data_t* adv,
        std::string monitor_name) {
    
    CHECK_STAT((adv != NULL), -1, "adv is null");
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    CHECK_STAT((params != NULL), -1, "params is null");

    ThreadData& td = TD(q_ctx);
    double show_ratio_coe = 1.0;
    // ??????Ļ?ߴ??????????鱣??
    if (td.aspreq_data.screen_height >= params->first_screen_screen_height_blk_thr()) {
        CDEBUG_LOG("screen_height[%d] bigger than screen_height_blk_thr[%d]"\
                " no change",
                td.aspreq_data.screen_height,
                params->first_screen_screen_height_blk_thr());
        // ????
        {
            ubmonitor::monitor_record_general_value(q_ctx, show_ratio_coe, "dy_eshow_ratio_fir_screen",
                    monitor_name.c_str());
        }
        return 0;
    }

    if (td.aspreq_data.screen_height == 0
            || td.aspreq_data.screen_width == 0) {
        CWARNING_LOG("screen_height or screen_width is 0, invalid, no change!");
        // ????
        {
            ubmonitor::monitor_record_general_value(q_ctx, show_ratio_coe, "dy_eshow_ratio_fir_screen",
                    monitor_name.c_str());
        }
        return 0;
    }

    double screen_scale = td.aspreq_data.screen_height * 1.0 / td.aspreq_data.screen_width;
    if (g_switches_on(adjust_pos_show_ratio_thr_by_screen_scale)
            && screen_scale >= params->first_screen_screen_scale_blk_thr()) {
        CDEBUG_LOG("screen_scale[%lf] bigger than screen_scale_blk_thr[%lf]"\
                " no change",
                screen_scale,
                params->first_screen_screen_scale_blk_thr());
        // ????
        {
            ubmonitor::monitor_record_general_value(q_ctx, show_ratio_coe, "dy_eshow_ratio_fir_screen",
                    monitor_name.c_str());
        }
        return 0;
    }

    show_ratio_coe *= params->first_screen_screen_height_blk_show_ratio_coe();
    td.pos_show_ratio_thr *= show_ratio_coe;
    CDEBUG_LOG("cur arpu_level[%u]"\
            " screen_height[%d] screen_height_blk_thr[%d]"\
            " adv[%lu] mt[%u]"\
            " show_ratio_coe[%lf] pos_show_ratio_thr[%lf]",
            td.feed_charge_level,
            td.aspreq_data.screen_height,
            params->first_screen_screen_height_blk_thr(),
            adv->idea_id,
            adv->mt_id,
            show_ratio_coe,
            td.pos_show_ratio_thr);
    // ????
    {
        ubmonitor::monitor_record_general_value(q_ctx, show_ratio_coe, "dy_eshow_ratio_fir_screen",
                monitor_name.c_str());
    }
    return 0;
}

// 基于楼层展现比例限制的进位准入控制
bool is_stop_promotion_with_pos_show_ratio_thr (
        QueryContext* q_ctx,
        const PluginParams* plugin_params,
        const PositionParams* params,
        advt_data_t* adv,
        std::string monitor_name) {
    CHECK_STAT((q_ctx != NULL), false, "q_ctx is null");
    CHECK_STAT((params != NULL), false, "params is null");
    CHECK_STAT((adv != NULL), false, "adv is null");
    ThreadData& td = TD(q_ctx);

    if (g_switches_on(enable_idea_gr_pos_whitelist_ubmq_revise)
            && params->position() > plugin_params->stop_promotion_with_pos_show_ratio_thr_max_pos()) {
        CDEBUG_LOG("adv[%lu] pos[%u] bigger than stop_promotion_with_pos_show_ratio_thr_max_pos[%u] so promote",
                adv->idea_id, params->position(), plugin_params->stop_promotion_with_pos_show_ratio_thr_max_pos());
        return false;
    }
    
    // 根据channel_id调节show_ratio
    if (g_switches_on(adjust_pos_show_ratio_thr_by_channel_id)) {
        adjust_position_show_ratio_thr_by_channel_id(q_ctx, params);
    }

    // 下拉刷新方式下，根据广告mt调节show_ratio
    if (g_switches_on(position_control_by_refresh_info_and_mtid)
            && td.is_pull_down_refresh_state) {
        adjust_position_show_ratio_by_adv_mtid(q_ctx, params, adv);
    }

    // 根据是否是极速版调节show_ratio
    if (g_switches_on(adjust_pos_show_ratio_thr_by_app_version)) {
        adjust_position_show_ratio_thr_by_app_version(q_ctx, params);
    }

    // ?????????Ż?????show ratio
    if (g_switches_on(adjust_pos_show_ratio_thr_by_first_screen_optimize)
            && td.is_pull_down_refresh_state) {
        adjust_position_show_ratio_thr_by_first_screen_optimize(q_ctx, params, adv, monitor_name);
    }

    int target_position = (int)params->position();
    double prob = 0.0;
    prob = td.position_prob_map[target_position];
    CDEBUG_LOG("prob[%lf] for target_position[%d] pos_show_ratio_thr[%lf]", 
            prob, target_position, td.pos_show_ratio_thr);
    if (prob > td.pos_show_ratio_thr) { 
        {
            ubmonitor::monitor_record_general_value(q_ctx, 1.0, "dy_eshow_ratio_thr",
                    monitor_name.c_str());
        }
        return true;
    }
    {
        ubmonitor::monitor_record_general_value(q_ctx, 0.0, "dy_eshow_ratio_thr",
                monitor_name.c_str());
    }
    return false;
}

// 设置阅后推异步pv楼层进位打折系数
int dynamic_pos_control_by_feed_async_ad (
        QueryContext* q_ctx,
        const PositionParams* params) {
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    CHECK_STAT((params != NULL), -1, "params is null");
    ThreadData& td = TD(q_ctx);

    int ori_position = (int)params->orig_position();
    int target_position = (int)params->position();
    if (ori_position < target_position) {
        return -1;
    }
    int position_step = ori_position - target_position;
    int feed_info_num_from_last_ad = abs(td.aspreq_data.feed_async_pos_min_val);
    int floor_min_interval = abs(params->async_ad_floor_min_interval());
    
    CDEBUG_LOG("async_ad position_step[%d] ori user_clk_ratio[%lf]", 
            position_step, td.user_clk_ratio);
    // 两条广告之间的自然资讯条数 - 进楼step 需大于等于 广告楼层最小间隔数
    if (feed_info_num_from_last_ad - position_step >= floor_min_interval
            && (!g_switches_on(async_pv_pos_ratio_adjust_fix) || feed_info_num_from_last_ad < 1000)
            && floor_min_interval < 1000) { // 超过1000则为非法值，说明上游没有下发异步pv混排相关字段
        double discount_ratio = params->async_ad_admit_discount_ratio();
        td.user_clk_ratio *= discount_ratio; // 令user_clk_ratio乘以一个准入的进楼打折系数
    } else {
        double discount_ratio = params->async_ad_prohibit_discount_ratio();
        td.user_clk_ratio = discount_ratio; // 令user_clk_ratio等于一个（较大的）进楼门槛系数
    }
    CDEBUG_LOG("async_ad floor_min_interval[%d] user_clk_ratio[%lf] after adjust", 
            floor_min_interval, td.user_clk_ratio);

    return 0;
}

// 好看进特定楼层准入控制
// 控制条件：session刷次、行业白名单、样式、时间阈值
char ENBALE_FIRST_FLOOR_TRADE_WHITELIST[] = "enable_first_floor_trade_whitelist";
bool admit_enter_specific_position (
        QueryContext* q_ctx,
        const PositionParams* params,
        iterator& iter) {
    CHECK_STAT((q_ctx != NULL && params != NULL), false, "qctx or params is NULL");

    advt_data_t* adv = *iter;
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    uint32_t target_adv_position = params->position();
    CDEBUG_LOG("start admit_enter_specific_position function");

    // session特殊刷次不进楼（首刷和距离上次广告请求时间特别短的二刷）
    uint64_t last_ad_time = 0; // 最近广告的请求时间
    if (NULL != aspreq_data.last_refresh_time && '\0' != aspreq_data.last_refresh_time[0]) {
        convert_to_uint64(aspreq_data.last_refresh_time, &last_ad_time);
    }
    CDEBUG_LOG("last_ad_time[%lu]", last_ad_time);
    uint64_t last_ad_time_interval = time(NULL) - last_ad_time;
    std::string invalid_enter_floor_session_refresh_list = params->invalid_enter_floor_session_refresh_list();
    CDEBUG_LOG("invalid_enter_floor_session_refresh_list[%s], session_refresh[%s]",
        invalid_enter_floor_session_refresh_list.c_str(), aspreq_data.session_refresh);
    if ('\0' == aspreq_data.session_refresh[0] ||
            is_string_in_config(invalid_enter_floor_session_refresh_list, aspreq_data.session_refresh)) {
        CDEBUG_LOG("the session_refresh[%s] is not allowed to enter floor", 
                aspreq_data.session_refresh);
        return false;
    }
    if (2 == atoi(aspreq_data.session_refresh) &&
            last_ad_time_interval < params->session_enter_floor_short_time_thr()) {
        CDEBUG_LOG("the session_refresh[%s] can not enter floor since last_ad_time_interval[%lu] is too short",
                aspreq_data.session_refresh, last_ad_time_interval);
        return false;
    }

    // 是否命中行业白名单
    uint32_t trade = adv->meg_trade2;

    if (EnableFirstFloorTradeWhitelist::seek(trade) == NULL) {
        CDEBUG_LOG("the adv[%lu] trade2[%u] not hit the enable_first_floor_trade_whitelist", 
            adv->idea_id, trade);
        return false;
    } 
    CDEBUG_LOG("the adv[%lu] trade2[%u] hit the enable_first_floor_trade_whitelist", 
        adv->idea_id, trade);
    // 是否满足样式（自提视频）
    if (params->has_enable_enter_floor_mt_list()) {
        std::string mt_list = params->enable_enter_floor_mt_list();
        std::string archi_tag_list = params->disable_enter_floor_archi_tag_list();
        if (!is_mt_in_config(mt_list, adv->ori_mt_id) ||
                is_mt_in_config(archi_tag_list, adv->archi_tag)) { // 程序化合成视频也不进楼
            CDEBUG_LOG("the adv[%lu] ori_mt_id[%u] is not ziti video or archi_tag[%u] ARCHI video",
                adv->idea_id, adv->ori_mt_id, adv->archi_tag);
            return false;
        }
        CDEBUG_LOG("the adv[%lu] ori_mt_id[%u] is ziti video", 
            adv->idea_id, adv->ori_mt_id);
    } else {
        CDEBUG_LOG("there is no enable_enter_floor_mt_list in params");
        return false;
    }

    // 是否满足时间控制
    CDEBUG_LOG("show_info string[%s]", aspreq_data.shown_info.c_str());
    uint64_t last_target_pos_time = 0; // 上次该楼层展示的时间
    try {
        bsl::ResourcePool* p_resource_pool = REQ_RP(q_ctx);
        bsl::var::GBKJsonDeserializer jd(*p_resource_pool);
        bsl::var::IVar& ivar = jd.deserialize(aspreq_data.shown_info.c_str());
        if (ivar.is_null() || ivar["pv"].is_null()) {
            CDEBUG_LOG("process shown_info json[%s] fail for null json or null pv",
                    aspreq_data.shown_info.c_str());
            return true;
        }
        bsl::var::IVar& pv_ivar = ivar["pv"];
        // 遍历showinfo，得到该楼层最近出广告的时间
        for (uint32_t pv_index = 0; pv_index < pv_ivar.size(); ++pv_index) {
            bsl::var::IVar& t_ivar = pv_ivar[pv_index]["t"];
            if (t_ivar.is_null()) {
                continue;
            }
            uint64_t pv_time = t_ivar.to_uint64();
            if (last_target_pos_time >= pv_time) {
                continue;
            }
            bsl::var::IVar& ad_ivar = pv_ivar[pv_index]["ad"];
            if (ad_ivar.is_null()) {
                CDEBUG_LOG("process pv_index[%u] json[%s] fail for null ad",
                        pv_index, aspreq_data.shown_info.c_str());
                continue;
            }
            for (uint32_t ad_index = 0; ad_index < ad_ivar.size(); ++ad_index) {
                bsl::var::IVar& ad = ad_ivar[ad_index];
                if (!ad["loc"].is_null() &&
                        ad["loc"].to_uint32() == target_adv_position) {
                    last_target_pos_time = pv_time;
                    break;
                }
            }
        }
        CDEBUG_LOG("last_target_pos_time[%lu]", last_target_pos_time);
        uint64_t time_interval = time(NULL) - last_target_pos_time;
        if (time_interval < params->enter_floor_time_thr()) {
            CDEBUG_LOG("time_interval[%lu] < enter_floor_time_thr[%lu]", 
                time_interval, params->enter_floor_time_thr());
            return false;
        }
    } catch (const bsl::Exception& cre) {
        CWARNING_LOG("except:%s", cre.what());
        CWARNING_LOG("except:%s", cre.stack());
        CWARNING_LOG("process shown_info json[%s] fail.", aspreq_data.shown_info.c_str());
        return false;
    } catch (...) {
        CWARNING_LOG("process shown_info json[%s] fail for sth except happened",
                aspreq_data.shown_info.c_str());
        return false;
    }

    // 好看非特定调起方式，必须满足特定刷次后才能进楼
    std::string scheme_from_whitelist = params->scheme_from_whitelist();
    if (!is_intvalue_in_config(scheme_from_whitelist, aspreq_data.scheme_from)) {
        if (atoi(aspreq_data.session_refresh) < params->session_refresh_thr()) {
            CDEBUG_LOG("session_refresh[%s] < session_refresh_thr[%u]", 
                aspreq_data.session_refresh, params->session_refresh_thr());
            return false;
        }
    }
    CDEBUG_LOG("the adv[%lu] enter specific position is admitted", (*iter)->idea_id);
    return true;
}

// 基于ocpc门槛动态提升广告位次
int set_position_dynamic_if_ocpc (
         QueryContext* q_ctx,
         const PositionParams* params,
         iterator& iter,
         uint32_t rank) {
    advt_data_t* adv = *iter;
    ThreadData& td = TD(q_ctx);
    
    uint32_t target_adv_position = params->position();
    uint32_t orig_adv_position = params->orig_position();
    if (orig_adv_position < target_adv_position) {
        return -1;
    }
    double cpm = adv->pricesort_q * adv->bid;
    if (params->process_position_with_ubmq()) {
        CDEBUG_LOG("adv[%lu] asq cpm[%lf]", adv->idea_id, cpm);
        cpm = 0;
        CDEBUG_LOG("adv[%lu] usq cpm[%lf]", adv->idea_id, cpm);
    }

    if (adv->bid_type == CPM_BID_TYPE && 
            adv->ocpm_level != FROM_OCPC_SECOND_LEVEL) {
        cpm = adv->bid * (Q_FACTOR / 10000);
        CDEBUG_LOG("cpm_adv[%lu] calc cpm[%0.1f]", adv->idea_id, cpm);
    }
    CDEBUG_LOG("the cpm,pricesort_q and bid for adv[%lu] is: [%0.1f],[%lu],[%u]", adv->idea_id, cpm, adv->pricesort_q, adv->bid());

    double ctr_thr_7to5 = MAX_THR;
    double cpm_thr_7to5 = 0.0;
    double ctr_thr_7to5_ocpc = MAX_THR;
    double cpm_thr_7to5_ocpc = 0.0;
    double ctr_thr_7to5_abs = params->pos_ctr_thr();
    double cpm_thr_7to5_abs = params->pos_cpm_thr();
    double ctr_thr_7to5_ocpc_ratio = params->pos_ocpc_ctr_thr_ratio(); 
    double cpm_thr_7to5_ocpc_ratio = params->pos_ocpc_cpm_thr_ratio();

    CDEBUG_LOG("the pos_ocpc_ctr_thr_ratio for adv[%lu] is: [%0.3f]", adv->idea_id, ctr_thr_7to5_ocpc_ratio);
    CDEBUG_LOG("the pos_ocpc_cpm_thr_ratio for adv[%lu] is: [%0.3f]", adv->idea_id, cpm_thr_7to5_ocpc_ratio);

    // 错误ratio值修正
    if (ctr_thr_7to5_ocpc_ratio <= 0) {
        ctr_thr_7to5_ocpc_ratio = 1.0;
    }
    if (cpm_thr_7to5_ocpc_ratio <= 0) {
        cpm_thr_7to5_ocpc_ratio = 1.0;
    }
    
    // set thr use absolute
    CDEBUG_LOG("the abs threshold for adv[%lu] is: ctr:[%0.3f], cpm:[%0.3f]",
            adv->idea_id, ctr_thr_7to5_abs, cpm_thr_7to5_abs);
    ctr_thr_7to5_ocpc = ctr_thr_7to5_abs * ctr_thr_7to5_ocpc_ratio;
    cpm_thr_7to5_ocpc = cpm_thr_7to5_abs * cpm_thr_7to5_ocpc_ratio;
    
    // change the ctr thr, use user infomation
    if (g_switches_on(postion_ctr_ratio)) {
        change_position_ctr_thr(q_ctx, params, ctr_thr_7to5_ocpc);
    }

    // change the ctr thr, use user clk info
    if (g_switches_on(last_pv_user_clk_info)) {
        ctr_thr_7to5_ocpc = ctr_thr_7to5_ocpc * td.user_clk_ratio;
        ctr_thr_7to5 = ctr_thr_7to5 * td.user_clk_ratio;
        cpm_thr_7to5_ocpc = cpm_thr_7to5_ocpc * td.user_clk_ratio;
        CDEBUG_LOG("ocpc_ctr_thr: the new ocpc ctr thr after "
                "user_clk_info for adv[%lu] is: [%.3f]", adv->idea_id, ctr_thr_7to5_ocpc);
        CDEBUG_LOG("ctr_thr: the new ctr after user_clk_info for adv[%lu] is: [%.3f]", adv->idea_id, ctr_thr_7to5);
        CDEBUG_LOG("ocpc_cpm_thr: the new ocpc cpm thr after "
                "user_clk_info for adv[%lu] is: [%.3f]", adv->idea_id, cpm_thr_7to5_ocpc);
    }
    CDEBUG_LOG("the new ctr threshold for adv[%lu] is: [%0.3f]", adv->idea_id, ctr_thr_7to5);
    CDEBUG_LOG("the new ocpc ctr threshold for adv[%lu] is: [%0.3f]", adv->idea_id, ctr_thr_7to5_ocpc);
    CDEBUG_LOG("the new ocpc cpm threshold for adv[%lu] is: [%0.3f]", adv->idea_id, cpm_thr_7to5_ocpc);
    
    adv->position_change_mincpm = cpm_thr_7to5_ocpc;
    CDEBUG_LOG("the bid_type[%u], ocpc_level[%u], orig_ctrq[%u] for adv[%lu]", 
            adv->bid_type, adv->ocpc_level, adv->orig_ctrq, adv->idea_id);
    CDEBUG_LOG("in if ocpc ctrq[%u] for adv[%lu]", adv->ctrq, adv->idea_id);
    
    // 当广告主采用的是ocpc竞价方式，则基于ocpc门槛来决定是否提升位次
    if (adv->bid_type == OCPC_BID_TYPE &&
            adv->ocpc_level == OCPC_SECOND_LEVEL &&
            ((params->process_position_with_ubmq() && adv->ubmq > ctr_thr_7to5_ocpc) 
            || (!(params->process_position_with_ubmq()) && adv->ctrq > ctr_thr_7to5_ocpc))) { // use ctrq to check
            CDEBUG_LOG("the adv[%lu] ubmq[%u], ctrq[%u]", adv->idea_id, adv->ubmq, adv->ctrq);
        if (cpm >= cpm_thr_7to5_ocpc) {
            adv->position = target_adv_position;
            adv->position_step = orig_adv_position - target_adv_position;
            adv->position_change_reason = OCPC_CTR_THR_CAUSED;
            CDEBUG_LOG("the adv[%lu] position has risen by [%u] and position raise to [%u] is because [%u]", 
                    adv->idea_id, adv->position_step, adv->position, adv->position_change_reason);
            
            return 0;
        }
    }    

    CDEBUG_LOG("There is no promotion in adv[%lu] with strategy [%u]", 
            adv->idea_id, adv->position_change_reason);

    return -1;
}

// 基于ctr门槛来动态调整广告位次
int set_position_dynamic_use_ctr_thr(
        QueryContext* q_ctx,
        const PositionParams* params,
        iterator& iter,
        uint32_t rank) {
    advt_data_t* adv = *iter;
    ThreadData& td = TD(q_ctx);

    uint32_t target_adv_position = params->position();
    uint32_t orig_adv_position = params->orig_position();
    if (orig_adv_position < target_adv_position) {
        return -1;
    }
    double cpm = adv->pricesort_q * adv->bid;
    if (params->process_position_with_ubmq()) {
        CDEBUG_LOG("adv[%lu] asq cpm[%lf]", adv->idea_id, cpm);
        cpm = 0;
        CDEBUG_LOG("adv[%lu] usq cpm[%lf]", adv->idea_id, cpm);
    }

    if (adv->bid_type == CPM_BID_TYPE 
            && adv->ocpm_level != FROM_OCPC_SECOND_LEVEL) {
        cpm = adv->bid * (Q_FACTOR / 10000);
        CDEBUG_LOG("cpm_adv[%lu] calc cpm[%0.1f]", adv->idea_id, cpm);
    }
    CDEBUG_LOG("the cpm,pricesort_q and bid for adv[%lu] is: [%0.1f],[%lu],[%u]", adv->idea_id, cpm, adv->pricesort_q, adv->bid());

    double ctr_thr_7to5 = MAX_THR;
    double cpm_thr_7to5 = 0.0;
    double ctr_thr_7to5_abs = params->pos_ctr_thr();
    double cpm_thr_7to5_abs = params->pos_cpm_thr();
    
    // set thr use absolute
    CDEBUG_LOG("the abs threshold for adv[%lu] is: ctr:[%0.3f], cpm:[%0.3f]",
            adv->idea_id, ctr_thr_7to5_abs, cpm_thr_7to5_abs);
    ctr_thr_7to5 = ctr_thr_7to5_abs;
    cpm_thr_7to5 = cpm_thr_7to5_abs;

    // change the ctr thr, use user infomation
    if (g_switches_on(postion_ctr_ratio)) {
        change_position_ctr_thr(q_ctx, params, ctr_thr_7to5);
    }
    CDEBUG_LOG("the new ctr threshold for adv[%lu] is: [%0.3f]", adv->idea_id, ctr_thr_7to5);
    CDEBUG_LOG("the new cpm threshold for adv[%lu] is: [%0.3f]", adv->idea_id, cpm_thr_7to5);
    
    // change the ctr thr, use user clk info
    if (g_switches_on(last_pv_user_clk_info)) {
        ctr_thr_7to5 = ctr_thr_7to5 * td.user_clk_ratio;
        cpm_thr_7to5 = cpm_thr_7to5 * td.user_clk_ratio;
        CDEBUG_LOG("ctr_thr: the new ctr after user_clk_info for adv[%lu] is: [%.3f]", adv->idea_id, ctr_thr_7to5);
        CDEBUG_LOG("cpm_thr: the new ocpc cpm thr after user_clk_info for adv[%lu] is: [%.3f]", adv->idea_id, cpm_thr_7to5);
    }

    adv->position_change_mincpm = cpm_thr_7to5;
    CDEBUG_LOG("the orig_ctrq for adv[%lu] is: [%u]", adv->idea_id, adv->orig_ctrq);
    CDEBUG_LOG("the ctrq for adv[%lu] is: [%u]", adv->idea_id, adv->ctrq);
    
    if ((params->process_position_with_ubmq() && adv->ubmq > ctr_thr_7to5) 
            || (!(params->process_position_with_ubmq()) && adv->ctrq > ctr_thr_7to5)) { // use ctrq to check
        CDEBUG_LOG("the adv[%lu] ubmq[%u], ctrq[%u]", adv->idea_id, adv->ubmq, adv->ctrq);
        if (cpm >= cpm_thr_7to5) {
            adv->position = target_adv_position;
            adv->position_step = orig_adv_position - target_adv_position;
            adv->position_change_reason = CTR_THR_CAUSED;
            CDEBUG_LOG("the adv[%lu] position has risen by [%u] and position raise to [%u] is because [%u]", 
                    adv->idea_id, adv->position_step, adv->position, adv->position_change_reason);
            
            return 0;
        }    
    }

    CDEBUG_LOG("There is no promotion in adv[%lu] with strategy [%u]",
            adv->idea_id, adv->position_change_reason);
    return -1;
}

int set_prog_position_dynamic_use_prog_material_thr(
        QueryContext* q_ctx,
        const PositionParams* params,
        iterator& iter,
        uint32_t rank) {
    ThreadData& td = TD(q_ctx);
    advt_data_t* adv = *iter;
    uint32_t target_adv_position = params->position();
    uint32_t orig_adv_position = params->orig_position();
    if (orig_adv_position < target_adv_position) {
        return -1;
    }
   
    //get prog_material thr
    double pos_prog_thr_7to5 = params->pos_prog_material_thr() > 0 ? params->pos_prog_material_thr() : MAX_THR;
    CDEBUG_LOG("the prog masterila for adv[%lu] is: [%f] and prog_material threshold is : [%.3f]", 
            adv->idea_id, adv->program_adv_material_q, pos_prog_thr_7to5);
   
    // get ctr abs and ctr_ratio
    double ctr_thr_7to5_abs = params->pos_ctr_thr();
    double ctr_thr_prog_material_ratio = params->pos_prog_material_ctr_ratio() > 0 ? params->pos_prog_material_ctr_ratio() : 1.0; 
    CDEBUG_LOG("the adv[%lu]'s ctr_thr_7to5_abs: [%0.3f], pos_prog_material_ctr_ratio: [%0.3f]",
            adv->idea_id, ctr_thr_7to5_abs, ctr_thr_prog_material_ratio);
   
    //cal ctr thr
    double ctr_thr_7to5 = ctr_thr_7to5_abs * ctr_thr_prog_material_ratio;
    CDEBUG_LOG("the ctr threshold for adv[%lu] is: [%0.3f]", adv->idea_id, ctr_thr_7to5);
    
    // change the ctr thr, use user infomation
    if (g_switches_on(postion_ctr_ratio)) {
        change_position_ctr_thr(q_ctx, params, ctr_thr_7to5);
        CDEBUG_LOG("the new ctr threshold for adv[%lu] is: [%0.3f]", adv->idea_id, ctr_thr_7to5);
    }
   
    // change the ctr thr, use user clk info
    if (g_switches_on(last_pv_user_clk_info)) {
        ctr_thr_7to5 = ctr_thr_7to5 * td.user_clk_ratio;
        CDEBUG_LOG("ctr_thr: the new ctr after user_clk_info for adv[%lu] is: [%0.3lf]", adv->idea_id, ctr_thr_7to5);
    }
    
    //not promotion
    if (adv->program_adv_material_q <= pos_prog_thr_7to5 || 
            ((params->process_position_with_ubmq() && adv->ubmq <= ctr_thr_7to5) 
            || (!(params->process_position_with_ubmq()) && adv->ctrq <= ctr_thr_7to5))) { // use ctrq to check
        CDEBUG_LOG("the adv[%lu] ubmq[%u], ctrq[%u]", adv->idea_id, adv->ubmq, adv->ctrq);
        CDEBUG_LOG("There is no promotion in adv[%lu] with strategy [%lu]", adv->idea_id, adv->position_change_reason);
        return -1;
    }

    //promotion
    adv->position = target_adv_position;
    adv->position_step = orig_adv_position - target_adv_position;
    adv->position_change_reason = PROG_MATERIAL_THR_CAUSED;
    CDEBUG_LOG("the adv[%lu] position has risen by [%u] and position raise to [%u] is because [%u]", 
            adv->idea_id, adv->position_step, adv->position, adv->position_change_reason);
    return 0;
}

// 广告位动态变换公共进位逻辑判断
bool pro_pos_condition(
        QueryContext* q_ctx,
        const PluginParams* plugin_params,
        const PositionParams* params,
        iterator& iter, 
        uint32_t rank,
        std::string monitor_name) {
    if (q_ctx == NULL) {
        CDEBUG_LOG("q_ctx is NULL");
        return false;
    }
    // rank相等则继续，不想等则不再读下面的配置
    if (g_switches_on(add_rank_info)) {
        if (rank != params->rank()) {
            CDEBUG_LOG("adv[%lu] rank[%u] unequel to rank[%u] in PositionParams",
                    (*iter)->idea_id, rank, params->rank());
            return false;
        }
    }
    advt_data_t* adv = *iter;
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    CDEBUG_LOG("adv[%lu] refresh_state[%s],session_refresh_num[%s]", 
            adv->idea_id, aspreq_data.refresh_state, aspreq_data.session_refresh_num);

    if (g_switches_on(enable_idea_gr_pos_whitelist_ubmq_revise)
            && params->position() > plugin_params->pro_pos_condition_max_pos()) {
        CDEBUG_LOG("adv[%lu] pos[%u] bigger than pro_pos_condition_max_pos[%u] so promote",
                adv->idea_id, params->position(), plugin_params->pro_pos_condition_max_pos());
        return true;
    }

    // 命中位置控制黑名单的不进行进位
    if (g_switches_on(process_7to5_position_control_blk)
        && hit_position_control_blk(q_ctx, adv, params, rank)) {
        CDEBUG_LOG("the adv[%lu] stop position promotion, because hit_position_control_blk",
                adv->idea_id);
        {
            ubmonitor::monitor_record_general_value(q_ctx, 1.0, "pos_stop_pro_pos_control_blk",
                    monitor_name.c_str());
        }
        if (g_switches_on(enable_whitelist_in_position_blk_control) 
                && is_hit_whitelist_in_position_blk_control(q_ctx, adv, params, rank)) {
            CDEBUG_LOG("adv[%lu] hit_position_control_blk first but then hit whitelist_in_blk_control", 
                    adv->idea_id);    
            {
                ubmonitor::monitor_record_general_value(q_ctx, 1.0, "pos_pro_after_hit_pos_blk", monitor_name.c_str());
            }
        } else {
            CDEBUG_LOG("adv[%lu] hit_position_control_blk first and then not hit whitelist_in_blk_control", 
                    adv->idea_id);
            {
                ubmonitor::monitor_record_general_value(q_ctx, 0.0, "pos_pro_after_hit_pos_blk", monitor_name.c_str());
            }
            return false;
        }
    }
    {
        ubmonitor::monitor_record_general_value(q_ctx, 0.0, "pos_stop_pro_pos_control_blk",
                monitor_name.c_str());
    }

    // 对于首屏广告若没有命中白名单则不进行进位
    if (g_switches_on(process_position_control_whitelist)
        && !is_hit_position_control_whitelist(q_ctx, adv, plugin_params, params, rank, monitor_name)) {
        CDEBUG_LOG("the adv[%lu] stop process position promotion, because not hit position_control_whitelist",
                adv->idea_id);
        if (g_switches_on(process_position_control_by_location)) {
            // 非一线城市，可以突破4楼白名单的限制
            if (g_switches_on(process_position_control_by_pid)) {
                if (is_hit_pid_cid_blklist(q_ctx)) {
                    CDEBUG_LOG("the adv[%lu] hit pid_cid_blklist", adv->idea_id);
                    return false;
                }
                CDEBUG_LOG("the adv[%lu] not hit pid_cid_blklist", adv->idea_id);
            }
            // record white adv 
            if (g_switches_on(record_is_white_ad_floor4)) {
                adv->is_white_ad_floor4 = 1;
            }
        } else {
            return false;    
        }
    }

    bool refresh_state_ok = false;
    if (g_switches_on(pos_pro_by_refresh_state)) {
        if (params->has_valid_refresh_state()) {
            std::string valid_refresh_state = params->valid_refresh_state(); 
            CDEBUG_LOG("valid_refresh_state[%s] for adv[%lu]", 
                    valid_refresh_state.c_str(), adv->idea_id);
            if (valid_refresh_state.compare("*") == 0) {
                CDEBUG_LOG("adv[%lu] all refresh_state is ok", (*iter)->idea_id);
                refresh_state_ok = true;
            } else {
                std::vector<std::string> valid_refresh_state_list;
                string_split(valid_refresh_state_list, valid_refresh_state.c_str(), ',');

                vector<std::string>::iterator it = valid_refresh_state_list.begin();
                for (; it != valid_refresh_state_list.end(); ++it) {
                    CDEBUG_LOG("cur_scan_refresh_state[%s]", (*it).c_str());
                    if ((*it).compare(aspreq_data.refresh_state) == 0) {
                        CDEBUG_LOG("adv[%lu] refresh_state is ok", (*iter)->idea_id);
                        refresh_state_ok = true;
                        break;
                    }
                }
            }
            if (!refresh_state_ok) {
                CDEBUG_LOG("adv[%lu] refresh_state false!", (*iter)->idea_id);
                {
                    ubmonitor::monitor_record_general_value(q_ctx, 1.0, "pos_stop_pro_refresh_state",
                            monitor_name.c_str());
                }
                return false;
            }
        }
    }
    {
        ubmonitor::monitor_record_general_value(q_ctx, 0.0, "pos_stop_pro_refresh_state",
                monitor_name.c_str());
    }

    if (g_switches_on(pos_pro_by_session_refresh_num)) {
        if (params->has_invalid_session_refresh_num()) {
            std::string invalid_session_refresh_num = params->invalid_session_refresh_num(); 
            CDEBUG_LOG("invalid_session_refresh_num[%s] for adv[%lu]", 
                    invalid_session_refresh_num.c_str(), adv->idea_id);
            std::vector<std::string> invalid_session_refresh_num_list;
            string_split(invalid_session_refresh_num_list, invalid_session_refresh_num.c_str(), ',');
            
            vector<std::string>::iterator it = invalid_session_refresh_num_list.begin();
            for (; it != invalid_session_refresh_num_list.end(); ++it) {
                CDEBUG_LOG("cur_scan_session_refresh_num[%s]", (*it).c_str());
                if ((*it).compare(aspreq_data.session_refresh_num) == 0) {
                    CDEBUG_LOG("adv[%lu] session_refresh_num is false", (*iter)->idea_id);
                    {
                        ubmonitor::monitor_record_general_value(q_ctx, 1.0, "pos_stop_pro_refresh_num",
                                monitor_name.c_str());
                    }
                    return false;
                }
            }
            CDEBUG_LOG("adv[%lu] session_refresh_num is ok!", (*iter)->idea_id);
        }
    }
    {
        ubmonitor::monitor_record_general_value(q_ctx, 0.0, "pos_stop_pro_refresh_num",
                monitor_name.c_str());
    }

    return true;
}

// 根据arpu_level调节进位门槛(复用show_ratio老词表)
int adjust_position_posq_thr_by_arpu(
        QueryContext* q_ctx,
        const PositionParams* params,
        double& min_pos_positionq_thr, 
        double& min_pos_posq_cpm_thr) {
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    CHECK_STAT((params != NULL), -1, "params is null");
    ThreadData& td = TD(q_ctx);

    std::string wildcard = "*";
    int src_id = td.aspreq_data.src_id[0];
    int refresh_ceiling_state = (int)td.aspreq_data.refresh_ceiling_state;
    std::string session_refresh = td.aspreq_data.session_refresh;
    uint32_t adv_position = params->position();
    int feed_charge_level = td.feed_charge_level;
    double position_ratio_coe = 1.0;

    if (g_switches_on(enable_adjust_arpu_level_by_active_level)) {
        // 使用根据active_level调整后的arpu_level
        feed_charge_level = td.feed_charge_level_adjust_by_active_level;    
    }

    const feed::feedas::new_dict::z::PositionShowRatioCoeByArpu::V* show_ratio_coe_item_ptr = NULL;
    if ((show_ratio_coe_item_ptr = PositionShowRatioCoeByArpu::seek(
                src_id, refresh_ceiling_state, session_refresh.c_str(), adv_position,
                feed_charge_level)) != NULL) {
        position_ratio_coe = show_ratio_coe_item_ptr->ratio_coe();
    } else if((show_ratio_coe_item_ptr = PositionShowRatioCoeByArpu::seek(
                src_id, refresh_ceiling_state, wildcard.c_str(), adv_position,
                feed_charge_level)) != NULL) {
        position_ratio_coe = show_ratio_coe_item_ptr->ratio_coe();
    }

    if (g_switches_on(add_tiptop_posq_thr_redis_info)) {
        td.arpu_level_posq_thr_coe = position_ratio_coe;
    }
    min_pos_positionq_thr *= position_ratio_coe;
    min_pos_posq_cpm_thr *= position_ratio_coe;

    CDEBUG_LOG("srcid[%d] ceiling_state[%d] session_refresh[%s]"\
            " pos[%u] feed_charge_level[%d] position_ratio_coe[%0.2lf]"\
            " min_pos_positionq_thr[%0.2lf] min_pos_posq_cpm_thr[%0.2lf]",
            src_id, refresh_ceiling_state, session_refresh.c_str(), adv_position,
            feed_charge_level, position_ratio_coe, min_pos_positionq_thr, min_pos_posq_cpm_thr);
    return 0;
}

// 根据city_level调节进位门槛
int adjust_position_posq_thr_by_city_level(
        QueryContext* q_ctx,
        const PositionParams* params,
        double& min_pos_positionq_thr, 
        double& min_pos_posq_cpm_thr) {
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    CHECK_STAT((params != NULL), -1, "params is null");
    ThreadData& td = TD(q_ctx);
    
    uint32_t city_level = 0;
    city_level = get_user_city_level(q_ctx);
    CDEBUG_LOG("cur city level[%u] in pos_thr_adjust", city_level);

    double city_level1_crt_ratio = 
            params->city_level1_crt_ratio() > 0 ? params->city_level1_crt_ratio() : 1.0;
    double city_level2_crt_ratio = 
            params->city_level2_crt_ratio() > 0 ? params->city_level2_crt_ratio() : 1.0;
    double city_level3_crt_ratio = 
            params->city_level3_crt_ratio() > 0 ? params->city_level3_crt_ratio() : 1.0;
    CDEBUG_LOG("cur position city_level_crt_ratio: [%0.3f], [%0.3f], [%0.3f]",
                     city_level1_crt_ratio, city_level2_crt_ratio, city_level3_crt_ratio);
    
    switch (city_level) {
    case LEVEL1:
        min_pos_positionq_thr *= city_level1_crt_ratio;
        min_pos_posq_cpm_thr *= city_level1_crt_ratio;
        if (g_switches_on(add_tiptop_posq_thr_redis_info)) {
            td.city_level_posq_thr_coe = city_level1_crt_ratio;
        }
        CDEBUG_LOG("cur city level 1 city_level1_adjust_ratio: [%0.3f]", city_level1_crt_ratio);
        break;
    case LEVEL2:
        min_pos_positionq_thr *= city_level2_crt_ratio;
        min_pos_posq_cpm_thr *= city_level2_crt_ratio;
        if (g_switches_on(add_tiptop_posq_thr_redis_info)) {
            td.city_level_posq_thr_coe = city_level2_crt_ratio;
        }
        CDEBUG_LOG("cur city level 2 city_level2_adjust_ratio: [%0.3f]", city_level2_crt_ratio);
        break;
    case LEVEL3:
        min_pos_positionq_thr *= city_level3_crt_ratio;
        min_pos_posq_cpm_thr *= city_level3_crt_ratio;
        if (g_switches_on(add_tiptop_posq_thr_redis_info)) {
            td.city_level_posq_thr_coe = city_level3_crt_ratio;
        }
        CDEBUG_LOG("cur city level 3 city_level3_adjust_ratio: [%0.3f]", city_level3_crt_ratio);
        break;
    default:
        CDEBUG_LOG("pos posq and cpm not changed for unknow city level");
        break;
    }

    CDEBUG_LOG("after city_level adjust min_pos_positionq_thr[%0.2lf]  min_pos_posq_cpm_thr[%0.2lf]",
            min_pos_positionq_thr, min_pos_posq_cpm_thr);
    return 0;
}

// 基于positionq & cpm对广告位置进行限制
bool process_position_control_by_positionq(
        QueryContext* q_ctx,
        const PluginParams* plugin_params,
        const PositionParams* params,
        iterator& iter,
        uint32_t rank,
        const std::string& monitor_name) {
    
    advt_data_t* adv = *iter;
    CHECK_STAT((adv != NULL), false, "adv is null");
    CHECK_STAT((q_ctx != NULL), false, "q_ctx is null");
    CHECK_STAT((params != NULL), false, "params is null");
    CHECK_STAT((plugin_params != NULL), false, "plugin_params is null");
    if (!params->has_min_pos_positionq_thr()) {
        return false;
    }
    
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;

    uint32_t target_position = params->position();
    double min_pos_positionq_thr = params->min_pos_positionq_thr();
    double min_pos_posq_cpm_thr = params->min_pos_posq_cpm_thr();

    // m类计费广告进位门槛设置
    if (params->has_min_adv_cpm_pos_positionq_thr()
            && (adv->ocpm_level == FROM_OCPC_SECOND_LEVEL || adv->bid_type == CPM_BID_TYPE)) {
        min_pos_positionq_thr = params->min_adv_cpm_pos_positionq_thr();
        min_pos_posq_cpm_thr = params->min_adv_cpm_pos_posq_cpm_thr();
    }
    // 上拉刷新进位门槛调整
    if (td.is_position_promotion_special_refresh_state
            && params->has_min_pos_positionq_thr_ratio_by_refresh_state()) {
        min_pos_positionq_thr *= params->min_pos_positionq_thr_ratio_by_refresh_state();
        min_pos_posq_cpm_thr *= params->min_pos_positionq_thr_ratio_by_refresh_state();
    }
    // 极速版列表页进位门槛调整
    if (td.aspreq_data.baidulite
            && params->has_min_pos_positionq_thr_ratio_lite()) {
        min_pos_positionq_thr *= params->min_pos_positionq_thr_ratio_lite();
        min_pos_posq_cpm_thr *= params->min_pos_positionq_thr_ratio_lite();
    }
    if (g_switches_on(position_posq_and_cpm_thr_by_arpu_and_city_update)) {
        // 根据arpu_level调整进位门槛
        if (td.pos_arpu_level_posq_thr_coe_map.find(target_position) != td.pos_arpu_level_posq_thr_coe_map.end()) {
            min_pos_positionq_thr *= td.pos_arpu_level_posq_thr_coe_map[target_position];
            min_pos_posq_cpm_thr *= td.pos_arpu_level_posq_thr_coe_map[target_position];
        }
        // 根据city_level调整进位门槛
        if (td.pos_city_level_posq_thr_coe_map.find(target_position) != td.pos_city_level_posq_thr_coe_map.end()) {
            min_pos_positionq_thr *= td.pos_city_level_posq_thr_coe_map[target_position];
            min_pos_posq_cpm_thr *= td.pos_city_level_posq_thr_coe_map[target_position];
        }
    } else {
        // 根据arpu_level调整进位门槛
        if (g_switches_on(position_posq_and_cpm_thr_by_arpu)) {
            adjust_position_posq_thr_by_arpu(q_ctx, params, min_pos_positionq_thr, min_pos_posq_cpm_thr);
        }
        // 根据city_level调整进位门槛
        if (g_switches_on(position_posq_and_cpm_thr_by_city_level)) {
            adjust_position_posq_thr_by_city_level(q_ctx, params, min_pos_positionq_thr, min_pos_posq_cpm_thr);
        }
    }
    CDEBUG_LOG("final after adjust min_pos_positionq_thr[%0.2lf] min_pos_posq_cpm_thr[%0.2lf]",
            min_pos_positionq_thr, min_pos_posq_cpm_thr);

    // 计算cpm值
    uint32_t pricesort_ctrq = convert_q(adv->positionq, adv->q_t_value);

    if (params->process_position_with_ctrq()) { 
        pricesort_ctrq = adv->pricesort_q;
    }
    double cpm = pricesort_ctrq * adv->bid;
    if (adv->bid_type == CPM_BID_TYPE
            && adv->ocpm_level != FROM_OCPC_SECOND_LEVEL) {
        cpm = adv->bid * (Q_FACTOR / 10000);
        CDEBUG_LOG("cpm_adv[%lu] calc cpm[%0.1f]", adv->idea_id, cpm);
    }
    CDEBUG_LOG("pricesort_ctrq[%u] bid[%u] cpm[%0.2lf]", pricesort_ctrq, adv->bid(), cpm);

    {
        // monitor
        ubmonitor::monitor_record_general_value(q_ctx, cpm, "pos_posq_adv_cpm",
                monitor_name.c_str());
        ubmonitor::monitor_record_general_value(q_ctx, min_pos_positionq_thr, "pos_min_pos_positionq_thr",
                monitor_name.c_str());
        ubmonitor::monitor_record_general_value(q_ctx, min_pos_posq_cpm_thr, "pos_min_pos_posq_cpm_thr",
                monitor_name.c_str());
    }

    uint32_t now_pq = adv->positionq;

    // positionq门槛判断
    if (now_pq < min_pos_positionq_thr) {
        CDEBUG_LOG("positionq[%u] less than min_pos_positionq_thr[%.1lf] for position[%u]",
                now_pq, min_pos_positionq_thr, params->position());
        {
            ubmonitor::monitor_record_general_value(q_ctx, 1.0, "pos_stop_pro_positionq",
                    monitor_name.c_str());
        }
        return true;
    }
    CDEBUG_LOG("positionq[%u] larger than min_pos_positionq_thr[%.1lf] for position[%u]",
            now_pq, min_pos_positionq_thr, params->position());
    {
        ubmonitor::monitor_record_general_value(q_ctx, 0.0, "pos_stop_pro_positionq",
                monitor_name.c_str());
    }

    // adv cpm门槛判断
    if (cpm < min_pos_posq_cpm_thr) {
        CDEBUG_LOG("positionq_cpm[%0.2lf] less than min_pos_posq_cpm_thr[%0.2lf] for position[%u]",
                cpm, min_pos_posq_cpm_thr, params->position());
        {
            ubmonitor::monitor_record_general_value(q_ctx, 1.0, "pos_stop_pro_positionq_cpm",
                    monitor_name.c_str());
        }
        return true;
    }
    CDEBUG_LOG("positionq_cpm[%0.2lf] larger than min_pos_posq_cpm_thr[%0.2lf] for position[%u]",
            cpm, min_pos_posq_cpm_thr, params->position());
    {
        ubmonitor::monitor_record_general_value(q_ctx, 0.0, "pos_stop_pro_positionq_cpm",
                monitor_name.c_str());
    }

    return false;
}

// 进行密度控制
bool density_control(
        uint32_t rank,
        iterator& iter,
        bool is_down) {
    uint32_t step_bound = 2;
    if (g_switches_on(density_control) && 
            rank >= 2 && (*iter)->position_step >= step_bound) {
        if (is_down) {
            CDEBUG_LOG("adv[%lu] position_step[%u] larger than step_bound[%u] with rank[%u] and reduce step from [%u] to [%u]",
                    (*iter)->idea_id, (*iter)->position_step, step_bound, rank, (*iter)->position_step, step_bound - 1);
            (*iter)->position_step = step_bound - 1;
            return false;
        } else {
            CDEBUG_LOG("adv[%lu] position_step[%u] larger than step_bound[%u] with rank[%u]",
                    (*iter)->idea_id, (*iter)->position_step, step_bound, rank);
            return true;
        }
    }
    return false;
}

// 基于channelid对广告进位ctr、cpm门槛调整系数user_clk_ratio进行调整
char POSITION_CTR_THR_RATIO_BY_CHANNELID[] = "position_ctr_thr_ratio_by_channelid";

// 广告位动态变换逻辑
int process_position_dynamic(
        QueryContext* q_ctx,
        const PluginParams* plugin_params,
        const PositionParams* params,
        adv_list_t* advlist,
        bool &is_down,
        std::string monitor_name) {
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    uint32_t rank = 1;
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    
    // user_clk_ratio值重置
    TD(q_ctx).user_clk_ratio = 1.0;
    
    // 特殊刷新方式（上拉）下，对进位门槛进行打折
    dynamic_position_thr_by_refresh_state(q_ctx, params);
    // 设置阅后推异步pv楼层进位打折系数
    if (g_switches_on(process_7to5_async_process_position_dynamic)
            && aspreq_data.is_feed_async_ad > 0) {
        dynamic_pos_control_by_feed_async_ad(q_ctx, params);
    }

    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter, ++rank) {
        // 如果不满足进位基本条件，不进位
        if ((*iter)->position == 0 &&
                !pro_pos_condition(q_ctx, plugin_params, params, iter, rank, monitor_name)) {
            CDEBUG_LOG("adv[%lu] pro_pos_condition false!", (*iter)->idea_id);
            continue;
        }
        // 基于positionq的位置控制
        if (process_position_control_by_positionq(q_ctx, plugin_params, params, 
                iter, (uint32_t)rank, monitor_name)) {
            CDEBUG_LOG("adv[%lu] position[%u] pos_control_by_posq filter!",
                     (*iter)->idea_id, params->position());
            continue;
        }

        // 楼层广告展现比例阈值重置
        TD(q_ctx).pos_show_ratio_thr = 1.0;
        // 基于（下拉）刷新方式 & 刷次对楼层展现比例&进位门槛进行调整
        dynamic_pos_control_by_special_refresh_state_and_refresh_num(q_ctx, plugin_params, params);
        // 基于楼层展现比例限制的进位准入控制
        if (is_stop_promotion_with_pos_show_ratio_thr(q_ctx, plugin_params, params, (*iter), monitor_name)) {
            continue;
        }

        // user_clk_ratio动态打折系数
        ubmonitor::monitor_record_general_value(q_ctx, TD(q_ctx).user_clk_ratio, "dy_user_clk_ratio", 
                monitor_name.c_str());
        CDEBUG_LOG("v2 dynamic_discount_user_clk_ratio[%.3lf]", TD(q_ctx).user_clk_ratio);

        // 好看进特定楼层准入控制
        if (params->enable_enter_floor_by_trade2_whitelist() &&
                (*iter)->position == 0) {
            if(!admit_enter_specific_position(q_ctx, params, iter)) {
                CDEBUG_LOG("the adv[%lu] enter specific position is not admitted", (*iter)->idea_id);
                continue;
            }
        }
        // 基于ocpc门槛来决定是否7进5
        if (g_switches_on(process_7to5_ocpc) &&
               (*iter)->position == 0 && 
                (set_position_dynamic_if_ocpc(q_ctx, params, iter, rank) == 0)) {
            is_down = density_control(rank, iter, is_down);
            continue;
        } 
        // 基于ctr门槛来决定是否7进5
        if (g_switches_on(process_7to5) && 
               (*iter)->position == 0 && 
                 (set_position_dynamic_use_ctr_thr(q_ctx, params, iter, rank) == 0)) {
            is_down = density_control(rank, iter, is_down);
            continue; 
        }
        if (g_switches_on(process_7to5_prog_material) &&
                (*iter)->position == 0 &&
                (*iter)->program_adv_material_q != 0 &&
                (set_prog_position_dynamic_use_prog_material_thr(q_ctx, params, iter, rank) == 0)) {
            is_down = density_control(rank, iter, is_down);
            continue; 
        }
    }

    return 0;
}

// 针对特殊刷新方式的广告楼层间隔准入控制通用逻辑 
int general_special_refresh_state_position_entry_control(
        QueryContext* q_ctx,
        const PluginParams* params,
        const std::string& sp_refresh_bottom_not_allow_position_list,
        const std::string& sp_refresh_state_list,
        int min_interval_floor,
        std::string& monitor_name,
        std::string& second_monitor_name,
        std::set<uint32_t>& position_promotion_not_allowed_set) {
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    CHECK_STAT((params != NULL), -1, "params is null");
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    ThreadData& td = TD(q_ctx);
    CDEBUG_LOG("stra[%s_%s] sp_refresh_state_list[%s] min_interval_floor[%d] refresh_state[%s]"\
            " feed_prev_fc[%d]", monitor_name.c_str(), second_monitor_name.c_str(), 
            sp_refresh_state_list.c_str(), min_interval_floor, aspreq_data.refresh_state,
            aspreq_data.feed_prev_fc);

    // 对命中特殊刷新方式列表的才进行后续判断处理 
    if (!is_string_in_config(sp_refresh_state_list, aspreq_data.refresh_state)) {
        return 1;
    }
    if (aspreq_data.feed_prev_fc < 0) {
        // 将兜底position塞入到 position_promotion_not_allowed_set 中
        parse_string_into_uint_set(sp_refresh_bottom_not_allow_position_list, position_promotion_not_allowed_set);
        CDEBUG_LOG("sp_refresh_bottom_not_allow_position_list[%s]", sp_refresh_bottom_not_allow_position_list.c_str());
	return 0;
    }
    {
        ubmonitor::monitor_record_general_value(q_ctx, 1.0, second_monitor_name.c_str(), 
                monitor_name.c_str());
    } 
    
    // 遍历位置插件，依此判断各位置准入情况 
    for (int idx = 0; idx < params->position_params_size(); ++idx) {
        const PositionParams& position_params = params->position_params(idx);
        uint32_t pro_position = position_params.position();
        // 保证跨pv两条邻近广告之间的最小间隔 
        // feed_prev_fc 为上次pv最后一条广告后的自然资讯条数
        // 将不符合最小间隔要求的楼层放入 position_promotion_not_allowed_set 
        if (aspreq_data.feed_prev_fc + pro_position - 1 < min_interval_floor) {
            CDEBUG_LOG("entry not allowed position [%u]", pro_position);
            position_promotion_not_allowed_set.insert(pro_position);
            continue;
        }
        break;
    }

    return 0;
}

// 根据刷新方式(上拉)与上次pv内的广告楼层信息，对本次pv内的进楼位置进行准入控制
// 包含部分特殊刷新方式的楼层准入控制判断 
int process_position_entry_control(
        QueryContext* q_ctx,
        const PluginParams* params,
        std::set<uint32_t>& position_promotion_not_allowed_set) {
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    CHECK_STAT((params != NULL), -1, "params is null");
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    position_promotion_not_allowed_set.clear();
 
    ThreadData& td = TD(q_ctx);
    std::string monitor_name = "process_7to5";
    std::string second_monitor_name = "default_refresh_num";
    int fun_ret = 1;

    // 新的自动上拉刷新方式楼层准入控制判断 
    if (g_switches_on(new_special_auto_refresh_state_pos_entry_control)) {
        second_monitor_name = std::string("sp_auto_up_refresh_num_") + std::string(aspreq_data.refresh_state);
        fun_ret = general_special_refresh_state_position_entry_control(q_ctx,
                params, params->sp_auto_up_refresh_bottom_not_allow_position_list(),
		params->sp_auto_up_refresh_state_list(), params->sp_auto_up_refresh_min_interval_floor(),
                monitor_name, second_monitor_name, position_promotion_not_allowed_set);
        {
            ubmonitor::monitor_record_general_value(q_ctx, 0.0, second_monitor_name.c_str(), 
                    monitor_name.c_str());
        }
        if (fun_ret == 0) {
            return 0;
        }
    }

    if (!params->has_specail_refresh_state_prohibit_floor_candidate()) {
         CDEBUG_LOG("position_entry_control conf is not set");
         return -1;
    }

    std::string valid_refresh_state_str = params->position_entry_control_valid_refresh_state();
    std::string specail_refresh_state_prohibit_floor_candidate = 
            params->specail_refresh_state_prohibit_floor_candidate();
    std::string other_refresh_state_prohibit_floor = 
            params->other_refresh_state_prohibit_floor();
    int valid_min_interval_floor = params->position_entry_control_valid_min_interval_floor();
    CDEBUG_LOG("refresh_state[%s],decision_floor1[%s],decision_floor2[%s],min_interval_floor[%d]", 
            valid_refresh_state_str.c_str(), specail_refresh_state_prohibit_floor_candidate.c_str(), 
            other_refresh_state_prohibit_floor.c_str(), valid_min_interval_floor);

    try {
        bool is_special_refresh_state = false;
        base::StringSplitter sp(valid_refresh_state_str.c_str(), ',');
        while (sp) {
            std::string refresh_state(sp.field(), sp.length());
            // 判别当前刷新方式是否是可以进行特殊楼层进位判断的刷新方式
            if (refresh_state == aspreq_data.refresh_state) {
                is_special_refresh_state = true;
                CDEBUG_LOG("valid refesh_state[%s]", aspreq_data.refresh_state);
                break;
            }
            ++sp;
        }
        // 记录是否是(上拉)特殊的刷新方式
        TD(q_ctx).is_position_promotion_special_refresh_state = is_special_refresh_state;
        CDEBUG_LOG("process_7to5 td.refresh_state[%s]", aspreq_data.refresh_state);
        
        if (is_special_refresh_state && aspreq_data.feed_prev_fc >= 0) {
            // 特定刷新方式下，禁止进位楼层set填充
            base::StringSplitter sp1(specail_refresh_state_prohibit_floor_candidate.c_str(), ',');
            while (sp1) {
                std::string position_str(sp1.field(), sp1.length());
                uint32_t position = boost::lexical_cast<uint32_t>(position_str.c_str());
                CDEBUG_LOG("special_refresh_state decision position[%u]", position);
                // 判断是否是不可进位楼层
                if (aspreq_data.feed_prev_fc + position - 1 < valid_min_interval_floor) {
                    position_promotion_not_allowed_set.insert(position);
                    CDEBUG_LOG("special_refresh_state position_promotion_not_allowed_set insert position[%u]", 
                            position);
                }
                ++sp1;
            }

        } else {
            // 其他刷新方式下,禁止进位楼层set填充
            base::StringSplitter sp2(other_refresh_state_prohibit_floor.c_str(), ',');
            while (sp2) {
                std::string position_str(sp2.field(), sp2.length());
                uint32_t position = boost::lexical_cast<uint32_t>(position_str.c_str());
                position_promotion_not_allowed_set.insert(position);
                CDEBUG_LOG("normal_refresh_state position_promotion_not_allowed_set insert position[%u]", 
                            position);
                ++sp2;
            }

        }
    } catch (...) {
        // 进位准入控制有效决策楼层set兜底
        if (aspreq_data.src_id[0] == 1092) {
            position_promotion_not_allowed_set.insert(1);
            position_promotion_not_allowed_set.insert(2);
            position_promotion_not_allowed_set.insert(3);
        }
        CWARNING_LOG("position_entry_control split error");
    }

    return 0;
}

// 广告位变换监控打印（如7进5）
int process_position_monitor_print(
        QueryContext* q_ctx,
        const PluginParams* params,
        adv_list_t* advlist) {
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    CHECK_STAT((params != NULL), -1, "params is null");
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    ThreadData& td = TD(q_ctx);

    std::string monitor_name = "process_7to5";
    if (td.aspreq_data.baidulite) {
        monitor_name = "process_7to5_lite";
    }

    uint32_t max_position_step = 7;
    uint32_t max_position_val = 50;
    std::vector<float> position_pro_reason_list(POSITION_CHANGE_REASON_MAX + 1, 0.0);
    std::vector<float> position_pro_step_list(max_position_step + 1, 0.0);
    std::map<uint32_t, float> position_pro_map;
    std::map<int, std::string> pos_pro_reason_name_map;
    pos_pro_reason_name_map[0] = "pos_pro_none";
    pos_pro_reason_name_map[OCPC_CTR_THR_CAUSED] = "pos_pro_ocpc_ctr_thr";
    pos_pro_reason_name_map[CTR_THR_CAUSED] = "pos_pro_ctr_thr";
    pos_pro_reason_name_map[CLKQ_THR_CAUSED] = "pos_pro_clkq_thr";
    pos_pro_reason_name_map[ADVQ_THR_CAUSED] = "pos_pro_advq_thr";
    pos_pro_reason_name_map[RIGQ_THR_CAUSED] = "pos_pro_rigq_thr";
    pos_pro_reason_name_map[PROG_MATERIAL_THR_CAUSED] = "pos_pro_prog_material";
    pos_pro_reason_name_map[ACTIONQ_THR_CAUSED] = "pos_pro_actionq_thr";
    pos_pro_reason_name_map[NON_FEED_USER_VIDEO_ADV_CAUSED] = "pos_pro_nonfeed_user";
    pos_pro_reason_name_map[ROIQ_THR_CAUSED] = "pos_pro_roiq_thr";
    
    
    pos_pro_reason_name_map[STOP_PRO_BY_POSITION_CONTROL_BLK] = "pos_stop_pro_pos_control_blk";
    pos_pro_reason_name_map[STOP_PRO_BY_POSITIONQ] = "pos_stop_pro_positionq";
    pos_pro_reason_name_map[CTR_THR_POSITIONQ_CAUSED] = "pos_pro_ctr_thr_positionq";
    pos_pro_reason_name_map[SELECT_POSITION_RANDOM] = "pos_pro_select_random";
    pos_pro_reason_name_map[POSITION_CHANGE_REASON_MAX] = "pos_pro_other";
    
    // 对所有位置统计数进行初始化
    for (int i = 0; i < params->position_params_size(); ++i) {
        const PositionParams& position_params = params->position_params(i);
        uint32_t promotion_position = position_params.position();
        uint32_t rank = position_params.rank();        
        if (rank > 100) { // 优化楼层监控，rank大于100的异常情况跳过
            continue;
        }
        if (rank > td.aspreq_data.req_num[0]) {
            break;
        }

        position_pro_map[promotion_position] = 0.0;
    }
    position_pro_map[max_position_val] = 0.0;

    int rank = 1;
    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter, ++rank) {
        advt_data_t* adv = *iter;
        if (!adv) {
            continue;
        }

        // 进位原因统计
        if (adv->position_change_reason >= 0 && adv->position_change_reason < POSITION_CHANGE_REASON_MAX
             && pos_pro_reason_name_map.find(adv->position_change_reason) != pos_pro_reason_name_map.end()) {
            position_pro_reason_list[adv->position_change_reason] += 1;
        } else {
            position_pro_reason_list[POSITION_CHANGE_REASON_MAX] += 1;
        }
        
        // 进位position统计
        if (position_pro_map.find(adv->position) != position_pro_map.end()) {
            position_pro_map[adv->position] += 1;
        } else {
            position_pro_map[max_position_val] += 1;
        }
    }

    // 进位原因监控打印
    for (uint32_t idx = 0; idx < POSITION_CHANGE_REASON_MAX; ++idx) {
        float stat_val = position_pro_reason_list[idx];
        if (pos_pro_reason_name_map.find(idx) != pos_pro_reason_name_map.end()) {
            ubmonitor::monitor_record_general_value(q_ctx, stat_val, pos_pro_reason_name_map[idx].c_str(), 
                    monitor_name.c_str());
            CDEBUG_LOG("pos_pro_id[%u] pos_pro_reason[%s] adv_num[%.3f] monitor record", 
                    idx, pos_pro_reason_name_map[idx].c_str(), stat_val);
        }
    }
    ubmonitor::monitor_record_general_value(q_ctx, position_pro_reason_list[POSITION_CHANGE_REASON_MAX], 
            pos_pro_reason_name_map[POSITION_CHANGE_REASON_MAX].c_str(), monitor_name.c_str());
    
    // 进位position监控打印
    for (std::map<uint32_t, float>::iterator iter = position_pro_map.begin(); 
            iter != position_pro_map.end(); ++iter) {
        uint32_t adv_position = iter->first;
        float pos_adv_num = iter->second;
        try {
            std::string position_str = boost::lexical_cast<std::string>(adv_position);
            std::string pos_pro_name = "pos_pro_" + position_str;
            if (adv_position < 10) {
                pos_pro_name = "pos_pro_0" + position_str;
            }
            ubmonitor::monitor_record_general_value(q_ctx, pos_adv_num, pos_pro_name.c_str(),
                    monitor_name.c_str());
            CDEBUG_LOG("promotion_position[%s] val[%.3f]", pos_pro_name.c_str(), pos_adv_num);
        } catch (...) {
            CWARNING_LOG("adv_position[%u] int to str error!", adv_position);
        }
    }

    return 0;
}

bool adv_position_q_compare(const rank_position_info_t& left, const rank_position_info_t& right) {
    
    // positionq from high to low
    if (left.positionq != right.positionq) {
        return left.positionq > right.positionq;
    }

    // adv_position from low to high
    if (left.adv_position != right.adv_position) {
        return left.adv_position < right.adv_position;
    }
    return false;
}

bool adv_position_compare(const rank_position_info_t& left, const rank_position_info_t& right) {
    
    // adv_position from low to high
    if (left.adv_position != right.adv_position) {
        return left.adv_position < right.adv_position;
    }
    return false;
}

// 最大最小值归一化
double normalization(double val, double max_v, double min_v) {
    double normal = 0.0;
    if (val <= min_v) {
        normal = 0.0;
    } else if (val >= max_v) {
        normal = 1.0;
    } else if ((max_v - min_v) > 0.001) {
        normal = (val - min_v) / (max_v - min_v);
    }
    return normal;
}

// 获得广告位次重要性
// y = sigmoid(w1*x1 + w2*x2 + ... + b);
double get_ad_importance(
        const std::vector<double>& features, 
        const PluginParams* params) {
    CHECK_STAT((params != NULL), 0.0, "params is null");
    std::string weights_str = params->feature_weights();
    std::vector<double> weights;
    parse_string_into_double_vector(weights_str, weights);
    double y = 0.0;
    if (features.size() && 
            weights.size() &&
            features.size() <= weights.size()) {
        for (uint32_t i = 0; i < features.size(); ++i) {
            y += features[i] * weights[i];
        }
        if ((features.size() + 1) == weights.size()) {
            y += weights[weights.size() - 1]; // bias
        }
        CDEBUG_LOG("y[%0.2f] before tanh", y);
        y = tanh(y);
    }
    return y;
}


// 记录广告所有位置posq
int record_adv_list_positionq (
        QueryContext* q_ctx,
        adv_list_t* advlist) {
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    
    TD(q_ctx).positionq_list_str.clear();
    bsl::string posq_log_str;

    for (iterator adv_iter = advlist->begin(); adv_iter != advlist->end(); ++adv_iter) {
        std::vector<rank_pos_q_value_t>& adv_pos_info_vec = (*adv_iter)->posq_struct_list;
        for (int idx = 0; idx < adv_pos_info_vec.size(); ++idx) {
            int rank = adv_pos_info_vec[idx].rank;
            int pos_step = adv_pos_info_vec[idx].pos;
            uint32_t q_value = adv_pos_info_vec[idx].q_value;
            posq_log_str.appendf("%d_%d_%u#", rank, pos_step, q_value);
        }
    }
    TD(q_ctx).positionq_list_str = posq_log_str.c_str();
    CDEBUG_LOG("posq_list_str[%s]", posq_log_str.c_str());

    return 0;
}

// 记录广告所有位置posq_ue
int record_adv_list_positionq_ue (
        QueryContext* q_ctx,
        adv_list_t* advlist) {
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    
    TD(q_ctx).positionq_ue_list_str.clear();
    bsl::string posq_ue_log_str;

    for (iterator adv_iter = advlist->begin(); adv_iter != advlist->end(); ++adv_iter) {
        std::vector<rank_pos_q_value_t>& adv_pos_info_vec = (*adv_iter)->posq_ue_struct_list;
        for (int idx = 0; idx < adv_pos_info_vec.size(); ++idx) {
            int rank = adv_pos_info_vec[idx].rank;
            int pos_step = adv_pos_info_vec[idx].pos;
            uint32_t q_value = adv_pos_info_vec[idx].q_value;
            posq_ue_log_str.appendf("%d_%d_%u#", rank, pos_step, q_value);
        }
    }
    TD(q_ctx).positionq_ue_list_str = posq_ue_log_str.c_str();
    CDEBUG_LOG("posq_ue_list_str[%s]", posq_ue_log_str.c_str());

    return 0;
}

int record_adv_list_positionq_eshow (
        QueryContext* q_ctx,
        adv_list_t* advlist) {
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");

    TD(q_ctx).positionq_eshow_list_str.clear();
    bsl::string posq_eshow_log_str;

    for (iterator adv_iter = advlist->begin(); adv_iter != advlist->end(); ++adv_iter) {
        std::vector<rank_pos_q_value_t>& adv_pos_info_vec = (*adv_iter)->posq_eshow_struct_list;
        for (int idx = 0; idx < adv_pos_info_vec.size(); ++idx) {
            int rank = adv_pos_info_vec[idx].rank;
            int pos_step = adv_pos_info_vec[idx].pos;
            uint32_t q_value = adv_pos_info_vec[idx].q_value;
            posq_eshow_log_str.appendf("%d_%d_%u#", rank, pos_step, q_value);
        }
    }
    TD(q_ctx).positionq_eshow_list_str = posq_eshow_log_str.c_str();
    CDEBUG_LOG("posq_eshow_list_str[%s]", posq_eshow_log_str.c_str());

    return 0;
}

int process_stepback_position(
        QueryContext* q_ctx,
        const StepbackPositionParams* params,
        advt_data_t* adv) {
    CHECK_STAT((q_ctx != NULL && params != NULL && adv != NULL), 
            -1, "advlist or params or q_ctx is null");

    uint32_t stepback_position = params->stepback_position();
    double cpm_thr = params->cpm_thr();
    uint32_t eplayq_thr = params->eplayq_thr();

    double cpm = adv->pricesort_q * adv->bid;
    if (adv->bid_type == CPM_BID_TYPE && adv->ocpm_level != FROM_OCPC_SECOND_LEVEL) {
        cpm = adv->bid * (Q_FACTOR / 10000);
        CDEBUG_LOG("cpm_adv[%lu] calc cpm[%0.1f]", adv->idea_id, cpm);
    }
    if (cpm > cpm_thr && adv->eplayq > eplayq_thr) {
        adv->dynamic_interval_floor = stepback_position;
        adv->dynamic_interval_time = params->time_thr();
        CDEBUG_LOG("idea_id[%lu] cpm[%.2f] eplayq[%u] qualified stepback_position[%u]",
                adv->idea_id, cpm, adv->eplayq, stepback_position);
    } else {
        CDEBUG_LOG("idea_id[%lu] cpm[%.2f] eplayq[%u] unqualified stepback_position[%u]",
                adv->idea_id, cpm, adv->eplayq, stepback_position);
    }
    return 0;
}

int dynamic_step_back_position_new(
        QueryContext* q_ctx,
        const PluginParams* params,
        adv_list_t* advlist) {
    CHECK_STAT((advlist != NULL && params != NULL && q_ctx != NULL), 
            -1, "advlist or params or q_ctx is null");

    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {      
        advt_data_t* adv = *iter;
        CHECK_STAT((adv != NULL), -1, "adv is null");
        // set default value
        adv->dynamic_interval_floor = params->dynamic_interval_floor();
        adv->dynamic_interval_time = params->dynamic_interval_time();
        CDEBUG_LOG("default dynamic_interval_floor[%u] dynamic_interval_time[%u]", 
                adv->dynamic_interval_floor, adv->dynamic_interval_time);
        
        for (int i = 0; i < params->stepback_position_params_size(); ++i) {
            const StepbackPositionParams& position_params = params->stepback_position_params(i);
            uint32_t stepback_position = position_params.stepback_position();
            process_stepback_position(q_ctx, &position_params, adv);
            if (adv->dynamic_interval_floor == stepback_position) {
                break;
            }
        }
        CDEBUG_LOG("after process, idea_id[%lu] adv->dynamic_interval_floor[%u]", 
                adv->idea_id, adv->dynamic_interval_floor);
    }
    return 0;
}

// 广告位变换逻辑（如7进5）
int process_position(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    CHECK_STAT((params != NULL), -1, "params is null");
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");

    if (g_switches_on(enable_process_position_lite) && TD(q_ctx).aspreq_data.baidulite) {
         CDEBUG_LOG("baidulite requset, skip process_position");
         return 0;
    }
   
    int src_id = TD(q_ctx).aspreq_data.src_id[0];
    std::string positionq_srcids = PD()->global_params_conf->positionq_srcids();
    if (g_switches_on(dynamic_position_by_positionq)
            && is_src_in_config(positionq_srcids, src_id)) {
        // 记录广告所有位置posq
        record_adv_list_positionq(q_ctx, advlist);
        // 记录广告所有位置posq_ue
        record_adv_list_positionq_ue(q_ctx, advlist);
        record_adv_list_positionq_eshow(q_ctx, advlist);
        //如果已经将posq移到usq中的话，则不在使用以下策略
        process_position_monitor_print(q_ctx, params, advlist);
        return 0;
    } else {
        // 根据刷新方式(上拉)与上次pv内的广告楼层信息，对本次pv内的进楼位置进行准入控制
        std::set<uint32_t> position_promotion_not_allowed_set;
        process_position_entry_control(q_ctx, params, position_promotion_not_allowed_set);
        
        uint32_t rank = 1;
        bool is_down = false;
        for (int i = 0; i < params->position_params_size(); ++i) {
            const PositionParams& position_params = params->position_params(i);
            uint32_t promotion_position = position_params.position();
            // 楼层若存在于position_promotion_not_allowed_set中，则不进入进位判断逻辑
            if (position_promotion_not_allowed_set.find(promotion_position) 
                    != position_promotion_not_allowed_set.end()) {
                CDEBUG_LOG("position_entry_control floor[%u] continue", promotion_position);
                continue;
            }
            process_position_dynamic(q_ctx, params, &position_params, advlist, is_down, "process_7to5");
        }
    }

    std::string dynamic_step_back_srcids = PD()->global_params_conf->dynamic_step_back_srcids();
    if (is_src_in_config(dynamic_step_back_srcids, src_id)) {
        dynamic_step_back_position_new(q_ctx, params, advlist);
    }
    
    // 动态进位监控打印
    process_position_monitor_print(q_ctx, params, advlist);
    return 0;
}

// 极速版广告位变换逻辑（如7进5）
int process_position_lite(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    CHECK_STAT((params != NULL), -1, "params is null");
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    
    if (g_switches_on(enable_process_position_lite) && TD(q_ctx).aspreq_data.baidulite) {
        CDEBUG_LOG("baidulite requset, process_position_lite");
    } else {
        return 0;
    }

    int src_id = TD(q_ctx).aspreq_data.src_id[0];
    std::string positionq_srcids = PD()->global_params_conf->positionq_srcids();
    if (g_switches_on(dynamic_position_by_positionq)
            && is_src_in_config(positionq_srcids, src_id)) {
        // 记录广告所有位置posq
        record_adv_list_positionq(q_ctx, advlist);
        // 记录广告所有位置posq_ue
        record_adv_list_positionq_ue(q_ctx, advlist);
        record_adv_list_positionq_eshow(q_ctx, advlist);
        //如果已经将posq移到usq中的话，则不在使用以下策略
        process_position_monitor_print(q_ctx, params, advlist);
        return 0;
    } else {
        // 根据刷新方式(上拉)与上次pv内的广告楼层信息，对本次pv内的进楼位置进行准入控制
        std::set<uint32_t> position_promotion_not_allowed_set;
        process_position_entry_control(q_ctx, params, position_promotion_not_allowed_set);

        uint32_t rank = 1;
        bool is_down = false;
        for (int i = 0; i < params->position_params_size(); ++i) {
            const PositionParams& position_params = params->position_params(i);
            uint32_t promotion_position = position_params.position();
            // 楼层若存在于position_promotion_not_allowed_set中，则不进入进位判断逻辑
            if (position_promotion_not_allowed_set.find(promotion_position)
                    != position_promotion_not_allowed_set.end()) {
                CDEBUG_LOG("position_entry_control floor[%u] continue", promotion_position);
                continue;
            }
            process_position_dynamic(q_ctx, params, &position_params, advlist, is_down, "process_7to5_lite");
        }
    }

    // 动态进位监控打印
    process_position_monitor_print(q_ctx, params, advlist);
    return 0;
}

// adv newstyle mt degrade by pos and refresh_state
int newstyle_mt_adv_degrade_by_position (
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    CHECK_STAT((params != NULL), -1, "params is null");
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    if (extra_params == NULL) {
        CDEBUG_LOG("ignore extra_params is null");
    }
    
    uint32_t src_id = get_src_by_run_level(q_ctx, gid, run_level);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    std::string degrade_refresh_state_list_str = params->newstyle_mt_adv_degrade_refresh_state_list();
    std::string degrade_position_list_str = params->newstyle_mt_adv_degrade_position_list();
    std::string degrade_mt_list_str = params->newstyle_mt_adv_degrade_mt_list();
    std::string degrade_newstyle_mt_list_str = params->newstyle_mt_adv_degrade_newstyle_mt_list();
    CDEBUG_LOG("src_id[%u] degrade refresh_state_list[%s] position_list[%s] mt_list[%s] newstyle_mt_list[%s]",
            src_id, degrade_refresh_state_list_str.c_str(), degrade_position_list_str.c_str(), 
            degrade_mt_list_str.c_str(), degrade_newstyle_mt_list_str.c_str());
    
    std::set<uint32_t> degrade_pos_set;
    std::set<uint32_t> degrade_mt_set;
    std::set<uint32_t> degrade_newstyle_mt_set;
    parse_string_into_uint_set(degrade_position_list_str, degrade_pos_set);
    parse_string_into_uint_set(degrade_mt_list_str, degrade_mt_set);
    parse_string_into_uint_set(degrade_newstyle_mt_list_str, degrade_newstyle_mt_set);

    if (!is_string_in_config(degrade_refresh_state_list_str, aspreq_data.refresh_state)) {
        CDEBUG_LOG("refresh_state[%s] not in degrade_refresh_state_list[%s]", 
                aspreq_data.refresh_state, degrade_refresh_state_list_str.c_str());
        return 0;
    }

    for (iterator adv_iter = advlist->begin(); adv_iter != advlist->end(); ++adv_iter) {
        advt_data_t* adv = *adv_iter;
        if (degrade_pos_set.find(adv->position) == degrade_pos_set.end()) {
            CDEBUG_LOG("adv[%lu] position[%u] not in degrade_position_list[%s]", 
                    adv->idea_id, adv->position, degrade_position_list_str.c_str());
            continue;
        }
        if (degrade_mt_set.find(adv->mt_id) == degrade_mt_set.end()) {
            CDEBUG_LOG("adv[%lu] mt_id[%u] not in degrade_mt_list[%s]",
                    adv->idea_id, adv->mt_id, degrade_mt_list_str.c_str());
            continue;
        }
        std::vector<adrest_newstyle_info_t>::iterator mt_iter =
            adv->adrest_newstyle_list.begin();
        for (; mt_iter != adv->adrest_newstyle_list.end(); ++mt_iter) {
            CDEBUG_LOG("adv[%lu] pos[%u] mt[%u] newstyle_id[%u]", 
                    adv->idea_id, adv->position, adv->mt_id, mt_iter->newstyle_id);
            if (degrade_newstyle_mt_set.find(mt_iter->newstyle_id) != degrade_newstyle_mt_set.end()) {
                mt_iter->is_filtered = true;
                CDEBUG_LOG("adv[%lu] newstyle_id[%u] in degrade_newstyle_mt_list[%s]",
                        adv->idea_id, mt_iter->newstyle_id, degrade_newstyle_mt_list_str.c_str());
            }
        }
    }

    return 0;
}

void new_user_ad_filter_by_random(
        QueryContext* q_ctx, 
        const PluginParams* params, 
        adv_list_t* advlist, 
        uint32_t duration_day) {
    uint32_t w = params->new_user_rand_w();
    uint32_t t = params->new_user_rand_t();
    std::srand((int)time(0));
    int val = MAX_THR - w * pow (duration_day, t);
    int limit = val > 0 ? val : 0;
    uint32_t rand_num  = std::rand() % MAX_THR; 
    if (FLAGS_bda_test) {
        rand_num = 123456;
    }
    CDEBUG_LOG("begin using new_user_strategy_type RANDOM, w_and_t=[%u],[%u]", w, t);
    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        advt_data_t* adv = *iter;
        CDEBUG_LOG("rand num[%u] new_user_random_limit[%u]", rand_num, limit);
        if (rand_num < limit) {
            DEBUG_RECORD_DELETED_ADV(adv, "new user quality filter");
            RECORD_ADV_MONITOR(q_ctx, adv, NEW_USER_ADD_FIL_NUM, -1);
            iter = advlist->delete_adv(iter, NEW_USER_ADD_FIL_NUM);
            CDEBUG_LOG("filter new user ideaid[%lu] by random [%u] below limit[%u]",
                    adv->idea_id, rand_num, limit);
        } else {
            CDEBUG_LOG("new user ideaid[%lu] rand_num[%u] larger than limit[%u]",
                    adv->idea_id, rand_num, limit);
            iter++;
        }
    }
    CDEBUG_LOG("finish using new_user_strategy_type RANDOM, w_and_t=[%u],[%u]", w, t);
}

void new_user_ad_filter_by_ctrq(
        QueryContext* q_ctx, 
        const PluginParams* params, 
        adv_list_t* advlist, 
        uint32_t duration_day) {
    double w = params->new_user_thr_w();
    double t = params->new_user_thr_t();
    double val = MAX_THR - w * pow (duration_day, t);
    double new_user_ctr_thr = val > 0.0 ? val : 0.0;
    CDEBUG_LOG("begin using new_user_strategy_type ctrq, w_and_t=[%.2f],[%.2f]", w, t);
    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        advt_data_t* adv = *iter;
        CDEBUG_LOG("ctrq[%u] new_user_ctr_thr[%.2f]", adv->ctrq, new_user_ctr_thr);
        if (adv->ctrq < new_user_ctr_thr) {
            DEBUG_RECORD_DELETED_ADV(adv, "new user quality filter");
            RECORD_ADV_MONITOR(q_ctx, adv, NEW_USER_ADD_FIL_NUM, -1);
            iter = advlist->delete_adv(iter, NEW_USER_ADD_FIL_NUM);
            CDEBUG_LOG("filter new user ideaid[%lu] by ctr thr: ctrq[%u] new_user_ctr_thr[%.2f]",
                    adv->idea_id, adv->ctrq, new_user_ctr_thr);
        } else {
            CDEBUG_LOG("new user ideaid[%lu] ctrq[%u] large than ctr thr[%.2f]",
                    adv->idea_id, adv->ctrq, new_user_ctr_thr);
            iter++;
        }
    }
    CDEBUG_LOG("finish using new_user_strategy_type ctrq, w_and_t=[%.2f],[%.2f]", w, t);
}

void new_user_ad_filter_by_cpm(
        QueryContext* q_ctx, 
        const PluginParams* params, 
        adv_list_t* advlist, 
        uint32_t duration_day) {
    double w = params->new_user_cpm_w();
    double t = params->new_user_cpm_t();
    double cpm_thr = w * pow (WEEK_DAYS - duration_day + 1, t);
    CDEBUG_LOG("begin using new_user_strategy_type cpm, w_and_t=[%.2f],[%.2f]", w, t);
    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        advt_data_t* adv = *iter;
        double cpm = adv->pricesort_q * adv->bid;
        if (adv->bid_type == CPM_BID_TYPE
                && adv->ocpm_level != FROM_OCPC_SECOND_LEVEL) {
            cpm = adv->bid * (Q_FACTOR / 10000);
        }
        CDEBUG_LOG("adv [%lu] cpm[%.2f] vs cpm_thr[%.2f]", adv->idea_id, cpm, cpm_thr);
        if (cpm < cpm_thr ) {
            DEBUG_RECORD_DELETED_ADV(adv, "new user quality filter");
            RECORD_ADV_MONITOR(q_ctx, adv, NEW_USER_ADD_FIL_NUM, -1);
            iter = advlist->delete_adv(iter, NEW_USER_ADD_FIL_NUM);
            CDEBUG_LOG("filter new user ideaid[%lu] by cpm thr: cpm[%.2f] vs cpm_thr[%.2f]",
                    adv->idea_id, cpm, cpm_thr);
        } else {
            CDEBUG_LOG("new user ideaid[%lu] cpm[%.2f] larger than cpm thr[%.2f]",
                    adv->idea_id, cpm, cpm_thr);
            iter++;
        }
    }
    CDEBUG_LOG("finish using new_user_strategy_type cpm, w_and_t=[%.2f],[%.2f]", w, t);
}

char NEW_USER_ADD_WHITELIST_DICT[] = "new_user_adv_white_list_dict";
//对于新用户出高质量的广告
int new_user_add_filter(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    CHECK_STAT((params != NULL), -1, "params is null");
    if (TD(q_ctx).aspreq_data.is_new_user != 1) {
        CDEBUG_LOG("not new user, user tag[%u]", TD(q_ctx).aspreq_data.is_new_user);
        return 0;
    }

    double new_user_advq_thr = MAX_THR;
    double new_user_ctr_thr = MAX_THR;
    double new_user_clkq_thr = MAX_THR;
    new_user_advq_thr = params->new_user_advq_thr();
    new_user_ctr_thr = params->new_user_ctr_thr();
    new_user_clkq_thr = params->new_user_clkq_thr();
    CDEBUG_LOG("new_user_advq_thr[%.2f] new_user_ctr_thr[%.2f] new_user_clkq_thr[%.2f]",
            new_user_advq_thr, new_user_ctr_thr, new_user_clkq_thr);

    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        advt_data_t* adv = *iter;
        if (!g_switches_on(unable_reshow_jump_new_user_flt) && g_switches_on(reshow_ads_pass_flt_strategy) && adv->need_reshow) {
            CDEBUG_LOG("reshow ad[%lu] pass NEW_USER_ADD_FIL", adv->idea_id);
            iter++;
            continue;
        }
        uint32_t white_flag = 0;
        if (g_switches_on(new_user_strategy) &&
                !is_filter_new_user_add(adv, new_user_advq_thr,
                    new_user_ctr_thr, new_user_clkq_thr)) {
            white_flag = 1;
        }
        if (g_switches_on(new_user_adv_white_list)) {
            auto* res_ptr = NewFeedNewUserAdvWhiteList::seek(adv->idea_id);
            if (res_ptr) {
                white_flag = 1;
                if (adv->is_program_idea) {
                    //in prog_super_framework, adv->is_program_idea will be 0
                    //TODO judge is_prog_adv and adv->program_strategy
                    if (g_switches_on(prog_new_user)) {
                        if (adv->prog_stage_comb != SECOND_STAGE) {
                            white_flag = 0;
                            CDEBUG_LOG("adv[%lu] not in second_prog_stage[%u], white_flag set 0",
                                    adv->idea_id, adv->prog_stage_comb);
                        }
                    }
                }
            }
        }
        
        if (white_flag == 0) {
            DEBUG_RECORD_DELETED_ADV(adv, "new user quality filter");
            RECORD_ADV_MONITOR(q_ctx, adv, NEW_USER_ADD_FIL_NUM, -1);
            iter = advlist->delete_adv(iter, NEW_USER_ADD_FIL_NUM);
            CDEBUG_LOG("idea_id[%lu] is delete for not in whitelist or by thr filter",
                adv->idea_id);
        } else {
            CDEBUG_LOG("idea_id[%lu] show for new user", adv->idea_id);
            iter++;
        }
    }
    return 0;
}

int is_filter_new_user_add(
        advt_data_t * adv,
        double new_user_advq_thr,
        double new_user_ctr_thr,
        double new_user_clkq_thr) {
    if (g_switches_on(filter_new_user_add_by_ctrq) && (adv->ctrq < new_user_ctr_thr)) {
        CDEBUG_LOG("filter new user add by ctr thr: ctrq[%u] new_user_ctr_thr[%.2f]",
                adv->ctrq, new_user_ctr_thr);
        return 1;
    }
    if (g_switches_on(filter_new_user_add_by_clkq) && (adv->clkq < new_user_clkq_thr)) {
        CDEBUG_LOG("filter new user add by clkq thr: clkq[%u] new_user_clkq_thr[%.2f]",
                adv->clkq, new_user_clkq_thr);
        return 1;
    }
    return 0;
}

// 对feedbes流量,过滤ocpc下载类广告
int feedbes_ocpc_dl_filter(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((advlist != NULL), -1, "advlist is null"); 
    uint32_t acctype = get_feedbes_acctype(TD(q_ctx).aspreq_data.chargelog_field.sdk_v);
    bool is_android_sdk = acctype == cm::Mobile_AppFlowType_ANDROID_SDK;
    bool is_ios_sdk = acctype == cm::Mobile_AppFlowType_IOS_SDK;
    bool is_api = acctype == cm::Mobile_AppFlowType_API;
    bool is_wap = acctype == cm::Mobile_AppFlowType_WAP;
    CDEBUG_LOG("feedbes_ocpc_dl_filter acctype[%u]", acctype);
    uint32_t src_id = 0;
    //使用run_level来获取srcid,插件能在gid和多广告位队列两种级别自适应
    src_id = get_src_by_run_level(q_ctx, gid, run_level);

    CDEBUG_LOG("feedbes_ocpc_dl_filter is_android_sdk[%d] is_ios_sdk[%d]"
            " is_wap[%d] is_api[%d]", is_android_sdk, is_ios_sdk, is_wap, is_api);
    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        advt_data_t* adv = *iter;
        CDEBUG_LOG("feedbes_ocpc_dl_filter bid_type[%d] ocpc_level[%d] trans_type[%d]", adv->bid_type, adv->ocpc_level, adv->trans_type);
        bool is_filter = false;
        if (adv->bid_type == OCPC_BID_TYPE &&
                adv->trans_type == TRANS_TYPE_ACTIVATE &&
                adv->ocpc_level == OCPC_SECOND_LEVEL) {
            is_filter = true;
            if (g_switches_on(allow_feedbes_android_sdk_ocpc_dl) && is_android_sdk) {
                is_filter = false;
            }
            if (g_switches_on(allow_feedbes_ios_sdk_ocpc_dl) && is_ios_sdk) {
                is_filter = false;
            }
        }
        if (is_filter) {
            DEBUG_RECORD_DELETED_ADV(adv, "feedbes ocpc download ad filter");
            RECORD_ADV_MONITOR(q_ctx, adv, FEEDBES_OCPC_DL_FILTER, -1);
            iter = advlist->delete_adv(iter, FEEDBES_OCPC_DL_FILTER);
            CDEBUG_LOG("feedbes ocpc download filter idea_id[%lu] src_id[%u]", adv->idea_id, src_id);
        } else {
            CDEBUG_LOG("idea_id[%lu] do not filter by feedbes_ocpc_dl_filter", adv->idea_id);
            iter++;
        }
    }
    return 0;
}


int video_ad_sim_filter(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((advlist != NULL), -1, "advlist is null");

    std::set<uint32_t> trade_blacklist;
    if (params->has_cornerad_trade2_blacklist()) {
        str_to_int_set(params->cornerad_trade2_blacklist().c_str(), ',', trade_blacklist);
    }
    
    string first_cate(TD(q_ctx).aspreq_data.video_first_level_trade);
    string full_cate = first_cate + "_" + std::string(TD(q_ctx).aspreq_data.video_second_level_trade);
    bool hit_whitelist = true;
    bool hit_blacklist = false;
    bool occasion_exists = true;
    if (params->has_cornerad_video_cate_whitelist()) {
        std::set<string> video_catelog_whitelist;
        std::vector<string> catelogs;
        boost::split(catelogs, params->cornerad_video_cate_whitelist(), boost::is_any_of(","));

        for (std::vector<string>::iterator iter = catelogs.begin(); iter != catelogs.end(); iter++) {
            string utf8_val = *iter;
            if (utf8_val.size() == 0) {
                continue;
            }
            char trans_buf[FEED_MAX_QUERY_LEN] = {0};
            char catelog[FEED_MAX_QUERY_LEN] = {0};
            std::copy(utf8_val.begin(), utf8_val.end(), catelog);
            catelog[utf8_val.size()] = '\0';
            TRANS_STR_TO_GBK(trans_buf, catelog);
            video_catelog_whitelist.insert(std::string(catelog));
        }

        if (video_catelog_whitelist.size() > 0 
                && video_catelog_whitelist.find(first_cate) == video_catelog_whitelist.end()
                && video_catelog_whitelist.find(full_cate) == video_catelog_whitelist.end()) {
            CDEBUG_LOG("miss match cornerad video cate whitelist[%s]", full_cate.c_str());
            hit_whitelist = false;
        }
    }

    if (params->has_cornerad_video_cate_blacklist()) {
        std::set<string> video_catelog_blacklist;
        std::vector<string> catelogs;
        boost::split(catelogs, params->cornerad_video_cate_blacklist(), boost::is_any_of(","));

        for (std::vector<string>::iterator iter = catelogs.begin(); iter != catelogs.end(); iter++) {
            string utf8_val = *iter;
            if (utf8_val.size() == 0) {
                continue;
            }
            char trans_buf[FEED_MAX_QUERY_LEN] = {0};
            char catelog[FEED_MAX_QUERY_LEN] = {0};
            std::copy(utf8_val.begin(), utf8_val.end(), catelog);
            catelog[utf8_val.size()] = '\0';
            TRANS_STR_TO_GBK(trans_buf, catelog);
            video_catelog_blacklist.insert(std::string(catelog));
        }
        if (video_catelog_blacklist.size() > 0 
                && (video_catelog_blacklist.find(first_cate) != video_catelog_blacklist.end() 
                || video_catelog_blacklist.find(full_cate) != video_catelog_blacklist.end())) {
            CDEBUG_LOG("hit cornerad video cate blacklist[%s]", full_cate.c_str());
            hit_blacklist = true;
        }
    }
    if (FLAGS_enable_video_feature) {
        CDEBUG_LOG("video occasion filter enable");

        UpinProcessQueryCtx* upin_ctx =
            dynamic_cast<UpinProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, UpinProcessModule));
        if (upin_ctx != NULL) {
            video_feature_t& video_feature= upin_ctx->get_video_feature();
            uint32_t occasion_num = video_feature.occasion_vector.size();
            occasion_exists = occasion_num > 0;
            CDEBUG_LOG("video occasion filter find occasion:%u", occasion_num);
        }
    }
    
    std::vector<uint64_t> brand_signs_from_title;
    /* if this swithes is on.
     *  if we can extract brands from title, if mismatch (drop), else retain
     *  else (do similarity check)
    */ 
    std::vector<std::string> str_brand_signs_from_title;
    str_to_str_array(TD(q_ctx)._brands_from_video_title, ',', str_brand_signs_from_title);

    //base::StringSplitter sp(TD(q_ctx)._brands_from_video_title.c_str(), ',');
    //while (sp) {
    //    std::string field1(sp.field(), sp.length());
    //    str_brand_signs_from_title.emplace_back(field1);
    //    ++sp;
    //}
    // boost::split(str_brand_signs_from_title, TD(q_ctx)._brands_from_video_title, boost::is_any_of(","));
    for (std::vector<std::string>::iterator iter = str_brand_signs_from_title.begin(); 
            iter < str_brand_signs_from_title.end(); iter++) {
        // invalid conversion leads to invalid val, then this ad have a high prob to drop 
        uint64_t val=0;
        if (0 == convert_to_uint64(iter->c_str(), &val)) {
            CDEBUG_LOG("convert to uint64 success [%s]", iter->c_str());
        } else {
            val = 0;
        }
        brand_signs_from_title.emplace_back(val);
    }
    if (brand_signs_from_title.size() > 0) {
        CDEBUG_LOG("brand_signs extracted from title [%s], extract [%u] brands from title", 
                TD(q_ctx)._brands_from_video_title.c_str(),
                brand_signs_from_title.size());
    }

    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        advt_data_t* adv = *iter;

        if (trade_blacklist.find(adv->trade2) != trade_blacklist.end()) {
            DEBUG_RECORD_DELETED_ADV(adv, "cornerad trade blacklist");
            RECORD_ADV_MONITOR(q_ctx, adv, TRADE2_BL_FLT_NUM, -1);
            iter = advlist->delete_adv(iter, TRADE2_BL_FLT_NUM);
            CDEBUG_LOG("idea_id[%lu] filtered by cornerad trade2[%u]", adv->idea_id, adv->trade2);
            continue;
        }

        if (hit_blacklist || !hit_whitelist) {
            DEBUG_RECORD_DELETED_ADV(adv, "cornerad video cate limit");
            RECORD_ADV_MONITOR(q_ctx, adv, CORNERAD_FLT_NUM, -1);
            iter = advlist->delete_adv(iter, CORNERAD_FLT_NUM);
            CDEBUG_LOG("idea_id[%lu] filtered by video cate limit", adv->idea_id);
            continue;
        }

        if (!occasion_exists) {
            DEBUG_RECORD_DELETED_ADV(adv, "cornerad find not adpos");
            RECORD_ADV_MONITOR(q_ctx, adv, CORNERAD_FLT_NUM, -1);
            iter = advlist->delete_adv(iter, CORNERAD_FLT_NUM);
            CDEBUG_LOG("idea_id[%lu] filtered by video occasion not exists", adv->idea_id);
            continue;
        }

        if (brand_signs_from_title.size() != 0) {
            bool mismatch = true;
            for (std::vector<uint64_t>::iterator brand_iter = brand_signs_from_title.begin(); 
                    brand_iter < brand_signs_from_title.end(); brand_iter++) {
                if (*brand_iter == adv->brand_sign) {
                    mismatch = false;
                    break;
                }
            }
            if (mismatch) {
                DEBUG_RECORD_DELETED_ADV(adv, "ad_brand video_title mismatch");
                RECORD_ADV_MONITOR(q_ctx, adv, AD_BRAND_VIDEO_TITLE_MISMATCH_FLT_NUM, -1);
                iter = advlist->delete_adv(iter, AD_BRAND_VIDEO_TITLE_MISMATCH_FLT_NUM);
                CDEBUG_LOG("idea_id[%lu] filtered by ad_brand video_title mismatch, "\ 
                        "adv_brand_sign[%lu] doesn't match any brands extracted from video title", adv->idea_id, adv->brand_sign);
                continue;
            }
        }
        
        // 如果能从 video title 中提取到 brand 信息, 就不会走 相似性过滤逻辑
        // 如果 提取不出来, 就会走相似性 过滤逻辑
        if (brand_signs_from_title.size() == 0 && adv->video_ad_sim_status == 0) {
            DEBUG_RECORD_DELETED_ADV(adv, "similiarity between video and ad not fit");
            RECORD_ADV_MONITOR(q_ctx, adv, CORNERAD_FLT_NUM, -1);
            iter = advlist->delete_adv(iter, CORNERAD_FLT_NUM);
            CDEBUG_LOG("idea_id[%lu] filtered by sim status", adv->idea_id);
            continue;
        }

        iter++;
    }

    return 0;
}

int closeq_filter(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level){
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;

    CDEBUG_LOG("closeq filter enable");

    uint32_t closeq_thr = params->closeq_thr();
    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        advt_data_t* adv = *iter;
        if (adv->closeq > closeq_thr){
            CDEBUG_LOG("filter adv[%lu] for closeq[%d] greater than closeq_thr[%d]",
                    adv->idea_id, adv->closeq, closeq_thr);
            DEBUG_RECORD_DELETED_ADV(adv, "closeq filter");
            RECORD_ADV_MONITOR(q_ctx, adv, CLOSEQ_FLT_NUM, -1);
            iter = advlist->delete_adv(iter, CLOSEQ_FLT_NUM);
        } else {
            CDEBUG_LOG("filter adv[%lu] for closeq[%d] less than closeq_thr[%d]",
                    adv->idea_id, adv->closeq, closeq_thr);
            iter++;
        }
   }
   return 0;
}

int eplayq_filter(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level){
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;

    if (!g_switches_on(enable_eplayq_filter)) {
        CDEBUG_LOG("eplayq filter disable");
        return 0;
    }
    CDEBUG_LOG("eplayq filter enable");
    uint32_t eplayq_thr = params->eplayq_thr();
    if (aspreq_data.nettype == MOB_NET_TYPE_WIFI) {    
        eplayq_thr = params->wifi_eplayq_thr();
    }

    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        advt_data_t* adv = *iter;

        if (g_switches_on(reshow_ads_pass_flt_strategy) && adv->need_reshow) {
            CDEBUG_LOG("reshow ad[%lu] pass EPLAYQ_FLT", adv->idea_id);
            iter++;
            continue;
        }
        if (adv->is_need_eplayq && adv->eplayq < eplayq_thr){
            CDEBUG_LOG("filter adv[%lu] for eplayq[%d] less than eplayq_thr[%d]",
                    adv->idea_id, adv->eplayq, eplayq_thr);
            DEBUG_RECORD_DELETED_ADV(adv, "eplayq filter");
            RECORD_ADV_MONITOR(q_ctx, adv, EPLAYQ_FLT_NUM, -1);
            iter = advlist->delete_adv(iter, EPLAYQ_FLT_NUM);
        } else {
            CDEBUG_LOG("don't filter adv[%lu] for eplayq[%d] gt than eplayq_thr[%d]",
                    adv->idea_id, adv->eplayq, eplayq_thr);
            iter++;
        }
   }
   return 0;
}

char INTENT_ROIQ_FILTER_DICT[] = "intent_roiq_filter_dict";
int intentkeyword_roi_filter(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level){
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    for (iterator iter = advlist->begin(); iter != advlist->end();){
        //advt_data_t* adv = *iter;
        if ((*iter)->bid_type == OCPC_BID_TYPE 
                && (*iter)->match_type == MATCH_TYPE_INTENT_KEYWORDS) {
            if (((*iter)->model_bitmap & FEEDROIQ_GENERAL_MODEL) == 0
                    && ((*iter)->model_bitmap & FEEDROIQ_FORM_MODEL) == 0
                    && ((*iter)->model_bitmap & FEEDROIQ_ACTIVATE_MODEL) == 0
                    && ((*iter)->model_bitmap & FEEDBES_ROIQ_MODEL) == 0) {
                 ++iter;
                continue;
            }
            uint32_t intent_level = 0;
            intent_level = (*iter)->intent_keywords_info.intent_level;
            CDEBUG_LOG("intent roiq, adv[%lu]  roiq[%u] unitid[%lu] match_type[%u]",
                (*iter)->idea_id, (*iter)->roiq, (*iter)->unit_id, (*iter)->match_type);
            CDEBUG_LOG("intent roiq, adv[%lu]  roiq[%u] unitid[%lu] match_type[%u] intent_level[%u]",
                (*iter)->idea_id, (*iter)->roiq, (*iter)->unit_id, (*iter)->match_type, intent_level);
            const feed::feedas::new_dict::z::IntentkeywordRoiqFilter::V* roiqfilter_value_ptr = NULL;
            if ((roiqfilter_value_ptr = IntentkeywordRoiqFilter::seek((*iter)->unit_id, intent_level)) != NULL){
                if ((*iter)->roiq < roiqfilter_value_ptr->roiq_thr()) {
                    CDEBUG_LOG("filter adv[%lu] for intent roiq thr[%u] roiq[%u] unitid[%lu] intent_level[%u]",
                            (*iter)->idea_id,  roiqfilter_value_ptr->roiq_thr(), (*iter)->roiq,
                            (*iter)->unit_id, intent_level);
                    DEBUG_RECORD_DELETED_ADV(*iter, "intent roiq thrd filter");
                    RECORD_ADV_MONITOR(q_ctx, *iter, INTENT_ROIQ_FLT_NUM, -1);
                    iter = advlist->delete_adv(iter, INTENT_ROIQ_FLT_NUM);
                    continue;
                }
            } else if (params->is_default_intent_roiq_thr()) {
                uint32_t roiq_thr = params->default_intent_roiq_thr();
                for (int i = 0; i < params->intent_roiq_filter_size(); ++i) {
                    if (intent_level == params->intent_roiq_filter(i).intent_level()
                            && params->intent_roiq_filter(i).has_roiq_thr()) {
                        roiq_thr = params->intent_roiq_filter(i).roiq_thr();
                        break;
                    }
                }
                if ((*iter)->roiq < roiq_thr) {
                    CDEBUG_LOG("filter adv[%lu] for intent default roiq thr[%u] roiq[%u] unitid[%lu] intent_level[%u]",
                            (*iter)->idea_id, roiq_thr, (*iter)->roiq, (*iter)->unit_id, intent_level);
                    DEBUG_RECORD_DELETED_ADV(*iter, "intent roiq thrd filter");
                    RECORD_ADV_MONITOR(q_ctx, *iter, INTENT_ROIQ_FLT_NUM, -1);
                    iter = advlist->delete_adv(iter, INTENT_ROIQ_FLT_NUM);
                    continue;
                }
            }
        }
        ++ iter;
    }
    return 0;
}

int process_cache_redis(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {

    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    CHECK_STAT((params != NULL), -1, "params is null");
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    ThreadData& td = TD(q_ctx);
    if (advlist->empty() || !PD()->is_redis_inited() || !td.need_redis_update) {
        td.need_redis_update = false;
        CDEBUG_LOG("advlist is empty || redis not inited or no need update");
        return 0;
    }

    if (g_switches_on(off_cache_by_lowcpm)) {
        CDEBUG_LOG("off old cache method by lowcpm");
        return 0;
    }

    uint32_t cache_sort_type = params->cache_sort_type();
    if (cache_sort_type == 0) {
        advlist->sort(cpm_compare);
        CDEBUG_LOG("cache sort by cpm_compare");
    } else {
        advlist->sort(multarget_cpm_compare);
        CDEBUG_LOG("cache sort by multarget_cpm_compare");
    }

    CacheItem cache_item;
    cache_item.timestamp = get_us_time();

    uint32_t curr_num = 0;
    uint32_t cache_truncate_num = params->cache_truncate_num();
    uint32_t skip_num = advlist->size() > cache_truncate_num ?
        advlist->size() - cache_truncate_num : 0;
    double cache_min_cpm = params->cache_min_cpm();
    uint32_t cache_low_cpm_ad_num = params->cache_low_cpm_ad_num();
    uint32_t cnt = 0;
    CDEBUG_LOG("cache skip num[%u]", skip_num);
    for (iterator iter = advlist->begin(); iter != advlist->end(); iter++, ++curr_num) {
        advt_data_t* adv = *iter;
        if (adv->ad_type == PA_PRODUCT_AD_TYPE ||
                adv->ad_type == PA_CAMPAIGN_AD_TYPE ||
                adv->ad_type == GD_PRODUCT_AD_TYPE ||
                (g_switches_on(add_store_product) && (adv->ad_type == STORE_PRODUCT_AD_TYPE
                || adv->ad_type == PA_ECOMMENCE_STORE_CREATIVE_AD_TYPE
                || adv->ad_type == PA_ECOMMENCE_STORE_PRODUCT_AD_TYPE))) {
            CDEBUG_LOG("skip pa ads[%lu]", adv->idea_id);
            continue;
        }
        double cpm = adv->pricesort_q * adv->bid;
        if (adv->bid_type == CPM_BID_TYPE 
                && adv->ocpm_level != FROM_OCPC_SECOND_LEVEL) {
            cpm = adv->bid * (Q_FACTOR / 10000);
        }
        CDEBUG_LOG("redis cache_min_cpm[%.2lf] adv_cpm[%.2lf]",
                  cache_min_cpm, cpm);
        if (cache_low_cpm_ad_num > cnt && cache_min_cpm > cpm) {
            cache_item.ideaid_list.emplace_back(adv->idea_id);
            cache_item.unitid_list.emplace_back(adv->unit_id);
            CDEBUG_LOG("add adv[%lu] unit_id[%lu] to redis cache new",
                    adv->idea_id, adv->unit_id);
            ++cnt;
        }
    }

    td.cache_info.emplace_back(cache_item);
    return 0;
}

int dislike_clk_count_filter(
    QueryContext* q_ctx,
    uint64_t gid,
    const PluginParams* params,
    adv_list_t* advlist,
    void* extra_params, int run_level) {
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    CHECK_STAT((params != NULL), -1, "params is null");
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    ReqProcessQueryCtx* req_process_q_ctx =
                    dynamic_cast<ReqProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, ReqProcessModule));
    if (g_switches_on(fix_pointer_problem)) {
        if (req_process_q_ctx == NULL) {
            CFATAL_LOG("req_process_q_ctx is null");
            return 0;
        }
    }
    std::vector<uint64_t>& user_dislike_time_vector = req_process_q_ctx->get_user_dislike_time_vector();
    if (user_dislike_time_vector.size() == 0) {
        return 0;
    }
    time_t now = time(0);
	if (FLAGS_bda_test) {
        now = 1591848000;
    }

    std::sort(user_dislike_time_vector.begin(), user_dislike_time_vector.end());
    size_t l = 0;
    size_t r = 0;
    bool is_remove_all = false;
    // 确保r所指向的dislike行为发生在frrq_control_day_interval内
    while (r < user_dislike_time_vector.size() &&
            (now - user_dislike_time_vector[r]) > params->repeated_dislike_filter_time_interval()) {
        r += 1;
    }
    // 维护一个长度为day_interval的双指针区间
    // 如果该区间的长度大于等于dislike_clk_count_thr，那么不返回广告
    while (l <= r && r < user_dislike_time_vector.size()) {
        uint64_t dislike_time_l = user_dislike_time_vector[l];
        uint64_t dislike_time_r = user_dislike_time_vector[r];
        uint64_t time_delta = dislike_time_r - dislike_time_l;
        if (time_delta > params->repeated_dislike_clk_time_interval()) {
            l += 1;
        } else {
            size_t dislike_count = r - l + 1;
            if (dislike_count >= params->repeated_dislike_clk_count_thr()) {
                is_remove_all = true;
                break;
            }
            r += 1;
        }
    }
    if (is_remove_all) {
        for (iterator iter = advlist->begin(); iter != advlist->end();) {
            advt_data_t* adv = *iter;
            CDEBUG_LOG("adv[%lu] filter by dislike clk count filter", adv->idea_id);
            DEBUG_RECORD_DELETED_ADV(adv, "dislike clk count filter");
            RECORD_ADV_MONITOR(q_ctx, adv, DISLIKE_CLK_COUNT_FLT_NUM, -1);
            iter = advlist->delete_adv(iter, DISLIKE_CLK_COUNT_FLT_NUM);
        }
    }
    
    bool is_remove_all_by_prob = false;
    if (g_switches_on(using_dislike_clk_count_prob_filter) && !is_remove_all) {
        size_t l = 0;
        size_t r = 0;
        while (l <= r && r < user_dislike_time_vector.size()) {
            uint64_t dislike_time_l = user_dislike_time_vector[l];
            uint64_t dislike_time_r = user_dislike_time_vector[r];
            uint64_t time_delta = dislike_time_r - dislike_time_l;
            CDEBUG_LOG("l[%lu] r[%lu] time_delta[%lu] repeated_dislike_clk_time_interval[%lu]",
                            l, r, time_delta, params->repeated_dislike_clk_time_interval());

            if (time_delta > params->repeated_dislike_clk_time_interval()) {
                l += 1;
            } else {
                size_t dislike_count = r - l + 1;
                if (dislike_count >= params->repeated_dislike_clk_count_thr()) {
                    if (dislike_time_r + params->repeated_dislike_filter_time_interval() < now &&
                        dislike_time_r + params->repeated_dislike_filter_time_interval() + params->repeated_dislike_prob_filter_time_interval() >= now) {
                        is_remove_all_by_prob = true;
                        break;
                    }
                }
                r += 1;
            }
        }

        CDEBUG_LOG("is_remove_all_by_prob[%d]", is_remove_all_by_prob);

        if (is_remove_all_by_prob) {
            double rand_prob = uniform();

            if (FLAGS_bda_test) {
                rand_prob = 0.8;
            }
            CDEBUG_LOG("is_remove_all_by_prob[%d] rand_prob[%lf] prob_thr[%lf]", is_remove_all_by_prob, rand_prob, params->remove_all_adv_prob_thr());

            if (rand_prob >= params->remove_all_adv_prob_thr()) {
                for (iterator iter = advlist->begin(); iter != advlist->end();) {
                    advt_data_t* adv = *iter;
                    CDEBUG_LOG("adv[%lu] filter by dislike clk count prob filter", adv->idea_id);
                    DEBUG_RECORD_DELETED_ADV(adv, "dislike clk count prob filter");
                    RECORD_ADV_MONITOR(q_ctx, adv, DISLIKE_CLK_COUNT_PROB_FLT_NUM, -1);
                    iter = advlist->delete_adv(iter, DISLIKE_CLK_COUNT_PROB_FLT_NUM);
                }
            }
        }

    }

    return 0;
}

bool is_empty_trade1(uint32_t trade1) {
    return trade1 == 0;
}

int dislike_trade1_probility_filter(
    QueryContext* q_ctx,
    uint64_t gid,
    const PluginParams* params,
    adv_list_t* advlist,
    void* extra_params, int run_level) {
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    CHECK_STAT((params != NULL), -1, "params is null");
    CHECK_STAT((advlist != NULL), -1, "advlist is null");

    const std::vector<DislikeTrade1Item>& dislike_trade1_vector = TD(q_ctx)._dislike_trade1_vector;
    CDEBUG_LOG("dislike_trade1_vector size[%u]", dislike_trade1_vector.size());
    time_t now = time(0);
    if (FLAGS_bda_test) {
        now = 1594051200;
    }

    std::set<uint32_t> had_to_deleted_trade1;
    for (size_t i = 0; i < dislike_trade1_vector.size(); ++i) {
        const DislikeTrade1Item& dislike_trade1_item = dislike_trade1_vector[i];

        if (!g_switches_on(using_dislike_trade1_prob_filter_on_empty_trade1) &&
            is_empty_trade1(dislike_trade1_item.trade1)) {
            CDEBUG_LOG("dislike_trade1_probability_filter not use in empty trade1");
            continue;
        }

        double rand_prob = uniform();
        if (FLAGS_bda_test) {
            rand_prob = 0.8;
        }

        CDEBUG_LOG("rand_prob[%lf]", rand_prob);

        if (dislike_trade1_item.dislike_time + dislike_trade1_item.filter_time_interval < now && 
            dislike_trade1_item.dislike_time + dislike_trade1_item.filter_time_interval + params->prob_filter_time_interaval() >= now &&
            rand_prob >= params->remove_adv_by_trade1_prob_thr()) {
            had_to_deleted_trade1.emplace(dislike_trade1_item.trade1);
            CDEBUG_LOG("rand_prob[%lf] gt prob_thr[%lf] trade1[%lu] need to deleted",
                             rand_prob, params->remove_adv_by_trade1_prob_thr(), dislike_trade1_item.trade1);
        }
    }

    for (iterator iter = advlist->begin(); iter != advlist->end();){
        bool hit_probility_filter = false;
        CDEBUG_LOG("trade1[%u] meg_trade1[%u]", (*iter)->trade1, (*iter)->meg_trade1);
        if (had_to_deleted_trade1.find((*iter)->meg_trade1) != had_to_deleted_trade1.end()) {
            hit_probility_filter = true;
        }
        if (hit_probility_filter) {
            CDEBUG_LOG("adv[%lu] filter by dislike trade1 probability filter", (*iter)->idea_id);
            DEBUG_RECORD_DELETED_ADV(*iter, "dislike trade1 probability filter");
            RECORD_ADV_MONITOR(q_ctx, *iter, USER_DISLIKE_TRADE1_PROB_FLT_NUM, -1);
            iter = advlist->delete_adv(iter, USER_DISLIKE_TRADE1_PROB_FLT_NUM);

        } else {
            ++iter;
        }
    }

    return 0;
}

char ENCOURAGE_VIDEO_CONTROL_CPA_DICT[] = "encourage_video_control_cpa_dict";
int control_cpa_filter(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level){
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    CDEBUG_LOG("before cpa filter, adv num:%u", advlist->size());
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    uint32_t cmatch = aspreq_data.cmatch[0];
    char device_id[NORMAL_BUFFER_LEN] = {0};
    if (aspreq_data.os_id == MOB_OS_ID_IPHONE) {
        snprintf(device_id, NORMAL_BUFFER_LEN, "%s", aspreq_data.ios_idfa_md5);
    } else if (aspreq_data.os_id == MOB_OS_ID_ANDROID) {
        snprintf(device_id, NORMAL_BUFFER_LEN, "%s", aspreq_data.android_imei_md5);
    }
    for (iterator iter = advlist->begin(); iter != advlist->end();){
        bool hit_filter = false;
        if (EncourageVideoControlCPADict::seek(cmatch, device_id, (*iter)->plan_id) != NULL){
            CDEBUG_LOG("adv[%lu] hit dict for control_cpa_filter device_id[%s] plan_id[%lu] "
                    "cmatch[%u]", (*iter)->idea_id,  device_id, (*iter)->plan_id, cmatch);
            hit_filter = true;
        } else if (EncourageVideoControlCPADict::seek(0, device_id, (*iter)->plan_id) != NULL){
            CDEBUG_LOG("adv[%lu] hit dict for common control_cpa_filter device_id[%s] "
                    "plan_id[%lu]", (*iter)->idea_id,  device_id, (*iter)->plan_id);
            hit_filter = true;
        }
        if (hit_filter) {
            CDEBUG_LOG("filter adv [%lu] for control_cpa_filter", (*iter)->idea_id);
            DEBUG_RECORD_DELETED_ADV(*iter, "control cpa filter");
            RECORD_ADV_MONITOR(q_ctx, *iter, CONTROL_CPA_FILTER, -1);
            iter = advlist->delete_adv(iter, CONTROL_CPA_FILTER);
            continue;
        }
        ++ iter;
    }
    return 0;
}

bool ocpc_cpm_compare(advt_data_t* const & left, advt_data_t* const & right) {

    // cpm from high to low
    if (left->ocpc_pricesort_score != right->ocpc_pricesort_score) {
        return left->ocpc_pricesort_score > right->ocpc_pricesort_score;
    }

    // idea_id from low to high
    if (left->idea_id != right->idea_id) {
        return left->idea_id < right->idea_id;
    }
    return false;
}


int trade2_block_filter(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level){
    if (g_switches_on(trade2_block_admit_on)){
        return 0;
    }
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    std::vector<uint32_t> &trade2_block_list = TD(q_ctx).aspreq_data.trade2_block_list;
    if (trade2_block_list.empty()) {
        CDEBUG_LOG("trade2_block_list is empty, no need filter");
        return 0;
    }
    for (int i = 0; i < trade2_block_list.size(); ++i) {
        for (iterator iter = advlist->begin(); iter != advlist->end();) {
            advt_data_t* adv = *iter;
            if (adv->trade2 == trade2_block_list[i]) {
                CDEBUG_LOG("filter adv[%lu] for trade2[%u]", 
                        adv->idea_id, adv->trade2);
                RECORD_ADV_MONITOR(q_ctx, adv, TRADE2_BLOCK_FLT_NUM, -1);
                iter = advlist->delete_adv(iter, TRADE2_BLOCK_FLT_NUM);
            } else {
                iter++;
            }
        }
    }
    return 0;
}

char UNIT_ROIQ_FILTER_DICT[] = "unit_roiq_filter_dict";
int unit_roi_filter(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level){
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    ThreadData& td = TD(q_ctx);
    uint32_t src_id = 0;
    //使用run_level来获取srcid,插件能在gid和多广告位队列两种级别自适应
    src_id = get_src_by_run_level(q_ctx, gid, run_level);

    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        if ((*iter)->bid_type != OCPC_BID_TYPE) {
            ++iter;
            continue;
        }

        if (((*iter)->model_bitmap & FEEDROIQ_GENERAL_MODEL) == 0
                && ((*iter)->model_bitmap & FEEDROIQ_FORM_MODEL) == 0
                && ((*iter)->model_bitmap & FEEDROIQ_ACTIVATE_MODEL) == 0
                && ((*iter)->model_bitmap & FEEDBES_ROIQ_MODEL) == 0) {
            ++iter;
            continue;
        }

        CDEBUG_LOG("unit level, adv[%lu]  roiq[%u] unitid[%lu] match_type[%u] src_id[%u]",
            (*iter)->idea_id, (*iter)->roiq, (*iter)->unit_id, (*iter)->match_type, src_id);
        const feed::feedas::new_dict::z::UnitLevelRoiqFilter::V* roiqfilter_value_ptr = NULL;
        if ((roiqfilter_value_ptr = UnitLevelRoiqFilter::seek((*iter)->unit_id, src_id, (*iter)->match_type)) != NULL){
            if ((*iter)->roiq < roiqfilter_value_ptr->roiq_thr()) {
                CDEBUG_LOG("unit level roiq filter adv[%lu] for roiq thr[%u] roiq[%u] unitid[%lu] match_type[%u] src_id[%u]",
                        (*iter)->idea_id,  roiqfilter_value_ptr->roiq_thr(), (*iter)->roiq,
                        (*iter)->unit_id, (*iter)->match_type, src_id);
                DEBUG_RECORD_DELETED_ADV(*iter, "roiq thrd filter");
                RECORD_ADV_MONITOR(q_ctx, *iter, UNIT_RIOQ_FLT_NUM, -1);
                iter = advlist->delete_adv(iter, UNIT_RIOQ_FLT_NUM);
                continue;
            }
        } 
        ++iter;  
    }
    return 0;
}

char USER_ROIQ_FILTER_DICT[] = "user_roiq_filter_dict";
char ADID_TU_ROIQ_FILTER_DICT[] = "adid_tu_roiq_filter_dict";
char BES_USERID_TU_ROIQ_FILTER_DICT[] = "bes_userid_tu_roiq_filter_dict";
int user_roi_filter(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level){
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    ThreadData& td = TD(q_ctx);
    uint32_t src_id = 0;
    //find src_id
    (void)  params;
    (void) extra_params;
    src_id = get_src_by_run_level(q_ctx, gid, run_level);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    const char* tu = aspreq_data.chargelog[0].tu;
    const uint32_t cmatch = aspreq_data.cmatch[0];
    const char* app_sid = aspreq_data.chargelog[0].app_sid;
    CDEBUG_LOG("user_roi_filter_start");
    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        CDEBUG_LOG("userid[%d] bid_type[%d] ocpc_level[%d]",(*iter)->user_id, (*iter)->bid_type,(*iter)->ocpc_level);

        if (g_switches_on(bes_userid_tu_roiq_filter)) {
            CDEBUG_LOG("user_roi_filter_tu_start");
            uint32_t roiq_thr = 0;
            uint32_t userid = (*iter)->user_id;
            std::tuple<uint32_t, const uint32_t, const char*, const char*> keys[] = 
            {
                {userid, cmatch, app_sid, tu},
                {userid, cmatch, app_sid, "*"},
                {userid, cmatch, "*", "*"},
            };
            if (BesUseridTuRoiqFilterDict::seek_any(keys, [&](const auto* item) {
                roiq_thr = item->roiq_thr();
                return true;
            })) {
                CDEBUG_LOG("userid[%d] cmatch[%d] appsid[%s] tu[%s] roiq_thr[%u]",
                    userid, cmatch, app_sid, tu, roiq_thr);
            } else {
                CDEBUG_LOG("userid[%d] cmatch[%d] appsid[%s] tu[%s] not hit bes_userid_tu_roiq_filter_dict",
                    userid, cmatch, app_sid, tu);
            }
            if ((*iter)->roiq < roiq_thr) {
                DEBUG_RECORD_DELETED_ADV(*iter, "userid tu roiq thrd filter");
                RECORD_ADV_MONITOR(q_ctx, *iter, USER_RIOQ_FLT_NUM, -1);
                iter = advlist->delete_adv(iter, USER_RIOQ_FLT_NUM);
                CDEBUG_LOG("userid[%d] cmatch[%d] appsid[%s] tu[%s] roiq[%u] roiq_thr[%u]",
                    userid, cmatch, app_sid, tu, (*iter)->roiq, roiq_thr);
                continue;
            }
        }
        
        if ((*iter)->bid_type != OCPC_BID_TYPE ||
            (*iter)->ocpc_level != OCPC_SECOND_LEVEL) {
            if (g_switches_on(bes_cpc_roiq_func) && (*iter)->is_cpc_req_roiq) {
                CDEBUG_LOG("user level roiq filter func for cpc adv[%lu] userid[%lu] tag[%u].",
                        (*iter)->idea_id, (*iter)->user_id, (*iter)->is_cpc_req_roiq);
            } else {
                ++iter;
                CDEBUG_LOG("userid[%d] filtered by is_cpc_req_roiq",(*iter)->user_id);
                continue;
            }
        }
        CDEBUG_LOG("user level, adv[%lu]  roiq[%u] userid[%lu]  src_id[%u]",
            (*iter)->idea_id, (*iter)->roiq, (*iter)->user_id, src_id);

        const feed::feedas::new_dict::z::UserLevelRoiqFilter::V* roiqfilter_value_ptr = NULL;
        if ((roiqfilter_value_ptr = UserLevelRoiqFilter::seek((*iter)->user_id, src_id)) != NULL){
            //user_level filter
            if ((*iter)->roiq < roiqfilter_value_ptr->roiq_thr()) {
                CDEBUG_LOG("user level roiq filter adv[%lu] for roiq thr[%u] roiq[%u] userid[%lu] src_id[%u]",
                        (*iter)->idea_id,  roiqfilter_value_ptr->roiq_thr(), (*iter)->roiq,
                        (*iter)->user_id,  src_id);
                DEBUG_RECORD_DELETED_ADV(*iter, "user_level roiq thrd filter");
                RECORD_ADV_MONITOR(q_ctx, *iter, USER_RIOQ_FLT_NUM, -1);
                iter = advlist->delete_adv(iter, USER_RIOQ_FLT_NUM);
                continue;
            }
        } 
        
        if (g_switches_on(bes_user_tu_roi_filter)) {
            const feed::feedas::new_dict::z::AdidTuRoiqFilter::V* adid_tu_roiq_filter_ptr = NULL;
            bool hit_flag = false;
            if ((adid_tu_roiq_filter_ptr = AdidTuRoiqFilter::seek(UNITID_DIM, 
                            (*iter)->unit_id, tu)) != NULL) {
                hit_flag = true;
            } else if ((adid_tu_roiq_filter_ptr = AdidTuRoiqFilter::seek(PLANID_DIM,
                            (*iter)->plan_id, tu)) != NULL) {
                hit_flag = true;
            } else if ((adid_tu_roiq_filter_ptr = AdidTuRoiqFilter::seek(USERID_DIM,
                            (*iter)->user_id, tu)) != NULL) {
                hit_flag = true;
            }
            if (hit_flag && ((*iter)->roiq < adid_tu_roiq_filter_ptr->roiq_thr())) {
                CDEBUG_LOG("ad tu level roiq filter adv[%lu] for roiq thr[%u] roiq[%u] userid[%lu] "
                        "unitid[%lu] tu[%s]", (*iter)->idea_id, adid_tu_roiq_filter_ptr->roiq_thr(),
                        (*iter)->roiq, (*iter)->user_id, (*iter)->unit_id, tu);
                DEBUG_RECORD_DELETED_ADV(*iter, "ad_tu_level roiq thrd filter");
                RECORD_ADV_MONITOR(q_ctx, *iter, ADID_TU_RIOQ_FLT_NUM, -1);
                iter = advlist->delete_adv(iter, ADID_TU_RIOQ_FLT_NUM);
                continue;
            }
        }
        ++iter;  
    }
    return 0;
}

char BES_USERID_TU_CTRQ_FILTER_DICT[] = "bes_userid_tu_ctrq_filter_dict";
int user_ctr_filter(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level){
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    ThreadData& td = TD(q_ctx);
    uint32_t src_id = 0;
    //find src_id
    (void)  params;
    (void) extra_params;
    src_id = get_src_by_run_level(q_ctx, gid, run_level);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    const char* tu = aspreq_data.chargelog[0].tu;
    const uint32_t cmatch = aspreq_data.cmatch[0];
    const char* app_sid = aspreq_data.chargelog[0].app_sid;
    CDEBUG_LOG("user_ctr_filter_start");
    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        CDEBUG_LOG("userid[%d] bid_type[%d] ocpc_level[%d]",(*iter)->user_id, (*iter)->bid_type,(*iter)->ocpc_level);

        if (g_switches_on(bes_userid_tu_ctrq_filter)) {
            CDEBUG_LOG("user_ctr_filter_tu_start");
            uint32_t ctrq_thr = 0;
            uint32_t userid = (*iter)->user_id;
            std::tuple<uint32_t, const uint32_t, const char*, const char*> keys[] = 
            {
                {userid, cmatch, app_sid, tu},
                {userid, cmatch, app_sid, "*"},
                {userid, cmatch, "*", "*"},
            };
            if (BesUseridTuCtrqFilterDict::seek_any(keys, [&](const auto* item) {
                ctrq_thr = item->ctrq_thr();
                return true;
            })) {
                CDEBUG_LOG("userid[%d] cmatch[%d] appsid[%s] tu[%s] ctrq_thr[%u]",
                    userid, cmatch, app_sid, tu, ctrq_thr);
            } else {
                CDEBUG_LOG("userid[%d] cmatch[%d] appsid[%s] tu[%s] not hit bes_userid_tu_ctrq_filter_dict",
                    userid, cmatch, app_sid, tu);
            }
            if ((*iter)->ctrq < ctrq_thr) {
                DEBUG_RECORD_DELETED_ADV(*iter, "userid tu ctrq thrd filter");
                RECORD_ADV_MONITOR(q_ctx, *iter, USER_CTRQ_FLT_NUM, -1);
                iter = advlist->delete_adv(iter, USER_CTRQ_FLT_NUM);
                CDEBUG_LOG("userid[%d] cmatch[%d] appsid[%s] tu[%s] ctrq[%u] ctrq_thr[%u]",
                    userid, cmatch, app_sid, tu, (*iter)->ctrq, ctrq_thr);
                continue;
            }
        }
        
        ++iter;  
    }
    return 0;
}

char MUL_ROIQ_FILTER_DICT[] = "mul_roiq_filter_dict";
int mul_roi_filter(QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level){
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    CHECK_STAT((params != NULL), -1, "params is null");
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    ThreadData& td = TD(q_ctx);
    uint32_t src_id = 0;
    aspreq_data_t& aspreq_data = td.aspreq_data;

    //find src_id
    (void) params;
    (void) extra_params;
    src_id = get_src_by_run_level(q_ctx, gid, run_level);
    const char* app_sid = aspreq_data.chargelog[0].app_sid;
    const char* tu = aspreq_data.chargelog[0].tu;
    CHECK_STAT((app_sid != NULL), -1, "app_sid is null");
    CHECK_STAT((tu != NULL), -1, "tu is null");

    uint32_t UNIT_ID = 1;
    uint32_t USER_ID = 0;

    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        if ((*iter)->bid_type != OCPC_BID_TYPE ||
            (*iter)->ocpc_level != OCPC_SECOND_LEVEL) {
                ++iter;
                continue;
        }

        uint64_t unit_id = (*iter)->unit_id;
        uint64_t user_id = (*iter)->user_id;
        uint32_t roiq = (*iter)->roiq;
        uint64_t idea_id = (*iter)->idea_id;
        uint32_t roiq_thr = 0;

        CDEBUG_LOG("info adv[%lu] roiq[%u] unitid[%lu] userid[%lu] src_id[%u] appsid[%s] tu[%s]",
            idea_id, roiq, unit_id, user_id, src_id, app_sid, tu);
        const feed::feedas::new_dict::z::MulLevelRoiqFilter::V* roiqfilter_value_ptr = NULL;

        std::tuple<uint32_t, const char*, const char*, uint32_t, uint64_t> keys[] = 
            {
                {src_id, app_sid, tu, UNIT_ID, unit_id},
                {src_id, app_sid, tu, USER_ID, user_id},
                {src_id, app_sid, "*", UNIT_ID, unit_id},
                {src_id, app_sid, "*", USER_ID, user_id},
                {src_id, "*", "*", UNIT_ID, unit_id},
                {src_id, "*", "*", USER_ID, user_id},
            };

        if (MulLevelRoiqFilter::seek_any(keys, [&](const auto* item) {
                    roiq_thr = item->roiq_thr();
                    return roiq < roiq_thr;
                })
            ) {
                CDEBUG_LOG("adv[%lu] hit dict, roiq[%u] roiq thr[%u]",
                            idea_id, roiq, roiq_thr);
                DEBUG_RECORD_DELETED_ADV(*iter, "roiq thrd filter");
                RECORD_ADV_MONITOR(q_ctx, *iter, MUL_ROIQ_FLT_NUM, -1);
                iter = advlist->delete_adv(iter, MUL_ROIQ_FLT_NUM);
                continue;
        } else {
            CDEBUG_LOG("adv[%lu] pass roiq[%u] roiq thr[%lu]", idea_id, roiq, roiq_thr);
        }

        ++iter;
    }
    return 0;       
}

char DEEPROIQ_FILTER_DICT[] = "deeproiq_filter_dict";
char BES_DEEPROIQ_FILTER_DICT[] = "bes_deeproiq_filter_dict";
// 针对商店流量设置客户黑名单，命中强制走deeproiq过滤
char BES_DEEPROIQ_BLACKLIST_DICT[] = "bes_deeproiq_blacklist_dict"; 
char BES_ZERO_DEEPQ_FILTER_SKIP_DICT[] = "bes_zero_deepq_filter_skip_dict";
char BES_SKIP_DEEPTHR_TU_DICT[] = "bes_skip_deepthr_tu_dict";
char DEEP_ROIQ_TU_FILTER_DICT[] = "deep_roiq_tu_filter_dict";
char BES_SKIP_DEEPTHR_MININGTYPE_DICT[] = "bes_skip_deepthr_miningtype_dict";
char BES_DEEPROIQ_MINING_FILTER_DICT[] = "bes_deeproiq_mining_filter_dict";
int deeproiq_filter(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level){
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    ThreadData& td = TD(q_ctx);
    uint32_t src_id = 0;
    //使用run_level来获取srcid,插件能在gid和多广告位队列两种级别自适应
    src_id = get_src_by_run_level(q_ctx, gid, run_level);
    
    aspreq_data_t& aspreq_data = td.aspreq_data;
    const char* app_sid = aspreq_data.chargelog[0].app_sid;
    const char* tu = aspreq_data.chargelog[0].tu;
    uint32_t cmatch = aspreq_data.cmatch[0];

    // 商店流量跳过deeproiq过滤
    bool is_skip_deeproiq_filter = false;
    if (g_switches_on(bes_shop_skip_deeproiq_filter) && params->has_bes_appsid_skip_deeproiq_filter()) {
        const string& bes_appsid_skip_deeproiq = params->bes_appsid_skip_deeproiq_filter();
        CDEBUG_LOG("feedas: get params bes_appsid_skip_deeproiq[%s]", bes_appsid_skip_deeproiq.c_str());
        if (is_string_in_config(bes_appsid_skip_deeproiq, app_sid)) {
            is_skip_deeproiq_filter = true;
            CDEBUG_LOG("feedas: appsid[%s] in bes_appsid_skip_deeproiq, set is_skip_deeproiq_filter[%d]",
            app_sid, is_skip_deeproiq_filter);
        }
    }

    // bes remark pass filter
    std::set<uint32_t> bes_thr_filter_pass_miningtype_set;
    if (g_switches_on(bes_filter_pass_miningtype)) {
        if (PD()->global_params_conf->has_bes_thr_filter_pass_miningtype_list()) {
            std::string bes_thr_filter_pass_miningtype_list = 
                PD()->global_params_conf->bes_thr_filter_pass_miningtype_list();
            bes_thr_filter_pass_miningtype_set.clear();
            parse_string_into_uint_set(bes_thr_filter_pass_miningtype_list, bes_thr_filter_pass_miningtype_set);
            CDEBUG_LOG("deeproiq_filter: global_params->bes_thr_filter_pass_miningtype_set size[%u]",
                    bes_thr_filter_pass_miningtype_set.size());
        }
    }

    const uint32_t bes_support_pass_deeproiq_filter = PD()->global_params_conf->bes_support_pass_deeproiq_filter();

    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        if (g_switches_on(video_explore_skip_deeproiq_filter) && td.is_video_explore_pv && is_video_mtid((*iter)->mt_id)) {
            CDEBUG_LOG("video explore, adv[%lu] mt[%u] skip deeproiq_filter", (*iter)->idea_id, (*iter)->mt_id);
            ++iter;
            continue;
        }

        if (g_switches_on(bes_shop_skip_deeproiq_filter) && is_skip_deeproiq_filter) {
            if (BesDeeproiqBlacklistDict::seek(ENTITY_DIM, (*iter)->entity_id_new) != NULL || 
                BesDeeproiqBlacklistDict::seek(USER_DIM, (*iter)->user_id) != NULL) {
                CDEBUG_LOG("feedas: hit bes_deeproiq_blacklist");
            } else {
                CDEBUG_LOG("feedas: customer not hit bes_deeproiq_blacklist, skip deeproiq filter");
                iter++;
                continue;
            }
        }

        if (g_switches_on(enable_one_click_inherit) && is_inheritor(*iter))  { 
            CDEBUG_LOG("one_click_inherit, adv[%lu] skip deeproiq_filter", (*iter)->idea_id);
            iter++;
            continue;
        }
        
        if (g_switches_on(bes_tu_skip_deeproiq_filter)) {
            // 词典实际分为两个功能，格式都为 userid+tu
            // 配置userid=0，则标注跳过当前tu
            // 否则为标注当前账户在tu上不跳过
            uint32_t default_userid = 0;
            if (BesSkipDeepThrTuDict::seek(default_userid, tu) != NULL) {
                if (BesSkipDeepThrTuDict::seek((*iter)->user_id, tu) != NULL) {
                    CDEBUG_LOG("tu[%s] skip deeproiq_filter but adv[%lu] hit not skip.",
                            tu, (*iter)->user_id);
                } else {
                    CDEBUG_LOG("tu[%s] skip deeproiq_filter and adv[%lu] not hit except.",
                            tu, (*iter)->user_id);
                    iter++;
                    continue;
                }
            }
        }
        
        if (g_switches_on(bes_miningtype_skip_deeproiq_filter)) {
            //词典格式为userid+miningtype+appsid+tu
            //userid、appsid、tu通配为0下miningtype跳过
            uint32_t default_userid = 0;
            if (BesSkipDeepThrMiningtypeDict::seek(default_userid, (*iter)->mining_type, "0", "0") != NULL) {
                CDEBUG_LOG("miningtype[%u] in dict, skip deeproiq_filter", (*iter)->mining_type);
                iter++;
                continue;
            } else if (BesSkipDeepThrMiningtypeDict::seek((*iter)->user_id, (*iter)->mining_type, "0", "0") != NULL) {
                CDEBUG_LOG("adv[%lu] miningtype[%u] in dict, skip deeproiq_filter", 
                            (*iter)->user_id, (*iter)->mining_type);
                iter++;
                continue;
            } else if (BesSkipDeepThrMiningtypeDict::seek((*iter)->user_id, (*iter)->mining_type, app_sid, tu) != NULL) {
                CDEBUG_LOG("adv[%lu] and miningtype[%u] appsid[%s] tu[%s] in dict, skip deeproiq_filter",
                            (*iter)->user_id, (*iter)->mining_type, app_sid, tu);
                iter++;
                continue;
            }            
        }

        /****** bes-boost跳过过滤插件 ******/
        if ((!g_switches_on(bes_support_v3)) && g_switches_on(bes_support_v2) && 
                (bes_support_pass_deeproiq_filter & (*iter)->bes_support_type_new > 0)) {
            CDEBUG_LOG("adv[%lu] bes_support_type_new[%u] bes_support_pass_deeproiq_filter[%u], pass filter",
                    (*iter)->idea_id, (*iter)->bes_support_type_new, bes_support_pass_deeproiq_filter);
            iter++;
            continue;
        }

        if (g_switches_on(bes_support_v3) &&
                ((bes_support_pass_deeproiq_filter & (*iter)->bes_support_type_new) > 0)) {
            CDEBUG_LOG("bes_support_v3->adv[%lu] bes_support_type_new[%u] bes_support_pass_deeproiq_filter[%u], pass filter",
                    (*iter)->idea_id, (*iter)->bes_support_type_new, bes_support_pass_deeproiq_filter);
            iter++;
            continue;
        }
        /****** bes-boost跳过过滤插件 ******/

        // bes remark pass filter
        if (g_switches_on(bes_filter_pass_miningtype)) {
            if (bes_thr_filter_pass_miningtype_set.find((*iter)->mining_type) != bes_thr_filter_pass_miningtype_set.end()) {
                CDEBUG_LOG("deeproiq_filter: bes_thr_filter_pass_miningtype, adv[%lu] mining_type[%u], pass filter",
                        (*iter)->unit_id, (*iter)->mining_type);
                iter++;
                continue;
            }
        }
        
        if (!((*iter)->bid_type == OCPC_BID_TYPE &&
                (*iter)->ocpc_level == OCPC_SECOND_LEVEL &&
                (*iter)->is_ocpc_deep == true)) {
            ++iter;
            continue;
        }

        CDEBUG_LOG("adv[%lu]  deep_transtype[%u], deeproiq[%u] unitid[%lu] cmatch[%u] userid[%u], planid[%u]",
            (*iter)->idea_id, (*iter)->deep_trans_type, (*iter)->deeproiq, (*iter)->unit_id, cmatch, (*iter)->user_id, (*iter)->plan_id);
        
        if (g_switches_on(bes_zero_deepq_filter)) {
            bool filter_flag = true;

            if (BesZeroDeepQFilerSkipDict::seek(USERID_DIM, (*iter)->user_id) != NULL
                    || BesZeroDeepQFilerSkipDict::seek(PLANID_DIM, (*iter)->plan_id) != NULL
                    || BesZeroDeepQFilerSkipDict::seek(UNITID_DIM, (*iter)->unit_id) != NULL) {
                filter_flag = false;
            }
            
            if (filter_flag && (*iter)->deeproiq < EPS) {
                CDEBUG_LOG("deeproiq filter adv[%lu] as the deepq[%u] is zero "
                        "for unitid[%lu] cmatch[%u] remain_deep_trans_type[%u]",
                        (*iter)->idea_id, (*iter)->deeproiq,
                        (*iter)->unit_id, cmatch, (*iter)->remain_deep_trans_type);
                DEBUG_RECORD_DELETED_ADV(*iter, "zero deepq filter");
                RECORD_ADV_MONITOR(q_ctx, *iter, BES_ZERODEEPQ_FLT_NUM, -1);

                EXPAND_ASN_DELETE(iter, advlist, BES_ZERODEEPQ_FLT_NUM);
                continue;
            }
        }
        
        if (g_switches_on(bes_remain_q_filter)) {
            const feed::feedas::new_dict::z::DeepRoiqFilter::V* deeproiqfilter_value_ptr = NULL;
            bool hit_flag = false;

            if (g_switches_on(enable_one_click_inherit_only_q)) {
                const advt_data_t* t_adv = (*iter)->bound_adv_being_inherited ? (*iter)->bound_adv_being_inherited : (*iter);

                if ((deeproiqfilter_value_ptr = DeepRoiqFilter::seek(UNITID_DIM,
                                cmatch, t_adv->remain_deep_trans_type, t_adv->unit_id)) != NULL) {
                    hit_flag = true;
                } else if ((deeproiqfilter_value_ptr = DeepRoiqFilter::seek(PLANID_DIM,
                                cmatch, t_adv->remain_deep_trans_type, t_adv->plan_id)) != NULL) {
                    hit_flag = true;
                } else if ((deeproiqfilter_value_ptr = DeepRoiqFilter::seek(USERID_DIM,
                                cmatch, t_adv->remain_deep_trans_type, t_adv->user_id)) != NULL) {
                    hit_flag = true;
                }
                CDEBUG_LOG("one_click_inherit_only_q DeepRoiqFilter remain_deeproiq unit_id[%lu]", t_adv->unit_id);
            } else {
                if ((deeproiqfilter_value_ptr = DeepRoiqFilter::seek(UNITID_DIM,
                                cmatch, (*iter)->remain_deep_trans_type, (*iter)->unit_id)) != NULL) {
                    hit_flag = true;
                } else if ((deeproiqfilter_value_ptr = DeepRoiqFilter::seek(PLANID_DIM,
                                cmatch, (*iter)->remain_deep_trans_type, (*iter)->plan_id)) != NULL) {
                    hit_flag = true;
                } else if ((deeproiqfilter_value_ptr = DeepRoiqFilter::seek(USERID_DIM,
                                cmatch, (*iter)->remain_deep_trans_type, (*iter)->user_id)) != NULL) {
                    hit_flag = true;
                }
            }
            
            if (hit_flag && ((*iter)->remain_deeproiq < deeproiqfilter_value_ptr->deeproiq_thr())) {
                CDEBUG_LOG("deeproiq filter adv[%lu] for remain_deeproiq thr[%u] "
                        "remainq[%u] unitid[%lu] cmatch[%u] remain_deep_trans_type[%u]",
                        (*iter)->idea_id, deeproiqfilter_value_ptr->deeproiq_thr(), (*iter)->remain_deeproiq,
                        (*iter)->unit_id, cmatch, (*iter)->remain_deep_trans_type);
                DEBUG_RECORD_DELETED_ADV(*iter, "remain deeproiq thrd filter");
                RECORD_ADV_MONITOR(q_ctx, *iter, BES_REMAINQ_FLT_NUM, -1);

                EXPAND_ASN_DELETE(iter, advlist, BES_REMAINQ_FLT_NUM);
                continue;
            }
        }
        
        const feed::feedas::new_dict::z::DeepRoiqFilter::V* deeproiqfilter_value_ptr = NULL;
        if (g_switches_on(enable_one_click_inherit_only_q)) {
            const advt_data_t* t_adv = (*iter)->bound_adv_being_inherited ? (*iter)->bound_adv_being_inherited : (*iter);
            if ((deeproiqfilter_value_ptr = DeepRoiqFilter::seek(UNITID_DIM,
                            cmatch, t_adv->deep_trans_type, t_adv->unit_id)) == NULL) {
                if ((deeproiqfilter_value_ptr = DeepRoiqFilter::seek(PLANID_DIM,
                                cmatch, t_adv->deep_trans_type, t_adv->plan_id)) == NULL) {
                    if ((deeproiqfilter_value_ptr = DeepRoiqFilter::seek(USERID_DIM,
                                    cmatch, t_adv->deep_trans_type, t_adv->user_id)) == NULL) {
                        ++iter;
                        continue;
                    }
                }
            }
            CDEBUG_LOG("one_click_inherit_only_q DeepRoiqFilter unit_id[%lu]", t_adv->unit_id);
        } else {
            if ((deeproiqfilter_value_ptr = DeepRoiqFilter::seek(UNITID_DIM,
                            cmatch, (*iter)->deep_trans_type, (*iter)->unit_id)) == NULL) {
                if ((deeproiqfilter_value_ptr = DeepRoiqFilter::seek(PLANID_DIM,
                                cmatch, (*iter)->deep_trans_type, (*iter)->plan_id)) == NULL) {
                    if ((deeproiqfilter_value_ptr = DeepRoiqFilter::seek(USERID_DIM,
                                    cmatch, (*iter)->deep_trans_type, (*iter)->user_id)) == NULL) {
                        ++iter;
                        continue;
                    }
                }
            }
        }

        if (g_switches_on(bes_deeproiq_thr_append_log)) {
            (*iter)->bes_deeproiq_thr = deeproiqfilter_value_ptr->deeproiq_thr();
            CDEBUG_LOG("adv[%lu] set deeproiq filter thr[%u] for "
                    "unitid[%lu] cmatch[%u] deep_trans_type[%u]",
                    (*iter)->idea_id, deeproiqfilter_value_ptr->deeproiq_thr(),
                    (*iter)->unit_id, cmatch, (*iter)->deep_trans_type);
        }
        
        if (g_switches_on(bes_user_flow_miningtype_deep_thr)) {
            uint64_t seek_unit = (*iter)->unit_id;
            uint64_t seek_user = (*iter)->user_id;
            uint32_t seek_deeptype = (*iter)->deep_trans_type;
            // app_sid, tu
            uint32_t seek_miningtype = (*iter)->mining_type;
            if (g_switches_on(enable_one_click_inherit_only_q)) {
                const advt_data_t* t_adv = (*iter)->bound_adv_being_inherited ? (*iter)->bound_adv_being_inherited : (*iter);
                seek_unit = t_adv->unit_id;
                seek_user = t_adv->user_id;
                seek_deeptype = t_adv->deep_trans_type;
                seek_miningtype = t_adv->mining_type;
            }
            
            // id_tag, ad_id, deep_trans_type, flow, miningtype
            std::tuple<uint32_t, uint64_t, uint32_t, const char*, uint32_t> keys[] = {
                {UNITID_DIM, seek_unit, seek_deeptype, tu, seek_miningtype},
                {UNITID_DIM, seek_unit, seek_deeptype, app_sid, seek_miningtype},
                {UNITID_DIM, seek_unit, seek_deeptype, "*", seek_miningtype},
                {UNITID_DIM, seek_unit, seek_deeptype, tu, 0},
                {UNITID_DIM, seek_unit, seek_deeptype, app_sid, 0},
                {USERID_DIM, seek_user, seek_deeptype, tu, seek_miningtype},
                {USERID_DIM, seek_user, seek_deeptype, app_sid, seek_miningtype},
                {USERID_DIM, seek_user, seek_deeptype, "*", seek_miningtype},
                {USERID_DIM, seek_user, seek_deeptype, tu, 0},
                {USERID_DIM, seek_user, seek_deeptype, app_sid, 0},
            };
            
            uint32_t dict_deep_thr = 0;
            if (BesDeepRoiqMiningFilterDict::seek_any(keys, [&](const auto* item) {
                    dict_deep_thr = item->deeproiq_thr();
                    return true;                    
                        })
               ) {
                if (g_switches_on(bes_deeproiq_thr_append_log_fix)) {
                    (*iter)->bes_deeproiq_thr = dict_deep_thr;
                }
                if ((*iter)->deeproiq < dict_deep_thr) {
                    CDEBUG_LOG("hit flow_miningtype deepthr dict, user[%lu] unit[%lu] "
                            "deep_trans_type[%u] appsid[%s] tu[%s] miningtype[%u], "
                            "deeproiq[%u] no pass thr[%u] and filter.", seek_user, seek_unit,
                            seek_deeptype, app_sid, tu, seek_miningtype,
                            (*iter)->deeproiq, dict_deep_thr);
                    DEBUG_RECORD_DELETED_ADV(*iter, "deeproiq thrd filter");
                    RECORD_ADV_MONITOR(q_ctx, *iter, DEEPRIOQ_FLT_NUM, -1);

                    EXPAND_ASN_DELETE(iter, advlist, DEEPRIOQ_FLT_NUM);
                    continue;
                }
                
                CDEBUG_LOG("hit flow_miningtype deepthr dict, user[%lu] unit[%lu] "
                        "deep_trans_type[%u] appsid[%s] tu[%s] miningtype[%u], "
                        "deeproiq[%u] pass thr[%u].", seek_user, seek_unit,
                        seek_deeptype, app_sid, tu, seek_miningtype,
                        (*iter)->deeproiq, dict_deep_thr);
                ++iter;
                continue;
            }
            
        } else if (g_switches_on(bes_user_tu_deep_thr)) {
            const feed::feedas::new_dict::z::DeepRoiqTuFilterDict::V* deeproiq_tu_thr_ptr = NULL;
            bool hit_flag = false;
            if (g_switches_on(enable_one_click_inherit_only_q)) {
                const advt_data_t* t_adv = (*iter)->bound_adv_being_inherited ? (*iter)->bound_adv_being_inherited : (*iter);
                if ((deeproiq_tu_thr_ptr = DeepRoiqTuFilterDict::seek(UNITID_DIM, cmatch,
                                t_adv->deep_trans_type, t_adv->unit_id, tu)) != NULL) {
                    hit_flag = true;
                } else if ((deeproiq_tu_thr_ptr = DeepRoiqTuFilterDict::seek(PLANID_DIM, cmatch,
                                t_adv->deep_trans_type, t_adv->plan_id, tu)) != NULL) {
                    hit_flag = true;
                } else if ((deeproiq_tu_thr_ptr = DeepRoiqTuFilterDict::seek(USERID_DIM, cmatch,
                                t_adv->deep_trans_type, t_adv->user_id, tu)) != NULL) {
                    hit_flag = true;
                }
                CDEBUG_LOG("one_click_inherit_only_q DeepRoiqTuFilterDict unit_id[%lu]", t_adv->unit_id); 
            } else {
                if ((deeproiq_tu_thr_ptr = DeepRoiqTuFilterDict::seek(UNITID_DIM, cmatch,
                                (*iter)->deep_trans_type, (*iter)->unit_id, tu)) != NULL) {
                    hit_flag = true;
                } else if ((deeproiq_tu_thr_ptr = DeepRoiqTuFilterDict::seek(PLANID_DIM, cmatch,
                                (*iter)->deep_trans_type, (*iter)->plan_id, tu)) != NULL) {
                    hit_flag = true;
                } else if ((deeproiq_tu_thr_ptr = DeepRoiqTuFilterDict::seek(USERID_DIM, cmatch,
                                (*iter)->deep_trans_type, (*iter)->user_id, tu)) != NULL) {
                    hit_flag = true;
                }
            }


            if (hit_flag && deeproiq_tu_thr_ptr != NULL) {
                (*iter)->bes_deeproiq_thr = deeproiq_tu_thr_ptr->deeproiq_thr();

                if (!g_switches_on(use_deeproiq_for_filter) && g_switches_on(enable_bes_deep_roiq_calibrate) 
                        && (*iter)->ori_deeproiq < (*iter)->bes_deeproiq_thr) {
                    CDEBUG_LOG("deeproiq filter adv[%lu] for tu deeproiq thr[%u] "
                            "ori_deeproiq[%u] unitid[%lu] cmatch[%u] deep_trans_type[%u] tu[%s]",
                            (*iter)->idea_id, (*iter)->bes_deeproiq_thr, (*iter)->ori_deeproiq,
                            (*iter)->unit_id, cmatch, (*iter)->deep_trans_type, tu);
                    DEBUG_RECORD_DELETED_ADV(*iter, "deeproiq thrd filter");
                    RECORD_ADV_MONITOR(q_ctx, *iter, DEEPRIOQ_FLT_NUM, -1);
                    iter = advlist->delete_adv(iter, DEEPRIOQ_FLT_NUM);
                    continue;
                } else if ((*iter)->deeproiq < (*iter)->bes_deeproiq_thr) {
                    CDEBUG_LOG("deeproiq filter adv[%lu] for tu deeproiq thr[%u] "
                            "deeproiq[%u] unitid[%lu] cmatch[%u] deep_trans_type[%u] tu[%s]",
                            (*iter)->idea_id, (*iter)->bes_deeproiq_thr, (*iter)->deeproiq,
                            (*iter)->unit_id, cmatch, (*iter)->deep_trans_type, tu);
                    DEBUG_RECORD_DELETED_ADV(*iter, "deeproiq thrd filter");
                    RECORD_ADV_MONITOR(q_ctx, *iter, DEEPRIOQ_FLT_NUM, -1);
                    iter = advlist->delete_adv(iter, DEEPRIOQ_FLT_NUM);
                    continue;
                }

                CDEBUG_LOG("adv[%lu] hit tu deeproiq thr[%u] but ori_deeproiq[%u] "
                        "deeproiq[%u] pass filter for unitid[%lu] cmatch[%u] deep_trans_type[%u] tu[%s]",
                        (*iter)->idea_id, (*iter)->bes_deeproiq_thr, (*iter)->ori_deeproiq,
                        (*iter)->deeproiq, (*iter)->unit_id, cmatch, (*iter)->deep_trans_type, tu);
                ++iter;  
                continue;
            }
        }

        if (!g_switches_on(use_deeproiq_for_filter) && g_switches_on(enable_bes_deep_roiq_calibrate) 
                && (*iter)->ori_deeproiq < deeproiqfilter_value_ptr->deeproiq_thr()) {
            DEBUG_RECORD_DELETED_ADV(*iter, "deeproiq thrd filter");
            RECORD_ADV_MONITOR(q_ctx, *iter, DEEPRIOQ_FLT_NUM, -1);
            iter = advlist->delete_adv(iter, DEEPRIOQ_FLT_NUM);
            continue;
        } else if ((*iter)->deeproiq < deeproiqfilter_value_ptr->deeproiq_thr()) {
            CDEBUG_LOG("deeproiq filter adv[%lu] for deeproiq thr[%u] "
                    "deeproiq[%u] unitid[%lu] cmatch[%u] deep_trans_type[%u]",
                    (*iter)->idea_id, deeproiqfilter_value_ptr->deeproiq_thr(), (*iter)->deeproiq,
                    (*iter)->unit_id, cmatch, (*iter)->deep_trans_type);
            DEBUG_RECORD_DELETED_ADV(*iter, "deeproiq thrd filter");
            RECORD_ADV_MONITOR(q_ctx, *iter, DEEPRIOQ_FLT_NUM, -1);
            
            EXPAND_ASN_DELETE(iter, advlist, DEEPRIOQ_FLT_NUM);
            continue;
        }

        ++iter;  
    }
    return 0;
}

int zero_deeproiq_filter(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level){
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    uint32_t cmatch = aspreq_data.cmatch[0];
    
    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        if (!((*iter)->bid_type == OCPC_BID_TYPE &&
                    (*iter)->ocpc_level == OCPC_SECOND_LEVEL &&
                    (*iter)->is_ocpc_deep == true)) {
            ++iter;
            continue;
        }

        bool filter_flag = true;

        if (BesZeroDeepQFilerSkipDict::seek(USERID_DIM, (*iter)->user_id) != NULL
                || BesZeroDeepQFilerSkipDict::seek(PLANID_DIM, (*iter)->plan_id) != NULL
                || BesZeroDeepQFilerSkipDict::seek(UNITID_DIM, (*iter)->unit_id) != NULL) {
            filter_flag = false;
        }

        if (filter_flag && (*iter)->deeproiq < EPS) {
            CDEBUG_LOG("deeproiq filter adv[%lu] as the deepq[%u] is zero "
                    "for unitid[%lu] cmatch[%u] remain_deep_trans_type[%u]",
                    (*iter)->idea_id, (*iter)->deeproiq,
                    (*iter)->unit_id, cmatch, (*iter)->remain_deep_trans_type);
            DEBUG_RECORD_DELETED_ADV(*iter, "zero deepq filter");
            RECORD_ADV_MONITOR(q_ctx, *iter, BES_ZERODEEPQ_FLT_NUM, -1);

            EXPAND_ASN_DELETE(iter, advlist, BES_ZERODEEPQ_FLT_NUM);
            continue;
        }
        
        ++iter;
    }
    
    return 0;
}

int bes_vvq_filter(
    QueryContext *q_ctx,
    uint64_t gid,
    const PluginParams *params,
    adv_list_t *advlist,
    void *extra_params, int run_level) {
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    ThreadData &td = TD(q_ctx);
    aspreq_data_t &aspreq_data = td.aspreq_data;
    uint32_t cmatch = aspreq_data.cmatch[0];

    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        if ((*iter)->bes_vvq <= 0) {
            CDEBUG_LOG("user[%lu] unit[%lu] vvq[%u] is zero, continue",
                    (*iter)->user_id, (*iter)->unit_id, (*iter)->bes_vvq);
            ++iter;
            continue;
        }
        
        if (g_switches_on(bes_enable_vvq_func_roiq) && (*iter)->roiq < (*iter)->bes_vvq_roiq_thr) {
            CDEBUG_LOG("adv[%lu] roiq[%u] vvq_roiq_thr[%u] not func vvq filter strategy",
                    (*iter)->idea_id, (*iter)->roiq, (*iter)->bes_vvq_roiq_thr);
            ++iter;
            continue;
        }
        
        if (g_switches_on(bes_enable_vvq_func) && (*iter)->get_bes_vvq_strategy_info) {
            if ((*iter)->bes_vvq < (*iter)->bes_vvq_thr1) {
                CDEBUG_LOG("bes_vvq filter adv[%lu] as the vvq[%u] less than low_thr1[%u]",
                        (*iter)->idea_id, (*iter)->bes_vvq, (*iter)->bes_vvq_thr1);
                DEBUG_RECORD_DELETED_ADV(*iter, "bes vvq filter");
                RECORD_ADV_MONITOR(q_ctx, *iter, BES_VVQ_FLT_NUM, -1);
                iter = advlist->delete_adv(iter, BES_VVQ_FLT_NUM);
                continue;
            }
        }
        
        ++iter;
    }

    return 0;
}

int bes_antiq_filter(
    QueryContext *q_ctx,
    uint64_t gid,
    const PluginParams *params,
    adv_list_t *advlist,
    void *extra_params, int run_level) {
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    ThreadData &td = TD(q_ctx);
    aspreq_data_t &aspreq_data = td.aspreq_data;
    uint32_t cmatch = aspreq_data.cmatch[0];

    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        if ((*iter)->bes_antiq <= 0) {
            CDEBUG_LOG("user[%lu] unit[%lu] antiq[%u] is zero, continue",
                    (*iter)->user_id, (*iter)->unit_id, (*iter)->bes_antiq);
            ++iter;
            continue;
        }
        
        if (g_switches_on(bes_enable_antiq_func) && (*iter)->get_bes_antiq_strategy_info) {
            if ((*iter)->bes_antiq > (*iter)->bes_antiq_thr2) {
                CDEBUG_LOG("bes_antiq filter adv[%lu] as the antiq[%u] more than high_thr2[%u]",
                        (*iter)->idea_id, (*iter)->bes_antiq, (*iter)->bes_antiq_thr2);
                DEBUG_RECORD_DELETED_ADV(*iter, "bes antiq filter");
                RECORD_ADV_MONITOR(q_ctx, *iter, BES_ANTIQ_FLT_NUM, -1);
                iter = advlist->delete_adv(iter, BES_ANTIQ_FLT_NUM);
                continue;
            }
        }

        ++iter;
    }

    return 0;
}

char REMAIN_DEEPROIQ_FILTER_DICT[] = "remain_deeproiq_filter_dict";
int remain_deeproiq_filter(
    QueryContext *q_ctx,
    uint64_t gid,
    const PluginParams *params,
    adv_list_t *advlist,
    void *extra_params, int run_level) {
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    ThreadData &td = TD(q_ctx);
    aspreq_data_t &aspreq_data = td.aspreq_data;
    uint32_t cmatch = aspreq_data.cmatch[0];

    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        if ((*iter)->remain_deep_trans_type <= 0) {
            ++iter;
            continue;
        }

        const feed::feedas::new_dict::z::RemainDeepRoiqFilter::V *deeproiqfilter_value_ptr = NULL;
        bool hit_flag = false;
        if ((deeproiqfilter_value_ptr = RemainDeepRoiqFilter::seek(UNITID_DIM,
                    cmatch, (*iter)->remain_deep_trans_type, (*iter)->unit_id)) != NULL) {
            hit_flag = true;
        }
        else if ((deeproiqfilter_value_ptr = RemainDeepRoiqFilter::seek(PLANID_DIM,
                    cmatch, (*iter)->remain_deep_trans_type, (*iter)->plan_id)) != NULL) {
            hit_flag = true;
        }
        else if ((deeproiqfilter_value_ptr = RemainDeepRoiqFilter::seek(USERID_DIM,
                    cmatch, (*iter)->remain_deep_trans_type, (*iter)->user_id)) != NULL) {
            hit_flag = true;
        }

        if (hit_flag && ((*iter)->remain_deeproiq < deeproiqfilter_value_ptr->deeproiq_thr())) {
            CDEBUG_LOG("remain deeproiq filter adv[%lu] for remain_deeproiq thr[%u] "
                       "remainq[%u] unitid[%lu] cmatch[%u] remain_deep_trans_type[%u]",
                       (*iter)->idea_id, deeproiqfilter_value_ptr->deeproiq_thr(), (*iter)->remain_deeproiq,
                       (*iter)->unit_id, cmatch, (*iter)->remain_deep_trans_type);
            DEBUG_RECORD_DELETED_ADV(*iter, "remain deeproiq thrd filter");
            RECORD_ADV_MONITOR(q_ctx, *iter, BES_REMAINQ_FLT_NUM, -1);
            iter = advlist->delete_adv(iter, BES_REMAINQ_FLT_NUM);
            continue;
        }

        ++iter;
    }

    return 0;
}

char UNIT_CTRQ_FILTER_DICT[] = "unit_ctrq_filter_dict";
int unit_ctr_filter(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level){
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    ThreadData& td = TD(q_ctx);
    uint32_t src_id = 0;
    //使用run_level来获取srcid,插件能在gid和多广告位队列两种级别自适应
    src_id = get_src_by_run_level(q_ctx, gid, run_level);

    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        CDEBUG_LOG("unit level, adv[%lu]  ctrq[%u] unitid[%lu] match_type[%u] src_id[%u]",
            (*iter)->idea_id, (*iter)->ctrq, (*iter)->unit_id, (*iter)->match_type, src_id);
        const feed::feedas::new_dict::z::UnitLevelCtrFilter::V* ctrfilter_value_ptr = NULL;
        if ((ctrfilter_value_ptr = UnitLevelCtrFilter::seek((*iter)->unit_id, src_id, (*iter)->match_type)) != NULL){
            if ((*iter)->ctrq < ctrfilter_value_ptr->ctr_thr()) {
                CDEBUG_LOG("unit level ctrq filter adv[%lu] for ctrq thr[%u] ctrq[%u] unitid[%lu] match_type[%u] src_id[%u]",
                        (*iter)->idea_id,  ctrfilter_value_ptr->ctr_thr(), (*iter)->ctrq,
                        (*iter)->unit_id, (*iter)->match_type, src_id);
                DEBUG_RECORD_DELETED_ADV(*iter, "ctrq thrd filter");
                RECORD_ADV_MONITOR(q_ctx, *iter, UNIT_CTRQ_FLT_NUM, -1);
                iter = advlist->delete_adv(iter, UNIT_CTRQ_FLT_NUM);
                continue;
            }
        } 
        ++iter;
    }  
    return 0;
}

char BES_CVR_THR_DICT[] = "bes_cvr_thr_dict";
int cvr_filter(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    
    CHECK_STAT((q_ctx != NULL && params != NULL && advlist != NULL),
        -1, "q_ctx or params or advlist is null");

    uint32_t cvr_thr = 0;
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    CHECK_STAT(aspreq_data.src_num >= 1, -1, "src_num is invalid");
    uint32_t cmatch = aspreq_data.cmatch[0];
    const char* app_sid = aspreq_data.chargelog[0].app_sid;
    const char* tu = aspreq_data.chargelog[0].tu;
    const feed::feedas::new_dict::z::BesCvrThrDict::V* bes_cvr_thr_res_ptr = NULL;

    CDEBUG_LOG("cvr_thr before read dict cmatch=[%u], app_sid=[%s], tu=[%s]", cmatch, app_sid, tu);
    
    if ((bes_cvr_thr_res_ptr = BesCvrThrDict::seek(
        cmatch, app_sid, tu)) != NULL) {
        cvr_thr = bes_cvr_thr_res_ptr->cvr_thr();
        CDEBUG_LOG("cvr_thr seek cmatch, app_sid, tu, cvr_thr[%u]", cvr_thr);
    } else if ((bes_cvr_thr_res_ptr = BesCvrThrDict::seek(
        cmatch, "0", tu)) != NULL) {
        cvr_thr = bes_cvr_thr_res_ptr->cvr_thr();
        CDEBUG_LOG("cvr_thr seek cmatch, tu, cvr_thr[%u]", cvr_thr);
    } else if ((bes_cvr_thr_res_ptr = BesCvrThrDict::seek(
        cmatch, app_sid, "0")) != NULL) {
        cvr_thr = bes_cvr_thr_res_ptr->cvr_thr();
        CDEBUG_LOG("cvr_thr seek cmatch, app_sid, cvr_thr[%u]", cvr_thr);
    } else if ((bes_cvr_thr_res_ptr = BesCvrThrDict::seek(
        cmatch, "0", "0")) != NULL) {
        cvr_thr = bes_cvr_thr_res_ptr->cvr_thr();
        CDEBUG_LOG("cvr_thr seek cmatch, cvr_thr[%u]", cvr_thr);
    } else {
        cvr_thr = params->cvr_thr();
        CDEBUG_LOG("seek cvr_thr[%u] by default", cvr_thr);
    }

    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        advt_data_t* adv = *iter;
        int src_id = aspreq_data.src_id[0];
        uint32_t cvr_roiq = adv->roiq;
        CDEBUG_LOG("cvr filter, cvr_thr[%u], cmatch[%u] app_sid[%s] tu[%s] srcid[%d] roiq[%u]",
            cvr_thr, cmatch, app_sid, tu, src_id, cvr_roiq);
        CDEBUG_LOG("idea=[%u], src=[%u], roiq=[%u], cvr_thr[%u]", adv->idea_id, src_id, cvr_roiq, cvr_thr);
        // cvr filter
        if (cvr_roiq < cvr_thr) {
            CDEBUG_LOG("filter adv[%lu] for src_id[%u] roiq[%u] < cvr_thr[%u]",
                adv->idea_id, src_id, cvr_roiq, cvr_thr);
            DEBUG_RECORD_DELETED_ADV(adv, "cvr_filter");
            RECORD_ADV_MONITOR(q_ctx, adv, CVR_FLT_NUM, -1);
            iter = advlist->delete_adv(iter, CVR_FLT_NUM);
                continue;
        }
        iter++;
    }
    return 0;
}

char BES_DEVICE_FILTER_DICT[] = "bes_device_filter_dict";
/*DeviceType {
    UNKNOWN_DEVICE = 0;
    PC = 1;
    HIGNEND_PHONE = 2;
    TABLET = 3;
    SMART_TV = 4;
    OUTDOOR_SCREEN = 5;
}*/
int bes_device_filter(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    
    CHECK_STAT((q_ctx != NULL && params != NULL && advlist != NULL),
        -1, "q_ctx or params or advlist is null");
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    CHECK_STAT(aspreq_data.src_num >= 1, -1, "src_num is invalid");

    uint32_t bes_device_type = aspreq_data.bes_device_type; //user's device
    CDEBUG_LOG("bes_device_filter current device is [%d]", bes_device_type);
    
    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        advt_data_t* adv = *iter;
        uint64_t user_id = adv->user_id;
        uint32_t is_valid = 0;
        const feed::feedas::new_dict::z::BesDeviceFilterDict::V* bes_device_filter_dict_res_ptr = NULL;
        if ((bes_device_filter_dict_res_ptr = BesDeviceFilterDict::seek(
            user_id, bes_device_type)) != NULL) {
            is_valid = bes_device_filter_dict_res_ptr->is_valid();
            CDEBUG_LOG("bes_device_filter seek user_id[%u], device_type[%d], is_valid[%d]", 
                user_id, bes_device_type, is_valid);
        }
        CDEBUG_LOG("bes_device_filter, user_id[%u], device_type[%d], is_valid[%d]",
            user_id, bes_device_type, is_valid);
        //filter is not valid
        if (1 == is_valid) {
            CDEBUG_LOG("bes_device_filter in filter user_id[%u], device_type[%d], is_valid[%d]", 
                user_id, bes_device_type, is_valid);
            DEBUG_RECORD_DELETED_ADV(adv, "device_filter");
            RECORD_ADV_MONITOR(q_ctx, adv, DEVICE_FLT_NUM, -1);
            iter = advlist->delete_adv(iter, DEVICE_FLT_NUM);
                continue;
        }
        iter++;
    }
    return 0;
}
void sort_and_dedup(QueryContext* q_ctx, adv_list_t* advlist, int idea_num = 0){
    if (advlist == NULL || q_ctx == NULL){
        return;
    }
    advlist->sort(cpm_compare);
    std::set<uint64_t> unit_dedup_set;
    
    std::map<uint64_t, uint32_t> idea_cnt;
    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        advt_data_t* adv = *iter;
        if (!adv){
            ++iter;
            continue;
        }
        if (g_switches_on(simns_prog_not_dedup) && adv->is_prog_adv) {
            CDEBUG_LOG("idea_limit_per_unit:%d", idea_num);
            if (idea_cnt.find(adv->unit_id) == idea_cnt.end()) {
                CDEBUG_LOG("init map unit_id[%lu], adv[%lu]", adv->unit_id, adv->idea_id);
                idea_cnt[adv->unit_id] = 0;
            }
            if (idea_cnt[adv->unit_id] < idea_num) {
                ++idea_cnt[adv->unit_id];
                CDEBUG_LOG("map counter unit_id[%lu], adv[%lu], unitcount[%d]", 
                    adv->unit_id, adv->idea_id, idea_cnt[adv->unit_id]);
            } else {
                CDEBUG_LOG("new filter adv[%lu] for unit_id[%lu] dedup",
                        adv->idea_id, adv->unit_id);
                RECORD_ADV_MONITOR(q_ctx, adv, SIMNS_PROG_UNIT_FLT_NUM, -1);
                iter = advlist->delete_adv(iter, SIMNS_PROG_UNIT_FLT_NUM);
                continue;
            }
        } else {
            if (unit_dedup_set.find(adv->unit_id) != unit_dedup_set.end()) {
                CDEBUG_LOG("new filter adv[%lu] for unit_id[%lu] dedup",
                        adv->idea_id, adv->unit_id);
                DEBUG_RECORD_DELETED_ADV(adv, "unit_id dedup");
                RECORD_ADV_MONITOR(q_ctx, adv, UNIT_DEDUP_NUM, -1);
                iter = advlist->delete_adv(iter, UNIT_DEDUP_NUM);
                continue;
            }
            unit_dedup_set.insert(adv->unit_id);
        }
        ++iter;
    }

}

int nl_cvr_ratio_filter(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    
    CHECK_STAT((q_ctx != NULL && params != NULL && advlist != NULL),
        -1, "q_ctx or params or advlist is null");
 
    int ocpc_adv_sum = 0;
    int ocpm_adv_sum = 0;
    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        advt_data_t* adv = *iter;
        if (!adv) {
            ++iter;
            continue;
        }
        if (adv->ocpm_level == FROM_OCPC_SECOND_LEVEL || adv->pay_type == OCPM_PAY_TYPE) {
            ++ocpm_adv_sum;
        } else if (adv->ocpc_level == OCPC_SECOND_LEVEL && adv->bid_type == OCPC_BID_TYPE){
            ++ocpc_adv_sum;
        }
        ++iter;
    }
    int ocpc_adv_filter_num = ocpc_adv_sum * params->ocpc_filter_ratio();
    int ocpm_adv_filter_num = ocpm_adv_sum * params->ocpm_filter_ratio();
    if (ocpc_adv_filter_num == 0 && ocpm_adv_filter_num == 0) {
        return 0;
    }
    CDEBUG_LOG("ocpc_adv_sum=[%d], ocpc_adv_filter_num=[%d], ocpm_adv_sum=[%d], ocpm_adv_filter_num=[%d]",
        ocpc_adv_sum, ocpc_adv_filter_num, ocpm_adv_sum, ocpm_adv_filter_num);
    int cur_ocpc_adv_filter_num = 0;
    int cur_ocpm_adv_filter_num = 0;
    advlist->sort(cvr_compare);
    bool is_filter = false;
    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        advt_data_t* adv = *iter;
        if (!((adv->ocpc_level == OCPC_SECOND_LEVEL && adv->bid_type == OCPC_BID_TYPE) || 
            (adv->pay_type == OCPM_PAY_TYPE || adv->ocpm_level == FROM_OCPC_SECOND_LEVEL))) {
            ++iter;
            continue;
        }
        is_filter = false;
        if (adv->ocpm_level == FROM_OCPC_SECOND_LEVEL || adv->pay_type == OCPM_PAY_TYPE) {
            if (cur_ocpm_adv_filter_num < ocpm_adv_filter_num) {
                is_filter = true;
                ++cur_ocpm_adv_filter_num;
            }
        }else {
            if (cur_ocpc_adv_filter_num < ocpc_adv_filter_num) {
                is_filter = true;
                ++cur_ocpc_adv_filter_num;
            }
        }
        if (is_filter) {
            CDEBUG_LOG("cvr ratio filter adv[%lu] for roiq[%u]",
                adv->idea_id, adv->roiq);
            DEBUG_RECORD_DELETED_ADV(adv, "cvr_filter");
            RECORD_ADV_MONITOR(q_ctx, adv, CVR_FLT_NUM, -1);
            iter = advlist->delete_adv(iter, CVR_FLT_NUM);
            continue;
        }
        iter++;
    }
    return 0;
}

int nl_cvr_filter(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    
    CHECK_STAT((q_ctx != NULL && params != NULL && advlist != NULL),
        -1, "q_ctx or params or advlist is null");
 
    //ThreadData& td = TD(q_ctx);
    //aspreq_data_t& aspreq_data = td.aspreq_data;
    uint32_t max_cvr_filter_num = params->nl_max_cvr_filter_ratio() * advlist->size();
    if (max_cvr_filter_num == 0) {
        return 0;
    }

    uint32_t default_cvr_thr = params->cvr_thr();
    uint32_t ocpc_cvr_thr = params->nl_ocpc_cvr_thr();
    int cvr_filter_num = 0;
    advlist->sort(cvr_compare);
    CDEBUG_LOG("nl_max_cvr_filter_ratio=[%f], cvr_thr=[%u], ocpc_cvr_thr[%u], adv_size=[%u]", 
            params->nl_max_cvr_filter_ratio(), default_cvr_thr, ocpc_cvr_thr, advlist->size());
    if (g_switches_on(nl_open_log)) {
        for (iterator iter = advlist->begin(); iter != advlist->end();) {
            advt_data_t* adv = *iter;
            if (!adv) {
                ++iter;
                continue;
            }
            if (!((adv->ocpc_level == OCPC_SECOND_LEVEL && adv->bid_type == OCPC_BID_TYPE) || 
                (adv->pay_type == OCPM_PAY_TYPE || adv->ocpm_level == FROM_OCPC_SECOND_LEVEL))) {
                ++iter;
                continue;
            }
            if (adv->ocpm_level == FROM_OCPC_SECOND_LEVEL || adv->pay_type == OCPM_PAY_TYPE) {
                CWARNING_LOG("ocpm idea=[%u], roiq=[%u]", adv->idea_id, adv->roiq);
            } else {
                CWARNING_LOG("ocpc idea=[%u], roiq=[%u]", adv->idea_id, adv->roiq);
            }
            ++iter;
        }
    }
    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        advt_data_t* adv = *iter;
        if (!adv) {
            ++iter;
            continue;
        }
        if (!((adv->ocpc_level == OCPC_SECOND_LEVEL && adv->bid_type == OCPC_BID_TYPE) || 
            (adv->pay_type == OCPM_PAY_TYPE || adv->ocpm_level == FROM_OCPC_SECOND_LEVEL))) {
            ++iter;
            continue;
        }
        uint32_t cvr_thr = ocpc_cvr_thr;
        if (adv->ocpm_level == FROM_OCPC_SECOND_LEVEL || adv->pay_type == OCPM_PAY_TYPE) {
            cvr_thr = default_cvr_thr; 
        }
        //int src_id = aspreq_data.src_id[0];
        uint32_t cvr_roiq = adv->roiq;
        CDEBUG_LOG("idea=[%u], roiq=[%u], cvr_thr[%u]", adv->idea_id, cvr_roiq, cvr_thr);
        // cvr filter
        if (cvr_roiq < cvr_thr) {
            CDEBUG_LOG("filter adv[%lu] for roiq[%u] < cvr_thr[%u]",
                adv->idea_id, cvr_roiq, cvr_thr);
            DEBUG_RECORD_DELETED_ADV(adv, "cvr_filter");
            RECORD_ADV_MONITOR(q_ctx, adv, CVR_FLT_NUM, -1);
            iter = advlist->delete_adv(iter, CVR_FLT_NUM);
            ++cvr_filter_num;
            if (cvr_filter_num >= max_cvr_filter_num) {
                break;
            }
            continue;
        }
        iter++;
    }
    return 0;
}
int read_redis_cache_advs(QueryContext* q_ctx, NewCacheRedisClient* p_new_redis_client, 
        std::vector<NlRedisInfo>& nl_redis_infos, NlRedisInfo& all_old_redis_infos) {
    if (!p_new_redis_client || !q_ctx) {
        return -1;
    }
    ThreadData& td = TD(q_ctx);
    if (!g_switches_on(zlib_compress)) {
        baidu::rpc::RedisResponse redis_response;
        std::vector<bsl::string> redis_keys;
        bsl::string redis_key;
        redis_key.appendf("nl_0_%s", td.aspreq_data.mob_cuid);
        redis_keys.emplace_back(redis_key);
        redis_key.clear();
        redis_key.appendf("nl_1_%s", td.aspreq_data.mob_cuid);
        redis_keys.emplace_back(redis_key);
        redis_key.clear();
        redis_key.appendf("nl_2_%s", td.aspreq_data.mob_cuid);
        redis_keys.emplace_back(redis_key);
        redis_key.clear();
        redis_key.appendf("nl_3_%s", td.aspreq_data.mob_cuid);
        redis_keys.emplace_back(redis_key);
        if (p_new_redis_client->mget(redis_keys, redis_response)) {
            int size = redis_response.reply_size();
            for (int i = 0; i < size && i < INSTANCE_GROUP_NUM; ++i) {
                const baidu::rpc::RedisReply& value_item = redis_response.reply(i);
                if (value_item.is_string()){
                    std::string redis_value = value_item.data().as_string();
                    NlRedisInfo& nl_redis_info = nl_redis_infos[i];
                    if (!nl_redis_info.ParseFromString(redis_value)) {
                        CWARNING_LOG("nl_redis_info parse failed");
                    }
                    CDEBUG_LOG("nl_redis_info:%s", nl_redis_info.DebugString().c_str());
                }
            } 
        }
    } else {
        bsl::string redis_key;
        baidu::rpc::RedisResponse redis_response;
        //For historical reasons,545 redis key remain unchanged
        redis_key.appendf("nla_%s", td.aspreq_data.mob_cuid);
        if (p_new_redis_client->get(redis_key, redis_response)) {
            int size = redis_response.reply_size();
            if (size > 0) {
                const baidu::rpc::RedisReply& value_item = redis_response.reply(0);
                if (value_item.is_string()){
                    std::string redis_value = value_item.data().as_string();
                    base::IOBuf zlib_res_buf;
                    zlib_res_buf.append(redis_value);
                    base::IOBuf uncompressed_user_data;
                    if (!baidu::rpc::policy::ZlibDecompress(zlib_res_buf, &uncompressed_user_data)) {
                        CWARNING_LOG("Fail to decompress with ZLIB");
                        return -1;
                    }
                    std::string un_zlib_str = uncompressed_user_data.to_string();
                    if (!all_old_redis_infos.ParseFromString(un_zlib_str)) {
                        CWARNING_LOG("nl_redis_info parse failed");
                        return -1;
                    }

                    for (int i = 0; i < all_old_redis_infos.redis_item_size(); ++i) {
                        const NlRedisItem& redis_item = all_old_redis_infos.redis_item(i);
                        if (redis_item.has_shard_index()) {
                            int group_idx = redis_item.shard_index() % 4;
                            NlRedisItem* add_redis_item = nl_redis_infos[group_idx].add_redis_item();
                            if (add_redis_item != NULL) {
                                add_redis_item->CopyFrom(redis_item);
                            }
                        }
                    }
                    CDEBUG_LOG("all_old_redis_infos:%s", all_old_redis_infos.DebugString().c_str());
                }
            } 
        }
    }
    return 0;
}
 
void set_adv_info(NlRedisItem* redis_item, advt_data_t* adv) {
    if (redis_item == NULL || adv == NULL) {
        return;
    }
    time_t now = time(0);
    uint32_t cur_time = now / HOUR;
    redis_item->set_winfoid(adv->winfo_id);
    redis_item->set_ideaid(adv->idea_id);
    redis_item->set_match_type(adv->match_type);
    uint32 q_value = 0;
    if (adv->bid_type == OCPC_BID_TYPE && adv->ocpc_level == OCPC_SECOND_LEVEL) {
        redis_item->set_bid_type(true);
        if (adv->ocpc_bid != 0){
            q_value = adv->pricesort_score / adv->ocpc_bid;
        }
    } else {
        redis_item->set_bid_type(false);
        if (adv->ori_bid != 0){
            q_value = adv->pricesort_score / adv->ori_bid;
        }
    }
    redis_item->set_q_value(q_value);
    if (g_switches_on(add_redis_merge)) {
        redis_item->set_adv_time(cur_time);
    }
    if (g_switches_on(nl_redis_add_planid)) {
        redis_item->set_planid(adv->plan_id);
    }
    redis_item->set_shard_index(adv->plan_id % 4);
    return;
}

int nl_cache_redis(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((q_ctx != NULL && params != NULL && advlist != NULL),
        -1, "q_ctx or params or advlist is null");
    ThreadData& td = TD(q_ctx);
    bsl::string& notice_log = td.notice_log_buffer;
    if (td.aspreq_data.mob_cuid[0] == 0){
        CWARNING_LOG("cuid empty");
        return -1;
    }
    uint32_t nl_cache_truncate_num = params->nl_cache_truncate_num();
    if (nl_cache_truncate_num == 0){
        CWARNING_LOG("nl_cache_truncate_num=0");
        return -1;
    }
    if (!(FLAGS_enable_redis && g_switches_on(enable_redis))) {
        CDEBUG_LOG("redis is unable");
        return -1;
    }
    if (g_switches_on(simns_prog_not_dedup)) {
        uint32_t idea_limit_per_unit = params->idea_limit_per_unit();
        sort_and_dedup(q_ctx, advlist, idea_limit_per_unit);
    } else {
        sort_and_dedup(q_ctx, advlist);
    }
    std::vector<vector<advt_data_t*>> cache_adv_list;
    uint32_t cache_redis_status = 0; 
    cache_adv_list.resize(INSTANCE_GROUP_NUM);
    double cpm_thr = 0;
    int cache_adv_lenth = 0;
    float nl_avg_cpm = 0;
    float nl_cpm_sum = 0;
    bool is_open_log = false;
    if (g_switches_on(nl_open_log)) {
        srand((unsigned)time(NULL));
        uint32_t random_value = rand() % 100;
        uint32_t nl_log_ctr = params->nl_log_ratio(); 
        if (random_value < nl_log_ctr) {
            is_open_log = true;
        }
    }
    std::set<uint64_t> ideaid_sets;
    NlRedisInfo all_write_redis_infos;
    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
        advt_data_t* adv = *iter;
        if (!adv){
            continue;
        }
        if (g_switches_on(nl_open_log) && is_open_log) {
            CWARNING_LOG("nl_cached_record(%s_%lu_%u_%u_%u_%u_%lu_%u_%lu_%u_%u_%u)",
                td.aspreq_data.mob_cuid, adv->idea_id, adv->orig_ctrq, adv->ctrq,
                adv->orig_roiq, adv->roiq, adv->pricesort_score,
                adv->bid(), adv->pricesort_q, adv->bid_type, adv->pay_type, adv->ocpm_level);
        }
        int index = adv->plan_id % INSTANCE_GROUP_NUM;
        cache_adv_list[index].emplace_back(adv);
        ++cache_adv_lenth;
        if (g_switches_on(add_redis_merge)) {
            ideaid_sets.insert(adv->idea_id);
        }
        cpm_thr = adv->pricesort_score;
        nl_cpm_sum = nl_cpm_sum + cpm_thr;
        if (cache_adv_lenth == nl_cache_truncate_num){
            break;
        }
    }
    if (cache_adv_lenth == 0){
        if (FLAGS_nl_add_monitor) {
            g_nl_no_ad_pv << 1;
        }
        notice_log.appendf(" is_nl_valid_pv=0 "); 
        CWARNING_LOG("cache adv is 0");
        return -1;
    }
    if (g_switches_on(zlib_compress)) {
        all_write_redis_infos.set_cpm_thr(cpm_thr);
    }
    nl_avg_cpm = nl_cpm_sum / cache_adv_lenth;
    
    NewCacheRedisClient* p_new_redis_client = NULL;
    CacheRedisClientManager* cache_redis_client_manager = CacheRedisClientManager::instance();
    if (cache_redis_client_manager == NULL) {
        CWARNING_LOG("cache_redis_client_manager is null");
        return -1;
    }
    p_new_redis_client = cache_redis_client_manager->get_redis_client(NL_REDIS_CLIENT);
    if (!p_new_redis_client) {
        CWARNING_LOG("p_new_redis_client is null");
        return -1;
    }
    uint32 nl_key_ttl = PD()->redis_conf->nl_key_ttl();
    if (FLAGS_use_hour_redis_ttls) {
        time_t now = time(0);
        tm cur_time_t;
        localtime_r(&now, &cur_time_t);
        CDEBUG_LOG("nl hour_redis_ttls_size:%u, hour:%d", PD()->redis_conf->hour_redis_ttls_size(), cur_time_t.tm_hour);
        if (cur_time_t.tm_hour < PD()->redis_conf->hour_redis_ttls_size()) {
            nl_key_ttl = PD()->redis_conf->hour_redis_ttls(cur_time_t.tm_hour);
            CDEBUG_LOG("set nl_key_ttl:%d", nl_key_ttl);
        }
    }
    //read redis current info
    std::vector<NlRedisInfo> nl_redis_infos;
    NlRedisInfo all_old_redis_infos;
    int add_remain_adv_cnt = 0;
    int ideaid_dedup_cnt = 0;
    int remain_adv_num = 0;
    int expired_ttl_adv_num = 0;
    uint32_t adv_ttl = 0;
    if (g_switches_on(add_redis_merge)) {
        std::vector<NlRedisInfo> read_old_redis_infos;
        nl_redis_infos.resize(INSTANCE_GROUP_NUM);
        read_old_redis_infos.resize(INSTANCE_GROUP_NUM);
        remain_adv_num = nl_cache_truncate_num - cache_adv_lenth;
        if (remain_adv_num > 0) { 
            read_redis_cache_advs(q_ctx, p_new_redis_client, read_old_redis_infos, all_old_redis_infos);
            adv_ttl = PD()->redis_conf->adv_ttl();
            time_t now = time(0);
            uint32_t cur_time = now / HOUR;
            int index = 0;
            while (index < nl_cache_truncate_num){
                for (size_t group_index = 0; group_index < INSTANCE_GROUP_NUM; ++group_index) {
                    NlRedisInfo& nl_redis_info = nl_redis_infos[group_index];
                    if (add_remain_adv_cnt < remain_adv_num && 
                            index < read_old_redis_infos[group_index].redis_item_size()) {
                        const NlRedisItem& item = read_old_redis_infos[group_index].redis_item(index);
                        if (item.has_ideaid() && ideaid_sets.find(item.ideaid()) == ideaid_sets.end()) {
                            if (item.has_adv_time()) {
                                if ((cur_time - item.adv_time()) < adv_ttl) {
                                    ++add_remain_adv_cnt;
                                    ideaid_sets.insert(item.ideaid());
                                    if (!g_switches_on(zlib_compress)) {
                                        NlRedisItem* redis_item = nl_redis_info.add_redis_item();
                                        redis_item->CopyFrom(item);
                                    } else {
                                        NlRedisItem* redis_item = all_write_redis_infos.add_redis_item();
                                        redis_item->CopyFrom(item);
                                    }
                                } else {
                                    ++expired_ttl_adv_num;
                                } 
                            } else {
                                ++add_remain_adv_cnt;
                                ideaid_sets.insert(item.ideaid());
                                if (!g_switches_on(zlib_compress)) {
                                    NlRedisItem* redis_item = nl_redis_info.add_redis_item();
                                    redis_item->CopyFrom(item);
                                    redis_item->set_adv_time(cur_time);
                                } else {
                                    NlRedisItem* redis_item = all_write_redis_infos.add_redis_item();
                                    redis_item->CopyFrom(item);
                                    redis_item->set_adv_time(cur_time);
                                }
                            }
                        } else {
                            ++ideaid_dedup_cnt;
                        }
                    }
                }
                if (add_remain_adv_cnt == remain_adv_num) {
                    break;
                }
                ++index;
            }
            CDEBUG_LOG("add_remain_adv_cnt:%d, ideaid_dedup_cnt:%d, cur_time:%u", add_remain_adv_cnt, ideaid_dedup_cnt, cur_time);
        }
    }
    std::vector<bsl::string> redis_keys;
    std::vector<std::string> redis_values;
    int res1 = 0;
    int res2 = 0;
    int res3 = 0;
    int res4 = 0;
    for (size_t group_index = 0; group_index < INSTANCE_GROUP_NUM; ++group_index){
        if (FLAGS_nl_add_monitor) {
            if (group_index == 0) {
                g_nl_p0_res << cache_adv_list[group_index].size();
                res1 = cache_adv_list[group_index].size(); 
            } else if (group_index == 1) {
                g_nl_p1_res << cache_adv_list[group_index].size();
                res2 = cache_adv_list[group_index].size();
            } else if (group_index == 2) {
                g_nl_p2_res << cache_adv_list[group_index].size();
                res3 = cache_adv_list[group_index].size();
            } else if (group_index == 3) {
                g_nl_p3_res << cache_adv_list[group_index].size(); 
                res4 = cache_adv_list[group_index].size();
            }
        }
        if (cache_adv_list[group_index].size() == 0){
            continue;
        }
        bsl::string xbox_cache_infos;
        bsl::string redis_key;
        redis_key.appendf("nl_%zu_%s", group_index, td.aspreq_data.mob_cuid);
        if (g_switches_on(write_xbox_log)) {
            xbox_cache_infos.appendf("\t%s\t", redis_key.c_str());
        }
        if (g_switches_on(add_redis_merge)) {
            NlRedisInfo& nl_redis_info = nl_redis_infos[group_index];
            time_t now = time(0);
            uint32_t cur_time = now / HOUR;
            nl_redis_info.set_cpm_thr(cpm_thr);
            for (size_t adv_index = 0; adv_index < cache_adv_list[group_index].size(); ++adv_index){
                NlRedisItem* redis_item = NULL;
                if (g_switches_on(zlib_compress)) {
                    redis_item = all_write_redis_infos.add_redis_item();
                } else {
                    redis_item = nl_redis_info.add_redis_item();
                }
                advt_data_t* adv = cache_adv_list[group_index][adv_index];
                if (redis_item == NULL || adv == NULL){
                    continue;
                }
                redis_item->set_winfoid(adv->winfo_id);
                redis_item->set_ideaid(adv->idea_id);
                redis_item->set_match_type(adv->match_type);
                if (g_switches_on(nl_redis_add_planid)) {
                    redis_item->set_planid(adv->plan_id);
                }
                uint32 q_value = 0;
                if (adv->bid_type == OCPC_BID_TYPE && adv->ocpc_level == OCPC_SECOND_LEVEL) {
                    redis_item->set_bid_type(true);
                    if (adv->ocpc_bid != 0){
                        q_value = adv->pricesort_score / adv->ocpc_bid;
                    }
                } else {
                    redis_item->set_bid_type(false);
                    if (adv->ori_bid != 0){
                        q_value = adv->pricesort_score / adv->ori_bid;
                    }
                }
                redis_item->set_q_value(q_value);
                redis_item->set_adv_time(cur_time);
                if (g_switches_on(zlib_compress)) {
                    redis_item->set_shard_index(adv->plan_id % 4);
                }
                if (g_switches_on(write_xbox_log)) {
                    if (adv_index == 0) {
                        xbox_cache_infos.appendf("%lu,%lu,%u,%u,%u,%u,%u,%u", adv->winfo_id, adv->idea_id, 
                                adv->match_type, q_value,
                                (uint32_t)(redis_item->bid_type()), adv->mining_type, adv->ctrq, adv->roiq); 
                    } else {
                        xbox_cache_infos.appendf(",%lu,%lu,%u,%u,%u,%u,%u,%u", adv->winfo_id, adv->idea_id, 
                                adv->match_type, q_value,
                                (uint32_t)(redis_item->bid_type()), adv->mining_type, adv->ctrq, adv->roiq); 
                    }
                }
                if (g_switches_on(simns_cache_prog_comb_id)) {
                    redis_item->set_com_idea_id(adv->com_idea_id);
                    CDEBUG_LOG("simns cache com_idea_id:%lu", adv->com_idea_id);
                }
            }
            if (!g_switches_on(zlib_compress)) {
                std::string serialize_data;
                if (!nl_redis_info.SerializeToString(&serialize_data)) {
                    CWARNING_LOG("fail to serialize redis info[%s] to string",
                            nl_redis_info.ShortDebugString().c_str());
                    continue;
                }
                redis_keys.emplace_back(redis_key);
                redis_values.emplace_back(serialize_data);
            }
        
        } else {
            NlRedisInfo nl_redis_info;
            nl_redis_info.set_cpm_thr(cpm_thr);
            for (size_t adv_index = 0; adv_index < cache_adv_list[group_index].size(); ++adv_index){
                NlRedisItem* redis_item = NULL;
                if (g_switches_on(zlib_compress)) {
                    redis_item = all_write_redis_infos.add_redis_item();
                } else {
                    redis_item = nl_redis_info.add_redis_item();
                }
                advt_data_t* adv = cache_adv_list[group_index][adv_index];
                if (redis_item == NULL || adv == NULL){
                    continue;
                }
                redis_item->set_winfoid(adv->winfo_id);
                redis_item->set_ideaid(adv->idea_id);
                redis_item->set_match_type(adv->match_type);
                if (g_switches_on(zlib_compress)) {
                    redis_item->set_shard_index(adv->plan_id % 4);
                }
                if (g_switches_on(nl_redis_add_planid)) {
                    redis_item->set_planid(adv->plan_id);
                }
                uint32 q_value = 0;
                if (adv->bid_type == OCPC_BID_TYPE && adv->ocpc_level == OCPC_SECOND_LEVEL) {
                    redis_item->set_bid_type(true);
                    if (adv->ocpc_bid != 0){
                        q_value = adv->pricesort_score / adv->ocpc_bid;
                    }
                } else {
                    redis_item->set_bid_type(false);
                    if (adv->ori_bid != 0){
                        q_value = adv->pricesort_score / adv->ori_bid;
                    }
                }
                redis_item->set_q_value(q_value);
                if (g_switches_on(write_xbox_log)) {
                    if (adv_index == 0) {
                        xbox_cache_infos.appendf("%lu,%lu,%u,%u,%u,%u,%u,%u", adv->winfo_id, adv->idea_id, 
                                adv->match_type, q_value,
                                (uint32_t)(redis_item->bid_type()), adv->mining_type, adv->ctrq, adv->roiq); 
                    } else {
                        xbox_cache_infos.appendf(",%lu,%lu,%u,%u,%u,%u,%u,%u", adv->winfo_id, adv->idea_id, 
                                adv->match_type, q_value,
                                (uint32_t)(redis_item->bid_type()), adv->mining_type, adv->ctrq, adv->roiq); 
                    }
                }
                
                if (g_switches_on(simns_cache_prog_comb_id)) {
                    redis_item->set_com_idea_id(adv->com_idea_id);
                    CDEBUG_LOG("simns cache com_idea_id:%lu", adv->com_idea_id);
                }
            }
            if (!g_switches_on(zlib_compress)) {
                std::string serialize_data;
                if (!nl_redis_info.SerializeToString(&serialize_data)) {
                    CWARNING_LOG("fail to serialize redis info[%s] to string",
                            nl_redis_info.ShortDebugString().c_str());
                    continue;
                }
                redis_keys.emplace_back(redis_key);
                redis_values.emplace_back(serialize_data);
            }
        }
        if (g_switches_on(write_xbox_log)) {
            xbox_cache_infos.appendf("\t%f", cpm_thr);
            com_writelog("CACHE_ADVS", "%s", xbox_cache_infos.c_str());
        }
        CDEBUG_LOG("redis_key=%s, write success", redis_key.c_str());
        cache_redis_status |= (1 << group_index); 
    }
    int redis_write_succ = 0;
    int origin_pb_size = 0;
    int compress_pb_size = 0;
    if (FLAGS_opt_redis) {
        if (g_switches_on(zlib_compress)) {
            bsl::string redis_key;
            //For historical reasons,545 redis key remain unchanged
            redis_key.appendf("nla_%s", td.aspreq_data.mob_cuid);
            
            base::IOBuf tmp_request_buf;
            base::IOBufAsZeroCopyOutputStream request_wrapper(&tmp_request_buf);
            if (all_write_redis_infos.SerializeToZeroCopyStream(&request_wrapper) == false) {
                CWARNING_LOG("fail serialize, cuid[%s]", td.aspreq_data.mob_cuid);
                return -1;
            }
            baidu::rpc::policy::GzipCompressOptions opt;
            opt.format = google::protobuf::io::GzipOutputStream::ZLIB;
            base::IOBuf zlib_buf;
            if (!baidu::rpc::policy::GzipCompress(tmp_request_buf, &zlib_buf, &opt)) {
                CWARNING_LOG("fail compress, cuid[%s]", td.aspreq_data.mob_cuid);
                return -1;
            }
            std::string zlib_compress_res = zlib_buf.to_string();
            if (!p_new_redis_client->setex(redis_key, zlib_compress_res, nl_key_ttl)) {
                CWARNING_LOG("fail to write redis, cuid[%s]", td.aspreq_data.mob_cuid);
            } else {
                redis_write_succ = 1;
                origin_pb_size = tmp_request_buf.size();
                compress_pb_size = zlib_compress_res.size();
            }
            CDEBUG_LOG("redis info[%s] to string",
                        all_write_redis_infos.ShortDebugString().c_str());
        } else {
            if (!p_new_redis_client->msetex_v1(redis_keys, redis_values, nl_key_ttl)) {
                CWARNING_LOG("fail to write redis, cuid[%s]", td.aspreq_data.mob_cuid);
            } else {
                redis_write_succ = 1;
            }
        }
    }
    if (FLAGS_nl_add_monitor) {
        g_nl_total_res << cache_adv_lenth;
        if (redis_write_succ == 1) {
            g_nl_valid_pv << 1; 
        } else {
            g_nl_invalid_pv << 1; 
        } 
    }
    if (g_switches_on(add_redis_merge)) {
        cache_adv_lenth = cache_adv_lenth + add_remain_adv_cnt;
        notice_log.appendf("add_remain_adv_cnt=%d ", add_remain_adv_cnt); 
        notice_log.appendf("ideaid_dedup_cnt=%d ", ideaid_dedup_cnt); 
        notice_log.appendf("remain_adv_num=%d ", remain_adv_num); 
        notice_log.appendf("adv_ttl=%d ", adv_ttl); 
        notice_log.appendf("expired_ttl_adv_num=%d ", expired_ttl_adv_num); 
        notice_log.appendf("expired_ttl_adv_num=%d ", expired_ttl_adv_num); 
    }
    if (g_switches_on(zlib_compress)) {
        notice_log.appendf("origin_pb_size=%d ", origin_pb_size); 
        notice_log.appendf("compress_pb_size=%d ", compress_pb_size); 
    }
    CDEBUG_LOG("nl_cpm_thr=%f, nl_cache_adv_lenth=%d, nl_avg_cpm=%f, nl_cache_status=%d", cpm_thr, 
            cache_adv_lenth, nl_avg_cpm, cache_redis_status);
    notice_log.appendf(" nl_cpm_thr=%f ", cpm_thr); 
    notice_log.appendf("nl_cache_adv_lenth=%d ", cache_adv_lenth); 
    notice_log.appendf("res1=%d ", res1); 
    notice_log.appendf("res2=%d ", res2); 
    notice_log.appendf("res3=%d ", res3); 
    notice_log.appendf("res4=%d ", res4); 
    notice_log.appendf("nl_key_ttl=%d ", nl_key_ttl); 
    notice_log.appendf("nl_avg_cpm=%f ", nl_avg_cpm); 
    notice_log.appendf("nl_cache_status=%d ", cache_redis_status); 
    notice_log.appendf("redis_write_succ=%d ", redis_write_succ); 
    notice_log.appendf("is_nl_valid_pv=1 "); 
    if (FLAGS_nl_open_redis) {
        advlist->clear();
    }
    return 0;
}

// 对预转化率预估值小于阈值的广告进行过滤
int preconvq_filter(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    if (!(g_switches_on(enable_preconvq)
                && PD()->global_params_conf->preconvq_usage_type() == PRECONVQ_USAGE_TYPE_THRD)) {
        return 0;
    }

    std::set<int> &need_request_preconvq = TD(q_ctx).need_request_preconvq;

    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        advt_data_t* adv = *iter;

        bool adv_need_request_preconvq = false;
        if (g_switches_on(use_adv_need_request_preconvq)) {
            if (adv != NULL && adv->need_request_preconvq
                && adv->preconvq > 0 && adv->preconvq < adv->preconvq_thrd) {
                adv_need_request_preconvq = true;
            }
        } else if (adv != NULL && adv->bid_type == OCPC_BID_TYPE
            && adv->ocpc_level == OCPC_SECOND_LEVEL
            && need_request_preconvq.find(adv->trans_type) != need_request_preconvq.end()
            && adv->preconvq > 0 && adv->preconvq < adv->preconvq_thrd) {
            adv_need_request_preconvq = true;
        }

        if (adv_need_request_preconvq) {
            CDEBUG_LOG("preconvq_filter adv[%lu] preconvq[%u] preconvq_thrd[%u]",
                             adv->idea_id, adv->preconvq, adv->preconvq_thrd);
            DEBUG_RECORD_DELETED_ADV(adv, "ocpc_preconvq threshold");
            RECORD_ADV_MONITOR(q_ctx, adv, PRECONVQ_THRD_FLT_NUM, -1);
            iter = advlist->delete_adv(iter, PRECONVQ_THRD_FLT_NUM);
            continue;
        }
        ++iter;
    }
    return 0;
}

// 新广告扶持退场
int new_adv_eshow_filter(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    uint32_t new_adv_shows_thr = PD()->global_params_conf->new_adv_shows_thr();
    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        advt_data_t* adv = *iter;
        CDEBUG_LOG("new_adv eshow filter iterator start...");
        if (adv != NULL && adv->new_adv_flag &&
                adv->unit_total_shows >= new_adv_shows_thr) {
            CDEBUG_LOG("new_adv_eshow_filter adv[%lu] unit_total_shows[%u]",
                       adv->idea_id, adv->unit_total_shows);
            DEBUG_RECORD_DELETED_ADV(adv, "new_adv_eshow_filter");
            RECORD_ADV_MONITOR(q_ctx, adv, NEW_ADV_ESHOW_FLT_NUM, -1);
            iter = advlist->delete_adv(iter, NEW_ADV_ESHOW_FLT_NUM);
            continue;
        }
        ++iter;
    }
    return 0;
}

bool find_category_in_whitelist(const string& category, vector<string>& category_vec) {
    return find(category_vec.begin(), category_vec.end(), category) != category_vec.end();
}

char USER_CATEGORY_WHITELIST[] = "user_category_whitelist";
int feed_async_ad_user_category_filter(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((q_ctx != NULL && params != NULL && advlist != NULL), -1, "advlist is null");
    if (TD(q_ctx).aspreq_data.is_feed_async_ad != 6) {
        CDEBUG_LOG("is_feed_async_ad[%d] is not 6.", TD(q_ctx).aspreq_data.is_feed_async_ad);
        return 0;
    }
    const string news_category = TD(q_ctx).aspreq_data.news_category;
    const string video_first_level_trade = TD(q_ctx).aspreq_data.video_first_level_trade;
    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        advt_data_t* adv = *iter;
        if (adv == NULL) {
            iter++;
            continue;
        }
        const feed::feedas::new_dict::z::UserCategoryWhiteList::V* user_category_whitelist_ptr = NULL;
        if ((user_category_whitelist_ptr = UserCategoryWhiteList::seek(
            adv->user_id)) != NULL) {
            vector<string> category_vec;
            for (int i = 0; i < user_category_whitelist_ptr->category_size(); i++) {
                category_vec.emplace_back(user_category_whitelist_ptr->category(i).c_str());
                CDEBUG_LOG("category[%s] in user_category", user_category_whitelist_ptr->category(i).c_str());
            }

            if (find_category_in_whitelist(news_category, category_vec) ||
                find_category_in_whitelist(video_first_level_trade, category_vec)) {
                iter++;
            } else {
                CDEBUG_LOG("feed_async_user_category_filter userid[%lu] not in news_category[%s] video_category[%s]",
                                adv->user_id, news_category.c_str(), video_first_level_trade.c_str()); 
                DEBUG_RECORD_DELETED_ADV(adv, "feed_async_user_category user_category not in.");
                RECORD_ADV_MONITOR(q_ctx, adv, FEED_ASYNC_USER_CATEGORY_NOT_IN_FLT_NUM, -1);
                iter = advlist->delete_adv(iter, FEED_ASYNC_USER_CATEGORY_NOT_IN_FLT_NUM);
                continue;
            }
        } else {
            CDEBUG_LOG("feed_async_user_category_filter user_category empty userid[%lu]",
                            adv->user_id); 
            DEBUG_RECORD_DELETED_ADV(adv, "feed_async_user_category user_category empty.");
            RECORD_ADV_MONITOR(q_ctx, adv, FEED_ASYNC_USER_CATEGORY_EMPTY_FLT_NUM, -1);
            iter = advlist->delete_adv(iter, FEED_ASYNC_USER_CATEGORY_EMPTY_FLT_NUM);
            continue;
        }
    }
    return 0;
}


int pic_big_transfer_small_filter(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((advlist != NULL), -1, "advlist is null");

    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        advt_data_t* adv = *iter;
        if (adv->mt_id == SB_WAP_BIG_PIC_STYLENO || adv->mt_id == APP_DOWNLOAD_LARGE_PIC_STYLENO) {
            adv->mt_product_type = MT_PT_BIG_PIC_TRANSFER_SMALL_PIC;
            if (adv->pic_transform_blacklist_status) {
                DEBUG_RECORD_DELETED_ADV(adv, "pic big transfer small");
                RECORD_ADV_MONITOR(q_ctx, adv, PIC_BIG_TRANSFER_SMALL_FLT_NUM, -1);
                iter = advlist->delete_adv(iter, PIC_TRANSFER_FLT_NUM);
                CDEBUG_LOG("filter adv[%lu] mt_id[%u] for hit pic transfer blacklist", adv->idea_id, adv->mt_id);
                continue;
            }
        }
        CDEBUG_LOG("adv[%lu] mt_id[%u] change mt_pt to [%u]", adv->idea_id, adv->mt_id, adv->mt_product_type);
        iter++;
    }
    return 0;
}

int cal_candidate_max_cpm(
        adv_list_t* advlist,
        double* maxcpm) {
    CHECK_STAT((advlist != NULL && maxcpm != NULL), -1, "advlist or maxcpm is null");
    *maxcpm = 0.0;
    double cpm = 0.0;
    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
        advt_data_t* adv = *iter;
        cpm = adv->pricesort_q * adv->bid;
        if (adv->bid_type == CPM_BID_TYPE
                && adv->ocpm_level != FROM_OCPC_SECOND_LEVEL) {
            cpm = adv->bid * (Q_FACTOR / 10000);
        }
        if (*maxcpm < cpm) {
            *maxcpm = cpm;
        }
    }
    return 0;
}

// ?ÿ?TopView??Ŀ??ҵ????
char TOPVIEW_TRADE_WHITELIST[] = "topview_trade_whitelist";
int topview_trade_filter(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((advlist != NULL && params != NULL && q_ctx != NULL),
            -1, "advlist or params or q_ctx is null");

    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    std::string place_id_list = params->place_id_list();
    if (!is_string_in_config(place_id_list, aspreq_data.place_id)) {
        CDEBUG_LOG("place_id[%s] not in place_id_list, skip topview_trade_filter", 
            aspreq_data.place_id);
        return 0;
    }
    // calculate the max_cpm of the topview candidate ads, used in topview_adv_filter()
    if (g_switches_on(topview_cpm_filter)) {
        double maxcpm = 0.0;
        cal_candidate_max_cpm(advlist, &maxcpm);
        TD(q_ctx).candidate_max_cpm = maxcpm;
        CDEBUG_LOG("topview request candidate_max_cpm[%.2f]", TD(q_ctx).candidate_max_cpm);
    }
    uint32_t trade_level = params->trade_level();
    uint32_t trade = 0;
    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        advt_data_t* adv = *iter;
        if (trade_level == 1) {
            trade = adv->trade1_meg;
        } else {
            trade = adv->trade2_meg;
        }
        if (NewEnableFirstFloorTradeWhitelist::seek(trade) == NULL) { // ????EnableFirstFloorTradeWhitelist ?ʱ??ṹ
            CDEBUG_LOG("the adv[%lu] trade[%u] not hit the topview_trade_whitelist", 
                    adv->idea_id, trade);
            RECORD_ADV_MONITOR(q_ctx, adv, TOPVIEW_TRADE_FLT_NUM, -1);
            DEBUG_RECORD_DELETED_ADV(adv, "trade2 blacklist");
            iter = advlist->delete_adv(iter, TOPVIEW_TRADE_FLT_NUM);
            continue;
        } else {
            CDEBUG_LOG("the adv[%lu] trade[%u] hit the topview_trade_whitelist", 
                    adv->idea_id, trade);
        }
        iter++;
    }
    return 0;
}

// slideq thr filter 
int slideq_thr_filter(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {

    CHECK_STAT((advlist != NULL && params != NULL && q_ctx != NULL),
            -1, "advlist or params or q_ctx is null");

    const std::string& slideq_srcids = PD()->global_params_conf->slideq_srcids();
    int src_id = TD(q_ctx).aspreq_data.src_id[0];

    // Skip if slideq is not predicted.
    if (!is_src_in_config(slideq_srcids, src_id)) {
        return 0;
    }

    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        advt_data_t* adv = *iter;
        if (!((adv != NULL) && is_video_mtid(adv->mt_id))) {
            ++iter;
            continue;
        }
        if (adv->slideq > params->slideq_max_thr() && adv->ctrq <= params->slideq_exempt_filter_ctrq()) {
            DEBUG_RECORD_DELETED_ADV(adv, "slideq filter");
            RECORD_ADV_MONITOR(q_ctx, adv, SLIDEQ_FLT_NUM, -1);
            iter = advlist->delete_adv(iter, SLIDEQ_FLT_NUM);
        } else {
            ++iter;
        }
    }
    return 0;
}

char TOPVIEW_ADV_WHITELIST[] = "topview_adv_whitelist";
int topview_adv_filter(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((advlist != NULL && params != NULL && q_ctx != NULL),
            -1, "advlist or params or q_ctx is null");

    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    std::string place_id_list = params->place_id_list();
    if (!is_string_in_config(place_id_list, aspreq_data.place_id)) {
        CDEBUG_LOG("place_id[%s] not in place_id_list, skip topview_adv_filter", 
            aspreq_data.place_id);
        return 0;
    }
    uint32_t adv_level = params->adv_level(); // 1-4 represent userid, planid, unitid, ideaid 
    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        advt_data_t* adv = *iter;
        if (g_switches_on(topview_add_pic_mt) && adv->openscreen_mt_transform_flag == 1) {
            CDEBUG_LOG("topview adv[%lu] mt_id[%d] skip topview_adv_filter", 
                    adv->idea_id, adv->mt_id);
            iter++;
            continue;
        }
        if (g_switches_on(topview_video_hori2verti)
                    && adv->topview_video_hori2verti_trans_flag
                    && !adv->topview_trans_h2v_success) {
            CDEBUG_LOG("topview adv[%lu] mt[%d] filtered by video_hori2verti trans failed",
                    adv->idea_id, adv->mt_id);
            RECORD_ADV_MONITOR(q_ctx, adv, TOPVIEW_VIDEO_H2V_FLT_NUM, -1);
            DEBUG_RECORD_DELETED_ADV(adv, "topview hori2verti trans");
            iter = advlist->delete_adv(iter, TOPVIEW_VIDEO_H2V_FLT_NUM);
            continue;
        }
        uint64_t adv_id = 0;
        switch (adv_level) {
            case 1 : 
                adv_id = adv->user_id;
                break;
            case 2 :
                adv_id = adv->plan_id;
                break;
            case 3 : 
                adv_id = adv->unit_id;
                break;
            case 4 :
                adv_id = adv->idea_id;
                break;
        }
        if (TopviewAdvWhitelist::seek(adv_id, adv_level) == NULL) {
            CDEBUG_LOG("the adv[%lu] adv_level[%u] not hit the topview_adv_whitelist", 
                    adv_id, adv_level);
            RECORD_ADV_MONITOR(q_ctx, adv, TOPVIEW_ADV_FLT_NUM, -1);
            DEBUG_RECORD_DELETED_ADV(adv, "topview adv whitelist");
            iter = advlist->delete_adv(iter, TOPVIEW_ADV_FLT_NUM);
            continue;
        } else {
            CDEBUG_LOG("the adv[%lu] adv_level[%u] hit the topview_adv_whitelist", 
                    adv_id, adv_level);
        }
        // filtered by topview cpm thr
        if (g_switches_on(topview_cpm_filter)) {
            double cpm = adv->pricesort_q * adv->bid;
            if (adv->bid_type == CPM_BID_TYPE && adv->ocpm_level != FROM_OCPC_SECOND_LEVEL) {
                cpm = adv->bid * (Q_FACTOR / 10000);
            }
            double candidate_max_cpm = TD(q_ctx).candidate_max_cpm;
            double topview_cpm_gap_thr = params->topview_cpm_gap_thr();
            if (candidate_max_cpm > 0.0 && cpm / candidate_max_cpm < topview_cpm_gap_thr) {
                CDEBUG_LOG("adv[%lu] cpm[%.2f] filtered by topview_cpm_gap_thr, candidate_max_cpm[%.2f]",
                        adv->idea_id, cpm, candidate_max_cpm);
                RECORD_ADV_MONITOR(q_ctx, adv, TOPVIEW_CPM_FLT_NUM, -1);
                DEBUG_RECORD_DELETED_ADV(adv, "topview cpm thr");
                iter = advlist->delete_adv(iter, TOPVIEW_CPM_FLT_NUM);
                continue;
            } else {
                CDEBUG_LOG("adv[%lu] cpm[%.2f] not filtered by topview_cpm_gap_thr, candidate_max_cpm[%.2f]",
                        adv->idea_id, cpm, candidate_max_cpm);
            }
        }
        iter++;
    }
    return 0;
}

bool is_satisfied_basic_features(
        UpinProcessQueryCtx* upin_ctx,
        const UserActivityParams* activity_params) {
    CHECK_STAT((activity_params != NULL && upin_ctx != NULL),
            false, "params or upin_ctx is null");

    bool is_satisfied = true;
    const wise_dt_attr_info_t& dt_attr = upin_ctx->get_wise_dt_attr_info();
    
    // is_satisfied=true only satisfy all basic features
    for (int i = 0; i < activity_params->basic_feature_params_size(); ++i) {
        const FeatureParams& basic_feature_params = activity_params->basic_feature_params(i);
        const std::string& feature_name = basic_feature_params.name();
        const std::string& fea_val_list = basic_feature_params.fea_val_list();
        if (!basic_feature_params.alive() || fea_val_list.empty()) {
            CDEBUG_LOG("activity_level[%s] basic_feature_params[%s] is not alive", 
                    activity_params->level().c_str(), feature_name.c_str());
            continue;
        }
        std::string user_fea = "";
        if (feature_name == "age") {
            user_fea = std::to_string(dt_attr.age_id);
        } else if (feature_name == "edu") {
            user_fea = std::to_string(dt_attr.educational_level_id);
        } else if (feature_name == "job") {
            user_fea = std::to_string(dt_attr.job_id);
        } else if (feature_name == "consume") {
            user_fea = std::to_string(dt_attr.consumption_id);
        } else if (feature_name == "income") {
            user_fea = std::to_string(dt_attr.income_id);
        }
        is_satisfied = is_string_in_config(fea_val_list, user_fea.c_str());
        if (!is_satisfied) {
            CDEBUG_LOG("feature[%s] not satisfied activity_level[%s] basic_feature_params[%s]",
                    user_fea.c_str(), activity_params->level().c_str(), feature_name.c_str());
            break;
        }
    }
    return is_satisfied;
}

int user_activity_strategy(
        QueryContext* q_ctx,
        const UserActivityParams* activity_params,
        adv_list_t* advlist,
        bool& is_satisfied) {
    CHECK_STAT((advlist != NULL && activity_params != NULL && q_ctx != NULL),
            -1, "advlist or params or q_ctx is null");
    if (is_satisfied) {
        return 0;
    }
    is_satisfied = true;
    ThreadData& td = TD(q_ctx);
    
    // is_satisfied=true only all features <= threshold
    for (int i = 0; i < activity_params->feature_params_size(); ++i) {
        const FeatureParams& feature_params = activity_params->feature_params(i);
        const std::string& feature_name = feature_params.name();
        if (!feature_params.alive()) {
            CDEBUG_LOG("activity_level[%s] feature_params[%s] is not alive", 
                    activity_params->level().c_str(), feature_name.c_str());
            continue;
        }
        float thr = feature_params.thr();
        float fea_sum = 0.0;
        CDEBUG_LOG("activity_level[%s] feature_params[%s] is val[%.2f]", 
                activity_params->level().c_str(), feature_name.c_str(), fea_sum);
        if (fea_sum > thr) {
            is_satisfied = false;
            break;
        }
    }

    // identify user_activity by basic features
    if (g_switches_on(identify_activity_by_basic_features) && is_satisfied) {
        UpinProcessQueryCtx* upin_ctx =
            dynamic_cast<UpinProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, UpinProcessModule));
        is_satisfied = is_satisfied_basic_features(upin_ctx, activity_params);
        if (is_satisfied) {
            CDEBUG_LOG("basic features of activity_level[%s] is satisfied",
                activity_params->level().c_str());
        }
    }

    // haokan protected user strategy
    if (g_switches_on(enable_haokan_protected_user_strategy) && is_satisfied) {
        if (activity_params->has_haokan_protected_user_types()) {
            CDEBUG_LOG("activity_params has haokan_protected_user_types");
            const std::string& protected_user_types =
                    activity_params->haokan_protected_user_types();
            if (!is_intvalue_in_config(protected_user_types, td.haokan_protected_user_type)) {
                is_satisfied = false;
            }
            CDEBUG_LOG(
                    "haokan_protected_user of activity_level[%s] satisfied[%d]",
                    activity_params->level().c_str(),
                    is_satisfied);
        }
    }

    // lite_task_daus(lite_taskuser_is_active_df) feature
    if (g_switches_on(enable_lite_taskuser_redis) &&
        g_switches_on(enable_lite_taskuser_strategy) && is_satisfied) {
        if (activity_params->has_lite_task_daus() && !activity_params->lite_task_daus().empty()) {
            const std::string& lite_task_daus = activity_params->lite_task_daus();
            CDEBUG_LOG("activity_params has lite_task_daus[%s]", lite_task_daus.c_str());
            UmsProcessQueryCtx* ums_ctx =
                    dynamic_cast<UmsProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, UmsProcessModule));
            if (ums_ctx != NULL) {
                const ums_attr_t& ums_attr = ums_ctx->get_ums_attr_t();
                const char* lite_task_dau = ums_attr.lite_taskuser_is_active_df.c_str();
                if (!is_string_in_config(lite_task_daus, lite_task_dau)) {
                    is_satisfied = false;
                }
                CDEBUG_LOG(
                        "lite_task_dau[%s] of activity_level[%s] satisfied[%d]",
                        lite_task_dau,
                        activity_params->level().c_str(),
                        is_satisfied);
            } else {
                CWARNING_LOG("UmsProcessQueryCtx is null");
            }
        }
    }

    // lite_task_pays(lite_taskuser_is_new) feature
    if (g_switches_on(enable_lite_taskuser_redis) &&
        g_switches_on(enable_lite_taskuser_strategy) && is_satisfied) {
        if (activity_params->has_lite_task_pays() && !activity_params->lite_task_pays().empty()) {
            const std::string& lite_task_pays = activity_params->lite_task_pays();
            CDEBUG_LOG("activity_params has lite_task_pays[%s]", lite_task_pays.c_str());
            UmsProcessQueryCtx* ums_ctx =
                    dynamic_cast<UmsProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, UmsProcessModule));
            if (ums_ctx != NULL) {
                const ums_attr_t& ums_attr = ums_ctx->get_ums_attr_t();
                if (!is_intvalue_in_config(lite_task_pays, ums_attr.lite_taskuser_is_new)) {
                    is_satisfied = false;
                }
                CDEBUG_LOG(
                        "lite_task_pay[%d] of activity_level[%s] satisfied[%d]",
                        ums_attr.lite_taskuser_is_new,
                        activity_params->level().c_str(),
                        is_satisfied);
            } else {
                CWARNING_LOG("UmsProcessQueryCtx is null");
            }
        }
    }

    // identify user_activity by first ad quality
    if (is_satisfied) {
        if (advlist->begin() != advlist->end()) {
            advt_data_t* adv = *advlist->begin();
            CHECK_STAT((adv != NULL), -1, "adv is null");
            if (adv->eplayq < activity_params->eplayq_thr()
                    || adv->video_quality_score < activity_params->video_quality_score_thr()
                    || adv->pricesort_score < activity_params->cpm_thr()) {
                is_satisfied = false;
                CDEBUG_LOG("activity_level[%s] is dissatisfied by eplayq[%u] or score[%d] or cpm[%lu]",
                        activity_params->level().c_str(), adv->eplayq, adv->video_quality_score, adv->pricesort_score);
            } else {
                CDEBUG_LOG("ad_quality of activity_level[%s] is satisfied", activity_params->level().c_str());
            }
        } else {
            CDEBUG_LOG("condition of ad_quality is skipped by no ads");
        }
    }
    
    // block users in advanced_user_blacklist
    if (g_switches_on(floor_ctrl_by_advanced_user) && is_satisfied) {
        std::string advanced_user_blacklist = activity_params->advanced_user_blacklist();
        if (is_intvalue_in_config(advanced_user_blacklist, td._ums_advanced_user)) {
            is_satisfied = false;
            CDEBUG_LOG("activity_level[%s] is dissatisfied by _ums_advanced_user[%u]", 
                    activity_params->level().c_str(), td._ums_advanced_user);
        } 
    }

    // haokan new user
    if (g_switches_on(enable_haokan_new_user_floor_strategy) && is_satisfied) {
        if (activity_params->has_haokan_new_user() && !activity_params->haokan_new_user().empty()) {
            CDEBUG_LOG("activity_params has haokan_new_user");
            const std::string& haokan_new_user = activity_params->haokan_new_user();
            if (!is_intvalue_in_config(haokan_new_user, td.aspreq_data.is_haokan_new_user)) {
                is_satisfied = false;
            }
            CDEBUG_LOG("haokan_new_user of activity_level[%s] satisfied[%d]", activity_params->level().c_str(), is_satisfied);
        }
    }

    if (!is_satisfied) {
        CDEBUG_LOG("activity_level[%s] is not satisfied", activity_params->level().c_str());
        return 0;
    }
    // set haokan_floor_ctrl params
    td.floor_ctrl_time_interval = activity_params->floor_ctrl_time_interval();
    td.floor_interval_lower_limit = activity_params->floor_interval_lower_limit();
    td.floor_interval_upper_limit = activity_params->floor_interval_upper_limit();
    td.floor_request_trigger_count = activity_params->floor_request_trigger_count();
    td.refresh_first_floor = activity_params->refresh_first_floor();
    td.boot_first_floor = activity_params->boot_first_floor();
    CDEBUG_LOG("set activity_level[%s] haokan_floor_ctrl params", activity_params->level().c_str());

    return 0;
}

int user_activity_filter(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((advlist != NULL && params != NULL && q_ctx != NULL),
            -1, "advlist or params or q_ctx is null");

    // set floor_ctrl default params
    TD(q_ctx).floor_ctrl_time_interval = params->floor_ctrl_time_interval();
    TD(q_ctx).floor_interval_lower_limit = params->floor_interval_lower_limit();
    TD(q_ctx).floor_interval_upper_limit = params->floor_interval_upper_limit();
    TD(q_ctx).floor_request_trigger_count = params->floor_request_trigger_count();
    TD(q_ctx).refresh_first_floor = params->refresh_first_floor();
    TD(q_ctx).boot_first_floor = params->boot_first_floor();
    CDEBUG_LOG("set haokan_floor_ctrl by default params");

    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    //place_id=topview or aspreq_data.topview_eshow=1 should skip user_activity_strategy
    bool skip_user_activity_strategy = false; 

    if (g_switches_on(topview_floor_ctrl)) {
        std::string placeid_list = params->topview_placeid_list();
        // if place_id is topview, update trigger_count 
        if (is_string_in_config(placeid_list, aspreq_data.place_id)) {   
            TD(q_ctx).floor_request_trigger_count = params->topview_trigger_count();
            CDEBUG_LOG("placeid[%s] update trigger_count[%u]", 
                    aspreq_data.place_id, TD(q_ctx).floor_request_trigger_count);
            if (g_switches_on(skip_user_activity_strategy)) {
                skip_user_activity_strategy = true;
                CDEBUG_LOG("place_id=topview, then skip user_activity_strategy");
            }
        } else if (aspreq_data.topview_eshow && params->has_custom_floor_ctrl_params()) {
            const UserActivityParams& custom_params = params->custom_floor_ctrl_params();
            if (custom_params.alive()) {
                TD(q_ctx).floor_ctrl_time_interval = custom_params.floor_ctrl_time_interval();
                TD(q_ctx).floor_interval_lower_limit = custom_params.floor_interval_lower_limit();
                TD(q_ctx).floor_interval_upper_limit = custom_params.floor_interval_upper_limit();
                TD(q_ctx).floor_request_trigger_count = custom_params.floor_request_trigger_count();
                TD(q_ctx).refresh_first_floor = custom_params.refresh_first_floor();
                TD(q_ctx).boot_first_floor = custom_params.boot_first_floor();
                CDEBUG_LOG("set haokan_floor_ctrl by custom params");
                if (g_switches_on(skip_user_activity_strategy)) {
                    skip_user_activity_strategy = true;
                    CDEBUG_LOG("aspreq_data.topview_eshow=1, then skip user_activity_strategy");
                }
            } else {
                CDEBUG_LOG("custom_floor_ctrl_params is not alive");
            }
        } else {
            CDEBUG_LOG("skip custom params, because place_id[%s] and topview_eshow[%u] are unqualified",
                    aspreq_data.place_id, aspreq_data.topview_eshow);
        }   
    }
    if (!skip_user_activity_strategy && g_switches_on(skip_activity_features_ready_check)) {
        bool is_satisfied = false;

        const std::string& floor_ctrl_placeids = params->floor_ctrl_by_placeids();
        if (g_switches_on(enable_placeid_floor_ctrl) && is_string_in_config(floor_ctrl_placeids, aspreq_data.place_id)) {
            CDEBUG_LOG("placeid[%s] need special floor control", aspreq_data.place_id);
            for (int i = 0; i < params->place_floor_ctrl_params_size(); ++i) {
                const UserActivityParams& floor_ctrl_params = params->place_floor_ctrl_params(i);
                if (!floor_ctrl_params.alive() ||
                    !is_string_in_config(floor_ctrl_params.placeids(), aspreq_data.place_id)) {
                    CDEBUG_LOG(
                            "skip place_floor_ctrl_params level[%s], alive[%u], placeids[%s]",
                            floor_ctrl_params.level().c_str(),
                            floor_ctrl_params.alive(),
                            floor_ctrl_params.placeids().c_str());
                    continue;
                }
                user_activity_strategy(q_ctx, &floor_ctrl_params, advlist, is_satisfied);
                if (is_satisfied) {
                    break;
                }
            }
        } else {
            for (int i = 0; i < params->user_activity_params_size(); ++i) {
                const UserActivityParams& activity_params = params->user_activity_params(i);
                if (!activity_params.alive()) {
                    CDEBUG_LOG("user_activity_level[%s] is not alive", activity_params.level().c_str());
                    continue;
                }
                user_activity_strategy(q_ctx, &activity_params, advlist, is_satisfied);
                if (is_satisfied) {
                    break;
                }
            }
        }
    }
    return 0;
}

int assistq_filter(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    ThreadData& td = TD(q_ctx);
    uint32_t src_id = 0;

    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        advt_data_t* adv = *iter;
        if (!adv) {
            ++iter;
            continue;
        }

        if (g_switches_on(enable_split_assistq_request_and_apply)) {
            if (adv->need_apply_assistq_strategy == false) {
                CDEBUG_LOG("adv[%lu] not need apply assistq_strategy", adv->unit_id);
                ++iter;
                continue;
            }
        }

        bool delete_flag = false;
        CDEBUG_LOG("assistq filter adv[%lu] for assistq unitid[%lu]", (*iter)->idea_id, (*iter)->unit_id);
        for (uint32_t i = 0; i < ASSISTQ_VALUE_SIZE && i < PD()->global_params_conf->assistq_num(); ++i) {
            const assist_q_value_t &assistq_value = adv->assistq_value[i];
            if (assistq_value.valid == false || assistq_value.qvalue <= 0 || !(assistq_value.strategy_type & FILTER_BY_ASSISTQ)) { 
                CDEBUG_LOG("adv[%lu] invalid assistq_type [%lu]", (*iter)->idea_id, i);
                continue; 
            }
            const uint32_t assistq_filter_threshold = assistq_value.params.assistq_filter_threshold;
            if (assistq_filter_threshold != 0 && assistq_value.qvalue < assistq_filter_threshold) {
                CDEBUG_LOG("assistq filter adv[%lu] for assistq thr[%u] assistq[%u] unitid[%lu]",
                        (*iter)->idea_id, assistq_filter_threshold, assistq_value.qvalue, (*iter)->unit_id);
                DEBUG_RECORD_DELETED_ADV(*iter, "assistq thrd filter");
                RECORD_ADV_MONITOR(q_ctx, *iter, ASSISTQ_FLT_NUM, -1);
                iter = advlist->delete_adv(iter, ASSISTQ_FLT_NUM);
                delete_flag = true;
                break;
            }
        }
        if (delete_flag) {
            continue;
        } 
        ++iter;
        
    }
    return 0;
}

// 优选暗投预算引入,对特定tu单选预算保护插件
// 逻辑:对于特定优质tu,优选暗投广告排序第一,单选排序第二的,过滤优选暗投广告
char BES_TU_MININGTOU_PROTECT_FILTER_DICT[] = "bes_tu_mingtou_protect_filter_dict";
int bes_tu_mingtou_protect_filter(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level){
    CHECK_STAT((advlist != NULL && params != NULL), -1, "advlist or params is null");
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    if (NULL == extra_params) {
        CDEBUG_LOG("extra_params is null");
    }
    CDEBUG_LOG("gid[%lu] run_level[%d]", gid, run_level);

    uint32_t adv_num = advlist->size();
    if (adv_num < 3) {
        return 0;
    }
    
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    const char* tu = aspreq_data.chargelog[0].tu;
    CDEBUG_LOG("bes_tu_mingtou_protect_filter tu[%s]", tu);

    // 广告队列按照multarget_pricesort_score排序,获取前两位广告
    // 第三位广告限制下限,防止删除第一位广告后GSP计费消费降低过多
    advlist->sort(multarget_cpm_compare);

    iterator iter = advlist->begin();

    advt_data_t* adv_top1 = *(iter);
    advt_data_t* adv_top2 = *(++iter);
    advt_data_t* adv_top3 = *(++iter);
    CDEBUG_LOG("advlist adv_top1[%lu] adv_top2[%lu] adv_top3[%lu]", 
                adv_top1->idea_id, adv_top2->idea_id, adv_top3->idea_id);
    CDEBUG_LOG("advlist adv_top1 socre[%.2f] adv_top2 socre[%.2f] adv_top3 socre[%.2f]", 
                adv_top1->multarget_pricesort_score, adv_top2->multarget_pricesort_score, 
                adv_top3->multarget_pricesort_score);

    const std::string& bes_tu_replace_budget_ftypes = PD()->global_params_conf->bes_tu_replace_budget_ftypes();
    const std::string& bes_tu_protect_budget_ftypes = PD()->global_params_conf->bes_tu_protect_budget_ftypes();

    const feed::feedas::new_dict::z::BesTuMingtouProtectFilter::V* result_ptr = NULL;
    double under_cpm_limit = 0.0;
    double delta_cpm_bound = 0.0;
    double top_adv_delta_cpm = 0.0;

    if (is_src_in_config(bes_tu_replace_budget_ftypes, adv_top1->ad_lib_src) && 
                is_src_in_config(bes_tu_protect_budget_ftypes, adv_top2->ad_lib_src)) {
        if ((result_ptr = BesTuMingtouProtectFilter::seek(tu)) != NULL) {
            under_cpm_limit = result_ptr->under_cpm_limit();
            delta_cpm_bound = result_ptr->delta_cpm_bound();
            top_adv_delta_cpm = adv_top1->multarget_pricesort_score - adv_top2->multarget_pricesort_score;
            CDEBUG_LOG("find bes_tu_mingtou_protect_filter_dict keys[%s], under_cpm_limit[%.2f] delta_cpm_bound[%.2f] "
                    "top_adv_delta_cpm[%.2f]", tu, under_cpm_limit, delta_cpm_bound, top_adv_delta_cpm);
            if ((top_adv_delta_cpm > EPS) && (top_adv_delta_cpm < delta_cpm_bound) && 
                        (adv_top3->multarget_pricesort_score > under_cpm_limit)) {
                CDEBUG_LOG("final hit dict condition");
                DEBUG_RECORD_DELETED_ADV(adv_top1, "bes tu mingtou protect filter");
                RECORD_ADV_MONITOR(q_ctx, adv_top1, BES_TU_MININGTOU_PROTECT_FLT_NUM, -1);
                iter = advlist->begin();
                advlist->delete_adv(iter, BES_TU_MININGTOU_PROTECT_FLT_NUM);
            }
        }
    }
    return 0;
}


char BES_APPSID_TRANSTYPE_FILTER_DICT[] = "bes_appsid_transtype_filter_dict";
int bes_appsid_transtype_filter(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level){
    CHECK_STAT((advlist != NULL && params != NULL), -1, "advlist or params is null");
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    if (NULL == extra_params) {
        CDEBUG_LOG("extra_params is null");
    }
    CDEBUG_LOG("gid[%lu] run_level[%d]", gid, run_level);

    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    uint32_t cmatch = aspreq_data.cmatch[0];
    const char* app_sid = aspreq_data.chargelog[0].app_sid;
    CDEBUG_LOG("bes_app_tu_filter cmatch[%u] app_sid[%s]", cmatch, app_sid);
    
    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        if ((*iter)->bid_type != OCPC_BID_TYPE) {
            ++iter;
            continue;
        }

        CDEBUG_LOG("appsid_transtype, adv[%lu] trans_type[%u]",
            (*iter)->idea_id, (*iter)->trans_type);

        if (BesAppsidTranstypeFilter::seek(cmatch, app_sid, (*iter)->trans_type) != NULL) {
            //appsid_transtype filter
            CDEBUG_LOG("bes_appsid_transtype filter adv[%lu] for cmatch[%u] app_sid[%s] trans_type[%u]",
                    (*iter)->idea_id, cmatch, app_sid, (*iter)->trans_type);
            DEBUG_RECORD_DELETED_ADV(*iter, "bes appsid transtype filter");
            RECORD_ADV_MONITOR(q_ctx, *iter, BES_APPSID_TRANSTYPE_FLT_NUM, -1);
            iter = advlist->delete_adv(iter, BES_APPSID_TRANSTYPE_FLT_NUM);
            continue;
        } 
        ++iter;  
    }
    return 0;
}


char BES_APP_TU_WHITE_LIST[] = "bes_app_tu_white_list";
char BES_TRADE_USER_WHITE_LIST[] = "bes_trade_user_white_list";
int bes_app_tu_filter(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((advlist != NULL && params != NULL), -1, "advlist or params is null");
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    if (NULL == extra_params) {
        CDEBUG_LOG("extra_params is null");
    }
    CDEBUG_LOG("gid[%lu] run_level[%d]", gid, run_level);

    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    const uint32_t cmatch = aspreq_data.cmatch[0];
    const char* app_sid = aspreq_data.chargelog[0].app_sid;
    const char* tu = aspreq_data.chargelog[0].tu;
    CDEBUG_LOG("bes_app_tu_filter, cmatch[%d] app_sid[%s] tu[%s]", cmatch, app_sid, tu);

    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        advt_data_t* adv = *iter;
        // only hit the user_whitelist will go to tu_whitelist logic 
        if (BesTradeUserWhiteList::seek(adv->unit_id) != NULL || BesTradeUserWhiteList::seek(adv->user_id) != NULL) {
            // dim: cmatch+app_sid+tu+unitid/userid
            bool hint_flag = false;
            if (BesAppTuWhiteList::seek(cmatch, app_sid, tu, adv->unit_id) != NULL) {
                hint_flag = true;
            } else if (BesAppTuWhiteList::seek(cmatch, app_sid, "0", adv->unit_id) != NULL) {
                hint_flag = true;
            } else if (BesAppTuWhiteList::seek(cmatch, "0", "0", adv->unit_id) != NULL) {
                hint_flag = true;
            } else if (BesAppTuWhiteList::seek(cmatch, app_sid, tu, adv->user_id) != NULL) {
                hint_flag = true;
            } else if (BesAppTuWhiteList::seek(cmatch, app_sid, "0", adv->user_id) != NULL) {
                hint_flag = true;
            } else if (BesAppTuWhiteList::seek(cmatch, "0", "0", adv->user_id) != NULL) {
                hint_flag = true;
            } 
            if (!hint_flag) {
                CDEBUG_LOG("bes_app_tu_filter adv[%lu] unitid[%lu] cmatch[%d] app_sid[%s] tu[%s] not hit the bes_app_tu_white_list", 
                    (*iter)->idea_id, (*iter)->unit_id, cmatch, app_sid, tu);
                DEBUG_RECORD_DELETED_ADV(*iter, "bes_app_tu_filter");
                RECORD_ADV_MONITOR(q_ctx, *iter, BES_APP_TU_FLT_NUM, -1);
                iter = advlist->delete_adv(iter, BES_APP_TU_FLT_NUM);
                continue;
            }
        }
        ++iter;
    }
    return 0;
}

char PRODUCT_ROI_FLT_PROD_GMV[] = "product_roi_flt_prod_gmv";
char PRODUCT_ROI_FLT_USER_ACP[] = "product_roi_flt_user_acp";
char PRODUCT_ROI_FLT_ROI_LIMIT[] = "product_roi_flt_roi_limit";
int product_roi_filter(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((advlist != NULL && params != NULL), -1, "advlist or params is null");
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    if (NULL == extra_params) {
        CDEBUG_LOG("extra_params is null");
    }
    ThreadData& td = TD(q_ctx);

    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        advt_data_t* adv = *iter;
        if (!adv) {
            ++iter;
            continue;
        }
        CDEBUG_LOG("product_roi_filter begin unitid[%lu] userid[%lu] ideaid[%lu] roiq[%u] trans_type[%u]",
                adv->unit_id, adv->user_id, adv->idea_id, adv->roiq, adv->trans_type);
        const feed::feedas::new_dict::z::ProductRoiFltRoiLimit::V* product_roi_flt_roi_limit_ptr = NULL;
        if ((product_roi_flt_roi_limit_ptr = ProductRoiFltRoiLimit::seek(adv->user_id, adv->trans_type)) != NULL) {
            float roi_limit = product_roi_flt_roi_limit_ptr->roi_limit();
            CDEBUG_LOG("userid[%lu] trans_type[%u] need product_roi_filter limit[%f]",
                    adv->user_id, adv->trans_type, roi_limit);
            const feed::feedas::new_dict::z::ProductRoiFltProdGmv::V* product_roi_flt_prod_gmv_ptr = NULL;
            const feed::feedas::new_dict::z::ProductRoiFltUserAcp::V* product_roi_flt_user_acp_ptr = NULL;
            if (!adv->dxd_product_id.empty() &&
                    (product_roi_flt_prod_gmv_ptr = ProductRoiFltProdGmv::seek(adv->dxd_product_id.c_str())) != NULL &&
                    (product_roi_flt_user_acp_ptr = ProductRoiFltUserAcp::seek(adv->user_id)) != NULL &&
                    product_roi_flt_user_acp_ptr->acp() > 1e-6) {
                uint32_t gmv = product_roi_flt_prod_gmv_ptr->gmv();
                float acp = product_roi_flt_user_acp_ptr->acp();
                CDEBUG_LOG("product_roi_filter userid[%lu] dxd_product_id[%s] get acp[%f] gmv[%u]",
                        adv->user_id, adv->dxd_product_id.c_str(), acp, gmv);
                float product_roi = (gmv * adv->roiq) / acp / 1e6;
                if (product_roi < roi_limit) {
                    CDEBUG_LOG(
                            "product_roi_filter filter unitid[%lu] ideaid[%lu] trans_type[%u] product_roi[%f] roi_limit[%f]",
                            adv->unit_id, adv->idea_id, adv->trans_type, product_roi, roi_limit);
                    DEBUG_RECORD_DELETED_ADV(*iter, "dxd product roi filter");
                    RECORD_ADV_MONITOR(q_ctx, *iter, PRODUCT_ROI_FLT_NUM, -1);
                    iter = advlist->delete_adv(iter, PRODUCT_ROI_FLT_NUM);
                    continue;
                }
            } else {
                CDEBUG_LOG("product_roi_filter userid[%lu] ideaid[%lu] not get acp gmv",
                        adv->user_id, adv->idea_id);
            }
        }
        ++iter;
    }
    return 0;
}

// 设备为空的广告过滤
int deviceid_null_filter(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    CHECK_STAT((advlist != NULL), -1, "advlist is null");

    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    const feed::BesDeviceIdInfo& bes_device_id_info_src = aspreq_data.bes_device_id_info;
    if (bes_device_id_info_src.has_device_id() && bes_device_id_info_src.device_id().has_id()
                    && bes_device_id_info_src.device_id().id().length() > 0) {
        const std::string& str_device_id = bes_device_id_info_src.device_id().id();
        CDEBUG_LOG("str_device_id is [%s]", str_device_id.c_str());
       
        std::set<std::string> deviceid_null_list_set;
        const std::string& deviceid_null_list = PD()->global_params_conf->deviceid_null_list();
        deviceid_null_list_set.clear();
        parse_string_into_string_set(deviceid_null_list, deviceid_null_list_set);
        CDEBUG_LOG("global_params_conf->deviceid_null_list size [%u].", deviceid_null_list_set.size());
        
        if (deviceid_null_list_set.find(str_device_id) == deviceid_null_list_set.end()) { 
            CDEBUG_LOG("Device_id is not null.");
            return 0;
        } else {
            CDEBUG_LOG("Device_id [%s] is null.", str_device_id.c_str());
        }
    } else {
        CDEBUG_LOG("No Device_id.");
    }
    td._deviceid_null = true;
    
    std::set<uint32_t> deviceid_null_transtype_set;
    const std::string& deviceid_null_transtype = PD()->global_params_conf->deviceid_null_transtype();
    deviceid_null_transtype_set.clear();
    parse_string_into_uint_set(deviceid_null_transtype, deviceid_null_transtype_set);
    CDEBUG_LOG("global_params_conf->deviceid_null_transtype size[%u].", deviceid_null_transtype_set.size());
    std::set<uint64_t> skip_entity_ids;
    if (g_switches_on(enable_rta_ios_empty_skip_entity) && td.aspreq_data.os_id == MOB_OS_ID_IPHONE) {
        parse_string_into_uint64_set(PD()->global_params_conf->bes_ios_nodeviceid_skip_entity_ids(), skip_entity_ids);
    }
    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        advt_data_t* adv = *iter;
        CHECK_STAT(adv != NULL, -1, "adv is null");
        if (g_switches_on(enable_rta_ios_empty_skip_entity)
            && td.aspreq_data.os_id == MOB_OS_ID_IPHONE
            && skip_entity_ids.find(adv->entity_id_new) != skip_entity_ids.end()) {
            CDEBUG_LOG("ios entity_id[%llu] skip deviceid_null_filter", adv->entity_id_new);
            iter++;
            continue;
        }
        if (deviceid_null_transtype_set.find(adv->trans_type) != deviceid_null_transtype_set.end()) {
            CDEBUG_LOG("Device_id is in the transtype [%u].", adv->trans_type);
            DEBUG_RECORD_DELETED_ADV(adv, "deviceid_null_filter");
            RECORD_ADV_MONITOR(q_ctx, adv, DEVICEID_NULL_FLT_NUM, -1);
            iter = advlist->delete_adv(iter, DEVICEID_NULL_FLT_NUM);
            continue;
        }
        iter++;
    }
    return 0;
}

// 请求redis来做已安装过滤
int redis_installed_filter(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    CDEBUG_LOG("redis_installed_filter");

    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    const char* app_sid = td.aspreq_data.chargelog[0].app_sid;
    
    std::vector<const char*> device_ids{
        td.aspreq_data.device_id, 
        td.aspreq_data.imei, 
        td.aspreq_data.oaid, 
        td.aspreq_data.idfa
    };
    std::map<std::pair<bsl::string, advt_data_t*>, uint32_t> temp_keys;

    for (auto adv: *advlist) {
        if (adv == nullptr) {
            continue;
        }
        if (adv->iaa_appsid.size() > 0) {
            const char* iaa_appsid = adv->iaa_appsid.c_str();
            const feed::feedas::new_dict::z::BuySellRedisInfo::V* redis_ptr = BuySellRedisInfo::seek(iaa_appsid);
            if (redis_ptr != nullptr && redis_ptr->redis_infos_size() > iaa_install_redis_index) {
                uint32_t device_id_bits = redis_ptr->device_id_bits();
                uint32_t key_ttl = redis_ptr->redis_infos(iaa_install_redis_index).ttl();
                uint32_t redis_thr = redis_ptr->redis_infos(iaa_install_redis_index).value();
                CDEBUG_LOG("install redis appsid[%s] device_id_bits[%u] key_ttl[%u] value[%u]",
                        iaa_appsid, device_id_bits, key_ttl, redis_thr);
                        
                if (key_ttl > 0) {
                    td.iaa_install_redis.redis_compare_value = std::max(td.iaa_install_redis.redis_compare_value, 
                            redis_thr);
                    for (uint32_t i = 0; i < device_ids.size(); i++) {
                        if ((1 << i & device_id_bits) > 0 && strlen(device_ids[i]) > 7) {
                            bsl::string temp;
                            temp.appendf("install_%s_%s", iaa_appsid, device_ids[i]);
                            temp_keys.emplace(std::make_pair(temp, adv), key_ttl);
                            CDEBUG_LOG("map insert key[%s] value[%u]", temp.c_str(), key_ttl);
                        }
                    }
                }
            }
        }
    }

    {
        iaa_fill_redis_key_v2(&td.iaa_install_redis, temp_keys, 
                &td.redis_install_response_new, IaaInstallOnRPCNew);
    }
    return 0;
}

// 请求redis 暗投频控
int antou_freq_control_filter(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    CDEBUG_LOG("antou_freq_control_filter");

    ThreadData& td = TD(q_ctx);
    if (!td.antou_freq_redis.redis_send_stat || td.antou_freq_redis.redis_recv_stat) {
        return 0;
    }
    td.antou_freq_redis.join();

    for (iterator iter = advlist->begin(); iter != advlist->end(); iter++) {
        if (*iter == nullptr) {
            continue;
        }
        auto adv = *iter;
        CDEBUG_LOG("adv[%u] response value[%u] compare value[%u]",
                adv->user_id, adv->antou_freq_value, adv->antou_freq_thr);
        if (adv->antou_freq_value > adv->antou_freq_thr) {
            CDEBUG_LOG("delete adv[%u] for antou_freq_control_filter", adv->user_id);
            DEBUG_RECORD_DELETED_ADV(adv, "antou_freq_control_filter");
            RECORD_ADV_MONITOR(q_ctx, adv, ANTOU_FREQ_FLT_NUM, -1);
            advlist->delete_adv_new(iter, ANTOU_FREQ_FLT_NUM);
        }
    }

    advlist->compact_list();
    return 0;

}

REGISTER_PLUGIN_FUNCTION(blacklist_status_filter)
REGISTER_PLUGIN_FUNCTION(set_ocpc_minobid)
REGISTER_PLUGIN_FUNCTION(write_advs_2_redis)
REGISTER_PLUGIN_FUNCTION(thr_filter)
REGISTER_PLUGIN_FUNCTION(thr_filter_new)
REGISTER_PLUGIN_FUNCTION(as_sort_advlist_cal)
REGISTER_PLUGIN_FUNCTION(mt_cpm_thr_filter)
REGISTER_PLUGIN_FUNCTION(roi_status_filter)
REGISTER_PLUGIN_FUNCTION(roiq_thrd_filter)
REGISTER_PLUGIN_FUNCTION(process_3pic_1pic)
REGISTER_PLUGIN_FUNCTION(process_3pic_big_pic)
REGISTER_PLUGIN_FUNCTION(pic_transfer_filter)
REGISTER_PLUGIN_FUNCTION(mt_filter)
REGISTER_PLUGIN_FUNCTION(user_tag_deviceid_blacklist_filter)
REGISTER_PLUGIN_FUNCTION(active_blacklist_filter)
REGISTER_PLUGIN_FUNCTION(wechat_filter)
REGISTER_PLUGIN_FUNCTION(bes_newstyle_mt_filter)
REGISTER_PLUGIN_FUNCTION(newstyle_mt_filter)
REGISTER_PLUGIN_FUNCTION(channel_trade_filter)
REGISTER_PLUGIN_FUNCTION(bid_type_filter)
REGISTER_PLUGIN_FUNCTION(app_version_filter)
REGISTER_PLUGIN_FUNCTION(bes_process_3pic_1pic)
REGISTER_PLUGIN_FUNCTION(bes_mt_transform_filter)
REGISTER_PLUGIN_FUNCTION(openscreen_mt_transform_filter)
REGISTER_PLUGIN_FUNCTION(bes_feeddnnbesq_request_status_filter)
REGISTER_PLUGIN_FUNCTION(nl_cvr_filter)
REGISTER_PLUGIN_FUNCTION(nl_cvr_ratio_filter)
REGISTER_PLUGIN_FUNCTION(video_quality_score_filter)
REGISTER_PLUGIN_FUNCTION(src_video_idea_filter)
REGISTER_PLUGIN_FUNCTION(app_version_video_idea_filter)
REGISTER_PLUGIN_FUNCTION(process_position)
REGISTER_PLUGIN_FUNCTION(process_position_lite)
REGISTER_PLUGIN_FUNCTION(newstyle_mt_adv_degrade_by_position)
REGISTER_PLUGIN_FUNCTION(new_user_add_filter)
REGISTER_PLUGIN_FUNCTION(video_ad_sim_filter)
REGISTER_PLUGIN_FUNCTION(feedbes_ocpc_dl_filter)
REGISTER_PLUGIN_FUNCTION(closeq_filter)
REGISTER_PLUGIN_FUNCTION(eplayq_filter)
REGISTER_PLUGIN_FUNCTION(video_cpv_filter)
REGISTER_PLUGIN_FUNCTION(nl_cache_redis)
REGISTER_PLUGIN_FUNCTION(intentkeyword_roi_filter)
REGISTER_PLUGIN_FUNCTION(para_adv_relevant_filter)
REGISTER_PLUGIN_FUNCTION(process_cache_redis)
REGISTER_PLUGIN_FUNCTION(control_cpa_filter)
REGISTER_PLUGIN_FUNCTION(refresh_state_count_filter)
REGISTER_PLUGIN_FUNCTION(trade2_block_filter)
REGISTER_PLUGIN_FUNCTION(unit_roi_filter)
REGISTER_PLUGIN_FUNCTION(user_roi_filter)
REGISTER_PLUGIN_FUNCTION(mul_roi_filter)
REGISTER_PLUGIN_FUNCTION(deeproiq_filter)
REGISTER_PLUGIN_FUNCTION(zero_deeproiq_filter)
REGISTER_PLUGIN_FUNCTION(remain_deeproiq_filter)
REGISTER_PLUGIN_FUNCTION(bes_antiq_filter)
REGISTER_PLUGIN_FUNCTION(bes_vvq_filter)
REGISTER_PLUGIN_FUNCTION(unit_ctr_filter)
REGISTER_PLUGIN_FUNCTION(user_ctr_filter)
REGISTER_PLUGIN_FUNCTION(cvr_filter)
REGISTER_PLUGIN_FUNCTION(bes_device_filter)
REGISTER_PLUGIN_FUNCTION(iqiyi_deeplink_filter)
REGISTER_PLUGIN_FUNCTION(preconvq_filter)
REGISTER_PLUGIN_FUNCTION(new_adv_eshow_filter)
REGISTER_PLUGIN_FUNCTION(feed_async_ad_user_category_filter)
REGISTER_PLUGIN_FUNCTION(bes_rta_tag_filter)
REGISTER_PLUGIN_FUNCTION(pic_big_transfer_small_filter)
REGISTER_PLUGIN_FUNCTION(dislike_clk_count_filter)
REGISTER_PLUGIN_FUNCTION(dislike_trade1_probility_filter)
REGISTER_PLUGIN_FUNCTION(k12_whitelist_filter);
REGISTER_PLUGIN_FUNCTION(refresh_trade2_control_filter)
REGISTER_PLUGIN_FUNCTION(cuid_refresh_control_ad_filter)
REGISTER_PLUGIN_FUNCTION(topview_trade_filter)
REGISTER_PLUGIN_FUNCTION(topview_adv_filter)
REGISTER_PLUGIN_FUNCTION(user_activity_filter)
REGISTER_PLUGIN_FUNCTION(slideq_thr_filter)
REGISTER_PLUGIN_FUNCTION(liveroom_filter)
REGISTER_PLUGIN_FUNCTION(liveroom_freq_filter)
REGISTER_PLUGIN_FUNCTION(assistq_filter)
REGISTER_PLUGIN_FUNCTION(bes_app_tu_filter)
REGISTER_PLUGIN_FUNCTION(bes_appsid_transtype_filter)
REGISTER_PLUGIN_FUNCTION(bes_tu_mingtou_protect_filter)
REGISTER_PLUGIN_FUNCTION(product_roi_filter)
REGISTER_PLUGIN_FUNCTION(encourage_pics_blacklist_filter)
REGISTER_PLUGIN_FUNCTION(deviceid_null_filter)
REGISTER_PLUGIN_FUNCTION(antou_freq_control_filter)
REGISTER_PLUGIN_FUNCTION(redis_installed_filter)
REGISTER_PLUGIN_FUNCTION(bes_media_url_filter)

} // namespace feedas
} // namespace
