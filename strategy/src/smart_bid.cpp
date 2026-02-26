#include "smart_bid.h"
#include "feedas_defines.h"
#include "data_manager_module.h"
#include "strategy_plugin_manager.h"
#include "req_process_module.h"
#include "upin_process_module.h"
#include "strategy_process_module.h"
#include "usercenter_process_module.h"
#include "time.h"
#include "upin_data.h"
#include "feedas_gflags.h"
#include "predictor_api.h"
#include "feedas_debugpf_api.h"
#include "feedas_ubmonitor.h"
#include <math.h>
#include <xbuiltin/DictV2.h>
#include "data_prepare.h"
#include "feedas_adv_data.h"
#include "reward_video_nongame_userid_dict.pb.h"
#include "tag_score_dict.pb.h"
#include "user_source_score_dict.pb.h"
#include "price.h"
#include "calc_score.h"
#include "feedas_dict.h"
#include "feedas_utils.h"

namespace feed {
namespace feedas {
using im::remix::QueryContext;

static const uint32_t device_brand_id_default = 10;

char BES_BRAND_SORT_RATIO_SUPPORT[] = "bes_brand_sort_ratio_support";
bool search_brand_sort_ratio(const uint32_t& cmatch, const uint32_t& userid, const uint32_t& device_brand_id,
                 const feed::feedas::new_dict::z::BesBrandSortRatioSupport::V*& res_dict_ptr, float& bid_ratio) {
    if ((res_dict_ptr = BesBrandSortRatioSupport::seek(
            cmatch, userid, device_brand_id)) != NULL) {
        bid_ratio *= res_dict_ptr->adv_bid_ratio();
        CDEBUG_LOG("set brand_bid_ratio is [%f] bid_ratio is [%f]", 
                    res_dict_ptr->adv_bid_ratio(),
                    bid_ratio);
        return true;
    }
    return false;
}

// 针对bes流量的明示单选广告, 由于需要跳过user_smart_bid, 必须将bid_ratio = 1.0
int bes_danxuan_init_bid_ratio(
    QueryContext* q_ctx,
    const PluginParams* params,
    iterator& iter) {
    
    CHECK_STAT((q_ctx != NULL && params != NULL), -1, "q_ctx or params is null");
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    advt_data_t* adv = *iter;

    // 对于cpc和ocpc_level_first广告，将bid_ratio=1.0, 对齐后面的minbid过滤逻辑
    int need_initialize_bid_ratio = 0;
    {
        // 本功能对cpc广告生效
        if (adv->bid_type == CPC_BID_TYPE) {
            need_initialize_bid_ratio = 1;
            CDEBUG_LOG("mingshi_danxuan_adv[%lu] is cpc adv, initialize bid_ratio",
                    adv->idea_id);
        }
        // 本功能对ocpc第一阶段广告生效
        if (adv->bid_type == OCPC_BID_TYPE && adv->ocpc_level == OCPC_FIRST_LEVEL) {
            need_initialize_bid_ratio = 1;
            CDEBUG_LOG("mingshi_danxuan_adv[%lu] is ocpc_level_first adv, initialize bid_ratio",
                    adv->idea_id);
        }
        // 后续如果有其他广告类型需要将bid_ratio初始化为1.0, 可以在这块添加
    }
    if (need_initialize_bid_ratio) {
        adv->bid_ratio = 1.0;
    }
    return 0;
}

char TAG_SCORE_DICT[] = "tag_score_dict";
char USER_SOURCE_SCORE_DICT[] = "user_source_score_dict";
float get_tag_usersource_discount_ratio(QueryContext* q_ctx, 
        uint32_t bid_type, uint32_t & discount_type) {
    const feed::feedas::new_dict::z::TagScoreDict::V* tag_score_ptr = NULL;
    const feed::feedas::new_dict::z::UserSourceScoreDict::V* user_source_score_ptr = NULL;
    float adjust_ratio = 1.0;
    if (TD(q_ctx).cuid_tag > 0
            && (tag_score_ptr = TagScoreDict::seek(
                TD(q_ctx).cuid_tag)) != NULL) {
        if (g_switches_on(enable_user_source_to_asplog)) {
            discount_type = DISCOUNT_TYPE_TAG;
        }
        if (CPC_BID_TYPE == bid_type) {
            adjust_ratio = tag_score_ptr->cpc_score();
            CDEBUG_LOG("get the cuid_tag[%u] 's cpc_score:[%.2f] success", 
                    TD(q_ctx).cuid_tag, tag_score_ptr->cpc_score());
        } else if (OCPC_BID_TYPE == bid_type) {
            adjust_ratio = tag_score_ptr->ocpc_score();
            CDEBUG_LOG("get the cuid_tag[%u] 's ocpc_score:[%.2f] success", 
                    TD(q_ctx).cuid_tag, tag_score_ptr->ocpc_score());
        }
    } else {
        if ((user_source_score_ptr = UserSourceScoreDict::seek(
                    TD(q_ctx).user_source)) != NULL) {
            if (g_switches_on(enable_user_source_to_asplog)) {
                discount_type = DISCOUNT_TYPE_USER_SOURCE;
            }
            if (CPC_BID_TYPE == bid_type) {
                adjust_ratio = user_source_score_ptr->cpc_score();
                CDEBUG_LOG("get the user_source[%s] 's cpc_score:[%.2f] success", 
                        TD(q_ctx).user_source, user_source_score_ptr->cpc_score());
            } else if (OCPC_BID_TYPE == bid_type){
                adjust_ratio = user_source_score_ptr->ocpc_score();
                CDEBUG_LOG("get the user_source[%s] 's ocpc_score:[%.2f] success", 
                        TD(q_ctx).user_source, user_source_score_ptr->ocpc_score());
            }
        }
    }
    CDEBUG_LOG("get the discount_type is [%u]", discount_type);

    return adjust_ratio;
}

// 候选队列bid、obid、反馈系数、cpm等的监控
int bid_and_coe_monitor(
        advt_data_t* adv,
        QueryContext* q_ctx) {
    CHECK_STAT((adv != NULL), -1, "adv is null");
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");

    ThreadData& td = TD(q_ctx);
    std::string monitor_name = "candidate_indicators";
    double cpm = 0.0;
    if (adv->bid_type == CPC_BID_TYPE
            || (adv->bid_type == OCPC_BID_TYPE 
            && adv->ocpc_level == OCPC_FIRST_LEVEL)) { // 对于cpc或者ocpc一阶段，监控bid
        ubmonitor::monitor_record_general_value(q_ctx, adv->bid * 1.0, 
                "candidate_ad_bid", monitor_name.c_str());
        td.candidate_bid.emplace_back(adv->bid);
        cpm = adv->pricesort_q * adv->bid;
    } else if (adv->bid_type == OCPC_BID_TYPE
            && adv->ocpc_level == OCPC_SECOND_LEVEL
            && adv->ocpm_level == NO_OCPM_LEVEL) { // 对于ocpc二阶段，监控obid 及反馈系数
        ubmonitor::monitor_record_general_value(q_ctx, adv->reach_adjust_coe, 
                "candidate_ad_reach_adjust_coe", monitor_name.c_str());
        ubmonitor::monitor_record_general_value(q_ctx, adv->ocpc_bid * 1.0, 
                "candidate_ad_ocpc_bid", monitor_name.c_str());
        cpm = adv->pricesort_q * adv->ocpc_bid;
        td.candidate_obid.emplace_back(adv->ocpc_bid);
        td.candidate_reach_adjust_coe.emplace_back(adv->reach_adjust_coe);
    } else if (adv->bid_type == CPM_BID_TYPE 
            && adv->ocpm_level != FROM_OCPC_SECOND_LEVEL) {
        cpm = adv->bid * (Q_FACTOR / 10000);
    }
    ubmonitor::monitor_record_general_value(q_ctx, cpm, "candidate_ad_cpm", monitor_name.c_str());
    td.candidate_cpm.emplace_back(cpm);
    return 0;
}

char CPC_HOUR_BID_RATIO_DICT[] = "cpc_hour_bid_ratio_dict";
bool get_cpc_hour_bid_ratio(QueryContext* q_ctx, advt_data_t* adv) {
    time_t t = TD(q_ctx).feedas_cur_time;
    struct tm _tm;
    struct tm *time_info = (g_switches_on(use_localtime_r) ? localtime_r(&t, &_tm) : localtime(&t));
    if (time_info == NULL) {
        return false;
    }

    int32_t cur_hour = time_info->tm_hour;
    const feed::feedas::new_dict::z::CpcHourBidRatioDict::V* cpc_hour_bid_ratio_dict_ptr = NULL;
    bool hint_flag = false;

    if ((cpc_hour_bid_ratio_dict_ptr = CpcHourBidRatioDict::seek
            (USERID_DIM, adv->user_id, cur_hour)) != NULL) {
        hint_flag = true;
    } else if ((cpc_hour_bid_ratio_dict_ptr = CpcHourBidRatioDict::seek
            (USERID_DIM, adv->user_id, -1)) != NULL) {
        hint_flag = true;
    }

    if (hint_flag && cpc_hour_bid_ratio_dict_ptr != NULL) {
        adv->cpc_hour_bid_ratio = cpc_hour_bid_ratio_dict_ptr->value();
    }

    CDEBUG_LOG("ideaid[%lu], userid[%u], cur_hour[%d], cpc_hour_bid_ratio[%f], hint_flag[%u]",
               adv->idea_id, adv->user_id, cur_hour, adv->cpc_hour_bid_ratio, hint_flag);
    return hint_flag;
}

extern char DEEPLINK_FIRST_INTERACTIVE_USER_DICT[];
bool get_deeplink_hour_show_bid_ratio(QueryContext* q_ctx, advt_data_t* adv, 
        float& deeplink_hour_bid_ratio, float& deeplink_show_bid_ratio) {
    UserCenterProcessQueryCtx* uc_ctx = 
        dynamic_cast<UserCenterProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, UserCenterProcessModule));
    if (q_ctx == NULL || adv == NULL || uc_ctx == NULL) {
        return false;
    }
    if (DeeplinkFirstInteractiveUserDict::seek(adv->user_id) != NULL) {
        //小时维度bid_ratio调整
        time_t t = TD(q_ctx).feedas_cur_time;
        struct tm _tm;
        struct tm *time_info = (g_switches_on(use_localtime_r) ? localtime_r(&t, &_tm) : localtime(&t));
        if (time_info == NULL) {
            return false;
        }
        int32_t cur_hour = time_info->tm_hour;
        bool hint_flag = false;
        const feed::feedas::new_dict::z::CpcHourBidRatioDict::V* cpc_hour_bid_ratio_dict_ptr = NULL;
        if ((cpc_hour_bid_ratio_dict_ptr = 
                CpcHourBidRatioDict::seek(USERID_DIM, adv->user_id, cur_hour)) != NULL) {
            hint_flag = true;
        } else if ((cpc_hour_bid_ratio_dict_ptr = 
                CpcHourBidRatioDict::seek(USERID_DIM, adv->user_id, -1)) != NULL) {
            hint_flag = true;
        }
        if (hint_flag && cpc_hour_bid_ratio_dict_ptr != NULL) {
            deeplink_hour_bid_ratio = cpc_hour_bid_ratio_dict_ptr->value();
            CDEBUG_LOG("adv[%u] deeplink_hour_bid_ratio[%.2f]", adv->user_id, deeplink_hour_bid_ratio);
        }

        //根据当天展现次数控制bid_ratio
        std::map<std::string, uint32_t>& _deeplink_app_interactive_map = 
                uc_ctx->get_deeplink_app_interactive_map();
        std::map<std::string, std::pair<uint32_t, uint32_t>>& dlink_app_interactive_map_new = 
                uc_ctx->get_deeplink_app_interactive_map_new();
        uint32_t deeplink_cur_day_eshows_thr = PD()->global_params_conf->deeplink_cur_day_eshows_thr();
        auto* deeplink_user_app_map_ptr = DeeplinkFirstInteractiveUserDict::seek(adv->user_id);
        if (deeplink_user_app_map_ptr != NULL) {
            const std::string& app_pkg = deeplink_user_app_map_ptr->app_pkg().c_str();
            uint32_t deeplink_cur_day_eshows_num = 0;
            uint32_t deeplink_cur_day_clk_num = 0;
            if (g_switches_on(deeplink_first_interactive_add_clk_control) &&
                    dlink_app_interactive_map_new.find(app_pkg.c_str()) != dlink_app_interactive_map_new.end()) {
                deeplink_cur_day_eshows_num = dlink_app_interactive_map_new[app_pkg.c_str()].first;
                deeplink_cur_day_clk_num = dlink_app_interactive_map_new[app_pkg.c_str()].second;
                CDEBUG_LOG("app_pkg[%s] deeplink_cur_day_eshows_num[%u] clk_num[%u]",
                        app_pkg.c_str(), deeplink_cur_day_eshows_num, deeplink_cur_day_clk_num);
            } else {
                if (_deeplink_app_interactive_map.find(app_pkg.c_str()) != _deeplink_app_interactive_map.end()) {
                    deeplink_cur_day_eshows_num = _deeplink_app_interactive_map[app_pkg.c_str()];
                    CDEBUG_LOG("app_pkg[%s] deeplink_cur_day_eshows_num[%u] deeplink_cur_day_eshows_thr[%u]",
                            app_pkg.c_str(), deeplink_cur_day_eshows_num, deeplink_cur_day_eshows_thr);
                }
            }
            if (deeplink_cur_day_eshows_num < deeplink_cur_day_eshows_thr) {
                if (g_switches_on(deeplink_first_interactive_add_clk_control)) {
                    if (deeplink_cur_day_clk_num < 1) {
                        deeplink_show_bid_ratio = PD()->global_params_conf->deeplink_show_bid_ratio();
                        CDEBUG_LOG("adv[%u] app_pkg[%s] show_bid_ratio[%.2f]",
                                adv->user_id, app_pkg.c_str(), deeplink_show_bid_ratio);
                    } else {
                        deeplink_show_bid_ratio = PD()->global_params_conf->deeplink_clk_bid_ratio();
                        CDEBUG_LOG("adv[%u] app_pkg[%s] clk_bid_ratio[%.2f]",
                                adv->user_id, app_pkg.c_str(), deeplink_show_bid_ratio);
                    }
                } else {
                    deeplink_show_bid_ratio = PD()->global_params_conf->deeplink_show_bid_ratio();
                    CDEBUG_LOG("adv[%u] app_pkg[%s] found deeplink_show_bid_ratio[%.2f]",
                            adv->user_id, app_pkg.c_str(), deeplink_show_bid_ratio);
                }
            }
        }
    }
    return true;
}

float get_place_bid_ratio(QueryContext* q_ctx, const PluginParams* params) {
    float place_ocpc_bid_ratio = 1.0;
    const char* placeid = TD(q_ctx).aspreq_data.place_id;
    if (params->has_bid_ratio_adjust_placeids() && !params->bid_ratio_adjust_placeids().empty()
            && is_string_in_config(params->bid_ratio_adjust_placeids(), placeid)) {
        CDEBUG_LOG("placeid[%s] need adjust bid ratio", placeid);
        for (size_t param_idx = 0; param_idx < params->place_bid_ratio_params_size(); ++param_idx) {
            const PlaceidBidRatioParams& place_bid_ratio_param = params->place_bid_ratio_params(param_idx);
            if (is_string_in_config(place_bid_ratio_param.placeids(), placeid)) {
                place_ocpc_bid_ratio = place_bid_ratio_param.place_bid_ratio();
                break;
            }
        }
        place_ocpc_bid_ratio = place_ocpc_bid_ratio > 1e-6 ? place_ocpc_bid_ratio : 1.0;
    }
    return place_ocpc_bid_ratio;
}

int user_smart_bid(
    QueryContext* q_ctx,
    uint64_t gid,
    const PluginParams* params,
    adv_list_t* advlist,
    void* extra_params, int run_level)
{
    CHECK_STAT((advlist != NULL && params != NULL),
            -1, "advlist or params is null");

    float place_bid_ratio = 1.0;
    if (g_switches_on(enable_adjust_bid_ratio_by_placeid)) {
        place_bid_ratio = get_place_bid_ratio(q_ctx, params);
    }

    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
        advt_data_t* adv = *iter;
        bid_and_coe_monitor(adv, q_ctx);
        
        if ((!g_switches_on(cpm_use_bid_ratio)) && adv->bid_type == CPM_BID_TYPE) {
            CDEBUG_LOG("cpm_adv[%lu] no need user_smart_bid", adv->idea_id);
            continue;
        }

        if ((g_switches_on(ecpc_mt_bid_control) && adv->ocpc_click_mode == OCPC_CLICK_MODE_MT) || 
            (g_switches_on(ecpc_at_bid_control) && adv->ocpc_click_mode == OCPC_CLICK_MODE_AT)) {
            CDEBUG_LOG("ecpc_adv[%lu] no need user_smart_bid", adv->idea_id);
            continue;
        }
        if (g_switches_on(mingshi_danxuan_skip_bid_discount) && adv->ad_lib_src == 4) {
            CDEBUG_LOG("mingshi_danxuan_adv[%lu] no need user_smart_bid", 
                    adv->idea_id);
            CDEBUG_LOG("before adjust mingshi_danxuan_adv[%lu] bid_ratio[%f] bid[%u]", 
                     adv->idea_id, adv->bid_ratio, adv->bid());
            // 针对bes流量的明示单选广告, 由于需要跳过user_smart_bid, 必须将bid_ratio = 1.0
            bes_danxuan_init_bid_ratio(q_ctx, params, iter);
            CDEBUG_LOG("after adjust mingshi_danxuan_adv[%lu] bid_ratio[%f] bid[%u]", 
                adv->idea_id, adv->bid_ratio, adv->bid());
            continue;
        }

        if (g_switches_on(enable_src_bid_ratio) || params->is_set_src_bid_ratio()) {
            // 分src_id配置bid_ratio
            float ori_bid_ratio = adv->bid_ratio;
            CDEBUG_LOG("adv[%lu] original bid_ratio[%f]", adv->idea_id, adv->bid_ratio);
            adv->bid_ratio = (params->bid_ratio() <= 1e-6) ? ori_bid_ratio : params->bid_ratio() * ori_bid_ratio;
            CDEBUG_LOG("adv[%lu] change bid_ratio with src_bid_ratio[%f]", 
                    adv->idea_id, adv->bid_ratio);
        }
        if (g_switches_on(os_ocpc_cpc_discount) && params->is_set_os_bid_ratio()) {
            // 分os配置bid_ratio
            if (TD(q_ctx).aspreq_data.os_id == MOB_OS_ID_ANDROID){
                if (params->has_android_bid_ratio() && params->android_bid_ratio() > 1e-6){
                    adv->bid_ratio = params->android_bid_ratio();
                    CDEBUG_LOG("adv ideaid[%ld] set bid_ratio_android[%0.3f]", adv->idea_id, adv->bid_ratio);
                }
            }
            else if (TD(q_ctx).aspreq_data.os_id == MOB_OS_ID_IPHONE){
                if (params->has_ios_bid_ratio() && params->ios_bid_ratio() > 1e-6){
                    adv->bid_ratio = params->ios_bid_ratio();
                    CDEBUG_LOG("adv ideaid[%ld] set bid_ratio_iso[%0.3f]", adv->idea_id, adv->bid_ratio);
                }
            }
            else if (params->has_other_os_bid_ratio() && params->other_os_bid_ratio() > 1e-6 ){
                adv->bid_ratio = params->other_os_bid_ratio();
                CDEBUG_LOG("adv ideaid[%ld] set bid_ratio_other_os[%0.3f]", adv->idea_id, adv->bid_ratio);
            }
        }

        if (g_switches_on(src_mt_bid_ratio_adjust)) {
            //adjust bid_ratio by src_id and mt
            float ori_bid_ratio = adv->bid_ratio;
            CDEBUG_LOG("adv[%lu] original bid_ratio[%f], src_id[%u]", adv->idea_id, adv->bid_ratio, adv->src_id);
            uint32_t src_id = 0;
            //使用run_level来获取srcid,插件能在gid和多广告位队列两种级别自适应
            src_id = get_src_by_run_level(q_ctx, gid, run_level);

            CDEBUG_LOG("adv[%lu] src_id[%u]", adv->idea_id, src_id);
            const MtInfoDesc* mt_info_desc = PD()->get_src_mt_info_desc(src_id, adv->mt_id);

            if (mt_info_desc && mt_info_desc->src_mt_bid_ratio() > 1e-6) {
                adv->bid_ratio = mt_info_desc->src_mt_bid_ratio() * ori_bid_ratio;
                CDEBUG_LOG("adv[%lu] change bid_ratio with src_mt_bid_ratio[%f]", 
                        adv->idea_id, adv->bid_ratio);
            }
        }

        if (g_switches_on(src_mt_form_prepose_ratio_adjust)) {
            float ori_bid_ratio = adv->bid_ratio;
            CDEBUG_LOG("adv[%lu] original bid_ratio[%f], src_id[%u]", adv->idea_id, adv->bid_ratio, adv->src_id);
            uint32_t src_id = 0;
            //使用run_level来获取srcid,插件能在gid和多广告位队列两种级别自适应
            src_id = get_src_by_run_level(q_ctx, gid, run_level);

            CDEBUG_LOG("adv[%lu] src_id[%u]", adv->idea_id, src_id);

            for (uint32_t i = 0; i < adv->adrest_newstyle_list.size(); i++) {
                const NewstyleDesc* newstyle_mt_info_desc = PD()->get_src_mt_newstyle_info_desc(src_id, adv->mt_id, adv->adrest_newstyle_list[i].newstyle_id);

                if (newstyle_mt_info_desc && newstyle_mt_info_desc->w() > 1e-6) {
                    adv->bid_ratio = newstyle_mt_info_desc->w() * ori_bid_ratio + newstyle_mt_info_desc->b();
                    CDEBUG_LOG("adv[%lu] change bid_ratio with src_mt_form_prepose_ratio_adjust[%f]", 
                            adv->idea_id, adv->bid_ratio);
                }
            }
        }

        if (adv->is_program_idea || (g_switches_on(prog_super_framework) && adv->is_prog_adv)) {
            //bid_ratio的调整，在新框架会自动失效，如果要加上，需要用is_prog_adv识别新程序化创意广告
            uint32_t src_id = 0;
            //使用run_level来获取srcid,插件能在gid和多广告位队列两种级别自适应
            src_id = get_src_by_run_level(q_ctx, gid, run_level);
            const SrcParamsDesc* src_params_desc = PD()->get_src_params_desc(src_id);
            if (src_params_desc) {
                float prog_ad_bid_ratio = src_params_desc->prog_ad_bid_ratio();
                adv->bid_ratio = (prog_ad_bid_ratio <= 1e-6) ? \
                    adv->bid_ratio : adv->bid_ratio * prog_ad_bid_ratio;
                CDEBUG_LOG("adv ideaid[%lu] update bid_ratio[%0.2f] by mul prog_ad_bid_ratio[%0.2f]",
                                                    adv->idea_id, adv->bid_ratio, prog_ad_bid_ratio);
            }
        }
       
        if (g_switches_on(rotation_mt_adv_bid_ratio) && adv->is_trans_to_rotation_mt_adv) {
            adv->bid_ratio = adv->bid_ratio * adv->rotation_mt_adv_bid_ratio;
            CDEBUG_LOG("adv[%lu] change bid_ratio[%.3f] with rotation_mt_adv_bid_ratio[%.3f]",
                            adv->idea_id, adv->bid_ratio, adv->rotation_mt_adv_bid_ratio);
        }

        if (params->enable_virtual_mt_smart_bid()) {
            if (adv->virtual_mt_ids.size() > 0){
                if (adv->virtual_mt_bid_ratio > 1e-6) { 
                        adv->bid_ratio = adv->bid_ratio * adv->virtual_mt_bid_ratio;
                }
                CDEBUG_LOG("adv[%lu] change bid_ratio[%f] with virtual_mt_bid_ratio[%f]", 
                        adv->idea_id, adv->bid_ratio, adv->virtual_mt_bid_ratio);
            } else {
                if (adv->not_virtual_mt_bid_ratio > 1e-6) {
                    adv->bid_ratio = adv->bid_ratio * adv->not_virtual_mt_bid_ratio;
                }
                CDEBUG_LOG("adv[%lu] change bid_ratio[%f] with not_virtual_mt_bid_ratio[%f]", 
                        adv->idea_id, adv->bid_ratio, adv->not_virtual_mt_bid_ratio);
            }
                
        }
        
        // ocpc跳过smartbid逻辑
        if (adv->bid_type == OCPC_BID_TYPE && adv->ocpc_level == OCPC_SECOND_LEVEL) {
            CDEBUG_LOG("adv unitid[%lu] hit ocpc, no need user_smart_bid adjust", adv->unit_id);
            continue;
        }

        if (g_switches_on(enable_cuid_tag_and_user_source) 
                && 1 == params->is_adjust_cpc_bid_by_tag_or_usersource()) {
            adv->tag_usersource_cpc_discount_ratio = 
                get_tag_usersource_discount_ratio(q_ctx, CPC_BID_TYPE,
                        adv->tag_usersource_discount_type);
            CDEBUG_LOG("the cpc_score:[%.2f]", adv->tag_usersource_cpc_discount_ratio);
            CDEBUG_LOG("the cpc discount_type:[%u]", adv->tag_usersource_discount_type);
            adv->bid_ratio = adv->bid_ratio * adv->tag_usersource_cpc_discount_ratio;
        }

        if (g_switches_on(enable_cpc_hour_bid_ratio) && get_cpc_hour_bid_ratio(q_ctx, adv)) {
            adv->bid_ratio = adv->bid_ratio * adv->cpc_hour_bid_ratio;
            CDEBUG_LOG("adv[%lu] change bid_ratio[%f] with cpc_hour_bid_ratio[%f]",
                             adv->idea_id, adv->bid_ratio, adv->cpc_hour_bid_ratio);
        }

        // adjust bid_ratio by placeid
        if (g_switches_on(enable_adjust_bid_ratio_by_placeid)) {
            CDEBUG_LOG("before place_bid_ratio_adjust: placeid[%s] adv->bid_ratio[%0.2f]",
                             TD(q_ctx).aspreq_data.place_id, adv->bid_ratio);
            adv->bid_ratio = adv->bid_ratio * place_bid_ratio;
            CDEBUG_LOG("after place_bid_ratio_adjust: placeid[%s] place_bid_ratio[%0.2f] adv->bid_ratio[%0.2f]",
                             TD(q_ctx).aspreq_data.place_id, place_bid_ratio, adv->bid_ratio);
        }

        //cpm adv use bid ratio,then compute pricesort score again
        if (g_switches_on(cpm_use_bid_ratio) && adv->bid_type == CPM_BID_TYPE) {
            adv->bid = static_cast<uint32_t>(adv->bid * adv->bid_ratio);
            adv->pricesort_score = static_cast<uint64_t>(adv->bid * (Q_FACTOR / 10000));
            adv->multarget_pricesort_score = static_cast<double>(adv->bid * (Q_FACTOR / 10000) - adv->ue_loss);
            CDEBUG_LOG("cpm_adv, ideaid[%lu], bid_ratio[%f], bid[%u], pricesort_score[%lu], ue_loss[%0.1f], multarget_pricesort_score[%0.1f]",
                        adv->idea_id, adv->bid_ratio, adv->bid(), adv->pricesort_score, adv->ue_loss, adv->multarget_pricesort_score);
        } else {
            adv->bid = (uint32_t)(adv->ori_bid * adv->bid_ratio);
            adv->pricesort_score = adv->pricesort_q * adv->bid;
            adv->multarget_pricesort_score = adv->pricesort_q * adv->bid - adv->ue_loss;
            CDEBUG_LOG("ideaid[%lu],ue_loss[%0.1f],multarget_pricesort_score[%0.1f]",
                adv->idea_id, adv->ue_loss, adv->multarget_pricesort_score);
            CDEBUG_LOG("adv[%lu], bid_ratio[%f], ori_bid[%u], bid[%u], pricesort_score[%lu]",
                        adv->idea_id, adv->bid_ratio, adv->ori_bid, adv->bid(), adv->pricesort_score);
        }

    }
    return 0;
}

bool get_convq_bid_ratio(advt_data_t* adv, const PluginParams* params, float &bid_ratio) {
    if (adv->avg_wconvq <= 0 || adv->wconvq <= 0) {
        CDEBUG_LOG("convq or avg_convq error!");
        return false;
    }
    float diff = (float)(adv->wconvq) / adv->avg_wconvq;
    // 根据参数,计算调价曲线
    // 默认调整曲线的拐点,即convq == avg_convq时不调整
    float x1 = 1.0;
    float y1 = 1.0;    
    float x2 = 0.0;
    float y2 = 0.0;
    // convq大于均值和小于均值,使用不同曲线调整
    if (diff > 1.0) {
        if (g_switches_on(ocpc_click) && g_switches_on(ocpc_click_mt) && 
            adv->ocpc_click_mode == OCPC_CLICK_MODE_MT) {

            x2 = params->mt_convq_diff_max();
            y2 = params->mt_convq_bid_ratio_max();
        } else {
            x2 = params->convq_diff_max();
            y2 = params->convq_bid_ratio_max();
        }
        if (abs(x2 - x1) < DIFF_MIN) {
            bid_ratio = y2;
            CDEBUG_LOG("d_max[%f], r_max[%f], diff[%f], bid_ratio[%f]",
                            x2, y2, diff, bid_ratio);
        } else {
            bid_ratio = y1 + (diff - x1) * (y2 - y1) / (x2 - x1);
            CDEBUG_LOG("d_max[%f], r_max[%f], diff[%f], bid_ratio[%f]",
                            x2, y2, diff, bid_ratio);
        }
        if (bid_ratio > y2) {
            bid_ratio = y2;
            CDEBUG_LOG("d_max[%f], r_max[%f], diff[%f], bid_ratio[%f]",
                            x2, y2, diff, bid_ratio);
        }
    } else {
        if (g_switches_on(ocpc_click) && g_switches_on(ocpc_click_mt) && 
            adv->ocpc_click_mode == OCPC_CLICK_MODE_MT) {

            x2 = params->mt_convq_diff_min();
            y2 = params->mt_convq_bid_ratio_min();
        } else {
            x2 = params->convq_diff_min();
            y2 = params->convq_bid_ratio_min();
        }
        if (abs(x2 - x1) < DIFF_MIN) {
            bid_ratio = y2;
            CDEBUG_LOG("d_min[%f], r_min[%f], diff[%f], bid_ratio[%f]",
                            x2, y2, diff, bid_ratio);
        } else {
            bid_ratio = y1 + (diff - x1) * (y2 - y1) / (x2 - x1);
            CDEBUG_LOG("d_min[%f], r_min[%f], diff[%f], bid_ratio[%f]",
                            x2, y2, diff, bid_ratio);
        }
        if (bid_ratio < y2) {
            bid_ratio = y2;
            CDEBUG_LOG("d_min[%f], r_min[%f], diff[%f], bid_ratio[%f]",
                            x2, y2, diff, bid_ratio);
        }
    }
    return true;
}

int convq_smart_bid(
    QueryContext* q_ctx,
    uint64_t gid,
    const PluginParams* params,
    adv_list_t* advlist,
    void* extra_params, int run_level)
{
    CHECK_STAT((advlist != NULL && params != NULL),
            -1, "advlist or params is null");
    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
        advt_data_t* adv = *iter;

        if (g_switches_on(ocpc_click)) {
            if (adv->ocpc_click_mode != OCPC_CLICK_MODE_MT &&
                adv->ocpc_click_mode != OCPC_CLICK_MODE_AT) {
                continue;
            }
        } else {
            if (adv->is_ocpc_click_bid != 1) {
                CDEBUG_LOG("adv[%lu] no need convq_smart_bid", adv->idea_id);
                continue;
            }
        }

       //获取当前广告的调价系数
        float bid_ratio = 1.0;
        bool res = get_convq_bid_ratio(adv, params, bid_ratio);
        if (!res) {
            CDEBUG_LOG("adv[%lu] no need convq_bid_adjust", adv->idea_id);
            bid_ratio = 1.0;
            CDEBUG_LOG("wconvq is zero bid_ratio[%f]", bid_ratio);
        }
        CDEBUG_LOG("adv[%lu] convq[%u], avg_wconvq[%u], convq_bid_ratio[%f]", 
                    adv->idea_id, adv->wconvq, adv->avg_wconvq, bid_ratio);
        adv->convq_bid_ratio = bid_ratio;
        if ((g_switches_on(ecpc_mt_bid_control) && adv->ocpc_click_mode == OCPC_CLICK_MODE_MT) || 
            (g_switches_on(ecpc_at_bid_control) && adv->ocpc_click_mode == OCPC_CLICK_MODE_AT)) {
            adv->ecpc_bid_ratio = params->ecpc_bid_ratio();
            adv->bid = (uint32_t)(adv->ecpc_bid_ratio * adv->ori_bid * adv->convq_bid_ratio);
            CDEBUG_LOG("adv[%lu] ecpc_bid_ratio[%f], ori_bid[%u], convq_bid_ratio[%f], bid[%u]",
                adv->idea_id, adv->ecpc_bid_ratio, adv->ori_bid, adv->convq_bid_ratio, adv->bid());
        } else {
            adv->bid = (uint32_t)(adv->bid * adv->convq_bid_ratio);
        }
        adv->ocpc_click_mt_cut_price_bid = (uint32_t)(adv->ori_bid * adv->convq_bid_ratio);
        adv->pricesort_score = adv->pricesort_q * adv->bid;
        adv->multarget_pricesort_score = adv->pricesort_q * adv->bid - adv->ue_loss;
        CDEBUG_LOG("adv[%lu], convq_bid_ratio[%f], ori_bid[%u], bid[%u], "
            "pricesort_score[%lu] multarget_pricesort_score[%f] ocpc_click_mt_cut_price_bid[%u]",  
            adv->idea_id, adv->convq_bid_ratio, adv->ori_bid, adv->bid(),
            adv->pricesort_score, adv->multarget_pricesort_score, adv->ocpc_click_mt_cut_price_bid);
    }
    return 0;
}

int roiq_smart_bid(
    QueryContext* q_ctx,
    uint64_t gid,
    const PluginParams* params,
    adv_list_t* advlist,
    void* extra_params, int run_level)
{
    CHECK_STAT((advlist != NULL && params != NULL),
            -1, "advlist or params is null");
    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
        advt_data_t* adv = *iter;
        if (adv->bid_type == CPM_BID_TYPE) {
            CDEBUG_LOG("cpm_adv[%lu] no need roiq_smart_bid", adv->idea_id);
            continue;
        }

        if ((g_switches_on(ecpc_mt_bid_control) && adv->ocpc_click_mode == OCPC_CLICK_MODE_MT) || 
            (g_switches_on(ecpc_at_bid_control) && adv->ocpc_click_mode == OCPC_CLICK_MODE_AT)) {
            CDEBUG_LOG("ecpc_adv[%lu] no need roiq_smart_bid", adv->idea_id);
            continue;
        }
        // ocpc跳过smartbid逻辑
        if (adv->bid_type == OCPC_BID_TYPE && adv->ocpc_level == OCPC_SECOND_LEVEL) {
            CDEBUG_LOG("adv unitid[%lu] hit ocpc, no need roiq_smart_bid adjust", adv->unit_id);
            continue;
        }
       //获取当前广告的调价系数
        float bid_ratio = 1.0;
        bool res = get_bid_ratio(adv, params, bid_ratio);
        if (!res) {
            CDEBUG_LOG("adv[%lu] no need roiq_bid_adjust", adv->idea_id);
            continue;    
        }
        CDEBUG_LOG("roiq[%u], avg_roiq[%u], roiq_bid_ratio[%f]", 
                    adv->roiq, adv->avg_roiq, bid_ratio);
        adv->roiq_bid_ratio = bid_ratio;
        if (adv->avg_roiq != 0) {
            adv->bid = (uint32_t)(adv->bid * adv->roiq_bid_ratio);
            adv->pricesort_score = adv->pricesort_q * adv->bid;
            CDEBUG_LOG("adv[%lu], roiq_bid_ratio[%f], ori_bid[%u], bid[%u], " 
                    "pricesort_score[%lu]", adv->idea_id, adv->roiq_bid_ratio,
                    adv->ori_bid, adv->bid(), adv->pricesort_score);
        }
    }
    return 0;
}
bool get_bid_ratio(advt_data_t* adv, const PluginParams* params, float &bid_ratio) {
    if (adv->avg_roiq <= 0 || adv->roiq <= 0) {
        CDEBUG_LOG("roiq or avg_roiq error!");
        return false;
    }
    float diff = (float)(adv->roiq) / adv->avg_roiq;
    // 根据参数,计算调价曲线
    // 默认调整曲线的拐点,即roiq == avg_roiq时不调整
    float x1 = 1.0;
    float y1 = 1.0;    
    float x2 = 0.0;
    float y2 = 0.0;
    // roiq大于均值和小于均值,使用不同曲线调整
    if (diff > 1.0) {
        x2 = params->roiq_diff_max();
        y2 = params->bid_ratio_max();
        if (abs(x2 - x1) < DIFF_MIN) {
            bid_ratio = params->bid_ratio_max();
            CDEBUG_LOG("d_max[%f], r_max[%f], diff[%f], bid_ratio[%f]",
                            x2, y2, diff, bid_ratio);
        } else {
            bid_ratio = y1 + (diff - x1) * (y2 - y1) / (x2 - x1);
            CDEBUG_LOG("d_max[%f], r_max[%f], diff[%f], bid_ratio[%f]",
                            x2, y2, diff, bid_ratio);
        }
        if (bid_ratio > params->bid_ratio_max()) {
            bid_ratio = params->bid_ratio_max();
            CDEBUG_LOG("d_max[%f], r_max[%f], diff[%f], bid_ratio[%f]",
                            x2, y2, diff, bid_ratio);
        }
    } else {
        x2 = params->roiq_diff_min();
        y2 = params->bid_ratio_min();
        if (abs(x2 - x1) < DIFF_MIN) {
            bid_ratio = params->bid_ratio_min();
            CDEBUG_LOG("d_min[%f], r_min[%f], diff[%f], bid_ratio[%f]",
                            x2, y2, diff, bid_ratio);
        } else {
            bid_ratio = y1 + (diff - x1) * (y2 - y1) / (x2 - x1);
            CDEBUG_LOG("d_min[%f], r_min[%f], diff[%f], bid_ratio[%f]",
                            x2, y2, diff, bid_ratio);
        }
        if (bid_ratio < params->bid_ratio_min()) {
            bid_ratio = params->bid_ratio_min();
            CDEBUG_LOG("d_min[%f], r_min[%f], diff[%f], bid_ratio[%f]",
                            x2, y2, diff, bid_ratio);
        }
    }
    return true;
}

bool get_deep_bid_ratio(advt_data_t* adv, const PluginParams* params, float &bid_ratio) {
    if (adv->deep_ocpc_bid == 0) {
        return false;
    }
    const float EPSILON = 1e-6;
    float expect_deep_cvr = (float)(adv->ocpc_bid) * adv->opt_deepcvr_coef / adv->deep_ocpc_bid;
    if (expect_deep_cvr <= EPSILON || adv->deeproiq <= 0) {
        CDEBUG_LOG("expect_deep_cvr or deeproiq error!");
        return false;
    }
    float diff = (float)(adv->deeproiq) / Q_FACTOR / expect_deep_cvr;
    // 根据参数,计算调价曲线
    // 默认调整曲线的拐点,即deeproiq == expect_deep_cvr时不调整
    float x1 = 1.0;
    float y1 = 1.0;
    float x2 = 0.0;
    float y2 = 0.0;
    // deeproiq大于均值和小于均值,使用不同曲线调整
    if (diff > 1.0) {
        x2 = params->deepcvr_diff_max();
        y2 = params->deepcvr_ratio_max();
        if (abs(x2 - x1) < DIFF_MIN) {
            bid_ratio = params->deepcvr_ratio_max();
            CDEBUG_LOG("deepcvr d_max[%f], r_max[%f], diff[%f], bid_ratio[%f]",
                            x2, y2, diff, bid_ratio);
        } else {
            bid_ratio = y1 + (diff - x1) * (y2 - y1) / (x2 - x1);
            CDEBUG_LOG("deepcvr d_max[%f], r_max[%f], diff[%f], bid_ratio[%f]",
                            x2, y2, diff, bid_ratio);
        }
        if (bid_ratio > params->deepcvr_ratio_max()) {
            bid_ratio = params->deepcvr_ratio_max();
            CDEBUG_LOG("deepcvr d_max[%f], r_max[%f], diff[%f], bid_ratio[%f]",
                            x2, y2, diff, bid_ratio);
        }
    } else {
        x2 = params->deepcvr_diff_min();
        y2 = params->deepcvr_ratio_min();
        if (abs(x2 - x1) < DIFF_MIN) {
            bid_ratio = params->deepcvr_ratio_min();
            CDEBUG_LOG("deepcvr d_min[%f], r_min[%f], diff[%f], bid_ratio[%f]",
                            x2, y2, diff, bid_ratio);
        } else {
            bid_ratio = y1 + (diff - x1) * (y2 - y1) / (x2 - x1);
            CDEBUG_LOG("deepcvr d_min[%f], r_min[%f], diff[%f], bid_ratio[%f]",
                            x2, y2, diff, bid_ratio);
        }
        if (bid_ratio < params->deepcvr_ratio_min()) {
            bid_ratio = params->deepcvr_ratio_min();
            CDEBUG_LOG("ddeepcvr _min[%f], r_min[%f], diff[%f], bid_ratio[%f]",
                            x2, y2, diff, bid_ratio);
        }
    }
    return true;
}

bool get_deep_bid_ratio_v2(advt_data_t* adv, float &bid_ratio) {
    if (adv->deep_ocpc_bid == 0) {
        return false;
    }
    const float EPSILON = 1e-6;
    float expect_deep_cvr = (float)(adv->ocpc_bid) * adv->opt_deepcvr_coef / adv->deep_ocpc_bid;
    if (expect_deep_cvr <= EPSILON || adv->deeproiq <= 0) {
        CDEBUG_LOG("expect_deep_cvr or deeproiq error!");
        return false;
    }
    float diff = (float)(adv->deeproiq) / Q_FACTOR / expect_deep_cvr;
    // 根据参数,计算调价曲线
    // 默认调整曲线的拐点,即deeproiq == expect_deep_cvr时不调整
    float x1 = 1.0;
    float y1 = 1.0;
    float x2 = 0.0;
    float y2 = 0.0;
    // deeproiq大于均值和小于均值,使用不同曲线调整
    if (diff > 1.0) {
        x2 = adv->deepcvr_diff_max;
        y2 = adv->deepcvr_ratio_max;
        if (abs(x2 - x1) < DIFF_MIN) {
            bid_ratio = adv->deepcvr_ratio_max;
            CDEBUG_LOG("deepcvr d_max[%f], r_max[%f], diff[%f], bid_ratio[%f]",
                            x2, y2, diff, bid_ratio);
        } else {
            bid_ratio = y1 + (diff - x1) * (y2 - y1) / (x2 - x1);
            CDEBUG_LOG("deepcvr d_max[%f], r_max[%f], diff[%f], bid_ratio[%f]",
                            x2, y2, diff, bid_ratio);
        }
        if (bid_ratio > adv->deepcvr_ratio_max) {
            bid_ratio = adv->deepcvr_ratio_max;
            CDEBUG_LOG("deepcvr d_max[%f], r_max[%f], diff[%f], bid_ratio[%f]",
                            x2, y2, diff, bid_ratio);
        }
    } else {
        x2 = adv->deepcvr_diff_min;
        y2 = adv->deepcvr_ratio_min;
        if (abs(x2 - x1) < DIFF_MIN) {
            bid_ratio = adv->deepcvr_ratio_min;
            CDEBUG_LOG("deepcvr d_min[%f], r_min[%f], diff[%f], bid_ratio[%f]",
                            x2, y2, diff, bid_ratio);
        } else {
            bid_ratio = y1 + (diff - x1) * (y2 - y1) / (x2 - x1);
            CDEBUG_LOG("deepcvr d_min[%f], r_min[%f], diff[%f], bid_ratio[%f]",
                            x2, y2, diff, bid_ratio);
        }
        if (bid_ratio < adv->deepcvr_ratio_min) {
            bid_ratio = adv->deepcvr_ratio_min;
            CDEBUG_LOG("ddeepcvr _min[%f], r_min[%f], diff[%f], bid_ratio[%f]",
                            x2, y2, diff, bid_ratio);
        }
    }
    return true;
}

// FEEDPAYQ 付费类型支持ROI优化，根据客户给出目标roi调价
// ratio_bid = expected_paynum / roi_ratio, roi_ratio为客户给出的目标roi
char FEEDPAYQ_ROI_BID_WEIGHT_DICT[] = "feedpayq_roi_bid_weight_dict";
bool feedpayq_roi_bid(
    QueryContext* q_ctx,
    const PluginParams* params,
    advt_data_t* adv)
{
    CHECK_STAT((adv != NULL && params != NULL && q_ctx != NULL),
            false, "adv or params is null");
    CDEBUG_LOG("adv[%lu] bid_type[%u] ocpc_level[%u] trans_type[%u] use_roi[%u] roi_ratio[%u] "
            "feedpayq_antou_roi_ratio[%u] feedpayq_roi_optimize_mingtou_flag[%u] "
            "feedpayq_roi_optimize_antou_flag[%u]",
        adv->unit_id, adv->bid_type, adv->ocpc_level, adv->trans_type,
            adv->use_roi, adv->roi_ratio, adv->feedpayq_antou_roi_ratio,
            adv->feedpayq_roi_optimize_mingtou_flag, adv->feedpayq_roi_optimize_antou_flag);
    // uniform conditon for antou & mingtou
    if (adv->feedpayq_roi_optimize_mingtou_flag == 0 && adv->feedpayq_roi_optimize_antou_flag == 0) {
        CDEBUG_LOG("adv[%lu] skip feedpayq_roi_bid since both flag is 0", adv->unit_id);
        return false;
    }
    if (g_switches_on(pay_roi_optimize_antou) || g_switches_on(pay_roi_optimize_mingtou)) {
        float feedpayq_roi_bid_ratio_max = PD()->global_params_conf->feedpayq_roi_bid_ratio_max();
        float feedpayq_roi_bid_ratio_min = PD()->global_params_conf->feedpayq_roi_bid_ratio_min();
        CDEBUG_LOG("adv[%lu] feedpayq_roi_bid_ratio_max[%f] feedpayq_roi_bid_ratio_min[%f]",
                adv->unit_id, feedpayq_roi_bid_ratio_max, feedpayq_roi_bid_ratio_min);
        if (feedpayq_roi_bid_ratio_max < 0.0 || feedpayq_roi_bid_ratio_min < 0.0) {
            return false;
        }
        CDEBUG_LOG("adv[%lu] feedpayq[%u]",
                adv->unit_id, adv->feedpayq);
        if (adv->feedpayq <= 0) {
            CDEBUG_LOG("adv[%lu] feedpayq is 0, skip",
                    adv->unit_id);
            return false;
        }
        if ((adv->ocpc_bid == 0 && adv->feedpayq_roi_optimize_mingtou_flag == 1)
            || (adv->deep_ocpc_bid == 0 && adv->feedpayq_roi_optimize_antou_flag == 1)
            || (adv->roi_ratio == 0 && adv->feedpayq_antou_roi_ratio == 0)) {
            return false;
        }
        if (adv->feedpayq_roi_optimize_antou_flag == 1){
            // the roi_ratio from bs is multiplied by 100, so divide by 100 to adjust here
            adv->feedpayq_bid = static_cast<uint32_t>((static_cast<float>(adv->feedpayq) * 100 / Q_FACTOR)
                    / (adv->feedpayq_antou_roi_ratio / 100.0));
            if (g_switches_on(pay_roi_optimize_norm_model)) {
                adv->feedpayq_bid *= 100;
            }
            adv->feedpayq_bid_ratio = (float)adv->feedpayq_bid / adv->deep_ocpc_bid;
        } else if (adv->feedpayq_roi_optimize_mingtou_flag == 1) {
            // the roi_ratio from bs is multiplied by 100, so divide by 100 to adjust here
            adv->feedpayq_bid = static_cast<uint32_t>((static_cast<float>(adv->feedpayq) * 100 / Q_FACTOR)
                    / (adv->roi_ratio / 100.0));
            if (g_switches_on(pay_roi_optimize_norm_model)) {
                adv->feedpayq_bid *= 100;
            }
            adv->feedpayq_bid_ratio = (float)adv->feedpayq_bid / adv->ocpc_bid;
        } else {
            return false;
        }
        CDEBUG_LOG("adv[%lu] feedpayq_bid[%u] feedpayq_bid_ratio[%f] ocpc_bid[%u] bid[%u]",
                adv->unit_id, adv->feedpayq_bid, adv->feedpayq_bid_ratio, adv->ocpc_bid, adv->bid());
        if (adv->feedpayq_bid_ratio > feedpayq_roi_bid_ratio_max) {
            CDEBUG_LOG("adv[%lu] exceeded feedpayq_roi_bid_ratio_max[%f], skip.",
                    adv->unit_id, feedpayq_roi_bid_ratio_max);
            return false;
        } else if (adv->feedpayq_bid_ratio < feedpayq_roi_bid_ratio_min) {
            CDEBUG_LOG("adv[%lu] is lower than feedpayq_roi_bid_ratio_min[%f], skip.",
                    adv->unit_id, feedpayq_roi_bid_ratio_min);
            return false;
        }
        CDEBUG_LOG("feedpayq_roi_bid: adv[%lu] feedpayq[%u] "
                "feedpayq_bid[%u] feedpayq_bid_ratio[%f] "
                "roi_ratio[%u] deep_ocpc_bid[%u] ocpc_bid[%u] bid[%u]",
                adv->unit_id, adv->feedpayq,
                adv->feedpayq_bid, adv->feedpayq_bid_ratio,
                adv->roi_ratio, adv->deep_ocpc_bid, adv->ocpc_bid, adv->bid());
    }
    // set feedpayq roi bid weight
    const feed::feedas::new_dict::z::FeedpayqROIBidWeigthDict::V* feedpayq_roi_bid_weight_dict_ptr = NULL;
    bool hint_flag = false;
    if ((feedpayq_roi_bid_weight_dict_ptr = FeedpayqROIBidWeigthDict::seek(UNITID_DIM, adv->unit_id)) != NULL) {
        hint_flag = true;
    } else if ((feedpayq_roi_bid_weight_dict_ptr = FeedpayqROIBidWeigthDict::seek(PLANID_DIM, adv->plan_id)) != NULL) {
        hint_flag = true;
    } else if ((feedpayq_roi_bid_weight_dict_ptr = FeedpayqROIBidWeigthDict::seek(USERID_DIM, adv->user_id)) != NULL) {
        hint_flag = true;
    }
    if (hint_flag && feedpayq_roi_bid_weight_dict_ptr) {
        adv->feedpayq_roi_bid_weight = feedpayq_roi_bid_weight_dict_ptr->value();
    } else {
        return false;
    }
    adv->feedpayq_roi_bid_flag = 1;
    return true;
}

char LTVQ_ROI_BID_PAYNUM_WEIGHT_DICT[] = "ltvq_roi_bid_paynum_weight_dict";

char PURCHASE_AMOUNT_TRANS_NUM_DICT[] = "purchase_amount_trans_num_dict";
bool store_roi_smart_bid(
    QueryContext* q_ctx,
    uint64_t gid,
    const PluginParams* params,
    advt_data_t* adv,
    void* extra_params, int run_level) 
{
    CHECK_STAT((adv != NULL && params != NULL && q_ctx != NULL),
            false, "adv or params is null");
    CDEBUG_LOG("adv[%lu] bid_type[%u] ocpc_level[%u] trans_type[%u] use_roi[%u] roi_ratio[%u]",
            adv->unit_id, adv->bid_type, adv->ocpc_level, adv->trans_type, 
                adv->use_roi, adv->roi_ratio);
    if (!(g_switches_on(parse_roi_info) && adv->use_roi == 1)) {
        return false;
    }

    if (g_switches_on(cal_roi_bid_by_post_data)) {
        const feed::feedas::new_dict::z::PurchaseAmountTransNumDict::V* purchase_amount_trans_num_dict_ptr = NULL;
        float roi_ocpc_bid_min_ratio = PD()->global_params_conf->roi_ocpc_bid_min_ratio();
        float roi_ocpc_bid_max_ratio = PD()->global_params_conf->roi_ocpc_bid_max_ratio();
        CDEBUG_LOG("adv[%lu] roi_ocpc_bid_min_ratio[%f] roi_ocpc_bid_max_ratio[%f]",
                adv->unit_id, roi_ocpc_bid_min_ratio, roi_ocpc_bid_max_ratio);

        if (roi_ocpc_bid_min_ratio < 0.0 || roi_ocpc_bid_max_ratio < 0.0) {
            return false;
        }
        if ((purchase_amount_trans_num_dict_ptr = PurchaseAmountTransNumDict::seek(
                    UNITID_DIM, adv->unit_id)) != NULL) {
            adv->post_sum_pay = purchase_amount_trans_num_dict_ptr->post_sum_pay();
            adv->post_trans_num = purchase_amount_trans_num_dict_ptr->post_trans_num();
        }
        CDEBUG_LOG("adv[%lu] post_sum_pay[%u] post_trans_num[%u] roi_ratio[%u]",
                adv->unit_id, adv->post_sum_pay, adv->post_trans_num, adv->roi_ratio);
        if (adv->post_trans_num == 0 || adv->ocpc_bid == 0 || adv->roi_ratio == 0) {
            return false;
        }
        if (g_switches_on(store_roi_obid_fix)) {
            adv->roi_ocpc_bid = (uint32_t)(adv->post_sum_pay * 100 / (adv->post_trans_num * adv->roi_ratio));
        } else {
            adv->roi_ocpc_bid = (uint32_t)adv->post_sum_pay / (adv->post_trans_num * adv->roi_ratio / 100);
        }
        float roi_bid_ratio = (float)adv->roi_ocpc_bid / adv->ocpc_bid;
        CDEBUG_LOG("adv[%lu] roi_ocpc_bid[%u] roi_bid_ratio[%f] bid[%u]",
                adv->unit_id, adv->roi_ocpc_bid, roi_bid_ratio, adv->bid());
        if (roi_bid_ratio > roi_ocpc_bid_max_ratio || roi_bid_ratio < roi_ocpc_bid_min_ratio) {
            CDEBUG_LOG("adv[%lu] roi_bid_ratio[%f] roi_ocpc_bid_max_ratio[%f] roi_ocpc_bid_min_ratio[%f]",
                adv->unit_id, roi_bid_ratio, roi_ocpc_bid_max_ratio, roi_ocpc_bid_min_ratio);
            return false;
        }
    }
    return true;
}

char ENCOURAGE_VIDEO_OCPC_BID_ADJUST_NEW_DICT[] = "encourage_video_ocpc_bid_adjust_new_dict";
char ENCOURAGE_VIDEO_OCPC_BID_ADJUST_DICT[] = "encourage_video_ocpc_bid_adjust_dict";
char REWARD_VIDEO_NONGAME_USERID_DICT[] = "reward_video_nongame_userid_dict";
char BES_OCPC_BID_RATIO_ADJUST_DICT[] = "bes_ocpc_bid_ratio_adjust_dict";
char GAME_SUPPORT_BY_USER_RATIO_DICT[] = "game_spport_by_user_ratio_dict";
char GAME_SUPPORT_RATIO_CMATCH_LEVEL_DICT[] = "game_support_ratio_cmatch_level_dict";
char GAME_SUPPORT_RATIO_BY_CMATCH_DICT[] = "game_support_ratio_by_cmatch_dict";

char BES_BID_RATIO_ADJUST_ANN_MININGTYPE[] = "bes_bid_ratio_adjust_ann_miningtype";
int search_bid_ratio_with_mining_type(const uint32_t& match_type, const uint32_t& mining_type, const uint64_t& key_1,
                                    const uint32_t& cmatch, const std::string& tu,
                                    float& bid_ratio) {
    const feed::feedas::new_dict::z::BesBidRatioAdjustAnnMiningtype::V* res_dict_ptr = NULL;
    if ((res_dict_ptr = BesBidRatioAdjustAnnMiningtype::seek(
            match_type,  mining_type, key_1, cmatch, tu.c_str())) != NULL) {
        CDEBUG_LOG("run bes bid ratio adjust ann miningtype");
        CDEBUG_LOG("run bes bid ratio adjust ann miningtype");
        bid_ratio = res_dict_ptr->bid_ratio();
        CDEBUG_LOG("mining_type, set bid ratio is [%.2f]", bid_ratio);
        CDEBUG_LOG("mining_type, set bid ratio is [%.2f]", bid_ratio);
        return 1;
    } else {
    
        CDEBUG_LOG("mining_type ratio not found, cmatch[%u], tu[%s], match_type[%u], "
                        "mining_type[%u], key_1[%lu]",
                            cmatch, tu.c_str(), match_type, mining_type, key_1);
    }
    return 0;
}

int search_bid_ratio(const uint32_t& cmatch, const uint32_t& match_type, const uint32_t& mining_type,
                                    const std::string& tu, advt_data_t* iter,
                                    float& bid_ratio) {
    advt_data_t* adv = iter;

    uint32_t userid = adv->user_id;
    uint64_t planid = adv->plan_id;
    uint64_t unitid = adv->unit_id;
    static const uint32_t ALL_KEY_TYPE = 65535;

    static const std::string ALL_KEY_CL = "*"; 

    static const uint32_t ALL_KEY_AD = 0;

    CDEBUG_LOG("bes bid ratio adjust");
    CDEBUG_LOG("bes bid ratio adjust");

    if (search_bid_ratio_with_mining_type(match_type, mining_type, userid,
                                            cmatch, tu, bid_ratio)) {
        return 1;
    } else if (search_bid_ratio_with_mining_type(match_type, mining_type, 
                                            unitid, cmatch, tu, bid_ratio)) {
        return 1;
    } else if (search_bid_ratio_with_mining_type(match_type, mining_type, 
                                            planid, cmatch, tu, bid_ratio)) {
        return 1;
    } else if (search_bid_ratio_with_mining_type(match_type, mining_type, 
                                            userid, cmatch, tu, bid_ratio)) {
        return 1;
    } else if (search_bid_ratio_with_mining_type(match_type, mining_type, 
                                            unitid, cmatch, ALL_KEY_CL, bid_ratio)) {
        return 1;
    } else if (search_bid_ratio_with_mining_type(match_type, mining_type, 
                                            planid, cmatch, ALL_KEY_CL, bid_ratio)) {
        return 1;
    } else if (search_bid_ratio_with_mining_type(match_type, mining_type, 
                                            userid, cmatch, ALL_KEY_CL, bid_ratio)) {
        return 1;
    } else if (search_bid_ratio_with_mining_type(match_type, mining_type, 
                                            unitid, ALL_KEY_TYPE, ALL_KEY_CL, bid_ratio)) {
        return 1;
    } else if (search_bid_ratio_with_mining_type(match_type, mining_type, 
                                            planid, ALL_KEY_TYPE, ALL_KEY_CL, bid_ratio)) {
        return 1;
    } else if (search_bid_ratio_with_mining_type(match_type, mining_type, 
                                            userid, ALL_KEY_TYPE, ALL_KEY_CL, bid_ratio)) {
        return 1;
    } else if (search_bid_ratio_with_mining_type(match_type, mining_type, 
                                            ALL_KEY_AD, ALL_KEY_TYPE, ALL_KEY_CL, bid_ratio)) {
        return 1;
    } else if (search_bid_ratio_with_mining_type(match_type, mining_type, 
                                            ALL_KEY_AD, cmatch, ALL_KEY_CL, bid_ratio)) {
        return 1;
    } else if (search_bid_ratio_with_mining_type(match_type, mining_type, 
                                            ALL_KEY_AD, ALL_KEY_TYPE, tu, bid_ratio)) {
        return 1;
    }
    return 0;
}

// LTVQ_MULTI_CLASS_HIS_AVE_BID_RATIO_DICT
char LTVQ_MULTI_CLASS_HIS_AVE_BID_RATIO_DICT[] = "ltvq_multi_class_his_ave_bid_ratio_dict";
bool seek_ltvq_multi_class_his_ave_bid_ratio_dict(
        advt_data_t* adv) {
    if (adv == NULL) {
        return false;
    }
    const feed::feedas::new_dict::z::LTVQMultiClassHisAveBidRatioDict::V* ltvq_multi_class_his_ave_bid_ratio_dict_prt = NULL;
    bool hint_flag = false;
    if ((ltvq_multi_class_his_ave_bid_ratio_dict_prt = LTVQMultiClassHisAveBidRatioDict::seek(UNITID_DIM, "0", adv->unit_id)) != NULL) {
        hint_flag = true;
    } else if ((ltvq_multi_class_his_ave_bid_ratio_dict_prt = LTVQMultiClassHisAveBidRatioDict::seek(PLANID_DIM, "0", adv->plan_id)) != NULL) {
        hint_flag = true;
    } else if ((ltvq_multi_class_his_ave_bid_ratio_dict_prt = LTVQMultiClassHisAveBidRatioDict::seek(USERID_DIM, "0", adv->user_id)) != NULL) {
        hint_flag = true;
    } else if ((ltvq_multi_class_his_ave_bid_ratio_dict_prt = LTVQMultiClassHisAveBidRatioDict::seek(APP_PKG_DIM, adv->app_pkg.c_str(), 0)) != NULL) {
        hint_flag = true;
    }
    if (hint_flag && ltvq_multi_class_his_ave_bid_ratio_dict_prt) {
        adv->ltvq_multi_class_his_ave_bid_ratio = ltvq_multi_class_his_ave_bid_ratio_dict_prt->value();
    }
    CDEBUG_LOG("seek_ltvq_multi_class_his_ave_bid_ratio_dict: ideaid[%lu], unitid[%lu], app_pkg[%s], "
                     "ltvq_multi_class_his_ave_bid_ratio[%f]",
                     adv->idea_id, adv->unit_id, adv->app_pkg.c_str(), adv->ltvq_multi_class_his_ave_bid_ratio);
    return hint_flag;
}

// LTVQ_MULTI_CLASS_REACH_ADJUST_DICT
char LTVQ_MULTI_CLASS_REACH_ADJUST_DICT[] = "ltvq_multi_class_reach_adjust_dict";
bool seek_ltvq_multi_class_reach_adjust_dict(
        advt_data_t* adv) {
    if (adv == NULL) {
        return false;
    }
    const feed::feedas::new_dict::z::LTVQMultiClassReachAdjustDict::V* ltvq_multi_class_reach_adjust_dict_ptr = NULL;
    bool hint_flag = false;
    if ((ltvq_multi_class_reach_adjust_dict_ptr = LTVQMultiClassReachAdjustDict::seek(UNITID_DIM, "0", adv->unit_id)) != NULL) {
        hint_flag = true;
    } else if ((ltvq_multi_class_reach_adjust_dict_ptr = LTVQMultiClassReachAdjustDict::seek(PLANID_DIM, "0", adv->plan_id)) != NULL) {
        hint_flag = true;
    } else if ((ltvq_multi_class_reach_adjust_dict_ptr = LTVQMultiClassReachAdjustDict::seek(USERID_DIM, "0", adv->user_id)) != NULL) {
        hint_flag = true;
    } else if ((ltvq_multi_class_reach_adjust_dict_ptr = LTVQMultiClassReachAdjustDict::seek(APP_PKG_DIM, adv->app_pkg.c_str(), 0)) != NULL) {
        hint_flag = true;
    }
    if (hint_flag && ltvq_multi_class_reach_adjust_dict_ptr) {
        adv->ltvq_multi_class_his_reach_adjust = ltvq_multi_class_reach_adjust_dict_ptr->value();
    }
    CDEBUG_LOG("seek_ltvq_multi_class_reach_adjust_dict: ideaid[%lu], unitid[%lu], app_pkg[%s], "
                     "ltvq_multi_class_his_reach_adjust[%u]",
                     adv->idea_id, adv->unit_id, adv->app_pkg.c_str(), adv->ltvq_multi_class_his_reach_adjust);
    return hint_flag;
}

// LTVQ_MULTI_CLASS compute bid_ratio by predicted pay-amount grade & average history value
bool ltvq_multi_class_bid_ratio(
        QueryContext* q_ctx,
        const PluginParams* params,
        advt_data_t* adv) {
    CHECK_STAT((adv != NULL && params != NULL && q_ctx != NULL),
            false, "adv or params is null");
    if (!g_switches_on(enable_ltvq_multi_class)) {
        return false;
    }
    if (!(adv->model_bitmap & LTVQ_MULTI_CLASS_MODEL) || adv->ltvq_multi_class <= 0
            || adv->ltvq_multi_class_flag <= 0 || adv->ltvq_multi_class_his <= 0) {
        CDEBUG_LOG("ltvq_multi_class_bid_ratio skip adv[%lu] with model_bidmap[%x] ltvq_multi_class[%u] "
                         "ltvq_multi_class_flag[%u] ltvq_multi_class_his[%u]",
                         adv->idea_id, adv->model_bitmap, adv->ltvq_multi_class, adv->ltvq_multi_class_flag, adv->ltvq_multi_class_his);
        return false;
    }
    float ltvq_multi_class_bid_ratio_max = max(PD()->global_params_conf->ltvq_multi_class_bid_ratio_max(), 1.0f);
    float ltvq_multi_class_bid_ratio_min = min(max(PD()->global_params_conf->ltvq_multi_class_bid_ratio_min(), 0.0f), 1.0f);
    float ltvq_multi_class_right_slope = PD()->global_params_conf->ltvq_multi_class_right_slope();
    float ltvq_multi_class_left_slope = PD()->global_params_conf->ltvq_multi_class_left_slope();
    if (g_switches_on(ltvq_multi_class_untrusty_fix) && seek_ltvq_multi_class_his_ave_bid_ratio_dict(adv)) {
        ThreadData& td = TD(q_ctx);
        if (td.ltvq_multi_class_untrusty_area_left_vector.empty() || td.ltvq_multi_class_untrusty_area_right_vector.empty() || td.ltvq_multi_class_untrusty_area_bid_ratio_vector.empty()) {
            CDEBUG_LOG("ltvq_multi_class_untrusty_area params empty, skip!");
            return false;
        }
        if (td.ltvq_multi_class_untrusty_area_left_vector.size() != td.ltvq_multi_class_untrusty_area_right_vector.size() || td.ltvq_multi_class_untrusty_area_left_vector.size() != td.ltvq_multi_class_untrusty_area_bid_ratio_vector.size()) {
            CDEBUG_LOG("ltvq_multi_class_untrusty_area params sizes are inconsistent, skip!");
            return false;
        }
        // when the ltvq_multi_class is not trusty, use his_ave_bid_ratio * untrusty_area_bid_ratio
        for (size_t i = 0; i < td.ltvq_multi_class_untrusty_area_left_vector.size(); i++) {
            uint32_t untrusty_area_left = td.ltvq_multi_class_untrusty_area_left_vector[i];
            uint32_t untrusty_area_right = td.ltvq_multi_class_untrusty_area_right_vector[i];
            float untrusty_area_bid_ratio = td.ltvq_multi_class_untrusty_area_bid_ratio_vector[i];
            if (adv->ltvq_multi_class >= untrusty_area_left && adv->ltvq_multi_class <= untrusty_area_right) {
                adv->ltvq_multi_class_bid_ratio = adv->ltvq_multi_class_his_ave_bid_ratio * untrusty_area_bid_ratio;
                adv->ltvq_multi_class_bid_ratio = max(min(adv->ltvq_multi_class_bid_ratio, ltvq_multi_class_bid_ratio_max), ltvq_multi_class_bid_ratio_min);
                CDEBUG_LOG("adv[%lu] ltvq_multi_class[%u] is not trusty, ltvq_multi_class_bid_ratio[%f] ltvq_multi_class_his_ave_bid_ratio[%f] untrusty_area_bid_ratio[%f]", adv->idea_id, adv->ltvq_multi_class, adv->ltvq_multi_class_bid_ratio, adv->ltvq_multi_class_his_ave_bid_ratio, untrusty_area_bid_ratio);
                return true;
            } else {
                continue;
            }
        }
    }
    if (g_switches_on(enable_ltvq_multi_class_reach_adjust) && seek_ltvq_multi_class_reach_adjust_dict(adv) && adv->ltvq_multi_class_his_reach_adjust != 0) {
        float diff = static_cast<float>(adv->ltvq_multi_class) / adv->ltvq_multi_class_his_reach_adjust;
        CDEBUG_LOG("ltvq_multi_class_bid_ratio_with_reach_adjust adv[%lu] ltvq_multi_class[%u] ltvq_multi_class_his_reach_adjust[%u] diff[%f]",
                    adv->idea_id, adv->ltvq_multi_class, adv->ltvq_multi_class_his_reach_adjust, diff);
        adv->ltvq_multi_class_bid_ratio = 1.0f + (diff - 1.0f) * (diff > 1.0f ? ltvq_multi_class_right_slope : ltvq_multi_class_left_slope);
        adv->ltvq_multi_class_bid_ratio = max(min(adv->ltvq_multi_class_bid_ratio, ltvq_multi_class_bid_ratio_max), ltvq_multi_class_bid_ratio_min);
        CDEBUG_LOG("ltvq_multi_class_bid_ratio adv[%lu] ltvq_multi_class_bid_ratio[%f]",
                     adv->idea_id, adv->ltvq_multi_class_bid_ratio);
    } else {
        float diff = static_cast<float>(adv->ltvq_multi_class) / adv->ltvq_multi_class_his;
        adv->ltvq_multi_class_bid_ratio = 1.0f + (diff - 1.0f) * (diff > 1.0f ? ltvq_multi_class_right_slope : ltvq_multi_class_left_slope);
        adv->ltvq_multi_class_bid_ratio = max(min(adv->ltvq_multi_class_bid_ratio, ltvq_multi_class_bid_ratio_max), ltvq_multi_class_bid_ratio_min);
        CDEBUG_LOG("ltvq_multi_class_bid_ratio adv[%lu] ltvq_multi_class_bid_ratio[%f]",
                     adv->idea_id, adv->ltvq_multi_class_bid_ratio);
    }
    return true;
}

int bes_ocpc_shallow_bid(
    QueryContext* q_ctx,
    uint64_t gid,
    const PluginParams* params,
    adv_list_t* advlist,
    void* extra_params, int run_level)
{
    CHECK_STAT((q_ctx != NULL && advlist != NULL && params != NULL),
              -1, "q_ctx or advlist or params is null");

    ThreadData& td = TD(q_ctx);

    for (iterator it = advlist->begin(); it != advlist->end(); ++it) {
        advt_data_t* adv = *it;
        CHECK_STAT(adv, -1, "adv is null");
        
        if (adv->bid_type == OCPC_BID_TYPE && adv->ocpc_level == OCPC_SECOND_LEVEL) {
            float roiq = (float)adv->roiq / Q_FACTOR; 
            adv->bid = adv->ocpc_bid * roiq * adv->reach_adjust_coe;
            adv->bid_trace = adv->bid;
            adv->is_bid_traced = true;
            CDEBUG_LOG("after calc adv[%llu] bid[%u] bid_trace[%u] roiq[%.4f] reach_adjust_coe[%.4f]",
                    adv->idea_id, adv->bid(), adv->bid_trace, roiq, adv->reach_adjust_coe);

            // must calc multarget_pricesort_score after adjust bid
            bes_multarget_pricesort_score(adv);
            CDEBUG_LOG("adv[%u] bid[%u] pricesort_score[%lu] multarget_pricesort_score[%.2f].",
                adv->idea_id, adv->bid(), adv->pricesort_score, adv->multarget_pricesort_score);
        }
    }

    return 0;
}

char BES_IAA_REMAIN_BAG_BID_DICT[] = "bes_iaa_remain_bag_bid_dict";
int bes_ocpc_iaa_remain_bid (
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level)
{
    CHECK_STAT((q_ctx != NULL && advlist != NULL && params != NULL),
            -1, "q_ctx or advlist or params is null");

    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    CHECK_STAT(aspreq_data.src_num >= 1, -1, "src_num is invalid");
    uint32_t cmatch = aspreq_data.cmatch[0];

    for (iterator it = advlist->begin(); it != advlist->end(); ++it) {
        advt_data_t* adv = *it;
        CHECK_STAT(adv, -1, "adv is null");

        if (adv->bid_type == OCPC_BID_TYPE && adv->ocpc_level == OCPC_SECOND_LEVEL
                && g_switches_on(bes_iaa_remain_bid_bagging) && adv->remain_deeproiq > 0) {
            
            std::tuple<uint64_t, uint64_t, uint32_t> keys[] = {
                {adv->user_id, adv->unit_id, cmatch},
                {adv->user_id, adv->unit_id, 0},
                {adv->user_id, 0, cmatch},
                {adv->user_id, 0, 0},
            };
            
            if (BesIAARemainBagBidDict::seek_any(keys, [&](const auto* item) {
                        adv->remain_bag_weight = item->weight();
                        adv->remain_cpa = item->remain_cpa();
                        return true;
                        })
               ) {
                CDEBUG_LOG("hit bes_iaa_remain_bag_bid_dict, user[%lu] unit[%lu] cmatch[%u] "
                        "set remain_cpa[%u] remain_weight[%f].",
                        adv->user_id, adv->unit_id, cmatch, adv->remain_cpa, adv->remain_bag_weight);

                float roiq = (float)adv->roiq / Q_FACTOR;
                float remainq = (float)adv->remain_deeproiq / Q_FACTOR;
                float shallow_bid = adv->ocpc_bid * roiq;
                float remain_bid = adv->remain_cpa * remainq;
                
                adv->bid = ((1.0 - adv->remain_bag_weight) * shallow_bid + adv->remain_bag_weight * remain_bid)
                    * adv->reach_adjust_coe;

                CDEBUG_LOG("adv[%llu] get remain_bag_bid[%u] from weight[%f] shallow_bid[%.4f] remain_bid[%.4f] "
                        "obid[%u] roiq[%.4f] remaincpa[%u] remainq[%.4f] reach_adjust_coe[%.4f]",
                        adv->idea_id, adv->bid(), adv->remain_bag_weight, shallow_bid, remain_bid,
                        adv->ocpc_bid, roiq, adv->remain_cpa, remainq, adv->reach_adjust_coe);

                bes_multarget_pricesort_score(adv);
                CDEBUG_LOG("adv[%u] bid[%u] pricesort_score[%lu] multarget_pricesort_score[%.2f].",
                        adv->idea_id, adv->bid(), adv->pricesort_score, adv->multarget_pricesort_score);
            }
        }
    }
    
    return 0;
}

char BILLING_RATIO_BY_CMATCH_DICT[] = "billing_ratio_by_cmatch_dict";
char BES_USERID_INSTALL_BID_RATIO_DICT[] = "bes_userid_install_bid_ratio_dict";
char ADJUST_LOW_BID_BSROIQ[] = "adjust_low_bid_bsroiq";
char ADJUST_LOW_BID_TU_THR[] = "adjust_low_bid_tu_thr";
char UNIT_BID_RATIO_DICT[] = "unit_bid_ratio_dict";
char APPSID_USER_TRANSTYPE_BIDRATIO_DICT[] = "appsid_user_transtype_bidratio_dict";
extern char BES_RTA_BID_USERID_DICT[];
int ocpc_bid(
    QueryContext* q_ctx,
    uint64_t gid,
    const PluginParams* params,
    adv_list_t* advlist,
    void* extra_params, int run_level)
{
    CHECK_STAT((advlist != NULL && params != NULL),
            -1, "advlist or params is null");
    uint32_t src_id = 0;
    //使用run_level来获取srcid,插件能在gid和多广告位队列两种级别自适应
    src_id = get_src_by_run_level(q_ctx, gid, run_level);
    ThreadData& td = TD(q_ctx);

    const SrcParamsOcpcDesc* src_params_ocpc_desc = NULL;
    if (g_switches_on(src_params_ocpc_bid_ratio)) {
        //使用run_level来获取srcid,插件能在gid和多广告位队列两种级别自适应
        src_id = get_src_by_run_level(q_ctx, gid, run_level);
        
        if (!g_switches_on(fix_src_params_ocpc)) {
            src_params_ocpc_desc = PD()->get_src_params_ocpc_desc(src_id);
        } else {
            if (TD(q_ctx).aspreq_data.bes_stra.is_flow_level_req || 
                    TD(q_ctx).aspreq_data.bes_stra.is_bes_level_req) {
                src_params_ocpc_desc = PD()->get_src_params_ocpc_desc_with_flow_level(src_id, 
                        TD(q_ctx).aspreq_data.bes_stra.bes_level);
            }
            // 如果不是分级流量，或者使用src_id&flow_level没找到配置，则用src_id去找配置
            if (src_params_ocpc_desc == NULL) {
                src_params_ocpc_desc = PD()->get_src_params_ocpc_desc(src_id);
            }
        }           
    }
    if (g_switches_on(ltvq_multi_class_untrusty_fix)) {
        ThreadData& td = TD(q_ctx);
        std::string ltvq_multi_class_untrusty_area_left = PD()->global_params_conf->ltvq_multi_class_untrusty_area_left();
        std::string ltvq_multi_class_untrusty_area_right = PD()->global_params_conf->ltvq_multi_class_untrusty_area_right();
        std::string ltvq_multi_class_untrusty_area_bid_ratio = PD()->global_params_conf->ltvq_multi_class_untrusty_area_bid_ratio();
        parse_string_into_int_vector(ltvq_multi_class_untrusty_area_left, td.ltvq_multi_class_untrusty_area_left_vector);
        parse_string_into_int_vector(ltvq_multi_class_untrusty_area_right, td.ltvq_multi_class_untrusty_area_right_vector);
        parse_string_into_float_vector(ltvq_multi_class_untrusty_area_bid_ratio, td.ltvq_multi_class_untrusty_area_bid_ratio_vector);
    }

    float place_ocpc_bid_ratio = 1.0;
    if (g_switches_on(enable_adjust_bid_ratio_by_placeid)) {
        place_ocpc_bid_ratio = get_place_bid_ratio(q_ctx, params);
    }

    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
        advt_data_t* adv = *iter;
        CDEBUG_LOG("ocpcz-trans_type bid_type[%u] ocpc_level[%u]", adv->bid_type, adv->ocpc_level);
        if (adv->bid_type == OCPC_BID_TYPE && adv->ocpc_level == OCPC_SECOND_LEVEL) {
            if (g_switches_on(ctcvrq_for_bid) && 
                    adv->is_ctcvrq_for_bid && 
                    adv->pricesort_q > 0) {
                uint64_t tmp_val = (uint64_t)adv->bid_ctcvrq;
                tmp_val *= Q_FACTOR;
                tmp_val /= adv->pricesort_q;
                adv->roiq = (uint32_t)tmp_val;
                CDEBUG_LOG("adv unitid[%lu] bid_ctcvrq[%u] pricesort_q[%lu] roiq[%u]",
                            adv->unit_id, adv->bid_ctcvrq, adv->pricesort_q, adv->roiq);
            }

            if (g_switches_on(new_ocpm_roiq_field) && adv->charge_mode == 4) {
                if (adv->max_roiq != 0 && adv->ocpm_roiq > adv->max_roiq) {
                    CDEBUG_LOG("adv unitid[%lu] hit ocpm and predictor roiq [%u] "
                            "greater than max_roiq[%d], set roiq=[%d]", adv->unit_id,
                            adv->ocpm_roiq, adv->max_roiq, adv->max_roiq);
                    adv->ocpm_roiq = adv->max_roiq;
                } 
                if (adv->max_roiq != 0 && adv->roiq > adv->max_roiq) {
                    CDEBUG_LOG("opcm adv unitid[%lu] predictor roiq [%u] "
                            "greater than max_roiq[%d], set roiq=[%d]", adv->unit_id,
                            adv->roiq, adv->max_roiq, adv->max_roiq);
                    adv->roiq = adv->max_roiq;
                }
            } else if (adv->max_roiq != 0 && adv->roiq > adv->max_roiq) {
                CDEBUG_LOG("adv unitid[%lu] hit ocpc and predictor roiq [%u] "
                        "greater than max_roiq[%d], set roiq=[%d]", adv->unit_id,
                        adv->roiq, adv->max_roiq, adv->max_roiq);
                adv->roiq = adv->max_roiq;
            }

            std::string feedroiq_ocpm_srcids = PD()->global_params_conf->feedroiq_ocpm_srcids();
            bool using_ocpm_roiq = false;
            if (is_src_in_config(feedroiq_ocpm_srcids, src_id) &&
                adv->charge_mode == 4) {
                using_ocpm_roiq = true;
            }

            if (g_switches_on(ocpc_feedback)) {
                float ocpc_bid_ratio = params->ocpc_bid_ratio();
                if (g_switches_on(src_params_ocpc_bid_ratio) && src_params_ocpc_desc && 
                        src_params_ocpc_desc->ocpc_bid_ratio() > 0) {
                    ocpc_bid_ratio = src_params_ocpc_desc->ocpc_bid_ratio();
                    CDEBUG_LOG("set ocpc_bid_ratio_mul_src[%0.3f]", src_params_ocpc_desc->ocpc_bid_ratio());
                }
                if (g_switches_on(ocpc_bid_ratio_by_transtype)) {
                    const OcpcTranstypeInfo* ocpc_transtype_info = \
                                PD()->get_ocpc_transtype_info(src_id, adv->trans_type);
                    if (ocpc_transtype_info != NULL) {
                        ocpc_bid_ratio = ocpc_transtype_info->ocpc_bid_ratio();
                        // wx_game qianka set ocpc_bid_ratio
                        if (g_switches_on(enable_miniprog_game_mode) && adv->miniprog_game_mode == QIANKA_GAME_MODE) {
                            ocpc_bid_ratio = ocpc_transtype_info->ocpc_bid_ratio_qk();
                            CDEBUG_LOG("adv ideaid[%lu] ocpc_bid_ratio=%.4f is changed by ocpc_transtype.conf.qk", \
                                                              adv->idea_id, ocpc_bid_ratio);
                        }
                        CDEBUG_LOG("adv ideaid[%lu] ocpc_bid_ratio=%.4f is changed by ocpc_transtype.conf", \
                                                    adv->idea_id, ocpc_bid_ratio);
                    } else {
                        CDEBUG_LOG("adv ideaid[%lu] ocpc_bid_ratio=%.4f is not changed by ocpc_transtype.conf", \
                                                    adv->idea_id, ocpc_bid_ratio);
                    }
                }
                if (g_switches_on(os_ocpc_cpc_discount) && params->is_set_os_ocpc_bid_ratio()) {
                    // 分os配置ocpc_bid_ratio
                    CDEBUG_LOG("os_ocpc_cpc_discount has_android_ocpc_bid_ratio[%u] val=[%0.3f]", params->has_android_ocpc_bid_ratio(), params->android_ocpc_bid_ratio());
                    CDEBUG_LOG("os_ocpc_cpc_discount has_ios_ocpc_bid_ratio[%u] val=[%0.3f]", params->has_ios_ocpc_bid_ratio(), params->ios_ocpc_bid_ratio());
                    if (TD(q_ctx).aspreq_data.os_id == MOB_OS_ID_ANDROID){
                        if (params->has_android_ocpc_bid_ratio() && params->android_ocpc_bid_ratio() > 1e-6){
                            ocpc_bid_ratio = params->android_ocpc_bid_ratio();
                            CDEBUG_LOG("adv ideaid[%ld] set ocpc_bid_ratio_android[%0.3f]", adv->idea_id, ocpc_bid_ratio);
                        }
                    }
                    else if (TD(q_ctx).aspreq_data.os_id == MOB_OS_ID_IPHONE){
                        if (params->has_ios_ocpc_bid_ratio() && params->ios_ocpc_bid_ratio() > 1e-6){
                            ocpc_bid_ratio = params->ios_ocpc_bid_ratio();
                            CDEBUG_LOG("adv ideaid[%ld] set ocpc_bid_ratio_iso[%0.3f]", adv->idea_id, ocpc_bid_ratio);
                        }
                    }
                    else if (params->has_other_os_ocpc_bid_ratio() && params->other_os_ocpc_bid_ratio() > 1e-6){
                            ocpc_bid_ratio = params->other_os_ocpc_bid_ratio();
                            CDEBUG_LOG("adv ideaid[%ld] set ocpc_bid_ratio_other_os[%0.3f]", adv->idea_id, ocpc_bid_ratio);
                    }
                }
                // ocpc_virtual_mt_bid_ratio 不对ann_ocpc_bid_ratio调整 
                if (params->enable_ocpc_virtual_mt_smart_bid()
                        && adv->virtual_mt_ids.size() > 0
                        && (adv->ocpc_virtual_mt_bid_ratio > 1e-6)){
                    ocpc_bid_ratio = ocpc_bid_ratio * adv->ocpc_virtual_mt_bid_ratio;
                    CDEBUG_LOG("adv ideaid:%lu ocpc_virtual_mt_bid_ratio:%0.6f "
                            "ocpc_bid_ratio:%0.6f",
                            adv->idea_id, adv->ocpc_virtual_mt_bid_ratio, ocpc_bid_ratio);
                }
                if (g_switches_on(ann_ocpc_bid_ratio)) {
                    if (adv->match_type == MATCH_TYPE_OCPC_ANN
                        && (adv->ocpc_plus_strategy_type & OCPC_PLUS_ANN)) {
                        ocpc_bid_ratio = params->ann_ocpc_bid_ratio();
                        if (g_switches_on(src_params_ocpc_bid_ratio) && src_params_ocpc_desc && 
                                src_params_ocpc_desc->ann_ocpc_bid_ratio() > 0) {
                            ocpc_bid_ratio = src_params_ocpc_desc->ann_ocpc_bid_ratio();
                            CDEBUG_LOG("set ann_ocpc_bid_ratio_mul_src[%0.3f]", src_params_ocpc_desc->ann_ocpc_bid_ratio());
                        }
                    }
                    CDEBUG_LOG("adv ideaid[%lu] ann_ocpc_bid_ratio[%0.2f]", 
                            adv->idea_id, ocpc_bid_ratio);
                }

                if (g_switches_on(mining_type_ann_ocpc_bid_ratio_by_conf)) {
                    if (adv->match_type == MATCH_TYPE_OCPC_ANN) {
                        if (g_switches_on(fix_mining_type_conf_src_id)) {
                            CDEBUG_LOG("mining_type_conf pre_src_id[%u] from adv[%lu]", src_id, adv->idea_id);
                            //使用run_level来获取srcid,插件能在gid和多广告位队列两种级别自适应
                            src_id = get_src_by_run_level(q_ctx, gid, run_level);
                            
                            CDEBUG_LOG("mining_type_conf update src_id[%u] from adv[%lu]", src_id, adv->idea_id);
                        }
                        const MiningTypeRelCtrRatio* mining_type_rel = PD()->
                                get_mining_type_rel_ctr_ratio(src_id, (*iter)->mining_type);
                        if (mining_type_rel) {
                            if (mining_type_rel->has_ann_ocpc_bid_ratio()) {
                                ocpc_bid_ratio = mining_type_rel->ann_ocpc_bid_ratio();
                                CDEBUG_LOG("adv ideaid[%lu] update ann_ocpc_bid_ratio[%f] to mining_type_ann_ocpc_bid_ratio[%f]",
                                           adv->idea_id, ocpc_bid_ratio, mining_type_rel->ann_ocpc_bid_ratio());
                            } else {
                                ocpc_bid_ratio = params->ann_ocpc_bid_ratio();
                                if (g_switches_on(src_params_ocpc_bid_ratio) && src_params_ocpc_desc &&
                                        src_params_ocpc_desc->ann_ocpc_bid_ratio() > 0) {
                                    ocpc_bid_ratio = src_params_ocpc_desc->ann_ocpc_bid_ratio();
                                    CDEBUG_LOG("set default ann_ocpc_bid_ratio_mul_src[%0.3f]", src_params_ocpc_desc->ann_ocpc_bid_ratio());
                                }
                                CDEBUG_LOG("adv ideaid[%lu] set default ann_ocpc_bid_ratio from params[%f]", adv->idea_id, ocpc_bid_ratio);
                            }
                        } else {
                            CDEBUG_LOG("src_id[%u] mining_type[%u] search mining_type_relevance_conf fail",
                                         src_id, (*iter)->mining_type);
                        }
                    }
                }
                // 分样式调整ocpc bid_ratio
                if (g_switches_on(src_mt_bid_ratio_ocpc)) {
                    //adjust bid_ratio by src_id and mt for ocpc
                    float ori_bid_ratio = ocpc_bid_ratio;
                    CDEBUG_LOG("adv[%lu] original ocpc bid_ratio[%f]", adv->idea_id, ori_bid_ratio);
                    //使用run_level来获取srcid,插件能在gid和多广告位队列两种级别自适应
                    src_id = get_src_by_run_level(q_ctx, gid, run_level);

                    const MtInfoDesc* mt_info_desc = PD()->get_src_mt_info_desc(src_id, adv->mt_id);
        
                    if (mt_info_desc && mt_info_desc->src_mt_ocpc_bid_ratio() > 1e-6) {
                        ocpc_bid_ratio = mt_info_desc->src_mt_ocpc_bid_ratio() * ori_bid_ratio;
                        CDEBUG_LOG("adv[%lu] change bid_ratio with src_mt_bid_ratio[%f]", 
                                adv->idea_id, ocpc_bid_ratio);
                    }
                }
               
                if (g_switches_on(src_mt_form_prepose_ratio_adjust_ocpc)) {
                    CDEBUG_LOG("adv[%lu] original bid_ratio[%f], src_id[%u]", adv->idea_id, ocpc_bid_ratio, adv->src_id);
                    //使用run_level来获取srcid,插件能在gid和多广告位队列两种级别自适应
                    src_id = get_src_by_run_level(q_ctx, gid, run_level);

                    CDEBUG_LOG("adv[%lu] src_id[%u]", adv->idea_id, src_id);
                    for (uint32_t i = 0; i < adv->adrest_newstyle_list.size(); i++) {
                        const NewstyleDesc* newstyle_mt_info_desc = PD()->get_src_mt_newstyle_info_desc(src_id, adv->mt_id, adv->adrest_newstyle_list[i].newstyle_id);

                        if (newstyle_mt_info_desc && newstyle_mt_info_desc->w() > 1e-6) {
                            ocpc_bid_ratio = newstyle_mt_info_desc->w() * ocpc_bid_ratio + newstyle_mt_info_desc->b();
                            CDEBUG_LOG("adv[%lu] change bid_ratio with src_mt_form_prepose_ratio_adjust_ocpc[%f]", 
                                    adv->idea_id, ocpc_bid_ratio);
                        }
                    }
                }
                
                std::string encourage_srcids = "";
                CDEBUG_LOG("ocpc_bid read encourage_srcids from encourage_video_ocpc_bid_srcids");
                encourage_srcids = PD()->global_params_conf->encourage_video_ocpc_bid_srcids();
                if (params->is_active_app_ocpc_bid_adjust() && is_src_in_config(encourage_srcids, src_id)) {
                    const feed::feedas::new_dict::z::EncourageVideoOcpcBidAdjustDict::V* bid_adjust_res_ptr = NULL;
                    const feed::feedas::new_dict::z::EncourageVideoOcpcBidAdjustNewDict::V* bid_adjust_new_res_ptr = NULL;
                    
                    // 1.从aspreq_data.chargelog层级获取appsid和tu
                    char* app_sid = TD(q_ctx).aspreq_data.chargelog[0].app_sid;
                    char* tu = TD(q_ctx).aspreq_data.chargelog[0].tu;
                    uint32_t cmatch = TD(q_ctx).aspreq_data.cmatch[0];
                    
                    // 2.当是内部媒体的时候，直接从从aspreq_data获取appsid和tu
                    std::string encourage_inside_srcids = 
                        PD()->global_params_conf->encourage_video_inside_srcids();
                    if (is_src_in_config(encourage_inside_srcids, src_id)) {
                        app_sid = TD(q_ctx).aspreq_data.app_sid;
                        tu = TD(q_ctx).aspreq_data.tu;
                    }

                    // 3.read ocpc_bid_ratio
                    if ((bid_adjust_res_ptr = EncourageVideoOcpcBidAdjustDict::seek(
                        app_sid, tu)) != NULL) {
                        ocpc_bid_ratio = bid_adjust_res_ptr->ocpc_bid_ratio();
                        CDEBUG_LOG("encourage_video_ocpc_bid_adjust hit dict: " 
                        "app_sid[%s], tu[%s], ratio[%f]", app_sid, tu, ocpc_bid_ratio);
                    } else if ((bid_adjust_res_ptr = EncourageVideoOcpcBidAdjustDict::seek(
                        app_sid, "0")) != NULL) {
                        ocpc_bid_ratio = bid_adjust_res_ptr->ocpc_bid_ratio();
                        CDEBUG_LOG("encourage_video_ocpc_bid_adjust hit app dict: " 
                        "app_sid[%s], tu 0, ratio[%f]", app_sid, ocpc_bid_ratio);
                    }
                }

                if (g_switches_on(enable_appsid_user_transtype_bidratio) 
                        && is_src_in_config(PD()->global_params_conf->appsid_user_transtype_dict_srcids(), src_id)) {
                    uint32_t cmatch = TD(q_ctx).aspreq_data.cmatch[0];
                    char* app_sid = TD(q_ctx).aspreq_data.chargelog[0].app_sid;
                    char* tu = TD(q_ctx).aspreq_data.chargelog[0].tu;
                    uint32_t userid = adv->user_id;
                    uint32_t trans_type = adv->trans_type;
                    float tmp_ocpc_bidratio = 0.0f;

                    std::tuple<uint32_t, char*, char*, uint32_t, uint32_t> keys[] = 
                        {
                            {cmatch, app_sid, tu, userid, trans_type},
                            {cmatch, app_sid, tu, 0, trans_type},
                            {cmatch, app_sid, "*", userid, trans_type},
                            {cmatch, app_sid, "*", 0, trans_type},
                        };
                    if (AppsidUserTranstypeBidratioDict::seek_any(keys, [&](const auto* item) {
                                tmp_ocpc_bidratio = item->ocpc_bid_ratio();
                                return true;
                            })
                        ) {
                        CDEBUG_LOG("cmatch[%u] appsid[%s] tu[%s] userid[%u] transtype[%u] hit bidratio[%.4f]", 
                                cmatch, app_sid, tu, userid, trans_type, tmp_ocpc_bidratio);
                    } else {
                        CDEBUG_LOG("cmatch[%u] appsid[%s] tu[%s] userid[%u] transtype[%u] not hit dict", 
                                    cmatch, app_sid, tu, userid, trans_type);
                    }
                    ocpc_bid_ratio *= (tmp_ocpc_bidratio < 1e-6) ? 1.0 : tmp_ocpc_bidratio;
                    
                }

                if (g_switches_on(rotation_mt_adv_bid_ratio) && adv->is_trans_to_rotation_mt_adv) {
                    ocpc_bid_ratio = ocpc_bid_ratio * adv->rotation_mt_adv_bid_ratio;
                    CDEBUG_LOG("adv[%lu] change ocpc_bid_ratio[%.3f] with rotation_mt_adv_bid_ratio[%.3f]",
                            adv->idea_id, ocpc_bid_ratio, adv->rotation_mt_adv_bid_ratio);
                }

                if (g_switches_on(promote_quantity_by_bid_ratio_adjust)) {
                    uint32_t ocpc_common_tag = adv->ocpc_common_tag;
                    if ((ocpc_common_tag & OCPC_HOLIDAY_PROMOTE_QUANTITY)
                             == OCPC_HOLIDAY_PROMOTE_QUANTITY) {
                        float pre_ocpc_bid_ratio = ocpc_bid_ratio;
                        float promote_quantity_bid_ratio = params->promote_quantity_bid_ratio();
                        if (g_switches_on(src_params_ocpc_bid_ratio) && src_params_ocpc_desc) {
                            promote_quantity_bid_ratio = src_params_ocpc_desc->promote_quantity_bid_ratio();
                            CDEBUG_LOG("set promote_quantity_bid_ratio_mul_src[%0.3f]", src_params_ocpc_desc->promote_quantity_bid_ratio());
                        }
                        ocpc_bid_ratio = (promote_quantity_bid_ratio <= 1e-6) ? \
                                pre_ocpc_bid_ratio : promote_quantity_bid_ratio * ocpc_bid_ratio;
                        CDEBUG_LOG("promote_quantity_bid_ratio[%0.2f], bid ratio after promote_quantity_bid_ratio adjust[%0.2f]",
                                         promote_quantity_bid_ratio, ocpc_bid_ratio);
                    }
                }

                if (g_switches_on(ocpc_lab_mode_by_bid_ratio_adjust)) {
                    uint32_t ocpc_common_tag = adv->ocpc_common_tag;
                    if ((ocpc_common_tag & OCPC_LAB_MODE) == OCPC_LAB_MODE) {
                        float ocpc_lab_mode_bid_ratio = params->ocpc_lab_mode_bid_ratio();
                        if (g_switches_on(src_params_ocpc_bid_ratio) && src_params_ocpc_desc) {
                            ocpc_lab_mode_bid_ratio = src_params_ocpc_desc->ocpc_lab_mode_bid_ratio();
                            CDEBUG_LOG("set ocpc_lab_mode_bid_ratio_mul_src[%0.3f]", src_params_ocpc_desc->ocpc_lab_mode_bid_ratio());
                        }
                        ocpc_bid_ratio = (ocpc_lab_mode_bid_ratio <= 1e-6) ? \
                                ocpc_bid_ratio : ocpc_lab_mode_bid_ratio;
                        CDEBUG_LOG("adv ideaid[%lu] update ocpc_bid_ratio by ocpc_lab_mode_bid_ratio[%0.2f]",
                                         adv->idea_id, ocpc_bid_ratio);
                        if (g_switches_on(ocpc_lab_mode_bid_ratio_by_mining_type_conf) && src_params_ocpc_desc) {
                            int mining_type_conf_size = src_params_ocpc_desc->mining_type_bid_ratio_size();
                            if (mining_type_conf_size > 0) {
                                for (int i = 0; i < mining_type_conf_size; ++i) {
                                    if ((*iter)->mining_type ==
                                            src_params_ocpc_desc->mining_type_bid_ratio(i).mining_type_id()) {
                                        if (src_params_ocpc_desc->
                                                mining_type_bid_ratio(i).has_ocpclab_mode_bid_ratio()) {
                                            ocpc_bid_ratio = 
                                                src_params_ocpc_desc->mining_type_bid_ratio(i).ocpclab_mode_bid_ratio();
                                            CDEBUG_LOG("adv ideaid[%lu] update ann_ocpc_bid_ratio[%f] by "
                                                "ocpclab mode bid_ratio mining_type conf[%f]",
                                                adv->idea_id, ocpc_bid_ratio, 
                                                src_params_ocpc_desc->
                                                    mining_type_bid_ratio(i).ocpclab_mode_bid_ratio());
                                            break;
                                        } else {
                                            CDEBUG_LOG("src_id[%u] mining_type[%u] search "
                                                       "ocpc_lab_mode_bid_ratio_conf fail",
                                                       src_id, (*iter)->mining_type);
                                        }
                                    }
                                }
                            } else {
                                CDEBUG_LOG("ocpc lab mode mining_type_bid_ratio size is empty");
                            }
                        }
                    }
                }

                if (g_switches_on(en_prog_ad_ocpc_bid_ratio) && src_params_ocpc_desc 
                        && (adv->is_program_idea || (g_switches_on(prog_super_framework) && adv->is_prog_adv))) {
                    //bid_ratio的调整，在新框架会自动失效，如果要加上，需要用is_prog_adv判断新程序化创意广告
                    float prog_ad_ocpc_bid_ratio = src_params_ocpc_desc->prog_ad_ocpc_bid_ratio();
                    if (g_switches_on(en_prog_ad_ocpc_bid_ratio_oncondition)) {
                        if (is_intvalue_in_config(src_params_ocpc_desc->transtype_list(), adv->trans_type)) {
                            prog_ad_ocpc_bid_ratio = prog_ad_ocpc_bid_ratio * src_params_ocpc_desc->prog_ad_ocpc_bid_ratio_transtype();
                            CDEBUG_LOG("adv transtype[%u], prog_ad_ocpc_bid_ratio_transtype[%0.2f], prog_ad_ocpc_bid_ratio[%0.2f]", 
                            adv->trans_type, src_params_ocpc_desc->prog_ad_ocpc_bid_ratio_transtype(), prog_ad_ocpc_bid_ratio);
                        }

                        if (is_intvalue_in_config(src_params_ocpc_desc->ftype_list(), adv->ad_lib_src)) {
                            prog_ad_ocpc_bid_ratio = prog_ad_ocpc_bid_ratio * src_params_ocpc_desc->prog_ad_ocpc_bid_ratio_ftype();
                            CDEBUG_LOG("adv ftype[%u], prog_ad_ocpc_bid_ratio_ftype[%0.2f], prog_ad_ocpc_bid_ratio[%0.2f]", 
                            adv->ad_lib_src, src_params_ocpc_desc->prog_ad_ocpc_bid_ratio_ftype(), prog_ad_ocpc_bid_ratio);
                        }
                    
                    }
                    ocpc_bid_ratio = (prog_ad_ocpc_bid_ratio <= 1e-6) ? \ 
                        ocpc_bid_ratio : prog_ad_ocpc_bid_ratio * ocpc_bid_ratio;
                    CDEBUG_LOG("adv ideaid[%lu] update ocpc_bid_ratio[%0.2f] by mul prog_ad_ocpc_bid_ratio[%0.2f]",
                    adv->idea_id, ocpc_bid_ratio, prog_ad_ocpc_bid_ratio);
                }
                
                // app安装状态调价
                if (g_switches_on(bes_userid_install_bidratio_adjust)) {
                    uint32_t cmatch = TD(q_ctx).aspreq_data.cmatch[0];
                    const feed::feedas::new_dict::z::BesUseridInstallBidRatioDict::V* bes_app_adjust_ptr = NULL;
                    if ((bes_app_adjust_ptr = BesUseridInstallBidRatioDict::seek(
                            adv->user_id, cmatch, adv->bes_app_install)) != NULL) {
                        adv->bes_app_install_bid_ratio = bes_app_adjust_ptr->bid_ratio();
                        ocpc_bid_ratio *= adv->bes_app_install_bid_ratio;
                        CDEBUG_LOG("adv[%lu] app_install[%u] cmatch[%u] adjust ocpc_bid_ratio[%.3f] "
                                "with bes_app_install_bid_ratio[%.3f]", adv->user_id, 
                                adv->bes_app_install, cmatch, ocpc_bid_ratio, adv->bes_app_install_bid_ratio);
                    } else if ((bes_app_adjust_ptr = BesUseridInstallBidRatioDict::seek(
                            adv->user_id, 0, adv->bes_app_install)) != NULL) {
                        adv->bes_app_install_bid_ratio = bes_app_adjust_ptr->bid_ratio();
                        ocpc_bid_ratio *= adv->bes_app_install_bid_ratio;
                        CDEBUG_LOG("adv[%lu] app_install[%u] all cmatch adjust ocpc_bid_ratio[%.3f] "
                                "with bes_app_install_bid_ratio[%.3f]", adv->user_id,
                                adv->bes_app_install, ocpc_bid_ratio, adv->bes_app_install_bid_ratio);
                    } else {
                        CDEBUG_LOG("adv[%lu] app_install[%u] not found in bes_userid_install_bid_ratio_dict",
                                adv->user_id, adv->bes_app_install);
                    }
                }    
                //根据cpc出价调价ocpc广告出价
                if (g_switches_on(bes_rta_bid_adv_adjust) 
                        && adv->rta_bid_type == RTA_BID 
                        && TD(q_ctx).pv_cpc_rta_bid > 0) {
                    float bes_rta_bid_adjust_ratio = PD()->global_params_conf->bes_rta_bid_adjust_ratio();
                    if (BesRtaBidUseridDict::seek(adv->user_id, adv->bid_type) != NULL) {
                        uint32_t tmp_bid = adv->ocpc_bid * ((float)adv->roiq / Q_FACTOR);
                        CDEBUG_LOG("calc adv[%lu] ocpc_bid[%u] roiq[%u] -> bid[%u]", 
                                adv->user_id, adv->ocpc_bid, adv->roiq, tmp_bid);
                        //计算cpcbid和bid间的差值
                        if (tmp_bid > 0) {
                            float rta_bid_ratio = bes_rta_bid_adjust_ratio * TD(q_ctx).pv_cpc_rta_bid / tmp_bid;
                            adv->rta_bid_ratio = rta_bid_ratio > 1.0 ? rta_bid_ratio : 1.0;
                            if (g_switches_on(bes_rta_bid_add_thr)) {
                                float bes_rta_bid_ratio_thr = PD()->global_params_conf->bes_rta_bid_ratio_thr();
                                if (adv->rta_bid_ratio > bes_rta_bid_ratio_thr) {
                                    adv->rta_bid_ratio = bes_rta_bid_ratio_thr;
                                }
                                CDEBUG_LOG("adv[%lu] set rta_bid_ratio[%.3f] by bes_rta_bid_ratio_thr[%.3f]",
                                        adv->user_id, adv->rta_bid_ratio, bes_rta_bid_ratio_thr);
                            }
                            ocpc_bid_ratio *= adv->rta_bid_ratio;
                            CDEBUG_LOG("adv[%lu] adjust ocpc_bid_ratio[%.3f] with "
                                    "bes_rta_bid_adjust_ratio[%.3f] * pv_cpc_bid[%u] / bid[%u] -> rta_bid_ratio[%.3f]", 
                                    adv->user_id, ocpc_bid_ratio, bes_rta_bid_adjust_ratio, 
                                    TD(q_ctx).pv_cpc_rta_bid, tmp_bid, adv->rta_bid_ratio);
                        }
                    }
                }

                if (params->is_feed_async_ocpc_bid_ratio() && 
                        TD(q_ctx).aspreq_data.is_feed_async_ad == 6) {
                    if (TD(q_ctx).aspreq_data.os_id == MOB_OS_ID_IPHONE && 
                            params->feed_async_ocpc_bid_ratio_ios() > 0) {
                        ocpc_bid_ratio = params->feed_async_ocpc_bid_ratio_ios();
                    } else if (TD(q_ctx).aspreq_data.os_id == MOB_OS_ID_ANDROID && 
                            params->feed_async_ocpc_bid_ratio_android() > 0) {
                        ocpc_bid_ratio = params->feed_async_ocpc_bid_ratio_android();
                    } else {
                        ocpc_bid_ratio = params->feed_async_ocpc_bid_ratio() > 0 ? 
                                params->feed_async_ocpc_bid_ratio() : ocpc_bid_ratio;
                    }
                    CDEBUG_LOG("os_id[%u] is_feed_async_ad[%u] ocpc_bid_ratio[%0.2f]", 
                            TD(q_ctx).aspreq_data.os_id, TD(q_ctx).aspreq_data.is_feed_async_ad, 
                            ocpc_bid_ratio);
                }

                if (adv->is_need_user_qratio_adjust
                    && params->is_need_user_qratio_adjust()) {
                    
                    float user_ocpc_bid_adjust_ratio_w = (params->user_ocpc_bid_adjust_ratio_w() > 1e-6) ? \
                        (params->user_ocpc_bid_adjust_ratio_w()) : 1.0;

                    CDEBUG_LOG("ocpc_bid_ratio before user_qratio_adjust, adv[%lu] user_id[%u] ocpc_bid_ratio[%f]", 
                        adv->idea_id, adv->user_id, ocpc_bid_ratio);
                    ocpc_bid_ratio = (ocpc_bid_ratio * adv->user_ocpc_bid_adjust_ratio * user_ocpc_bid_adjust_ratio_w);
                    CDEBUG_LOG("ocpc_bid_ratio after user_qratio_adjust, adv[%lu] user_id[%u] ocpc_bid_ratio[%f] user_ocpc_bid_adjust_ratio[%f] user_ocpc_bid_adjust_ratio_w[%f]",
                        adv->idea_id, adv->user_id, ocpc_bid_ratio, adv->user_ocpc_bid_adjust_ratio, user_ocpc_bid_adjust_ratio_w);
                }

                if (g_switches_on(bes_ocpc_bid_ratio_ann_miningtype)) {
                    char* tu = TD(q_ctx).aspreq_data.chargelog[0].tu;
                    uint32_t cmatch = TD(q_ctx).aspreq_data.cmatch[0];
                    uint32_t userid = adv->user_id;
                    uint64_t planid = adv->plan_id;
                    uint64_t unitid = adv->unit_id;
                    uint32_t mining_type = adv->mining_type;
                    uint32_t match_type = adv->match_type;
    
                    
                    static const uint32_t ALL_KEY_TYPE = 65535;

                    float ori_bid_ratio = ocpc_bid_ratio;
                    float bid_ratio_ann_miningtype = 1.0;
                    
                    CDEBUG_LOG("bes_ocpc_bid_ratio_ann_miningtype cmatch[%u], tu[%s]", cmatch, tu);
                    CDEBUG_LOG("original ocpc bid_ratio[%f]", ori_bid_ratio);
                    
                    if (search_bid_ratio(cmatch, match_type, mining_type, tu, adv, bid_ratio_ann_miningtype)) {
                        // use match_type and mining_type
                        ocpc_bid_ratio = bid_ratio_ann_miningtype * ori_bid_ratio;
                        CDEBUG_LOG("matchtype, cmatch[%u], tu[%s], match_type[%u], mining_type[%u],"
                                    " userid[%lu], unitid[%lu]",
                                    cmatch, tu, match_type, mining_type, userid, unitid);
                    } else if (search_bid_ratio(cmatch, ALL_KEY_TYPE, mining_type, tu, adv, bid_ratio_ann_miningtype)) {
                        // use only mining_type
                        ocpc_bid_ratio = bid_ratio_ann_miningtype * ori_bid_ratio;
                        CDEBUG_LOG("nomatchtype, cmatch[%u], tu[%s], match_type[%u], mining_type[%u],"
                                    " userid[%lu], unitid[%lu]",
                                    cmatch, tu, match_type, mining_type, userid, unitid);
                    } else if (search_bid_ratio(cmatch, ALL_KEY_TYPE, ALL_KEY_TYPE, tu, adv, 
                                                                                bid_ratio_ann_miningtype)) {
                        // use any match_type and mining_type
                        ocpc_bid_ratio = bid_ratio_ann_miningtype * ori_bid_ratio;
                        CDEBUG_LOG("nomatchtype, nominingtype, cmatch[%u], tu[%s], match_type[%u], mining_type[%u],"
                                    " userid[%lu], unitid[%lu]",
                                    cmatch, tu, match_type, mining_type, userid, unitid);
                    } else if (search_bid_ratio(cmatch, match_type, ALL_KEY_TYPE, tu, adv, bid_ratio_ann_miningtype)) {
                        // use only match_type
                        ocpc_bid_ratio = bid_ratio_ann_miningtype * ori_bid_ratio;
                        CDEBUG_LOG("nominingtype, cmatch[%u], tu[%s], match_type[%u], mining_type[%u],"
                                    " userid[%lu], unitid[%lu]",
                                    cmatch, tu, match_type, mining_type, userid, unitid);
                    } else {
                        CDEBUG_LOG("not found, cmatch[%u], tu[%s], match_type[%u], mining_type[%u],"
                                    " userid[%lu], unitid[%lu]",
                                    cmatch, tu, match_type, mining_type, userid, unitid);
                    }
                }

                if (g_switches_on(bes_ocpc_bid_ratio_adjust)) {
                    const feed::feedas::new_dict::z::BesOcpcBidRatioAdjustDict::V* bid_adjust_new_res_ptr = NULL;
                    char* app_sid = TD(q_ctx).aspreq_data.chargelog[0].app_sid;
                    char* tu = TD(q_ctx).aspreq_data.chargelog[0].tu;
                    uint32_t cmatch = TD(q_ctx).aspreq_data.cmatch[0];
                    float ori_bid_ratio = ocpc_bid_ratio;

                    CDEBUG_LOG("bes_ocpc_bid_ratio_adjust cmatch[%u], app_sid[%s], tu[%s]", cmatch, app_sid, tu);
                    CDEBUG_LOG("original ocpc bid_ratio[%f]", ori_bid_ratio);

                    if ((bid_adjust_new_res_ptr = BesOcpcBidRatioAdjustDict::seek(
                        cmatch, app_sid, tu)) != NULL) {
                        ocpc_bid_ratio = bid_adjust_new_res_ptr->ocpc_bid_ratio() * ori_bid_ratio;
                        CDEBUG_LOG("bes_ocpc_bid_ratio_adjust hit dict: "
                        "cmatch[%u], app_sid[%s], tu[%s], ratio[%f]", cmatch, app_sid, tu, ocpc_bid_ratio);
                    } else if ((bid_adjust_new_res_ptr = BesOcpcBidRatioAdjustDict::seek(
                        cmatch, app_sid, "0")) != NULL) {
                        ocpc_bid_ratio = bid_adjust_new_res_ptr->ocpc_bid_ratio() * ori_bid_ratio;
                        CDEBUG_LOG("bes_ocpc_bid_ratio_adjust hit dict: "
                        "cmatch[%u], app_sid[%s], tu 0, ratio[%f]", cmatch, app_sid, ocpc_bid_ratio);
                    } else if ((bid_adjust_new_res_ptr = BesOcpcBidRatioAdjustDict::seek(
                        cmatch, "0", "0")) != NULL) {
                        ocpc_bid_ratio = bid_adjust_new_res_ptr->ocpc_bid_ratio() * ori_bid_ratio;
                        CDEBUG_LOG("bes_ocpc_bid_ratio_adjust hit dict: "
                        "cmatch[%u], app_sid 0, tu 0, ratio[%f]", cmatch, ocpc_bid_ratio);
                    }
                }
                if (g_switches_on(ocpc_reshow) && adv->need_reshow) {
                    CDEBUG_LOG("reshow before ocpc bid_ratio[%f]", ocpc_bid_ratio);
                    ocpc_bid_ratio *= PD()->global_params_conf->reshow_bid_ratio();
                    adv->is_reshow_bid_adjust = true;
                    CDEBUG_LOG("reshow after ocpc bid_ratio[%f]", ocpc_bid_ratio);
                }

                //enable user reach_adjust_coe and price ratio, only for game support
                uint32_t unit_level = 1;
                uint32_t user_level = 2;
                if (g_switches_on(game_support_by_user_ratio)) {
                    CDEBUG_LOG("adv[%lu] game support by user ratio", adv->idea_id);
                    const feed::feedas::new_dict::z::GameSupportByUserRatioDict::V* game_support_by_user_ratio_dict_ptr = NULL;
                    if ((game_support_by_user_ratio_dict_ptr = GameSupportByUserRatioDict::seek(adv->unit_id, unit_level))
                            != NULL) {
                        float unit_ratio = game_support_by_user_ratio_dict_ptr->reach_adjust_coe();
                        if (g_switches_on(game_support_mul_ratio)) {
                            adv->reach_adjust_coe *= unit_ratio;
                            adv->reach_adjust_coe = (adv->reach_adjust_coe > unit_ratio) ?
                                unit_ratio : adv->reach_adjust_coe;
                            CDEBUG_LOG("adv[%lu] game support by user mul reach_adjust_coe[%f]", 
                                adv->idea_id, adv->reach_adjust_coe);
                        } else {
                            adv->reach_adjust_coe = unit_ratio;
                            CDEBUG_LOG("adv[%lu] game support by user reach_adjust_coe[%f]",
                                adv->idea_id, adv->reach_adjust_coe);
                        }
                    } else if ((game_support_by_user_ratio_dict_ptr = GameSupportByUserRatioDict::seek(adv->user_id, 
                                    user_level)) != NULL) {
                        float user_ratio = game_support_by_user_ratio_dict_ptr->reach_adjust_coe();
                        if (g_switches_on(game_support_mul_ratio)) {
                            adv->reach_adjust_coe *= user_ratio;
                            adv->reach_adjust_coe = (adv->reach_adjust_coe > user_ratio) ?
                                user_ratio : adv->reach_adjust_coe;
                            CDEBUG_LOG("adv[%lu] game support by user mul reach_adjust_coe[%f]",
                                adv->idea_id, adv->reach_adjust_coe);
                        } else {
                            adv->reach_adjust_coe = user_ratio;
                            CDEBUG_LOG("adv[%lu] game support by user reach_adjust_coe[%f]",
                                adv->idea_id, adv->reach_adjust_coe);
                        }
                    }
                }

                
                //user reach_coe ,only for game support by cmatch
                if (g_switches_on(game_support_by_user_ratio_by_cmatch)) { 
                    float game_support_ratio = 1.0;
                    bool hint_flag = false;

                    //default
                    const int default_level = 0; 
                    const feed::feedas::new_dict::z::GameSupportRatioByCmatchDict::V* default_ratio_ptr = NULL;
                    if ((default_ratio_ptr = GameSupportRatioByCmatchDict::seek(adv->unit_id, unit_level, default_level)) != NULL) {
                        if (g_switches_on(game_support_by_user_ratio_by_cmatch_new)) {
                            game_support_ratio = default_ratio_ptr->reach_adjust_coe();
                            hint_flag = true;
                        } else {
                            adv->reach_adjust_coe = default_ratio_ptr->reach_adjust_coe();
                            CDEBUG_LOG("unitid[%lu] game support default reach_adjust_coe[%f]",
                                adv->unit_id, adv->reach_adjust_coe);
                        }
                    } else if ((default_ratio_ptr = GameSupportRatioByCmatchDict::seek(adv->user_id, user_level, 
                                    default_level)) != NULL) {
                        if (g_switches_on(game_support_by_user_ratio_by_cmatch_new)) {
                            game_support_ratio = default_ratio_ptr->reach_adjust_coe();
                            hint_flag = true;
                        } else {
                            adv->reach_adjust_coe = default_ratio_ptr->reach_adjust_coe();
                            CDEBUG_LOG("userid[%lu] game support default reach_adjust_coe[%f]",
                                adv->user_id, adv->reach_adjust_coe);
                        }
                    }
                    //cmatch
                    const feed::feedas::new_dict::z::GameSupportRatioByCmatchDict::V* game_support_ratio_ptr = NULL;
                    const feed::feedas::new_dict::z::GameSupportRatioCmatchLevelDict::V* game_support_cmatch_level_ptr = NULL;
                    if ((game_support_cmatch_level_ptr = GameSupportRatioCmatchLevelDict::seek(src_id))
                           != NULL){
                        int cmatch_level = game_support_cmatch_level_ptr->level();     
                        if ((game_support_ratio_ptr = GameSupportRatioByCmatchDict::seek(adv->unit_id, 
                            unit_level, cmatch_level)) != NULL) {
                            if (g_switches_on(game_support_by_user_ratio_by_cmatch_new)) {
                                game_support_ratio = game_support_ratio_ptr->reach_adjust_coe();
                                hint_flag = true;
                            } else {
                                adv->reach_adjust_coe = game_support_ratio_ptr->reach_adjust_coe();
                                CDEBUG_LOG("unitid[%lu] game support non default src_id[%u] reach_adjust_coe[%f]",
                                    adv->unit_id, src_id, adv->reach_adjust_coe);
                            }
                        } else if ((game_support_ratio_ptr = GameSupportRatioByCmatchDict::seek(adv->user_id, 
                            user_level, cmatch_level)) != NULL) {
                            if (g_switches_on(game_support_by_user_ratio_by_cmatch_new)) {
                                game_support_ratio = game_support_ratio_ptr->reach_adjust_coe();
                                hint_flag = true;
                            } else {
                                adv->reach_adjust_coe = game_support_ratio_ptr->reach_adjust_coe();
                                CDEBUG_LOG("userid[%lu] game support non default src_id[%u] reach_adjust_coe[%f]",
                                    adv->user_id, src_id, adv->reach_adjust_coe);
                            }
                        }
                    }

                    if (g_switches_on(game_support_by_user_ratio_by_cmatch_new) && hint_flag) {
                        ocpc_bid_ratio *= game_support_ratio;
                        CDEBUG_LOG("adv[%lu] game_support_ratio[%f] ocpc_bid_ratio[%f]",
                            adv->idea_id, game_support_ratio, ocpc_bid_ratio);
                    }
                } 

                // adjust ocpc bid_ratio by placeid
                if (g_switches_on(enable_adjust_bid_ratio_by_placeid)) {
                    CDEBUG_LOG("before place_ocpc_bid_ratio_adjust: placeid[%s] ocpc_bid_ratio[%0.2f]",
                                     TD(q_ctx).aspreq_data.place_id, ocpc_bid_ratio);
                    ocpc_bid_ratio = ocpc_bid_ratio * place_ocpc_bid_ratio;
                    CDEBUG_LOG("after place_ocpc_bid_ratio_adjust: placeid[%s] place_bid_ratio[%0.2f] ocpc_bid_ratio[%0.2f]",
                                     TD(q_ctx).aspreq_data.place_id, place_ocpc_bid_ratio, ocpc_bid_ratio);
                }

                adv->ocpc_bid_ratio = ocpc_bid_ratio;
                CDEBUG_LOG("adv ideaid[%lu] get ocpc_bid_ratio[%0.1f]", 
                        adv->idea_id, adv->ocpc_bid_ratio);
                float roiq = (float)adv->roiq / Q_FACTOR;
                uint32_t ocpc_bid = adv->ocpc_bid;
                float reach_adjust_coe = adv->reach_adjust_coe;
                float price_adjust_coe = adv->price_adjust_coe;

                float ocpx_bid_ratio = ocpc_bid_ratio;
                if (g_switches_on(enable_roi_optimize)) {
                    if (store_roi_smart_bid(q_ctx, gid, params, adv, extra_params, run_level)) {
                        ocpc_bid = adv->roi_ocpc_bid;
                        CDEBUG_LOG("adv[%lu] roi_ocpc_bid[%u] post_sum_pay[%u] post_trans_num[%u]",
                            adv->unit_id, adv->roi_ocpc_bid, adv->post_sum_pay, adv->post_trans_num);
                        if (g_switches_on(roi_optimize_unable_reach_adjust_coe)) {
                            reach_adjust_coe = 1.0;
                            CDEBUG_LOG("adv[%lu] reach_adjust_coe[%f] changed to reach_adjust_coe[%f]",
                                adv->unit_id, adv->reach_adjust_coe, reach_adjust_coe);
                        }
                    }
                }

                if (g_switches_on(use_ocpm_bid_ratio) && using_ocpm_roiq) {
                    if (params->ocpm_bid_ratio() > 0) {
                        ocpx_bid_ratio *= params->ocpm_bid_ratio();
                        CDEBUG_LOG("adv[%lu] hit ocpm, set bid_ratio=[%0.6f]", 
                                          adv->idea_id, ocpx_bid_ratio);
                    }

                }
                if (g_switches_on(new_ocpm_roiq_field) && using_ocpm_roiq && adv->ocpm_roiq > 0) {
                    roiq = (float)adv->ocpm_roiq / Q_FACTOR;
                    CDEBUG_LOG("adv[%lu] use ocpm_roiq as charge_mode[%u]", 
                                      adv->idea_id, adv->charge_mode);
                }
                
                if (g_switches_on(author_ad_mtids_amend_bid)) {
                    if (is_src_in_config(PD()->global_params_conf->author_ad_integrate_srcids(), TD(q_ctx).aspreq_data.src_id[0]) 
                            && is_src_in_config(PD()->global_params_conf->author_ad_amend_bid_mtids(), adv->mt_id)) {
                        CDEBUG_LOG("cur adv[%lu] srcid[%u] mt_id[%u] roiq amend",
                                adv->idea_id, TD(q_ctx).aspreq_data.src_id[0], adv->mt_id);
                        roiq = 1.0;
                    }
                }

                if (adv->is_author_ad_integrate_ads) {
                    ocpx_bid_ratio = 1.0;
                    CDEBUG_LOG("cur adv[%u] is author_ad_integrate_ad and ocpx_bid_ratio amend [%.2f]",
                            adv->user_id, ocpx_bid_ratio);
                }

                if (!g_switches_on(deeplink_first_interactive_control_new) && 
                        g_switches_on(deeplink_first_interactive_control) &&
                        adv->trans_type == TRANS_TYPE_DEEPLINK) {
                    float deeplink_hour_bid_ratio = 1.0;
                    float deeplink_show_bid_ratio = 1.0;
                    CDEBUG_LOG("deeplink adv[%u] ocpx_bid_ratio[%.2f]", adv->user_id, ocpx_bid_ratio);
                    if (get_deeplink_hour_show_bid_ratio(q_ctx, adv, deeplink_hour_bid_ratio, deeplink_show_bid_ratio)) {
                        ocpx_bid_ratio = ocpx_bid_ratio * deeplink_hour_bid_ratio * deeplink_show_bid_ratio;
                        CDEBUG_LOG("deeplink adv[%u] ocpx_bid_ratio[%.2f]", adv->user_id, ocpx_bid_ratio);
                    }
                }

                // 自动出价单元取消反馈系数
                if (g_switches_on(autobid_with_cpa) && adv->is_cancel_feedback_coe) {
                    reach_adjust_coe = 1.0;
                    adv->reach_adjust_coe = 1.0;
                    CDEBUG_LOG("adv[%llu] is auto_bid, cancel feedback[%.2f]", adv->unit_id, adv->reach_adjust_coe);
                }

                if (g_switches_on(newadv_explore_autobid)){
                    CDEBUG_LOG("adv[%llu] autobid explore cancel feedback is_explore[%d]",
                            adv->unit_id, adv->is_auto_bid_explore);
                    if ( adv->is_auto_bid_explore){
                        reach_adjust_coe = 1.0;
                        adv->reach_adjust_coe = 1.0;
                        CDEBUG_LOG("adv[%llu] is auto_bid explore_srcid, cancel feedback[%.2f]", adv->unit_id, adv->reach_adjust_coe);
                    }
                }

                if (g_switches_on(enable_shallow_reach_adjust_coe)) {
                    adv->shallow_reach_adjust_coe = adv->reach_adjust_coe;
                    CDEBUG_LOG("unitid[%lu] use shallow_reach_adjust_coe[%f] and reach_adjust_coe[%f]",
                            adv->unit_id, adv->shallow_reach_adjust_coe, adv->reach_adjust_coe);
                }

                // unit-cmath level bid-ratio(price/bid)
                if (g_switches_on(enable_unit_bidratio)) {
                    CDEBUG_LOG("unit_br before adv[%llu] ratio[%f]",
                            adv->unit_id, ocpx_bid_ratio);
                    uint32_t cmatch = TD(q_ctx).aspreq_data.cmatch[0];
                    const feed::feedas::new_dict::z::UnitBidRatioDict::V* res_ptr = NULL;
                    if ((res_ptr = UnitBidRatioDict::seek(adv->unit_id, cmatch)) != NULL) {
                        float unit_bid_ratio = res_ptr->unit_bid_ratio();
                        ocpx_bid_ratio = unit_bid_ratio;
                    }
                    CDEBUG_LOG("unit_br after adv[%llu] ratio[%f]",
                            adv->unit_id, ocpx_bid_ratio);
                }

                const std::string& skip_adjust_billing_ratio_srcid_list = 
                    PD()->global_params_conf->skip_adjust_billing_ratio_srcid_list();  
                if (g_switches_on(enable_adjust_billing_ratio_by_cmatch) &&
                        !is_src_in_config(skip_adjust_billing_ratio_srcid_list, src_id)) {
                    float billing_ratio = 1.3;
                    int cmatch_level = 10;//defalut level = 10
                    auto* ocpx_feedback_cmatch_level_dict_ptr = OcpxFeedbackCmatchLevelDict::seek(src_id);
                    if (ocpx_feedback_cmatch_level_dict_ptr != NULL) {
                        cmatch_level = ocpx_feedback_cmatch_level_dict_ptr->level();
                    }
                    auto* billing_ratio_unit_ptr = BillingRatioByCmatchDict::seek(adv->unit_id, UNITID_DIM, cmatch_level); 
                    auto* billing_ratio_user_ptr = BillingRatioByCmatchDict::seek(adv->user_id, USERID_DIM, cmatch_level);
                    if (billing_ratio_unit_ptr != NULL) {
                        billing_ratio = billing_ratio_unit_ptr->billing_ratio();
                    } else if (billing_ratio_user_ptr != NULL) {
                        billing_ratio = billing_ratio_user_ptr->billing_ratio();
                    }
                    adv->bid = (uint32_t) (ocpc_bid * roiq * billing_ratio);
                    CDEBUG_LOG("unitid[%lu] userid[%lu] cmatch_level[%u] billing ratio[%f]", 
                            adv->unit_id, adv->user_id, cmatch_level, billing_ratio);
                } else if (g_switches_on(enable_calc_first_price) && 
                        !is_src_in_config(skip_adjust_billing_ratio_srcid_list, src_id)) {
                    float billing_ratio = 1.0;
                    int cmatch_level = 10;//defalut level = 10
                    TD(q_ctx).first_price_ratio = params->ocpx_bid_ratio();
                    auto* ocpx_feedback_cmatch_level_dict_ptr = OcpxFeedbackCmatchLevelDict::seek(src_id);
                    if (ocpx_feedback_cmatch_level_dict_ptr != NULL) {
                        cmatch_level = ocpx_feedback_cmatch_level_dict_ptr->level();
                    }
                    auto* billing_ratio_unit_ptr = BillingRatioByCmatchDict::seek(adv->unit_id, UNITID_DIM, cmatch_level); 
                    if (billing_ratio_unit_ptr != NULL) {
                        billing_ratio = billing_ratio_unit_ptr->billing_ratio();
                        if (g_switches_on(newadv_explore_autobid)) {
                            CDEBUG_LOG("adv[%llu] autobid explore cancel billingratio feedback is_explore[%d]",
                                    adv->unit_id, adv->is_auto_bid_explore);
                            if (adv->is_auto_bid_explore){
                                billing_ratio = 1.0;
                                CDEBUG_LOG("adv[%llu] is auto_bid explore_srcid, cancel billingratio feedback[%.2f]",
                                        adv->unit_id, billing_ratio);
                            }
                        }
                        adv->bid = (uint32_t) (ocpc_bid * roiq * billing_ratio * params->ocpx_bid_ratio());
                        adv->charge_method_tag = FIRST_PRICE;
                        adv->reach_adjust_coe = billing_ratio;
                        adv->shallow_reach_adjust_coe = adv->reach_adjust_coe;
                        CDEBUG_LOG("unitid[%lu] cmatch_level[%u] billing ratio[%f] ocpx_bid_ratio[%f]", 
                            adv->unit_id, cmatch_level, billing_ratio, params->ocpx_bid_ratio());
                        if (g_switches_on(set_final_ocpx_bid_ratio)){
                            ocpx_bid_ratio = params->ocpx_bid_ratio();
                            CDEBUG_LOG("userid[%lu] cmatch_level[%u] final_ocpx_bid_ratio[%f]",
                                adv->user_id, cmatch_level, ocpx_bid_ratio);
                        }
                    } else {
                        auto* billing_ratio_user_ptr = BillingRatioByCmatchDict::seek(adv->user_id, USERID_DIM, cmatch_level);
                        if (billing_ratio_user_ptr != NULL) {
                            billing_ratio = billing_ratio_user_ptr->billing_ratio();
                            if (g_switches_on(newadv_explore_autobid)) {
                                CDEBUG_LOG("adv[%llu] autobid explore cancel billingratio feedback is_explore[%d]",
                                        adv->unit_id, adv->is_auto_bid_explore);
                                if (adv->is_auto_bid_explore){
                                    billing_ratio = 1.0;
                                    CDEBUG_LOG("adv[%llu] is auto_bid explore_srcid, cancel billingratio feedback[%.2f]",
                                            adv->unit_id, billing_ratio);
                                }
                            }
                            adv->bid = (uint32_t) (ocpc_bid * roiq * billing_ratio * params->ocpx_bid_ratio());
                            adv->charge_method_tag = FIRST_PRICE;
                            adv->reach_adjust_coe = billing_ratio;
                            adv->shallow_reach_adjust_coe = adv->reach_adjust_coe;
                            CDEBUG_LOG("userid[%lu] cmatch_level[%u] billing ratio[%f] ocpx_bid_ratio[%f]", 
                                adv->user_id, cmatch_level, billing_ratio, params->ocpx_bid_ratio());
                            if (g_switches_on(set_final_ocpx_bid_ratio)){
                                ocpx_bid_ratio = params->ocpx_bid_ratio();
                                CDEBUG_LOG("userid[%lu] cmatch_level[%u] final_ocpx_bid_ratio[%f]",
                                    adv->user_id, cmatch_level, ocpx_bid_ratio);
                            }
                        } else {
                            adv->bid = (uint32_t) (ocpc_bid  * roiq * reach_adjust_coe *
                                price_adjust_coe * ocpx_bid_ratio);
                            CDEBUG_LOG("unitid[%lu] has not been selected calc first price", adv->unit_id);
                            if (g_switches_on(enable_float_bid)) {
                                adv->float_bid = (float) (ocpc_bid  * roiq * reach_adjust_coe *
                                    price_adjust_coe * ocpx_bid_ratio);
                                CDEBUG_LOG("unitid[%lu] has float_bid[%f]", adv->unit_id, adv->float_bid);
                            }
                        }
                    }
                } else {
                    adv->bid = (uint32_t) (ocpc_bid  * roiq * reach_adjust_coe *
                                            price_adjust_coe * ocpx_bid_ratio);
                    if (g_switches_on(enable_float_bid)) {
                        adv->float_bid = (float) (ocpc_bid  * roiq * reach_adjust_coe *
                            price_adjust_coe * ocpx_bid_ratio);
                        CDEBUG_LOG("unitid[%lu] has float_bid[%f]", adv->unit_id, adv->float_bid);
                    }
                }

                // bes low bid replace asroiq by ctcvrq to promote multi_sort_rank_score
                if (g_switches_on(enable_low_bid_bsroiq_replace_asroiq)) {
                    if (adv->bid_type == OCPC_BID_TYPE && adv->ocpc_level == OCPC_SECOND_LEVEL) {
                        const int ctcvrq_default_value = PD()->global_params_conf->ctcvrq_default_value();;
                        const int bsroiq_default_value = PD()->global_params_conf->bsroiq_default_value();;
                        uint32_t ctcvrq_value = adv->ctcvrq_value;
                        uint32_t bid_threshold = 0;
                        uint32_t bid_upper_bound = 0;
                        double bid_ratio = 1.0;
                        const feed::feedas::new_dict::z::AdjustLowBidBsroiq::V* result_ptr = NULL;
                        bool is_hit_flag = false;

                        if ((result_ptr = AdjustLowBidBsroiq::seek(UNITID_DIM_NEW, adv->unit_id)) != NULL) {
                            is_hit_flag = true;
                        } else if ((result_ptr = AdjustLowBidBsroiq::seek(USERID_DIM_NEW, adv->user_id)) != NULL) {
                            is_hit_flag = true;
                        }

                        CDEBUG_LOG("low_bid: adv[%llu] is_hit_flag[%d] ctcvrq_value[%lu] ctcvrq_default_value[%lu] "
                                "bsroiq_default_value[%lu]", adv->unit_id, is_hit_flag, 
                                ctcvrq_value, ctcvrq_default_value, bsroiq_default_value);

                        if (is_hit_flag && ctcvrq_value != 0 && ctcvrq_value != ctcvrq_default_value
                                    && ctcvrq_value != bsroiq_default_value) {
                            bid_threshold = result_ptr->bid_threshold();
                            bid_upper_bound = result_ptr->bid_upper_bound();
                            bid_ratio = result_ptr->bid_ratio();
                            CDEBUG_LOG("adv[%lu] hit adjust low_bid bsroiq dict, bid threshold[%u] upper_bound[%u]", 
                                    adv->unit_id, bid_threshold, bid_upper_bound);

                            float ctcvrq = static_cast<float>(adv->ctcvrq_value) / Q_FACTOR;
                            CDEBUG_LOG("adv[%lu] before adjust bid, ocpc_bid[%u] roiq[%.4f] reach_adjust_coe[%.4f] "
                                    "price_adjust_coe[%.4f] ocpx_bid_ratio[%.4f] bid_ratio[%.4f] ctcvrq[%.4f] before_bid[%u]", 
                                    adv->unit_id, ocpc_bid, roiq, reach_adjust_coe, price_adjust_coe, 
                                    ocpx_bid_ratio, bid_ratio, ctcvrq, adv->bid());
                            if ((adv->bid < bid_threshold) && (ctcvrq > roiq)) {
                                adv->bes_low_roiq_bid = (uint32_t) (ocpc_bid  * ctcvrq * reach_adjust_coe *
                                        price_adjust_coe * ocpx_bid_ratio * bid_ratio);
                                adv->is_low_bid_bsroiq_replace_asroiq = true;
                                td._bes_adv_bsroiq_replace_asroiq = true;
                                adv->bes_low_bid_threshold = bid_threshold;
                                adv->bes_low_bid_upper_bound = bid_upper_bound;
                                adv->bes_low_bid_ratio = bid_ratio;
                                CDEBUG_LOG("after adjust adv[%lu] bes_low_roiq_bid[%u] is_replace_by_bsroiq[%d]", 
                                        adv->unit_id, adv->bes_low_roiq_bid, adv->is_low_bid_bsroiq_replace_asroiq);

                                if (adv->bes_low_roiq_bid > bid_upper_bound) {
                                    adv->bes_low_roiq_bid = bid_upper_bound;
                                    CDEBUG_LOG("after limit max adv[%lu] bid_upper_bound[%u] adv bes_low_roiq_bid[%u]", 
                                            adv->unit_id, bid_upper_bound, adv->bes_low_roiq_bid);
                                }
                            }
                        }
                    }
                }

                if (g_switches_on(pay_roi_optimize_mingtou)
                        && feedpayq_roi_bid(q_ctx, params, adv)) {
                    uint32_t ocpc_feedpayq_bid = (uint32_t) (adv->feedpayq_roi_bid_weight * adv->feedpayq_bid
                            + (1 - adv->feedpayq_roi_bid_weight) * ocpc_bid);
                    adv->bid = (uint32_t) (ocpc_feedpayq_bid  * roiq * reach_adjust_coe *
                                                price_adjust_coe * ocpx_bid_ratio);
                    CDEBUG_LOG("adv[%lu] feedpayq_roi_bid_weight[%f] feedpayq_bid[%u] "
                                     "ocpc_bid[%u] ocpc_feedpayq_bid[%u] bid[%u] "
                                     "roiq[%f] reach_adjust_coe[%f] price_adjust_coe[%f] "
                                     "ocpx_bid_ratio[%f]",
                                     adv->idea_id, adv->feedpayq_roi_bid_weight, adv->feedpayq_bid,
                                     ocpc_bid, ocpc_feedpayq_bid, adv->bid(),
                                     roiq, reach_adjust_coe, price_adjust_coe, ocpx_bid_ratio);
                }

                if (g_switches_on(enable_ltvq_multi_class) && adv->ltvq_multi_class_flag == 1 && ltvq_multi_class_bid_ratio(q_ctx, params, adv)) {
                    adv->bid *= adv->ltvq_multi_class_bid_ratio;
                    CDEBUG_LOG("adv[%lu] ltvq_multi_class_flag[%u] ltvq_multi_class_his[%u] "
                                     "ltvq_multi_class_bid_ratio[%f] bid[%u]",
                                     adv->idea_id, adv->ltvq_multi_class_flag, adv->ltvq_multi_class_his,
                                     adv->ltvq_multi_class_bid_ratio, adv->bid());
                }

                if (g_switches_on(add_new_ocpc_into_k)) {
                    adv->final_ocpx_bid_ratio = ocpx_bid_ratio;
                }
                
                if (g_switches_on(ocpc_sort_bid)) {
                    float roi_sortq = (float) adv->roi_sortq / Q_FACTOR;
                    float ocpc_sort_bid = ocpc_bid * roi_sortq;
                    if (g_switches_on(ocpc_sort_bid_use_bidratio))  {
                        ocpc_sort_bid *= ocpx_bid_ratio;
                    }
                    if (g_switches_on(ocpc_sort_bid_use_feedback)) {
                        ocpc_sort_bid *= reach_adjust_coe * price_adjust_coe;
                    }
                    adv->ocpc_sort_bid = (uint32_t) (ocpc_sort_bid);
                }
                CDEBUG_LOG("adv unitid[%lu] hit ocpc, set bid=[%u], ocpc_bid[%u], roiq[%0.6f]"
                        "reach_adjust_coe[%0.6f], price_adjust_coe[%0.6f] ocpc_bid_ratio[%0.6f]"
                        "roi_sortq[%u], ocpc_sort_bid[%u]", 
                        adv->unit_id, adv->bid(), adv->ocpc_bid, roiq, 
                        adv->reach_adjust_coe, adv->price_adjust_coe, ocpx_bid_ratio,
                        adv->roi_sortq, adv->ocpc_sort_bid);

                std::string bottom_bid_srcids = params->bottom_bid_srcids();
                if (params->is_active_bottom_bid() && 
                        is_src_in_config(bottom_bid_srcids, src_id)) {
                    uint32_t ocpc_min_bid_threshold = params->ocpc_minbid_threshold();
                    if (adv->bid < ocpc_min_bid_threshold) {
                        uint32_t ocpc_bottom_bid = params->ocpc_bottom_bid();
                        uint32_t before_adjust = adv->bid;
                        adv->bid = ocpc_bottom_bid;
                        CDEBUG_LOG("adv unitid[%lu] set bottom_bid before:[%d],after[%d]",
                                adv->unit_id, before_adjust, adv->bid());
                    }
                }
            } else {
                float obid_ratio = adv->obid_ratio;
                uint32_t roiq = adv->roiq;
                if (g_switches_on(use_ocpm_bid_ratio) && using_ocpm_roiq) {
                    if (params->ocpm_bid_ratio() > 0) {
                        obid_ratio *= params->ocpm_bid_ratio();
                        CDEBUG_LOG("adv[%lu] hit ocpm, set bid_ratio=[%0.6f]", 
                                          adv->idea_id, obid_ratio);
                    }
                }
                if (g_switches_on(new_ocpm_roiq_field) && using_ocpm_roiq) {
                    roiq = adv->ocpm_roiq;
                    CDEBUG_LOG("adv[%lu] use ocpm_roiq as charge_mode[%u]", 
                                      adv->idea_id, adv->charge_mode);
                }
                adv->bid = (uint32_t) (adv->ocpc_bid * obid_ratio * roiq / Q_FACTOR);
                CDEBUG_LOG("adv unitid[%lu] hit ocpc,set bid=[%u], ocpc_bid[%u], "
                        "obid_ratio[%f], roiq[%u]", adv->unit_id, adv->bid(),
                        adv->ocpc_bid, obid_ratio, roiq);

                if (g_switches_on(add_new_ocpc_into_k)) {
                    adv->final_ocpx_bid_ratio = obid_ratio;
                }
            }

            if (g_switches_on(enable_ocpc_manual_bidratio)) {
                CDEBUG_LOG("ideaid[%lu],before_adjust[%u]",adv->idea_id,adv->bid());
                adv->bid = (uint32_t) (adv->bid * adv->ocpc_manual_bidratio);
                CDEBUG_LOG("ideaid[%lu],manual_bidratio[%.1f],after_adjust[%u]",
                        adv->idea_id,adv->ocpc_manual_bidratio,adv->bid());
                if (g_switches_on(add_new_ocpc_into_k)) {
                    adv->final_ocpx_bid_ratio *= adv->ocpc_manual_bidratio;
                }
            }

            if (g_switches_on(en_ocpc_level_bid_ratio)) {
                CDEBUG_LOG("ideaid[%lu], before_adjust[%u]", adv->idea_id, adv->bid());
                adv->bid = (uint32_t) (adv->bid * adv->ocpc_level_bid_ratio);
                CDEBUG_LOG("ideaid[%lu], ocpc_level_bid_ratio[%.1f], after_adjust[%u]",
                        adv->idea_id, adv->ocpc_level_bid_ratio, adv->bid());
                if (g_switches_on(add_new_ocpc_into_k)) {
                    adv->final_ocpx_bid_ratio *= adv->ocpc_level_bid_ratio;
                }
            }

            if (adv->match_type == MATCH_TYPE_OCPC_ANN) {
                CDEBUG_LOG("ideaid[%lu], before_adjust[%u]", adv->idea_id, adv->bid());
                adv->bid = (uint32_t) (adv->bid * adv->ocpclab_stage_level_bid_ratio);
                CDEBUG_LOG("ideaid[%lu], ocpclab_stage_level_bid_ratio[%.2f], after_adjust[%u]",
                           adv->idea_id, adv->ocpclab_stage_level_bid_ratio, adv->bid());
                if (g_switches_on(add_new_ocpc_into_k)) {
                    adv->final_ocpx_bid_ratio *= adv->ocpclab_stage_level_bid_ratio;
                }
            }
            if (g_switches_on(enable_cuid_tag_and_user_source) 
                    && 1 == params->is_adjust_ocpc_bid_by_tag_or_usersource()) {
                adv->tag_usersource_ocpc_discount_ratio = 
                    get_tag_usersource_discount_ratio(q_ctx, OCPC_BID_TYPE,
                            adv->tag_usersource_discount_type);
                CDEBUG_LOG("the ocpc_score:[%.2f]", adv->tag_usersource_ocpc_discount_ratio);
                CDEBUG_LOG("the ocpc discount_type:[%u]", adv->tag_usersource_discount_type);
                adv->bid = (uint32_t)adv->bid * adv->tag_usersource_ocpc_discount_ratio;
                if (g_switches_on(add_new_ocpc_into_k)) {
                    adv->final_ocpx_bid_ratio *= adv->tag_usersource_ocpc_discount_ratio;
                }
            }
            int exp_flag = 0;
            if (g_switches_on(enable_ocpc_game_trade_info)) {
                uint32_t game_trade1 = PD()->global_params_conf->ocpc_game_trade1();
                if (adv->trade1 == game_trade1
                        && adv->bid_type == OCPC_BID_TYPE
                        && adv->ocpc_level == OCPC_SECOND_LEVEL) {
                    exp_flag = 1;
                    CDEBUG_LOG("adv[%lu] hit trade condition and update ocpc_bid_ratio, trade[%u], exp_flag[%u]", 
                            adv->idea_id, adv->trade1, exp_flag);
                }
            }
            if (g_switches_on(enable_ocpc_game_favor_cuid) &&
                    (adv->mining_type == MINING_TYPE_GAME_SP || exp_flag == 1) &&
                    adv->favor_bidratio > 0) {
                CDEBUG_LOG("before game favor adjust adv[%lu]'s bid[%u]", adv->idea_id, adv->bid());
                adv->bid = (uint32_t) (adv->bid * adv->favor_bidratio);
                CDEBUG_LOG("after game favor adjust adv[%lu]'s bid[%u], ratio[%.2f]", 
                        adv->idea_id, adv->bid(), adv->favor_bidratio);
                if (g_switches_on(add_new_ocpc_into_k)) {
                    adv->final_ocpx_bid_ratio *= adv->favor_bidratio;
                }
            }
            if (g_switches_on(enable_ocpc_explore) 
                    && adv->ocpc_explore_status == HIT_WHITELIST
                    && adv->bid < adv->minbid) {
                CDEBUG_LOG("adv[%lu] hit ocpc explore:before bid[%u],minbid[%u]", adv->idea_id, adv->bid(), adv->minbid);
                uint32_t max_minbid = max(uint32_t(0), params->ocpc_max_minbid());
                adv->bid = min(adv->minbid + 1, max_minbid); 
                adv->ocpc_explore_status = SET_BID_AS_MINBID;
                CDEBUG_LOG("adv[%lu] hit ocpc explore:after bid[%u]", adv->idea_id, adv->bid());
            }
            
            if (g_switches_on(deeplink_first_interactive_control_new) &&
                    adv->trans_type == TRANS_TYPE_DEEPLINK) {
                float deeplink_hour_bid_ratio = 1.0;
                float deeplink_show_bid_ratio = 1.0;
                CDEBUG_LOG("deeplink adv[%u] bid[%u]", adv->user_id, adv->bid());
                if (get_deeplink_hour_show_bid_ratio(q_ctx, adv, deeplink_hour_bid_ratio, deeplink_show_bid_ratio)) {
                    adv->bid = (uint32_t) (adv->bid * deeplink_hour_bid_ratio * deeplink_show_bid_ratio);
                    adv->final_ocpx_bid_ratio = adv->final_ocpx_bid_ratio * deeplink_hour_bid_ratio * deeplink_show_bid_ratio;
                    CDEBUG_LOG("deeplink adv[%u] bid[%u] final_ocpx_bid_ratio[%.2f]", 
                            adv->user_id, adv->bid(), adv->final_ocpx_bid_ratio);
                }
            }
            if (g_switches_on(limit_bid_obid) && !g_switches_on(check_limit_bid)) {
                float limit_ratio = PD()->global_params_conf->limit_bid_obid_ratio();
                if (g_switches_on(deeplink_ads_jump_limit_bid_obid) &&
                        adv->trans_type == TRANS_TYPE_DEEPLINK) {
                    limit_ratio = PD()->global_params_conf->wake_up_ads_limit_bid_obid_ratio();
                    CDEBUG_LOG("wake up adv[%lu] limit_ratio[%.2f]", adv->idea_id, limit_ratio);
                }
                uint32_t limit_bid = (uint32_t)(limit_ratio * adv->ocpc_bid);
                CDEBUG_LOG("limit_bid_obid adv[%lu] bid[%u] ocpc_bid[%u] limit_ratio[%f] limit_bid[%u]",
                                adv->idea_id, adv->bid(), adv->ocpc_bid, limit_ratio, limit_bid);
                if (adv->bid > limit_bid) {
                    CDEBUG_LOG("adv[%lu] cal bid[%u] reach_adjust_coe[%.2f]",
                            adv->unit_id, adv->bid(), adv->reach_adjust_coe);
                    if (g_switches_on(deeplink_reach_coe_adjust) 
                            && adv->trans_type == TRANS_TYPE_DEEPLINK
                            && adv->bid > 0){
                        adv->reach_adjust_coe *= (float(limit_bid) / float(adv->bid));
                        CDEBUG_LOG("adv[%lu] limit_bid[%u] bid[%u] deeplink_reach_coe_adjust[%.2f]",
                                adv->unit_id, limit_bid, adv->bid(), adv->reach_adjust_coe);
                    }
                    
                    if (g_switches_on(bes_fix_deep_double_coef)
                            && adv->bid > 0) {
                        adv->bid_before_limit = adv->bid;
                        CDEBUG_LOG("adv[%lu] record bid_before_limit[%u] from bid[%u] before limit[%u].",
                                adv->idea_id, adv->bid_before_limit,
                                adv->bid(), limit_bid);
                    }

                    if (g_switches_on(bes_fix_deep_double_coef) && adv->float_bid > 0) {
                        if (g_switches_on(enable_float_bid)) {
                            adv->float_bid_before_limit = adv->float_bid;
                            CDEBUG_LOG("adv[%lu] record float_bid_before_limit[%f] from float_bid[%f] before limit[%u].",
                                adv->idea_id, adv->float_bid_before_limit, adv->float_bid, limit_bid);
                        }
                    }
                    
                    adv->bid = limit_bid;
                    CDEBUG_LOG("limit_bid_obid set adv[%lu] new_bid[%u]",
                            adv->idea_id, adv->bid());
                    
                    if (g_switches_on(enable_float_bid)) {
                        adv->float_bid = float(limit_bid);
                        CDEBUG_LOG("limit_bid_obid set adv[%lu] new_bid[%f]",
                            adv->idea_id, adv->float_bid);
                    }
                    if (g_switches_on(add_new_ocpc_into_k)) {
                        adv->final_ocpx_bid_ratio = limit_ratio;
                    }
                }
            }
            //对深度转化广告,当深度出价权重大于ocpc_deep_adjust_min_weight, 将浅层反馈改为深层反馈.
            CDEBUG_LOG("adv[%lu] ocpc_deep_bid_weight[%f] reach_adjust_coe[%f] ocpc_deep_ad_coef[%f] bid[%u]",
                    adv->unit_id, adv->ocpc_deep_bid_weight, adv->reach_adjust_coe, adv->ocpc_deep_ad_coef,
                    adv->bid());
            if (g_switches_on(prepose_deep_feedback)) {
                if (g_switches_on(set_deep_ocpx_readjust_info) && 
                        adv->reach_adjust_coe > 1e-6 &&
                        adv->ocpc_deep_ad_coef > 1e-6 &&
                        adv->ocpc_deep_ad_bid_coef &&
                        adv->ocpc_deep_bid_weight >= PD()->global_params_conf->ocpc_deep_adjust_min_weight()) {
                    if (g_switches_on(record_deep_adv_ori_info)) {
                        adv->ori_reach_adjust_coe = adv->reach_adjust_coe;
                        adv->ori_reach_adjust_coe_tag = adv->reach_adjust_coe_tag;
                        adv->reach_adjust_coe = adv->ocpc_deep_ad_coef;
                        adv->reach_adjust_coe_tag = DEEP_FEEDBACK_TYPE;
                        CDEBUG_LOG("adv[%lu] reach_adjust_coe[%.2f] reach_adjust_coe_tag[%u] ocpc_deep_ad_coef[%.2f]",
                                adv->idea_id, adv->reach_adjust_coe, adv->reach_adjust_coe_tag, adv->ocpc_deep_ad_coef);
                    }
                    adv->bid = (uint32_t)((adv->bid / adv->reach_adjust_coe) * adv->ocpc_deep_ad_coef);
                    adv->is_swap_deep_feedback = true;
                    CDEBUG_LOG("adv[%lu] convert bid[%u]", adv->unit_id, adv->bid());
                }
            }
            // 有新加修改bid_ratio的逻辑，请联系zhangmeng16
            // 有新加修改bid_ratio的逻辑，请联系zhangmeng16
            // 有新加修改bid_ratio的逻辑，请联系zhangmeng16
            if (g_switches_on(add_new_ocpc_into_k)) {
                CDEBUG_LOG("final_ocpx_bid_ratio:[%.2f]", adv->final_ocpx_bid_ratio);
            }

            {
                adv->pricesort_score = adv->pricesort_q * adv->bid;
                adv->multarget_pricesort_score = adv->pricesort_q * adv->bid - adv->ue_loss;
                CDEBUG_LOG("ideaid[%lu],ue_loss[%0.1f],multarget_pricesort_score[%0.1f]",
                        adv->idea_id, adv->ue_loss, adv->multarget_pricesort_score);
                CDEBUG_LOG("adv[%lu], bid_ratio[%f], ori_bid[%u], bid[%u], pricesort_score[%lu]",
                        adv->idea_id, adv->bid_ratio, adv->ori_bid, adv->bid(), adv->pricesort_score);
            }
        }
    }

    // 测试BES流量的low_bid广告 ctcvrq替换roiq, 目前主要是测试功能, 后验验证效果会会删掉
    if (g_switches_on(enable_low_bid_bsroiq_replace_asroiq) && td._bes_adv_bsroiq_replace_asroiq) {

        /*** 1.寻找top1 adv***/
        advt_data_t* adv_top1 = NULL;
        adv_top1 = find_top_adv(advlist);
        if (adv_top1 == NULL) {
            CDEBUG_LOG("top1 adv is NULL!");
            return 0;
        }
        CDEBUG_LOG("bes_adv_bsroiq_replace_asroiq: find adv_top1[%llu] multarget_pricesort_score[%.1f]",
                adv_top1->idea_id, adv_top1->multarget_pricesort_score);

        /*** 2.判断top1 adv 是否超门槛, 如果未超过的话(类似补余流量), 则可以用bsroiq替换roiq生成的bid ***/
        const char* tu = TD(q_ctx).aspreq_data.chargelog[0].tu;
        const feed::feedas::new_dict::z::AdjustLowBidTuThr::V* result_ptr = NULL;

        if ((result_ptr = AdjustLowBidTuThr::seek(tu)) != NULL) {
            double cpm_thr = result_ptr->cpm_thr();
            CDEBUG_LOG("bes_adv_bsroiq_replace_asroiq: tu[%s] cpm_thr[%.1f]", tu, cpm_thr);

            if (adv_top1->multarget_pricesort_score < cpm_thr) {
                td._bes_pv_bsroiq_replace_asroiq = true;
                CDEBUG_LOG("bes_adv_bsroiq_replace_asroiq: "
                        "adv_top1[%lu] multarget_pricesort_score[%.1f] < cpm_thr[%.1f], "
                        "bes_pv_bsroiq_replace_asroiq[%u]", adv_top1->idea_id, adv_top1->multarget_pricesort_score, cpm_thr, 
                        td._bes_pv_bsroiq_replace_asroiq);
            }
        }

        CDEBUG_LOG("bes_adv_bsroiq_replace_asroiq: "
                "bes_pv_bsroiq_replace_asroiq[%u] bes_adv_bsroiq_replace_asroiq[%u]",
                td._bes_pv_bsroiq_replace_asroiq, td._bes_adv_bsroiq_replace_asroiq);

        /*** 3.采用ctcvrq替换roiq后生成的bid, 并更新cpm ***/
        if (td._bes_pv_bsroiq_replace_asroiq && td._bes_adv_bsroiq_replace_asroiq) {
            for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
                 advt_data_t* adv = *iter;

                if (adv->is_low_bid_bsroiq_replace_asroiq && adv->bid < adv->bes_low_roiq_bid) {
                    
                    uint32_t before_bid = adv->bid;
                    double before_multarget_pricesort_score = adv->multarget_pricesort_score;
                    adv->bid = adv->bes_low_roiq_bid;
                    adv->multarget_pricesort_score = adv->pricesort_q * adv->bid - adv->ue_loss;
                    CDEBUG_LOG("adv[%lu] hit bes_bsroiq_replace_asroiq, before_bid[%u] bid[%u], "
                            "before_multarget_pricesort_score[%.1f] multarget_pricesort_score[%.1f]", 
                            adv->idea_id, before_bid, adv->bid(), 
                            before_multarget_pricesort_score, adv->multarget_pricesort_score);
                }
            }
        }
    }
    return 0;
}

int bes_ocpc_bid_ratio_support(
    QueryContext* q_ctx,
    uint64_t gid,
    const PluginParams* params,
    adv_list_t* advlist,
    void* extra_params, int run_level)
{
    CHECK_STAT((advlist != NULL && params != NULL),
            -1, "advlist or params is null");
    uint32_t src_id = 0;
    // 使用run_level来获取srcid,插件能在gid和多广告位队列两种级别自适应
    src_id = get_src_by_run_level(q_ctx, gid, run_level);
    ThreadData& td = TD(q_ctx);

    const SrcParamsOcpcDesc* src_params_ocpc_desc = NULL;
    if (g_switches_on(src_params_ocpc_bid_ratio)) {
        // 使用run_level来获取srcid,插件能在gid和多广告位队列两种级别自适应
        src_id = get_src_by_run_level(q_ctx, gid, run_level);
        if (TD(q_ctx).aspreq_data.bes_stra.is_flow_level_req || 
                TD(q_ctx).aspreq_data.bes_stra.is_bes_level_req) {
            src_params_ocpc_desc = PD()->get_src_params_ocpc_desc_with_flow_level(src_id, 
                    TD(q_ctx).aspreq_data.bes_stra.bes_level);
        }
        // 如果不是分级流量，或者使用src_id&flow_level没找到配置，则用src_id去找配置
        if (src_params_ocpc_desc == NULL) {
            src_params_ocpc_desc = PD()->get_src_params_ocpc_desc(src_id);
        }
    }

    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
        advt_data_t* adv = *iter;
        if (!adv) continue;
        
        CDEBUG_LOG("ocpcz-trans_type bid_type[%u] ocpc_level[%u]", adv->bid_type, adv->ocpc_level);
        if (adv->bid_type == OCPC_BID_TYPE && adv->ocpc_level == OCPC_SECOND_LEVEL) {
            CDEBUG_LOG("adv[%u] bid before multiple ocpc_bid_ratio [%u].",
                        adv->idea_id, adv->bid());
            float ocpc_bid_ratio = params->ocpc_bid_ratio();
            CDEBUG_LOG("set params_ocpc_bid_ratio[%0.3f]", params->ocpc_bid_ratio());
            if (g_switches_on(src_params_ocpc_bid_ratio) && src_params_ocpc_desc && 
                    src_params_ocpc_desc->ocpc_bid_ratio() > 0) {
                ocpc_bid_ratio = src_params_ocpc_desc->ocpc_bid_ratio();
                CDEBUG_LOG("set ocpc_bid_ratio_mul_src[%0.3f]", src_params_ocpc_desc->ocpc_bid_ratio());
            }
            
            // 分trans_type调整ocpc_bid_ratio
            if (g_switches_on(ocpc_bid_ratio_by_transtype)) {
                const OcpcTranstypeInfo* ocpc_transtype_info = \
                            PD()->get_ocpc_transtype_info(src_id, adv->trans_type);
                if (ocpc_transtype_info != NULL) {
                    ocpc_bid_ratio = ocpc_transtype_info->ocpc_bid_ratio();
                    CDEBUG_LOG("adv ideaid[%lu] ocpc_bid_ratio=%.4f is changed by ocpc_transtype.conf", \
                                                adv->idea_id, ocpc_bid_ratio);
                } else {
                    CDEBUG_LOG("adv ideaid[%lu] ocpc_bid_ratio=%.4f is not changed by ocpc_transtype.conf", \
                                                adv->idea_id, ocpc_bid_ratio);
                }
            }

            // 分样式调整ocpc_bid_ratio
            if (g_switches_on(src_mt_bid_ratio_ocpc)) {
                //adjust bid_ratio by src_id and mt for ocpc
                float ori_bid_ratio = ocpc_bid_ratio;
                CDEBUG_LOG("adv[%lu] original ocpc bid_ratio[%f]", adv->idea_id, ori_bid_ratio);
                //使用run_level来获取srcid,插件能在gid和多广告位队列两种级别自适应
                src_id = get_src_by_run_level(q_ctx, gid, run_level);

                const MtInfoDesc* mt_info_desc = PD()->get_src_mt_info_desc(src_id, adv->mt_id);
    
                if (mt_info_desc && mt_info_desc->src_mt_ocpc_bid_ratio() > 1e-6) {
                    ocpc_bid_ratio = mt_info_desc->src_mt_ocpc_bid_ratio() * ori_bid_ratio;
                    CDEBUG_LOG("adv[%lu] change bid_ratio with src_mt_bid_ratio[%f]", 
                            adv->idea_id, ocpc_bid_ratio);
                }
            }

            if (g_switches_on(src_mt_form_prepose_ratio_adjust_ocpc)) {
                CDEBUG_LOG("adv[%lu] original bid_ratio[%f], src_id[%u]", adv->idea_id, ocpc_bid_ratio, adv->src_id);
                //使用run_level来获取srcid,插件能在gid和多广告位队列两种级别自适应
                src_id = get_src_by_run_level(q_ctx, gid, run_level);

                CDEBUG_LOG("adv[%lu] src_id[%u]", adv->idea_id, src_id);
                for (uint32_t i = 0; i < adv->adrest_newstyle_list.size(); i++) {
                    const NewstyleDesc* newstyle_mt_info_desc = PD()->get_src_mt_newstyle_info_desc(src_id, adv->mt_id, adv->adrest_newstyle_list[i].newstyle_id);

                    if (newstyle_mt_info_desc && newstyle_mt_info_desc->w() > 1e-6) {
                        ocpc_bid_ratio = newstyle_mt_info_desc->w() * ocpc_bid_ratio + newstyle_mt_info_desc->b();
                        CDEBUG_LOG("adv[%lu] change bid_ratio with src_mt_form_prepose_ratio_adjust_ocpc[%f]", 
                                adv->idea_id, ocpc_bid_ratio);
                    }
                }
            }

            // 973上针对直营电商调整ocpc_bid_ratio
            if (g_switches_on(enable_appsid_user_transtype_bidratio) 
                    && is_src_in_config(PD()->global_params_conf->appsid_user_transtype_dict_srcids(), src_id)) {
                uint32_t cmatch = TD(q_ctx).aspreq_data.cmatch[0];
                char* app_sid = TD(q_ctx).aspreq_data.chargelog[0].app_sid;
                char* tu = TD(q_ctx).aspreq_data.chargelog[0].tu;
                uint32_t userid = adv->user_id;
                uint32_t trans_type = adv->trans_type;
                float tmp_ocpc_bidratio = 0.0f;

                std::tuple<uint32_t, char*, char*, uint32_t, uint32_t> keys[] = 
                    {
                        {cmatch, app_sid, tu, userid, trans_type},
                        {cmatch, app_sid, tu, 0, trans_type},
                        {cmatch, app_sid, "*", userid, trans_type},
                        {cmatch, app_sid, "*", 0, trans_type},
                    };
                if (AppsidUserTranstypeBidratioDict::seek_any(keys, [&](const auto* item) {
                            tmp_ocpc_bidratio = item->ocpc_bid_ratio();
                            return true;
                        })
                    ) {
                    CDEBUG_LOG("cmatch[%u] appsid[%s] tu[%s] userid[%u] transtype[%u] hit bidratio[%.4f]", 
                            cmatch, app_sid, tu, userid, trans_type, tmp_ocpc_bidratio);
                } else {
                    CDEBUG_LOG("cmatch[%u] appsid[%s] tu[%s] userid[%u] transtype[%u] not hit dict", 
                                cmatch, app_sid, tu, userid, trans_type);
                }
                ocpc_bid_ratio *= (tmp_ocpc_bidratio < 1e-6) ? 1.0 : tmp_ocpc_bidratio;
                
            }

            // 程序化创意调整ocpc_bid_ratio
            if (g_switches_on(en_prog_ad_ocpc_bid_ratio) && src_params_ocpc_desc 
                    && (adv->is_program_idea || adv->is_prog_adv)) {
                float prog_ad_ocpc_bid_ratio = src_params_ocpc_desc->prog_ad_ocpc_bid_ratio();
                if (is_intvalue_in_config(src_params_ocpc_desc->transtype_list(), adv->trans_type)) {
                    prog_ad_ocpc_bid_ratio = prog_ad_ocpc_bid_ratio * src_params_ocpc_desc->prog_ad_ocpc_bid_ratio_transtype();
                    CDEBUG_LOG("adv transtype[%u], prog_ad_ocpc_bid_ratio_transtype[%0.2f], prog_ad_ocpc_bid_ratio[%0.2f]", 
                    adv->trans_type, src_params_ocpc_desc->prog_ad_ocpc_bid_ratio_transtype(), prog_ad_ocpc_bid_ratio);
                }

                if (is_intvalue_in_config(src_params_ocpc_desc->ftype_list(), adv->ad_lib_src)) {
                    prog_ad_ocpc_bid_ratio = prog_ad_ocpc_bid_ratio * src_params_ocpc_desc->prog_ad_ocpc_bid_ratio_ftype();
                    CDEBUG_LOG("adv ftype[%u], prog_ad_ocpc_bid_ratio_ftype[%0.2f], prog_ad_ocpc_bid_ratio[%0.2f]", 
                    adv->ad_lib_src, src_params_ocpc_desc->prog_ad_ocpc_bid_ratio_ftype(), prog_ad_ocpc_bid_ratio);
                }
                ocpc_bid_ratio = (prog_ad_ocpc_bid_ratio <= 1e-6) ? \ 
                    ocpc_bid_ratio : prog_ad_ocpc_bid_ratio * ocpc_bid_ratio;
                CDEBUG_LOG("adv ideaid[%lu] update ocpc_bid_ratio[%0.2f] by mul prog_ad_ocpc_bid_ratio[%0.2f]",
                adv->idea_id, ocpc_bid_ratio, prog_ad_ocpc_bid_ratio);
            }

            // 根据app安装状态调整ocpc_bid_ratio
            if (g_switches_on(bes_userid_install_bidratio_adjust)) {
                uint32_t cmatch = TD(q_ctx).aspreq_data.cmatch[0];
                const feed::feedas::new_dict::z::BesUseridInstallBidRatioDict::V* bes_app_adjust_ptr = NULL;
                if ((bes_app_adjust_ptr = BesUseridInstallBidRatioDict::seek(
                        adv->user_id, cmatch, adv->bes_app_install)) != NULL) {
                    adv->bes_app_install_bid_ratio = bes_app_adjust_ptr->bid_ratio();
                    ocpc_bid_ratio *= adv->bes_app_install_bid_ratio;
                    CDEBUG_LOG("adv[%lu] app_install[%u] cmatch[%u] adjust ocpc_bid_ratio[%.3f] "
                            "with bes_app_install_bid_ratio[%.3f]", adv->user_id, 
                            adv->bes_app_install, cmatch, ocpc_bid_ratio, adv->bes_app_install_bid_ratio);
                } else if ((bes_app_adjust_ptr = BesUseridInstallBidRatioDict::seek(
                        adv->user_id, 0, adv->bes_app_install)) != NULL) {
                    adv->bes_app_install_bid_ratio = bes_app_adjust_ptr->bid_ratio();
                    ocpc_bid_ratio *= adv->bes_app_install_bid_ratio;
                    CDEBUG_LOG("adv[%lu] app_install[%u] all cmatch adjust ocpc_bid_ratio[%.3f] "
                            "with bes_app_install_bid_ratio[%.3f]", adv->user_id,
                            adv->bes_app_install, ocpc_bid_ratio, adv->bes_app_install_bid_ratio);
                } else {
                    CDEBUG_LOG("adv[%lu] app_install[%u] not found in bes_userid_install_bid_ratio_dict",
                            adv->user_id, adv->bes_app_install);
                }
            }

            // 根据cpc出价调整ocpc_bid_ratio
            if (g_switches_on(bes_rta_bid_adv_adjust) 
                    && adv->rta_bid_type == RTA_BID 
                    && TD(q_ctx).pv_cpc_rta_bid > 0) {
                float bes_rta_bid_adjust_ratio = PD()->global_params_conf->bes_rta_bid_adjust_ratio();
                if (BesRtaBidUseridDict::seek(adv->user_id, adv->bid_type) != NULL) {
                    uint32_t tmp_bid = adv->ocpc_bid * ((float)adv->roiq / Q_FACTOR);
                    CDEBUG_LOG("calc adv[%lu] ocpc_bid[%u] roiq[%u] -> bid[%u]", 
                            adv->user_id, adv->ocpc_bid, adv->roiq, tmp_bid);
                    //计算cpcbid和bid间的差值
                    if (tmp_bid > 0) {
                        float rta_bid_ratio = bes_rta_bid_adjust_ratio * TD(q_ctx).pv_cpc_rta_bid / tmp_bid;
                        adv->rta_bid_ratio = rta_bid_ratio > 1.0 ? rta_bid_ratio : 1.0;
                        float bes_rta_bid_ratio_thr = PD()->global_params_conf->bes_rta_bid_ratio_thr();
                        if (adv->rta_bid_ratio > bes_rta_bid_ratio_thr) {
                            adv->rta_bid_ratio = bes_rta_bid_ratio_thr;
                        }
                        CDEBUG_LOG("adv[%lu] set rta_bid_ratio[%.3f] by bes_rta_bid_ratio_thr[%.3f]",
                                adv->user_id, adv->rta_bid_ratio, bes_rta_bid_ratio_thr);
                        ocpc_bid_ratio *= adv->rta_bid_ratio;
                        CDEBUG_LOG("adv[%lu] adjust ocpc_bid_ratio[%.3f] with "
                                "bes_rta_bid_adjust_ratio[%.3f] * pv_cpc_bid[%u] / bid[%u] -> rta_bid_ratio[%.3f]", 
                                adv->user_id, ocpc_bid_ratio, bes_rta_bid_adjust_ratio, 
                                TD(q_ctx).pv_cpc_rta_bid, tmp_bid, adv->rta_bid_ratio);
                    }
                }
            }

            //rta分桶溢价系数
            if (g_switches_on(enable_bes_rta_adjust_ratio) && adv->is_need_rta_adjust) {
                ocpc_bid_ratio *= adv->bes_rta_adjust_ratio;
                CDEBUG_LOG("adv[%lu] rta_bid_type[%u] adjust ocpc_bid_ratio[%.3f] with bes_rta_adjust_ratio[%.3f]", 
                         adv->user_id, adv->rta_bid_type, ocpc_bid_ratio, adv->bes_rta_adjust_ratio);
            }

            // bid = bid * ocpc_bid_ratio
            if (g_switches_on(enable_ocpc_bid_ratio)){
                adv->ocpc_bid_ratio = ocpc_bid_ratio;
                CDEBUG_LOG("adv ideaid[%lu] get ocpc_bid_ratio[%0.1f]", 
                        adv->idea_id, adv->ocpc_bid_ratio);

                adv->bid *= ocpc_bid_ratio;
                CDEBUG_LOG("adv[%u] after multiple ocpc_bid_ratio bid[%u].",
                        adv->idea_id, adv->bid());
                
                // 修改bid后，调用计算multarget_pricesort_score插件
                bes_multarget_pricesort_score(adv);
                CDEBUG_LOG("adv[%u] bid[%u] pricesort_score[%lu] multarget_pricesort_score[%lu].",
                        adv->idea_id, adv->bid(), adv->pricesort_score, adv->multarget_pricesort_score);
            }
        }
    }
    return 0;
}

int bes_bid_trunc(
    QueryContext* q_ctx,
    uint64_t gid,
    const PluginParams* params,
    adv_list_t* advlist,
    void* extra_params, int run_level){

    CHECK_STAT((q_ctx != NULL && advlist != NULL && params != NULL),
              -1, "q_ctx or advlist or params is null");
    
    for (iterator it = advlist->begin(); it != advlist->end(); ++it) {
        advt_data_t* adv = *it;
        CHECK_STAT(adv, -1, "adv is null");

        // CPC/CPM广告, bid不可超过ori_bid
        if (adv->bid_type == CPC_BID_TYPE || adv->bid_type == CPM_BID_TYPE) {
            if (adv->bid > adv->ori_bid) {
                CDEBUG_LOG("cur adv[%llu], bid_type[%u], before_bid[%u]",
                        adv->idea_id, adv->bid_type, adv->bid());
                
                adv->bid = adv->ori_bid;
                CDEBUG_LOG("cur adv[%llu], bid_type[%u], ori_bid[%u], bid[%u]",
                        adv->idea_id, adv->bid_type, adv->ori_bid, adv->bid());
            }
        }

        // OCPC广告，bid不可超过客户原始ocpc_bid
        if (adv->bid_type == OCPC_BID_TYPE && adv->ocpc_level == OCPC_SECOND_LEVEL) {
            if (adv->bid > adv->ocpc_bid) {
                CDEBUG_LOG("cur adv[%llu], bid_type[%u], before_bid[%u]",
                        adv->idea_id, adv->bid_type, adv->bid());
                adv->bid = adv->ocpc_bid;
                CDEBUG_LOG("cur adv[%llu], bid_type[%u] ocpc_level[%u] ocpm_level[%u] charge_mode[%u], "
                        "ocpc_bid[%u], bid[%u]",
                        adv->idea_id, adv->bid_type, adv->ocpc_level, adv->ocpm_level, adv->charge_mode,
                        adv->ocpc_bid, adv->bid());
            }
        }

        // 修改bid后，调用计算multarget_pricesort_score插件
        bes_multarget_pricesort_score(adv);
        CDEBUG_LOG("adv[%u] bid[%u] pricesort_score[%lu] multarget_pricesort_score[%lu].",
                adv->idea_id, adv->bid(), adv->pricesort_score, adv->multarget_pricesort_score);
    }
    return 0;
}


bool get_ocpc_deep_relative_diff(advt_data_t* adv, const PluginParams* params, float &diff) {
    if (adv->ocpc_his_deeproiq <= 0) {
        CDEBUG_LOG("zero check skip!");
        return false;
    }

    // 后验转化率与期望转化率的diff
    float his_diff = 1.0;
    // 历史深浅度转化数置信判断
    if (adv->ocpc_his_deep_trans > 0 && adv->ocpc_his_deep_click > 0 &&
        adv->ocpc_his_deep_trans >= PD()->global_params_conf->ocpc_credit_deep_trans() &&
        adv->ocpc_his_deep_click >= PD()->global_params_conf->ocpc_credit_deep_click()) {
        float post_deep_cvr = (float)(adv->ocpc_his_deep_trans) / adv->ocpc_his_deep_click;
        his_diff = (float)(adv->ocpc_target_deep_cvr) / (Q_FACTOR * post_deep_cvr);
    }

    // 预估转化率的diff
    float estimate_diff = (float)(adv->deeproiq) / adv->ocpc_his_deeproiq;

    if (fabs(his_diff) < 1e-6) {
        CFATAL_LOG("his_diff is zero");
        return false;
    }
    diff = estimate_diff / his_diff;

    CDEBUG_LOG("unitid[%lu] his_diff[%f] estimate_diff[%f] diff[%f]",
                adv->unit_id, his_diff, estimate_diff, diff);
    return true;
}

bool get_ocpc_deep_bid_ratio(advt_data_t* adv, const PluginParams* params, float &bid_ratio) {
    if (adv->deeproiq <= 0 || adv->ocpc_target_deep_cvr <= 0) {
        CDEBUG_LOG("deeproiq or ocpc_target_deep_cvr is zero!");
        return false;
    }
    float diff = (float)(adv->deeproiq) / adv->ocpc_target_deep_cvr;
    if (g_switches_on(ocpc_deep_relative_diff)) {
        if (!get_ocpc_deep_relative_diff(adv, params, diff)) {
            return false;
        }
    }
    float ocpc_deep_bid_ratio_max = max(params->ocpc_deep_bid_ratio_max(), 1.0f);
    float ocpc_deep_bid_ratio_min = min(max(params->ocpc_deep_bid_ratio_min(), 0.0f), 1.0f);

    if (diff > 1.0) {
        bid_ratio = 1.0 + (diff - 1.0) * params->ocpc_deep_right_slope();
    } else {
        bid_ratio = 1.0 + (diff - 1.0) * params->ocpc_deep_left_slope();
    }

    if (bid_ratio > ocpc_deep_bid_ratio_max) {
        bid_ratio = ocpc_deep_bid_ratio_max;
    }
    if (bid_ratio < ocpc_deep_bid_ratio_min) {
        bid_ratio = ocpc_deep_bid_ratio_min;
    }
    CDEBUG_LOG("adv[%lu] deeproiq[%u] ocpc_target_deep_cvr[%u] "
                "ocpc_deep_bid_ratio_max[%f] ocpc_deep_bid_ratio_min[%f] "
                "ocpc_deep_right_slope[%f] ocpc_deep_left_slope[%f] " 
                "diff[%f] bid_ratio[%f]",
                adv->idea_id, adv->deeproiq, adv->ocpc_target_deep_cvr, 
                params->ocpc_deep_bid_ratio_max(), params->ocpc_deep_bid_ratio_min(),
                params->ocpc_deep_right_slope(), params->ocpc_deep_left_slope(), 
                diff, bid_ratio);
    return true;
}

int ocpc_deeproiq_bid(
    QueryContext* q_ctx,
    uint64_t gid,
    const PluginParams* params,
    adv_list_t* advlist,
    void* extra_params, int run_level)
{
    CHECK_STAT((advlist != NULL && params != NULL), -1, "advlist or params is null");
    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
        advt_data_t* adv = *iter;
        if (!adv) continue;
        if (!(adv->bid_type == OCPC_BID_TYPE && adv->ocpc_level == OCPC_SECOND_LEVEL && adv->is_ocpc_deep)) {
            CDEBUG_LOG("ocpc_deeproiq_bid skip, adv[%lu]", adv->idea_id);
            continue;
        }

        float bid_ratio = 1.0;
        if (!get_ocpc_deep_bid_ratio(adv, params, bid_ratio)) {
            bid_ratio = 1.0;
        }
        CDEBUG_LOG("adv[%lu] deeproiq[%u] ocpc_target_deep_cvr[%u] bid_ratio[%f] bid[%u]",
                    adv->idea_id, adv->deeproiq, adv->ocpc_target_deep_cvr, bid_ratio, adv->bid());
        adv->ocpc_deep_bid_ratio = bid_ratio;
        adv->bid = (uint32_t)(adv->bid * adv->ocpc_deep_bid_ratio);

        adv->pricesort_score = adv->pricesort_q * adv->bid;
        adv->multarget_pricesort_score = adv->pricesort_q * adv->bid - adv->ue_loss;
        CDEBUG_LOG("adv[%lu] bid[%u] pricesort_score[%lu] "
                    "ocpc_deep_bid_ratio[%f] multarget_pricesort_score[%f]", 
                    adv->idea_id, adv->bid(), adv->pricesort_score, 
                    adv->ocpc_deep_bid_ratio, adv->multarget_pricesort_score);
    }
    return 0;
}

extern char BES_DEEP_ROIQ_CALIBRATION_DICT[];
extern char BES_DEEPROIQ_LOGIT_DELTA_DICT[];
namespace {
inline int deep_adj_search(const uint32_t& cmatch, const uint64_t& key,
    const uint64_t& level, const std::string& tu, float& x) {
    CDEBUG_LOG("run deep_adj_search");
    
    const feed::feedas::new_dict::z::BesDeepRoiqLogitDeltaDict::V* deep_delta_dict_obj_ptr = NULL;
    if ((deep_delta_dict_obj_ptr = BesDeepRoiqLogitDeltaDict::seek(cmatch, key, level, tu.c_str())) == NULL) {
        CDEBUG_LOG("Dict bes_deep_roiq_logit_delta_dict cannot find "
            "cmatch[%u], key[%lu], level[%u], tu[%s], x[%f]", cmatch, key, level, tu.c_str(), x);
        return 1;         
    } 

    float k = deep_delta_dict_obj_ptr->k();
    float b = deep_delta_dict_obj_ptr->b();
    float logit = log(x / (1 - x));
    float x_new = 1 / (1 + exp(-k * logit - b));
    CDEBUG_LOG("Dict bes_deeproiq_logit_delta_dict cmatch[%u], key[%lu], level[%u], tu[%s], x[%f],"
            " k[%f], b[%f], new_x[%f]", cmatch, key, level, tu.c_str(), x, k, b, x_new);
    x = x_new;
    return 0;
}


inline int deep_adj_search(const uint32_t& cmatch, const uint64_t& key,
    const uint64_t& level, const std::string& tu, float& x, const uint32_t cache_adv_flag) {
    CDEBUG_LOG("run deep_adj_search");
    
    const feed::feedas::new_dict::z::BesDeepRoiqCalibrationDict::V* deep_dict_obj_ptr = NULL;
    uint32_t bin_num = 0;
    if ((deep_dict_obj_ptr = BesDeepRoiqCalibrationDict::seek(cmatch, key, level, tu.c_str(), cache_adv_flag)) == NULL) {
        CDEBUG_LOG("Dict bes_deep_roiq_calibrate_dict cannot find "
            "cmatch[%u], key[%lu], level[%u], tu[%s], cache_adv_flag[%u], x[%f]",
            cmatch, key, level, tu.c_str(), cache_adv_flag, x);
        return 1;         
    } 
    bin_num = deep_dict_obj_ptr->bucket_item_size(); 
    
    for (uint32_t i = 0; i < bin_num; ++i) {
        const auto& bucket = deep_dict_obj_ptr->bucket_item(i);
        float left = bucket.left();
        float right = bucket.right();
        float a = bucket.a();
        float b = bucket.b();
        if (x < left) {
            CDEBUG_LOG("Dict bes_deep_roiq_calibrate_dict "
                "cmatch[%u], key[%lu], level[%u], tu[%s], cache_adv_flag[%u], bin_idx[%u], x[%f],"
                " x less than inner lowest bound:%f",
                cmatch, key, level, tu.c_str(), cache_adv_flag, i, x, left);
            return -1;
        }
        if (x < right) {
            float cali_x = a  * x + b;
            CDEBUG_LOG("Dict bes_deep_roiq_calibrate_dict "
                "cmatch[%u], key[%lu], level[%u], tu[%s], cache_adv_flag[%u], bin_idx[%u], x[%f],"
                " x range found, a[%f], b[%f], cali_x[%f]",
                cmatch, key, level, tu.c_str(), cache_adv_flag, i, x, a, b, cali_x);
            x = cali_x;
            return 0;
        }
    }
    CDEBUG_LOG("Dict bes_deep_roiq_calibrate_dict "
                     "cmatch[%u], key[%lu], level[%u], tu[%s], x[%f], cache_adv_flag[%u]"
                     " not in range bound",
                     cmatch, key, level, tu.c_str(), cache_adv_flag, x);
    return -1;
}
}

char BES_OCPC_DEEP_BID_COEF_DICT[] = "bes_ocpc_deep_bid_coef_dict";
char BES_OCPC_DEEP_BID_TU_COEF_DICT[] = "bes_ocpc_deep_bid_tu_coef_dict";
char BES_OCPC_DEEP_BID_WEIGHT_DICT[] = "bes_ocpc_deep_bid_weight_dict";
char OCPC_DEEP_BID_WEIGHT_DICT[] = "ocpc_deep_bid_weight_dict";
char BES_RAW_BAGGING_INFO_DICT[] = "bes_raw_bagging_info_dict";
char BES_DEEP_ROIQ_PREM_DICT[] = "bes_deeproiq_prem_dict";
char BES_DEEP_ROIQ_PREM_DOUBLE_DICT[] = "bes_deeproiq_prem_double_dict";
extern char OCPC_DEEP_BID_COEF_DICT[];
int ocpc_deep_obid_pk(
    QueryContext* q_ctx,
    uint64_t gid,
    const PluginParams* params,
    adv_list_t* advlist,
    void* extra_params, int run_level)
{
    CHECK_STAT((advlist != NULL && params != NULL),
            -1, "advlist or params is null");
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    uint32_t cmatch = aspreq_data.cmatch[0];
    std::string tu_id = aspreq_data.chargelog[0].tu;
    static const uint32_t MAX_LEN = 32;
    char bes_level[MAX_LEN] = {0};
    snprintf(bes_level, MAX_LEN, "%u", aspreq_data.bes_stra.bes_level);
    uint32_t userid = 0;
    uint64_t planid = 0;
    uint64_t unitid = 0;
    uint32_t deep_trans_type = 0;
    int res = 0;
    uint32_t cache_adv_flag = 0;
    const feed::feedas::new_dict::z::BesDeepRoiqCalibrationDict::V* deep_dict_obj_ptr = NULL;
    const feed::feedas::new_dict::z::BesDeepRoiqLogitDeltaDict::V* deep_delta_dict_obj_ptr = NULL;
#define DEEP_SEARCH_DELTA(key, level, tu, deep_roiq) do \
    { \
        if (res == 2) break; \
        res = 0; \
        int ret = 0; \
        if (deep_roiq < 1 && deep_roiq > 0) { \
            ret = deep_adj_search(cmatch, key, level, tu, deep_roiq); \
            if (ret == 1) { \
                ret = deep_adj_search(cmatch, key, level, "0", deep_roiq); \
            } \
        } \
        if (ret == 0) { res = 0; break; } \
        res = 1; \
    } while(0)
 

#define DEEP_SEARCH(key, level, tu, deep_roiq, cache_adv_flag) do \
    { \
        if (res == 2) break; \
        res = 0; \
        int ret = 0; \
        if (g_switches_on(enable_bes_deep_roiq_calibrate)) { \
            ret = deep_adj_search(cmatch, key, level, tu, deep_roiq, cache_adv_flag); \
            if (ret == 1) { \
                ret = deep_adj_search(cmatch, key, level, "0", deep_roiq, cache_adv_flag); \
            } \
        } \
        if (ret == 0) { res = 0; break; } \
        res = 1; \
    } while(0)
 
#define DEEP_CONTINUE \
    if (res == 0) { \
        if (g_switches_on(enable_bes_deep_roiq_calibrate) || g_switches_on(enable_bes_deeproiq_logit_delta)) { \
            adv->deeproiq = deep_roiq * Q_FACTOR; \
            adv->bes_raw_deeproiq = deep_roiq * Q_FACTOR; \
            res = 2; \
        } \
    }

    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
        advt_data_t* adv = *iter;
        if (!adv) continue;
        if (!(g_switches_on(enable_ocpc_deep_obid_pk) &&
                adv->bid_type == OCPC_BID_TYPE &&
                adv->ocpc_level == OCPC_SECOND_LEVEL &&
                adv->is_ocpc_deep)) {
            CDEBUG_LOG("ocpc_deep_obid_pk skip, adv[%lu]", adv->idea_id);
            continue;
        }
        //先将深层反馈改为浅层反馈, 后面的逻辑会根据具体情况调整反馈逻辑
        if (adv->is_swap_deep_feedback &&
                adv->ocpc_deep_ad_coef > 1e-6) {
            adv->bid = (uint32_t)((adv->bid / adv->ocpc_deep_ad_coef) * adv->reach_adjust_coe);
            CDEBUG_LOG("adv[%lu] recover bid[%u]", adv->unit_id, adv->bid());
            if (g_switches_on(record_deep_adv_ori_info)) {
                adv->reach_adjust_coe = adv->ori_deep_adv_reach_adjust_coe;
                adv->reach_adjust_coe_tag = adv->ori_reach_adjust_coe_tag;
                CDEBUG_LOG("adv[%lu] recover reach_adjust_coe[%.2f] reach_adjust_coe_tag[%u]",
                        adv->idea_id, adv->reach_adjust_coe, adv->reach_adjust_coe_tag);
                adv->pricesort_score = adv->bid * adv->pricesort_q;
                adv->multarget_pricesort_score = adv->pricesort_q * adv->bid - adv->ue_loss;
            }
        }
        if (g_switches_on(unable_zero_deeproiq_pk) && adv->deeproiq == 0) continue;
        if (g_switches_on(unable_zero_deep_ocpc_bid_pk) && adv->deep_ocpc_bid == 0) continue;
        if (g_switches_on(ocpc_deep_white_usetype) && adv->ocpc_deep_from == OCPX_DEEP_FROM_OFFLINE_FULL_REVERSE) continue;

        if (g_switches_on(enable_bes_deep_roiq_calibrate) || g_switches_on(enable_bes_deeproiq_logit_delta)) {
            userid = adv->user_id;
            planid = adv->plan_id;
            unitid = adv->unit_id;
            deep_trans_type = adv->deep_trans_type;
        }

        if (g_switches_on(enable_bes_deep_roiq_calibrate) && adv->is_bes_cache_adv) {
            cache_adv_flag = 1;
        } else {
            cache_adv_flag = 0;
        }

        float shallow_roiq = (float)adv->roiq / Q_FACTOR;
        float deep_roiq = (float)adv->deeproiq / Q_FACTOR;
        uint32_t shallow_bid = (uint32_t)(adv->ocpc_bid * shallow_roiq);
        if ((g_switches_on(enable_bes_deep_roiq_calibrate) || g_switches_on(enable_bes_deeproiq_logit_delta)) && !g_switches_on(close_set_deep_cali_in_smartbid)) {
            adv->ori_deeproiq = adv->deeproiq;
        }
        
        if (!g_switches_on(close_set_deep_cali_in_smartbid)) {
            if (g_switches_on(enable_bes_deeproiq_logit_delta)) {
                CDEBUG_LOG("before logit delta, adv[%u], tu_id[%s], deeproiq[%f], raw deepq[%u], deepq[%u]",
                        adv->idea_id, tu_id.c_str(), deep_roiq, adv->bes_raw_deeproiq, adv->deeproiq);
                res = 0;
                // unitid is level 4
                DEEP_SEARCH_DELTA(unitid, 4, tu_id, deep_roiq);
                DEEP_CONTINUE;
                // planid is level 3
                DEEP_SEARCH_DELTA(planid, 3, tu_id, deep_roiq);
                DEEP_CONTINUE;
                // userid is level 2
                DEEP_SEARCH_DELTA(userid, 2, tu_id, deep_roiq);
                DEEP_CONTINUE;
                // deep_trans_type is level 1
                DEEP_SEARCH_DELTA(deep_trans_type, 1, tu_id, deep_roiq);
                DEEP_CONTINUE;
                // default value 0
                DEEP_SEARCH_DELTA(0, 0, tu_id, deep_roiq);
                DEEP_CONTINUE;

                adv->logit_delta_deeproiq = adv->deeproiq;
                CDEBUG_LOG("after logit delta, adv[%u], tu_id[%s], new_deeproiq[%f], new_raw deepq[%u],"
                        " new_deepq[%u], logit_delta_deeproiq[%u]",
                        adv->idea_id, tu_id.c_str(), deep_roiq, adv->bes_raw_deeproiq, adv->deeproiq, adv->logit_delta_deeproiq);
            }
        } else {
            CDEBUG_LOG("adv[%u] set deep cali q[%f] in data_prepare", 
                                adv->idea_id, deep_roiq);
        }

        if (!g_switches_on(close_set_deep_cali_in_smartbid)) {
            if (g_switches_on(enable_bes_deep_roiq_calibrate)) {
                CDEBUG_LOG("adv[%u], tu_id[%s], deeproiq[%f], raw deepq[%u], deepq[%u]",
                        adv->idea_id, tu_id.c_str(), deep_roiq, adv->bes_raw_deeproiq, adv->deeproiq);
                res = 0;
                // unitid is level 4
                DEEP_SEARCH(unitid, 4, tu_id, deep_roiq, cache_adv_flag);
                DEEP_CONTINUE;
                // planid is level 3
                DEEP_SEARCH(planid, 3, tu_id, deep_roiq, cache_adv_flag);
                DEEP_CONTINUE;
                // userid is level 2
                DEEP_SEARCH(userid, 2, tu_id, deep_roiq, cache_adv_flag);
                DEEP_CONTINUE;
                // deep_trans_type is level 1
                DEEP_SEARCH(deep_trans_type, 1, tu_id, deep_roiq, cache_adv_flag);
                DEEP_CONTINUE;
                // default value 0
                DEEP_SEARCH(0, 0, tu_id, deep_roiq, cache_adv_flag);
                DEEP_CONTINUE;
                CDEBUG_LOG("adv[%u], tu_id[%s], new_deeproiq[%f], new_raw deepq[%u], new_deepq[%u]",
                        adv->idea_id, tu_id.c_str(), deep_roiq, adv->bes_raw_deeproiq, adv->deeproiq);
            }
        } else {
            CDEBUG_LOG("adv[%u] set deep cali q[%f] in data_prepare", 
                                adv->idea_id, deep_roiq);
        }

        float bid_ratio = 1.0;
        float shallow_bid_float = adv->ocpc_bid * shallow_roiq;
        if (g_switches_on(fix_shallow_bid_bug)) {
            if (shallow_bid_float <= 1e-6) {
                CDEBUG_LOG("shallow_bid_float is 0,skip, adv[%lu]", adv->idea_id);
                continue;
            }
        } else if (shallow_bid == 0) {
            CDEBUG_LOG("shallow_bid is 0,skip, adv[%lu]", adv->idea_id);
            continue;
        }

        if (g_switches_on(fix_shallow_bid_bug)) {
            bid_ratio = (float)adv->bid / shallow_bid_float;
            
            if (g_switches_on(bes_fix_deep_double_coef) && adv->bid_before_limit > 0) {
                bid_ratio = (float)adv->bid_before_limit / shallow_bid_float;
                CDEBUG_LOG("adv[%lu] use unlimit bid[%u] instead bid[%u] got new ratio[%f].",
                        adv->idea_id, adv->bid_before_limit,
                        adv->bid(), bid_ratio);
            }
            
            CDEBUG_LOG("adv[%lu],shalow_roiq[%f],deep_roiq[%f],shallow_bid_f[%f],bid[%u],bid_ratio[%f]",
                adv->idea_id, shallow_roiq, deep_roiq, shallow_bid_float, adv->bid(), bid_ratio);

        } else {
            bid_ratio = (float)adv->bid / shallow_bid;
            CDEBUG_LOG("adv[%lu],shalow_roiq[%f],deep_roiq[%f],shallow_bid[%u],bid[%u],bid_ratio[%f]",
                adv->idea_id, shallow_roiq, deep_roiq, shallow_bid, adv->bid(), bid_ratio);
        }

        uint32_t deep_bid = 0;
        deep_bid = (uint32_t)(adv->deep_ocpc_bid * deep_roiq * shallow_roiq * bid_ratio);
        
        CDEBUG_LOG("adv[%lu],shalow_roiq[%f],deep_roiq[%f],shallow_bid[%u],bid[%u],bid_ratio[%f],deep_bid[%u]", 
            adv->idea_id, shallow_roiq, deep_roiq, shallow_bid, adv->bid(), bid_ratio,deep_bid);
        
        // 叠加eplay深转bid
        if (g_switches_on(add_eplay_deep_bid) && adv->is_ocpc_deep) {
            // for test
            CDEBUG_LOG("adv[%lu],eplay_deep_bid[%u], bid_ratio[%f]", adv->idea_id, adv->eplay_deep_bid, bid_ratio);
            adv->eplay_deep_bid = (uint32_t)(adv->eplay_deep_bid * bid_ratio);
            
            // eplay_deep_bid上限截断，防止q过高导致eplay_deep_bid过大；
            if (params->exchange_ratio_in_eplay_deep_bid() > EPS) {
                uint32_t max_eplay_deep_bid = (uint32_t)(deep_bid * params->exchange_ratio_in_eplay_deep_bid());
                adv->eplay_deep_bid = std::min(adv->eplay_deep_bid, max_eplay_deep_bid);
                CDEBUG_LOG("adv[%lu] eplay_deep_bid[%u], max_eplay_deep_bid[%u],  exchange_ratio_in_eplay_deep_bid[%f]",
                    adv->idea_id, adv->eplay_deep_bid, max_eplay_deep_bid, params->exchange_ratio_in_eplay_deep_bid()); 
            }

            deep_bid += adv->eplay_deep_bid;
            CDEBUG_LOG("adv[%lu], eplay_deep_bid[%u], deep_bid[%u].", 
                adv->idea_id, adv->eplay_deep_bid, deep_bid);
        }
        
        if (g_switches_on(ocpc_deep_into_print_simu)) {
            adv->shallow_bid = adv->bid;
            adv->deep_bid = deep_bid;
        }
        float ocpc_deep_obid_thrd_max = params->ocpc_deep_obid_thrd_max();
        float ocpc_deep_obid_thrd_min = params->ocpc_deep_obid_thrd_min();
        float ocpc_deep_obid_pk_ratio = params->ocpc_deep_obid_pk_ratio();
        if (g_switches_on(deep_obid_pk_ratio_by_deep_transtype)) {
            uint32_t src_id = get_src_by_run_level(q_ctx, gid, run_level);
            CHECK_STAT((PD() != NULL), -1, "PD is null");
            const OcpcDeepTranstypeInfo* ocpc_deep_transtype_info = \
                    PD()->get_ocpc_deep_transtype_info(src_id, adv->deep_trans_type);
            if (ocpc_deep_transtype_info != NULL) {
                ocpc_deep_obid_pk_ratio = ocpc_deep_transtype_info->ocpc_deep_bid_ratio();
                CDEBUG_LOG("adv ideaid[%lu] ocpc_deep_bid_ratio=%.4f is changed by ocpc_deep_transtype_conf", \
                        adv->idea_id, ocpc_deep_obid_pk_ratio);
            } else {
                CDEBUG_LOG("adv ideaid[%lu] ocpc_deep_bid_ratio=%.4f is not changed by ocpc_deep_transtype_conf", \
                        adv->idea_id, ocpc_deep_obid_pk_ratio);
            }
        }

        if (g_switches_on(ocpc_deep_ad_bid_coef) && adv->ocpc_deep_ad_bid_coef) {
            ocpc_deep_obid_thrd_max = adv->ocpc_deep_ad_thr_max;
            ocpc_deep_obid_thrd_min = adv->ocpc_deep_ad_thr_min;
            ocpc_deep_obid_pk_ratio *= adv->ocpc_deep_ad_pk_ratio;
            CDEBUG_LOG("set ad bid coef adv[%lu],ocpc_deep_obid_thrd_max[%f],"
                             "ocpc_deep_obid_thrd_min[%f],ocpc_deep_obid_pk_ratio[%f]",
                    adv->idea_id, ocpc_deep_obid_thrd_max, ocpc_deep_obid_thrd_min,
                    ocpc_deep_obid_pk_ratio);
        } else if (g_switches_on(ocpc_deep_ad_bid_coef_new)) {
            if (!g_switches_on(set_deep_ocpx_readjust_info)) {
                adv->ocpc_deep_ad_bid_coef = false;
                CDEBUG_LOG("if set ocpc_deep_ad_bid_coef, pass");
            }
            adv->ocpc_deep_cmatch_coef = ocpc_deep_obid_pk_ratio;
            uint32_t coef_cmatch_key = 0u;
            uint32_t src_id = get_src_by_run_level(q_ctx, gid, run_level);
            CHECK_STAT((PD() != NULL), -1, "PD is null");
            const OcpcDeepTranstypeInfo* ocpc_deep_transtype_info = \
                    PD()->get_ocpc_deep_transtype_info(src_id, adv->deep_trans_type);
            if (ocpc_deep_transtype_info != NULL) {
                coef_cmatch_key = ocpc_deep_transtype_info->coef_cmatch_key();
            }
            if (g_switches_on(bes_deeptrans_update_dict) &&
                    (is_src_in_config(PD()->global_params_conf->bes_deeptrans_update_dict_srcids(), src_id))) {
                // BES OcpcDeepBidCoefDict
                CDEBUG_LOG("in bes_ocpc_deep_bid_coef_dict");
                uint32_t hit_flag = 0;
                const feed::feedas::new_dict::z::BesOcpcDeepBidCoefDict::V* bes_ocpc_deep_bid_coef_dict_ptr = NULL;
                if (hit_flag == 0 && (bes_ocpc_deep_bid_coef_dict_ptr = 
                        BesOcpcDeepBidCoefDict::seek(UNITID_DIM, coef_cmatch_key, adv->unit_id)) != NULL) {
                    hit_flag = UNITID_DIM;
                } else if (hit_flag == 0 && (bes_ocpc_deep_bid_coef_dict_ptr =
                        BesOcpcDeepBidCoefDict::seek(PLANID_DIM, coef_cmatch_key, adv->plan_id)) != NULL) {
                    hit_flag = PLANID_DIM;
                } else if (hit_flag == 0 && (bes_ocpc_deep_bid_coef_dict_ptr =
                        BesOcpcDeepBidCoefDict::seek(USERID_DIM, coef_cmatch_key, adv->user_id)) != NULL) {
                    hit_flag = USERID_DIM;
                }
                if (hit_flag != 0 && bes_ocpc_deep_bid_coef_dict_ptr) {
                    adv->ocpc_deep_ad_bid_coef = true;
                    adv->ocpc_deep_ad_coef = bes_ocpc_deep_bid_coef_dict_ptr->pk_ratio();
                }
                CDEBUG_LOG("unitid[%lu] plan_id[%lu] user_id[%u] hit_flag[%u] bes_ocpc_deep_bid_coef_dict"
                           "ocpc_deep_cmatch_coef[%f] ocpc_deep_ad_coef[%f] is_set_ocpc_deep_ad_bid_coef[%u]",
                           adv->unit_id, adv->plan_id, adv->user_id, hit_flag,
                           adv->ocpc_deep_cmatch_coef, adv->ocpc_deep_ad_coef, adv->ocpc_deep_ad_bid_coef);
                
                if (g_switches_on(bes_deep_coef_add_tu_level)) {
                    // BES OcpcDeepBidTuCoefDict
                    const feed::feedas::new_dict::z::BesOcpcDeepBidTuCoefDict::V* bes_deep_coef_append_ptr = NULL;
                    hit_flag = 0;
                    if ((bes_deep_coef_append_ptr = BesOcpcDeepBidTuCoefDict::seek(
                                    DEEP_TU_DIM, adv->unit_id, aspreq_data.chargelog[0].tu)) != NULL) {
                        hit_flag = DEEP_TU_DIM;
                    } else if ((bes_deep_coef_append_ptr = BesOcpcDeepBidTuCoefDict::seek(
                                    EFFP_APPSID_DIM, adv->unit_id, aspreq_data.chargelog[0].app_sid)) != NULL) {
                        hit_flag = EFFP_APPSID_DIM;
                    }
                    if (hit_flag != 0 && bes_deep_coef_append_ptr) {
                        adv->ocpc_deep_ad_bid_coef = true;
                        adv->ocpc_deep_ad_coef = bes_deep_coef_append_ptr->reach_adjust_coe();
                    }
                    CDEBUG_LOG("unitid[%lu] appsid[%s] tu[%s] seek bes_ocpc_deep_bid_tu_coef_dict "
                            "got hit_flag[%u] ocpc_deep_ad_coef[%f] is_set_ocpc_deep_ad_bid_coef[%u]",
                            adv->unit_id, aspreq_data.chargelog[0].app_sid, 
                            aspreq_data.chargelog[0].tu, hit_flag,
                            adv->ocpc_deep_ad_coef, adv->ocpc_deep_ad_bid_coef);
                }
            } else {
                //在data_prepare设置反馈系数
                if (!g_switches_on(set_deep_ocpx_readjust_info)) {
                    uint32_t hit_flag = 0;
                    const feed::feedas::new_dict::z::OcpcDeepBidCoefDict::V* ocpc_deep_bid_coef_dict_ptr = NULL;
                    if (hit_flag == 0 && (ocpc_deep_bid_coef_dict_ptr = 
                            NewOcpcDeepBidCoefDict::seek(UNITID_DIM, coef_cmatch_key, adv->unit_id)) != NULL) {
                        hit_flag = UNITID_DIM;
                    } else if (hit_flag == 0 && (ocpc_deep_bid_coef_dict_ptr =
                            NewOcpcDeepBidCoefDict::seek(PLANID_DIM, coef_cmatch_key, adv->plan_id)) != NULL) {
                        hit_flag = PLANID_DIM;
                    } else if (hit_flag == 0 && (ocpc_deep_bid_coef_dict_ptr =
                            NewOcpcDeepBidCoefDict::seek(USERID_DIM, coef_cmatch_key, adv->user_id)) != NULL) {
                        hit_flag = USERID_DIM;
                    }
                    if (hit_flag != 0 && ocpc_deep_bid_coef_dict_ptr) {
                        adv->ocpc_deep_ad_bid_coef = true;
                        adv->ocpc_deep_ad_coef = ocpc_deep_bid_coef_dict_ptr->pk_ratio();
                    }
                    CDEBUG_LOG("unitid[%lu] plan_id[%lu] user_id[%u] hit_flag[%u]"
                            "ocpc_deep_cmatch_coef[%f] ocpc_deep_ad_coef[%f] is_set_ocpc_deep_ad_bid_coef[%u]",
                            adv->unit_id, adv->plan_id, adv->user_id, hit_flag, 
                            adv->ocpc_deep_cmatch_coef, adv->ocpc_deep_ad_coef, adv->ocpc_deep_ad_bid_coef);
                }
                //for first price auction
                if (g_switches_on(enable_calc_first_price) && adv->charge_method_tag == FIRST_PRICE) {
                    adv->ocpc_deep_ad_coef = adv->reach_adjust_coe;
                }
            }

            // 自动出价单元取消深层反馈系数
            if (g_switches_on(autobid_with_cpa) && adv->is_cancel_feedback_coe) {
                adv->ocpc_deep_ad_coef = 1.0;
                CDEBUG_LOG("adv[%llu] is auto_bid, cancel deep feedback[%.2f]",
                        adv->unit_id, adv->ocpc_deep_ad_coef);
            }

            //出价探索取消深层反馈系数
            if (g_switches_on(newadv_explore_autobid)) {
                CDEBUG_LOG("adv[%llu] autobid explore cancel deep feedback is_explore[%d]",
                        adv->unit_id, adv->is_auto_bid_explore);
                if (adv->is_auto_bid_explore) {
                    adv->ocpc_deep_ad_coef = 1.0;
                    CDEBUG_LOG("adv[%llu] is auto_bid explore_srcid, cancel deep feedback[%.2f]",
                            adv->unit_id, adv->ocpc_deep_ad_coef);
                }
            }
        }

        if (g_switches_on(pay_roi_optimize_antou)
                && feedpayq_roi_bid(q_ctx, params, adv)) {
            if (g_switches_on(pay_roi_optimize_fix)) {
                uint32_t roi_bagging_bid = (uint32_t)(adv->feedpayq_roi_bid_weight * adv->feedpayq_bid
                        + (1 - adv->feedpayq_roi_bid_weight) * adv->deep_ocpc_bid);
                adv->bid = (uint32_t)(roi_bagging_bid * deep_roiq * shallow_roiq * bid_ratio
                        * adv->ocpc_deep_ad_coef * adv->ocpc_deep_cmatch_coef);
            } else {
                adv->bid = (uint32_t)((adv->feedpayq_roi_bid_weight * adv->feedpayq_bid
                        + (1 - adv->feedpayq_roi_bid_weight) * deep_bid)
                        * adv->ocpc_deep_ad_coef * adv->ocpc_deep_cmatch_coef * bid_ratio);
            } 
            if (adv->reach_adjust_coe > 1e-6) {
                adv->bid = adv->bid / adv->reach_adjust_coe;
            }
            adv->pricesort_score = adv->pricesort_q * adv->bid;
            adv->multarget_pricesort_score = adv->pricesort_q * adv->bid - adv->ue_loss;
            CDEBUG_LOG("adv[%lu] hit pay_roi_optimize_antou with deep_ocpc_bid[%u] feedpayq[%u] "
                             "feedpayq_bid[%u] deep_bid[%u] "
                             "feedpayq_roi_bid_weight[%f] feedpayq_antou_roi_ratio[%u] "
                             "deep_ocpc_bid[%u] feedpayroiq[%u] "
                             "roiq[%f] deep_roiq[%f] "
                             "ocpc_deep_ad_coef[%.3f] ocpc_deep_cmatch_coef[%.3f] "
                             "bid_ratio[%.3f] reach_adjust_coe[%.3f] "
                             "bid[%u] pricesort_q[%lu] ue_loss[%lf] "
                             "pricesort_score[%lu] multarget_pricesort_score[%lf]",
                             adv->idea_id, adv->deep_ocpc_bid, adv->feedpayq,
                             adv->feedpayq_bid, deep_bid,
                             adv->feedpayq_roi_bid_weight, adv->feedpayq_antou_roi_ratio,
                             adv->deep_ocpc_bid, adv->feedpayroiq,
                             shallow_roiq, deep_roiq,
                             adv->ocpc_deep_ad_coef, adv->ocpc_deep_cmatch_coef,
                             bid_ratio, adv->reach_adjust_coe,
                             adv->bid(), adv->pricesort_q, adv->ue_loss,
                             adv->pricesort_score, adv->multarget_pricesort_score);
            continue;
        }

        if (ocpc_deep_obid_thrd_max < 0 
                || ocpc_deep_obid_thrd_min < 0
                || ocpc_deep_obid_pk_ratio <= 0
                || adv->ocpc_deep_cmatch_coef <= 1e-6
                || adv->ocpc_deep_ad_coef <= 1e-6) {
            CWARNING_LOG("ocpc_deep_obid_pk params illegal");
            return 0;
        }

        if (g_switches_on(ocpc_deep_ad_pk_ratio_to_log)) {
            adv->ocpc_deep_bid_ratio = ocpc_deep_obid_pk_ratio;
            CDEBUG_LOG("set ocpc_deep_ad_pk_ratio adv[%lu] ocpc_deep_ad_pk_ratio[%f]",
                        adv->unit_id, adv->ocpc_deep_bid_ratio);
        }

        uint32_t max_deep_bid = (uint32_t)(adv->bid * ocpc_deep_obid_thrd_max);
        uint32_t min_deep_bid = (uint32_t)(adv->bid * ocpc_deep_obid_thrd_min);
        if (g_switches_on(ocpc_deep_linear_weighted_bid)) {
            float ocpc_deep_bid_weight = params->ocpc_deep_bid_weight();
            uint32_t pass_adjust_weight = 0;
            if (g_switches_on(get_ocpc_deep_bid_weight_from_dict)) {
                ThreadData& td = TD(q_ctx);
                aspreq_data_t& aspreq_data = td.aspreq_data;
                uint32_t cmatch = aspreq_data.cmatch[0];
                const feed::feedas::new_dict::z::OcpcDeepBidWeight::V* deep_bid_weight_ptr = NULL;
                CDEBUG_LOG("get_ocpc_deep_bid_weight_from_dict adv[%u] deep_trans_type[%u] cmatch[%u]",
                        adv->unit_id, adv->deep_trans_type, cmatch);
                if (g_switches_on(share_deep_bid_weight)) {
                    cmatch = 0u;
                    CDEBUG_LOG("share_deep_bid_weight and cmatch reset 0");
                }
                //暂时不提前到data_preparre
                if (g_switches_on(get_param_from_ocpc_deep_transtype)) {
                    uint32_t src_id = get_src_by_run_level(q_ctx, gid, run_level);
                    CHECK_STAT((PD() != NULL), -1, "PD is null");
                    const OcpcDeepTranstypeInfo* ocpc_deep_transtype_info = \
                            PD()->get_ocpc_deep_transtype_info(src_id, adv->deep_trans_type);
                    if (ocpc_deep_transtype_info != NULL) {
                        cmatch = ocpc_deep_transtype_info->cmatch_key();
                        ocpc_deep_bid_weight = ocpc_deep_transtype_info->ocpc_deep_bid_weight();
                        pass_adjust_weight = ocpc_deep_transtype_info->pass_deep_ocpc_status_adjust_weight();
                        CDEBUG_LOG("adv[%u] get cmatch[%u] ocpc_deep_bid_weight[%f] pass_adjust_weight[%u] from conf",
                                adv->unit_id, cmatch, ocpc_deep_bid_weight, pass_adjust_weight);
                    }
                }

                uint32_t src_id = get_src_by_run_level(q_ctx, gid, run_level);
                if (g_switches_on(bes_deeptrans_update_dict) &&
                        (is_src_in_config(PD()->global_params_conf->bes_deeptrans_update_dict_srcids(), src_id))) {
                    // BES OcpcDeepBidWeightDict
                    CDEBUG_LOG("in bes_ocpc_deep_bid_weight_dict");
                    const feed::feedas::new_dict::z::BesOcpcDeepBidWeightDict::V* bes_ocpc_deep_bid_weight_dict_ptr = NULL;
                    
                    bool bes_weight_set = false;
                    
                    if ((bes_ocpc_deep_bid_weight_dict_ptr = BesOcpcDeepBidWeightDict::seek(UNITID_DIM,
                                cmatch, adv->deep_trans_type, adv->unit_id)) != NULL) {
                        ocpc_deep_bid_weight = bes_ocpc_deep_bid_weight_dict_ptr->weight_value();
                        bes_weight_set = true;
                        CDEBUG_LOG("adv[%u] bes_ocpc_deep_bid_weight_dict[%f] found in UNITID_DIM",
                            adv->unit_id, bes_ocpc_deep_bid_weight_dict_ptr->weight_value());
                    } else if ((bes_ocpc_deep_bid_weight_dict_ptr = BesOcpcDeepBidWeightDict::seek(PLANID_DIM,
                                cmatch, adv->deep_trans_type, adv->plan_id)) != NULL) {
                        ocpc_deep_bid_weight = bes_ocpc_deep_bid_weight_dict_ptr->weight_value();
                        bes_weight_set = true;
                        CDEBUG_LOG("adv[%u] bes_ocpc_deep_bid_weight_dict[%f] found in PLANID_DIM",
                            adv->plan_id, bes_ocpc_deep_bid_weight_dict_ptr->weight_value());
                    } else if ((bes_ocpc_deep_bid_weight_dict_ptr = BesOcpcDeepBidWeightDict::seek(USERID_DIM,
                                cmatch, adv->deep_trans_type, adv->user_id)) != NULL) {
                        ocpc_deep_bid_weight = bes_ocpc_deep_bid_weight_dict_ptr->weight_value();
                        bes_weight_set = true;
                        CDEBUG_LOG("adv[%u] bes_ocpc_deep_bid_weight_dict[%f] found in USERID_DIM",
                            adv->user_id, bes_ocpc_deep_bid_weight_dict_ptr->weight_value());
                    } else if (g_switches_on(get_deep_weight_by_deep_tradeid) && (bes_ocpc_deep_bid_weight_dict_ptr = 
                                BesOcpcDeepBidWeightDict::seek(DEEP_TRADEID_DIM, cmatch, adv->deep_trans_type, 
                                    adv->deep_trade_id)) != NULL) {
                        ocpc_deep_bid_weight = bes_ocpc_deep_bid_weight_dict_ptr->weight_value();
                        bes_weight_set = true;
                        CDEBUG_LOG("adv[%u] deep_trade_id[%u] bes_ocpc_deep_bid_weight_dict[%f] "
                                   "found in DEEP_TRADEID_DIM",
                            adv->unit_id, adv->deep_trade_id, bes_ocpc_deep_bid_weight_dict_ptr->weight_value());
                    } else if ((bes_ocpc_deep_bid_weight_dict_ptr = BesOcpcDeepBidWeightDict::seek(0,
                                cmatch, adv->deep_trans_type, 0)) != NULL) {
                        ocpc_deep_bid_weight = bes_ocpc_deep_bid_weight_dict_ptr->weight_value();
                        bes_weight_set = true;
                        CDEBUG_LOG("adv[%u] bes_ocpc_deep_bid_weight_dict[%f] found in DIM_0",
                            adv->user_id, bes_ocpc_deep_bid_weight_dict_ptr->weight_value());
                    }
                    
                    if (g_switches_on(bes_independ_deep_weight) && bes_weight_set) {
                        adv->ocpc_deep_bid_weight = ocpc_deep_bid_weight;
                        CDEBUG_LOG("adv[%u] set bes_deep_weight[%f] from[%f] with bes_weight_set[%u].",
                                adv->unit_id, adv->ocpc_deep_bid_weight, ocpc_deep_bid_weight, bes_weight_set);
                    }
                } else {
                    //提前在data_prepare设置权重
                    if (g_switches_on(set_deep_ocpx_readjust_info) &&
                            g_switches_on(close_set_deep_weight_in_smartbid)) {
                        ocpc_deep_bid_weight = adv->ocpc_deep_bid_weight;
                        CDEBUG_LOG("adv[%lu] set deep weight[%f] in data_prepare", 
                                adv->unit_id, adv->ocpc_deep_bid_weight);
                    } else {
                        if ((deep_bid_weight_ptr = OcpcDeepBidWeight::seek(UNITID_DIM,
                                    cmatch, adv->deep_trans_type, adv->unit_id)) != NULL) {
                            ocpc_deep_bid_weight = deep_bid_weight_ptr->weight_value();
                            CDEBUG_LOG("adv[%u] ocpc_deep_bid_weight[%f] found in UNITID_DIM",
                                adv->unit_id, deep_bid_weight_ptr->weight_value());
                        } else if ((deep_bid_weight_ptr = OcpcDeepBidWeight::seek(PLANID_DIM,
                                    cmatch, adv->deep_trans_type, adv->plan_id)) != NULL) {
                            ocpc_deep_bid_weight = deep_bid_weight_ptr->weight_value();
                            CDEBUG_LOG("adv[%u] ocpc_deep_bid_weight[%f] found in PLANID_DIM",
                                adv->plan_id, deep_bid_weight_ptr->weight_value());
                        } else if ((deep_bid_weight_ptr = OcpcDeepBidWeight::seek(USERID_DIM,
                                    cmatch, adv->deep_trans_type, adv->user_id)) != NULL) {
                            ocpc_deep_bid_weight = deep_bid_weight_ptr->weight_value();
                            CDEBUG_LOG("adv[%u] ocpc_deep_bid_weight[%f] found in USERID_DIM",
                                adv->user_id, deep_bid_weight_ptr->weight_value());
                        } else if (g_switches_on(get_deep_weight_by_deep_tradeid) && (deep_bid_weight_ptr = 
                                    OcpcDeepBidWeight::seek(DEEP_TRADEID_DIM,
                                    cmatch, adv->deep_trans_type, adv->deep_trade_id)) != NULL) {
                            ocpc_deep_bid_weight = deep_bid_weight_ptr->weight_value();
                            CDEBUG_LOG("adv[%u] deep_trade_id[%u] ocpc_deep_bid_weight[%f] found in DEEP_TRADEID_DIM",
                                adv->unit_id, adv->deep_trade_id, deep_bid_weight_ptr->weight_value());
                        } else if ((deep_bid_weight_ptr = OcpcDeepBidWeight::seek(0,
                                cmatch, adv->deep_trans_type, 0)) != NULL) {
                            ocpc_deep_bid_weight = deep_bid_weight_ptr->weight_value();
                            CDEBUG_LOG("adv[%u] ocpc_deep_bid_weight[%f] found in DIM_0",
                                adv->user_id, deep_bid_weight_ptr->weight_value());
                        }
                    }
                }
            }    
            if (g_switches_on(parse_deep_ocpc_status) && g_switches_on(adjust_weight_by_deep_ocpc_status) && (pass_adjust_weight == 0)) {
                if (adv->deep_ocpc_status == BIDDIND_BY_DEEP_BID) {
                    ocpc_deep_bid_weight = 1.0;
                    CDEBUG_LOG("deep_ocpc_status is [%u], set ocpc_deep_bid_weight[1.0]", adv->deep_ocpc_status);
                } else if (g_switches_on(use_default_bagging_deep_bid_weight) && adv->deep_ocpc_status == BIDDIND_BY_BAGGING_BID) {
                    if (1.0 - ocpc_deep_bid_weight <= 1e-6) {
                        ocpc_deep_bid_weight = params->default_bagging_deep_bid_weight_upper();
                        CDEBUG_LOG("ocpc_deep_bid_weight set by default_bagging_deep_bid_weight[%f]", params->default_bagging_deep_bid_weight_upper());
                    }
                    if (ocpc_deep_bid_weight < 1e-6) {
                        ocpc_deep_bid_weight = params->default_bagging_deep_bid_weight_lower();
                        CDEBUG_LOG("ocpc_deep_bid_weight set by default_bagging_deep_bid_weight[%f]", params->default_bagging_deep_bid_weight_lower());
                    }
                } else if (adv->deep_ocpc_status == BIDDIND_BY_SHALLOW_BID){
                    ocpc_deep_bid_weight = 0.0;
                    CDEBUG_LOG("deep_ocpc_status is [%u], set ocpc_deep_bid_weight[0.0]", adv->deep_ocpc_status);
                }
            }
            //提前在data_prepare设置权重
            if (g_switches_on(set_deep_ocpx_readjust_info) &&
                    g_switches_on(close_set_deep_weight_in_smartbid)) {
                ocpc_deep_bid_weight = adv->ocpc_deep_bid_weight;
                CDEBUG_LOG("ciliu adv[%lu] set deep weight[%f] in data_prepare", 
                        adv->unit_id, adv->ocpc_deep_bid_weight);
            } else {
                if (adv->need_optimize_deepcvr) {
                    CDEBUG_LOG("adv[%lu] optimize deepcvr ocpc_deep_bid_weight set 1.0", adv->unit_id);
                    ocpc_deep_bid_weight = 1.0;
                    if (g_switches_on(optimize_deepcvr_v2)) {
                        if (g_switches_on(optimize_deepcvr_exp_by_unitid) && adv->need_optimize_deepcvr) {
                            ocpc_deep_bid_weight = PD()->global_params_conf->optimize_deepcvr_wight();
                            CDEBUG_LOG("adv[%lu] need amend ocpc_deep_bid_weight", adv->unit_id);
                        } else {
                            ocpc_deep_bid_weight = PD()->global_params_conf->optimize_deepcvr_wight();
                        }
                        CDEBUG_LOG("adv[%lu] optimize deepcvr ocpc_deep_bid_weight set [%.1f]", adv->unit_id,
                                ocpc_deep_bid_weight);
                    }
                }
            }
            if (g_switches_on(deep_bid_info_to_tainlu)) {
                adv->ocpc_deep_bid_weight = ocpc_deep_bid_weight;
                CDEBUG_LOG("enable deep_bid_weight_log_print[%f]", adv->ocpc_deep_bid_weight);
            }
            float ocpc_deep_shallow_weight = 1.0 - ocpc_deep_bid_weight;
            float ocpc_deep_upper_bid_coef = params->ocpc_deep_upper_bid_coef();
            if (ocpc_deep_shallow_weight < 0 
                    || ocpc_deep_bid_weight < 0 
                    || ocpc_deep_upper_bid_coef < 0) {
                CWARNING_LOG("ocpc_deep_obid_pk weight illegal");
                return 0;
            }
            CDEBUG_LOG("adv[%u] bid[%u] deep_bid[%u] ocpc_deep_upper_bid_coef[%f]",
                    adv->idea_id, adv->bid(), deep_bid, ocpc_deep_upper_bid_coef);
            if (deep_bid > (uint32_t)(adv->bid * ocpc_deep_upper_bid_coef)) {
                adv->loser_bid = deep_bid;
                adv->is_deep_bid = 0;
                CDEBUG_LOG("deep_bid > bid * ocpc_deep_upper_bid_coef[%f]", params->ocpc_deep_upper_bid_coef());
            } else {
                adv->is_deep_bid = 1;
                adv->loser_bid = adv->bid;
                adv->bid = (uint32_t)(adv->bid * ocpc_deep_shallow_weight + deep_bid * ocpc_deep_bid_weight);
                CDEBUG_LOG("unitid[%lu] ocpc_deep_bagging bid[%u]", adv->unit_id, adv->bid());
                if (adv->need_optimize_deepcvr) {
                    bool ret = false;
                    if (g_switches_on(optimize_deepcvr_v2)) {
                        if (adv->need_optimize_deepcvr && g_switches_on(optimize_deepcvr_deep_coef_amend)) {
                            adv->ocpc_deep_ad_coef = 1.0;
                            CDEBUG_LOG("deep_coef amend ocpc_deep_ad_coef[%f]", adv->ocpc_deep_ad_coef);
                        }
                        if (g_switches_on(optimize_deepcvr_exp_by_unitid) && adv->need_optimize_deepcvr) {
                            ret = get_deep_bid_ratio_v2(adv, adv->optimize_deepcvr_bid_ratio);
                            CDEBUG_LOG("adv[%lu] need turing bid_ratio", adv->unit_id);
                        } else {
                            ret = get_deep_bid_ratio_v2(adv, adv->optimize_deepcvr_bid_ratio);
                        }
                    } else {
                        ret = get_deep_bid_ratio(adv, params, adv->optimize_deepcvr_bid_ratio);
                    }
                    if (ret) {
                        adv->bid = (uint32_t)(adv->bid * adv->optimize_deepcvr_bid_ratio);
                        CDEBUG_LOG("adv[%lu] get_deep_bid_ratio[%.2f] bid[%u]",
                                adv->unit_id, adv->optimize_deepcvr_bid_ratio, adv->bid());
                    }
                }
                if (g_switches_on(ocpc_deep_ad_bid_coef_new)) {
                    adv->bid = (uint32_t)(adv->bid * adv->ocpc_deep_cmatch_coef * adv->ocpc_deep_ad_coef);
                    CDEBUG_LOG("unitid[%lu] ocpc_deep_adjust bid[%u]", adv->unit_id, adv->bid());
                } else {
                    adv->bid = (uint32_t)(adv->bid * ocpc_deep_obid_pk_ratio);
                }
                if (g_switches_on(full_deep_bid_adjust_coe_tuning) &&
                        adv->reach_adjust_coe > 0 &&
                        fabs(ocpc_deep_bid_weight - 1.0) <= 1e-6) {
                    adv->bid = adv->bid / adv->reach_adjust_coe;
                    CDEBUG_LOG("full_deep_bid_adjust_coe_tuning reach_adjust_coe[%f] bid[%u]", 
                            adv->reach_adjust_coe, adv->bid());
                }
                
                // append_deepq prem for ciliu
                if(g_switches_on(bes_deep_roiq_prem_double)) {
                    // deep_bid = (uint32_t)(adv->deep_ocpc_bid * deep_roiq * shallow_roiq * bid_ratio);
                    // (1 + ratio * (deep_roiq * deep_ocpc_bid/ocpc_bid - 1))
                    const feed::feedas::new_dict::z::BesDeepRoiqPremDoubleDict::V* bes_deep_prem_dict_ptr = NULL;
                    bool hit_flag = false;
                    if ((bes_deep_prem_dict_ptr = BesDeepRoiqPremDoubleDict::seek(UNITID_DIM, cmatch,
                                    adv->deep_trans_type, adv->unit_id, aspreq_data.chargelog[0].tu)) != NULL) {
                        hit_flag = true;
                    } else if ((bes_deep_prem_dict_ptr = BesDeepRoiqPremDoubleDict::seek(UNITID_DIM, cmatch,
                                    adv->deep_trans_type, adv->unit_id, "*")) != NULL) {
                        hit_flag = true;
                    } else if ((bes_deep_prem_dict_ptr = BesDeepRoiqPremDoubleDict::seek(USERID_DIM, cmatch,
                                    adv->deep_trans_type, adv->user_id, aspreq_data.chargelog[0].tu)) != NULL) {
                        hit_flag = true;
                    } else if ((bes_deep_prem_dict_ptr = BesDeepRoiqPremDoubleDict::seek(USERID_DIM, cmatch,
                                    adv->deep_trans_type, adv->user_id, "*")) != NULL) {
                        hit_flag = true;
                    }
                    
                    if (hit_flag && bes_deep_prem_dict_ptr != NULL &&
                            adv->deep_ocpc_bid > 0 && adv->ocpc_bid > 0) {
                        float prem_uper_ratio = bes_deep_prem_dict_ptr->prem_uper_ratio();
                        float prem_uper_limit = bes_deep_prem_dict_ptr->prem_uper_limit();
                        float prem_down_ratio = bes_deep_prem_dict_ptr->prem_down_ratio();
                        float prem_down_limit = bes_deep_prem_dict_ptr->prem_down_limit();
                        
                        float target_dcvr = float(adv->ocpc_bid) / float(adv->deep_ocpc_bid);
                        if (deep_roiq >= target_dcvr) {
                            adv->deepq_prem_ratio = 1.0 + prem_uper_ratio * 
                                ((deep_roiq * adv->deep_ocpc_bid / adv->ocpc_bid) - 1.0);
                        } else {
                            adv->deepq_prem_ratio = 1.0 + prem_down_ratio *
                                ((deep_roiq * adv->deep_ocpc_bid / adv->ocpc_bid) - 1.0);
                        }
                        
                        adv->deepq_prem_ratio = min(prem_uper_limit, adv->deepq_prem_ratio);
                        adv->deepq_prem_ratio = max(prem_down_limit, adv->deepq_prem_ratio);
                        
                        uint32_t ori_bid = adv->bid;
                        adv->bid = (uint32_t)(adv->bid * adv->deepq_prem_ratio);
                        
                        CDEBUG_LOG("adv[%lu] userid[%u] tu[%s] adjust bid from [%u] to [%u] with "
                                "final prem[%f] calc ratio[%f_%f] limit[%f_%f] deepq[%f] deep_obid[%u] obid[%u].",
                                adv->unit_id, adv->user_id, aspreq_data.chargelog[0].tu,
                                ori_bid, adv->bid(), adv->deepq_prem_ratio,
                                prem_uper_ratio, prem_down_ratio, prem_uper_limit, prem_down_limit,
                                deep_roiq, adv->deep_ocpc_bid, adv->ocpc_bid);
                    }
                        
                } 
                
                if (g_switches_on(ocpc_deep_ad_bid_coef_new)) {
                    CHECK_STAT((PD() != NULL), -1, "PD is null");
                    uint32_t src_id = get_src_by_run_level(q_ctx, gid, run_level);
                    CDEBUG_LOG("srcid[%d] reach_adjust_coe[%f] deep_coef[%d] weight[%f]", src_id,
                            adv->reach_adjust_coe, adv->ocpc_deep_ad_bid_coef, adv->ocpc_deep_bid_weight);
                    if (adv->reach_adjust_coe > 0 &&
                        adv->ocpc_deep_ad_bid_coef &&
                        adv->ocpc_deep_bid_weight >= PD()->global_params_conf->ocpc_deep_adjust_min_weight()) {

                        // BES + deep_trans_type, do not eliminate reach_adjust_coe in bid
                        if (g_switches_on(add_shallow_to_deep_reach) &&
                            (is_src_in_config(PD()->global_params_conf->bes_deeptrans_update_dict_srcids(), src_id)) &&
                            (is_src_in_config(PD()->global_params_conf->bes_add_shallow_to_deep_reach_deeptranstype(),
                                adv->deep_trans_type)) &&
                            adv->ocpc_deep_ad_coef > 1e-6) {
                            adv->bid = adv->bid / adv->ocpc_deep_ad_coef;
                            CDEBUG_LOG("ADJUST srcid[%d] unitid[%lu] reach_adjust_coe[%f] ocpc_deep_ad_coef[%f]",
                                src_id, adv->unit_id, adv->reach_adjust_coe, adv->ocpc_deep_ad_coef);
                        } else {
                            adv->bid = adv->bid / adv->reach_adjust_coe;
                        }
                        
                        adv->is_ocpc_deep_adjust = 1;
                        CDEBUG_LOG("ocpc_deep_adjust unitid[%lu] reach_adjust_coe[%f] "
                                "bid[%u] is_ocpc_deep_adjust[%u]", 
                                adv->unit_id, adv->reach_adjust_coe, adv->bid(), adv->is_ocpc_deep_adjust);
                        if (g_switches_on(enable_correct_reach_adjust_coe) 
                            && (!(is_src_in_config(PD()->global_params_conf->bes_deeptrans_update_dict_srcids(), src_id)))) {
                            adv->reach_adjust_coe = adv->ocpc_deep_ad_coef;
                            adv->reach_adjust_coe_tag = DEEP_FEEDBACK_TYPE;
                            CDEBUG_LOG("unitid[%lu] only use deep reach_adjust_coe[%f] "
                                    "and reach_adjust_coe_tag[%u]", adv->unit_id, adv->ocpc_deep_ad_coef,
                                    adv->reach_adjust_coe_tag);
                        }
                    } else if (g_switches_on(enable_correct_reach_adjust_coe) 
                        && (!(is_src_in_config(PD()->global_params_conf->bes_deeptrans_update_dict_srcids(), src_id)))) {
                        adv->reach_adjust_coe *= adv->ocpc_deep_ad_coef;
                        adv->reach_adjust_coe_tag = UNION_FEEDBACK_TYPE;
                        CDEBUG_LOG("unitid[%lu] use shallow reach_adjust_coe[%f] multiply deep "
                                "reach_adjust_coe[%f] final reach_adjust_coe[%f] and reach_adjust_coe_tag[%u]", 
                                adv->unit_id, adv->shallow_reach_adjust_coe, adv->ocpc_deep_ad_coef, 
                                adv->reach_adjust_coe, adv->reach_adjust_coe_tag);
                    }
                }
                adv->pricesort_score = adv->pricesort_q * adv->bid; 
                adv->multarget_pricesort_score = adv->pricesort_q * adv->bid - adv->ue_loss;
                CDEBUG_LOG("adv[%u] use linear weighted bid ocpc_deep_upper_bid_coef[%f]", 
                adv->idea_id, params->ocpc_deep_upper_bid_coef());
            }
        } else if (!g_switches_on(ocpc_deep_bid_gt_or_lt_thrd) && 
                (deep_bid > max_deep_bid ||
                deep_bid < min_deep_bid)) {
            adv->is_deep_bid = 0;
            adv->loser_bid = deep_bid;
            CDEBUG_LOG("deep_bid > bid,use bid, adv[%lu],bid[%u],loser_bid[%u]", 
                    adv->idea_id, adv->bid(), adv->loser_bid); 
        } else if (g_switches_on(ocpc_deep_bid_gt_or_lt_thrd) &&
                ((deep_bid < max_deep_bid && deep_bid > min_deep_bid) ||
                deep_bid > (uint32_t)(adv->bid * params->ocpc_deep_obid_thrd_upper_boundary()) ||
                deep_bid < (uint32_t)(adv->bid * params->ocpc_deep_obid_thrd_lower_boundary()))) {
            adv->is_deep_bid = 0;
            adv->loser_bid = deep_bid;
            CDEBUG_LOG("adv[%lu],bid[%u],loser_bid[%u]", adv->idea_id, adv->bid(), adv->loser_bid);
        } else {
            adv->is_deep_bid = 1;
            if (!g_switches_on(ocpc_deep_obid_pk_exp)) {
                adv->loser_bid = adv->bid;
                adv->bid = (uint32_t)(deep_bid * ocpc_deep_obid_pk_ratio);
                if (g_switches_on(deep_bid_adjust_coe) &&
                        adv->ocpc_deep_ad_bid_coef &&
                        g_switches_on(ocpc_deep_ad_bid_coef) &&
                        adv->reach_adjust_coe > 0) {
                    adv->bid = adv->bid / adv->reach_adjust_coe;
                    CDEBUG_LOG("deep_bid_adjust_coe bid[%u]", adv->bid());
                }
                adv->pricesort_score = adv->pricesort_q * adv->bid;
                adv->multarget_pricesort_score = adv->pricesort_q * adv->bid - adv->ue_loss;
                CDEBUG_LOG("deep_bid <= bid,use deep_bid, adv[%lu],bid[%u],loser_bid[%u]"
                        "pricesort_score[%lu], multarget_pricesort_score[%.2f]",
                        adv->idea_id, adv->bid(), adv->loser_bid, adv->pricesort_score, adv->multarget_pricesort_score);
            } else {
                adv->loser_bid = deep_bid;
            }
        }
    }
#undef DEEP_SEARCH_DELTA
    return 0;
}

bool enable_beseplayq_on_deep_convert(
    const std::unordered_map<uint32_t, 
            std::pair<std::unordered_set<uint32_t>, std::unordered_set<uint32_t>>>& transtype_dtype_map,
    advt_data_t* adv
    ) {
        // trans_type不在配置中，跳过
        auto transtype_it = transtype_dtype_map.find(adv->trans_type);
        if (transtype_it == transtype_dtype_map.end()) {
            CDEBUG_LOG("idea_id[%lu] trans_type[%u] not in config, skip eplay_convq", 
                adv->idea_id, adv->trans_type);
            return false;
        }

        // 有白名单，无当前dtype，跳过
        const auto& dtype_set = transtype_it->second.first;
        if (dtype_set.size() > 0 && dtype_set.find(adv->deep_trans_type) == dtype_set.end()) {
            CDEBUG_LOG("idea_id[%lu] trans_type[%u] dtype[%u] not in white config, skip eplay_convq", 
                adv->idea_id, adv->trans_type, adv->deep_trans_type);
            return false;
        }

        // 命中dtype黑名单，跳过
        const auto& black_dtype_set = transtype_it->second.second;
        if (black_dtype_set.find(adv->deep_trans_type) != black_dtype_set.end()) {
            CDEBUG_LOG("idea_id[%lu] trans_type[%u] dtype[%u] in black config, skip eplay_convq", 
                adv->idea_id, adv->trans_type, adv->deep_trans_type);
            return false;
        }

        CDEBUG_LOG("idea_id[%lu] trans_type[%u] dtype[%u] valid", 
                adv->idea_id, adv->trans_type, adv->deep_trans_type);
        return true;
}

char BES_DEEP_TRANS_TYPE_BID_MODE_DICT[] = "bes_deep_trans_type_bid_mode_dict";
char BES_USERID_DEEPTYPE_BID_MODE_DICT[] = "bes_userid_deeptype_bid_mode_dict";
char BES_DEEP_ROIQ_PREM_DOUBLE_DICT_NEW[] = "bes_deeproiq_prem_double_dict_new";
int bes_ocpc_deep_obid(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((advlist != NULL && params != NULL),
            -1, "advlist or params is null");
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    uint32_t cmatch = aspreq_data.cmatch[0];
    std::string tu_id = aspreq_data.chargelog[0].tu;
    static const uint32_t MAX_LEN = 32;
    char bes_level[MAX_LEN] = {0};
    snprintf(bes_level, MAX_LEN, "%u", aspreq_data.bes_stra.bes_level);
    uint32_t userid = 0;
    uint64_t planid = 0;
    uint64_t unitid = 0;
    uint32_t deep_trans_type = 0;
    int res = 0;
    uint32_t cache_adv_flag = 0;
    const feed::feedas::new_dict::z::BesDeepRoiqCalibrationDict::V* deep_dict_obj_ptr = NULL;
    const feed::feedas::new_dict::z::BesDeepRoiqLogitDeltaDict::V* deep_delta_dict_obj_ptr = NULL;
#define DEEP_SEARCH_DELTA(key, level, tu, deep_roiq) do \
    { \
        if (res == 2) break; \
        res = 0; \
        int ret = 0; \
        if (deep_roiq < 1 && deep_roiq > 0) { \
            ret = deep_adj_search(cmatch, key, level, tu, deep_roiq); \
            if (ret == 1) { \
                ret = deep_adj_search(cmatch, key, level, "0", deep_roiq); \
            } \
        } \
        if (ret == 0) { res = 0; break; } \
        res = 1; \
    } while(0)

#define DEEP_SEARCH(key, level, tu, deep_roiq, cache_adv_flag) do \
    { \
        if (res == 2) break; \
        res = 0; \
        int ret = 0; \
        if (g_switches_on(enable_bes_deep_roiq_calibrate)) { \
            ret = deep_adj_search(cmatch, key, level, tu, deep_roiq, cache_adv_flag); \
            if (ret == 1) { \
                ret = deep_adj_search(cmatch, key, level, "0", deep_roiq, cache_adv_flag); \
            } \
        } \
        if (ret == 0) { res = 0; break; } \
        res = 1; \
    } while(0)
 
#define DEEP_CONTINUE \
    if (res == 0) { \
        if (g_switches_on(enable_bes_deep_roiq_calibrate) || g_switches_on(enable_bes_deeproiq_logit_delta)) { \
            adv->deeproiq = deep_roiq * Q_FACTOR; \
            adv->bes_raw_deeproiq = deep_roiq * Q_FACTOR; \
            res = 2; \
        } \
    }

    // beseplayq 作用范围
    
    uint32_t src_id = get_src_by_run_level(q_ctx, gid, run_level);
    const SrcInfoDesc* src_info = PD()->get_src_info_conf(src_id);
    std::unordered_map<uint32_t, std::pair<std::unordered_set<uint32_t>, std::unordered_set<uint32_t>>> transtype_dtype_map;
    if (src_info != NULL && g_switches_on(enable_beseplayq_on_deep_convert_by_transtype)) {

        const SrcParams& src_params = src_info->src_params();

        for (size_t idx = 0; idx < src_params.transtype_dtype_size(); idx++) {
            const eplay_transtype_dtype_list& transtype_dtype = src_params.transtype_dtype(idx);
            int transtype = transtype_dtype.transtype();
            std::unordered_set<uint32_t> white_dtype_set;
            parse_string_into_uint_unordered_set(transtype_dtype.white_dtype_list(), white_dtype_set);

            std::unordered_set<uint32_t> black_dtype_set;
            parse_string_into_uint_unordered_set(transtype_dtype.black_dtype_list(), black_dtype_set);

            transtype_dtype_map.emplace(std::make_pair(transtype, std::make_pair(white_dtype_set, black_dtype_set)));
            CDEBUG_LOG("trans_type[%d] white_dtype_list[%s] black_dtype_list[%s]", 
                transtype, transtype_dtype.white_dtype_list().c_str(), transtype_dtype.black_dtype_list().c_str());
        }
    }
     
    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
        advt_data_t* adv = *iter;
        if (!adv) continue;
        if (!(g_switches_on(enable_bes_ocpc_deep_obid) &&
                adv->bid_type == OCPC_BID_TYPE &&
                adv->ocpc_level == OCPC_SECOND_LEVEL &&
                adv->is_ocpc_deep)) {
            CDEBUG_LOG("bes_ocpc_deep_obid skip, adv[%lu]", adv->idea_id);
            continue;
        }
        
        if (g_switches_on(unable_zero_deeproiq_pk) && adv->deeproiq == 0) continue;
        if (g_switches_on(unable_zero_deep_ocpc_bid_pk) && adv->deep_ocpc_bid == 0) continue;
        if (g_switches_on(ocpc_deep_white_usetype) && adv->ocpc_deep_from == OCPX_DEEP_FROM_OFFLINE_FULL_REVERSE) continue;
        
        if (g_switches_on(enable_bes_deep_roiq_calibrate) || g_switches_on(enable_bes_deeproiq_logit_delta)) {
            userid = adv->user_id;
            planid = adv->plan_id;
            unitid = adv->unit_id;
            deep_trans_type = adv->deep_trans_type;
        }

        if (g_switches_on(enable_bes_deep_roiq_calibrate) && adv->is_bes_cache_adv) {
            cache_adv_flag = 1;
        } else {
            cache_adv_flag = 0;
        }

        float shallow_roiq = (float)adv->roiq / Q_FACTOR;
        float deep_roiq = (float)adv->deeproiq / Q_FACTOR;
        uint32_t shallow_bid = (uint32_t)(adv->ocpc_bid * shallow_roiq);

        if ((g_switches_on(enable_bes_deep_roiq_calibrate) || g_switches_on(enable_bes_deeproiq_logit_delta)) && !g_switches_on(close_set_deep_cali_in_smartbid)) {
            adv->ori_deeproiq = adv->deeproiq;
        }

        if (!g_switches_on(close_set_deep_cali_in_smartbid)) {
            if (g_switches_on(enable_bes_deeproiq_logit_delta)) {
                CDEBUG_LOG("before logit delta, adv[%u], tu_id[%s], deeproiq[%f], raw deepq[%u], deepq[%u]",
                        adv->idea_id, tu_id.c_str(), deep_roiq, adv->bes_raw_deeproiq, adv->deeproiq);
                res = 0;
                // unitid is level 4
                DEEP_SEARCH_DELTA(unitid, 4, tu_id, deep_roiq);
                DEEP_CONTINUE;
                // planid is level 3
                DEEP_SEARCH_DELTA(planid, 3, tu_id, deep_roiq);
                DEEP_CONTINUE;
                // userid is level 2
                DEEP_SEARCH_DELTA(userid, 2, tu_id, deep_roiq);
                DEEP_CONTINUE;
                // deep_trans_type is level 1
                DEEP_SEARCH_DELTA(deep_trans_type, 1, tu_id, deep_roiq);
                DEEP_CONTINUE;
                // default value 0
                DEEP_SEARCH_DELTA(0, 0, tu_id, deep_roiq);
                DEEP_CONTINUE;

                adv->logit_delta_deeproiq = adv->deeproiq;
                CDEBUG_LOG("after logit delta, adv[%u], tu_id[%s], new_deeproiq[%f], new_raw deepq[%u],"
                        " new_deepq[%u], logit_delta_deeproiq[%u]",
                        adv->idea_id, tu_id.c_str(), deep_roiq, adv->bes_raw_deeproiq, adv->deeproiq, adv->logit_delta_deeproiq);
            }
        } else {
            CDEBUG_LOG("adv[%u] set deep cali q[%f] in data_prepare", 
                                adv->idea_id, deep_roiq);
        }

        if (!g_switches_on(close_set_deep_cali_in_smartbid)) {
            if (g_switches_on(enable_bes_deep_roiq_calibrate)) {
                CDEBUG_LOG("adv[%u], tu_id[%s], deeproiq[%f], raw deepq[%u], deepq[%u]",
                        adv->idea_id, tu_id.c_str(), deep_roiq, adv->bes_raw_deeproiq, adv->deeproiq);
                res = 0;
                // unitid is level 4
                DEEP_SEARCH(unitid, 4, tu_id, deep_roiq, cache_adv_flag);
                DEEP_CONTINUE;
                // planid is level 3
                DEEP_SEARCH(planid, 3, tu_id, deep_roiq, cache_adv_flag);
                DEEP_CONTINUE;
                // userid is level 2
                DEEP_SEARCH(userid, 2, tu_id, deep_roiq, cache_adv_flag);
                DEEP_CONTINUE;
                // deep_trans_type is level 1
                DEEP_SEARCH(deep_trans_type, 1, tu_id, deep_roiq, cache_adv_flag);
                DEEP_CONTINUE;
                // default value 0
                DEEP_SEARCH(0, 0, tu_id, deep_roiq, cache_adv_flag);
                DEEP_CONTINUE;
                CDEBUG_LOG("adv[%u], tu_id[%s], new_deeproiq[%f], new_raw deepq[%u], new_deepq[%u]",
                        adv->idea_id, tu_id.c_str(), deep_roiq, adv->bes_raw_deeproiq, adv->deeproiq);
            }
        } else {
            CDEBUG_LOG("adv[%u] set deep cali q[%f] in data_prepare", 
                                adv->idea_id, deep_roiq);
        }

        float bid_ratio = 1.0;
        float shallow_bid_float = adv->ocpc_bid * shallow_roiq;
        if (shallow_bid_float <= 1e-6 || adv->reach_adjust_coe <= 1e-6) {
            CDEBUG_LOG("shallow_bid[%f] or shallow_coef[%f] is 0,skip, adv[%lu]", 
                    shallow_bid_float, adv->reach_adjust_coe, adv->idea_id);
            continue;
        }
        
        bid_ratio = (float)adv->bid / (shallow_bid_float * adv->reach_adjust_coe);
        if (adv->bid_before_limit > 0) {
            bid_ratio = (float)adv->bid_before_limit / (shallow_bid_float * adv->reach_adjust_coe);
            CDEBUG_LOG("adv[%lu] use unlimit bid[%u] instead bid[%u] got new ratio[%f].",
                    adv->idea_id, adv->bid_before_limit,
                    adv->bid(), bid_ratio);
        }

        if (g_switches_on(enable_float_bid) && g_switches_on(enable_deep_float_bid_ratio)) {
            bid_ratio = (float)adv->float_bid / (shallow_bid_float * adv->reach_adjust_coe);
            if (adv->float_bid_before_limit > 0) {
                bid_ratio = (float)adv->float_bid_before_limit / (shallow_bid_float * adv->reach_adjust_coe);
                CDEBUG_LOG("adv[%lu] use unlimit float_bid[%f] instead float_bid[%f] got new ratio[%f].",
                    adv->idea_id, adv->float_bid_before_limit, adv->float_bid, bid_ratio);
            }
        }
        
        uint32_t deep_bid = 0;
        deep_bid = (uint32_t)(adv->deep_ocpc_bid * deep_roiq * shallow_roiq);
        
        CDEBUG_LOG("adv[%lu],shalow_roiq[%f],deep_roiq[%f],shallow_bid[%u],bid[%u],bid_ratio[%f],deep_bid[%u]", 
            adv->idea_id, shallow_roiq, deep_roiq, shallow_bid, adv->bid(), bid_ratio,deep_bid);
        
        if (g_switches_on(ocpc_deep_into_print_simu)) {
            adv->shallow_bid = shallow_bid;
            adv->deep_bid = deep_bid;
        }
        
        // ocpc_deep_obid_pk_ratio deleted
        
        // get bes deep coef
        uint32_t coef_cmatch_key = 0u;
        uint32_t src_id = get_src_by_run_level(q_ctx, gid, run_level);
        CHECK_STAT((PD() != NULL), -1, "PD is null");
        const OcpcDeepTranstypeInfo* ocpc_deep_transtype_info = 
            PD()->get_ocpc_deep_transtype_info(src_id, adv->deep_trans_type);
        if (ocpc_deep_transtype_info != NULL) {
            coef_cmatch_key = ocpc_deep_transtype_info->coef_cmatch_key();
        }
        // BES OcpcDeepBidCoefDict
        uint32_t hit_flag = 0;
        const feed::feedas::new_dict::z::BesOcpcDeepBidCoefDict::V* bes_ocpc_deep_bid_coef_dict_ptr = NULL;
        if (hit_flag == 0 && (bes_ocpc_deep_bid_coef_dict_ptr = 
                    BesOcpcDeepBidCoefDict::seek(UNITID_DIM, coef_cmatch_key, adv->unit_id)) != NULL) {
            hit_flag = UNITID_DIM;
        } else if (hit_flag == 0 && (bes_ocpc_deep_bid_coef_dict_ptr =
                    BesOcpcDeepBidCoefDict::seek(PLANID_DIM, coef_cmatch_key, adv->plan_id)) != NULL) {
            hit_flag = PLANID_DIM;
        } else if (hit_flag == 0 && (bes_ocpc_deep_bid_coef_dict_ptr =
                    BesOcpcDeepBidCoefDict::seek(USERID_DIM, coef_cmatch_key, adv->user_id)) != NULL) {
            hit_flag = USERID_DIM;
        }
        if (hit_flag != 0 && bes_ocpc_deep_bid_coef_dict_ptr) {
            adv->ocpc_deep_ad_bid_coef = true;
            adv->ocpc_deep_ad_coef = bes_ocpc_deep_bid_coef_dict_ptr->pk_ratio();
        }
        CDEBUG_LOG("unitid[%lu] plan_id[%lu] user_id[%u] hit_flag[%u] bes_ocpc_deep_bid_coef_dict "
                "ocpc_deep_ad_coef[%f] is_set_ocpc_deep_ad_bid_coef[%u]",
                adv->unit_id, adv->plan_id, adv->user_id, hit_flag,
                adv->ocpc_deep_ad_coef, adv->ocpc_deep_ad_bid_coef);
        // BES BesOcpcDeepBidTuCoefDict
        if (g_switches_on(bes_deep_coef_add_tu_level)) {
            const feed::feedas::new_dict::z::BesOcpcDeepBidTuCoefDict::V* bes_deep_coef_append_ptr = NULL;
            hit_flag = 0;
            if ((bes_deep_coef_append_ptr = BesOcpcDeepBidTuCoefDict::seek(
                            DEEP_TU_DIM, adv->unit_id, aspreq_data.chargelog[0].tu)) != NULL) {
                hit_flag = DEEP_TU_DIM;
            } else if ((bes_deep_coef_append_ptr = BesOcpcDeepBidTuCoefDict::seek(
                            EFFP_APPSID_DIM, adv->unit_id, aspreq_data.chargelog[0].app_sid)) != NULL) {
                hit_flag = EFFP_APPSID_DIM;
            }
            if (hit_flag != 0 && bes_deep_coef_append_ptr) {
                adv->ocpc_deep_ad_bid_coef = true;
                adv->ocpc_deep_ad_coef = bes_deep_coef_append_ptr->reach_adjust_coe();
            }
            CDEBUG_LOG("unitid[%lu] appsid[%s] tu[%s] seek bes_ocpc_deep_bid_tu_coef_dict "
                    "got hit_flag[%u] ocpc_deep_ad_coef[%f] is_set_ocpc_deep_ad_bid_coef[%u]",
                    adv->unit_id, aspreq_data.chargelog[0].app_sid, 
                    aspreq_data.chargelog[0].tu, hit_flag,
                    adv->ocpc_deep_ad_coef, adv->ocpc_deep_ad_bid_coef);
        }

        // 百青藤深度反馈系数前置到 dataprepare 获取
        if (g_switches_on(bes_deepcoef_with_agg) && adv->ocpc_deepcoef_pre_get) {
            adv->ocpc_deep_ad_bid_coef = true;
            adv->ocpc_deep_ad_coef = adv->ocpc_deep_ad_coef_pre;

            CDEBUG_LOG("unitid[%lu] agg_tag[%u] agg_id[%lu] get deepcoef[%f] from pre_get",
                    adv->unit_id, adv->feedback_agg_tag, adv->feedback_agg_id, adv->ocpc_deep_ad_coef);
        }
            
        // 鑷??鍔ㄥ嚭浠峰崟鍏冨彇娑堟繁灞傚弽棣堢郴鏁??
        if (g_switches_on(autobid_with_cpa) && adv->is_cancel_feedback_coe) {
            adv->ocpc_deep_ad_coef = 1.0;
            CDEBUG_LOG("adv[%llu] is auto_bid, cancel deep feedback[%.2f]",
                    adv->unit_id, adv->ocpc_deep_ad_coef);
        }
        
        if (adv->ocpc_deep_ad_coef <= 1e-6) {
            CWARNING_LOG("ocpc_deep_obid_pk params illegal");
            continue;
        }

        // get deep bid mode
        adv->bes_deep_mode = BES_FULL_DEEP;
        const feed::feedas::new_dict::z::BesDeepTransTypeBidModeDict::V* bes_deep_bid_mode_ptr 
            = BesDeepTransTypeBidModeDict::seek(adv->deep_trans_type);
        if (bes_deep_bid_mode_ptr != NULL) {
            adv->bes_deep_mode = bes_deep_bid_mode_ptr->bid_mode();
        }
        
        if (g_switches_on(bes_deep_bidmode_support_user)) {
            const feed::feedas::new_dict::z::BesUseridDeepTypeBidModeDict::V* user_deep_bid_mode_ptr
                = BesUseridDeepTypeBidModeDict::seek(adv->deep_trans_type, adv->user_id);
            if (user_deep_bid_mode_ptr != NULL) {
                adv->bes_deep_mode = user_deep_bid_mode_ptr->bid_mode();
                CDEBUG_LOG("userid[%u] deep_trans_type[%u] set deep_bid_mode[%u] from dict",
                        adv->user_id, adv->deep_trans_type, adv->bes_deep_mode);
            }
        }
        
        CDEBUG_LOG("adv[%lu] userid[%u] get bid_mode[%u] from deep_transtype[%u].",
                adv->unit_id, adv->user_id, adv->bes_deep_mode, adv->deep_trans_type);
        
        uint32_t bes_deep_bid_result = 0;
        
        if (adv->bes_deep_mode == BES_FULL_DEEP) {
            // bid = deep_obid * shallowq * deeq * deep_coef
            float bes_deep_bid_float = adv->deep_ocpc_bid * deep_roiq * shallow_roiq 
                    * bid_ratio * adv->ocpc_deep_ad_coef;
            uint32_t bes_deep_bid = static_cast<uint32_t>(bes_deep_bid_float);

            // append_deepq prem for fufei
            if(g_switches_on(bes_deep_roiq_prem_double) && g_switches_on(bes_deepq_prem_append)) {
                // (1 + ratio * (deep_roiq * deep_ocpc_bid/ocpc_bid - 1))
                const feed::feedas::new_dict::z::BesDeepRoiqPremDoubleDict::V* bes_deep_prem_dict_ptr = NULL;
                bool hit_flag = false;
                if ((bes_deep_prem_dict_ptr = BesDeepRoiqPremDoubleDict::seek(UNITID_DIM, cmatch,
                                adv->deep_trans_type, adv->unit_id, aspreq_data.chargelog[0].tu)) != NULL) {
                    hit_flag = true;
                } else if ((bes_deep_prem_dict_ptr = BesDeepRoiqPremDoubleDict::seek(UNITID_DIM, cmatch,
                                adv->deep_trans_type, adv->unit_id, "*")) != NULL) {
                    hit_flag = true;
                } else if ((bes_deep_prem_dict_ptr = BesDeepRoiqPremDoubleDict::seek(USERID_DIM, cmatch,
                                adv->deep_trans_type, adv->user_id, aspreq_data.chargelog[0].tu)) != NULL) {
                    hit_flag = true;
                } else if ((bes_deep_prem_dict_ptr = BesDeepRoiqPremDoubleDict::seek(USERID_DIM, cmatch,
                                adv->deep_trans_type, adv->user_id, "*")) != NULL) {
                    hit_flag = true;
                }

                if (hit_flag && bes_deep_prem_dict_ptr != NULL &&
                        adv->deep_ocpc_bid > 0 && adv->ocpc_bid > 0) {
                    float prem_uper_ratio = bes_deep_prem_dict_ptr->prem_uper_ratio();
                    float prem_uper_limit = bes_deep_prem_dict_ptr->prem_uper_limit();
                    float prem_down_ratio = bes_deep_prem_dict_ptr->prem_down_ratio();
                    float prem_down_limit = bes_deep_prem_dict_ptr->prem_down_limit();

                    float target_dcvr = float(adv->ocpc_bid) / float(adv->deep_ocpc_bid);
                    if (deep_roiq >= target_dcvr) {
                        adv->deepq_prem_ratio = 1.0 + prem_uper_ratio * 
                            ((deep_roiq * adv->deep_ocpc_bid / adv->ocpc_bid) - 1.0);
                    } else {
                        adv->deepq_prem_ratio = 1.0 + prem_down_ratio *
                            ((deep_roiq * adv->deep_ocpc_bid / adv->ocpc_bid) - 1.0);
                    }

                    adv->deepq_prem_ratio = min(prem_uper_limit, adv->deepq_prem_ratio);
                    adv->deepq_prem_ratio = max(prem_down_limit, adv->deepq_prem_ratio);

                    uint32_t ori_bes_deep_bid = bes_deep_bid;
                    if (g_switches_on(whole_log_v4_remove_static_cast)) {
                        bes_deep_bid_float *= adv->deepq_prem_ratio;
                        bes_deep_bid = bes_deep_bid_float;
                    } else {
                        bes_deep_bid = adv->deep_ocpc_bid * deep_roiq * shallow_roiq * bid_ratio 
                            * adv->ocpc_deep_ad_coef * adv->deepq_prem_ratio;
                    }

                    CDEBUG_LOG("adv[%lu] userid[%u] tu[%s] adjust deep bid from [%u] to [%u] with "
                            "final prem[%f] calc ratio[%f_%f] limit[%f_%f] deepq[%f] deep_obid[%u] obid[%u].",
                            adv->unit_id, adv->user_id, aspreq_data.chargelog[0].tu,
                            ori_bes_deep_bid, bes_deep_bid, adv->deepq_prem_ratio,
                            prem_uper_ratio, prem_down_ratio, prem_uper_limit, prem_down_limit,
                            deep_roiq, adv->deep_ocpc_bid, adv->ocpc_bid);
                }
            }

            float bes_deepbid_limit_float = params->bes_deepbid_shallowbid_thr() * adv->bid;
            uint32_t bes_deepbid_limit = bes_deepbid_limit_float;
            if (g_switches_on(whole_log_v4_remove_static_cast)) {
                bes_deep_bid_float = fminf(bes_deep_bid_float, bes_deepbid_limit_float);
                bes_deep_bid_float = fminf(bes_deep_bid_float, adv->deep_ocpc_bid);
            } else {
                // limit with bid * bes_deepbid_shallowbid_thr
                bes_deep_bid = min(bes_deep_bid, bes_deepbid_limit);
                // limit with deepobid
                bes_deep_bid = min(bes_deep_bid, adv->deep_ocpc_bid);
            }
            
            CDEBUG_LOG("adv[%lu] userid[%u] get deepbid[%u] instead bid[%u] with limit[%u_%f] from "
                    "deepobid[%u] shallowq[%f] deepq[%f] deep_coef[%f] bid_ratio[%f] for bid_mode[%u].",
                    adv->unit_id, adv->user_id, bes_deep_bid, adv->bid(), 
                    bes_deepbid_limit, params->bes_deepbid_shallowbid_thr(), adv->deep_ocpc_bid, 
                    shallow_roiq, deep_roiq, adv->ocpc_deep_ad_coef, bid_ratio, adv->bes_deep_mode);
            
            if (g_switches_on(whole_log_v4_remove_static_cast)) {
                adv->bid = bes_deep_bid_float;
            } else {
                adv->bid = bes_deep_bid;
            }
            if (g_switches_on(enable_bid_trace)) {
                adv->bid_trace = adv->bid;
                adv->is_bid_traced = true;
                CDEBUG_LOG("deep_adv[%llu] deep_strategy BES_FULL_DEEP bid[%u] bid_trace[%u]", 
                        adv->idea_id, adv->bid(), adv->bid_trace);
            }
        } else if (adv->bes_deep_mode == BES_FULL_SHALLOW) {
            // bid = obid * shallowq * shallow_coef
            CDEBUG_LOG("adv[%lu] userid[%u] deep_transtype[%u] bid_mode[%u] not change bid.",
                    adv->unit_id, adv->user_id, adv->deep_trans_type, adv->bes_deep_mode);
            
            // append_deepq prem for ciliu
            // deep_bid = (uint32_t)(adv->deep_ocpc_bid * deep_roiq * shallow_roiq * bid_ratio);
            // (1 + ratio * (deep_roiq * deep_ocpc_bid/ocpc_bid - 1))
            if (g_switches_on(bes_deep_roiq_prem_double_new)) {
                const feed::feedas::new_dict::z::BesDeepRoiqPremDoubleDictNew::V* res_ptr = NULL;
                bool hit_flag = false;
                const char* tu = aspreq_data.chargelog[0].tu;
                std::tuple<uint32_t, uint32_t, uint32_t, uint64_t, const char*> keys[] = {
                    {UNITID_DIM, cmatch, adv->deep_trans_type, adv->unit_id, tu},
                    {UNITID_DIM, cmatch, adv->deep_trans_type, adv->unit_id, "*"},
                    {USERID_DIM, cmatch, adv->deep_trans_type, adv->user_id, tu},
                    {USERID_DIM, cmatch, adv->deep_trans_type, adv->user_id, "*"},
                };
                BesDeepRoiqPremDoubleDictNew::seek_any(keys, [&](const auto* item) {
                    res_ptr = item;
                    return true;
                });
                CDEBUG_LOG("userid[%u], unitid[%lu] cmatch[%u] tu[%s] deeptranstype[%u] hit_bes_deeproiq_prem_double_dict_new[%u]",
                        adv->user_id, adv->unit_id, cmatch, tu, adv->deep_trans_type, res_ptr != nullptr);
                if (res_ptr != nullptr && res_ptr->target_dcvr() > 0) {
                    float prem_uper_ratio = res_ptr->prem_uper_ratio();
                    float prem_uper_limit = res_ptr->prem_uper_limit();
                    float prem_down_ratio = res_ptr->prem_down_ratio();
                    float prem_down_limit = res_ptr->prem_down_limit();
                    float target_dcvr = res_ptr->target_dcvr();

                    if (deep_roiq >= target_dcvr) {
                        adv->deepq_prem_ratio = 1.0 + prem_uper_ratio * 
                            ((deep_roiq / target_dcvr) - 1.0);
                    } else {
                        adv->deepq_prem_ratio = 1.0 + prem_down_ratio *
                            ((deep_roiq / target_dcvr) - 1.0);
                    }

                    adv->deepq_prem_ratio = min(prem_uper_limit, adv->deepq_prem_ratio);
                    adv->deepq_prem_ratio = max(prem_down_limit, adv->deepq_prem_ratio);

                    uint32_t ori_bid = adv->bid;
                    if (g_switches_on(whole_log_v4_remove_static_cast)) {
                        adv->bid = adv->bid * adv->deepq_prem_ratio;
                    } else {
                        adv->bid = (uint32_t)(adv->bid * adv->deepq_prem_ratio);
                    }
                    if (g_switches_on(enable_bid_trace)) {
                        adv->bid_trace = adv->bid;
                        adv->is_bid_traced = true;
                        CDEBUG_LOG("deep_adv[%llu] deep_strategy BES_FULL_SHALLOW bid[%u] bid_trace[%u]", 
                            adv->idea_id, adv->bid(), adv->bid_trace);
                    }
                    CDEBUG_LOG("adv[%lu] userid[%u] tu[%s] adjust bid from [%u] to [%u] with "
                            "final prem[%f] calc ratio[%f_%f] limit[%f_%f] deepq[%f] deep_obid[%u] obid[%u]"
                            "target_dcvr[%f]",
                            adv->unit_id, adv->user_id, tu,
                            ori_bid, adv->bid(), adv->deepq_prem_ratio,
                            prem_uper_ratio, prem_down_ratio, prem_uper_limit, prem_down_limit,
                            deep_roiq, adv->deep_ocpc_bid, adv->ocpc_bid, target_dcvr);
                    
                    if (g_switches_on(enable_float_bid)) {
                        adv->bid = (uint32_t)(adv->float_bid * adv->deepq_prem_ratio);
                        CDEBUG_LOG("adv[%lu] userid[%u] tu[%s] adjust bid from [%f] to [%u] with "
                            "final prem[%f] calc ratio[%f_%f] limit[%f_%f] deepq[%f] deep_obid[%u] obid[%u].",
                            adv->unit_id, adv->user_id, tu,
                            adv->float_bid, adv->bid(), adv->deepq_prem_ratio,
                            prem_uper_ratio, prem_down_ratio, prem_uper_limit, prem_down_limit,
                            deep_roiq, adv->deep_ocpc_bid, adv->ocpc_bid);
                    }
                }
            } else if(g_switches_on(bes_deep_roiq_prem_double)) {
                const feed::feedas::new_dict::z::BesDeepRoiqPremDoubleDict::V* bes_deep_prem_dict_ptr = NULL;
                bool hit_flag = false;
                if ((bes_deep_prem_dict_ptr = BesDeepRoiqPremDoubleDict::seek(UNITID_DIM, cmatch,
                                adv->deep_trans_type, adv->unit_id, aspreq_data.chargelog[0].tu)) != NULL) {
                    hit_flag = true;
                } else if ((bes_deep_prem_dict_ptr = BesDeepRoiqPremDoubleDict::seek(UNITID_DIM, cmatch,
                                adv->deep_trans_type, adv->unit_id, "*")) != NULL) {
                    hit_flag = true;
                } else if ((bes_deep_prem_dict_ptr = BesDeepRoiqPremDoubleDict::seek(USERID_DIM, cmatch,
                                adv->deep_trans_type, adv->user_id, aspreq_data.chargelog[0].tu)) != NULL) {
                    hit_flag = true;
                } else if ((bes_deep_prem_dict_ptr = BesDeepRoiqPremDoubleDict::seek(USERID_DIM, cmatch,
                                adv->deep_trans_type, adv->user_id, "*")) != NULL) {
                    hit_flag = true;
                }

                if (hit_flag && bes_deep_prem_dict_ptr != NULL &&
                        adv->deep_ocpc_bid > 0 && adv->ocpc_bid > 0) {
                    float prem_uper_ratio = bes_deep_prem_dict_ptr->prem_uper_ratio();
                    float prem_uper_limit = bes_deep_prem_dict_ptr->prem_uper_limit();
                    float prem_down_ratio = bes_deep_prem_dict_ptr->prem_down_ratio();
                    float prem_down_limit = bes_deep_prem_dict_ptr->prem_down_limit();

                    float target_dcvr = float(adv->ocpc_bid) / float(adv->deep_ocpc_bid);
                    if (deep_roiq >= target_dcvr) {
                        adv->deepq_prem_ratio = 1.0 + prem_uper_ratio * 
                            ((deep_roiq * adv->deep_ocpc_bid / adv->ocpc_bid) - 1.0);
                    } else {
                        adv->deepq_prem_ratio = 1.0 + prem_down_ratio *
                            ((deep_roiq * adv->deep_ocpc_bid / adv->ocpc_bid) - 1.0);
                    }

                    adv->deepq_prem_ratio = min(prem_uper_limit, adv->deepq_prem_ratio);
                    adv->deepq_prem_ratio = max(prem_down_limit, adv->deepq_prem_ratio);

                    uint32_t ori_bid = adv->bid;
                    
                    if (g_switches_on(whole_log_v4_remove_static_cast)) {
                        adv->bid = adv->bid * adv->deepq_prem_ratio;
                    } else {
                        adv->bid = (uint32_t)(adv->bid * adv->deepq_prem_ratio);
                    }
                    if (g_switches_on(enable_bid_trace)) {
                        adv->bid_trace = adv->bid;
                        adv->is_bid_traced = true;
                        CDEBUG_LOG("deep_adv[%llu] deep_strategy BES_FULL_SHALLOW bid[%u] bid_trace[%u]", 
                            adv->idea_id, adv->bid(), adv->bid_trace);
                    }

                    CDEBUG_LOG("adv[%lu] userid[%u] tu[%s] adjust bid from [%u] to [%u] with "
                            "final prem[%f] calc ratio[%f_%f] limit[%f_%f] deepq[%f] deep_obid[%u] obid[%u].",
                            adv->unit_id, adv->user_id, aspreq_data.chargelog[0].tu,
                            ori_bid, adv->bid(), adv->deepq_prem_ratio,
                            prem_uper_ratio, prem_down_ratio, prem_uper_limit, prem_down_limit,
                            deep_roiq, adv->deep_ocpc_bid, adv->ocpc_bid);
                    
                    if (g_switches_on(enable_float_bid)) {
                        adv->bid = (uint32_t)(adv->float_bid * adv->deepq_prem_ratio);
                        CDEBUG_LOG("adv[%lu] userid[%u] tu[%s] adjust bid from [%f] to [%u] with "
                            "final prem[%f] calc ratio[%f_%f] limit[%f_%f] deepq[%f] deep_obid[%u] obid[%u].",
                            adv->unit_id, adv->user_id, aspreq_data.chargelog[0].tu,
                            adv->float_bid, adv->bid(), adv->deepq_prem_ratio,
                            prem_uper_ratio, prem_down_ratio, prem_uper_limit, prem_down_limit,
                            deep_roiq, adv->deep_ocpc_bid, adv->ocpc_bid);
                    }
                }
            } 
        } else {
            CDEBUG_LOG("adv[%lu] userid[%u] deep_transtype[%u] bid_mode[%u] not support.",
                    adv->unit_id, adv->user_id, adv->deep_trans_type, adv->bes_deep_mode);
            continue;
        }

        // finish and update pricesort_score
        bes_multarget_pricesort_score(adv);
        CDEBUG_LOG("adv[%u] bes_ocpc_deep_obid bid[%u] "
                "pricesort_score[%lu] multarget_pricesort_score[%lu].",
                adv->idea_id, adv->bid(), adv->pricesort_score, adv->multarget_pricesort_score);
    }
    
#undef DEEP_SEARCH_DELTA
    return 0;
}

char CALC_BID_GAP_DICT[] = "calc_bid_gap_dict";
char CALC_BID_FRAM_Q_DICT[] = "calc_bid_fram_q_dict";
int calc_base_bid(
    QueryContext* q_ctx,
    uint64_t gid,
    const PluginParams* params,
    adv_list_t* advlist,
    void* extra_params, int run_level)
{
    CHECK_STAT((q_ctx != NULL && advlist != NULL && params != NULL),
            -1, "q_ctx or advlist or params is null");
    CDEBUG_LOG("Doing CalcBaseBidFramework");

    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    uint32_t cmatch = aspreq_data.cmatch[0];

    std::unordered_set<uint32_t> certain_deep_trans_type_set;
    std::unordered_set<uint32_t> ciliu_deep_trans_type_set;
    std::unordered_set<uint32_t> allow_in_trans_type_set;
    std::unordered_set<uint32_t> allow_in_deep_trans_type_set;
    std::unordered_set<uint32_t> allow_in_bid_tag_set;
    if (g_switches_on(g_param_exchange_base_bid)) {
        const std::string& g_certain_deep_trans_type = PD()->global_params_conf->g_certain_deep_trans_type();
        const std::string& g_ciliu_deep_trans_type = PD()->global_params_conf->g_ciliu_deep_trans_type();
        const std::string& g_allow_in_trans_type = PD()->global_params_conf->g_allow_in_trans_type();
        const std::string& g_allow_in_deep_trans_type = PD()->global_params_conf->g_allow_in_deep_trans_type();
        const std::string& g_allow_in_bid_tag = PD()->global_params_conf->g_allow_in_bid_tag();

        CDEBUG_LOG("g_param_exchange_base_bid g_certain_deep_trans_type[%s]", g_certain_deep_trans_type.c_str());
        parse_string_into_uint_unordered_set(g_certain_deep_trans_type, certain_deep_trans_type_set);
        parse_string_into_uint_unordered_set(g_ciliu_deep_trans_type, ciliu_deep_trans_type_set);
        parse_string_into_uint_unordered_set(g_allow_in_trans_type, allow_in_trans_type_set);
        parse_string_into_uint_unordered_set(g_allow_in_deep_trans_type, allow_in_deep_trans_type_set);
        parse_string_into_uint_unordered_set(g_allow_in_bid_tag, allow_in_bid_tag_set);
    } else {
        for (size_t i = 0; i < params->certain_deep_trans_type_size(); ++i) {
            certain_deep_trans_type_set.emplace(params->certain_deep_trans_type(i));
        }
        for (size_t i = 0; i < params->ciliu_deep_trans_type_size(); ++i) {
            ciliu_deep_trans_type_set.emplace(params->ciliu_deep_trans_type(i));
        }
        for (size_t i = 0; i < params->allow_in_trans_type_size(); ++i) {
            allow_in_trans_type_set.emplace(params->allow_in_trans_type(i));
        }
        for (size_t i = 0; i < params->allow_in_deep_trans_type_size(); ++i) {
            allow_in_deep_trans_type_set.emplace(params->allow_in_deep_trans_type(i));
        }
        for (size_t i = 0; i < params->allow_in_bid_tag_size(); ++i) {
            allow_in_bid_tag_set.emplace(params->allow_in_bid_tag(i));
        }
    }
    
    const uint32_t Q_FACTOR2 = 1000000;
    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter){
        advt_data_t* adv = *iter;
        if (!adv) continue;
        CDEBUG_LOG("fix_adv_allow_in_base_fram1 adv[%lu] is ocpc_level[%u]", adv->unit_id, adv->ocpc_level);
        if (g_switches_on(enable_fix_adv_allow_in) && adv->ocpc_level != OCPC_SECOND_LEVEL) {
            CDEBUG_LOG("fix_adv_allow_in_base_fram adv[%lu] is ocpc_level[%u]", adv->unit_id, adv->ocpc_level);
            continue;
        }

        //1. 计算广告所属tag
        uint32_t bid_tag = 0;
        if (adv->ocpc_level == OCPC_SECOND_LEVEL && adv->is_ocpc_deep == false && adv->use_roi != 1) {
            bid_tag = 1; //浅层成本直投 
        } else if (adv->is_ocpc_deep = true && certain_deep_trans_type_set.find(adv->deep_trans_type) != certain_deep_trans_type_set.end()) {
            bid_tag = 2; //深层成本直投 
        } else if (adv->is_ocpc_deep = true && ciliu_deep_trans_type_set.find(adv->deep_trans_type) != ciliu_deep_trans_type_set.end()) {    
            bid_tag = 3;  //次留
        } else if (adv->use_roi == 1) {
            bid_tag = 4;  //付费roi
        }
        CDEBUG_LOG("calc_base_fram adv[%lu] is bid_tag[%u] deep_trans_type[%u] use_roi[%u] cmatch[%u]", 
        adv->unit_id, bid_tag, adv->deep_trans_type, adv->use_roi, cmatch);

        //2. 准入
        bool allow_in = false;
        const feed::feedas::new_dict::z::CalcBidGapDict::V* gap_ptr = NULL;
        if ((gap_ptr = CalcBidGapDict::seek(BID_FRAM_UNITID_LEVEL, adv->unit_id, cmatch)) != NULL){
            allow_in = true;
        }
        if (allow_in_bid_tag_set.find(bid_tag) != allow_in_bid_tag_set.end() && 
            (allow_in_trans_type_set.find(adv->trans_type) != allow_in_trans_type_set.end() || 
            allow_in_deep_trans_type_set.find(adv->deep_trans_type) != allow_in_deep_trans_type_set.end())){
            allow_in = true;
        }
        
        if (allow_in) {
            //3.获取gap
            float gap = 1.0;
            if ((gap_ptr = CalcBidGapDict::seek(BID_FRAM_UNITID_LEVEL, adv->unit_id, cmatch)) != NULL){
                gap = gap_ptr->gap();
            } else if ((gap_ptr = CalcBidGapDict::seek(BID_FRAM_USERID_LEVEL, adv->user_id, cmatch)) != NULL) {
                gap = gap_ptr->gap();
            } else if ((gap_ptr = CalcBidGapDict::seek(BID_FRAM_ENTITYID_LEVEL, adv->entity_id_new, cmatch)) != NULL) {
                gap = gap_ptr->gap();
            } 
            //4. 针对不同tag制定对应的计费公式
            uint32_t adv_bid;
            float roiq = (float)adv->roiq / Q_FACTOR2;
            float deep_roiq = (float)adv->deeproiq / Q_FACTOR2;
            CDEBUG_LOG("calc_base_fram adv[%lu] is gap[%.2f] roiq[%.2f] deep_roiq[%.2f]", 
            adv->unit_id, gap, roiq, deep_roiq);
            
            adv_bid = (uint32_t)(adv->ocpc_bid * gap * roiq); //默认bid_tag==0
            if (bid_tag==2) {
                adv_bid = (uint32_t)(adv->deep_ocpc_bid * deep_roiq * roiq * gap);
            } else if (bid_tag == 3) {
                //p = 1 / (gap - 1) * ocpc_bid;
                const feed::feedas::new_dict::z::CalcBidFramQDict::V* q_ptr = NULL;
                float q_value = 1.0;
                if ((adv->ocpc_bid > 0) && ((q_ptr = CalcBidFramQDict::seek(adv->unit_id, cmatch)) != NULL)) {
                    //查不到执行默认bid_tag==0逻辑
                    q_value = q_ptr->q_value();
                    float k = (float)adv->deep_ocpc_bid / adv->ocpc_bid;
                    if (g_switches_on(enable_fix_gap_bidding_thresh)) {
                        float temp_bid = adv->ocpc_bid * roiq * gap + q_value * roiq *(k * deep_roiq - 1) * (gap - 1) * adv->ocpc_bid;
                        adv_bid = (uint32_t)max(temp_bid, 1.0f);
                        CDEBUG_LOG("adv[%lu] bidtag3 upper truncate bid obid[%u] deepobid[%u] roiq[%.6f] "
                                "gap[%.2f] q_value[%.2f] k[%.6f] deep_roiq[%.6f] and final bid[%u]", adv->unit_id, 
                                adv->ocpc_bid, adv->deep_ocpc_bid, roiq, gap, q_value, k, deep_roiq, adv_bid);
                    } else {
                        adv_bid = (uint32_t)(adv->ocpc_bid * roiq * gap + q_value * roiq *(k * deep_roiq - 1) * (gap - 1) * adv->ocpc_bid);
                    }
                    adv->bid_fram_q_value = q_value;
                    CDEBUG_LOG("calc_base_fram adv[%lu] is bid_tag[%u] q_value[%.2f]", adv->unit_id, bid_tag, q_value);
                }
            }
            adv->is_base_bid_fram = allow_in;
            adv->bid = adv_bid;
            adv->final_ocpx_bid_ratio = gap; // 后续打日志字段
            adv->bid_fram_gap = gap;
            adv->bid_fram_tag = bid_tag;
            adv->pricesort_score = adv->pricesort_q * adv->bid; //更新排序score
            adv->multarget_pricesort_score = adv->pricesort_q * adv->bid - adv->ue_loss;
            CDEBUG_LOG("calc_base_fram adv[%lu] is bid[%u] pricesort_score[%lu] multarget_pricesort_score[%.2f]",
            adv->unit_id, adv->bid(), adv->pricesort_score, adv->multarget_pricesort_score);

        }
    }
    return 0;
}

char OCPX_FEEDBACK_DICT[] = "ocpx_feedback_dict";
int base_bid_adjust(
    QueryContext* q_ctx,
    uint64_t gid,
    const PluginParams* params,
    adv_list_t* advlist,
    void* extra_params, int run_level)
{
    CHECK_STAT((q_ctx != NULL && advlist != NULL && params != NULL),
            -1, "q_ctx or advlist or params is null");
    
    CDEBUG_LOG("Doing base_bid_adjust_framework");

    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter){
        advt_data_t* adv = *iter;
        if (!adv) continue;
        if (!adv->is_base_bid_fram) continue;

        if (g_switches_on(enable_ocpx_feedback_dict)) {
            uint32_t cmatch = TD(q_ctx).aspreq_data.cmatch[0];
            const feed::feedas::new_dict::z::OcpxFeedbackDict::V* ocpx_feedback_dict_ptr = NULL;
            CDEBUG_LOG("enable_ocpx_feedback_dict1 adv[%lu] bid[%u] reach_adjust_coe[%.2f] coe_tag[%u] cmatch[%u]", 
                        adv->unit_id, adv->bid(), adv->reach_adjust_coe, adv->reach_adjust_coe_tag, cmatch);
            if((ocpx_feedback_dict_ptr = OcpxFeedbackDict::seek(UNIT_DIM, adv->unit_id, cmatch)) != NULL) {
                adv->reach_adjust_coe = ocpx_feedback_dict_ptr->reach_adjust_coe();
                adv->reach_adjust_coe_tag = BAYES_FEEDBACK_TYPE;
            } else if ((ocpx_feedback_dict_ptr = OcpxFeedbackDict::seek(PLAN_DIM, adv->plan_id, cmatch)) != NULL) {
                adv->reach_adjust_coe = ocpx_feedback_dict_ptr->reach_adjust_coe();
                adv->reach_adjust_coe_tag = BAYES_FEEDBACK_TYPE;
            }
            CDEBUG_LOG("enable_ocpx_feedback_dict2 adv[%lu] bid[%u] reach_adjust_coe[%.2f] coe_tag[%u]", 
                        adv->unit_id, adv->bid(), adv->reach_adjust_coe, adv->reach_adjust_coe_tag);
        }

        adv->bid = adv->bid * adv->reach_adjust_coe;
        adv->pricesort_score = adv->pricesort_q * adv->bid; //更新排序score
        adv->multarget_pricesort_score = adv->pricesort_q * adv->bid - adv->ue_loss;
        CDEBUG_LOG("calc_bid_adjust_framework adv[%lu] bid[%u] reach_adjust_coe[%.2f] pricesort_score[%lu]", 
        adv->unit_id, adv->bid(), adv->reach_adjust_coe, adv->pricesort_score);
    }
    return 0;

}


extern char BES_ROIQ_FACTOR_BY_IDTYPE_DICT[];
extern char BES_ROIQ_CALIBRATION_DICT[];
extern char BES_ROIQ_SMALL_CALIBRATION_DICT[];
extern char BES_ROIQ_LOGIT_DELTA_DICT[];
namespace {
inline int adj_search(const uint32_t& cmatch, const uint64_t& key,
    const uint64_t& level, const std::string& cn, float& x) {
    CDEBUG_LOG("run adj_search");
    
    const feed::feedas::new_dict::z::BesRoiqLogitDeltaDict::V* dict_obj_ptr = NULL;
    if ((dict_obj_ptr = BesRoiqLogitDeltaDict::seek(cmatch, key, level, cn.c_str())) == NULL) {
        CDEBUG_LOG("Dict bes_roiq_logit_delta_dict cannot find "
            "cmatch[%u], key[%lu], level[%u], cn[%s], x[%f]",
            cmatch, key, level, cn.c_str());
        return 1;
         
    } 
    float k = dict_obj_ptr->k();
    float b = dict_obj_ptr->b();
    float logit = log(x / (1 - x));
    float x_new = 1 / (1 + exp(-k * logit - b));
    CDEBUG_LOG("Dict bes_roiq_logit_delta_dict cmatch[%u], key[%lu], level[%u], cn[%s], x[%f],"
            " k[%f], b[%f], new_x[%f]", cmatch, key, level, cn.c_str(), x, k, b, x_new);

    x = x_new;
    return 0;
}

inline int adj_search(const uint32_t& cmatch, const uint64_t& key,
    const uint64_t& level, const std::string& cn, float& x, bool is_cold_boost, const uint32_t cali_flag) {
    CDEBUG_LOG("run adj_search");
    
    const feed::feedas::new_dict::z::BesRoiqCalibrationDict::V* dict_obj_ptr = NULL;
    const feed::feedas::new_dict::z::BesRoiqSmallCalibrationDict::V* small_dict_obj_ptr = NULL;
    uint32_t find = 0;
    uint32_t bin_num = 0;
    if (is_cold_boost) { 
        if ((small_dict_obj_ptr = BesRoiqSmallCalibrationDict::seek(cmatch, key, level, cn.c_str(), cali_flag)) == NULL) {
            CDEBUG_LOG("Dict bes_roiq_calibrate_dict cannot find "
                "cmatch[%u], key[%lu], level[%u], cn[%s], cali_flag[%u], x[%f]",
                cmatch, key, level, cn.c_str(), cali_flag, x);
            return 1;
        }  
        find = 1;
        bin_num = small_dict_obj_ptr->bucket_item_size();
    } else {
        if ((dict_obj_ptr = BesRoiqCalibrationDict::seek(cmatch, key, level, cn.c_str(), cali_flag)) == NULL) {
            CDEBUG_LOG("Dict bes_roiq_calibrate_dict cannot find "
                "cmatch[%u], key[%lu], level[%u], cn[%s], cali_flag[%u], x[%f]",
                cmatch, key, level, cn.c_str(), cali_flag, x);
            return 1;
             
        } 
        find = 2;
        bin_num = dict_obj_ptr->bucket_item_size(); 
    }
    
    for (uint32_t i = 0; i < bin_num; ++i) {
        float left = 0;
        float right = 0;
        float a = 0;
        float b = 0;
        if (find == 1) {
            const auto& bucket = small_dict_obj_ptr->bucket_item(i);
            left = bucket.left();
            right = bucket.right();
            a = bucket.a();
            b = bucket.b();
        } else {
            const auto& bucket = dict_obj_ptr->bucket_item(i);
            left = bucket.left();
            right = bucket.right();
            a = bucket.a();
            b = bucket.b();
        } 
        if (x < left) {
            CDEBUG_LOG("Dict bes_roiq_calibrate_dict "
                "cmatch[%u], key[%lu], level[%u], cn[%s], cali_flag[%u], bin_idx[%u], x[%f],"
                " x less than inner lowest bound:%f",
                cmatch, key, level, cn.c_str(), cali_flag, i, x, left);
            return -1;
        }
        if (x < right) {
            float cali_x = a  * x + b;
            CDEBUG_LOG("Dict bes_roiq_calibrate_dict "
                "cmatch[%u], key[%lu], level[%u], cn[%s], cali_flag[%u], bin_idx[%u], x[%f],"
                " x range found, a[%f], b[%f], cali_x[%f]",
                cmatch, key, level, cn.c_str(), cali_flag, i, x, a, b, cali_x);
            x = cali_x;
            return 0;
        }
    }
    CDEBUG_LOG("Dict bes_roiq_calibrate_dict "
                     "cmatch[%u], key[%lu], level[%u], cn[%s], x[%f], cali_flag[%u]"
                     " not in range bound",
                     cmatch, key, level, cn.c_str(), x, cali_flag);
    return -1;
}
}

namespace {
inline int adj_search_by_idtype(const uint32_t& userid, float& x, int has_idfa) {
    CDEBUG_LOG("run adj_search_by_idtype");
    const feed::feedas::new_dict::z::BesRoiqFactorByIdTypeDict::V* dict_obj_ptr = NULL;
    CDEBUG_LOG("bes_roiq_factor_by_idtype_dict seeking, userid:[%lu], has_idfa:[%u], q:[%f]", userid, has_idfa, x);
    if ((dict_obj_ptr = BesRoiqFactorByIdTypeDict::seek(userid, has_idfa)) != NULL && dict_obj_ptr->q_factor() != NULL) {
        float cali_q = x * dict_obj_ptr->q_factor();
        CDEBUG_LOG("bes_roiq_factor_by_idtype_dict seek succ, userid[%lu], has_idfa[%u], q[%f], q_factor[%f], cali_q:[%f]", userid, has_idfa, x, dict_obj_ptr->q_factor(), cali_q);
        x = cali_q;
        return 1;
    } else {
        CDEBUG_LOG("bes_roiq_factor_by_idtype_dict seek null");
        return 0;
    } 
}
}


int besroiq_smart_bid(
    QueryContext* q_ctx,
    uint64_t gid,
    const PluginParams* params, 
    adv_list_t* advlist,
    void* extra_params, int run_level) {

    CHECK_STAT((advlist != NULL && params != NULL),
            -1, "advlist or params is null");

    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    uint32_t cmatch = aspreq_data.cmatch[0];
    std::string cn(aspreq_data.charge_name);
    std::string tu_id = aspreq_data.chargelog[0].tu;
    static const uint32_t MAX_LEN = 32;
    char bes_level[MAX_LEN] = {0};
    sprintf(bes_level, "%u", aspreq_data.bes_stra.bes_level);
    uint32_t userid = 0;
    uint64_t planid = 0;
    uint64_t unitid = 0;
    uint32_t trans_type = 0;
    uint32_t mining_type = 0;
    int res = 0;
    uint32_t cache_adv_flag = 0;
    uint32_t has_idfa = 0;
    int res_ios_q_factor = 0;
  
    if (g_switches_on(enable_bes_roiq_factor_by_idtype)) {
        if (strlen(aspreq_data.idfa) > 2) {
            has_idfa = 1;
        }
        CDEBUG_LOG("bes_roiq_factor_by_idtype has_idfa:[%u], idfa:[%s]", has_idfa, aspreq_data.idfa);
    } 

#define SEARCH_DELTA(key, level, cn, roiq) do \
    { \
        if (res == 2) break; \
        res = 0; \
        int ret = 0; \
        if (roiq < 1 && roiq > 0) { \
            ret = adj_search(cmatch, key, level, cn, roiq); \
            if (ret == 1) { \
                ret = adj_search(cmatch, key, level, "0", roiq); \
            } \
        } \
        if (ret == 0) { res = 0; break; } \
        res = 1; \
    } while(0)

#define CONTINUE_DELTA \
            if (res == 0) { \
                adv->logit_delta_roiq = froiq * Q_FACTOR; \
                res = 2; \
            }

#define SEARCH(key, level, cn, roiq, is_cold_boost, cali_flag) do \
    { \
        res = 0; \
        int ret = 0; \
        if (g_switches_on(enable_bes_roiq_cache_calibrate)) { \
            ret = adj_search(cmatch, key, level, cn, roiq, is_cold_boost, cali_flag); \
            if (ret == 1) { \
                ret = adj_search(cmatch, key, level, "0", roiq, is_cold_boost, cali_flag); \
            } \
        } \
        if (ret == 0) { res = 0; break; } \
        res = 1; \
    } while(0)

#define CONTINUE \
            if (res == 0) { \
                if (g_switches_on(enable_bes_roiq_factor_by_idtype)) { \
                    if (aspreq_data.os_id == MOB_OS_ID_IPHONE) {\
                        CDEBUG_LOG("bes_roiq_factor_by_idtype, after cali, froiq:[%f]", froiq);\
                        int ret = adj_search_by_idtype(userid, froiq, has_idfa); \
                        if (ret == 1) {\
                            res_ios_q_factor = 1;\
                        }\
                        CDEBUG_LOG("adj_search_by_idtype after cali, ret:[%u], froiq:[%f]", ret, froiq);\
                    }\
                } \
                if (g_switches_on(enable_besroiq_only_pricescore)) { \
                    uint32_t roiq = froiq * Q_FACTOR; \
                    if (g_switches_on(besroiq_calibration)) { \
                        if (adv->roiq != 0) { \
                            adv->bid = (uint32_t) (adv->bid * roiq / adv->roiq); \
                            if (g_switches_on(enable_float_bid)) { \
                                CDEBUG_LOG("before besroiq calibration float_bid:[%f]", adv->float_bid); \
                                adv->float_bid = (float) (adv->float_bid * roiq / adv->roiq); \
                                CDEBUG_LOG("besroiq calibration float_bid:[%f], new_roiq[%u], roiq[%u]", adv->float_bid, roiq, adv->roiq); \
                            } \
                        } \
                        adv->roiq = roiq; \
                        CDEBUG_LOG("besroiq calibration roiq:[%u], bid:[%u]", adv->roiq, adv->bid()); \
                    } else { \
                        adv->bid = (uint32_t) (adv->ocpc_bid \
                            * adv->obid_ratio * roiq / Q_FACTOR); \
                    } \
                   CDEBUG_LOG("enable besroiq only price score: roiq=[%u]", roiq); \
                } else { \
                    adv->roiq = froiq * Q_FACTOR; \
                    adv->bid = (uint32_t) (adv->ocpc_bid \
                        * adv->obid_ratio * adv->roiq / Q_FACTOR); \
                } \
                adv->pricesort_score = adv->pricesort_q * adv->bid; \
                adv->multarget_pricesort_score = adv->pricesort_q * adv->bid - adv->ue_loss; \
                continue; \
            }

    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
        advt_data_t* adv = *iter;
        if (!adv) continue;
        if (adv->bid_type == OCPC_BID_TYPE && adv->ocpc_level == OCPC_SECOND_LEVEL) {
            userid = adv->user_id;
            planid = adv->plan_id;
            unitid = adv->unit_id;
            trans_type = adv->trans_type;
            mining_type = adv->mining_type;
            if (g_switches_on(enable_bes_roiq_cache_calibrate) && adv->is_bes_cache_adv) {
                cache_adv_flag = 1;
            } else {
                cache_adv_flag = 0;
            }    
            bool is_cold_boost = adv->is_request_feedbesroihq_coldboost_succ;
            float froiq = float(adv->roiq) / Q_FACTOR;

            if (!g_switches_on(close_set_roiq_cali_in_smartbid)) {
                if (g_switches_on(enable_bes_roiq_logit_delta)) {
                    CDEBUG_LOG("bes_roiq_logit_delta, adv[%u], tu_id[%s], froiq[%f]", 
                            adv->idea_id, tu_id.c_str(), froiq);
                    res = 0;
                    // unitid is level 4
                    SEARCH_DELTA(unitid, 4, tu_id, froiq);
                    CONTINUE_DELTA;
                    // planid is level 3
                    SEARCH_DELTA(planid, 3, tu_id, froiq);
                    CONTINUE_DELTA;
                    // userid is level 2
                    SEARCH_DELTA(userid, 2, tu_id, froiq);
                    CONTINUE_DELTA;
                    // trans_type is level 1
                    SEARCH_DELTA(trans_type, 1, tu_id, froiq);
                    CONTINUE_DELTA;
                    // cmatch default value 0
                    SEARCH_DELTA(0, 0, tu_id, froiq);
                    CONTINUE_DELTA;
                    CDEBUG_LOG("after logit delta, adv[%u], tu_id[%s], new_roiq[%f], logit_delta_roiq[%u]", 
                            adv->idea_id, tu_id.c_str(), froiq, adv->logit_delta_roiq);
                }
            } else {
                CDEBUG_LOG("adv[%u] set roiq cali q[%f] in data_prepare", 
                                adv->idea_id, froiq);
            }

            res = 0;
            // tu->cn->bes_level
            if (!g_switches_on(close_set_roiq_cali_in_smartbid)) {
                if (g_switches_on(adjust_bid_ratio_on_tu)) {
                    CDEBUG_LOG("adv[%u], tu_id[%s], froiq[%f]",
                        adv->idea_id, tu_id.c_str(), froiq);
                    if (g_switches_on(roiq_calibrate_support_mining_type)) {
                        CDEBUG_LOG("start roiq calibration support mining_type[%u]", adv->mining_type);
                        // tu - unitid - mining_type is level 9
                        SEARCH(unitid, 9, tu_id, froiq, is_cold_boost, mining_type);
                        CONTINUE;
                        // tu - planid - mining_type is level 8
                        SEARCH(planid, 8, tu_id, froiq, is_cold_boost, mining_type);
                        CONTINUE;
                        // tu - userid - mining_type is level 7
                        SEARCH(userid, 7, tu_id, froiq, is_cold_boost, mining_type);
                        CONTINUE;
                        // tu - trans_type - mining_type is level 6
                        SEARCH(trans_type, 6, tu_id, froiq, is_cold_boost, mining_type);
                        CONTINUE;
                        // tu - mining_type default value 5
                        SEARCH(0, 5, tu_id, froiq, is_cold_boost, mining_type);
                        CONTINUE;
                    }
                    // unitid is level 4
                    SEARCH(unitid, 4, tu_id, froiq, is_cold_boost, cache_adv_flag);
                    CONTINUE;
                    // planid is level 3
                    SEARCH(planid, 3, tu_id, froiq, is_cold_boost, cache_adv_flag);
                    CONTINUE;
                    // userid is level 2
                    SEARCH(userid, 2, tu_id, froiq, is_cold_boost, cache_adv_flag);
                    CONTINUE;
                    // trans_type is level 1
                    SEARCH(trans_type, 1, tu_id, froiq, is_cold_boost, cache_adv_flag);
                    CONTINUE;
                    // cmatch default value 0
                    SEARCH(0, 0, tu_id, froiq, is_cold_boost, cache_adv_flag);
                    CONTINUE;
                }
                if (g_switches_on(roiq_calibrate_support_mining_type)) {
                    CDEBUG_LOG("start roiq calibration support mining_type[%u]", adv->mining_type);
                    // cn - unitid - mining_type is level 9
                    SEARCH(unitid, 9, cn, froiq, is_cold_boost, mining_type);
                    CONTINUE;
                    // cn - planid - mining_type is level 8
                    SEARCH(planid, 8, cn, froiq, is_cold_boost, mining_type);
                    CONTINUE;
                    // cn - userid - mining_type is level 7
                    SEARCH(userid, 7, cn, froiq, is_cold_boost, mining_type);
                    CONTINUE;
                    // cn - trans_type - mining_type is level 6
                    SEARCH(trans_type, 6, cn, froiq, is_cold_boost, mining_type);
                    CONTINUE;
                    // cn - mining_type default value 5
                    SEARCH(0, 5, cn, froiq, is_cold_boost, mining_type);
                    CONTINUE;
                }
                // unitid is level 4
                SEARCH(unitid, 4, cn, froiq, is_cold_boost, cache_adv_flag);
                CONTINUE;
                // planid is level 3
                SEARCH(planid, 3, cn, froiq, is_cold_boost, cache_adv_flag);
                CONTINUE;
                // userid is level 2
                SEARCH(userid, 2, cn, froiq, is_cold_boost, cache_adv_flag);
                CONTINUE;
                // trans_type is level 1
                SEARCH(trans_type, 1, cn, froiq, is_cold_boost, cache_adv_flag);
                CONTINUE;
                // cmatch default value 0
                SEARCH(0, 0, cn, froiq, is_cold_boost, cache_adv_flag);
                CONTINUE;
                if (g_switches_on(adjust_bid_ratio_on_bes_level)) {
                    CDEBUG_LOG("adv[%u], bes_level[%s], froiq[%f]",
                        adv->idea_id, bes_level, froiq);
                    if (g_switches_on(roiq_calibrate_support_mining_type)) {
                        CDEBUG_LOG("start roiq calibration support mining_type[%u]", adv->mining_type);
                        // bes_level - unitid - mining_type is level 9
                        SEARCH(unitid, 9, bes_level, froiq, is_cold_boost, mining_type);
                        CONTINUE;
                        // bes_level - planid - mining_type is level 8
                        SEARCH(planid, 8, bes_level, froiq, is_cold_boost, mining_type);
                        CONTINUE;
                        // bes_level - userid - mining_type is level 7
                        SEARCH(userid, 7, bes_level, froiq, is_cold_boost, mining_type);
                        CONTINUE;
                        // bes_level - trans_type - mining_type is level 6
                        SEARCH(trans_type, 6, bes_level, froiq, is_cold_boost, mining_type);
                        CONTINUE;
                        // bes_level - mining_type default value 5
                        SEARCH(0, 5, bes_level, froiq, is_cold_boost, mining_type);
                        CONTINUE;
                    }
                    // unitid is level 4
                    SEARCH(unitid, 4, bes_level, froiq, is_cold_boost, cache_adv_flag);
                    CONTINUE;
                    // planid is level 3
                    SEARCH(planid, 3, bes_level, froiq, is_cold_boost, cache_adv_flag);
                    CONTINUE;
                    // userid is level 2
                    SEARCH(userid, 2, bes_level, froiq, is_cold_boost, cache_adv_flag);
                    CONTINUE;
                    // trans_type is level 1
                    SEARCH(trans_type, 1, bes_level, froiq, is_cold_boost, cache_adv_flag);
                    CONTINUE;
                    // cmatch default value 0
                    SEARCH(0, 0, bes_level, froiq, is_cold_boost, cache_adv_flag);
                    CONTINUE;
                }
                if (res_ios_q_factor == 0 && g_switches_on(enable_bes_roiq_factor_by_idtype)) { 
                    if (aspreq_data.os_id == MOB_OS_ID_IPHONE) {
                        CDEBUG_LOG("bes_roiq_factor_by_idtype, skip cali");
                        int ret = adj_search_by_idtype(userid, froiq, has_idfa);
                        if (ret == 1) {
                            CDEBUG_LOG("besroiq ios_q_facotor before roiq:[%u], bid:[%u]", adv->roiq, adv->bid());
                            uint32_t roiq = froiq * Q_FACTOR;
                            if (adv->roiq != 0) { 
                                adv->bid = (uint32_t) (adv->bid * roiq / adv->roiq); 
                                if (g_switches_on(enable_float_bid)) {
                                    CDEBUG_LOG("before besroiq ios_q_facotor float_bid:[%f]", adv->float_bid); \
                                    adv->float_bid = (float) (adv->float_bid * roiq / adv->roiq);
                                    CDEBUG_LOG("besroiq ios_q_facotor float_bid:[%f], new_roiq[%u], roiq[%u]", adv->float_bid, roiq, adv->roiq);
                                }
                            } 
                            adv->roiq = roiq;
                            CDEBUG_LOG("besroiq ios_q_facotor roiq:[%u], bid:[%u]", adv->roiq, adv->bid());
                        }
                        CDEBUG_LOG("bes_roiq_factor_by_idtype_skip_cali, ret:[%u]", ret);
                    }
                } 
            } else {
                CDEBUG_LOG("adv[%u] set roiq cali q[%f] in data_prepare", 
                                adv->idea_id, froiq);
                if (g_switches_on(enable_besroiq_only_pricescore)) { 
                    uint32_t roiq = froiq * Q_FACTOR; 
                    if (g_switches_on(besroiq_calibration)) { 
                        if (adv->roiq != 0) { 
                            adv->bid = (uint32_t) (adv->bid * roiq / adv->roiq); 
                            if (g_switches_on(enable_float_bid)) { 
                                CDEBUG_LOG("before besroiq calibration float_bid:[%f]", adv->float_bid); 
                                adv->float_bid = (float) (adv->float_bid * roiq / adv->roiq); 
                                CDEBUG_LOG("besroiq calibration float_bid:[%f], new_roiq[%u], roiq[%u]", adv->float_bid, roiq, adv->roiq); 
                            } 
                        } 
                        adv->roiq = roiq; 
                        CDEBUG_LOG("besroiq calibration roiq:[%u], bid:[%u]", adv->roiq, adv->bid()); 
                    } else { 
                        adv->bid = (uint32_t) (adv->ocpc_bid 
                            * adv->obid_ratio * roiq / Q_FACTOR); 
                    } 
                   CDEBUG_LOG("enable besroiq only price score: roiq=[%u]", roiq); 
                } else { 
                    adv->roiq = froiq * Q_FACTOR; 
                    adv->bid = (uint32_t) (adv->ocpc_bid 
                        * adv->obid_ratio * adv->roiq / Q_FACTOR); 
                } 
                adv->pricesort_score = adv->pricesort_q * adv->bid; 
                adv->multarget_pricesort_score = adv->pricesort_q * adv->bid - adv->ue_loss; 
            }
        }
    }
#undef CONTINUE_DELTA
#undef SEARCH_DELTA
#undef CONTINUE
#undef SEARCH
    return 0;
}


int ocpc_smart_bid(
    QueryContext* q_ctx,
    uint64_t gid,
    const PluginParams* params,
    adv_list_t* advlist,
    void* extra_params, int run_level)
{
    CHECK_STAT((advlist != NULL && params != NULL),
            -1, "advlist or params is null");
    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
        advt_data_t* adv = *iter;
        if (adv->bid_type == OCPC_BID_TYPE && adv->ocpc_level == OCPC_SECOND_LEVEL) {
            if (adv->max_roiq != 0 && adv->roiq > adv->max_roiq) {
                CDEBUG_LOG("adv unitid[%lu] hit ocpc and predictor roiq [%u] "
                        "greater than max_roiq[%d], set roiq=[%d]", adv->unit_id,
                        adv->roiq, adv->max_roiq, adv->max_roiq);
                adv->roiq = adv->max_roiq;
            }

            adv->bid = (uint32_t) (adv->ocpc_bid * adv->obid_ratio * adv->roiq / Q_FACTOR);
            CDEBUG_LOG("adv unitid[%lu] hit ocpc,set bid=[%u], ocpc_bid[%u], "
                    "obid_ratio[%f], roiq[%u]", adv->unit_id, adv->bid(),
                    adv->ocpc_bid, adv->obid_ratio, adv->roiq);
        }
    }
    return 0;
}

char BES_BID_RATIO_DICT[] = "bes_bid_ratio_dict";
int bes_smart_bid(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level)
{
    CHECK_STAT((q_ctx != NULL && params != NULL && advlist != NULL),
            -1, "q_ctx or advlist or params is null");
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    CHECK_STAT(aspreq_data.src_num >= 1, -1, "src_num is invalid");

    uint32_t cmatch = aspreq_data.cmatch[0];
    const char* app_sid = aspreq_data.chargelog[0].app_sid;
    const char* tu = aspreq_data.chargelog[0].tu;
    CDEBUG_LOG("bes smart bid, cmatch[%d] app_sid[%s] tu[%s]", cmatch, app_sid, tu);
    uint32_t device_brand_id = 0;
    const uint32_t ALL_KEY_CM = 0; 
    const feed::feedas::new_dict::z::BesBrandSortRatioSupport::V* bes_ratio_res_ptr = NULL;
    if (g_switches_on(bes_brand_sort_ratio) && aspreq_data.os_id == MOB_OS_ID_ANDROID) {
        const feed::feedas::new_dict::z::DeviceBrandFormatDict::V* device_brand_format_dict_ptr = NULL;
        if ((device_brand_format_dict_ptr = DeviceBrandFormatDict::seek(
                    aspreq_data.mobile_model)) != NULL){
            device_brand_id = device_brand_format_dict_ptr->device_brand_id();
        } else {
            device_brand_id = device_brand_id_default;
        }
        CDEBUG_LOG("device_brand[%s] format to id[%u]", aspreq_data.mobile_model,
                        device_brand_id);
    }

    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
        advt_data_t* adv = *iter;

        if ((g_switches_on(ecpc_mt_bid_control) && adv->ocpc_click_mode == OCPC_CLICK_MODE_MT) || 
            (g_switches_on(ecpc_at_bid_control) && adv->ocpc_click_mode == OCPC_CLICK_MODE_AT)) {
            CDEBUG_LOG("ecpc_adv[%lu] no need bes_smart_bid", adv->idea_id);
            continue;
        }
        // ocpc第二阶段广告跳过bes_smart_bid逻辑
        if (adv->bid_type == OCPC_BID_TYPE &&
            adv->ocpc_level == OCPC_SECOND_LEVEL && !g_switches_on(bes_ocpc_tu_smart_bid)) {
            CDEBUG_LOG("adv unitid[%lu] hit ocpc, no need bes_smart_bid adjust", adv->unit_id);
            continue;
        }

        const feed::feedas::new_dict::z::BesSmartBidDict::V* bes_smart_bid_res_ptr = NULL;

        bool is_seek_ok = false;
        float bes_bid_ratio = 1.0f;
        if ((bes_smart_bid_res_ptr = BesSmartBidDict::seek(cmatch, app_sid, tu)) != NULL) {
            is_seek_ok = true;
            bes_bid_ratio = bes_smart_bid_res_ptr->bid_ratio();
            CDEBUG_LOG("bes_smart_bid seek cmatch, app_sid, tu, adv[%lu], bid_ratio[%f]",
                    adv->idea_id, bes_bid_ratio);
        } else if ((bes_smart_bid_res_ptr = BesSmartBidDict::seek(
                    cmatch, app_sid, "0")) != NULL) {
            is_seek_ok = true;
            bes_bid_ratio = bes_smart_bid_res_ptr->bid_ratio();
            CDEBUG_LOG("bes_smart_bid seek cmatch, app_sid, adv[%lu], bid_ratio[%f]",
                    adv->idea_id, bes_bid_ratio);
        } else if ((bes_smart_bid_res_ptr = BesSmartBidDict::seek(
                    cmatch, "0", "0")) != NULL) {
            is_seek_ok = true;
            bes_bid_ratio = bes_smart_bid_res_ptr->bid_ratio();
            CDEBUG_LOG("bes_smart_bid seek cmatch, adv[%lu], bid_ratio[%f]",
                    adv->idea_id, bes_bid_ratio);
        }
        if (g_switches_on(bes_brand_sort_ratio) && adv->bid_type == CPC_BID_TYPE &&
            aspreq_data.os_id == MOB_OS_ID_ANDROID) {
            float brand_bid_ratio = 1.0f;
            if (search_brand_sort_ratio(cmatch, adv->user_id, device_brand_id, bes_ratio_res_ptr, brand_bid_ratio)) {
                CDEBUG_LOG("find cmatch[%u], userid[%lu], device_brand_id[%u] in dict",
                    cmatch, adv->user_id, device_brand_id);
            } else if (search_brand_sort_ratio(ALL_KEY_CM, adv->user_id, 
                        device_brand_id, bes_ratio_res_ptr, brand_bid_ratio)) {
                CDEBUG_LOG("find cmatch[%u], userid[%lu], device_brand_id[%u] in dict",
                    ALL_KEY_CM, adv->user_id, device_brand_id);
            } else {
                CDEBUG_LOG("can not find the ratio in bes_brand_sort_ratio_support");
            }
            CDEBUG_LOG("bes_brand_sort_ratio_support bes_bid_ratio is [%f]", brand_bid_ratio);
            
            if (brand_bid_ratio > 1e-6) {
                adv->bid = (uint32_t)(adv->bid * brand_bid_ratio);
                adv->bid_ratio = (float)(adv->bid_ratio * brand_bid_ratio);
            } 
        }

        if (is_seek_ok && bes_bid_ratio > 1e-6) {
            CDEBUG_LOG("adv[%lu] before bes_smart_bid bid[%u], bid_ratio[%f]",
                    adv->idea_id, adv->bid(), adv->bid_ratio);
            adv->bid = (uint32_t)(adv->bid * bes_bid_ratio);
            adv->bid_ratio = (float)(adv->bid_ratio * bes_bid_ratio);
            CDEBUG_LOG("adv[%lu] after bes_smart_bid bid[%u], bid_ratio[%f]",
                    adv->idea_id, adv->bid(), adv->bid_ratio);
            if (g_switches_on(enable_float_bid)) {
                CDEBUG_LOG("adv[%lu] before bes_smart_bid float_bid[%f], bid_ratio[%f]",
                    adv->idea_id, adv->float_bid, adv->bid_ratio);
                adv->float_bid = (float) (adv->float_bid * bes_bid_ratio);
                CDEBUG_LOG("adv[%lu] after bes_smart_bid float_bid[%f], bid_ratio[%f]",
                    adv->idea_id, adv->float_bid, adv->bid_ratio);
            }
        } else {
            CDEBUG_LOG("seek bes_smart_bid dict not found");
        }

        // 更新bid后需要跟新 pricesort_score 和 multarget_pricesort_score
        CDEBUG_LOG("adv[%lu], bid_ratio[%f], bes_bid_ratio[%f], ori_bid[%u], bid[%u]",
                adv->idea_id, adv->bid_ratio, bes_bid_ratio, adv->ori_bid, adv->bid());
        adv->pricesort_score = adv->pricesort_q * adv->bid;
        CDEBUG_LOG("adv[%lu], pricesort_score[%lu]", adv->idea_id, adv->pricesort_score);
        adv->multarget_pricesort_score = adv->pricesort_q * adv->bid - adv->ue_loss;
        CDEBUG_LOG("adv[%lu], ue_loss[%0.1f], multarget_pricesort_score[%0.1f]",
                adv->idea_id, adv->ue_loss, adv->multarget_pricesort_score);
    }

    return 0;
}

int anti_virtual_bid(
    QueryContext* q_ctx,
    uint64_t gid,
    const PluginParams* params,
    adv_list_t* advlist,
    void* extra_params, int run_level)
{
    CHECK_STAT((advlist != NULL && params != NULL),
            -1, "advlist or params is null");
    CHECK_STAT((params != NULL), -1, "params is null");

    return 0;
}

int bes_vvq_adjust_bid(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((q_ctx != NULL && params != NULL && advlist != NULL),
            -1, "q_ctx or advlist or params is null");
    
    for (iterator it = advlist->begin(); it != advlist->end(); ++it) {
        if ((*it)->bid_type != OCPC_BID_TYPE || (*it)->ocpc_level != OCPC_SECOND_LEVEL || 
                (*it)->bes_vvq <= 0) {
            continue;
        }
        
        if (g_switches_on(bes_enable_vvq_func_roiq) && (*it)->roiq < (*it)->bes_vvq_roiq_thr) {
            CDEBUG_LOG("adv[%lu] roiq[%u] vvq_roiq_thr[%u] not func vvq bid strategy",
                    (*it)->idea_id, (*it)->roiq, (*it)->bes_vvq_roiq_thr);
            continue;
        }

        if (g_switches_on(bes_enable_vvq_func) && (*it)->get_bes_vvq_strategy_info) {
            if ((*it)->bes_vvq >= (*it)->bes_vvq_thr1 && (*it)->bes_vvq < (*it)->bes_vvq_thr2
                    && (*it)->bes_vvq_thr2 > 0) {
                // mid
                (*it)->bes_vvq_bid_ratio = 1.0 - (*it)->bes_vvq_slope1 * 
                    ((*it)->bes_vvq_thr2 - (*it)->bes_vvq) / (*it)->bes_vvq_thr2;
            } else if ((*it)->bes_vvq >= (*it)->bes_vvq_thr2 && (*it)->bes_vvq_thr2 < 1000000) {
                // high
                (*it)->bes_vvq_bid_ratio = 1.0 + (*it)->bes_vvq_slope2 *
                    ((*it)->bes_vvq - (*it)->bes_vvq_thr2) / (1000000 - (*it)->bes_vvq_thr2);
            }
            
            (*it)->bes_vvq_bid_ratio = min((*it)->bes_vvq_bid_ratio, (*it)->bes_vvq_ratio_max);
            (*it)->bes_vvq_bid_ratio = max((*it)->bes_vvq_bid_ratio, (*it)->bes_vvq_ratio_min);
            
            uint32_t ori_bid = (*it)->bid;
            if (g_switches_on(whole_log_v4_remove_static_cast)) {
                (*it)->bid = (*it)->bid * (*it)->bes_vvq_bid_ratio;
            } else {
                (*it)->bid = static_cast<uint32_t>((*it)->bid * (*it)->bes_vvq_bid_ratio);
            }
            
            CDEBUG_LOG("bes_vvq adjust adv[%lu] from old_bid[%u] to new_bid[%u] "
                        "with vvq_bid_ratio[%f] from vvq[%u] thr1[%u] thr2[%u] slope1[%f] slope2[%f] "
                        "and min[%f] max[%f].", (*it)->idea_id, ori_bid, (*it)->bid(), 
                        (*it)->bes_vvq_bid_ratio, (*it)->bes_vvq, (*it)->bes_vvq_thr1, (*it)->bes_vvq_thr2,
                        (*it)->bes_vvq_slope1, (*it)->bes_vvq_slope2, 
                        (*it)->bes_vvq_ratio_min, (*it)->bes_vvq_ratio_max);
        }
        
    }
    
    return 0;
}

int bes_antiq_adjust_bid(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((q_ctx != NULL && params != NULL && advlist != NULL),
            -1, "q_ctx or advlist or params is null");
    
    for (iterator it = advlist->begin(); it != advlist->end(); ++it) {
        if ((*it)->bid_type != OCPC_BID_TYPE || (*it)->ocpc_level != OCPC_SECOND_LEVEL || 
                (*it)->bes_antiq <= 0) {
            continue;
        }
        
        if (g_switches_on(bes_enable_antiq_func) && (*it)->get_bes_antiq_strategy_info) {
            if ((*it)->bes_antiq > (*it)->bes_antiq_thr1 && (*it)->bes_antiq <= (*it)->bes_antiq_thr2
                    && (*it)->bes_antiq_thr2 > (*it)->bes_antiq_thr1) {
                (*it)->bes_antiq_bid_ratio = (*it)->bes_antiq_ratio_max - 
                    (*it)->bes_antiq_slope * ((*it)->bes_antiq - (*it)->bes_antiq_thr1) / 
                    ((*it)->bes_antiq_thr2 - (*it)->bes_antiq_thr1);
                
                (*it)->bes_antiq_bid_ratio = min((*it)->bes_antiq_bid_ratio, (*it)->bes_antiq_ratio_max);
                (*it)->bes_antiq_bid_ratio = max((*it)->bes_antiq_bid_ratio, (*it)->bes_antiq_ratio_min);
                
                uint32_t ori_bid = (*it)->bid;

                if (g_switches_on(whole_log_v4_remove_static_cast)) {
                    (*it)->bid = (*it)->bid * (*it)->bes_antiq_bid_ratio;
                } else {
                    (*it)->bid = static_cast<uint32_t>((*it)->bid * (*it)->bes_antiq_bid_ratio);
                }
                
                CDEBUG_LOG("bes_antiq adjust adv[%lu] from old_bid[%u] to new_bid[%u] "
                        "with antiq_bid_ratio[%f] from antiq[%u] thr1[%u] thr2[%u] slope[%f] "
                        "and min[%f] max[%f].", (*it)->idea_id,
                        ori_bid, (*it)->bid(), (*it)->bes_antiq_bid_ratio, (*it)->bes_antiq,
                        (*it)->bes_antiq_thr1, (*it)->bes_antiq_thr2,
                        (*it)->bes_antiq_slope, (*it)->bes_antiq_ratio_min, (*it)->bes_antiq_ratio_max);
            }
        }
    }

    return 0;
}

char BES_REMAIN_PREM_DICT[] = "bes_remain_prem_dict";
int bes_remain_adjust_bid(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((q_ctx != NULL && params != NULL && advlist != NULL),
            -1, "q_ctx or advlist or params is null");
    
    uint32_t cmatch = TD(q_ctx).aspreq_data.cmatch[0];
    const char* tu = TD(q_ctx).aspreq_data.chargelog[0].tu;
    
    for (iterator it = advlist->begin(); it != advlist->end(); ++it) {
        if ((*it)->bid_type != OCPC_BID_TYPE || (*it)->ocpc_level != OCPC_SECOND_LEVEL) {
            CDEBUG_LOG("prem skip no_ocpc: user_id[%u], bid_type[%u], ocpc_level[%u]",
                    (*it)->user_id, (*it)->bid_type, (*it)->ocpc_level);
            continue;
        }
        
        if (!g_switches_on(bes_remain_prem_func) || (*it)->remain_deeproiq <= 0) {
            CDEBUG_LOG("prem skip no remain[%u]: user_id[%u], bid_type[%u], ocpc_level[%u]",
                    (*it)->remain_deeproiq, (*it)->user_id, (*it)->bid_type, (*it)->ocpc_level);
            continue;
        }
        
        const feed::feedas::new_dict::z::BesRemainPremDict::V* bes_remain_prem_dict_ptr = NULL;
        
        bool prem_hit = false;
        if ((bes_remain_prem_dict_ptr = BesRemainPremDict::seek((*it)->user_id, cmatch, tu,
                        (*it)->remain_deep_trans_type)) != NULL) {
            prem_hit = true;
        } else if ((bes_remain_prem_dict_ptr = BesRemainPremDict::seek((*it)->user_id, cmatch, "*",
                        (*it)->remain_deep_trans_type)) != NULL) {
            prem_hit = true;
        }
        
        if (prem_hit && bes_remain_prem_dict_ptr != NULL) {
            float diff = 0.0;
            if (bes_remain_prem_dict_ptr->remain_stack() > 0) {
                diff = static_cast<float>((*it)->remain_deeproiq) / 
                    static_cast<float>(bes_remain_prem_dict_ptr->remain_stack());
            }
            
            float remain_ratio = 1.0f + (diff - 1.0f) * (diff > 1.0f ?
                    bes_remain_prem_dict_ptr->right_slope() : bes_remain_prem_dict_ptr->left_slope());
            
            (*it)->remain_prem_ratio = max(min(remain_ratio, bes_remain_prem_dict_ptr->prem_max()),
                    bes_remain_prem_dict_ptr->prem_min());
            
            uint32_t ori_bid = (*it)->bid;

            if (g_switches_on(whole_log_v4_remove_static_cast)) {
                (*it)->bid = (*it)->bid * (*it)->remain_prem_ratio;
            } else {
                (*it)->bid = static_cast<uint32_t>((*it)->bid * (*it)->remain_prem_ratio);
            }
            
            CDEBUG_LOG("adv[%lu] userid[%u] tu[%s] adjust bid from [%u] to [%u] with "
                    "remain_prem_ratio[%f] ori_prem_ratio[%f] from remainq[%u] remain_stack[%u] "
                    "right_slope[%f] left_slope[%f] prem_max[%f] prem_min[%f].",
                    (*it)->unit_id, (*it)->user_id, tu, ori_bid, (*it)->bid(),
                    (*it)->remain_prem_ratio, remain_ratio, 
                    (*it)->remain_deeproiq, bes_remain_prem_dict_ptr->remain_stack(),
                    bes_remain_prem_dict_ptr->right_slope(), bes_remain_prem_dict_ptr->left_slope(),
                    bes_remain_prem_dict_ptr->prem_max(), bes_remain_prem_dict_ptr->prem_min());
            
            bes_multarget_pricesort_score(*it);
        }
    }
    return 0;
}

char BES_USER_ADJUST_BID_DICT[] = "bes_user_adjust_bid_dict";
char BES_USERID_MINBID_DICT[] = "bes_userid_minbid_dict";
char BES_USERID_MAXBID_DICT[] = "bes_userid_maxbid_dict";
char BES_USER_ENTITY_MAXBID_DICT[] = "bes_user_entity_maxbid_dict";
int bes_user_adjust_bid(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level)
{
    CHECK_STAT((q_ctx != NULL && params != NULL && advlist != NULL),
            -1, "q_ctx or advlist or params is null");
    
    for (iterator it = advlist->begin(); it != advlist->end(); ++it) {
        //ocpc adv do not need to adjust bid
        if ((*it)->bid_type == OCPC_BID_TYPE && (*it)->ocpc_level == OCPC_SECOND_LEVEL) {
            CDEBUG_LOG("adv_bid_ratio: user_id[%u], bid_type[%u], ocpc_level[%u]",
                             (*it)->user_id, (*it)->bid_type, (*it)->ocpc_level);
            continue;
        }

        //cpc adv and ocpc first level adv
        const feed::feedas::new_dict::z::BesUserAdjustBidDict::V* adv_bid_ratio_res_ptr = NULL;
        uint32_t cmatch = TD(q_ctx).aspreq_data.cmatch[0];
        uint64_t user_id = (*it)->user_id;
        uint32_t ad_lib_src = (*it)->ad_lib_src;
        
        //userid*minbid set minbid
        if (g_switches_on(bes_userid_set_minbid)){
            uint32_t tmp_minbid = 0; 
            bool is_hit_dict = false;
            CDEBUG_LOG("before set adv[%lu] minbid[%u]", user_id, (*it)->minbid);
            //read dict
            const feed::feedas::new_dict::z::BesUseridMInbidDict::V* result_ptr = NULL;
            if ((result_ptr = BesUseridMInbidDict::seek(user_id, cmatch)) != NULL){
                tmp_minbid = result_ptr->minbid();
                is_hit_dict = true;
                CDEBUG_LOG("bes_userid_set_minbid seek user_id[%u],cmatch[%u] minbid[%u]",
                        user_id, cmatch, tmp_minbid);
            } else if ((result_ptr = BesUseridMInbidDict::seek(user_id, 0)) != NULL){
                tmp_minbid = result_ptr->minbid();
                is_hit_dict = true;
                CDEBUG_LOG("bes_userid_set_minbid seek user_id[%u], cmatch[ALL] minbid[%u]",
                        user_id, tmp_minbid);
            } else{
                CDEBUG_LOG("bes_userid_set_minbid not seek user_id[%u], cmatch[%u]",
                        user_id, cmatch);
            }
            //updte minbid
            if (is_hit_dict) {
                (*it)->minbid = tmp_minbid;
                CDEBUG_LOG("after set adv[%lu] minbid[%u]", user_id, (*it)->minbid);
            }
        }

        float adv_bid_ratio = 1.0;
        if ((adv_bid_ratio_res_ptr = BesUserAdjustBidDict::seek(
            user_id, ad_lib_src, cmatch)) != NULL){
            adv_bid_ratio = adv_bid_ratio_res_ptr->adv_bid_ratio();
            CDEBUG_LOG("adv_bid_ratio seek user_id[%u],ad_lib_src[%u],cmatch[%u],"
                             "adv_bid_ratio[%0.1f]",
            user_id, ad_lib_src, cmatch, adv_bid_ratio);
        }
        else if ((adv_bid_ratio_res_ptr = BesUserAdjustBidDict::seek(
            user_id, ad_lib_src, 0)) != NULL){
            adv_bid_ratio = adv_bid_ratio_res_ptr->adv_bid_ratio();
            CDEBUG_LOG("adv_bid_ratio seek user_id[%u],ad_lib_src[%u],cmatch[ALL],"
                             "adv_bid_ratio[%0.1f]",
            user_id, ad_lib_src, adv_bid_ratio);
        }
        else{
            CDEBUG_LOG("adv_bid_ratio seek user_id[%u],ad_lib_src[%u],cmatch[%u],"
                             "adv_bid_ratio(default)[%0.1f]",
            user_id, ad_lib_src, cmatch, adv_bid_ratio);
        }

        //update bid,pricesort_score, multarget_pricesort_score
        (*it)->bid = static_cast<uint32_t>((*it)->bid * adv_bid_ratio);
        
        if (g_switches_on(bes_cpc_entity_bid_limit) && (*it)->bid_type == CPC_BID_TYPE) {
            uint32_t cpc_maxbid = PD()->global_params_conf->bes_cpc_maxbid();
            uint32_t ori_cpcbid = (*it)->bid;
            const feed::feedas::new_dict::z::BesUserEntityMaxbidDict::V* bes_maxbid_dict_ptr = NULL;
            if ((bes_maxbid_dict_ptr = BesUserEntityMaxbidDict::seek(USER_ID_TYPE,
                            (*it)->user_id)) != NULL) {
                cpc_maxbid = bes_maxbid_dict_ptr->maxbid();
                CDEBUG_LOG("bes change user[%u] cpcbid limit from [%u] to [%u].",
                        (*it)->user_id, PD()->global_params_conf->bes_cpc_maxbid(), cpc_maxbid);
            } else if ((bes_maxbid_dict_ptr = BesUserEntityMaxbidDict::seek(ENTITY_ID_TYPE,
                            (*it)->entity_id_new)) != NULL) {
                cpc_maxbid = bes_maxbid_dict_ptr->maxbid();
                CDEBUG_LOG("bes change entity[%lu] cpcbid limit from [%u] to [%u].",
                        (*it)->entity_id_new, PD()->global_params_conf->bes_cpc_maxbid(), cpc_maxbid);
            }
            
            (*it)->bid = min(cpc_maxbid, (*it)->bid);
            CDEBUG_LOG("bes limit cpc user[%u] bid[%u] from ori[%u] with limit[%u].",
                    user_id, (*it)->bid(), ori_cpcbid, cpc_maxbid);
        } else if (g_switches_on(bes_ocpc_add_bid_limit) && (*it)->bid_type == CPC_BID_TYPE) {
            uint32_t cpc_maxbid = PD()->global_params_conf->bes_cpc_maxbid();
            uint32_t ori_cpcbid = (*it)->bid;
            const feed::feedas::new_dict::z::BesUseridMaxbidDict::V* bes_maxbid_dict_ptr = NULL;
            if ((bes_maxbid_dict_ptr = BesUseridMaxbidDict::seek(user_id)) != NULL) {
                cpc_maxbid = bes_maxbid_dict_ptr->maxbid();
                CDEBUG_LOG("bes change user[%u] cpcbid limit from [%u] to [%u].",
                        user_id, PD()->global_params_conf->bes_cpc_maxbid(), cpc_maxbid);
            }
            
            (*it)->bid = min(cpc_maxbid, (*it)->bid);
            CDEBUG_LOG("bes limit cpc user[%u] bid[%u] from ori[%u] with limit[%u].",
                    user_id, (*it)->bid(), ori_cpcbid, cpc_maxbid);
        }

        (*it)->pricesort_score = (*it)->pricesort_q * (*it)->bid;
        CDEBUG_LOG("adv bid ratio: user_id[%u], pricesort_score[%u],"
                         " pricesort_q[%u], bid[%u]", (*it)->user_id,
                         (*it)->pricesort_score, (*it)->pricesort_q, (*it)->bid());

        (*it)->multarget_pricesort_score = static_cast<double>((*it)->pricesort_q * (*it)->bid) - (*it)->ue_loss;
        CDEBUG_LOG("adv bid ratio: user_id[%u], multarget_pricesort_score[%.2f],"
                         " ue_loss[%.2f]", (*it)->user_id,
                         (*it)->multarget_pricesort_score, (*it)->ue_loss);

        //bes user adjust minbid
        uint32_t minbid_before = (*it)->minbid; 
        (*it)->minbid = static_cast<uint32_t>((*it)->minbid * adv_bid_ratio);
        CDEBUG_LOG("adv bid ratio: user_id[%u], minbid[%u], minbid_before[%u]",
                         (*it)->user_id, (*it)->minbid, minbid_before);
    }
    return 0;
}

char SRC_MINGTOU_PLAN[] = "src_mingtou_plan";
bool need_adjust_bid(advt_data_t* adv, uint32_t src_id) {
    if (!adv) {
        return false;
    }
    if (SrcMingtouPlanDict::seek(src_id, adv->plan_id) != NULL) {
        CDEBUG_LOG("adv[%lu] found in dict", adv->plan_id);
        return false;
    }
    return true;
}

//竖版视频对于非明投打折, 其他流量有需要的话可以复用
int src_antou_plan_adjust_bid(
    QueryContext* q_ctx,
    uint64_t gid,
    const PluginParams* params,
    adv_list_t* advlist,
    void* extra_params, int run_level)
{
    CHECK_STAT((q_ctx != NULL && advlist != NULL && params != NULL),
            -1, "q_ctx or advlist or params is null");
    uint32_t src_id = get_src_by_run_level(q_ctx, gid, run_level);
    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
        advt_data_t* adv = *iter;
        if (!adv) {
            continue;
        }
        if (need_adjust_bid(adv, src_id)) {
            if (adv->bid_type == OCPC_BID_TYPE || adv->bid_type == CPC_BID_TYPE) { 
                adv->bid = (uint32_t)(adv->bid * params->src_antou_plan_bid_ratio());
            }
        }
        CDEBUG_LOG("adv[%lu],vertical_video_adjust_bid[%u]", adv->idea_id, adv->bid());
    }
    return 0;
}

int set_rrate_bid(
    QueryContext* q_ctx,
    uint64_t gid,
    const PluginParams* params,
    adv_list_t* advlist,
    void* extra_params, int run_level)
{
    CHECK_STAT((q_ctx != NULL && advlist != NULL && params != NULL),
            -1, "q_ctx or advlist or params is null");
    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
        advt_data_t* adv = *iter;
        if (!adv) {
            continue;
        }
        uint32_t bid = adv->bid;
        const float EPSILON = 1e-6;
        if (adv->rrate > EPSILON) {
            adv->bid = (uint32_t)(adv->bid * adv->rrate + 0.5);
            CDEBUG_LOG("adv[%lu], bid[%u] adjust to rrate_bid[%u] by rrate[%0.3f]",
                    adv->idea_id, bid, adv->bid(), adv->rrate);
            if (adv->bid_type == CPM_BID_TYPE) {
                adv->pricesort_score = static_cast<uint64_t>(adv->bid * (Q_FACTOR / 10000));
                adv->multarget_pricesort_score = static_cast<double>(adv->bid * (Q_FACTOR / 10000) - adv->ue_loss);
            } else {
                adv->pricesort_score = adv->pricesort_q * adv->bid;
                adv->multarget_pricesort_score = adv->pricesort_q * adv->bid - adv->ue_loss;
            }
        }
    }
    return 0;
}

int preconvq_bid_ratio(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((advlist != NULL && params != NULL), -1, "advlist or params is null")
    if (!(g_switches_on(enable_preconvq)
          && PD()->global_params_conf->preconvq_usage_type() == PRECONVQ_USAGE_TYPE_HIS)) {
        return 0;
    }

    float preconvq_bid_ratio_max = max(params->preconvq_bid_ratio_max(), 1.0f);
    float preconvq_bid_ratio_min = min(max(params->preconvq_bid_ratio_min(), 0.0f), 1.0f);
    float preconvq_right_slope = params->preconvq_right_slope();
    float preconvq_left_slope = params->preconvq_left_slope();

    std::set<int> &need_request_preconvq = TD(q_ctx).need_request_preconvq;

    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
        advt_data_t* adv = *iter;

        bool adv_need_request_preconvq = false;
        if (g_switches_on(use_adv_need_request_preconvq)) {
            if (adv != NULL && adv->need_request_preconvq
                && adv->preconvq > 0 && adv->preconvq_his > 0) {
                adv_need_request_preconvq = true;
            }
        } else if (adv != NULL && adv->bid_type == OCPC_BID_TYPE
            && adv->ocpc_level == OCPC_SECOND_LEVEL
            && need_request_preconvq.find(adv->trans_type) != need_request_preconvq.end()
            && adv->preconvq > 0 && adv->preconvq_his > 0) {
            adv_need_request_preconvq = true;
        }

        if (adv_need_request_preconvq) {
            // 非第二阶段广告不进行溢价
            if (adv->ocpc_level != OCPC_SECOND_LEVEL) preconvq_bid_ratio_max = 1.0;

            float diff = static_cast<float>(adv->preconvq) / adv->preconvq_his;
            float preconvq_bid_ratio = 1.0 + (diff - 1.0) * (diff > 1.0 ? preconvq_right_slope : preconvq_left_slope);
            preconvq_bid_ratio = max(min(preconvq_bid_ratio, preconvq_bid_ratio_max), preconvq_bid_ratio_min);

            adv->preconvq_bid_ratio = preconvq_bid_ratio;
            adv->bid = (uint32_t)(adv->bid * adv->preconvq_bid_ratio);

            adv->pricesort_score = adv->pricesort_q * adv->bid;
            adv->multarget_pricesort_score = adv->pricesort_q * adv->bid - adv->ue_loss;
            CDEBUG_LOG("preconvq_bid_ratio adv[%lu] bid[%u] preconvq_bid_ratio[%f]",
                             adv->idea_id, adv->bid(), adv->preconvq_bid_ratio);
            CDEBUG_LOG("adv[%lu] bid[%u] pricesort_score[%lu] "
                       "preconvq_bid_ratio[%f] multarget_pricesort_score[%f]",
                       adv->idea_id, adv->bid(), adv->pricesort_score,
                       adv->preconvq_bid_ratio, adv->multarget_pricesort_score);
        }
    }
    return 0;
}

char LIVEROIQ_BID_RATIO_DICT[] = "liveroiq_bid_ratio_dict";
int liveroiq_bid_ratio(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((advlist != NULL && params != NULL), -1, "advlist or params is null")
    
    std::string livevideo_transtype_str = PD()->global_params_conf->unified_feedroiq_livevideo_transtype_list();
    std::string livevideo_srcid_str = PD()->global_params_conf->unified_feedroiq_livevideo_srcids();
    
    uint32_t src_id = get_src_by_run_level(q_ctx, gid, run_level);
    if (!is_src_in_config(livevideo_srcid_str, src_id)) {
        CDEBUG_LOG("src_id[%d] no need to cal liveroiq_bid_ratio",
                    src_id);
        return 0;
    }

    uint32_t avg_his_q = 0;
	float liveroiq_bid_ratio_max = 1.0;
    float liveroiq_bid_ratio_min = 1.0;
    float liveroiq_right_slope = 1.0;
    float liveroiq_left_slope = 1.0;

    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
        advt_data_t* adv = *iter;

        if (adv == NULL || adv->bid_type != OCPC_BID_TYPE 
                || adv->ocpc_level != OCPC_FIRST_LEVEL
                || !is_src_in_config(livevideo_transtype_str, adv->trans_type)
                || adv->orig_roiq <= 0) { 
            CDEBUG_LOG("invalid adv, skip cal liveroiq_bid_ratio");
            continue;
        }
        // only use for OCPC_FIRST_LEVEL
        CDEBUG_LOG("need cal liveroiq_bid_ratio: adv[%lu], src_id[%u], trans_type[%u], "
                            "bid_type[%u], ocpc_level[%u]",
                            adv->idea_id, src_id, adv->trans_type, adv->bid_type, adv->ocpc_level);
        
        const feed::feedas::new_dict::z::LiveroiqBidRatioDict::V* result_ptr = NULL;
        if ((result_ptr = LiveroiqBidRatioDict::seek(src_id, adv->trans_type)) != NULL) {
            avg_his_q = result_ptr->avg_his_q();
            liveroiq_bid_ratio_max = result_ptr->liveroiq_bid_ratio_max();
            liveroiq_bid_ratio_min = result_ptr->liveroiq_bid_ratio_min();
            liveroiq_right_slope = result_ptr->liveroiq_right_slope();
            liveroiq_left_slope = result_ptr->liveroiq_left_slope();
            CDEBUG_LOG("src_id[%u] transtype[%u] found liveroiq_bid_ratio dict params "
                                "[%u, %.2f, %.2f, %.2f, %.2f]", 
                                src_id, adv->trans_type, avg_his_q,
                                liveroiq_bid_ratio_max, liveroiq_bid_ratio_min, 
                                liveroiq_right_slope, liveroiq_left_slope);
        } else {
            CDEBUG_LOG("seek dict (%u, %u) is null, skip cal liveroiq_bid_ratio ",
                        src_id, adv->trans_type);
            continue;
        }

        if (avg_his_q == 0) {
            CDEBUG_LOG("src_id[%u] transtype[%u] avg_his_q=0 is invalid, skip cal liveroiq bid ratio",
                        src_id, adv->trans_type);
            continue;
        }

        CDEBUG_LOG("liveroiq_bid_ratio for adv[%lu] transtype[%d] ocpc_level[%d] bid[%u] orig_roiq[%u] "
                    "pricesort_score[%lu] multarget_pricesort_score[%.2f]",
                    adv->idea_id, adv->trans_type, adv->ocpc_level, adv->bid(), adv->orig_roiq,
                    adv->pricesort_score, adv->multarget_pricesort_score);
        // cal ecpc bid ratio
        float diff = static_cast<float>(adv->orig_roiq) / avg_his_q;
        float liveroiq_bid_ratio = 1.0 + (diff - 1.0) * (diff > 1.0 ? liveroiq_right_slope : liveroiq_left_slope);
        liveroiq_bid_ratio = max(min(liveroiq_bid_ratio, liveroiq_bid_ratio_max), liveroiq_bid_ratio_min);
        adv->liveroiq_bid_ratio = liveroiq_bid_ratio;

        adv->bid = (uint32_t)(adv->bid * adv->liveroiq_bid_ratio);
        adv->pricesort_score = adv->pricesort_q * adv->bid;
        adv->multarget_pricesort_score = adv->pricesort_q * adv->bid - adv->ue_loss;
        
        CDEBUG_LOG("after liveroiq_bid_ratio: adv[%lu] bid[%u] pricesort_score[%lu] "
                    "multarget_pricesort_score[%.2f] liveroiq_bid_ratio[%.2f] diff[%.2f]",
                    adv->idea_id, adv->bid(), adv->pricesort_score,
                    adv->multarget_pricesort_score, adv->liveroiq_bid_ratio, diff);
    }
    return 0;
}

char ASSISTQ_HISTORY_AVG_DICT[] = "assistq_history_avg_dict";
char ASSISTQ_SRCID_AD_ECPC_PARAM_DICT[] = "assistq_srcid_ad_ecpc_param_dict";
char ASSISTQ_SRCID_AD_HISTORY_AVG_DICT[] = "assistq_srcid_ad_history_avg_dict";
int assistq_ecpc_bid_ratio(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((advlist != NULL && params != NULL), -1, "advlist or params is null")

    uint32_t src_id = 0;
    //使用run_level来获取srcid,插件能在gid和多广告位队列两种级别自适应
    src_id = get_src_by_run_level(q_ctx, gid, run_level);

    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
        advt_data_t* adv = *iter;

        if (adv == NULL || adv->assistq <= 0 ||
               adv->bid_type != OCPC_BID_TYPE ||
               adv->ocpc_level != OCPC_SECOND_LEVEL) {
            continue;
        }

        float assistq_bid_ratio_max = params->assistq_bid_ratio_max();
        float assistq_bid_ratio_min = params->assistq_bid_ratio_min();
        float assistq_right_slope = params->assistq_right_slope();
        float assistq_left_slope = params->assistq_left_slope(); 
        
        if (g_switches_on(enable_assistq_use_param_from_dict)) {

            const feed::feedas::new_dict::z::AssistqSrcidAdEcpcParamDict::V* result_ptr = NULL;
            if ((result_ptr = AssistqSrcidAdEcpcParamDict::seek(src_id, USER_ID, adv->user_id)) != NULL) {
                    assistq_bid_ratio_max = result_ptr->assistq_bid_ratio_max();
                    assistq_bid_ratio_min = result_ptr->assistq_bid_ratio_min();
                    assistq_right_slope = result_ptr->assistq_right_slope();
                    assistq_left_slope = result_ptr->assistq_left_slope();
                    CDEBUG_LOG("src_id:%u adv:%lu user:%u found assistq ecpc params[%.2f, %.2f, %.2f, %.2f]", 
                            src_id, adv->idea_id, adv->user_id,
                            assistq_bid_ratio_max, assistq_bid_ratio_min, assistq_right_slope, assistq_left_slope);
            } else if ((result_ptr = AssistqSrcidAdEcpcParamDict::seek(src_id, 
                ENTITY_ID, adv->entity_id_new)) != NULL) {
                    assistq_bid_ratio_max = result_ptr->assistq_bid_ratio_max();
                    assistq_bid_ratio_min = result_ptr->assistq_bid_ratio_min();
                    assistq_right_slope = result_ptr->assistq_right_slope();
                    assistq_left_slope = result_ptr->assistq_left_slope();
                    CDEBUG_LOG(
                        "src_id:%u adv:%lu entity_id_new:%lu found assistq ecpc params[%.2f, %.2f, %.2f, %.2f]", 
                            src_id, adv->idea_id, adv->entity_id_new,
                            assistq_bid_ratio_max, assistq_bid_ratio_min, assistq_right_slope, assistq_left_slope);
            }
            
        }

        bool found_history_avg_q = false;
        // get assistq history avg assistq
        if (g_switches_on(enable_assistq_use_param_from_dict)) {
            const feed::feedas::new_dict::z::AssistqSrcidAdHistoryAvgDict::V* result_ptr = NULL;
            if ((result_ptr = AssistqSrcidAdHistoryAvgDict::seek(src_id, USER_ID, adv->user_id)) != NULL) {
                if (result_ptr->avg_his_q() != 0) {
                    adv->assistq_his_avg_q = result_ptr->avg_his_q();
                    found_history_avg_q = true;
                    CDEBUG_LOG("src_id:%u, adv:%lu user:%u found assistq_his_avg_q:%u",
                            src_id, adv->idea_id, adv->user_id, adv->assistq_his_avg_q);
                }
            } else if ((result_ptr = AssistqSrcidAdHistoryAvgDict::seek(src_id, 
                ENTITY_ID, adv->entity_id_new)) != NULL) {
                if (result_ptr->avg_his_q() != 0) {
                    adv->assistq_his_avg_q = result_ptr->avg_his_q();
                    found_history_avg_q = true;
                    CDEBUG_LOG("src_id:%u, adv:%lu entity_id_new:%lu found assistq_his_avg_q:%u",
                            src_id, adv->idea_id, adv->entity_id_new, adv->assistq_his_avg_q);
                }
            }

        } else {

            feedas::dict::AssistqHistoryAvgDict result;
            if (MDict::seek<ASSISTQ_HISTORY_AVG_DICT, feedas::dict::AssistqHistoryAvgDict>(ENTITY_ID, 
                adv->entity_id_new, &result) == xbuiltin::RESULT_FOUND) {
                if (result.has_avg_his_q() && result.avg_his_q() != 0) {
                    adv->assistq_his_avg_q = result.avg_his_q();
                    found_history_avg_q = true;
                    CDEBUG_LOG("adv:%lu found assistq_his_avg_q:%u entity_id_new:%lu",
                            adv->idea_id, adv->assistq_his_avg_q, adv->entity_id_new);
                }
            } else if (MDict::seek<ASSISTQ_HISTORY_AVG_DICT, feedas::dict::AssistqHistoryAvgDict>(USER_ID, 
                adv->user_id, &result) == xbuiltin::RESULT_FOUND) {
                if (result.has_avg_his_q() && result.avg_his_q() != 0) {
                    adv->assistq_his_avg_q = result.avg_his_q();
                    found_history_avg_q = true;
                    CDEBUG_LOG("adv:%lu found assistq_his_avg_q:%u user_id:%u",
                            adv->idea_id, adv->assistq_his_avg_q, adv->user_id);
                }
            }
        }
        if ((!found_history_avg_q) || (adv->assistq_his_avg_q == 0)) {
            CDEBUG_LOG("adv:%lu not found assistq_his_avg_q", adv->idea_id);
            continue;
        }

        float assistq_rate = adv->assistq * 1.0f / (adv->assistq_his_avg_q * 1.0f);

        float tmp_coef = assistq_right_slope;
        if (assistq_rate < 1.0f) {
            tmp_coef = assistq_left_slope;
        }

        float tmp_assistq_bid_ratio = 1.0f + (assistq_rate - 1.0f) * tmp_coef;
        if (tmp_assistq_bid_ratio > assistq_bid_ratio_max) {
            tmp_assistq_bid_ratio = assistq_bid_ratio_max;
        }
        if (tmp_assistq_bid_ratio < assistq_bid_ratio_min) {
            tmp_assistq_bid_ratio = assistq_bid_ratio_min;
        }

        if (tmp_assistq_bid_ratio < 0.0f) {
            tmp_assistq_bid_ratio = 1.0f;
        }

        adv->assistq_bid_ratio *= tmp_assistq_bid_ratio;

        CDEBUG_LOG("assistq_ecpc_bid_ratio: adv:%lu his_avg_q:%u coef:%.2f,%.2f minmax:%.2f,%.2f assistq_bid_ratio:%.2f "
                , adv->idea_id, adv->assistq_his_avg_q,
                assistq_left_slope, assistq_right_slope, assistq_bid_ratio_min,
                assistq_bid_ratio_max, adv->assistq_bid_ratio);

        // adjust logic for
        if (g_switches_on(enable_assistq_ecpc_bid_ratio)) {
            adv->bid = (uint32_t)(adv->bid * adv->assistq_bid_ratio);
            adv->pricesort_score = adv->pricesort_q * adv->bid;
            adv->multarget_pricesort_score = adv->pricesort_q * adv->bid - adv->ue_loss;
            CDEBUG_LOG("assistq_ecpc_bid_ratio: adv[%lu] bid[%u] pricesort_score[%lu] "
                             "assistq_bid_ratio[%f] multarget_pricesort_score[%f]",
                             adv->idea_id, adv->bid(), adv->pricesort_score,
                             adv->assistq_bid_ratio, adv->multarget_pricesort_score);
        }
    }
    return 0;
}

int grade_assist_ecpc_bid_adjust(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((advlist != NULL && params != NULL && q_ctx != NULL), -1, "advlist or params or q_ctx is null")

    (void) extra_params;

    uint32_t src_id = get_src_by_run_level(q_ctx, gid, run_level);
    float grade_assist_ratio_min = 1.0f;
    float grade_assist_ratio_max = 1.0f;
    float grade_assist_ratio = 1.0f;
    float grade_realtime_value = 0.0f;
    uint32_t grade_expected_value = 0;

    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
        advt_data_t* adv = *iter;
        grade_realtime_value = 0.0f;
        grade_expected_value = 0;
        if (adv == NULL || adv->bid_type != OCPC_BID_TYPE || adv->ocpc_level != OCPC_SECOND_LEVEL) {
            continue;
        }
        if (g_switches_on(enable_grade_assist_ecpc_bid_adjust)) {
            const feed::feedas::new_dict::z::GradingAssistDict::V* res_ptr = NULL;
            bool hit_flag = false;
            if ((res_ptr = GradingAssistDict::seek(src_id, USER_ID_TYPE, adv->user_id)) != NULL) {
                hit_flag = true;
            } else if ((res_ptr = GradingAssistDict::seek(0, USER_ID_TYPE, adv->user_id)) != NULL) {
                hit_flag = true;
            } else if ((res_ptr = GradingAssistDict::seek(src_id, ENTITY_ID_TYPE, adv->entity_id_new)) != NULL) {
                hit_flag = true;
            } else if ((res_ptr = GradingAssistDict::seek(0, ENTITY_ID_TYPE, adv->entity_id_new)) != NULL) {
                hit_flag = true;
            }
            if (hit_flag && res_ptr != NULL) {
                grade_assist_ratio_min = res_ptr->min_assist_ratio();
                grade_assist_ratio_max = res_ptr->max_assist_ratio();
                grade_expected_value = res_ptr->expected_grade();
                for (uint32_t i = 0; i < res_ptr->grade_num(); i++) {
                    grade_realtime_value += adv->grade_q_list[i] * res_ptr->grade_weights(i);
                }
                adv->grade_realtime_value = grade_realtime_value;
                if (grade_expected_value > 0) {
                    grade_assist_ratio = grade_realtime_value / (grade_expected_value * 1.0f);
                    // limit ratio range
                    if (grade_assist_ratio > grade_assist_ratio_max) {
                        grade_assist_ratio = grade_assist_ratio_max;
                    } else if (grade_assist_ratio < grade_assist_ratio_min) {
                        grade_assist_ratio = grade_assist_ratio_min;
                    }
                } else {
                    grade_assist_ratio = 1.0f;
                }
            } else {
                grade_assist_ratio = 1.0f;
            }
        
            adv->grade_assist_ratio = grade_assist_ratio;
            uint32_t orig_bid = adv->bid;
            adv->bid = (uint32_t)(adv->bid * adv->grade_assist_ratio);
            adv->pricesort_score = adv->pricesort_q * adv->bid;
            adv->multarget_pricesort_score = adv->pricesort_q * adv->bid - adv->ue_loss;
            CDEBUG_LOG("grade_assist_bid_adjust: adv[%lu] realtime_grade[%.2f] expected_grade[%u] " \
                        "orig_bid[%u] adjusted_bid[%u] grade_assist_ratio[%.2f]",
                        adv->idea_id, grade_realtime_value, grade_expected_value, 
                        orig_bid, adv->bid(), adv->grade_assist_ratio);
        }
    }
    return 0;
}

char LTVQ_HISTORY_AVG_DICT[] = "ltvq_history_avg_dict";
char LTVQ_SRCID_AD_ECPC_PARAM_DICT[] = "ltvq_srcid_ad_ecpc_param_dict";
char LTVQ_SRCID_AD_HISTORY_AVG_DICT[] = "ltvq_srcid_ad_history_avg_dict";

char CTRQ_ECPC_BID_RATIO_DICT[] = "ctrq_ecpc_bid_ratio_dict";
// asq 助攻策略，按transtype,srcid,advid维度选择不同的出价扶持系数和上下限
int ctrq_ecpc_bid_adjust(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((advlist != NULL && params != NULL), -1, "advlist or params is null")

    if (NULL == extra_params || NULL == q_ctx) {
        CDEBUG_LOG("extra_params or q_ctx is null");
    }

    uint32_t src_id = get_src_by_run_level(q_ctx, gid, run_level);
    // 默认的系数上下限
    float ctrq_ecpc_bid_ratio_max = 1.0f;
    float ctrq_ecpc_bid_ratio_min = 1.0f;
    uint32_t history_avg_ctrq = 0;
    
    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
        advt_data_t* adv = *iter;
        if (adv == NULL || adv->bid_type != OCPC_BID_TYPE || adv->ocpc_level != OCPC_SECOND_LEVEL) {
            continue;
        }
        if (g_switches_on(enable_ctrq_ecpc_bid_adjust)) {
            const feed::feedas::new_dict::z::CtrqEcpcBidRatioDict::V* res_ptr = NULL;
            if ((res_ptr = CtrqEcpcBidRatioDict::seek(
                adv->trans_type, src_id, UNIT_ID_TYPE, adv->unit_id)) != NULL) {
                ctrq_ecpc_bid_ratio_max = res_ptr->ratio_max();
                ctrq_ecpc_bid_ratio_min = res_ptr->ratio_min();
                history_avg_ctrq = res_ptr->history_avg_ctrq();
                if (history_avg_ctrq > 0) {
                    adv->ctrq_ecpc_bid_ratio = adv->ctrq * 1.0f / (history_avg_ctrq * 1.0f);
                } else {
                    adv->ctrq_ecpc_bid_ratio = ctrq_ecpc_bid_ratio_max;
                }
            } else if ((res_ptr = CtrqEcpcBidRatioDict::seek(
                adv->trans_type, src_id, USER_ID_TYPE, adv->user_id)) != NULL) {
                ctrq_ecpc_bid_ratio_max = res_ptr->ratio_max();
                ctrq_ecpc_bid_ratio_min = res_ptr->ratio_min();
                history_avg_ctrq = res_ptr->history_avg_ctrq();
                if (history_avg_ctrq > 0) {
                    adv->ctrq_ecpc_bid_ratio = adv->ctrq * 1.0f / (history_avg_ctrq * 1.0f);
                } else {
                    adv->ctrq_ecpc_bid_ratio = ctrq_ecpc_bid_ratio_max;
                }
            } else if ((res_ptr = CtrqEcpcBidRatioDict::seek(
                adv->trans_type, src_id, ENTITY_ID_TYPE, adv->entity_id_new)) != NULL) {
                ctrq_ecpc_bid_ratio_max = res_ptr->ratio_max();
                ctrq_ecpc_bid_ratio_min = res_ptr->ratio_min();
                history_avg_ctrq = res_ptr->history_avg_ctrq();
                if (history_avg_ctrq > 0) {
                    adv->ctrq_ecpc_bid_ratio = adv->ctrq * 1.0f / (history_avg_ctrq * 1.0f);
                } else {
                    adv->ctrq_ecpc_bid_ratio = ctrq_ecpc_bid_ratio_max;
                }
            } else {
                adv->ctrq_ecpc_bid_ratio = 1.0f;
            }
            
            // 计算扶持系数: pred_ctrq / avg_ctrq, 范围限制
            adv->ctrq_ecpc_bid_ratio = adv->ctrq_ecpc_bid_ratio > ctrq_ecpc_bid_ratio_max ? ctrq_ecpc_bid_ratio_max : adv->ctrq_ecpc_bid_ratio;
            adv->ctrq_ecpc_bid_ratio = adv->ctrq_ecpc_bid_ratio < ctrq_ecpc_bid_ratio_min ? ctrq_ecpc_bid_ratio_min : adv->ctrq_ecpc_bid_ratio;
            
            uint32_t orig_bid = adv->bid;
            adv->bid = (uint32_t)(adv->bid * adv->ctrq_ecpc_bid_ratio);
            adv->pricesort_score = adv->pricesort_q * adv->bid;
            adv->multarget_pricesort_score = adv->pricesort_q * adv->bid - adv->ue_loss;
            CDEBUG_LOG("ctrq_ecpc_bid_adjust: adv[%lu] pred_ctrq[%u] history_avg_ctrq[%u] " \
                        "orig_bid[%u] adjusted_bid[%u] ctrq_ecpc_bid_ratio[%.2f]",
                        adv->idea_id, adv->ctrq, history_avg_ctrq, orig_bid, adv->bid(), adv->ctrq_ecpc_bid_ratio);
        }
    }
    return 0;
}

int reshow_adv_bid_adjust(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((advlist != NULL && params != NULL), -1, "advlist or params is null")
    uint32_t reshow_fixed_bid = PD()->global_params_conf->reshow_fixed_bid();
    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
        advt_data_t* adv = *iter;
        if ( adv != NULL && g_switches_on(reshow_adv_sort_by_ctr) 
                && adv->need_reshow && TD(q_ctx)._is_reshow_exp_cuid) {
            adv->ori_pricesort_score = adv->pricesort_q * adv->bid;
            adv->reshow_ori_bid = adv->bid;
            adv->bid = reshow_fixed_bid;
            adv->pricesort_score = adv->pricesort_q * adv->bid;
            adv->is_fixed_reshow_bid = true;
            CDEBUG_LOG("cuid is reshow_exp_cuid adv[%u] bid[%u] reshow_ori_bid[%u] "
                    "ori_pricesort_score[%lu] pricesort_q[%lu]", adv->user_id, adv->bid(), adv->reshow_ori_bid,
                    adv->ori_pricesort_score, adv->pricesort_q);
        }
    }
    return 0;
}

// BES助攻q 溢价机制
int bes_assistq_bid_ratio(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((advlist != NULL && params != NULL), -1, "advlist or params is null")
    if (!(g_switches_on(enable_bes_assistq))) {
        return 0;
    }
    float bes_assistq_bid_ratio_max = max(params->bes_assistq_bid_ratio_max(), 1.0f);
    float bes_assistq_bid_ratio_min = min(max(params->bes_assistq_bid_ratio_min(), 0.0f), 1.0f);
    float bes_assistq_right_slope = params->bes_assistq_right_slope();
    float bes_assistq_left_slope = params->bes_assistq_left_slope();
    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
        advt_data_t* adv = *iter;
        float bes_assistq_bid_ratio_tmp = adv->bes_assistq_bid_ratio;
        // ctrq 门槛
        if (g_switches_on(enable_bes_assistq_with_ctrq_threshold)) {
            const uint32_t bes_assistq_ctrq_threshold = PD()->global_params_conf->bes_assistq_ctrq_threshold();
            if (adv->ctrq < bes_assistq_ctrq_threshold) {
                return 0;
            }
        }
        
        if (!(adv->model_bitmap & BES_ASSISTQ_MODEL) || adv->bes_assistq <= 0 || adv->bes_assistq_all_avg <= 0
            || adv->bid_type != OCPC_BID_TYPE || adv->ocpc_level != OCPC_SECOND_LEVEL) {
            continue;
        }

        float diff = static_cast<float>(adv->bes_assistq) / adv->bes_assistq_all_avg;
        adv->bes_assistq_bid_ratio = 1.0f + (diff - 1.0f) * (diff > 1.0f ? bes_assistq_right_slope : bes_assistq_left_slope);

        if (g_switches_on(enable_bes_assistq_with_k)) {
            float k = 1.0;
            const auto &bes_assistq_bucket_vec = adv->bes_assistq_bucket_vec;
            for (int i = bes_assistq_bucket_vec.size() - 1; i >= 0; --i) {
                if (bes_assistq_bucket_vec[i].first <= adv->bes_assistq) {
                    k = bes_assistq_bucket_vec[i].second;
                    break;
                }
            }
            adv->bes_assistq_k_val = k;
            adv->bes_assistq_bid_ratio *= k;
        }
        
        adv->bes_assistq_bid_ratio = max(min(adv->bes_assistq_bid_ratio, bes_assistq_bid_ratio_max), bes_assistq_bid_ratio_min);
        adv->bid = static_cast<uint32_t>(adv->bid * adv->bes_assistq_bid_ratio);


        adv->is_bid_ratio_with_assistq = true;
        adv->pricesort_score = adv->pricesort_q * adv->bid;
        adv->multarget_pricesort_score = adv->pricesort_q * adv->bid - adv->ue_loss;
        CDEBUG_LOG("bes_assistq_bucket_bid_ratio: adv[%lu] bid[%u] bes_assistq_bid_ratio[%f] bes_assistq_k_val[%.2f]",
                         adv->idea_id, adv->bid(), adv->bes_assistq_bid_ratio, adv->bes_assistq_k_val);
        CDEBUG_LOG("adv[%lu] bid[%u] pricesort_score[%lu] bes_assistq_bid_ratio[%f] multarget_pricesort_score[%f]",
                   adv->idea_id, adv->bid(), adv->pricesort_score,
                   adv->bes_assistq_bid_ratio, adv->multarget_pricesort_score);

        if(g_switches_on(bes_assistq_count)) {
            adv->bes_assistq_bid_ratio = adv->bes_assistq_bid_ratio * bes_assistq_bid_ratio_tmp;
        }
    }
    return 0;
}

// 助攻q溢价机制
int bid_ratio_by_assistq(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((advlist != NULL && params != NULL), -1, "advlist or params is null")
 
    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
        advt_data_t* adv = *iter;
        if (!adv) {
            continue;
        }
        float assistq_bid_ratio = 1.0;
        float assistq_bid_ratio_max = 1.0;
        float assistq_bid_ratio_min = 1.0;
        uint32_t ctrq_threshold = 0;
        uint32_t roiq_threshold = 0;
        uint32_t deeproiq_threshold = 0;
        uint32_t payq_threshold = 0;
        bool is_bid_ratio_with_assistq = false;

        if (g_switches_on(enable_split_assistq_request_and_apply)) {
            if (adv->need_apply_assistq_strategy == false) {
                CDEBUG_LOG("adv[%lu] not need apply assistq_strategy", adv->unit_id);
                continue;
            }
        }
 
        for (uint32_t i = 0; i < ASSISTQ_VALUE_SIZE && i < PD()->global_params_conf->assistq_num(); ++i) {
            assist_q_value_t &assistq_value = adv->assistq_value[i];
            // 助攻Q请求失败 or 未请求 or 历史Q值为0 or 策略type不匹配 则该助攻Q不参与调价
            if (assistq_value.valid == false || assistq_value.qvalue <= 0 || assistq_value.params.his_val <= 0 || 
                !(assistq_value.strategy_type & BID_RATIO_BY_ASSISTQ)) { 
                CDEBUG_LOG("invalid assistq_type[%u]", i);
                continue; 
            }
            // q值门槛 都一样
            ctrq_threshold = assistq_value.params.bid_ratio_ctrq_threshold;
            roiq_threshold = assistq_value.params.bid_ratio_roiq_threshold;
            deeproiq_threshold = assistq_value.params.bid_ratio_deeproiq_threshold;
            payq_threshold = assistq_value.params.bid_ratio_payq_threshold;
 
            // 若不满足q值门槛则不溢价 若不满足q值门槛则不用这个助攻Q溢价 支持每个助攻q设置不同的q值门槛
            if (!(ctrq_threshold == 0 || adv->ctrq >= ctrq_threshold) || !(roiq_threshold == 0 || adv->roiq >= roiq_threshold) || 
                !(deeproiq_threshold == 0 || adv->deeproiq >= deeproiq_threshold) || !(payq_threshold == 0 || adv->feedpayq >= payq_threshold)){
                CDEBUG_LOG("adv[%lu] assistq_bid_ratio: q_threshold failed", adv->unit_id);
                continue;
            }
 
            // 大小限制 都配置一样取最后一个即可
            assistq_bid_ratio_max = assistq_value.params.bid_ratio_max;
            assistq_bid_ratio_min = assistq_value.params.bid_ratio_min;
 
            float diff = static_cast<float>(assistq_value.qvalue) / assistq_value.params.his_val;
            float assistq_bid_ratio_tmp = 1.0f + (diff - 1.0f) * (diff > 1.0f ? assistq_value.params.right_slope : assistq_value.params.left_slope);

            if (g_switches_on(bes_assistq_bidratio_leftslope)) {
                if (assistq_value.params.his_val == 0) {
                    diff = 0.0f;
                } else {
                    diff = (static_cast<float>(assistq_value.qvalue) - assistq_value.params.his_val) / assistq_value.params.his_val;
                }
                assistq_bid_ratio_tmp = diff * (diff > 0.0f ? assistq_value.params.right_slope : assistq_value.params.left_slope);
            } else if (g_switches_on(enable_bes_assistq_bid_ratio_update)) {
                if (assistq_value.qvalue <= assistq_value.params.his_val || assistq_value.params.his_val == 0){
                    diff = 0.0f;
                }else{
                    diff = static_cast<float>(assistq_value.qvalue - assistq_value.params.his_val) / assistq_value.params.his_val;
                }
                assistq_bid_ratio_tmp = diff * (diff > 0.0f ? assistq_value.params.right_slope : assistq_value.params.left_slope);
            }
            CDEBUG_LOG("adv[%lu] assistq_bid_ratio_tmp[%.2f]", adv->unit_id, assistq_bid_ratio_tmp);
            // q值分桶取k值
            float k = 1.0;
            const auto &assistq_bucket_vec = assistq_value.params.bucket_item;
            for (int i = assistq_bucket_vec.size() - 1; i >= 0; --i) {
                if (assistq_bucket_vec[i].first <= assistq_value.qvalue) {
                    k = assistq_bucket_vec[i].second;
                    break;
                }
            }
            assistq_bid_ratio_tmp *= k;
            if (g_switches_on(enable_bes_assistq_bid_ratio_update) || g_switches_on(bes_assistq_bidratio_leftslope)) {
                assistq_bid_ratio_tmp += 1.0f;
                CDEBUG_LOG("adv[%lu] assistq_bid_ratio_tmp_add_new[%.2f]", adv->unit_id, assistq_bid_ratio_tmp);
            }
            assistq_value.params.bid_ratio = assistq_bid_ratio_tmp;
            assistq_value.params.k = k;
            // 累乘bid_ratio
            assistq_bid_ratio *= assistq_bid_ratio_tmp; 
            is_bid_ratio_with_assistq = true;
            CDEBUG_LOG("adv[%lu] assistq_bid_ratio: assistq_type[%u] bid_ratio[%.2f] k[%.2f]", adv->unit_id, i, assistq_bid_ratio_tmp, k);
        }
        assistq_bid_ratio = max(min(assistq_bid_ratio, assistq_bid_ratio_max), assistq_bid_ratio_min);
 
        //修改assistq_value.params.bid_ratio
        for (uint32_t i = 0; i < ASSISTQ_VALUE_SIZE && i < PD()->global_params_conf->assistq_num(); ++i) {
            assist_q_value_t &assistq_value = adv->assistq_value[i];
            if (assistq_value.valid == false || assistq_value.qvalue <= 0 || assistq_value.params.his_val <= 0 || 
                !(assistq_value.strategy_type & BID_RATIO_BY_ASSISTQ)) { 
                continue; 
            }
            ctrq_threshold = assistq_value.params.bid_ratio_ctrq_threshold;
            roiq_threshold = assistq_value.params.bid_ratio_roiq_threshold;
            deeproiq_threshold = assistq_value.params.bid_ratio_deeproiq_threshold;
            payq_threshold = assistq_value.params.bid_ratio_payq_threshold;
            
            if (!(ctrq_threshold == 0 || adv->ctrq >= ctrq_threshold) || !(roiq_threshold == 0 || adv->roiq >= roiq_threshold) || 
                !(deeproiq_threshold == 0 || adv->deeproiq >= deeproiq_threshold) || !(payq_threshold == 0 || adv->feedpayq >= payq_threshold)){
                continue;
            }
            assistq_value.params.bid_ratio = assistq_bid_ratio;       
        }
        CDEBUG_LOG("before assistq_bid_ratio: adv[%lu] bid[%u]", adv->unit_id, adv->bid());
        if (g_switches_on(whole_log_v4_remove_static_cast)) {
            adv->bid = adv->bid * assistq_bid_ratio;
        } else {
            adv->bid = static_cast<uint32_t>(adv->bid * assistq_bid_ratio);
        }
        adv->pricesort_score = adv->pricesort_q * adv->bid;
        adv->multarget_pricesort_score = adv->pricesort_q * adv->bid - adv->ue_loss;
        CDEBUG_LOG("after assistq_bid_ratio: adv[%lu] bid[%u] assistq_bid_ratio[%.2f]", adv->unit_id, adv->bid(), assistq_bid_ratio);
        if(g_switches_on(bes_assistq_count)) {
            adv->is_bid_ratio_with_assistq = is_bid_ratio_with_assistq;
            adv->bes_assistq_bid_ratio = adv->bes_assistq_bid_ratio * assistq_bid_ratio;

        }
    }
    return 0;
}

// bes_boost溢价机制+cpm_delta调整机制
int bes_boost_transfer(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {

    CHECK_STAT((q_ctx != NULL && advlist != NULL && params != NULL), 
            -1, "q_ctx or advlist or params is null");

    (void) gid;
    (void) extra_params;
    (void) run_level;

    ThreadData& td = TD(q_ctx);

    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
        advt_data_t* adv = *iter;

        // 只针对boost->explore广告
        if (!g_switches_on(bes_boost_explore_switch_2_fix)) {
            if (!(adv->bes_boost_info.is_bes_boost_adv && 
                    ((adv->bes_boost_info.bes_boost_type & BES_BOOST_EXPLORE) > 0) && 
                    adv->bes_boost_info.bes_boost_exit_status == BES_BOOST_EXIT_STATUS_NONE)) {
                CDEBUG_LOG("adv idea_id[%llu], "
                        "is_bes_boost_adv[%u] bes_boost_type[%u] bes_boost_exit_status[%u], "
                        "bes_boost_transfer no need adjust", 
                        adv->idea_id, adv->bes_boost_info.is_bes_boost_adv, 
                        adv->bes_boost_info.bes_boost_type, adv->bes_boost_info.bes_boost_exit_status);
                continue;
            }
        } else {
            if (!(adv->bes_boost_info.is_bes_boost_adv && 
                        ((adv->bes_boost_info.bes_boost_type & BES_BOOST_EXPLORE) > 0))) {
                CDEBUG_LOG("adv idea_id[%llu], "
                        "is_bes_boost_adv[%u] bes_boost_type[%u] bes_boost_exit_status[%u], "
                        "bes_boost_transfer no need adjust",
                        adv->idea_id, adv->bes_boost_info.is_bes_boost_adv,
                        adv->bes_boost_info.bes_boost_type, adv->bes_boost_info.bes_boost_exit_status);
                continue;
            }
        }
 
        assist_q_value_t &assistq_value = adv->assistq_value[0];
        // 助攻Q的有效性
        if (assistq_value.valid == false || 
                assistq_value.qvalue <= 0 || 
                assistq_value.params.his_val <= 0 || 
                !(assistq_value.strategy_type & BES_BOOST_TRANSFER)) { 
                CDEBUG_LOG("adv idea_id[%llu], invalid assistq for bes_boost_transfer, "
                        "valid[%d] qvalue[%u] his_val[%u] strategy_type[%u]", 
                        adv->idea_id, assistq_value.valid, 
                        assistq_value.qvalue, assistq_value.params.his_val, assistq_value.strategy_type);
                continue; 
        }
        // 溢价
        float diff = 0.0;
        if (assistq_value.qvalue > assistq_value.params.his_val) {
            diff = static_cast<float>(assistq_value.qvalue - assistq_value.params.his_val) 
                / assistq_value.params.his_val;
            CDEBUG_LOG("adv[%llu] qvalue[%u] > his[%u] diff[%.4f]",
                    adv->idea_id, assistq_value.qvalue, assistq_value.params.his_val, diff);
        }
        adv->bes_boost_info.bes_boost_bid_ratio = 1.0 + diff * assistq_value.params.right_slope;
        CDEBUG_LOG("adv[%llu] qvalue[%u] his[%u] diff[%.4f] bid_ratio[%.4f]", 
                adv->idea_id, assistq_value.qvalue, assistq_value.params.his_val, 
                diff, adv->bes_boost_info.bes_boost_bid_ratio);

        float assistq_bid_ratio_max = assistq_value.params.bid_ratio_max;
        float assistq_bid_ratio_min = assistq_value.params.bid_ratio_min;
        adv->bes_boost_info.bes_boost_bid_ratio = 
            max(min(adv->bes_boost_info.bes_boost_bid_ratio, assistq_bid_ratio_max), assistq_bid_ratio_min);
        CDEBUG_LOG("adv[%lu] max[%.4f]+min[%.4f] adjust: bid_ratio[%.4f]",
                adv->idea_id, assistq_bid_ratio_max, assistq_bid_ratio_min, 
                adv->bes_boost_info.bes_boost_bid_ratio);

        if (adv->bes_boost_info.bes_boost_before_bid == 0) {
            adv->bes_boost_info.bes_boost_before_bid = adv->bid;
        }
        CDEBUG_LOG("before bes_boost_info.bes_boost_bid_ratio: adv[%lu] bid[%u]", 
                adv->idea_id, adv->bes_boost_info.bes_boost_before_bid);
        
        
        adv->bid = static_cast<uint32_t>(adv->bid * adv->bes_boost_info.bes_boost_bid_ratio);
        adv->multarget_pricesort_score = adv->pricesort_q * adv->bid - adv->ue_loss;
        adv->bes_boost_info.bes_boost_after_bid = adv->bid;
        CDEBUG_LOG("after bes_boost_info.bes_boost_bid_ratio: adv[%lu] bid[%u] cpm[%.2f]", 
                adv->idea_id, adv->bes_boost_info.bes_boost_after_bid, adv->multarget_pricesort_score);

        // roiq值分桶调整delta_cpm, roiq分桶从小到大
        // 针对越小的roiq，给予更大的扶持delta_cpm
        float k = 1.0;
        const auto &assistq_bucket_vec = assistq_value.params.bucket_item;
        for (int i = 0; i < assistq_bucket_vec.size(); i++) {
            if (adv->roiq < assistq_bucket_vec[i].first) {
                k = (assistq_bucket_vec[i].second > 1.0f) ? assistq_bucket_vec[i].second : 1.0f;
                break;
            }
        }
        CDEBUG_LOG("before k adjust delta_cpm: "
                "adv[%llu] bes_support_cpm_b[%llu], bes_boost_cpm_delta[%llu], k[%.2f]", 
                adv->idea_id, adv->bes_support_cpm_b, adv->bes_boost_info.bes_boost_cpm_delta, k);
        
        adv->bes_support_cpm_b += (uint64_t) ((k-1) * adv->bes_boost_info.bes_boost_cpm_delta);
        CDEBUG_LOG("after k adjust delta_cpm: "
                "adv[%llu] bes_support_cpm_b[%llu], bes_boost_cpm_delta[%llu], k[%.2f]",
                adv->idea_id, adv->bes_support_cpm_b, adv->bes_boost_info.bes_boost_cpm_delta, k);
    
    }
    return 0;
}

char BES_TRADE_TU_BID_RATIO[] = "bes_trade_tu_bid_ratio";
char BES_ADJUST_BID_RATIO_DICT[] = "bes_adjust_bid_ratio_dict";
// 百青藤行业分tu调整bid_ratio
int bes_trade_tu_bid_ratio(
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


    const ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    const uint32_t cmatch = aspreq_data.cmatch[0];
    const char* app_sid = aspreq_data.chargelog[0].app_sid;
    const char* tu = aspreq_data.chargelog[0].tu;
    CDEBUG_LOG("bes_trade_tu_bid_ratio, cmatch[%d] app_sid[%s] tu[%s]", cmatch, app_sid, tu);

    static const uint32_t ALL_KEY_AD = 0;
    //static const std::string ALL_KEY_CL = "*"; 
    static const uint32_t FTYPE_FOR_ALL = 65535;

    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
        advt_data_t* adv = *iter;

        if (g_switches_on(enable_adjust_adv_bid_ratio)) {
            if (adv == NULL) {
                CWARNING_LOG("adv pointer is null");
                continue;
            }

            uint32_t userid = adv->user_id;
            uint32_t ad_lib_src = adv->ad_lib_src;
            float adjust_bid_ratio = 1.0f;

            std::tuple<uint32_t, uint64_t, const char*, uint32_t> keys[] = 
            {
                {cmatch, userid, tu, ad_lib_src},
                {cmatch, userid, app_sid, ad_lib_src},
                {cmatch, userid, tu, FTYPE_FOR_ALL},
                {cmatch, userid, app_sid, FTYPE_FOR_ALL},
                {cmatch, userid, "*", ad_lib_src},
                {cmatch, ALL_KEY_AD, tu, ad_lib_src},
                {cmatch, ALL_KEY_AD, app_sid, ad_lib_src},
                {cmatch, userid, "*", FTYPE_FOR_ALL},
                {cmatch, ALL_KEY_AD, tu, FTYPE_FOR_ALL},
                {cmatch, ALL_KEY_AD, app_sid, FTYPE_FOR_ALL},
                {cmatch, ALL_KEY_AD, "*", ad_lib_src},
            };

            if (BesAdjustBidRatioDict::seek_any(keys, [&](const auto* item) {
                    adjust_bid_ratio = item->adjust_bid_ratio();
                    return true;
                })
            ) {
                CDEBUG_LOG("cmatch[%u] appsid[%s] tu[%s] userid[%lu] hit BES_ADJUST_BID_RATIO_DICT, "
                        "adjust_bid_ratio[%.2f]", cmatch, app_sid, tu, userid, adjust_bid_ratio);
            } else {
                CDEBUG_LOG("cmatch[%u] appsid[%s] tu[%s] userid[%lu] not hit BES_ADJUST_BID_RATIO_DICT", 
                        cmatch, app_sid, tu, userid);
            }

            CDEBUG_LOG("adv[%llu] before adjust bid[%u]", adv->idea_id, adv->bid());
            adv->bid *= adjust_bid_ratio;
            
            if (g_switches_on(enable_adjust_adv_bid_ratio)) {
                bes_multarget_pricesort_score(adv);
            }
            
            CDEBUG_LOG("adv[%llu] after adjust bid[%u]", adv->idea_id, adv->bid());
        }

        if (g_switches_on(buy_sell_device_classify)) {
            if (adv->user_tag > USER_TAG_THR 
                    && td.buy_sell_device_meta != nullptr) {

                
                CDEBUG_LOG("adv[%u] bid[%u]", adv->user_id, adv->bid());
                auto buy_sell_device_buy_meta = td.buy_sell_device_meta->buy_meta();
                if (adv->bid > buy_sell_device_buy_meta.thr() && buy_sell_device_buy_meta.ratio() > 1e-6) {

                    if (g_switches_on(whole_log_v4_remove_static_cast)) {
                        double new_bid = adv->bid * buy_sell_device_buy_meta.ratio();
                        if (new_bid > buy_sell_device_buy_meta.limit()) {
                            adv->bid = buy_sell_device_buy_meta.limit();
                        }
                    } else if (g_switches_on(bes_mvp_trade_fix)) {
                    // 无打点需要时，尽量避免同一代码块对bid的多次赋值
                        adv->bid = min(static_cast<uint32_t>(adv->bid * buy_sell_device_buy_meta.ratio()), 
                                buy_sell_device_buy_meta.limit());
                    } else {
                        adv->bid *= buy_sell_device_buy_meta.ratio();
                        adv->bid = min(adv->bid, buy_sell_device_buy_meta.limit());
                    }
                }

                CDEBUG_LOG("adv[%u] bid[%u]", adv->user_id, adv->bid());
            }
        }

        // 支持维度 cmatch+app_sid+tu+unitid/userid, 查询 bid_adjust_coe
        const feed::feedas::new_dict::z::BesTradeTuBidRatio::V* result_ptr = NULL;
        bool hint_flag = false;
        if ((result_ptr = BesTradeTuBidRatio::seek(cmatch, app_sid, tu, adv->unit_id)) != NULL) {
            hint_flag = true;
        } else if ((result_ptr = BesTradeTuBidRatio::seek(cmatch, app_sid, "0", adv->unit_id)) != NULL) {
            hint_flag = true;
        } else if ((result_ptr = BesTradeTuBidRatio::seek(cmatch, "0", "0", adv->unit_id)) != NULL) {
            hint_flag = true;
        } else if ((result_ptr = BesTradeTuBidRatio::seek(cmatch, app_sid, tu, adv->user_id)) != NULL) {
            hint_flag = true;
        } else if ((result_ptr = BesTradeTuBidRatio::seek(cmatch, app_sid, "0", adv->user_id)) != NULL) {
            hint_flag = true;
        } else if ((result_ptr = BesTradeTuBidRatio::seek(cmatch, "0", "0", adv->user_id)) != NULL) {
            hint_flag = true;
        } 
        if (!hint_flag || !result_ptr) {
            continue;
        }
        const float bid_adjust_coe = result_ptr->bid_adjust_coe();
        adv->bid = static_cast<uint32_t>(adv->bid * bid_adjust_coe);
        // 更新bid后需要更新 pricesort_score 和 multarget_pricesort_score
        CDEBUG_LOG("adv[%lu], unit[%lu], bid_adjust_coe[%.2f], ori_bid[%u], bid[%u]", 
            adv->idea_id, adv->unit_id, bid_adjust_coe, adv->ori_bid, adv->bid());
        adv->pricesort_score = adv->pricesort_q * adv->bid;
        adv->multarget_pricesort_score = adv->pricesort_q * adv->bid - adv->ue_loss;
    }
    return 0;
}

// FEEDPAYQ 根据预估档位调bid，只支持暗投
int feedpayq_bid_ratio(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((advlist != NULL && params != NULL), -1, "advlist or params is null")
    
    const uint32_t feedpayq_usage_type = PD()->global_params_conf->feedpayq_usage_type();
    if (!(g_switches_on(enable_feedpayq) && feedpayq_usage_type != 0)) {
        return 0;
    }

    float feedpayq_bid_ratio_max = max(params->feedpayq_bid_ratio_max(), 1.0f);
    float feedpayq_bid_ratio_min = min(max(params->feedpayq_bid_ratio_min(), 0.0f), 1.0f);
    float feedpayq_right_slope = params->feedpayq_right_slope();
    float feedpayq_left_slope = params->feedpayq_left_slope();

    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
        advt_data_t* adv = *iter;
        if ((g_switches_on(pay_roi_optimize_antou) || g_switches_on(pay_roi_optimize_mingtou))
                && adv->feedpayq_roi_bid_flag == 1) {
            if (g_switches_on(pay_roi_optimize_feedpayq_fix)) {
                continue;
            } else {
                return 0;
            }
        }
        
        if (!(adv->model_bitmap & FEEDPAYQ_MODEL) || adv->feedpayq <= 0 
                || (adv->ocpc_deep_bid_weight < 1.0 && adv->feedpayq_roi_optimize_mingtou_flag == 0)) {
            continue;
        }

        if (feedpayq_usage_type == FEEDPAYQ_USAGE_TYPE_HIS) {
            // 根据当前广告Q值与历史平均Q值的比例，对bid进行上下浮动
            if (adv->feedpayq_his <= 0) continue;
            float diff = static_cast<float>(adv->feedpayq) / adv->feedpayq_his;
            adv->feedpayq_bid_ratio = 1.0f + (diff - 1.0f) * (diff > 1.0f ? feedpayq_right_slope : feedpayq_left_slope);
        } else if (feedpayq_usage_type == FEEDPAYQ_USAGE_TYPE_BID) {
            // 根据目标付费比例调节bid
            if (adv->feedpayq_bid <= 0 || adv->deep_ocpc_bid <= 0) continue;
            adv->feedpayq_bid_ratio = static_cast<float>(adv->feedpayq) / adv->feedpayq_bid / adv->deep_ocpc_bid * 1000;
        } else {
            continue;
        }

        adv->feedpayq_bid_ratio = max(min(adv->feedpayq_bid_ratio, feedpayq_bid_ratio_max), feedpayq_bid_ratio_min);
        adv->bid = static_cast<uint32_t>(adv->bid * adv->feedpayq_bid_ratio);
        adv->pricesort_score = adv->pricesort_q * adv->bid;
        adv->multarget_pricesort_score = adv->pricesort_q * adv->bid - adv->ue_loss;

        CDEBUG_LOG("feedpayq_bid_ratio adv[%lu] bid[%u] feedpayq_bid_ratio[%f]",
                         adv->idea_id, adv->bid(), adv->feedpayq_bid_ratio);
        CDEBUG_LOG("adv[%lu] bid[%u] pricesort_score[%lu] feedpayq_bid_ratio[%f] multarget_pricesort_score[%f]",
                   adv->idea_id, adv->bid(), adv->pricesort_score,
                   adv->feedpayq_bid_ratio, adv->multarget_pricesort_score);
    }
    return 0;
}

int bes_feedpayq_bucket_bid_ratio(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((advlist != NULL && params != NULL), -1, "advlist or params is null")

    const uint32_t feedpayq_usage_type = PD()->global_params_conf->feedpayq_usage_type();
    if (!(g_switches_on(enable_feedpayq) && g_switches_on(enable_bes_feedpayq_bucket) && feedpayq_usage_type != 0)) {
        return 0;
    }

    float feedpayq_bid_ratio_max = max(params->feedpayq_bid_ratio_max(), 1.0f);
    float feedpayq_bid_ratio_min = min(max(params->feedpayq_bid_ratio_min(), 0.0f), 1.0f);
    float feedpayq_right_slope = params->feedpayq_right_slope();
    float feedpayq_left_slope = params->feedpayq_left_slope();

    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
        advt_data_t* adv = *iter;
        if (!(adv->model_bitmap & FEEDPAYQ_MODEL) || adv->feedpayq <= 0 || adv->ocpc_deep_bid_weight < 1.0 || adv->bes_feedpayq_all_avg <= 0) {
            continue;
        }

        float diff = static_cast<float>(adv->feedpayq) / adv->bes_feedpayq_all_avg;
        adv->feedpayq_bid_ratio = 1.0f + (diff - 1.0f) * (diff > 1.0f ? feedpayq_right_slope : feedpayq_left_slope);

        float k = 1.0;
        const auto &bes_feedpayq_bucket_vec = adv->bes_feedpayq_bucket_vec;
        for (int i = bes_feedpayq_bucket_vec.size() - 1; i >= 0; --i) {
            if (bes_feedpayq_bucket_vec[i].first <= adv->feedpayq) {
                k = bes_feedpayq_bucket_vec[i].second;
                break;
            }
        }
        adv->bes_feedpayq_k_val = k;
        adv->feedpayq_bid_ratio *= k;
        adv->feedpayq_bid_ratio = max(min(adv->feedpayq_bid_ratio, feedpayq_bid_ratio_max), feedpayq_bid_ratio_min);
        adv->bid = static_cast<uint32_t>(adv->bid * adv->feedpayq_bid_ratio);
        adv->pricesort_score = adv->pricesort_q * adv->bid;
        adv->multarget_pricesort_score = adv->pricesort_q * adv->bid - adv->ue_loss;

        CDEBUG_LOG("bes_feedpayq_bucket_bid_ratio: adv[%lu] bid[%u] feedpayq_bid_ratio[%f] bes_feedpayq_k_val[%.2f]",
                         adv->idea_id, adv->bid(), adv->feedpayq_bid_ratio, adv->bes_feedpayq_k_val);
        CDEBUG_LOG("adv[%lu] bid[%u] pricesort_score[%lu] feedpayq_bid_ratio[%f] multarget_pricesort_score[%f]",
                   adv->idea_id, adv->bid(), adv->pricesort_score,
                   adv->feedpayq_bid_ratio, adv->multarget_pricesort_score);
    }
    return 0;
}

// 视频广告调整系数乘改加，折算cpm系数，分三档扶持，重新计算pricesort_score
int video_ratio_mul_to_plus(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist, 
        void* extra_params, int run_level) {

    CHECK_STAT((advlist != NULL && params != NULL),
            -1, "advlist or params is null");
    uint32_t src_id = 0;

    ThreadData& td = TD(q_ctx);

    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
        
        advt_data_t* adv = *iter;

        //视频广告调整，不处理cpm广告
        if (g_switches_on(enable_video_support)
                && adv->bid_type != CPM_BID_TYPE
                && td.video_mt_id_set.find(adv->mt_id) != td.video_mt_id_set.end()) {

            // 0. 如果prepare阶段打开了扶持的开关，则需要先反除ctrq上叠乘的系数
            if (!g_switches_on(skip_prepare_video_support_coe)) {
                if (adv->union_video_adjust_ratio < 1e-6) {
                    CFATAL_LOG("union_video_adjust_ratio is zero in smart_bid!");
                    continue;
                } else {
                    adv->ctrq /= adv->union_video_adjust_ratio;
                }
            }

            // 临时变量，存储视频广告联合调整系数
            float union_video_adjust_ratio = 1.0;
            float union_video_adjust_ratio_notrade = adv->union_eplayq_ratio *
                    adv->union_video_quality_score_ratio;

            // 1. 计算ctrq系数并相乘，可配置是否加上分行业系数
            // 视频生态系数乘改加，折算系数
            if (params->ctrq_use_aid_trade_ratio()) {
                union_video_adjust_ratio = union_video_adjust_ratio_notrade * 
                        adv->union_aid_trade_ratio;
            } else {
                union_video_adjust_ratio = union_video_adjust_ratio_notrade;
            }
            if (params->ctrq_use_video_adjust_ratio_thr()) {
                adv->union_video_adjust_ratio = set_video_adjust_ratio(params, union_video_adjust_ratio);
            } else {
                adv->union_video_adjust_ratio = union_video_adjust_ratio;
            }

            // 2. 计算透传值video_support_coe, 非545流量透传值保持跟union_video_adjust_ratio相同
            // 视频生态系数乘改加，折算系数
            if (params->coe_use_aid_trade_ratio()) {
                union_video_adjust_ratio = union_video_adjust_ratio_notrade *
                        adv->union_aid_trade_ratio;
            } else {
                union_video_adjust_ratio = union_video_adjust_ratio_notrade;
            }
            if (params->coe_ratio_independent()) {
                if (params->coe_use_video_adjust_ratio_thr()) {
                    adv->video_support_coe = set_video_adjust_ratio(params, union_video_adjust_ratio);
                } else {
                    adv->video_support_coe = union_video_adjust_ratio;
                }
            } else {
                adv->video_support_coe = adv->union_video_adjust_ratio;
            }

            // 3. 根据乘改加的系数调整ctrq
            CDEBUG_LOG("adv[%lu] ctrq[%u] ue_loss[%lf] "\
                    "pricesort_q[%lu] pricesort_score[%lu] multarget_pricesort_score[%lf] "\
                    "before union_adjust in smart_bid", 
                    adv->idea_id, adv->ctrq, adv->ue_loss,
                    adv->pricesort_q, adv->pricesort_score, adv->multarget_pricesort_score);

            // 重新计算ctrq
            adv->ctrq = (uint32_t)(adv->ctrq * adv->union_video_adjust_ratio);
            adv->ctrq = std::min(adv->ctrq, Q_FACTOR);
            
            // 重新计算pricesort_q和pricesort_score
            adv->pricesort_q = convert_q(adv->ctrq, adv->q_t_value);
            adv->pricesort_score = adv->pricesort_q * adv->bid;
            adv->multarget_pricesort_score = adv->pricesort_q * adv->bid - adv->ue_loss;

            CDEBUG_LOG("adv[%lu] union_video_adjust_ratio[%f] ctrq[%u] ue_loss[%lf] "\
                    "pricesort_q[%lu] pricesort_score[%lu] multarget_pricesort_score[%lf] "\
                    "after union_adjust in smart_bid", 
                    adv->idea_id, adv->union_video_adjust_ratio, adv->ctrq, adv->ue_loss,
                    adv->pricesort_q, adv->pricesort_score, adv->multarget_pricesort_score);
            CDEBUG_LOG("adv[%lu] set video_support_coe[%f] in smart_bid", adv->idea_id, adv->video_support_coe);
        }
    }

    return 0;
}

int feed_bid_ratio_by_assistq(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((q_ctx != NULL && PD() != NULL), -1, "q_ctx or PD is null");
    CHECK_STAT((advlist != NULL && params != NULL),
            -1, "advlist or params is null");
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    CHECK_STAT(aspreq_data.src_num >= 1, -1, "src_num is invalid");
    uint32_t assistq_num = PD()->global_params_conf->assistq_num();
    
    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
        advt_data_t* adv = *iter;
        CHECK_STAT((adv != NULL), -1, "adv is null");
        float assistq_bid_ratio = 1.0;
        uint32_t roiq_threshold = 0;
        float assistq_bid_ratio_max = 1.0;
        float assistq_bid_ratio_min = 1.0;

        if (g_switches_on(enable_split_assistq_request_and_apply)) {
            if (adv->need_apply_assistq_strategy == false) {
                CDEBUG_LOG("adv[%lu] not need apply assistq_strategy", adv->unit_id);
                continue;
            }
        }

        for (uint32_t assistq_type = 0; assistq_type < ASSISTQ_VALUE_SIZE && 
                assistq_type < assistq_num; ++assistq_type) {
            assist_q_value_t &assistq_value = adv->assistq_value[assistq_type];
            
            if (assistq_value.valid == false || assistq_value.qvalue <= 0 || !(assistq_value.strategy_type & FEED_BID_RATIO_BY_ASSISTQ)) {
                CDEBUG_LOG("adv[%lu] invalid assistq_type[%u]", adv->unit_id, assistq_type);
                continue;
            }

            roiq_threshold = assistq_value.params.bid_ratio_roiq_threshold;
            assistq_bid_ratio_max = assistq_value.params.bid_ratio_max;
            assistq_bid_ratio_min = assistq_value.params.bid_ratio_min;

            if (roiq_threshold <= 0 || adv->roiq >= roiq_threshold || 
                   assistq_value.params.his_val <= 0 || assistq_value.qvalue <= assistq_value.params.his_val) {
                CDEBUG_LOG("adv[%lu] qvalue is not arrive threshold", adv->unit_id);
                continue;
            }

            float diff = static_cast<float>(assistq_value.qvalue - assistq_value.params.his_val) / assistq_value.params.his_val;
            float assistq_bid_ratio_tmp = diff * (diff > 0.0f ? assistq_value.params.right_slope : assistq_value.params.left_slope) + 1.0f;
            assistq_bid_ratio *= assistq_bid_ratio_tmp;
        }

        assistq_bid_ratio = max(min(assistq_bid_ratio, assistq_bid_ratio_max), assistq_bid_ratio_min);

        for (uint32_t assistq_type = 0; assistq_type < ASSISTQ_VALUE_SIZE && 
                assistq_type < assistq_num; ++assistq_type) {
            assist_q_value_t &assistq_value = adv->assistq_value[assistq_type];

            if (assistq_value.valid == false || assistq_value.qvalue <= 0 || !(assistq_value.strategy_type & FEED_BID_RATIO_BY_ASSISTQ)) {
                continue;
            }
            roiq_threshold = assistq_value.params.bid_ratio_roiq_threshold;

            if (roiq_threshold <= 0 || adv->roiq >= roiq_threshold ||
                    assistq_value.params.his_val <= 0 || assistq_value.qvalue <= assistq_value.params.his_val) {
                continue;
            }
            assistq_value.params.bid_ratio = assistq_bid_ratio;
        }

        adv->bid = static_cast<uint32_t>(adv->bid * assistq_bid_ratio);
        adv->pricesort_score = adv->pricesort_q * adv->bid;
        adv->multarget_pricesort_score = adv->pricesort_q * adv->bid - adv->ue_loss;
        CDEBUG_LOG("after assistq_bid_ratio: adv[%lu] bid[%u] assistq_bid_ratio[%.2f]", adv->unit_id, adv->bid(), assistq_bid_ratio);
    }
    return 0;
}

//针对不同用户类型，调整出价
int adjust_bid_by_user_type(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((q_ctx != NULL && PD() != NULL), -1, "q_ctx or PD is null");
    CHECK_STAT((advlist != NULL && params != NULL), -1, "advlist or params is null");
 
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    std::unordered_set<uint32_t> user_type_set;
    float bid_ratio_by_user_type = 1.0;
     
    // 极速版任务系统付费用户
    UmsProcessQueryCtx* ums_ctx =
        dynamic_cast<UmsProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, UmsProcessModule));
    if (ums_ctx == NULL) {
        CWARNING_LOG( "UmsProcessQueryCtx is null");
    } else {
        const ums_attr_t& ums_attr = ums_ctx->get_ums_attr_t();
        if (ums_attr.lite_taskuser_is_new == LITE_PAY_USER) {
            user_type_set.emplace(LITE_TASKUSER_NEWUSER);
        }
    }
 
    // 付费调起用户
    if (strncmp(aspreq_data.is_external_invoke, EXTERNAL_INVOKE_USER, strlen(EXTERNAL_INVOKE_USER)) == 0) {
        user_type_set.emplace(USER_GROWTH_DRAW);
    }
 
    // 不为付费用户时，不需要遍历广告队列
    if (user_type_set.empty()) {
	return 0;
    }

    // user_type_set 填充的 user_type 为从1开始的枚举变量，-1后作为user_idx进行查询
    uint32_t user_idx = 0;
    for (std::unordered_set<uint32_t>::iterator it = user_type_set.begin(); it != user_type_set.end(); it++) {
        user_idx = *it - 1;
        if (user_idx < params->user_type_bid_ratio_size()) {
            bid_ratio_by_user_type *= params->user_type_bid_ratio(user_idx);
            CDEBUG_LOG("user_type[%u] bid_ratio[%.2f]", *it, params->user_type_bid_ratio(user_idx));
        } else {
            CWARNING_LOG("user_type_bid_ratio has no index[%u] parameter!", user_idx);
        }
    }
 
    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
        advt_data_t* adv = *iter;
        CHECK_STAT((adv != NULL), -1, "adv is null");
 
        CDEBUG_LOG("before user type, adv[%lu] bid[%u] pricesort_score[%lu] multarget_pricesort_score[%f]",
                adv->idea_id, adv->bid(), adv->pricesort_score, adv->multarget_pricesort_score);
 
        adv->bid = static_cast<uint32_t>(adv->bid * bid_ratio_by_user_type);
        adv->pricesort_score = adv->pricesort_q * adv->bid;
        adv->multarget_pricesort_score = adv->pricesort_q * adv->bid - adv->ue_loss;
    	// 针对付费用户做消费控制，涉及模块多，开发周期长，因此复用mt_product_type字段逻辑，用于细分流量
    	// 目前这个字段在545没有使用，其他流量上的付费用户无法复用该字段
        adv->mt_product_type = PAY_USER; //付费用户
 
        CDEBUG_LOG("after user type, adv[%lu] bid[%u] pricesort_score[%lu] multarget_pricesort_score[%f]",
                adv->idea_id, adv->bid(), adv->pricesort_score, adv->multarget_pricesort_score);
    }
 
    std::string monitor_name = "candidate_indicators";
    // monitor
    ubmonitor::monitor_record_general_value(q_ctx, bid_ratio_by_user_type, "bid_ratio_user_type",
            monitor_name.c_str());
 
    return 0;
}


// All bid adjustment operations please before this!!!
// All bid adjustment operations please before this!!!
// All bid adjustment operations please before this!!!
int limit_bid(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    CHECK_STAT((params != NULL), -1, "params is null");
    if (advlist->empty()) {
        CDEBUG_LOG("advlist is empty");
        return 0;
    }
    if (g_switches_on(check_limit_bid)) {
        for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
            advt_data_t* adv = *iter;
            CHECK_STAT((adv != NULL && PD() != NULL), -1, "adv or PD is null");
            if (adv->bid_type != OCPC_BID_TYPE || adv->ocpc_level != OCPC_SECOND_LEVEL) {
                continue;
            }
            float limit_bid_ratio = PD()->global_params_conf->limit_bid_ratio();
            if (adv->trans_type == TRANS_TYPE_DEEPLINK) {
                limit_bid_ratio = PD()->global_params_conf->wake_up_ads_limit_bid_obid_ratio();
                CDEBUG_LOG("adv[%lu] change limit_bid_ratio[%f]",
                        adv->unit_id, limit_bid_ratio);
            }
            uint32_t limit_bid = (uint32_t)(limit_bid_ratio * adv->ocpc_bid);
            if (limit_bid <= 0 || adv->bid <= 0) {
                CDEBUG_LOG("adv[%lu] ideaid[%lu] bid[%u] less than 0",
                        adv->unit_id, adv->idea_id, adv->bid());
                continue;
            }
            if (adv->bid > limit_bid) {
                adv->reach_adjust_coe *= (float(limit_bid) / float(adv->bid));
                adv->bid = limit_bid;
                CDEBUG_LOG("adv[%lu] hit limit_bid bid[%lu] ocpc_bid[%u] "\
                        "limit_bid[%u] reach_adjust_coe[%f]",
                        adv->unit_id, adv->bid(), adv->ocpc_bid, limit_bid, adv->reach_adjust_coe); 
            }

            if (g_switches_on(check_remain_budget)) {
                uint64_t plan_budget = (adv->plan_feed_budget == DFT_BUDGET_VALUE) ? 0 : adv->plan_feed_budget;
                uint64_t user_budget = (adv->user_feed_budget == DFT_BUDGET_VALUE) ? 0 : adv->user_feed_budget;
                uint64_t remain_budget = 0;
                if (plan_budget == 0 && user_budget == 0) {
                    continue;
                } else if (plan_budget == 0 || user_budget == 0) {
                    remain_budget = max(plan_budget - adv->plan_total_consume, user_budget - adv->user_total_consume);
                } else {
                    remain_budget = min(plan_budget - adv->plan_total_consume, user_budget - adv->user_total_consume);
                }
                if (remain_budget <= 0) {
                    continue;
                }
                if (adv->bid > (uint32_t)remain_budget) {
                    adv->reach_adjust_coe *= (float(remain_budget) / float(adv->bid));
                    adv->bid = (uint32_t)remain_budget;
                    CDEBUG_LOG("adv[%lu] budget is not enough, remain_budget[%lu] "\
                            "bid[%u] reach_adjust_coe[%f]",
                            adv->unit_id, remain_budget, adv->bid(), adv->reach_adjust_coe);
                }
            }

            adv->pricesort_score = adv->pricesort_q * adv->bid;
            adv->multarget_pricesort_score = adv->pricesort_q * adv->bid - adv->ue_loss;
            CDEBUG_LOG("adv[%lu] pricesort_score[%lu] multarget_pricesort_score[%0.1f]",
                    adv->unit_id, adv->pricesort_score, adv->multarget_pricesort_score);

        }
    }
    return 0;
}


char BES_BID_TRUNC_BY_USERID_CMATCH[] = "bes_bid_trunc_by_userid_cmatch";
// truncate bid, by upper and lower bound
int bes_trunc_bid_by_bound(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level){
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    CHECK_STAT((advlist != NULL && params != NULL),
            -1, "advlist or params is null");
    if (advlist->empty()) {
        CDEBUG_LOG("advlist is empty");
        return 0;
    }
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    CHECK_STAT(aspreq_data.src_num >= 1, -1, "src_num is invalid");
    uint32_t cmatch = aspreq_data.cmatch[0];

    if (g_switches_on(enable_bes_bid_trunc)) {
        const feed::feedas::new_dict::z::BesBidTruncByUseridCmatch::V* 
            bes_bid_trunc_by_userid_cmatch_dict_ptr = NULL;
        uint32_t max_bid = std::numeric_limits<uint32_t>::max();
        uint32_t min_bid = 0;
        for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
            advt_data_t* adv = *iter;
            CHECK_STAT((adv != NULL && PD() != NULL), -1, "adv or PD is null");
            
            max_bid = std::numeric_limits<uint32_t>::max();
            min_bid = 0;
            bes_bid_trunc_by_userid_cmatch_dict_ptr = NULL;
            adv->bid_before_trunc = adv->bid;
            if ((bes_bid_trunc_by_userid_cmatch_dict_ptr = BesBidTruncByUseridCmatch::seek(adv->user_id, 
                cmatch)) != NULL) {
                    max_bid = bes_bid_trunc_by_userid_cmatch_dict_ptr->max_bid();
                    min_bid = bes_bid_trunc_by_userid_cmatch_dict_ptr->min_bid();
                    if (min_bid > max_bid)
                        continue;
                    // bid上限截断
                    if (max_bid > 0 && adv->bid > max_bid) {
                        CDEBUG_LOG("user_id[%lu] unit_id[%lu] cmatch[%u] ori bid/pricesort_score/multarget_pricesort_score[%u]/[%lu]/[%0.1f]", 
                            adv->user_id, adv->unit_id, cmatch, adv->bid(), adv->pricesort_score, adv->multarget_pricesort_score);
                        adv->bid = max_bid;
                        adv->pricesort_score = adv->pricesort_q * adv->bid;
                        adv->multarget_pricesort_score = adv->pricesort_q * adv->bid - adv->ue_loss;
                        CDEBUG_LOG("user_id[%lu] unit_id[%lu] cmatch[%u] new bid/pricesort_score/multarget_pricesort_score[%u]/[%lu]/[%0.1f]", 
                            adv->user_id, adv->unit_id, cmatch, adv->bid(), adv->pricesort_score, adv->multarget_pricesort_score);
                        CDEBUG_LOG("user_id[%lu] unit_id[%lu] cmatch[%u] truncate bid to[%u]", adv->user_id, adv->unit_id, cmatch, adv->bid());
                    } else {
                        CDEBUG_LOG("user_id[%lu] unit_id[%lu] cmatch[%u] hold bid as still", adv->user_id, adv->unit_id, cmatch);
                    }
                    // bid下限截断
                    if (g_switches_on(enable_bes_bid_trunc_min) && min_bid > 0 && adv->bid < min_bid) {
                        adv->bid = min_bid;
                        adv->pricesort_score = adv->pricesort_q * adv->bid;
                        adv->multarget_pricesort_score = adv->pricesort_q * adv->bid - adv->ue_loss;
                        CDEBUG_LOG("user_id[%lu] unit_id[%lu] cmatch[%u] new bid/pricesort_score/multarget_pricesort_score[%u]/[%lu]/[%0.1f]", 
                            adv->user_id, adv->unit_id, cmatch, adv->bid(), adv->pricesort_score, adv->multarget_pricesort_score);
                        CDEBUG_LOG("min_bid trunc user_id[%lu] unit_id[%lu] cmatch[%u] truncate bid to[%u]", adv->user_id, adv->unit_id, cmatch, adv->bid());
                    }
            } else {
                CDEBUG_LOG("user_id[%lu] unit_id[%lu] cmatch[%u] not find in dict", adv->user_id, adv->unit_id, cmatch);
            }
        }
    }
    return 0;
}

char ESHOW_FREQ_BID_USERID_WHITELIST[] = "eshow_freq_bid_userid_whitelist";
int bes_bid_exit(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level){
    CHECK_STAT((q_ctx != NULL && advlist != NULL && params != NULL), 
            -1, "q_ctx or advlist or params is null");

    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    CHECK_STAT(aspreq_data.src_num >= 1, -1, "src_num is invalid");
    
    uint32_t cmatch = aspreq_data.cmatch[0];

    if ((g_switches_on(bid_exit_skip_buy_sell)) && (td.cvt_crowd > CROWD_TAG_THR)) {
        CDEBUG_LOG("bid exit skip buy_sell[%u] logic", td.cvt_crowd());
        return 0;
    }
    
    for (iterator it = advlist->begin(); it != advlist->end(); ++it) {
        advt_data_t* adv = *it;
        CHECK_STAT(adv, -1, "adv is null");

        if (g_switches_on(enable_bid_exit_whitelist) && (EshowFreqBidUseridWhitelist::seek(adv->user_id) != NULL)) {
            adv->is_eshow_freq_control = adv->is_eshow_freq_control | ESHOW_FREQ_CONTROL_EXIT_BIT(ADCPM_WHITELIST_BIT);
            CDEBUG_LOG("adv[%llu] bid[%u] is in EshowFreqBidUseridWhitelist, continue, and is_eshow_freq_control[%u]", 
                            adv->user_id, adv->bid(), adv->is_eshow_freq_control);
            continue;
        }

        if (adv->bid_type == OCPC_BID_TYPE && adv->ocpc_level == OCPC_SECOND_LEVEL) {
            // eshow freq control bid_exit_strategy
            if (adv->is_bid_traced && (td.eshow_freq_cnt >= td.bid_eshow_thr)) {
                if (adv->bid >= adv->bid_trace) {
                    CDEBUG_LOG("adv[%llu] bid[%u] is higher than bid_trace[%u]", adv->idea_id, 
                            adv->bid(), adv->bid_trace);
                    adv->bid = adv->bid_trace;
                    adv->is_eshow_freq_control = adv->is_eshow_freq_control | ESHOW_FREQ_CONTROL_EXIT_BIT(BID_EXIT_BIT);
                    CDEBUG_LOG("adv[%llu] bid is [%u] is_eshow_freq_control[%u]", adv->idea_id, 
                            adv->bid(), adv->is_eshow_freq_control);
                } else {
                    adv->is_eshow_freq_control = adv->is_eshow_freq_control | ESHOW_FREQ_CONTROL_EXIT_BIT(WHITELIST_EXIT_BIT);
                    CDEBUG_LOG("adv[%llu] bid[%u] is lower than bid_trace[%u] is_eshow_freq_control[%u]",
                            adv->idea_id, adv->bid(), adv->bid_trace, adv->is_eshow_freq_control);
                }
            CDEBUG_LOG("adv[%llu] bid[%u] trace back to origin bid_trace[%u] is_eshow_freq_control[%u]", 
                adv->user_id, adv->bid(), adv->bid_trace, adv->is_eshow_freq_control);
            }
            
            if (g_switches_on(bes_get_cost_retreat_info) && adv->cost_retreat_tag) {
                if (adv->bid >= adv->bid_trace) {
                    CDEBUG_LOG("adv[%llu] bid[%u] is higher than bid_trace[%u]", adv->idea_id,
                            adv->bid(), adv->bid_trace);
                    adv->bid = adv->bid_trace;
                    CDEBUG_LOG("adv[%llu] bid is [%u] with cost_retreat_tag[%u]", adv->idea_id,
                            adv->bid(), adv->cost_retreat_tag);
                }
            }

            // must recalc multarget_pricesort_score after adjust bid
            bes_multarget_pricesort_score(adv);
            CDEBUG_LOG("adv[%u] exit final bid[%u] pricesort_score[%lu] multarget_pricesort_score[%.2f].",
                adv->idea_id, adv->bid(), adv->pricesort_score, adv->multarget_pricesort_score);
        }
    }
    return 0;
}

char IAA_CROWD_ADJUST_DICT[] = "iaa_crowd_adjust_dict";
int bes_iaa_freq_crowd_adjust(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level){
    CHECK_STAT((q_ctx != NULL && advlist != NULL && params != NULL), 
            -1, "q_ctx or advlist or params is null");

    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    uint32_t cmatch = aspreq_data.cmatch[0];
    const char* app_sid = td.aspreq_data.chargelog[0].app_sid;
    const char* tu = aspreq_data.chargelog[0].tu;
    float bes_iaa_freq_crowd_max_bid_ratio = PD()->global_params_conf->bes_iaa_freq_crowd_max_bid_ratio();
    float bes_iaa_freq_crowd_max_adcpm_ratio = PD()->global_params_conf->bes_iaa_freq_crowd_max_adcpm_ratio();
    float bes_iaa_freq_crowd_min_bid_ratio = PD()->global_params_conf->bes_iaa_freq_crowd_min_bid_ratio();
    float bes_iaa_freq_crowd_min_adcpm_ratio = PD()->global_params_conf->bes_iaa_freq_crowd_min_adcpm_ratio();

    CDEBUG_LOG("cmatch[%u], app_sid[%s], tu[%s], iaa_shuaci_pv[%u]", 
        cmatch, app_sid, tu, td.iaa_shuaci_pv);
    
    
    for (iterator it = advlist->begin(); it != advlist->end(); ++it) {
        advt_data_t* adv = *it;
        CHECK_STAT(adv, -1, "adv is null");
        uint64_t iaa_pv_thr = 0;
        float bid_adjust_ratio = 1.0;
        float adcpm_adjust_ratio = 1.0;

        std::tuple<uint32_t, const char*, uint64_t> keys[] = {
            {cmatch, app_sid, adv->user_id},
            {cmatch, app_sid, adv->entity_id_new},
            {cmatch, tu, adv->user_id},
            {cmatch, tu, adv->entity_id_new},
            {cmatch, "*", adv->user_id},
            {cmatch, "*", adv->entity_id_new},
        };

        if (IaaCrowdAdjustDict::seek_any(keys, [&](const auto* item) {
            for (int i = 0; i< item->iaa_crowd_adjust_info_size(); ++i){
                iaa_pv_thr = item->iaa_crowd_adjust_info(i).iaa_pv_thr();
                if (td.iaa_shuaci_pv <= iaa_pv_thr) {
                    bid_adjust_ratio = item->iaa_crowd_adjust_info(i).bid_adjust_ratio();
                    adcpm_adjust_ratio = item->iaa_crowd_adjust_info(i).adcpm_adjust_ratio();
                    break;
                }
            }
                return true;
            })
        ) {
            bid_adjust_ratio = max(min(bid_adjust_ratio, bes_iaa_freq_crowd_max_bid_ratio), bes_iaa_freq_crowd_min_bid_ratio);
            adcpm_adjust_ratio = max(min(adcpm_adjust_ratio, bes_iaa_freq_crowd_max_adcpm_ratio), bes_iaa_freq_crowd_min_adcpm_ratio);
            CDEBUG_LOG("adv[%u] bid[%u] adcpm_ratio[%.2f], get in IaaCrowdAdjustDict, iaa_pv_thr[%u], "\
                    "bid_adjust_ratio[%.2f], adcpm_adjust_ratio[%.2f]", 
                    adv->user_id, adv->bid(), adv->ad_cpm_ratio(), iaa_pv_thr, bid_adjust_ratio, adcpm_adjust_ratio);
            
            if ((bid_adjust_ratio > EPS) && (abs(bid_adjust_ratio - 1.0f) > EPS)) {
                adv->bid *= bid_adjust_ratio;
                adv->bes_support_type_new = adv->bes_support_type_new | BES_BOOST_TYPE_BIT(BES_BOOST_IAA_CROWD_ADJUST_BIT); 
                adv->bes_boost_info.bes_boost_type = 
                    adv->bes_boost_info.bes_boost_type | BES_BOOST_TYPE_BIT(BES_BOOST_IAA_CROWD_ADJUST_BIT); 
            }
            if ((adcpm_adjust_ratio > EPS) && (abs(adcpm_adjust_ratio - 1.0f) > EPS)) {
                adv->ad_cpm_ratio *= adcpm_adjust_ratio;
                adv->bes_support_type_new = adv->bes_support_type_new | BES_BOOST_TYPE_BIT(BES_BOOST_IAA_CROWD_ADJUST_BIT); 
                adv->bes_boost_info.bes_boost_type = 
                    adv->bes_boost_info.bes_boost_type | BES_BOOST_TYPE_BIT(BES_BOOST_IAA_CROWD_ADJUST_BIT); 
            }

            CDEBUG_LOG("hit IaaCrowdAdjustDict: cmatch[%u], app_sid[%s], user_id[%lu], adjust bid[%u], adjust adcpm_ratio[%.2f]"\
                "adv->bes_support_type_new[%d]", 
                cmatch, app_sid, adv->user_id, adv->bid(), adv->ad_cpm_ratio(), adv->bes_support_type_new);
        }

        // must recalc multarget_pricesort_score after adjust bid
        bes_multarget_pricesort_score(adv);
    }
    return 0;
}

char BES_OCPC_BID_LIMIT_DICT[] = "bes_ocpc_bid_limit_dict";
char BES_OCPC_BID_LIMIT_FTYPE_DICT[] = "bes_ocpc_bid_limit_ftype_dict";
char BES_MAX_BID_TARGET_ECPM_DICT[] = "bes_max_bid_target_ecpm_dict";
char BES_TARGET_ECPM_ADJUST_DICT[] = "bes_target_ecpm_adjust_dict";
char BES_ENTITY_USERID_WHITELIST[] = "bes_entity_userid_whitelist";
char BES_REMAIN_CPA_LIMIT_DICT[] = "bes_remain_cpa_limit_dict";
int bes_trunc_bid_by_bidtype(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level){
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    CHECK_STAT((advlist != NULL && params != NULL), -1, "advlist or params is null");

    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    CHECK_STAT(aspreq_data.src_num >= 1, -1, "src_num is invalid");
    
    uint32_t cmatch = aspreq_data.cmatch[0];
    const std::string& cmatch_id = std::to_string(aspreq_data.cmatch[0]);
    const std::string& app_sid_id = aspreq_data.chargelog[0].app_sid;
    const std::string& tu_id = aspreq_data.chargelog[0].tu;
    
    for (iterator it = advlist->begin(); it != advlist->end(); ++it) {
        advt_data_t* adv = *it;
        CHECK_STAT(adv, -1, "adv is null");
        uint32_t before_bid = adv->bid;
        uint32_t max_bid = std::numeric_limits<uint32_t>::max();
        CDEBUG_LOG("[before_raise_max_bid] adv[%u] cmatch[%s], appsid[%s], tu[%s] before_bid[%u], hit_raise_maxbid_flag[%u]",
                    adv->user_id, cmatch_id.c_str(), app_sid_id.c_str(), tu_id.c_str(), before_bid, adv->hit_raise_maxbid_flag);
        
        if (g_switches_on(enable_raise_max_bid)) {
            std::tuple<uint32_t, const char*> keys[] = {
                {adv->user_id, tu_id.c_str()},
                {adv->user_id, app_sid_id.c_str()},
                {adv->user_id, cmatch_id.c_str()},
                {adv->user_id, "*"},
            };

            if (BesMaxbidTargetEcpmDict::seek_any(keys, [&](const auto* item) {
                    max_bid = item->maxbid();
                    adv->target_ecpm = item->target_ecpm();
                    adv->ee_fc_ratio_min = item->ee_fc_ratio_min();
                    return true;
                })
            ) {
                CDEBUG_LOG("adv[%u] bid[%u] get in BesMaxbidTargetEcpmDict, max_bid[%u], target_ecpm[%lu], ee_fc_ratio_min[%.2f] ", 
                        adv->user_id, adv->bid(), max_bid, adv->target_ecpm, adv->ee_fc_ratio_min);
                
                adv->hit_raise_maxbid_flag = true;
                if (max_bid > 0 && adv->bid > max_bid) {
                    adv->bid = max_bid;
                    CDEBUG_LOG("adv[%u] cmatch[%s] Truncate before_bid[%u] to new_bid[%u], hit_raise_maxbid_flag[%u]",
                            adv->user_id, cmatch_id.c_str(), before_bid, adv->bid(), adv->hit_raise_maxbid_flag);
                } else {
                    CDEBUG_LOG("adv[%u] cmatch[%s] keep bid unchange, hit_raise_maxbid_flag[%u]",
                            adv->user_id, cmatch_id.c_str(), adv->hit_raise_maxbid_flag);
                }
            }

            if (g_switches_on(bididing_fc_ratio_adjust) && td.bes_adcpm_flow_type == BES_BIDDING_FLOW) {
                
                std::tuple<uint64_t, uint32_t> user_keys[] = {
                    {adv->entity_id_new, adv->user_id},
                    {adv->entity_id_new, 0},
                };
                if (!BesEntityUseridWhiteList::seek_any(user_keys, [&](const auto* item) {
                        return true;
                    })
                ) {
                    std::tuple<uint32_t, const char*, const char*> flow_keys[] = {
                        {cmatch, app_sid_id.c_str(), tu_id.c_str()},
                        {cmatch, app_sid_id.c_str(), "*"},
                        {cmatch, "*", "*"},
                    };
                    if (BesTargetEcpmAdjustDict::seek_any(flow_keys, [&](const auto* item) {
                        max_bid = item->maxbid();
                        adv->target_ecpm = item->target_ecpm();
                        adv->ee_fc_ratio_min = item->ee_fc_ratio_min();
                        return true;
                    })
                    ) {
                        CDEBUG_LOG("adv[%u] bid[%u] get in BesTargetEcpmAdjustDict, max_bid[%u], target_ecpm[%lu], ee_fc_ratio_min[%.2f] ", 
                            adv->user_id, adv->bid(), max_bid, adv->target_ecpm, adv->ee_fc_ratio_min);
                        adv->hit_raise_maxbid_flag = true;
                        if (max_bid > 0 && adv->bid > max_bid) {
                            adv->bid = max_bid;
                            CDEBUG_LOG("adv[%u] cmatch[%s] Truncate before_bid[%u] to new_bid[%u], hit_raise_maxbid_flag[%u]",
                                    adv->user_id, cmatch_id.c_str(), before_bid, adv->bid(), adv->hit_raise_maxbid_flag);
                        } else {
                            CDEBUG_LOG("adv[%u] cmatch[%s] keep bid unchange, hit_raise_maxbid_flag[%u]",
                                    adv->user_id, cmatch_id.c_str(), adv->hit_raise_maxbid_flag);
                        }
                    }
                } else {
                    CDEBUG_LOG("adv[%u], entity_id[%lu] hit BesEntityUseridWhiteList, no need adjust max bid in bididing_fc_ratio_adjust", 
                        adv->user_id, adv->entity_id_new);
                }
            }

            // finish and update pricesort_score
            bes_multarget_pricesort_score(adv);
            CDEBUG_LOG("adv[%u] raise max_bid[%u] and get bid[%u] pricesort_score[%lu] multarget_pricesort_score[%.2f].",
                adv->user_id, max_bid, adv->bid(), adv->pricesort_score, adv->multarget_pricesort_score);
        }

        if ((*it)->bid_type == CPC_BID_TYPE) {
            // if seek in BesMaxbidTargetEcpmDict, continue
            if (g_switches_on(enable_raise_max_bid) && adv->hit_raise_maxbid_flag) {
                CDEBUG_LOG("adv[%u] cmatch[%s] hit_raise_maxbid_flag[%u], so not seek BesUserEntityMaxbidDict, and continue",
                            adv->user_id, cmatch_id.c_str(), adv->hit_raise_maxbid_flag);
                continue;
            }
            //cpc limit bid by entiry
            uint32_t cpc_maxbid = PD()->global_params_conf->bes_cpc_maxbid();
            uint32_t ori_cpcbid = (*it)->bid;
            const feed::feedas::new_dict::z::BesUserEntityMaxbidDict::V* bes_maxbid_dict_ptr = NULL;
            if ((bes_maxbid_dict_ptr = BesUserEntityMaxbidDict::seek(USER_ID_TYPE,
                            (*it)->user_id)) != NULL) {
                cpc_maxbid = bes_maxbid_dict_ptr->maxbid();
                CDEBUG_LOG("bes change user[%u] cpcbid limit from [%u] to [%u].",
                        (*it)->user_id, PD()->global_params_conf->bes_cpc_maxbid(), cpc_maxbid);
            } else if ((bes_maxbid_dict_ptr = BesUserEntityMaxbidDict::seek(ENTITY_ID_TYPE,
                            (*it)->entity_id_new)) != NULL) {
                cpc_maxbid = bes_maxbid_dict_ptr->maxbid();
                CDEBUG_LOG("bes change entity[%lu] cpcbid limit from [%u] to [%u].",
                        (*it)->entity_id_new, PD()->global_params_conf->bes_cpc_maxbid(), cpc_maxbid);
            }
            
            (*it)->bid = min(cpc_maxbid, (*it)->bid);
            CDEBUG_LOG("bes limit cpc user[%u] bid[%u] from ori[%u] with limit[%u].",
                    (*it)->user_id, (*it)->bid(), ori_cpcbid, cpc_maxbid);
            
            // finish and update pricesort_score
            bes_multarget_pricesort_score(*it);
        }

        if (g_switches_on(enable_bes_bid_exit) && adv->bid_type == OCPC_BID_TYPE 
                && adv->ocpc_level == OCPC_SECOND_LEVEL) {

            // eshow freq control bid_exit_strategy
            if (g_switches_on(eshow_freq_control_label_new)) {
                if (adv->is_bid_traced && (td.eshow_freq_cnt >= td.bid_eshow_thr)) {
                    if (g_switches_on(enable_unify_exit_upper_limit)) {
                        if (adv->bid >= adv->bid_trace) {
                            CDEBUG_LOG("adv[%llu] bid[%u] is higher than bid_trace[%u]", adv->idea_id, 
                                    adv->bid(), adv->bid_trace);
                            adv->bid = adv->bid_trace;
                            adv->is_eshow_freq_control = adv->is_eshow_freq_control | ESHOW_FREQ_CONTROL_EXIT_BIT(BID_EXIT_BIT);
                            CDEBUG_LOG("adv[%llu] bid is [%u] is_eshow_freq_control[%u]", adv->idea_id, 
                                    adv->bid(), adv->is_eshow_freq_control);
                        } else {
                            adv->is_eshow_freq_control = adv->is_eshow_freq_control | ESHOW_FREQ_CONTROL_EXIT_BIT(WHITELIST_EXIT_BIT);
                            CDEBUG_LOG("adv[%llu] bid[%u] is lower than bid_trace[%u] is_eshow_freq_control[%u]",
                                    adv->idea_id, adv->bid(), adv->bid_trace, adv->is_eshow_freq_control);
                        }
                    } else {
                        adv->bid = adv->bid_trace;
                        adv->is_eshow_freq_control = adv->is_eshow_freq_control | ESHOW_FREQ_CONTROL_EXIT_BIT(BID_EXIT_BIT);
                    }
                    CDEBUG_LOG("adv[%llu] bid[%u] trace back to origin bid_trace[%u] is_eshow_freq_control[%u]", 
                        adv->user_id, adv->bid(), adv->bid_trace, adv->is_eshow_freq_control);
                }
            }

            // must recalc multarget_pricesort_score after adjust bid
            bes_multarget_pricesort_score(adv);
            CDEBUG_LOG("adv[%u] exit final bid[%u] pricesort_score[%lu] multarget_pricesort_score[%.2f].",
                adv->idea_id, adv->bid(), adv->pricesort_score, adv->multarget_pricesort_score);
        }
        
        if ((*it)->bid_type == OCPC_BID_TYPE 
                && (*it)->ocpc_level == OCPC_SECOND_LEVEL
                && g_switches_on(bes_ocpc_bid_limit)) {
            // if seek in BesMaxbidTargetEcpmDict, continue
            if (g_switches_on(enable_raise_max_bid) && adv->hit_raise_maxbid_flag) {
                CDEBUG_LOG("adv[%u] cmatch[%s] hit_raise_maxbid_flag[%u], so not seek BesOcpcBidLimitDict, and continue",
                            adv->user_id, cmatch_id.c_str(), adv->hit_raise_maxbid_flag);
                continue;
            }
            // ocpc limit bid by userid
            if (g_switches_on(bes_ocpc_bid_limit_ftype)) {
                std::tuple<uint64_t, uint32_t, uint32_t> keys[] = {
                    {adv->user_id, cmatch, (*it)->ad_lib_src},
                    {adv->user_id, 0, (*it)->ad_lib_src},
                    {adv->user_id, cmatch, 65535},
                    {adv->user_id, 0, 65535},
                };
                
                uint32_t ocpc_maxbid = 0;
                if (BesOcpcBidLimitFtypeDict::seek_any(keys, [&](const auto* item) {
                            ocpc_maxbid = item->max_bid();
                            return true;
                            })
                   ) {
                    uint32_t ori_ocpcbid = (*it)->bid;
                    
                    (*it)->bid = min(ocpc_maxbid, (*it)->bid);
                    CDEBUG_LOG("limit ocpc user[%u] cmatch[%u] ftype[%u] bid[%u] from ori[%u] with limit[%u].",
                            (*it)->user_id, cmatch, (*it)->ad_lib_src, (*it)->bid(), ori_ocpcbid, ocpc_maxbid);
                    
                    // finish and update pricesort_score
                    bes_multarget_pricesort_score(*it);
                }
            } else {
                const feed::feedas::new_dict::z::BesOcpcBidLimitDict::V* bes_ocpc_bid_limit_dict_ptr
                    = BesOcpcBidLimitDict::seek((*it)->user_id, cmatch);
                if (bes_ocpc_bid_limit_dict_ptr != NULL) {
                    uint32_t ori_ocpcbid = (*it)->bid;
                    uint32_t ocpc_maxbid = bes_ocpc_bid_limit_dict_ptr->max_bid();
                    
                    (*it)->bid = min(ocpc_maxbid, (*it)->bid);
                    CDEBUG_LOG("bes limit ocpc user[%u] cmatch[%u] bid[%u] from ori[%u] with limit[%u].",
                            (*it)->user_id, cmatch, (*it)->bid(), ori_ocpcbid, ocpc_maxbid);
                    
                    // finish and update pricesort_score
                    bes_multarget_pricesort_score(*it);
                }
            }
        }
        
        if ((*it)->bid_type == OCPC_BID_TYPE
                && (*it)->ocpc_level == OCPC_SECOND_LEVEL
                && (*it)->remain_deeproiq > 0
                && g_switches_on(bes_remain_cpa_limit)) {
            uint32_t remain_cpa = 0;
            float limit_ratio = 2.0;
            
            if (PD()->global_params_conf->has_bes_remain_cpa_limit_ratio()) {
                limit_ratio = PD()->global_params_conf->bes_remain_cpa_limit_ratio();
            }
            
            std::tuple<uint64_t, uint32_t> keys[] = {
                {adv->user_id, cmatch},
                {adv->user_id, 0},
            };
            
            if (BesRemainCpaLimitDict::seek_any(keys, [&](const auto* item) {
                        remain_cpa = item->remain_cpa();
                        limit_ratio = item->limit_ratio();
                        return true;
                        })
               ) {
                CDEBUG_LOG("hit bes_remain_cpa_limit_dict, user[%lu] cmatch[%u], "
                        "get remain_cpa[%lu] limit_ratio[%f].",
                        adv->user_id, cmatch, remain_cpa, limit_ratio);
                float remainq = (float)((*it)->remain_deeproiq) / Q_FACTOR; 
                uint32_t limit_bid = (uint32_t)(remain_cpa * remainq * limit_ratio);
                
                uint32_t old_bid = (*it)->bid;
                (*it)->bid = min(limit_bid, (*it)->bid);
                
                CDEBUG_LOG("user[%lu] cmatch[%u], remain_cpa[%lu] limit_ratio[%f] remainq[%u] "
                        "change old_bid[%u] to new_bid[%u] with limit[%u].",
                        adv->user_id, cmatch, remain_cpa, limit_ratio, (*it)->remain_deeproiq,
                        old_bid, (*it)->bid(), limit_bid);
                
                // finish and update pricesort_score
                bes_multarget_pricesort_score(*it);
            }
        }
    }

    return 0;
}

char BES_TRADE_BID_TRUNC_DICT[] = "bes_trade_bid_trunc_dict";
char BUY_SELL_BID_TRUNC[] = "buy_sell_bid_trunc";
// truncate bid by trade
int bes_trade_bid_trunc(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level){
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    CHECK_STAT((advlist != NULL && params != NULL), -1, "advlist or params is null");

    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    CHECK_STAT(aspreq_data.src_num >= 1, -1, "src_num is invalid");
    uint32_t cmatch = aspreq_data.cmatch[0];
    const char* app_sid = aspreq_data.chargelog[0].app_sid;

    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
        advt_data_t* adv = *iter;
        if (!adv) {
            continue;
        }
        constexpr uint32_t F_TYPE_ALL = 65535;

        uint32_t ftype = adv->ad_lib_src;
        uint32_t trans_type = adv->trans_type;
        uint32_t trade = adv->trade1_meg;
        uint64_t user_id = (uint64_t)adv->user_id;
        uint32_t before_bid = adv->bid;
        uint32_t max_bid = std::numeric_limits<uint32_t>::max();

        uint32_t crowd_tag = td.cvt_crowd;

        if (g_switches_on(buy_sell_bid_trunc_v1) && crowd_tag > 0) {
            // 买量人群单独控bid
            std::tuple<uint32_t, const char*, uint32_t, uint32_t, uint32_t, uint32_t> keys[] = {
                {cmatch, app_sid, 0, 0, 0, user_id},
                {cmatch, app_sid, ftype, trans_type, trade, 0},
                {cmatch, app_sid, ftype, trans_type, 0, 0},
                {cmatch, app_sid, ftype, 0, trade, 0},
                {cmatch, app_sid, ftype, 0, 0, 0},
                {cmatch, app_sid, F_TYPE_ALL, trans_type, trade, 0},
                {cmatch, app_sid, F_TYPE_ALL, trans_type, 0, 0},
                {cmatch, app_sid, F_TYPE_ALL, 0, trade, 0},
                {cmatch, app_sid, F_TYPE_ALL, 0, 0, 0},
            };

            if (BuySellBidTrunc::seek_any(keys, [&max_bid](const auto* item) {
                        max_bid = item->max_bid();
                        return true;
                    })) {
                CDEBUG_LOG("cmatch[%u] appsid[%s] ftype[%u] trans_type[%u] trade[%u] userid[%u]",
                        cmatch, app_sid, ftype, trans_type, trade, user_id);
                if (max_bid > 0 && adv->bid > max_bid) {
                    adv->bid = max_bid;
                    adv->pricesort_score = adv->pricesort_q * adv->bid;
                    adv->multarget_pricesort_score = adv->pricesort_q * adv->bid - adv->ue_loss;
                    CDEBUG_LOG("user_id[%lu] unit_id[%lu] cmatch[%u] trunc ori_bid[%u] to new_bid[%u]",
                            user_id, adv->unit_id, cmatch, before_bid, adv->bid());
                } else {
                    CDEBUG_LOG("user_id[%lu] unit_id[%lu] cmatch[%u] keep bid unchange.",
                            user_id, adv->unit_id, cmatch);
                }
            } else {
                CDEBUG_LOG("miss bid_trunc_new");
            }

        } else {
            // if seek in BesMaxbidTargetEcpmDict, continue
            if (g_switches_on(enable_raise_max_bid) && adv->hit_raise_maxbid_flag) {
                CDEBUG_LOG("adv[%u] cmatch[%u] hit_raise_maxbid_flag[%u], so not seek BesTradeBidTruncDict, and continue",
                            adv->user_id, cmatch, adv->hit_raise_maxbid_flag);
                continue;
            }
            std::tuple<uint32_t, const char*, uint32_t, uint32_t, uint32_t, uint64_t> keys[] = 
            {
                {cmatch, app_sid, ftype, trans_type, trade, user_id},
                {cmatch, app_sid, ftype, trans_type, trade, 0},
                {cmatch, app_sid, ftype, trans_type, 0, 0},
                {cmatch, "*", ftype, trans_type, trade, 0},
                {cmatch, "*", ftype, trans_type, 0, 0},
                {cmatch, app_sid, F_TYPE_ALL, 0, 0, user_id},
                {cmatch, "*", F_TYPE_ALL, 0, 0, user_id},
            };  
            if (BesTradeBidTruncDict::seek_any(keys, [&](const auto* item) {
                        max_bid = item->max_bid();
                        return true;
                        })
            ) {
                CDEBUG_LOG("Hit bes_trade_bid_trunc_dict: cmatch[%u], app_sid[%s],"
                        " ftype[%u], trans_type[%u], trade[%u], user_id[%lu], max_bid[%u].", 
                        cmatch, app_sid, ftype, trans_type, trade, user_id, max_bid);
                if (max_bid > 0 && adv->bid > max_bid) {
                    adv->bid = max_bid;
                    adv->multarget_pricesort_score = adv->pricesort_q * adv->bid - adv->ue_loss;
                    CDEBUG_LOG("user_id[%lu] unit_id[%lu] cmatch[%u] Truncate ori_bid[%u] to new_bid[%u]",
                            user_id, adv->unit_id, cmatch, before_bid, adv->bid());
                } else {
                    CDEBUG_LOG("user_id[%lu] unit_id[%lu] cmatch[%u] keep bid unchange.",
                            user_id, adv->unit_id, cmatch);
                }
            }
        }
    }
    return 0;
}


char ADJUST_BID_RATIO_MATCH_SCENE_DICT[] = "adjust_bid_ratio_match_scene_dict";
char BES_GENERALIZED_FIRST_PRICE_DICT[] = "bes_generalized_first_price_dict";
int bes_boost_bid_support(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    
    CHECK_STAT((q_ctx != NULL && advlist != NULL && params != NULL), 
            -1, "q_ctx or advlist or params is null");
    
    if (advlist->empty()) {
        CDEBUG_LOG("advlist is empty");
        return 0;
    }
    
    ThreadData& td = TD(q_ctx);
    adv_list_t compet_boost_advlist("compet_boost_advlist");
    
    // 全量流量扶持叠加的boost_type
    std::vector<uint32_t> bes_boost_type_bit_vector;
    if (PD()->global_params_conf->has_bes_boost_type_bit_list()) {
        const std::string& bes_boost_type_bit_list = 
            PD()->global_params_conf->bes_boost_type_bit_list();
        bes_boost_type_bit_vector.clear();
        parse_string_into_int_vector(bes_boost_type_bit_list, bes_boost_type_bit_vector);
        CDEBUG_LOG("global_params->bes_boost_type_bit_vector size[%u]", 
                bes_boost_type_bit_vector.size());
    }

    std::vector<uint32_t> boost_type_bid_ratio_bit_vector;
    if (g_switches_on(device_arrive_boost)) {
        const std::string& boost_type_bid_ratio_bit_list = 
            PD()->global_params_conf->boost_type_bid_ratio_bit_list();
        boost_type_bid_ratio_bit_vector.clear();
        parse_string_into_int_vector(boost_type_bid_ratio_bit_list, boost_type_bid_ratio_bit_vector);
        CDEBUG_LOG("global_params->boost_type_bid_ratio_bit_vector size[%u]", 
                boost_type_bid_ratio_bit_vector.size());
    }

    // 针对部分媒体切一价计费, 最小可以到tu维度, CPC/CPM广告会进行计费比的打折；
    if (g_switches_on(bes_change_gfp)) {

        const uint32_t cmatch = td.aspreq_data.cmatch[0];
        const char* app_sid = td.aspreq_data.chargelog[0].app_sid;
        const char* tu = td.aspreq_data.chargelog[0].tu;

        const feed::feedas::new_dict::z::BesGeneralizedFirstPriceDict::V* result_ptr = NULL;
        bool hit_dict_flag = false;

        if ((result_ptr = BesGeneralizedFirstPriceDict::seek(cmatch, app_sid, tu)) != NULL) {
            hit_dict_flag = true;
        } else if ((result_ptr = BesGeneralizedFirstPriceDict::seek(cmatch, app_sid, "*")) != NULL) {
            hit_dict_flag = true;
        } else if ((result_ptr = BesGeneralizedFirstPriceDict::seek(cmatch, "*", "*")) != NULL) {
            hit_dict_flag = true;
        }

        if (hit_dict_flag) {
            td._bes_flow_price_methon = FIRST_PRICE;
            td._cpx_price_ratio = result_ptr->cpx_price_ratio();
        }
        CDEBUG_LOG("cmatch[%u], app_sid[%s], tu[%s], bes_flow_price_methon[%d] cpx_price_ratio[%.2f]", 
                cmatch, app_sid, tu, td._bes_flow_price_methon, td._cpx_price_ratio);
    }
   
    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
        advt_data_t* adv = *iter;

        // 只针对boost广告进行合并, 最长遍历为 adv_size * 16
        if (adv->bes_boost_info.is_bes_boost_adv) {
            bool enable_ratio = false;
            // 需要清空原bs透传的扶持值
            adv->bes_boost_info.bes_boost_bid_delta = 0;
            adv->bes_boost_info.bes_boost_fillback_bid_delta = 0;

            if (g_switches_on(enable_bes_weak_boost)) {
                adv->bes_boost_info.bes_boost_bid_ratio = 1.0;
                CDEBUG_LOG("bes_boost_bid_ratio init[%.2f]", adv->bes_boost_info.bes_boost_bid_ratio);
            }
            
            if (g_switches_on(device_arrive_boost)) {
                for (uint32_t boost_type_bit : boost_type_bid_ratio_bit_vector) {
                    if ((BES_BOOST_TYPE_BIT(boost_type_bit) & adv->bes_boost_info.bes_boost_type) > 0) {
                        adv->bes_boost_info.bes_boost_bid_ratio *= 
                            adv->bes_boost_info.bes_boost_bid_ratio_vector[boost_type_bit];
                        CDEBUG_LOG("adv[%llu] bes_boost_type_bit->[%u,%u], "
                                "bes_boost_bid_ratio[%.2f] bid_delta_vector->[%.2f]",
                                adv->idea_id, boost_type_bit, BES_BOOST_TYPE_BIT(boost_type_bit), 
                                adv->bes_boost_info.bes_boost_bid_ratio,
                                adv->bes_boost_info.bes_boost_bid_ratio_vector[boost_type_bit]);
                        enable_ratio = true;
                    }
                }
            } else {
                if (g_switches_on(enable_bes_weak_boost) && 
                    ((BES_BOOST_TYPE_BIT(BES_BOOST_REMARK_LOW_BIT) & adv->bes_boost_info.bes_boost_type) > 0)) {
                    adv->bes_boost_info.bes_boost_bid_ratio *= adv->bes_boost_info.bes_boost_bid_ratio_vector[BES_BOOST_REMARK_LOW_BIT];
                    CDEBUG_LOG("bes_boost_bid_ratio with bes_weak_boost[%.2f]", adv->bes_boost_info.bes_boost_bid_ratio);
                }

                if (g_switches_on(bes_mvp_trade_new) && 
                    ((BES_BOOST_TYPE_BIT(BES_BOOST_TRADE_WIN_LOSS) & adv->bes_boost_info.bes_boost_type) > 0)) {
                    // 叠加的ratio扶持是非预期的，这里取最大值处理
                    adv->bes_boost_info.bes_boost_bid_ratio = max(adv->bes_boost_info.bes_boost_bid_ratio, 
                            adv->bes_boost_info.bes_boost_bid_ratio_vector[BES_BOOST_TRADE_WIN_LOSS]);
                    CDEBUG_LOG("bes_boost_bid_ratio with trade_win_loss_boost[%.2f]", adv->bes_boost_info.bes_boost_bid_ratio);
                }

                if (g_switches_on(enable_new_trade_crowd_tags_support) && 
                    ((BES_BOOST_TYPE_BIT(BES_BOOST_NEW_TRADE_CROWD_TAGS_BID) & adv->bes_boost_info.bes_boost_type) > 0)) {
                    adv->bes_boost_info.bes_boost_bid_ratio *= adv->bes_boost_info.bes_boost_bid_ratio_vector[BES_BOOST_NEW_TRADE_CROWD_TAGS_BID];
                    CDEBUG_LOG("bes_boost_bid_ratio with new_trade_crowd_support[%.2f]", adv->bes_boost_info.bes_boost_bid_ratio);
                }
                
                if (g_switches_on(bes_tcharge_space_support) &&
                        ((BES_BOOST_TYPE_BIT(BES_BOOST_TCHARGE_SPACE_BIT) & adv->bes_boost_info.bes_boost_type) > 0)) {
                    adv->bes_boost_info.bes_boost_bid_ratio *= 
                        adv->bes_boost_info.bes_boost_bid_ratio_vector[BES_BOOST_TCHARGE_SPACE_BIT];
                    CDEBUG_LOG("bes_boost_bid_ratio with cpa_space_support[%.2f]", 
                            adv->bes_boost_info.bes_boost_bid_ratio);
                }
            }

            // 全量流量扶持叠加bid
            for (const auto &boost_type_bit : bes_boost_type_bit_vector) {
                if ((BES_BOOST_TYPE_BIT(boost_type_bit) & adv->bes_boost_info.bes_boost_type) > 0) {
                
                    adv->bes_boost_info.bes_boost_bid_delta += 
                        adv->bes_boost_info.bes_boost_bid_delta_vector[boost_type_bit];
                    CDEBUG_LOG("adv[%llu] bes_boost_type_bit->[%u], "
                            "bes_boost_bid_delta[%llu] bid_delta_vector->[%llu]",
                            adv->idea_id, BES_BOOST_TYPE_BIT(boost_type_bit), 
                            adv->bes_boost_info.bes_boost_bid_delta,
                            adv->bes_boost_info.bes_boost_bid_delta_vector[boost_type_bit]);
                }
            }

            // 补余流量扶持叠加bid
            if ((BES_BOOST_TYPE_BIT(BES_BOOST_BACKFILL_BIT) & adv->bes_boost_info.bes_boost_type) > 0) {
                adv->bes_boost_info.bes_boost_fillback_bid_delta += 
                    adv->bes_boost_info.bes_boost_bid_delta_vector[BES_BOOST_BACKFILL_BIT];
            }

            // boost反馈修改bid_delta
            if (g_switches_on(enable_bes_boost_feedback)) {
                CDEBUG_LOG("bes_boost_bid_support before: adv[%llu], bes_boost_type[%u], bes_boost_bid_delta[%u], bes_boost_fillback_bid_delta[%u], reach_adjust_coe_boost[%.2f]", 
                            adv->idea_id, adv->bes_boost_info.bes_boost_type, adv->bes_boost_info.bes_boost_bid_delta, adv->bes_boost_info.bes_boost_fillback_bid_delta, adv->reach_adjust_coe_boost);
                adv->bes_boost_info.bes_boost_bid_delta = static_cast<uint32_t>((double)adv->bes_boost_info.bes_boost_bid_delta * adv->reach_adjust_coe_boost);
                adv->bes_boost_info.bes_boost_fillback_bid_delta = static_cast<uint32_t>((double)adv->bes_boost_info.bes_boost_fillback_bid_delta * adv->reach_adjust_coe_boost);
                CDEBUG_LOG("bes_boost_bid_support after: adv[%llu], bes_boost_type[%u], bes_boost_bid_delta[%u], bes_boost_fillback_bid_delta[%u], reach_adjust_coe_boost[%.2f]", 
                            adv->idea_id, adv->bes_boost_info.bes_boost_type, adv->bes_boost_info.bes_boost_bid_delta, adv->bes_boost_info.bes_boost_fillback_bid_delta, adv->reach_adjust_coe_boost);
            }
            
            // 修正bid
            if (adv->bes_boost_info.bes_boost_before_bid == 0) {
                adv->bes_boost_info.bes_boost_before_bid = adv->bid;
            }

            if (!g_switches_on(device_arrive_boost)) {
                if (g_switches_on(enable_bes_weak_boost) && 
                        ((BES_BOOST_TYPE_BIT(BES_BOOST_REMARK_LOW_BIT) & adv->bes_boost_info.bes_boost_type) > 0)) {
                    enable_ratio = true;
                } else if (g_switches_on(bes_mvp_trade_new) && 
                        ((BES_BOOST_TYPE_BIT(BES_BOOST_TRADE_WIN_LOSS) & adv->bes_boost_info.bes_boost_type) > 0)) {
                    enable_ratio = true;
                } else if (g_switches_on(enable_new_trade_crowd_tags_support) && 
                        ((BES_BOOST_TYPE_BIT(BES_BOOST_NEW_TRADE_CROWD_TAGS_BID) & adv->bes_boost_info.bes_boost_type) > 0)) {
                    enable_ratio = true;
                    CDEBUG_LOG("enable_bes_new_trade_crowd_bid_ratio_support: adv[%llu], bes_boost_type[%u], enable_ratio[%u].",
                            adv->idea_id, adv->bes_boost_info.bes_boost_type, enable_ratio);
                } else if (g_switches_on(bes_tcharge_space_support) &&
                        ((BES_BOOST_TYPE_BIT(BES_BOOST_TCHARGE_SPACE_BIT) & adv->bes_boost_info.bes_boost_type) > 0)) {
                    enable_ratio = true;
                    CDEBUG_LOG("enable_bes_cpa_space_bid_ratio_support: adv[%llu], "
                            "bes_boost_type[%u], enable_ratio[%u].",
                            adv->idea_id, adv->bes_boost_info.bes_boost_type, enable_ratio);
                }
            }

            if (enable_ratio) {
                CDEBUG_LOG("enable_bes_weak_boost before: adv[%llu], bes_boost_type[%u], bes_boost_bid_delta[%u], adv->bid_ratio[%.2f], adv->bid[%u]", 
                            adv->idea_id, adv->bes_boost_info.bes_boost_type, adv->bes_boost_info.bes_boost_bid_delta, adv->bid_ratio, adv->bid());
                CDEBUG_LOG("enable_bes_weak_boost before: adv[%llu], bes_boost_type[%u], bes_boost_bid_delta[%u], adv->bid_ratio[%.2f], adv->bid[%u]", 
                            adv->idea_id, adv->bes_boost_info.bes_boost_type, adv->bes_boost_info.bes_boost_bid_delta, adv->bes_boost_info.bes_boost_bid_ratio, adv->bid());
                adv->bid = adv->bid * adv->bes_boost_info.bes_boost_bid_ratio + adv->bes_boost_info.bes_boost_bid_delta;
                CDEBUG_LOG("enable_bes_weak_boost after: adv[%llu], bes_boost_type[%u], bes_boost_bid_delta[%u], adv->bid_ratio[%.2f], adv->bid[%u]", 
                            adv->idea_id, adv->bes_boost_info.bes_boost_type, adv->bes_boost_info.bes_boost_bid_delta, adv->bid_ratio, adv->bid());
            } else {
                adv->bid += adv->bes_boost_info.bes_boost_bid_delta;
            }
            adv->bes_boost_info.bes_boost_after_bid = adv->bid;
            adv->multarget_pricesort_score = adv->pricesort_q * adv->bid - adv->ue_loss;
            CDEBUG_LOG("adv idea_id[%llu] adjust bid, is_bes_boost_adv[%u] "
                    "bes_support_type[%u] bes_boost_type[%u] before_bid[%u]->bid[%u] sort_cpm[%.1f]",
                    adv->idea_id, adv->bes_boost_info.is_bes_boost_adv,
                    adv->bes_support_type_new, adv->bes_boost_info.bes_boost_type,
                    adv->bes_boost_info.bes_boost_before_bid, adv->bes_boost_info.bes_boost_after_bid,
                    adv->multarget_pricesort_score);

            // bes_mvp user_bank, bid_delta取负记到user_bank内, 属于mvp 客户bank 花钱逻辑
            if ((BES_BOOST_TYPE_BIT(BES_BOOST_FILLED_BIT) & adv->bes_boost_info.bes_boost_type) > 0) {
                adv->user_bank -= (adv->bes_boost_info.bes_boost_bid_delta_vector[BES_BOOST_FILLED_BIT] < INT_MAX ? 
                    static_cast<int32_t>(adv->bes_boost_info.bes_boost_bid_delta_vector[BES_BOOST_FILLED_BIT]) : 0);
                CDEBUG_LOG("adv idea_id[%llu] user_bank[%d]", adv->idea_id, adv->user_bank);
            }
        }
        // 针对暗投的溢价, 长期小流量explore
        if (g_switches_on(enable_adjust_bid_ratio_match_scene)) {
            const std::string& user_id = std::to_string(adv->user_id);
            const std::string& mining_type = std::to_string(adv->mining_type);
            const char* tu = td.aspreq_data.chargelog[0].tu;
            const feed::feedas::new_dict::z::AdjustBidRatioMatchSceneDict::V* result_ptr = NULL;
            bool hit_dict_flag = false;

            std::string userid_miningtype_str;
            base::string_printf(&userid_miningtype_str, "%s_%s", user_id.c_str(), mining_type.c_str());
            CDEBUG_LOG("adjust bid_ratio scene mingtype_userid_str[%s]", userid_miningtype_str.c_str());

            if (g_switches_on(fix_adjust_bid_ratio_match_scene)) {
                if ((result_ptr = AdjustBidRatioMatchSceneDict::seek(
                                BACKFILL_USERID_MININGTYPE_DIM, userid_miningtype_str.c_str(), tu)) != NULL) {
                    hit_dict_flag = true;
                    CDEBUG_LOG("hit match_scene_dict with userid_miningtype_tu");
                } else if ((result_ptr = AdjustBidRatioMatchSceneDict::seek(
                                BACKFILL_USERID_MININGTYPE_DIM, userid_miningtype_str.c_str(), "*")) != NULL) {
                    hit_dict_flag = true;
                    CDEBUG_LOG("hit match_scene_dict with userid_miningtype");
                } else if ((result_ptr = AdjustBidRatioMatchSceneDict::seek(
                                BACKFILL_USERID_DIM, user_id.c_str(), tu)) != NULL) {
                    hit_dict_flag = true;
                }
            } else {
                if ((result_ptr = AdjustBidRatioMatchSceneDict::seek(
                                BACKFILL_USERID_MININGTYPE_DIM, userid_miningtype_str.c_str(), tu)) != NULL) {
                    hit_dict_flag = true;
                } else if ((result_ptr = AdjustBidRatioMatchSceneDict::seek(
                                BACKFILL_USERID_DIM, user_id.c_str(), tu)) != NULL) {
                    hit_dict_flag = true;
                } 
            }

            if (hit_dict_flag) {
                adv->bes_match_scene_bid_ratio = result_ptr->bes_match_scene_bid_ratio();
                adv->bes_match_scene_before_bid = adv->bid;

                if (g_switches_on(whole_log_v4_remove_static_cast)) {
                    adv->bid = adv->bid * adv->bes_match_scene_bid_ratio;
                } else {
                    adv->bid = static_cast<uint32_t>(adv->bes_match_scene_before_bid * adv->bes_match_scene_bid_ratio);
                }
                CDEBUG_LOG("adv[%llu] match_scene_before_bid[%lu] bid_ratio[%.2f] after_bid[%lu]", adv->idea_id,
                        adv->bes_match_scene_before_bid, adv->bes_match_scene_bid_ratio, adv->bid());
            
                // 修改bid后，调用计算multarget_pricesort_score插件
                bes_multarget_pricesort_score(adv);
            }
        }

        // 针对部分媒体切一价计费, 最小可以到tu维度, CPC广告会进行计费比的打折；
        if (g_switches_on(bes_change_gfp) && (td._bes_flow_price_methon == FIRST_PRICE)) {

            // 针对cpc广告，需要乘计费比系数
            if (adv->bid_type == CPC_BID_TYPE) {
                uint32_t before_bid = adv->bid;
                adv->bid = std::max(static_cast<uint32_t>(adv->bid * td._cpx_price_ratio), adv->minbid);
                CDEBUG_LOG("adv[%llu], before_bid[%u] cpx_price_ratio[%.2f] minbid[%u]->bid[%u]", 
                        adv->idea_id, before_bid, td._cpx_price_ratio, adv->minbid, adv->bid());
            }

            // 修改bid后，调用计算multarget_pricesort_score插件
            bes_multarget_pricesort_score(adv);
        }

        // 加入竞败溢价候选队列
        if (!g_switches_on(bes_compet_boost_v3) && g_switches_on(bes_compet_boost) && 
                ((adv->bes_boost_info.bes_boost_type & BES_BOOST_TYPE_BIT(BES_BOOST_QIMAO_BIT)) > 0) &&
                (adv->bes_boost_info.bes_boost_bid_ratio_vector[BES_BOOST_QIMAO_BIT] > 1.0)) {
            uint32_t is_compet_dict = 1;
            uint32_t is_houxuan = 0;
            const float& bid_top_thr_ratio = adv->bes_boost_info.bes_boost_bid_ratio_vector[BES_BOOST_QIMAO_BIT];
            uint32_t bid_compet_raw = (adv->bid <= adv->minbid) ? adv->minbid : adv->bid;
            uint64_t ad_cpm = (uint64_t)(bid_compet_raw * adv->ctrq * adv->ad_cpm_ratio);
            CDEBUG_LOG("ad_cpm: [%lu], adv_bid: [%u], adv_ctrq: [%u], adcpm_ratio: [%.2f], "
                    "bid_top_thr_ratio: [%.2f], compet_price: [%lu].",
                    ad_cpm, bid_compet_raw, adv->ctrq, adv->ad_cpm_ratio(), bid_top_thr_ratio, td._compet_price);
            if (g_switches_on(bes_compet_boost_v2)) {
                if (((td._compet_price * 1000) > (ad_cpm * td._compet_fc_ratio)) &&
                        ((td._compet_price * 1000) < (ad_cpm * td._compet_fc_ratio * bid_top_thr_ratio))) {
                    is_houxuan = 1;
                    compet_boost_advlist.insert_adv(adv);
                }
            } else {
                if (((td._compet_price * 1000) > ad_cpm) && ((td._compet_price * 1000) < (ad_cpm * bid_top_thr_ratio))) {
                    is_houxuan = 1;
                    compet_boost_advlist.insert_adv(adv);
                }
            }
            adv->compet_info_simu.appendf("_%u_%u_%u_%u_%lu_%.4f", is_compet_dict, is_houxuan, bid_compet_raw, adv->ctrq, ad_cpm, adv->ad_cpm_ratio());
        }

        if (g_switches_on(bes_compet_boost_v3)){
            uint32_t is_houxuan = 0;
            if(((adv->bes_boost_info.bes_boost_type & BES_BOOST_TYPE_BIT(BES_BOOST_QIMAO_BIT)) > 0) &&
                    (adv->bes_boost_info.bes_boost_bid_ratio_vector[BES_BOOST_QIMAO_BIT] > 1.0) && (td._compet_back_type > 0)){
                is_houxuan = 1;
                compet_boost_advlist.insert_adv(adv);
            }
            adv->compet_info_simu.appendf("_%u",is_houxuan);
        }
    }

    if (!g_switches_on(bes_compet_boost_v3) && g_switches_on(bes_compet_boost) && (!compet_boost_advlist.empty())) {
        uint32_t is_compet_boost = 0;
        compet_boost_advlist.sort(cpm_compare);
        iterator iter = compet_boost_advlist.begin();
        advt_data_t* adv_top1 = *iter;
        if (adv_top1 && (adv_top1->ctrq > 0) && (adv_top1->ad_cpm_ratio > 0)) {
            is_compet_boost = 1;
            adv_top1->compet_effect = 1;
            if (g_switches_on(bes_compet_boost_v2)) {
                adv_top1->bid = static_cast<uint32_t>(std::ceil(float(td._compet_price * 1000 + 1000)
                            / td._compet_fc_ratio / adv_top1->ctrq / adv_top1->ad_cpm_ratio));
            } else {
                adv_top1->bid = static_cast<uint32_t>(std::ceil(float(td._compet_price * 1000 + 1000) 
                            / adv_top1->ctrq / adv_top1->ad_cpm_ratio));
            }
            CDEBUG_LOG("Compet_adv_top1_bid: [%lu].", adv_top1->bid());
            compet_boost_advlist.clear();
        }
        if (adv_top1) {
            adv_top1->compet_info_simu.appendf("_%u_%u", is_compet_boost, adv_top1->bid());
        }
    }

    if (g_switches_on(bes_compet_boost_v3) && (!compet_boost_advlist.empty())) {
        uint32_t is_compet_boost = 0;
        compet_boost_advlist.sort(cpm_compare);
        iterator iter = compet_boost_advlist.begin();
        advt_data_t* advlist_top1 = *iter;
        if (advlist_top1 && (advlist_top1->ctrq > 0) && (advlist_top1->ad_cpm_ratio > 0)) {
            is_compet_boost = 1;
            advlist_top1->compet_effect = 1;
            CDEBUG_LOG("Compet_adv_top1_bid before compet_bid_ratio: [%lu].", advlist_top1->bid());
            float compet_fc_ratio = PD()->global_params_conf->compet_fc_ratio();
            if (g_switches_on(enable_compet_winserver) && (td._compet_fc_ratio > EPS) && (td._compet_fc_ratio < 1.0f)) {
                compet_fc_ratio = td._compet_fc_ratio;
                CDEBUG_LOG("advlist_top1->userid[%u], compet_fc_ratio[%.2f], ad_cpm[%lu], compet_ecpm[%lu]", 
                    advlist_top1->user_id, compet_fc_ratio, advlist_top1->ad_cpm, td.aspreq_data.compet_ecpm);
            }
            // 计算cpm排第一位的广告的adcpm
            uint32_t bid_compet_top1 = (advlist_top1->bid <= advlist_top1->minbid) ? advlist_top1->minbid : advlist_top1->bid;
            uint64_t ad_cpm = (uint64_t)(bid_compet_top1 * advlist_top1->ctrq * advlist_top1->ad_cpm_ratio);
            float max_compet_ratio = advlist_top1->max_compet_ratio;
            // 计算compet_bid_ratio = min(max(1,max_bid_ratio), compet_ecpm/fc_adcpm)
            float compet_bid_ratio = 1.0;
            uint64_t compet_ecpm = td.aspreq_data.compet_ecpm;
            if ((compet_ecpm > 0) && ((compet_ecpm * 1000) <= (max_compet_ratio * ad_cpm * compet_fc_ratio))
                    && ((compet_ecpm * 1000) >= (ad_cpm * compet_fc_ratio))) {
                compet_bid_ratio = float(compet_ecpm * 1000) / float(ad_cpm * compet_fc_ratio);
            }
            else if ((compet_ecpm * 1000) > (max_compet_ratio * ad_cpm * compet_fc_ratio)){
                compet_bid_ratio = max_compet_ratio;
            }
            // 对广告队列cpm排第一位的广告，乘以compet_bid_ratio进行溢价
            advlist_top1->bid *= compet_bid_ratio;
            CDEBUG_LOG("Compet_adv_top1_bid: [%lu], compet_bid_ratio: [%.2f].", advlist_top1->bid(), compet_bid_ratio);
            advlist_top1->compet_info_simu.appendf("_%u_%u_%lu_%.4f_%u_%lu", 
                    bid_compet_top1, advlist_top1->ctrq, ad_cpm, advlist_top1->ad_cpm_ratio(), 
                    is_compet_boost, advlist_top1->bid());
            compet_boost_advlist.clear();
        }
    }
    
    return 0;
}

char APPSID_CROWD_BID_NEW[] = "appsid_crowd_bid_new";
int appsid_crowd_bid_support(
    QueryContext* q_ctx,
    uint64_t gid,
    const PluginParams* params,
    adv_list_t* advlist,
    void* extra_params, int run_level) {
    CHECK_STAT((q_ctx != nullptr && advlist != nullptr && params != nullptr),
            -1, "q_ctx or advlist or params is null");
    CDEBUG_LOG("appsid_crowd_bid_support");

    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    const char* app_sid = aspreq_data.chargelog[0].app_sid;
    const char* tu = aspreq_data.chargelog[0].tu;
    uint32_t cmatch = aspreq_data.cmatch[0];

    if (td.cvt_crowd <= CROWD_TAG_THR) {
        CDEBUG_LOG("skip appsid_crowd_bid_support");
        return 0;
    }

    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
        advt_data_t* adv = *iter;
        if (!adv) {
            continue;
        }
    
        float bid_ratio = 1.0f;
        uint32_t bid_delta = 0;
        adv->buy_sell_ori_bid = adv->bid;


        if (adv->bid_flag) {
            std::tuple<uint32_t, const char*, const char*, uint32_t, uint32_t> tag_keys[] = {
                {cmatch, app_sid, tu, adv->budget_tag, td.cvt_crowd},
                {cmatch, app_sid, "*", adv->budget_tag, td.cvt_crowd},
                {0, app_sid, "*", adv->budget_tag, td.cvt_crowd},
            };

            // cmatch, appsid, budget_tag, crowd_tag -> bid_ratio, bid_delta
            if (AppsidCrowdBidNew::seek_any(tag_keys, [&](const auto* item) {
                    bid_ratio = item->bid_ratio();
                    bid_delta = item->bid_delta();
                    CDEBUG_LOG("cmatch[%d] appsid[%s] tu[%s] budget_tag[%d] crowd_tag[%d] "
                            "bid_ratio[%.2f] bid_delta[%d]",
                            cmatch, app_sid, tu, adv->budget_tag, td.cvt_crowd(), bid_ratio, bid_delta);
                    return true;
                })) {
                adv->bid = static_cast<uint32_t>(adv->bid * bid_ratio) + bid_delta;
                adv->pricesort_score = adv->pricesort_q * adv->bid;
                adv->multarget_pricesort_score = adv->pricesort_q * adv->bid - adv->ue_loss;

                if (g_switches_on(buy_sell_asp_log_v3)) {
                    adv->iaa_bid_ratio = bid_ratio;
                    adv->iaa_bid_delta = bid_delta;
                }
            } else {
                adv->bid_flag = false;
            }
        }

        CDEBUG_LOG("user_id[%u] user_tag[%u] f_type[%u] trans_type[%u] budget_tag[%u]", 
                adv->user_id, adv->user_tag, adv->ad_lib_src, adv->trans_type, adv->budget_tag);


        CDEBUG_LOG("after appsid crowd support, adv[%llu] bid[%u]->[%u]", 
            adv->idea_id, adv->buy_sell_ori_bid, adv->bid());
    }

    return 0;
}

int ecom_prod_price_bid_ratio(
    QueryContext* q_ctx,
    uint64_t gid,
    const PluginParams* params,
    adv_list_t* advlist,
    void* extra_params, int run_level) {
    CHECK_STAT((q_ctx != NULL && advlist != NULL && params != NULL),
            -1, "q_ctx or advlist or params is null");
    CDEBUG_LOG("Starting ecom_prod_price_bid_ratio.");

    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter){
        advt_data_t* adv = *iter;
        if (!adv) {
            continue;
        }
        // 仅对dpa transtype=45生效
        if (!(adv->bid_type == OCPC_BID_TYPE 
            && adv->ocpc_level == OCPC_SECOND_LEVEL
            && adv->trans_type == TRANS_TYPE_ECOM_ORDER
            && adv->ad_type == PA_PRODUCT_AD_TYPE)) {
            CDEBUG_LOG("adv[%lu] not dpa order, skip.", adv->unit_id);
            continue;
        }

        if (adv->ecom_ads_price_bid_ratio > EPS) {
            CDEBUG_LOG("before ecom_ads_price_bid_ratio: adv[%lu] bid[%u].", adv->unit_id, adv->bid());
            adv->bid = static_cast<uint32_t>(adv->bid * adv->ecom_ads_price_bid_ratio);
            adv->pricesort_score = adv->pricesort_q * adv->bid;
            adv->multarget_pricesort_score = adv->pricesort_q * adv->bid - adv->ue_loss;
            CDEBUG_LOG("after ecom_ads_price_bid_ratio: adv[%lu] bid[%u] assistq_bid_ratio[%.2f]", 
                adv->unit_id, adv->bid(), adv->ecom_ads_price_bid_ratio);
        }
    }
    return 0;
}

char BID_BY_AGE_DICT[] = "bid_by_age_dict";
int adjust_bid_by_age(
    QueryContext* q_ctx,
    uint64_t gid,
    const PluginParams* params,
    adv_list_t* advlist,
    void* extra_params, int run_level) {
    CHECK_STAT((q_ctx != nullptr && advlist != nullptr && params != nullptr),
            -1, "q_ctx or advlist or params is null");
    CDEBUG_LOG("adjust_bid_by_age");

    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    const char* app_sid = aspreq_data.chargelog[0].app_sid;
    const char* tu = aspreq_data.chargelog[0].tu;
    const uint32_t cmatch = aspreq_data.cmatch[0];
    uint32_t age_tag = 0;
    if (td.new_age_v2_id != 0) {
        age_tag = td.new_age_v2_id;
        CDEBUG_LOG("use new_age_v2_id = [%u]", td.new_age_v2_id);
    } else {
        age_tag = td.age_v2_id;
        CDEBUG_LOG("use age_v2_id = [%u]", td.age_v2_id);
    }
    // 0 means not find age
    if (age_tag == 0) {
        CDEBUG_LOG("not get age_tag");
        return 0;
    }
    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
        advt_data_t* adv = *iter;
        if (!adv) {
            continue;
        }
        float age_bid_ratio = 1.0f;
        uint32_t userid = adv->user_id;
        uint32_t before_bid = adv->bid;
        
        std::tuple<uint32_t, uint32_t, const uint32_t, const char*, const char*> keys[] = 
        {
            {userid, age_tag, cmatch, app_sid, tu},
            {userid, age_tag, cmatch, app_sid, "*"},
            {userid, age_tag, cmatch, "*", "*"},
        };
        // userid,age_tag,cmatch,appsid,tu -> bid_ratio
        if (BidByAgeDict::seek_any(keys, [&](const auto* item) {
            age_bid_ratio = item->bid_ratio();
            CDEBUG_LOG("userid[%d] age_tag[%d] cmatch[%d] appsid[%s] tu[%s] age_bid_ratio[%.2f]",
                    userid, age_tag, cmatch, app_sid, tu, age_bid_ratio);
                    return true;
                })
            ) {

            if (g_switches_on(whole_log_v4_remove_static_cast)) {
                adv->bid = adv->bid * age_bid_ratio;
            } else {
                adv->bid = static_cast<uint32_t>(adv->bid * age_bid_ratio);
            }
            adv->pricesort_score = adv->pricesort_q * adv->bid;
            adv->multarget_pricesort_score = adv->pricesort_q * adv->bid - adv->ue_loss;
            CDEBUG_LOG("after age adjust ratio : adv[%llu] before_bid[%d] after_bid[%d]",adv->idea_id, before_bid, adv->bid());
        }
    }
    return 0;
}

// gps地域/手机号归属地溢价
char BID_BY_REGION_DICT[] = "bid_by_region_dict";
int adjust_bid_by_region(
    QueryContext* q_ctx,
    uint64_t gid,
    const PluginParams* params,
    adv_list_t* advlist,
    void* extra_params, int run_level) {
    CHECK_STAT((q_ctx != nullptr && advlist != nullptr && params != nullptr),
            -1, "q_ctx or advlist or params is null");
    CDEBUG_LOG("adjust_bid_by_region");

    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    const char* app_sid = aspreq_data.chargelog[0].app_sid;
    const char* tu = aspreq_data.chargelog[0].tu;
    const uint32_t cmatch = aspreq_data.cmatch[0];
    uint64_t pid_tag_one = td.merged_phone_loc_pid;
    uint64_t pid_tag_two = td.aspreq_data.region_idx[0];
    // 1、只根据手机号归属地做溢价(即pid_tag_one)
    // 2、优先根据手机号归属地做溢价，gps地域兜底(即pid_tag_two)
    if (td.merged_phone_loc_pid != 0){
        pid_tag_two = td.merged_phone_loc_pid;
    }

    CDEBUG_LOG("use merged_phone_loc_pid [%u]", pid_tag_one);
    CDEBUG_LOG("use merged_phone_loc_pid and gps_pid [%u]", pid_tag_two);


    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
        advt_data_t* adv = *iter;
        if (!adv) {
            continue;
        }
        float region_bid_ratio = 1.0f;
        float bid_ratio_max = params->bid_ratio_max();
        float bid_ratio_min = params->bid_ratio_min();
        uint32_t userid = adv->user_id;
        uint32_t before_bid = adv->bid;
        
        std::tuple<uint32_t, uint32_t, const uint32_t, const char*, const char*, uint64_t> keys[] = 
        {
            {userid, 1, cmatch, app_sid, tu, pid_tag_one},
            {userid, 1, cmatch, app_sid, "*", pid_tag_one},
            {userid, 1, cmatch, "*", "*", pid_tag_one},
            {userid, 2, cmatch, app_sid, tu, pid_tag_two},
            {userid, 2, cmatch, app_sid, "*", pid_tag_two},
            {userid, 2, cmatch, "*", "*", pid_tag_two},
        };

        // userid,type,cmatch,appsid,tu,pid -> bid_ratio
        if (BidByRegionDict::seek_any(keys, [&](const auto* item) {
            region_bid_ratio = item->bid_ratio();
            // bidraio_max & bidratio_min
            CDEBUG_LOG("bid_ratio_max [%.1f], bid_ratio_min [%.1f]", bid_ratio_max, bid_ratio_min);
            if(region_bid_ratio > bid_ratio_max){
                region_bid_ratio = bid_ratio_max;
            }
            if(region_bid_ratio < bid_ratio_min){
                region_bid_ratio = bid_ratio_min;
            }
            CDEBUG_LOG("region_bid_ratio[%.2f]", region_bid_ratio);
                    return true;
                })
            ) {
            adv->bid = static_cast<uint32_t>(adv->bid * region_bid_ratio);
            adv->pricesort_score = adv->pricesort_q * adv->bid;
            adv->multarget_pricesort_score = adv->pricesort_q * adv->bid - adv->ue_loss;
            CDEBUG_LOG("after region adjust ratio : adv[%llu] before_bid[%d] after_bid[%d]",adv->idea_id, before_bid, adv->bid());
        }
    }
    return 0;
}


// gps地域/手机号归属地_运营商溢价
char BID_BY_REGION_OPERATOR_DICT[] = "bid_by_region_operator_dict";
int adjust_bid_by_region_operator(
    QueryContext* q_ctx,
    uint64_t gid,
    const PluginParams* params,
    adv_list_t* advlist,
    void* extra_params, int run_level) {
    CHECK_STAT((q_ctx != nullptr && advlist != nullptr && params != nullptr),
            -1, "q_ctx or advlist or params is null");
    CDEBUG_LOG("adjust_bid_by_region_operator");

    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    const char* app_sid = aspreq_data.chargelog[0].app_sid;
    const char* tu = aspreq_data.chargelog[0].tu;
    const uint32_t cmatch = aspreq_data.cmatch[0];
    std::string pid_tag_one = std::to_string(td.merged_phone_loc_pid);
    std::string pid_tag_two = std::to_string(td.aspreq_data.region_idx[0]);
    // 1、只根据手机号归属地做溢价(即pid_tag_one)
    // 2、优先根据手机号归属地做溢价，gps地域兜底(即pid_tag_two)
    if (td.merged_phone_loc_pid != 0){
        pid_tag_two = std::to_string(td.merged_phone_loc_pid);
    }

    CDEBUG_LOG("use pid_tag_one [%s]", pid_tag_one.c_str());
    CDEBUG_LOG("use merged_phone_loc_pid [%u]", td.merged_phone_loc_pid);
    CDEBUG_LOG("use pid_tag_two [%s]", pid_tag_two.c_str());
    CDEBUG_LOG("use gps_pid [%u]", td.aspreq_data.region_idx[0]);

    //运营商字段优先用isp_id, 再用operator_id兜底
    const cm::Mobile& mobile = td.aspreq_data.adx_trans_req.mobile();
    std::string operator_tag = "0";
    if ((mobile.isp_id() == 0) && (td.is_parse_operator_id && td.operator_id > 0)){
        operator_tag = std::to_string(td.operator_id);
    }else {
        operator_tag = std::to_string(mobile.isp_id());
    }


    CDEBUG_LOG("use operator_tag [%s]",operator_tag.c_str());
    CDEBUG_LOG("use isp_id [%u]",mobile.isp_id());
    CDEBUG_LOG("use operator_id [%u]",td.operator_id);


    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
        advt_data_t* adv = *iter;
        if (!adv) {
            continue;
        }
        float region_operator_bid_ratio = 1.0f;
        uint32_t region_operator_bid_delta = 0;
        float bid_ratio_max = params->bid_ratio_max();
        float bid_ratio_min = params->bid_ratio_min();
        uint32_t userid = adv->user_id;
        uint32_t before_bid = static_cast<uint32_t>(adv->bid);

        CDEBUG_LOG("userid [%u], cmatch [%u], app_sid[%s], tu[%s], pid_tag_one[%s], pid_tag_two[%s], operator_tag[%s]", 
            userid, cmatch, app_sid, tu, pid_tag_one.c_str(), pid_tag_two.c_str(), operator_tag.c_str());
        
        std::tuple<uint32_t, uint32_t, const uint32_t, const char*, const char*, const char*, const char*> keys[] = 
        {
            {userid, 1, cmatch, app_sid, tu, pid_tag_one.c_str(), operator_tag.c_str()},
            {userid, 1, cmatch, app_sid, "*", pid_tag_one.c_str(), operator_tag.c_str()},
            {userid, 1, cmatch, "*", "*", pid_tag_one.c_str(), operator_tag.c_str()},
            {userid, 1, cmatch, app_sid, tu, pid_tag_one.c_str(), "*"},
            {userid, 1, cmatch, app_sid, "*", pid_tag_one.c_str(),"*"},
            {userid, 1, cmatch, "*", "*", pid_tag_one.c_str(), "*"},
            {userid, 2, cmatch, app_sid, tu, pid_tag_two.c_str(), operator_tag.c_str()},
            {userid, 2, cmatch, app_sid, "*", pid_tag_two.c_str(), operator_tag.c_str()},
            {userid, 2, cmatch, "*", "*", pid_tag_two.c_str(), operator_tag.c_str()},
            {userid, 2, cmatch, app_sid, tu, pid_tag_two.c_str(), "*"},
            {userid, 2, cmatch, app_sid, "*", pid_tag_two.c_str(), "*"},
            {userid, 2, cmatch, "*", "*", pid_tag_two.c_str(), "*"},
            {userid, 1, cmatch, app_sid, tu, "*", operator_tag.c_str()},
            {userid, 1, cmatch, app_sid, "*", "*", operator_tag.c_str()},
            {userid, 1, cmatch, "*", "*", "*", operator_tag.c_str()},
            {userid, 1, cmatch, app_sid, tu, "*", "*"},
            {userid, 1, cmatch, app_sid, "*", "*","*"},
            {userid, 1, cmatch, "*", "*","*", "*"},
            {userid, 2, cmatch, app_sid, tu, "*", operator_tag.c_str()},
            {userid, 2, cmatch, app_sid, "*", "*", operator_tag.c_str()},
            {userid, 2, cmatch, "*", "*", "*", operator_tag.c_str()},
            {userid, 2, cmatch, app_sid, tu, "*", "*"},
            {userid, 2, cmatch, app_sid, "*", "*", "*"},
            {userid, 2, cmatch, "*", "*", "*", "*"},
        };

        // userid,type,cmatch,appsid,tu,pid -> bid_ratio
        if (BidByRegionOperatorDict::seek_any(keys, [&](const auto* item) {
            region_operator_bid_ratio = item->bid_ratio();
            region_operator_bid_delta = item->bid_delta();
            // bidraio_max & bidratio_min
            CDEBUG_LOG("bid_ratio_max [%.1f], bid_ratio_min [%.1f]", bid_ratio_max, bid_ratio_min);
            if(region_operator_bid_ratio > bid_ratio_max){
                region_operator_bid_ratio = bid_ratio_max;
            }
            if(region_operator_bid_ratio < bid_ratio_min){
                region_operator_bid_ratio = bid_ratio_min;
            }
            CDEBUG_LOG("region_operator_bid_ratio[%.2f], bid_delta[%d]", region_operator_bid_ratio, region_operator_bid_delta);
                    return true;
                })
            ) {
            adv->bid = static_cast<uint32_t>(region_operator_bid_ratio*(adv->bid+region_operator_bid_delta));
            adv->pricesort_score = adv->pricesort_q * adv->bid;
            adv->multarget_pricesort_score = adv->pricesort_q * adv->bid - adv->ue_loss;
            CDEBUG_LOG("after region operator adjust ratio : adv[%llu] before_bid[%d] after_bid[%d]",adv->idea_id, before_bid, adv->bid());
        }
    }
    return 0;
}




// 程序化创意广告分场景扶持
char TU_USER_PROG_SUPPORT_RATIO_DICT[] = "tu_user_prog_support_ratio_dict";
int program_idea_bid_support(
    QueryContext* q_ctx,
    uint64_t gid,
    const PluginParams* params,
    adv_list_t* advlist,
    void* extra_params, int run_level) {
    CHECK_STAT((q_ctx != NULL && advlist != NULL && params != NULL),
            -1, "q_ctx or advlist or params is null");
    CDEBUG_LOG("Begin program idea_bid_support");

    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    const char* tu = aspreq_data.chargelog[0].tu;
    uint32_t cmatch = aspreq_data.cmatch[0];
    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter){
        advt_data_t* adv = *iter;
        if (!adv) {
            continue;
        }
        // 仅对程序化创意广告 
        if (!(adv->is_program_idea || adv->is_prog_adv)) {
            CDEBUG_LOG("adv[%lu] not program idea, skip.", adv->unit_id);
            continue;
        }

        float prog_bid_ratio = 1.0f;
        uint32_t userid = adv->user_id;
        uint32_t before_bid = adv->bid;

        std::tuple<const char*, uint32_t, uint32_t, uint64_t> keys[] = 
        {
            {tu, cmatch, userid, adv->unit_id},
            {tu, cmatch, userid, 0},
            {"*", cmatch, userid, 0},
        };
        if (TuUserProgSupportRatioDict::seek_any(keys, [&](const auto* item) {
            prog_bid_ratio = item->ratio();
            adv->prog_support_ratio = prog_bid_ratio;
            CDEBUG_LOG("adv[%lu] userid[%d] cmatch[%d] tu[%s] prog_bid_ratio[%.2f]",
                    adv->unit_id, userid, cmatch, tu, prog_bid_ratio);
                    return true;
                })
            ) {
            adv->bid = static_cast<uint32_t>(adv->bid * prog_bid_ratio);
            adv->pricesort_score = adv->pricesort_q * adv->bid;
            adv->multarget_pricesort_score = adv->pricesort_q * adv->bid - adv->ue_loss;
            CDEBUG_LOG("after tu_user_prog support: adv[%llu] before_bid[%d] after_bid[%d]",adv->idea_id, before_bid, adv->bid());
        }
    }
    return 0;
}

char IAP_VOTE_DICT[] = "iap_vote_dict";
int iap_vote_bid_support(QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((q_ctx != nullptr && advlist != nullptr && params != nullptr),
            -1, "q_ctx or advlist or params is null");
    
    CDEBUG_LOG("iap_vote_adcpm_support");

    ThreadData& td = TD(q_ctx);

    if (td.iap_media_info_ptr == nullptr) {
        CDEBUG_LOG("unmatch media");
        return 0;
    } 

    aspreq_data_t& aspreq_data = td.aspreq_data;
    const uint32_t cmatch = aspreq_data.cmatch[0];
    const uint32_t media_level = td.iap_media_info_ptr->media_level();
    const float bid_ratio = td.iap_media_info_ptr->bid_ratio();
    const float bid_ratio_k = td.iap_media_info_ptr->bid_ratio_k();
    const float bid_ratio_b = td.iap_media_info_ptr->bid_ratio_b();
    const float bid_ratio_max = td.iap_media_info_ptr->bid_ratio_max();

    advt_data_t* adv_top1 = find_top_adv(advlist);

    if (adv_top1 == nullptr || adv_top1->iap_trade > 0) {
        CDEBUG_LOG("dont need support");
        return 0;
    }

    // 只作用于iap预算
    // 当且仅当 top1 非iap
    for (auto *adv: *advlist) {
        if (adv != nullptr && adv->iap_trade > 0 && adv->bid > 0 && adv->pricesort_q > 0) {
            float grade = 0.0f;
            std::unordered_set<uint32_t> mining_types(adv->mining_type_trigger_list.begin(), 
                        adv->mining_type_trigger_list.end());
            // 基于不同召回分支进行投票
            // bid_ratio = 1 + ln(k * \Sigma weight + b)
            for (uint32_t mining_type: mining_types) {
                auto *res_ptr = IapVoteDict::seek(media_level, adv->iap_level, adv->iap_trade, mining_type);
                if (res_ptr != nullptr) {
                    grade += res_ptr->weight();
                    CDEBUG_LOG("adv[%u] media_level[%u] iap_level[%u] iap_trade[%u] mining_type[%u] weight[%.2f]",
                            adv->user_id, media_level, adv->iap_level, adv->iap_trade, mining_type, res_ptr->weight());
                }
            }

            if (grade > 1e-6) {
                float bid_ratio_new = std::min(bid_ratio_max, 
                        bid_ratio * (1 + std::log(std::max(1.0f, bid_ratio_k * grade + bid_ratio_b))));
                CDEBUG_LOG("adv[%u] before bid[%u] grade[%.2f] bid_ratio[%.2f]", 
                        adv->user_id, adv->bid(), grade, bid_ratio_new);

                uint32_t ori_bid = adv->bid;
                uint32_t bid = static_cast<uint32_t>(adv->bid * bid_ratio_new);
                double multarget_pricesort_score = adv->pricesort_q * bid - adv->ue_loss;

                // 如果溢价后 multarget_pricesort_score 高于top1 压到top1水平
                // 否则直接溢
                if (multarget_pricesort_score > adv_top1->multarget_pricesort_score) {
                    adv->bid = max(adv->bid, static_cast<uint32_t>((adv_top1->multarget_pricesort_score 
                            + adv->ue_loss) / adv->pricesort_q + 1));
                    if (g_switches_on(whole_log_v2)) {
                        adv->iap_bid_ratio = 1.0f * adv->bid / ori_bid;
                    } else {
                        adv->iap_bid_ratio = adv->bid / ori_bid;
                    }
                    adv->pricesort_score = adv->pricesort_q * adv->bid;
                    adv->multarget_pricesort_score = adv->pricesort_score - adv->ue_loss;
                } else {
                    adv->bid = bid;
                    adv->iap_bid_ratio = bid_ratio_new;
                    adv->pricesort_score = multarget_pricesort_score + adv->ue_loss;
                    adv->multarget_pricesort_score = multarget_pricesort_score;
                }
                CDEBUG_LOG("adv[%u] after bid[%u]", adv->user_id, adv->bid());
            }
        }
    }

    return 0;
}

char BES_PV_BRUSH_ADCPM_BID_DICT[] = "bes_pv_brush_adpcm_bid_dict";
int bes_pv_brush_adpcm_bid_ratio(QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
            if (q_ctx == NULL || advlist == NULL || advlist->empty()) {
                return false;
            }

            ThreadData& td = TD(q_ctx);
            aspreq_data_t& aspreq_data = td.aspreq_data;
            uint32_t cmatch = aspreq_data.cmatch[0];
            const char* app_sid = td.aspreq_data.chargelog[0].app_sid;
            const char* tu = aspreq_data.chargelog[0].tu;
            int deviceid_pv = td.bes_deviceid_pv;

            for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
                advt_data_t* adv = *iter;
                if (adv == NULL) {
                    CWARNING_LOG("adv pointer is null");
                    return false;
                }

                //get adv info
                uint64_t user_id = (uint64_t)(adv->user_id);
                int64_t mining_type = adv->mining_type;
                uint64_t cur_adcpm = 0;

                if(!calc_bes_virtual_adcpm(adv)) continue;
                cur_adcpm = adv->ad_cpm_virtual;

                std::tuple<uint32_t, const char*, const char*, uint64_t, int64_t> keys[] =
                {
                    {cmatch, app_sid, tu, user_id, mining_type},
                    {cmatch, app_sid, tu, user_id, -2},
                    {cmatch, app_sid, "*", user_id, mining_type},
                    {cmatch, app_sid, "*", user_id, -2},

                    {cmatch, app_sid, tu, 0, mining_type},
                    {cmatch, app_sid, tu, 0, -2},
                    {cmatch, app_sid, "*", 0, mining_type},
                    {cmatch, app_sid, "*", 0, -2},
                };

                float pv_adcpm_ratio = 1;
                float pv_bid_ratio = 1;

                if (BesPvBrushAdcpmBidDict::seek_any(keys, [&](const auto* item) {
                    for (size_t i = 0; i < item->pv_brush_info_size() && i < 10; i++) {
                        uint64_t adcpm_left = item->pv_brush_info(i).left_adcpm();
                        uint64_t adcpm_right = item->pv_brush_info(i).right_adcpm();
                        int32_t deviceid_pv_limit = item->pv_brush_info(i).deviceid_pv();
                        int32_t deviceid_pv_tag = item->pv_brush_info(i).deviceid_pv_tag();

                        if (cur_adcpm < adcpm_left || cur_adcpm >= adcpm_right) continue;
                        if (deviceid_pv_tag == 0 && (deviceid_pv_limit == -2 || deviceid_pv <= deviceid_pv_limit)) {                       
                            pv_adcpm_ratio = item->pv_brush_info(i).adcpm_ratio();
                            pv_bid_ratio = item->pv_brush_info(i).bid_ratio();
                            return true;
                        }
                        else if ((deviceid_pv_tag == 1 && (deviceid_pv_limit == -2 || deviceid_pv > deviceid_pv_limit))) {
                            pv_adcpm_ratio = item->pv_brush_info(i).adcpm_ratio();
                            pv_bid_ratio = item->pv_brush_info(i).bid_ratio();
                            return true;
                        } else continue;
                    }
                    return true;
                })) {
                        if (pv_adcpm_ratio < 1e-6 || pv_bid_ratio < 1e-6) return 0;
                        adv->ad_cpm_ratio *= pv_adcpm_ratio;
                        adv->bid_ratio *= pv_bid_ratio;
                        adv->bid = static_cast<uint32_t>(adv->bid * pv_bid_ratio);
                        CDEBUG_LOG("tu[%s] mining_type[%ld] deviceid_pv[%d] pv_adcpm_ratio[%.2f] pv_bid_ratio[%.2f]", 
                               tu, mining_type, deviceid_pv, pv_adcpm_ratio, pv_bid_ratio);
                        bes_multarget_pricesort_score(adv);
                    }
        } 
    return 0;
}      

bool calc_bes_virtual_adcpm(advt_data_t* adv_data) {
     
    if (adv_data == NULL) {
        CDEBUG_LOG("adv is null!");
        return false;
    }
     
    // 确定trace字段可用
    if (!adv_data->is_bid_traced || !adv_data->is_ad_cpm_ratio_traced){ 
        return false;
    }
    /********** 每种计费类型都会拆分开，相互可能计算逻辑一样，但为了保证逻辑清晰，都拆分来写 **********/
    uint32_t bid = adv_data->bid_trace;
     
    // CPC广告 或 OCPC广告
    if (adv_data->bid_type == CPC_BID_TYPE || adv_data->bid_type == OCPC_BID_TYPE) {
        if ( bid < adv_data->minbid ) bid = adv_data->minbid;
        adv_data->ad_cpm_virtual = (uint64_t)(adv_data->ad_cpm_ratio_trace * bid * adv_data->ctrq);
    }

    // CPM广告(一价计费CPM广告不可能低于0, 这里设置1为兜底，单位是千次曝光1分, 后续有mincpm可以替换这段逻辑)
    if (adv_data->bid_type == CPM_BID_TYPE) {
        if ( bid < 1 ) bid = 1;
        adv_data->ad_cpm_virtual = (uint64_t)(adv_data->ad_cpm_ratio_trace * bid * (Q_FACTOR / 1000));
    }
     
    CDEBUG_LOG("calc_bes_virtual_adcpm->adv[%llu], bid_type[%u] ocpc_level[%u], "
    "ad_cpm_ratio_trace[%.2f] bid_trace[%u] bid[%u] ctrq[%u] ad_cpm_virtual[%u]",
    adv_data->idea_id, adv_data->bid_type, adv_data->ocpc_level,
    adv_data->ad_cpm_ratio_trace, adv_data->bid_trace, bid, adv_data->ctrq, adv_data->ad_cpm_virtual);
      
    return true;
}


char BES_OV_COMPET_DICT[] = "bes_ov_compet_dict";
int bes_ov_compet_boost(QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    
    if (q_ctx == NULL || advlist == NULL) {
        return false;
    }
    ThreadData& td = TD(q_ctx);

    //get app info
    aspreq_data_t& aspreq_data = td.aspreq_data;
    uint32_t cmatch = aspreq_data.cmatch[0];
    const char* app_sid = td.aspreq_data.chargelog[0].app_sid;
    const char* tu = aspreq_data.chargelog[0].tu;

    if (aspreq_data.increase_ratios.size() <= 0) {
        return 0;
    }

    // get firm_accurate_search_mining global params
    std::set<uint32_t> accurate_mining_set;
    if (PD()->global_params_conf->has_firm_accurate_search_mining()) {
        const std::string& firm_accurate_search_mining = PD()->global_params_conf->firm_accurate_search_mining();
        parse_string_into_uint_set(firm_accurate_search_mining, accurate_mining_set);
    }

    std::map<std::string, float> increase_ratios_map;
    for (std::vector<std::pair<std::string, float> >::const_iterator it = td.aspreq_data.increase_ratios.begin();
            it != td.aspreq_data.increase_ratios.end(); it++) {
        increase_ratios_map[it->first.c_str()] = it->second;
    }

    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
        advt_data_t* adv = *iter;
         if (!adv) {
            continue;
        }
        std::map<std::string, float>::const_iterator iter_map = increase_ratios_map.find(adv->apk_name.c_str());
        CDEBUG_LOG("adv_userid[%lu], adv_apk_name[%s]", adv->user_id, adv->apk_name.c_str());
        if (iter_map == increase_ratios_map.end()) {
            continue;
        }
        float increase_ratio = iter_map->second;
        uint64_t user_id = (uint64_t)adv->user_id;
        int64_t mining_type = (int64_t)adv->mining_type;
        uint64_t cur_adcpm = 0;
        int64_t deviceid_pv = td.bes_deviceid_pv;
        std::set<uint32_t> mining_type_trigger_set(adv->mining_type_trigger_list.begin(), 
                adv->mining_type_trigger_list.end());
        int32_t high_level = -1;
        std::set<uint32_t> high_mining_set;
        high_mining_set.clear();
        std::set_intersection(mining_type_trigger_set.begin(), mining_type_trigger_set.end(),
            accurate_mining_set.begin(), accurate_mining_set.end(), 
            std::inserter(high_mining_set, high_mining_set.begin()));
        high_level = high_mining_set.size();
        
        // calc adcpm
        if(!calc_bes_virtual_adcpm(adv)) continue;
        cur_adcpm = adv->ad_cpm_virtual;

        std::tuple<uint32_t, const char*, const char*, uint64_t, int64_t, int32_t> keys[] =
        {
            {cmatch, app_sid, tu, user_id, mining_type, high_level}, 
            {cmatch, app_sid, tu, user_id, -2, high_level}, 
            {cmatch, app_sid, tu, user_id, mining_type, -2},
            {cmatch, app_sid, tu, user_id, -2, -2},
            {cmatch, app_sid, "*", user_id, mining_type, high_level}, 
            {cmatch, app_sid, "*", user_id, -2, high_level}, 
            {cmatch, app_sid, "*", user_id, mining_type, -2},
            {cmatch, app_sid, "*", user_id, -2, -2},
        };

        float max_ratio = 1.0;
        float bagging_price = 1.0;
        float bagging_adcpm = 1.0;
        uint64_t adcpm_left = 0;
        uint64_t adcpm_right = 0;
        if (BesOVCompetDict::seek_any(keys, [&](const auto* item) {
                for (int i = 0; i < item->bes_ov_compet_bucket_size(); ++i) {
                    adcpm_left = item->bes_ov_compet_bucket(i).left_adcpm();
                    adcpm_right = item->bes_ov_compet_bucket(i).right_adcpm();
                    int32_t deviceid_pv_limit = item->bes_ov_compet_bucket(i).bes_deviceid_pv();
                    if (deviceid_pv_limit == -2 || deviceid_pv <= deviceid_pv_limit) { 
                        if (cur_adcpm >= adcpm_left && cur_adcpm < adcpm_right) {
                            max_ratio = item->bes_ov_compet_bucket(i).max_ratio();
                            bagging_price = item->bes_ov_compet_bucket(i).bagging_price();
                            bagging_adcpm = item->bes_ov_compet_bucket(i).bagging_adcpm();
                            break;
                        }
                    }
                }
                return true;
                })
        ){
            if (increase_ratio < 1e-6 || bagging_price < 1e-6 || bagging_adcpm < 1e-6) {
                return 0;
            }
            float increase_ratio_r = std::min(max_ratio, increase_ratio);
            if (increase_ratio_r <= 1.0) {
                continue;
            }
            float bagging_ratio = bagging_price * bagging_adcpm;
            float increase_price_ratio = bagging_price;
            float increase_adcpm_ratio = bagging_adcpm;
            if (bagging_ratio > increase_ratio_r) {
                if (bagging_price >= increase_ratio_r) {
                    increase_price_ratio = increase_ratio_r;
                    increase_adcpm_ratio = 1.0;
                } else {
                    increase_price_ratio = bagging_price;
                    increase_adcpm_ratio = increase_ratio_r / increase_price_ratio;
                }
            }
            adv->bid *= increase_price_ratio;
            adv->ad_cpm_ratio *= increase_adcpm_ratio;

            CDEBUG_LOG("hit bes_ov_compet_dict: cmatch[%u], app_sid[%s], user_id[%lu], adjust bid[%u].", cmatch, app_sid, user_id, adv->bid());
        }
    }
    return 0;
}

char BES_HUAWEI_COMPET_DICT[] = "bes_huawei_compet_dict";
int bes_huawei_compet_boost(QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    if (q_ctx == NULL || advlist == NULL) {
        return false;
    }
    ThreadData& td = TD(q_ctx);

    //get app info
    aspreq_data_t& aspreq_data = td.aspreq_data;
    uint32_t cmatch = aspreq_data.cmatch[0];
    const char* app_sid = td.aspreq_data.chargelog[0].app_sid;
    const char* tu = aspreq_data.chargelog[0].tu;

    if (aspreq_data.sug_bid_price.size() <= 0) {
        return 0;
    }

    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
        advt_data_t* adv = *iter;
        if (!adv) {
            continue;
        }
        std::string sug_bid_price_string = td.aspreq_data.sug_bid_price;
        float sug_bid_price = std::stof(sug_bid_price_string);
        uint64_t user_id = (uint64_t)adv->user_id;
        int64_t mining_type = (int64_t)adv->mining_type;
        uint64_t cur_adcpm = 0;
        int64_t deviceid_pv = td.bes_deviceid_pv;

        // calc adcpm
        if(!calc_bes_virtual_adcpm(adv)) continue;
        cur_adcpm = adv->ad_cpm_virtual;

        std::tuple<uint32_t, const char*, const char*, uint64_t, int64_t> keys[] =
        {
            {cmatch, app_sid, tu, user_id, mining_type}, 
            {cmatch, app_sid, "*", user_id, mining_type},
            {cmatch, app_sid, tu, user_id, -2},
            {cmatch, app_sid, "*", user_id, -2},
        };
        
        float max_ratio = 1.0;
        float bagging_price = 1.0;
        float bagging_adcpm = 1.0;
        uint64_t adcpm_left = 0;
        uint64_t adcpm_right = 0;
        if (BesHuaweiCompetDict::seek_any(keys, [&](const auto* item) {
                for (int i = 0; i < item->bes_huawei_compet_bucket_size(); ++i) {
                    adcpm_left = item->bes_huawei_compet_bucket(i).left_adcpm();
                    adcpm_right = item->bes_huawei_compet_bucket(i).right_adcpm();
                    int32_t deviceid_pv_limit = item->bes_huawei_compet_bucket(i).bes_deviceid_pv();
                    if (deviceid_pv_limit == -2 || deviceid_pv <= deviceid_pv_limit) { 
                        if (cur_adcpm >= adcpm_left && cur_adcpm < adcpm_right) {
                            max_ratio = item->bes_huawei_compet_bucket(i).max_ratio();
                            bagging_price = item->bes_huawei_compet_bucket(i).bagging_price();
                            bagging_adcpm = item->bes_huawei_compet_bucket(i).bagging_adcpm();
                            break;
                        }
                    }
                }
                return true;
                })
        ){
            if (cur_adcpm == 0) return 0;
            float sug_adcpm_ratio = sug_bid_price * 1e3 / cur_adcpm;
            if (sug_adcpm_ratio < 1e-6 || bagging_price < 1e-6 || bagging_adcpm < 1e-6) {
                return 0;
            }
            float increase_ratio_r = std::min(max_ratio, sug_adcpm_ratio);
            if (increase_ratio_r <= 1.0) {
                continue;
            }
            float bagging_ratio = bagging_price * bagging_adcpm;
            float increase_price_ratio = bagging_price;
            float increase_adcpm_ratio = bagging_adcpm;
            if (bagging_ratio > increase_ratio_r) {
                if (bagging_price >= increase_ratio_r) {
                    increase_price_ratio = increase_ratio_r;
                    increase_adcpm_ratio = 1.0;
                } else {
                    increase_price_ratio = bagging_price;
                    increase_adcpm_ratio = increase_ratio_r / increase_price_ratio;
                }
            }
            adv->bid *= increase_price_ratio;
            adv->ad_cpm_ratio *= increase_adcpm_ratio;

            CDEBUG_LOG("hit bes_huawei_compet_dict: cmatch[%u], app_sid[%s], user_id[%lu], adjust bid[%u].", cmatch, app_sid, user_id, adv->bid());
        }
    }
    return 0;
}

extern char BesTuUser_AdcpmDividBarrel_Dict[];
int bes_tu_user_adcpmdividbarrel_new(QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {

    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    ThreadData& td = TD(q_ctx);
    
    // get firm_accurate_search_mining global params
    std::set<uint32_t> accurate_mining_set;
    if (PD()->global_params_conf->has_firm_accurate_search_mining()) {
        const std::string& firm_accurate_search_mining = PD()->global_params_conf->firm_accurate_search_mining();
        parse_string_into_uint_set(firm_accurate_search_mining, accurate_mining_set);
    }
    
    //get app info
    aspreq_data_t& aspreq_data = td.aspreq_data;
    uint32_t cmatch = aspreq_data.cmatch[0];
    const char* app_sid = td.aspreq_data.chargelog[0].app_sid;
    const char* tu = aspreq_data.chargelog[0].tu;
    int deviceid_pv = td.bes_deviceid_pv;
    uint64_t pd_min_cpm = 1000 * aspreq_data.min_cpm;

    // advlist no null
    if (advlist->empty()) {
        CWARNING_LOG("advlist is empty");
        return 0;
    }

    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
        
        advt_data_t* adv = *iter;
        if (adv == NULL) {
            CWARNING_LOG("adv pointer is null");
            return -1;
        }
        
        //get adv info
        uint64_t user_id = (uint64_t)(adv->user_id);
        uint64_t unit_id = adv->unit_id;
        uint64_t cur_adcpm = 0;
        int64_t mining_type = adv->mining_type;
        std::set<uint32_t> mining_type_trigger_set(adv->mining_type_trigger_list.begin(), adv->mining_type_trigger_list.end());
        int high_level = -1;
        std::set<uint32_t> high_mining_set;
        high_mining_set.clear();
        std::set_intersection(mining_type_trigger_set.begin(), mining_type_trigger_set.end(),
                accurate_mining_set.begin(), accurate_mining_set.end(), std::inserter(high_mining_set,high_mining_set.begin()));
        high_level = high_mining_set.size();

        if(!calc_bes_virtual_adcpm(adv)) continue;
        cur_adcpm = adv->ad_cpm_virtual;
        adv->before_ee_adcpm = cur_adcpm;
        CDEBUG_LOG("before_ee_adcpm[%u] user_id[%u]", adv->before_ee_adcpm, user_id);
        adv->adcpm_divid_info.appendf("%lu_", cur_adcpm);
        
        if (g_switches_on(enable_only_before_ee_adcpm)) {
            CDEBUG_LOG("enable_only_before_ee_adcpm user_id[%u], before_ee_adcpm[%u], continue", user_id, adv->before_ee_adcpm);
            continue;
        }
        // prepare dict
        std::tuple<uint32_t, const char*, const char*, uint64_t, int64_t, int32_t> keys[] =
        {
            {cmatch, app_sid, tu, unit_id, mining_type, high_level},
            {cmatch, app_sid, tu, user_id, mining_type, high_level},
            {cmatch, app_sid, tu, unit_id, mining_type, -2},
            {cmatch, app_sid, tu, user_id, mining_type, -2},
        
            {cmatch, app_sid, tu, unit_id, -2, high_level},
            {cmatch, app_sid, tu, user_id, -2, high_level},
            {cmatch, app_sid, tu, unit_id, -2, -2},
            {cmatch, app_sid, tu, user_id, -2, -2},
        
            {cmatch, app_sid, "*", unit_id, mining_type, high_level},
            {cmatch, app_sid, "*", user_id, mining_type, high_level},
            {cmatch, app_sid, "*", unit_id, mining_type, -2},
            {cmatch, app_sid, "*", user_id, mining_type, -2},
        
            {cmatch, app_sid, "*", unit_id, -2, high_level},
            {cmatch, app_sid, "*", user_id, -2, high_level},
            {cmatch, app_sid, "*", unit_id, -2, -2},
            {cmatch, app_sid, "*", user_id, -2, -2},
        
            {cmatch, app_sid, tu, 0, mining_type, high_level},
            {cmatch, app_sid, tu, 0, mining_type, -2},
            {cmatch, app_sid, tu, 0, -2, high_level},
            {cmatch, app_sid, tu, 0, -2, -2},
            {cmatch, app_sid, "*", 0, mining_type, high_level},
            {cmatch, app_sid, "*", 0, mining_type, -2},
            {cmatch, app_sid, "*", 0, -2, high_level},
            {cmatch, app_sid, "*", 0, -2, -2},
        };
        
        //get dict info
        float divid_adcpm_ratio = 1;
        float divid_bid_ratio = 1;
        if (BesTuUserAdcpmDividBarrelDict::seek_any(keys, [&](const auto* item) {
                for (size_t i = 0; i < item->adcpm_divid_info_size(); i++) {
                    uint64_t adcpm_left = item->adcpm_divid_info(i).left_adcpm();
                    uint64_t adcpm_right = item->adcpm_divid_info(i).right_adcpm();
                    int32_t deviceid_pv_limit = item->adcpm_divid_info(i).deviceid_pv();
                    
                    if (deviceid_pv_limit == -2 || deviceid_pv <= deviceid_pv_limit) {
                        if (cur_adcpm >= adcpm_left && cur_adcpm < adcpm_right) {
                            divid_adcpm_ratio = item->adcpm_divid_info(i).adcpm_ratio();
                            divid_bid_ratio = item->adcpm_divid_info(i).price_ratio();
                            adv->adcpm_divid_info.appendf("%lu_%lu_%d", adcpm_left, adcpm_right, deviceid_pv);
                            break;
                        }
                    }
                }
                return true;
        }))   {
            if (divid_adcpm_ratio < 1e-6 || divid_bid_ratio < 1e-6) return 0;

            if (g_switches_on(enable_bes_adcpm_divid_v3)) {
                uint64_t pd_cur_cpm = adv->before_ee_adcpm * divid_adcpm_ratio * divid_bid_ratio;
                float degrade_ratio = 1.0;
				if ((td.bes_adcpm_flow_type == BES_PD_FLOW) && (pd_min_cpm > 0)) {
                    if(adv->before_ee_adcpm < pd_min_cpm && pd_cur_cpm > pd_min_cpm) {
                        degrade_ratio = sqrt(float(pd_min_cpm + 1000) / float(pd_cur_cpm));
						divid_adcpm_ratio *= degrade_ratio;
                        divid_bid_ratio *= degrade_ratio;
                        CDEBUG_LOG("degrade_ratio[%.2f] pd_cur_cpm[%lu], pd_min_cpm[%lu]", 
                                degrade_ratio, pd_cur_cpm, pd_min_cpm);
                    } else {
                        divid_adcpm_ratio = 1.0;
                        divid_bid_ratio = 1.0;
                    }
                }
                adv->adcpm_divid_info.appendf("_%2f_%lu", degrade_ratio, pd_cur_cpm);
            }
            
            adv->adcpm_divid_info.appendf("_%.2f_%lu_%.2f_%.2f", adv->ad_cpm_ratio(), adv->bid(), divid_adcpm_ratio, divid_bid_ratio);
            adv->ad_cpm_ratio *= divid_adcpm_ratio;
            if(g_switches_on(enable_bes_adcpm_divid_v3)) {
                adv->bid = std::ceil(adv->bid * divid_bid_ratio);
            } else {
                adv->bid *= divid_bid_ratio;
            }
			
			CDEBUG_LOG("cmatch[%u] app_sid[%s] tu[%s] mining_type[%ld] deviceid_pv[%ld] "
			"high_level[%d] divid_adcpm_ratio[%.2f] adcpm_ratio[%.2f] bid_ratio[%.2f] bid[%lu]", 
                    cmatch, app_sid, tu, mining_type, deviceid_pv, high_level, divid_adcpm_ratio, 
                    adv->ad_cpm_ratio(), divid_bid_ratio, adv->bid());
            adv->adcpm_divid_info.appendf("_%.2f_%lu_%lu", adv->ad_cpm_ratio(), adv->bid(), adv->ad_cpm);
        }
    }

    return 0;
}

char ADJUST_BID_WITH_BUK[] = "adjust_bid_with_buk";
int adjust_bid_by_q_buk(QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    
    CHECK_STAT((q_ctx != nullptr && advlist != nullptr && params != nullptr),
            -1, "q_ctx or advlist or params is null");
    ThreadData& td = TD(q_ctx);

    uint32_t MAX_BUK_SIZE = 20; // 最多20个分桶

    aspreq_data_t& aspreq_data = td.aspreq_data;
    uint32_t cmatch = aspreq_data.cmatch[0];
    const char* app_sid = td.aspreq_data.chargelog[0].app_sid;
    const char* tu = aspreq_data.chargelog[0].tu;
        
    for (auto *adv: *advlist) {
        if (adv == nullptr) {
            continue;
        }
        const feed::feedas::new_dict::z::AdjustBidWithBuk::V* res_ptr = nullptr;

        std::tuple<uint32_t, const char*, const char*, uint32_t> keys[] = {
            {cmatch, app_sid, tu, adv->user_id},
            {cmatch, app_sid, "*", adv->user_id},
            {cmatch, "*", "*", adv->user_id},
        };
        AdjustBidWithBuk::seek_any(keys, [&](const auto* item) {
            res_ptr = item;
            return true;
        });

        CDEBUG_LOG("before AdjustBidWithBuk, userid[%u] bid[%u]", adv->user_id, adv->bid());

        if (res_ptr != nullptr) {
            uint32_t mode = res_ptr->mode();
            uint32_t left = 0;
            uint32_t right = min(MAX_BUK_SIZE, res_ptr->roiq_buks_size());

            // 二分查找第一个大于adv->roiq的桶
            while (left < right) {
                uint32_t mid = (left + right) / 2;
                if (res_ptr->roiq_buks(mid).roiq() <= adv->roiq) {
                    left = mid + 1;
                } else {
                    right = mid;
                }
            }

            CDEBUG_LOG("first buk[%u]", left);
            
            if (left > 0) {
                if (mode == ROIQ_BUK_REPLACE) {
                    adv->bid = res_ptr->roiq_buks(left - 1).bid();
                } else if (mode == ROIQ_BUK_MAX) {  
                    if (g_switches_on(whole_log_v4_remove_static_cast)) {
                        if (adv->bid <= res_ptr->roiq_buks(left - 1).bid()) {
                            adv->bid = res_ptr->roiq_buks(left - 1).bid();
                        }
                    } else {
                        adv->bid = max(res_ptr->roiq_buks(left - 1).bid(), adv->bid);
                    }
                }

                adv->minbid = max(1, min(adv->bid, adv->minbid));
            }
        }

        CDEBUG_LOG("after AdjustBidWithBuk, userid[%u] bid[%u]", adv->user_id, adv->bid());
    }

    return 0;
}

int bes_media_accelerate_coldboost_plugin_new(QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {

    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    uint32_t cmatch = aspreq_data.cmatch[0];
    const char* app_sid = td.aspreq_data.chargelog[0].app_sid;
    const char* tu = aspreq_data.chargelog[0].tu;
    
    if (advlist->empty()) {
        CDEBUG_LOG("besas: advlist is empty");
        return 0;
    }

    std::tuple<uint32_t, const char*, const char*> keys[] = {
        {cmatch, app_sid, tu},
        {cmatch, app_sid, "*"},
    };

    const feed::feedas::new_dict::z::BesMediaAccelerateFlowControlDict::V* res_ptr = nullptr;
    if (g_switches_on(bes_media_accelerate_coldboost_bucket)) {
        BesMediaAccelerateFlowControlDict::seek_any(keys, [&](const auto* item) {
            res_ptr = item;
            return true;
        });
    }
    float flow_control_ratio = res_ptr == nullptr ? 0 : res_ptr->flow_control_ratio();
    float flow_control_bucket_ratio = res_ptr == nullptr ? 0 : res_ptr->flow_control_ratio();
    float random = 0.5;

    if (g_switches_on(bes_media_accelerate_coldboost_bucket) 
        && td.bes_adcpm_flow_type != BES_BIDDING_FLOW && res_ptr != nullptr) {
            CDEBUG_LOG("besas: cmatch[%u] appsid[%s] tu[%s] find flow_control_ratio[%.2f] flow_control_bucket_ratio[%.2f]",
                cmatch, app_sid, tu, flow_control_ratio, flow_control_bucket_ratio);
            std::srand(unsigned(std::time(0)));
            random = std::rand() % 1000 / 1000.0f;
            if (FLAGS_bda_test) random = 0.5;
            // flow_control_ratio logic move to last
    } else {
        return 0;
    }

    uint32_t accelerate_asn = 1; // aim at adv set target cpm
    if (aspreq_data.src_num > 0 && aspreq_data.as_truncate_num > 0) {
        accelerate_asn = min(aspreq_data.as_truncate_num, (uint32_t)aspreq_data.req_num[0]);
        CDEBUG_LOG("besas: accelerate_asn[%u], req_num[%u] as_truncate_num[%u]",
            accelerate_asn, aspreq_data.req_num[0], aspreq_data.as_truncate_num);
    }

    uint32_t accelerate_i = 0;
    uint32_t idx = 0;
    for (iterator iter = advlist->begin(); iter != advlist->end() && accelerate_i < accelerate_asn; ++iter, ++idx) {
        advt_data_t* adv = *iter;
        if (adv == NULL) {
            CWARNING_LOG("adv pointer is null");
            return -1;
        }
        uint64_t min_cpm = 1000 * aspreq_data.min_cpm;
        uint64_t entity_id_new = adv->entity_id_new;
        uint32_t user_id = adv->user_id;
        uint32_t trans_type = adv->trans_type;
        int64_t mining_type = adv->mining_type;
        uint64_t cur_adcpm = 0;
        if(!calc_bes_virtual_adcpm(adv)) continue;
        cur_adcpm = adv->ad_cpm_virtual;
        uint32_t roiq = adv->roiq;

        std::tuple<uint32_t, const char*, const char*, uint32_t, int32_t, uint64_t, uint32_t> keys[] = {
            {cmatch, app_sid, tu, trans_type, mining_type, entity_id_new, 0},
            {cmatch, app_sid, tu, trans_type, mining_type, 0, user_id},
            {cmatch, app_sid, tu, trans_type, mining_type, 0, 0},

            {cmatch, app_sid, tu, trans_type, -1, entity_id_new, 0},
            {cmatch, app_sid, tu, trans_type, -1, 0, user_id},
            {cmatch, app_sid, tu, trans_type, -1, 0, 0},

            {cmatch, app_sid, tu, 0, mining_type, entity_id_new, 0},
            {cmatch, app_sid, tu, 0, mining_type, 0, user_id},
            {cmatch, app_sid, tu, 0, mining_type, 0, 0},

            {cmatch, app_sid, tu, 0, -1, entity_id_new, 0},
            {cmatch, app_sid, tu, 0, -1, 0, user_id},
            {cmatch, app_sid, tu, 0, -1, 0, 0},

            {cmatch, app_sid, "*", trans_type, mining_type, entity_id_new, 0},
            {cmatch, app_sid, "*", trans_type, mining_type, 0, user_id},
            {cmatch, app_sid, "*", trans_type, mining_type, 0, 0},

            {cmatch, app_sid, "*", trans_type, -1, entity_id_new, 0},
            {cmatch, app_sid, "*", trans_type, -1, 0, user_id},
            {cmatch, app_sid, "*", trans_type, -1, 0, 0},

            {cmatch, app_sid, "*", 0, mining_type, entity_id_new, 0},
            {cmatch, app_sid, "*", 0, mining_type, 0, user_id},
            {cmatch, app_sid, "*", 0, mining_type, 0, 0},

            {cmatch, app_sid, "*", 0, -1, entity_id_new, 0},
            {cmatch, app_sid, "*", 0, -1, 0, user_id},
            {cmatch, app_sid, "*", 0, -1, 0, 0},
            
        };

        uint64_t target_cpm = 0;
        float upper_limit = 3.0;

        uint64_t bucket_left = 0;
        uint64_t bucket_right = 0;
        uint32_t bucket_type = 0;
        bool hit_bucket = false;

        const feed::feedas::new_dict::z::BesMediaAccelerateColdboostBucketDict::V* res_ptr = nullptr;
        BesMediaAccelerateColdboostBucketDict::seek_any(keys, [&](const auto* item) {
            res_ptr = item;
            return true;
        });

        if (random <= flow_control_bucket_ratio && res_ptr != nullptr) {
            upper_limit = res_ptr->upper_limit();
            bucket_type = res_ptr->bucket_type();
            for (size_t i = 0; i < res_ptr->bucket_target_cpm_size(); i++) {
                bucket_left = res_ptr->bucket_target_cpm(i).bucket_left();
                bucket_right = res_ptr->bucket_target_cpm(i).bucket_right();
                if (bucket_type == ADCPM_BUCKET_TYPE &&
                    cur_adcpm >= bucket_left * 1000 && cur_adcpm < bucket_right * 1000) {
                    target_cpm = res_ptr->bucket_target_cpm(i).target_cpm();
                    hit_bucket = true;
                    break;
                } else if (bucket_type == ROIQ_BUCKET_TYPE &&
                    roiq >= bucket_left && roiq < bucket_right) {
                    target_cpm = res_ptr->bucket_target_cpm(i).target_cpm();
                    hit_bucket = true;
                    break;
                } 
            }
            CDEBUG_LOG("besas: hit bucket dict and flow_control_bucket_ratio part");
            adv->accelerate_type = hit_bucket ? ACCELERATE_COLDBOOST_BUCKET : ACCELERATE_COLDBOOST_NONE;
            if (!hit_bucket) continue;
            CDEBUG_LOG("besas: cmatch[%u] appsid[%s] tu[%s] trans_type[%u] mining_type[%ld] " \
                "entity_id_new[%lu] user_id[%u] find adcpm_bucket_dict " \
                "bucket_left[%lu] bucket_right[%lu] target_cpm[%lu] upper_limit[%.2f] bucket_type[%u] " \
                "adv->accelerate_type[%u]",
                cmatch, app_sid, tu, trans_type, mining_type, entity_id_new, user_id,
                bucket_left, bucket_right, target_cpm, upper_limit, bucket_type, adv->accelerate_type);    
        } else if (random > flow_control_bucket_ratio && res_ptr != nullptr) {
            adv->accelerate_type = ACCELERATE_COLDBOOST_NONE;
            CDEBUG_LOG("besas: hit bucket dict, but not flow_control_bucket_ratio part, adv->accelerate_type[%u]",
                adv->accelerate_type);
            continue;
        } else if (random <= flow_control_ratio && 
            BesMediaAccelerateColdboostDict::seek_any(keys, [&](const auto* item){
            target_cpm = item->target_cpm();
            upper_limit = item->upper_limit();
            adv->accelerate_type = ACCELERATE_COLDBOOST_NO_BUCKET;
            return true;})) {
            CDEBUG_LOG("besas: hit no bucket dict and flow_control_ratio part");
            CDEBUG_LOG("besas: cmatch[%u] appsid[%s] tu[%s] trans_type[%u] mining_type[%ld] entity_id_new[%lu] user_id[%u] find dict" \
                    " target_cpm[%u] upper_limit[%.2f] adv->accelerate_type[%u]",
                    cmatch, app_sid, tu, trans_type, mining_type, entity_id_new, user_id, target_cpm, upper_limit, adv->accelerate_type);
        } else {
            adv->accelerate_type = ACCELERATE_COLDBOOST_NONE;
            CDEBUG_LOG("besas: no bucket dict not find or random > flow_control_ratio, adv->accelerate_type[%u]",
                adv->accelerate_type);
            continue;
        }

        // case 1: target_cpm = 0 && cur_adcpm < min_cpm, boost_2_mincpm, accrelate_i not add
        // case 2: target_cpm != 0 && cur_adcpm < max(min_cpm, target_cpm), boost_2_max, accrelate_i + 1

        bool accelerate_flag = false;
        if (target_cpm > 0 && target_cpm * 1000 > min_cpm) {
            CDEBUG_LOG("besas: set target_cpm[%u] > min_cpm[%u], need accelerate",
                target_cpm * 1000, min_cpm);
            min_cpm = target_cpm * 1000;
            accelerate_flag = true;
        }

        float degrade_ratio = 1.0;
        if (0 < cur_adcpm && cur_adcpm < min_cpm) {
            degrade_ratio = float(min_cpm + 1000 - accelerate_i * 100 - idx * 10) / float(cur_adcpm); // support adv adcpm diff
            degrade_ratio = std::min(degrade_ratio, upper_limit);
            adv->bid = std::ceil(adv->bid * degrade_ratio);        
            CDEBUG_LOG("besas: adv bid_type[%u] ocpm_level[%u] charge_mode[%u] bid[%u]",
                adv->bid_type, adv->ocpm_level, adv->charge_mode, adv->bid());

            CDEBUG_LOG("cmatch[%u] app_sid[%s] tu[%s] user_id[%u]" \
                " degrade_ratio[%.2f] adcpm_ratio[%.2f] adcpm[%u]",
                cmatch, app_sid, tu, user_id, degrade_ratio, adv->ad_cpm_ratio(), adv->ad_cpm_virtual);
            if (accelerate_flag) {
                accelerate_i += 1;
                CDEBUG_LOG("besas: accelerate_flag[%u] accelerate_i[%u]", accelerate_flag, accelerate_i);
            }
        }
    }
    return 0;
}

REGISTER_PLUGIN_FUNCTION(roiq_smart_bid)
REGISTER_PLUGIN_FUNCTION(user_smart_bid)
REGISTER_PLUGIN_FUNCTION(bes_ocpc_shallow_bid)
REGISTER_PLUGIN_FUNCTION(bes_ocpc_iaa_remain_bid)
REGISTER_PLUGIN_FUNCTION(ocpc_bid)
REGISTER_PLUGIN_FUNCTION(ocpc_smart_bid)
REGISTER_PLUGIN_FUNCTION(bes_smart_bid)
REGISTER_PLUGIN_FUNCTION(besroiq_smart_bid)
REGISTER_PLUGIN_FUNCTION(convq_smart_bid)
REGISTER_PLUGIN_FUNCTION(anti_virtual_bid)
REGISTER_PLUGIN_FUNCTION(ocpc_deeproiq_bid)
REGISTER_PLUGIN_FUNCTION(bes_user_adjust_bid)
REGISTER_PLUGIN_FUNCTION(ocpc_deep_obid_pk)
REGISTER_PLUGIN_FUNCTION(bes_ocpc_deep_obid)
REGISTER_PLUGIN_FUNCTION(bes_remain_adjust_bid)
REGISTER_PLUGIN_FUNCTION(bes_antiq_adjust_bid)
REGISTER_PLUGIN_FUNCTION(bes_vvq_adjust_bid)
REGISTER_PLUGIN_FUNCTION(calc_base_bid)
REGISTER_PLUGIN_FUNCTION(base_bid_adjust)
REGISTER_PLUGIN_FUNCTION(src_antou_plan_adjust_bid)
REGISTER_PLUGIN_FUNCTION(set_rrate_bid)
REGISTER_PLUGIN_FUNCTION(preconvq_bid_ratio)
REGISTER_PLUGIN_FUNCTION(assistq_ecpc_bid_ratio)
REGISTER_PLUGIN_FUNCTION(grade_assist_ecpc_bid_adjust)
REGISTER_PLUGIN_FUNCTION(ctrq_ecpc_bid_adjust)
REGISTER_PLUGIN_FUNCTION(reshow_adv_bid_adjust)
REGISTER_PLUGIN_FUNCTION(feedpayq_bid_ratio)
REGISTER_PLUGIN_FUNCTION(bes_feedpayq_bucket_bid_ratio)
REGISTER_PLUGIN_FUNCTION(video_ratio_mul_to_plus)
REGISTER_PLUGIN_FUNCTION(bes_assistq_bid_ratio)
REGISTER_PLUGIN_FUNCTION(bid_ratio_by_assistq)
REGISTER_PLUGIN_FUNCTION(liveroiq_bid_ratio)
REGISTER_PLUGIN_FUNCTION(bes_trade_tu_bid_ratio)
REGISTER_PLUGIN_FUNCTION(bes_boost_transfer)
REGISTER_PLUGIN_FUNCTION(adjust_bid_by_user_type)
REGISTER_PLUGIN_FUNCTION(ecom_prod_price_bid_ratio)
REGISTER_PLUGIN_FUNCTION(limit_bid)
REGISTER_PLUGIN_FUNCTION(bes_trunc_bid_by_bound)
REGISTER_PLUGIN_FUNCTION(bes_trade_bid_trunc)
REGISTER_PLUGIN_FUNCTION(bes_trunc_bid_by_bidtype)
REGISTER_PLUGIN_FUNCTION(feed_bid_ratio_by_assistq)
REGISTER_PLUGIN_FUNCTION(bes_boost_bid_support)
REGISTER_PLUGIN_FUNCTION(appsid_crowd_bid_support)
REGISTER_PLUGIN_FUNCTION(adjust_bid_by_age)
REGISTER_PLUGIN_FUNCTION(adjust_bid_by_region)
REGISTER_PLUGIN_FUNCTION(adjust_bid_by_region_operator)
REGISTER_PLUGIN_FUNCTION(program_idea_bid_support)
REGISTER_PLUGIN_FUNCTION(iap_vote_bid_support)
REGISTER_PLUGIN_FUNCTION(bes_ocpc_bid_ratio_support)
REGISTER_PLUGIN_FUNCTION(bes_bid_trunc)
REGISTER_PLUGIN_FUNCTION(bes_pv_brush_adpcm_bid_ratio)
REGISTER_PLUGIN_FUNCTION(bes_ov_compet_boost)
REGISTER_PLUGIN_FUNCTION(bes_huawei_compet_boost)
REGISTER_PLUGIN_FUNCTION(bes_tu_user_adcpmdividbarrel_new)
REGISTER_PLUGIN_FUNCTION(bes_media_accelerate_coldboost_plugin_new)
REGISTER_PLUGIN_FUNCTION(bes_bid_exit)
REGISTER_PLUGIN_FUNCTION(adjust_bid_by_q_buk)
REGISTER_PLUGIN_FUNCTION(bes_iaa_freq_crowd_adjust)

} // namespace feedas
} // namespace
