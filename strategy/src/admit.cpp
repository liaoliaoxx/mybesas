#include "admit.h"
#include "feedas_defines.h"
#include "strategy_process_module.h"
#include "time.h"
#include "feedas_gflags.h"
#include "feedas_debugpf_api.h"
#include "feedas_ubmonitor.h"
#include <math.h>
#include <xbuiltin/DictV2.h>
#include "data_prepare.h"
#include "feedas_dict.h"

/*

开发前请认真阅读规范

详细规范请参考：http://wiki.baidu.com/pages/viewpage.action?pageId=898206740
详细规范请参考：http://wiki.baidu.com/pages/viewpage.action?pageId=898206740
详细规范请参考：http://wiki.baidu.com/pages/viewpage.action?pageId=898206740
*/
namespace feed {
namespace feedas {
using im::remix::QueryContext;

int set_entity_info(
        QueryContext* q_ctx,
        const PluginParams* params,
        iterator& iter) {
    advt_data_t* adv = *iter;
    CHECK_STAT((adv != NULL), -1, "adv is null");
    auto* res_ptr = NewUserEntityDict::seek(adv->user_id);
    if (res_ptr) {
        adv->entity_id = res_ptr->entity_id();  
        CDEBUG_LOG("userid[%u], entity_id[%u]", adv->user_id, adv->entity_id);
    }  
    return 0;
}

//插件
//查询各个维度的黑名单字典，如果广告在黑名单字典中，则记录下对应的过滤状态，之后根据过滤状态过滤广告
char SRC_USER_BLACKLIST_DICT[] = "src_user_blacklist";
char SRC_ENTITY_BLACKLIST_DICT[] = "src_entity_blacklist";
char SRC_IDEA_BLACKLIST[] = "src_idea_blacklist";
char SRC_WINFO_BLACKLIST[] = "src_winfo_blacklist";
char SRC_PLAN_BLACKLIST[] = "src_plan_blacklist";
char SRC_TRADE2_BLACKLIST[] = "src_trade2_blacklist";
char BES_APPSID_ENTITY_BLACKLIST_DICT[] = "bes_appsid_entity_blacklist_dict";
char BES_TU_IDEA_FINAL_WHITELIST[] = "bes_tu_idea_final_whitelist";
int set_blacklist_status(
        QueryContext* q_ctx,
        iterator& iter) {
    advt_data_t* adv = *iter;
    CHECK_STAT((adv != NULL), -1, "adv is null");
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    int src_id = TD(q_ctx).aspreq_data.src_id[0];
    const char* app_sid = TD(q_ctx).aspreq_data.chargelog[0].app_sid;
    const char* tu = TD(q_ctx).aspreq_data.chargelog[0].tu;
    // search trade1, trade2, trade3
    get_adv_user_trade(q_ctx, adv);
    // search blacklist_status
    if (SrcTrade2BlackList::seek(src_id, adv->trade2) != NULL) {  // trade2 blacklisti
        adv->blacklist_status |= TRADE2_BL_STATUS;
        return 0;
    }
    if (SrcEntityBlackList::seek(src_id, adv->entity_id) != NULL) { // entity_id blacklist
        adv->blacklist_status |= ENTITY_BL_STATUS;
    } else if (g_switches_on(bes_appsid_entityid_filter) && 
            BesAppsidEntityBlacklistDict::seek(app_sid, ENTITY_DIM, adv->entity_id_new) != NULL ||
            BesAppsidEntityBlacklistDict::seek(app_sid, USER_DIM, adv->user_id) != NULL ) {
        adv->blacklist_status |= ENTITY_BL_STATUS;
        CDEBUG_LOG("feedas: appsid[%s] entityid[%u] user_id[%u] hit blacklist",
            app_sid, adv->entity_id_new, adv->user_id);
    } else if (SrcUserBlackList::seek(src_id, adv->user_id) != NULL) {  // user_id blacklist
        adv->blacklist_status |= USER_BL_STATUS; 
    } else if (SrcPlanBlackList::seek(src_id, adv->plan_id) != NULL) {  // plan_id blacklist
        adv->blacklist_status |= PLAN_BL_STATUS; 
    } else if (SrcIdeaBlackList::seek(src_id, adv->idea_id) != NULL) {  // idea_id blacklist
        adv->blacklist_status |= IDEA_BL_STATUS;
    } else if (g_switches_on(enable_bes_tu_idea_final_whitelist) &&
                BesTuIdeaFinalWhitelist::seek(tu, 0) != NULL &&
                BesTuIdeaFinalWhitelist::seek(tu, adv->idea_id) == NULL) {
        adv->blacklist_status |= IDEA_BL_STATUS;
        CDEBUG_LOG("tu[%s] idea_id[%lu] need precheck but not in whitelist",
                            tu, adv->idea_id);
    } else if (g_switches_on(enable_bes_appsid_idea_final_whitelist) &&
                BesTuIdeaFinalWhitelist::seek(app_sid, 0) != NULL &&
                BesTuIdeaFinalWhitelist::seek(app_sid, adv->idea_id) == NULL) {
        adv->blacklist_status |= IDEA_BL_STATUS;
        CDEBUG_LOG("app_sid[%s] idea_id[%lu] need precheck but not in whitelist",
                            app_sid, adv->idea_id);
    } else if (SrcWinfoBlackList::seek(src_id, adv->winfo_id) != NULL) {  // winfo_id blacklist
        adv->blacklist_status |= WINFO_BL_STATUS;
    } else if (g_switches_on(cheat_user_punish) && adv->is_cheat) {
        adv->blacklist_status |= CHEAT_BL_STATUS;
    } else if (g_switches_on(suspect_user_punish) && adv->is_hit_suspect_punish) {
        adv->blacklist_status |= SUSPECT_PUNISH_STATUS; 
    }

    CDEBUG_LOG("adv[%lu] search blacklist_status[%d]  ", adv->idea_id, adv->blacklist_status);
    return 0;
}

bool cpm_compare_by_bsq(advt_data_t* const & left, advt_data_t* const & right) {

    uint64_t l_cpm = left->cpm_transfer;
    uint64_t r_cpm = right->cpm_transfer;
    if (l_cpm != r_cpm) {
        CDEBUG_LOG("left adv[%lu] cpm_transfer[%lu] and right adv[%lu] "
                "cpm_transfer[%lu]", left->idea_id, l_cpm, right->idea_id, r_cpm);
        return l_cpm > r_cpm;
    }
    return left->idea_id < right->idea_id;   
}

//对proxy和rta返回的广告做整体cpm pk
int advlist_truncate_before_asq(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {

    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    CHECK_STAT((params != NULL), -1, "params is null");
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");

    // 广告队列整体排序
    advlist->sort(cpm_compare_by_bsq);
    uint32_t adv_limit = params->adv_limit_before_asq();
    uint32_t adv_num = 0;
    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        advt_data_t* adv = *iter;
        if (!adv) {
            ++iter;
            continue;
        }
        // 跳过GD\闪投广告
        uint32_t adv_type = adv->ad_type;
        if (adv_type == PA_CAMPAIGN_AD_TYPE
                || adv_type == PA_PRODUCT_AD_TYPE
                || adv_type == GD_PRODUCT_AD_TYPE
                || adv_type == STORE_PRODUCT_AD_TYPE
                || adv_type == PA_ECOMMENCE_STORE_CREATIVE_AD_TYPE
                || adv_type == PA_ECOMMENCE_STORE_PRODUCT_AD_TYPE) {
            CDEBUG_LOG("idea[%llu] adv_type[%lu] is not feed adv, dont need advlist_truncate_before_asq",
                    adv->idea_id, adv_type);
            iter++;
            continue;
        }
        adv_num++;
        if (adv_num > adv_limit) {
            CDEBUG_LOG("idea[%llu] is filtered by advlist_truncate_before_asq", adv->idea_id);
            RECORD_ADV_MONITOR(q_ctx, adv, TRUNCATE_BY_BSQ_FLT_NUM, -1);
            iter = advlist->delete_adv(iter, TRUNCATE_BY_BSQ_FLT_NUM);
        } else {
            iter++;
        }
    }
    return 0;
}

char BES_USERID_MOBILE_BLACKLIST_DICT[] = "bes_userid_mobile_blacklist_dict";   
//查询对应的黑名单看广告是否在黑名单里，如果在则过滤相应的广告，黑名单有多个维度，比如二级行业(trade2)，广告主id(user_id)，广告创意(idea_id)等
int blacklist_status_admit(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    if (!g_switches_on(blacklist_status_admit_on)){
        return 0;
    }
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    CHECK_STAT((params != NULL), -1, "params is null");
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");

    //系统机型
    const char* mobile_model = TD(q_ctx).aspreq_data.mobile_model;

    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        advt_data_t* adv = *iter;
        if (!adv){
            ++iter;
            continue;
        }

        if (g_switches_on(bes_userid_mobile_blacklist)) {
            if (BesUseridMobileBlacklistDict::seek(adv->user_id, mobile_model) != NULL) {
                CDEBUG_LOG("adv[%llu] mobile_model[%s] is filtered by bes_userid_mobile_blacklist", 
                    adv->user_id, mobile_model);
                RECORD_ADV_MONITOR(q_ctx, adv, USERID_MOBILE_BL_FLT_NUM, -1);
                iter = advlist->delete_adv(iter, USERID_MOBILE_BL_FLT_NUM);
                continue;
            }
        }

        if (params->is_set_entity_info()) {
            set_entity_info(q_ctx, params, iter);
        }
        set_blacklist_status(q_ctx, iter);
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

//插件
//敏感内容屏蔽特定行业广告
//目前手百详情页已支持针对敏感内容进行作者id、文章id、一二级分类、关键词、置顶等维度的广告屏蔽（不出广告），但是还有部分相对比较敏感的内容，需要屏蔽某些特定行业的广告，比如外交相关资讯屏蔽移民广告
//拿到当前广告的二级行业id，判断是否在afd下发的二级行业id黑名单列表，命中则过滤掉当前广告
int trade2_block_admit(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level){
    if (!g_switches_on(trade2_block_admit_on)){
        return 0;
    }
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    CHECK_STAT((params != NULL), -1, "params is null");
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    std::vector<uint32_t> &trade2_block_list = TD(q_ctx).aspreq_data.trade2_block_list;
    if (trade2_block_list.empty()) {
        CDEBUG_LOG("trade2_block_list is empty, no need filter");
        return 0;
    }
    std::set<uint32_t> trade2_block_set;
    for (int i = 0; i < trade2_block_list.size(); ++i) {
        trade2_block_set.insert(trade2_block_list[i]);
    }
    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        advt_data_t* adv = *iter;
        if (!adv){
            ++iter;
            continue;
        }
        // search trade1, trade2, trade3
        get_adv_user_trade(q_ctx, adv);
        if (trade2_block_set.find(adv->trade2) != trade2_block_set.end()) {
            CDEBUG_LOG("filter adv[%lu] for trade2[%u]", 
                    adv->idea_id, adv->trade2);
            RECORD_ADV_MONITOR(q_ctx, adv, TRADE2_BLOCK_FLT_NUM, -1);
            iter = advlist->delete_adv(iter, TRADE2_BLOCK_FLT_NUM);
        } else {
            iter++;
        }
    }
    
    return 0;
}

//通过(idea_id，unit_key等)和common_key联合组成key查询roi_filter字典，如果命中则设置对应状态
char ROI_FILTER[] = "roi_filter";
int set_roi_status(
        QueryContext* q_ctx,
        const PluginParams* params,
        iterator& iter) {
    advt_data_t* adv = *iter;
    CHECK_STAT((adv != NULL), -1, "adv is null");
    CHECK_STAT((params != NULL), -1, "params is null");
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");

    int src_id = TD(q_ctx).aspreq_data.src_id[0];
    int age_id = (TD(q_ctx).new_age_id != 0) ? TD(q_ctx).new_age_id : UPIN_DT(q_ctx).age_id;
    uint32_t filter_tag = params->filter_tag();
    
    bsl::string common_key, idea_key, unit_key, plan_key, user_key;
    common_key.setf("%d-%d-%d-%d-%d-%d", 
            src_id, age_id, UPIN_DT(q_ctx).gender_id, TD(q_ctx).aspreq_data.os_id, 
            TD(q_ctx).aspreq_data.nettype, filter_tag);

    idea_key.setf("%lu-%s", adv->idea_id, common_key.c_str());
    unit_key.setf("%lu-%s", adv->unit_id, common_key.c_str());
    plan_key.setf("%lu-%s", adv->plan_id, common_key.c_str());
    user_key.setf("%u-%s", adv->user_id, common_key.c_str());
    if (RoiFilter::seek(idea_key.c_str()) != NULL) {
        adv->roi_status |= IDEA_ROI_FLT_STATUS;
        CDEBUG_LOG("adv[%lu] roi_status[%u] idea_key[%s]", adv->idea_id, adv->roi_status, idea_key.c_str());
    } else if (RoiFilter::seek(unit_key.c_str()) != NULL) {
        adv->roi_status |= UNIT_ROI_FLT_STATUS;
        CDEBUG_LOG("adv[%lu] roi_status[%u] unit_key[%s]", adv->idea_id, adv->roi_status, unit_key.c_str());
    } else if (RoiFilter::seek(plan_key.c_str()) != NULL) {
        adv->roi_status |= PLAN_ROI_FLT_STATUS;
        CDEBUG_LOG("adv[%lu] roi_status[%u] plan_key[%s]", adv->idea_id, adv->roi_status, plan_key.c_str());
    } else if (RoiFilter::seek(user_key.c_str()) != NULL) {
        adv->roi_status |= USER_ROI_FLT_STATUS;
        CDEBUG_LOG("adv[%lu] roi_status[%u] user_key[%s]", adv->idea_id, adv->roi_status, user_key.c_str());
    }
    return 0;
}

//插件
//统计广告主的后验ROI情况，对转化较差的广告主进行过滤，如果支持加速投放，则跳过过滤
int roi_status_admit(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    if (!g_switches_on(roi_status_admit_on)){
        return 0;
    }
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    CHECK_STAT((params != NULL), -1, "params is null");
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    
    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        advt_data_t* adv = *iter;
        if (!adv){
            ++iter;
            continue;
        }
        set_roi_status(q_ctx, params, iter);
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

//判断channel_id是否在白名单里
bool is_channel_id_in_white_list(
        std::string channel_id,
        const PluginParams* params) {
    CHECK_STAT((params != NULL), -1, "params is null");
    std::string channel_id_list = params->channel_id_list();
    if (channel_id_list.empty()) {
        CDEBUG_LOG("channel_id_list is empty");
        return false;
    }
    CDEBUG_LOG("channel_id_list is [%s]", channel_id_list.c_str());

    for (base::StringSplitter s(channel_id_list.c_str(), ','); s; ++s) {
        std::string cur_str(s.field(), s.length());
        if (cur_str.compare(channel_id) == 0) {
            CDEBUG_LOG("channel_id[%s] hit the channel_id white list", channel_id.c_str());
            return true;
        } 
    }

    return false;
}

//查询黑白名单设置channel_id的状态
char CHANNEL_TRADE_BLACKLIST_DICT[] = "channel_trade_blacklist";
char CHANNEL_TRADE_WHITELIST_DICT[] = "channel_trade_whitelist";
int set_channel_trade_blacklist_state(
        QueryContext* q_ctx,
        const PluginParams* params,
        iterator& iter) {
    advt_data_t* adv = *iter;
    CHECK_STAT((adv != NULL), -1, "adv is null");
    CHECK_STAT((params != NULL), -1, "params is null");
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    
    get_adv_user_trade(q_ctx, adv); 
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    if (ChannelTradeBlackList::seek(aspreq_data.channel_id, adv->trade1) != NULL) {  //blacklist strategy
        adv->channel_trade_blk_status = 1; 
    }
    if (is_channel_id_in_white_list(aspreq_data.channel_id, params) &&
            ChannelTradeWhiteList::seek(aspreq_data.channel_id, adv->trade1) == NULL) {  //whitelist strategy
        CDEBUG_LOG("channel_id[%s] and trade1[%u] not hit the channel_id white list", 
                aspreq_data.channel_id, adv->trade1);
        adv->channel_trade_blk_status = 1;
    }
    return 0;
}

int vc_adv_user_click_control_admit(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    if (!g_switches_on(vc_adv_user_click_control)){
        CDEBUG_LOG("vc_adv_user_click_control is false");
        return 0;
    }
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    CHECK_STAT((params != NULL), -1, "params is null");
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    ThreadData& td = TD(q_ctx);

    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        advt_data_t* adv = *iter;
        if (!adv){ 
            ++iter;
            continue;
        }

        if (td.vc_upin_user_dedup_set.find(adv->user_id) != 
                td.vc_upin_user_dedup_set.end()) {
            RECORD_ADV_MONITOR(q_ctx, adv,VC_UPIN_USER_DEDUP_FLT_NUM, -1);
            CDEBUG_LOG("adv[%lu] is filtered by vc_adv_user_click_control_admit", adv->idea_id);
            iter = advlist->delete_adv(iter, VC_UPIN_USER_DEDUP_FLT_NUM);
        } else {
            iter++;
        }
    }

    return 0;
}

// 暗投客户主体+账户屏蔽
char ANTOU_ENTITY_FILTER_DICT[] = "antou_entity_filter_dict";
char ANTOU_USERID_FILTER_DICT[] = "antou_userid_filter_dict";
char ANTOU_MEDIA_ADV_FILTER_DICT[] = "antou_media_adv_filter_dict";
int antou_entity_userid_filter_admit(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    CHECK_STAT((params != NULL), -1, "params is null");
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    ThreadData& td = TD(q_ctx);

    uint32_t antou_type = PD()->global_params_conf->antou_ftype();
    const std::string& cmatch_id = std::to_string(td.aspreq_data.cmatch[0]);
    const std::string& app_sid_id = td.aspreq_data.chargelog[0].app_sid;

    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        advt_data_t* adv = *iter;
        if (!adv){
            ++iter;
            continue;
        }

        if(!g_switches_on(enable_antou_media_adv_filter)){
            if ((AntouEntityFilterDict::seek(adv->entity_id_new) != NULL) && 
                    ((adv->ad_lib_src & antou_type) > 0)) {
                CDEBUG_LOG("Entity[%lu] hit the AntouEntityFilterDict and ftype[%u] is filtered", 
                        adv->entity_id_new, adv->ad_lib_src);
                RECORD_ADV_MONITOR(q_ctx, adv, ANTOU_ENTITY_FLT_NUM, -1);
                iter = advlist->delete_adv(iter, ANTOU_ENTITY_FLT_NUM);
            } else if ((AntouUseridFilterDict::seek(static_cast<uint64_t>(adv->user_id)) != NULL) &&
                    ((adv->ad_lib_src & antou_type) > 0)) {
                CDEBUG_LOG("Userid[%lu] hit the AntouUseridFilterDict and ftype[%u] is filtered",
                        adv->user_id, adv->ad_lib_src);
                RECORD_ADV_MONITOR(q_ctx, adv, ANTOU_USERID_FLT_NUM, -1);
                iter = advlist->delete_adv(iter, ANTOU_USERID_FLT_NUM);
            } else {
                iter++;
            }
        }
        
        if (g_switches_on(enable_antou_media_adv_filter)){
            std::tuple<uint32_t, const char*, uint32_t, uint64_t> keys[] =
                {
                    {ANTOU_CMATCH_TRANS_TYPE_DIM, cmatch_id.c_str(), adv->ad_lib_src, adv->trans_type},
                    {ANTOU_CMATCH_ENTITY_DIM, cmatch_id.c_str(), adv->ad_lib_src, adv->entity_id_new},
                    {ANTOU_CMATCH_USERID_DIM, cmatch_id.c_str(), adv->ad_lib_src, adv->user_id},
                    {ANTOU_APPSID_TRANS_TYPE_DIM, app_sid_id.c_str(), adv->ad_lib_src, adv->trans_type},
                    {ANTOU_APPSID_ENTITY_DIM, app_sid_id.c_str(), adv->ad_lib_src, adv->entity_id_new},
                    {ANTOU_APPSID_USERID_DIM, app_sid_id.c_str(), adv->ad_lib_src, adv->user_id},
                };
            if (AntouMediaAdvFilterDict::seek_any(keys, [&](const auto* item) {
                    return true;
                    })
                ) {
                CDEBUG_LOG("cmatch[%s], app_sid[%s], ftype[%u], trans_type[%u], entity_id[%lu], user_id[%lu] is filtered",
                    cmatch_id.c_str(), app_sid_id.c_str(), adv->ad_lib_src, adv->trans_type, adv->entity_id_new, adv->user_id);
                RECORD_ADV_MONITOR(q_ctx, adv, ANTOU_MEDIA_ADV_FLT_NUM, -1);
                iter = advlist->delete_adv(iter, ANTOU_MEDIA_ADV_FLT_NUM);
            } else {
                CDEBUG_LOG("cmatch[%s], app_sid[%s], ftype[%u], trans_type[%u], entity_id[%lu], user_id[%lu] not hit AntouMediaAdvFilterDict",
                    cmatch_id.c_str(), app_sid_id.c_str(), adv->ad_lib_src, adv->trans_type, adv->entity_id_new, adv->user_id);
                iter++;
            }
        }
    }
    return 0;
}    

char FLOW_ADV_WHITELIST_DICT[] = "flow_adv_whitelist_dict";
int flow_adv_whitelist_admit(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    CDEBUG_LOG("flow_adv_whitelist_admit");

    ThreadData& td = TD(q_ctx);
    uint32_t src_id = 0;
    aspreq_data_t& aspreq_data = td.aspreq_data;

    const char* app_sid = aspreq_data.chargelog[0].app_sid;
    CHECK_STAT((app_sid != NULL), -1, "app_sid is null");
    const char* tu = aspreq_data.chargelog[0].tu;
    CHECK_STAT((tu != NULL), -1, "tu is null");

    if (FlowAdvWhitelistDict::seek(app_sid, tu, 0, 0) != NULL) {
        CDEBUG_LOG("app_sid[%s] tu[%s] in dict", app_sid, tu);
    } else if (FlowAdvWhitelistDict::seek(app_sid, "0", 0, 0) != NULL) {
        tu = "0";
        CDEBUG_LOG("app_sid[%s] in dict", app_sid);
    } else {
        CDEBUG_LOG("app_sid[%s] tu[%s] not in dict, return", app_sid, tu);
        return 0;
    }

    for (iterator iter = advlist->begin(); iter != advlist->end(); iter++) {
        if (*iter == nullptr) {
            continue;
        }
        auto adv = *iter;

        bool hit_dict = false;
        std::tuple<const char*, const char*, uint32_t, uint64_t> keys[] = {
                {app_sid, tu, ENTITY_DIM_NEW, adv->entity_id_new},
                {app_sid, tu, USERID_DIM_NEW, adv->user_id}
        };

        FlowAdvWhitelistDict::seek_any(keys, [&](auto* item) {
            hit_dict = true;
            return true;
        });

        if (!hit_dict) {
            RECORD_ADV_MONITOR(q_ctx, adv, FLOW_ADV_WHITELIST_FLT_NUM, -1);
            DEBUG_RECORD_DELETED_ADV(adv, "flow_adv_whitelist_admit");
            advlist->delete_adv_new(iter, FLOW_ADV_WHITELIST_FLT_NUM);
            CDEBUG_LOG("app_sid[%s] tu[%s] entity_id_new[%lu] user_id[%u] not in dict, delete",
                app_sid, tu, adv->entity_id_new, adv->user_id);
        }
    }

    advlist->compact_list();
    return 0;

}

char USER_ESHOW_CONTROL_DICT[] = "user_eshow_control_dict";
int user_eshow_control_admit(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {

    if (!g_switches_on(enable_userid_show_control)){
        CDEBUG_LOG("enable_userid_show_control is false");
        return 0;
    }
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    CDEBUG_LOG("enable_userid_show_control");

    ThreadData& td = TD(q_ctx);
    const uint32_t& cmatch_id = td.aspreq_data.cmatch[0];
    std::unordered_map<uint64_t, uint32_t>& userid_adv_show_map = td.userid_adv_show_map;
    std::set<uint32_t>& userid_show_control_cmatches = td.userid_show_control_cmatches;
    if (userid_adv_show_map.empty() || userid_show_control_cmatches.find(cmatch_id) == userid_show_control_cmatches.end()) {
        CDEBUG_LOG("userid_adv_show_map empty or cmatch not in set");
        return 0;
    }

    std::unordered_map<uint64_t, float> userid_adv_show_ratio_map;

    std::srand(std::time(nullptr));  

    for (iterator iter = advlist->begin(); iter != advlist->end(); iter++) {
        if (*iter == nullptr) {
            continue;
        }
        auto adv = *iter;

        const auto* userid_show_control_ptr = UserEshowControlDict::seek(adv->user_id);
        if (userid_show_control_ptr == nullptr) {
            continue;
        }

        if (userid_show_control_ptr->eshow_control_prob_list_size() == 0) {
            continue;
        }

        if (userid_adv_show_ratio_map.find(adv->user_id) == userid_adv_show_ratio_map.end()) {
            float ratio = static_cast<float>(std::rand()) / RAND_MAX;
            if (FLAGS_bda_test) {
                ratio = 0.1;
            }
            userid_adv_show_ratio_map[adv->user_id] = ratio;
        }

        if (userid_adv_show_ratio_map[adv->user_id] < 0.0) {
            // 该user_id广告需要被保留
            CDEBUG_LOG("user_id[%u], idea_id[%u], show control direct remain", adv->user_id, adv->idea_id);
            continue;
        }

        if (userid_adv_show_ratio_map[adv->user_id] > 1.0) {
            // 该user_id广告需要被过滤
            RECORD_ADV_MONITOR(q_ctx, adv, USERID_SHOW_CONTROL_FLT_NUM, -1);
            DEBUG_RECORD_DELETED_ADV(adv, "user_eshow_control_admit");
            advlist->delete_adv_new(iter, USERID_SHOW_CONTROL_FLT_NUM);
            CDEBUG_LOG("user_id[%u], idea_id[%u], show control, direct delete", adv->user_id, adv->idea_id);
            continue;
        }

        int show = userid_adv_show_map[adv->user_id];

        if (userid_show_control_ptr->same_user_id_list_size() > 0) {
            for (int i =0 ; i < userid_show_control_ptr->same_user_id_list_size(); ++i) {
                const uint64_t& same_user_id = userid_show_control_ptr->same_user_id_list(i);
                if (userid_adv_show_map.find(same_user_id) != userid_adv_show_map.end()) {
                    show += userid_adv_show_map[same_user_id];
                }
            }
        }

        for (int i = 0; i < userid_show_control_ptr->eshow_control_prob_list_size(); ++i) {
            const auto& prob = userid_show_control_ptr->eshow_control_prob_list(i);
            if (show <= prob.eshow()) {
                if (userid_adv_show_ratio_map[adv->user_id] > prob.prob()) {
                    RECORD_ADV_MONITOR(q_ctx, adv, USERID_SHOW_CONTROL_FLT_NUM, -1);
                    DEBUG_RECORD_DELETED_ADV(adv, "user_eshow_control_admit");
                    advlist->delete_adv_new(iter, USERID_SHOW_CONTROL_FLT_NUM);
                    CDEBUG_LOG("user_id[%u], idea_id[%u], show control, delete, ratio[%f]",
                        adv->user_id, adv->idea_id, userid_adv_show_ratio_map[adv->user_id]);
                    // 后续该user_id的广告直接过滤
                    userid_adv_show_ratio_map[adv->user_id] = 2.0;
                } else {
                    // 后续该user_id的广告直接保留
                    CDEBUG_LOG("user_id[%u], idea_id[%u], show control, remain, ratio[%f]",
                        adv->user_id, adv->idea_id, userid_adv_show_ratio_map[adv->user_id]);
                    userid_adv_show_ratio_map[adv->user_id] = -1.0;
                }

                break;
            }
        }
    }

    advlist->compact_list();
    return 0;

}

REGISTER_PLUGIN_FUNCTION(advlist_truncate_before_asq)
REGISTER_PLUGIN_FUNCTION(roi_status_admit)
REGISTER_PLUGIN_FUNCTION(blacklist_status_admit)
REGISTER_PLUGIN_FUNCTION(trade2_block_admit)
REGISTER_PLUGIN_FUNCTION(antou_entity_userid_filter_admit)
REGISTER_PLUGIN_FUNCTION(vc_adv_user_click_control_admit)
REGISTER_PLUGIN_FUNCTION(flow_adv_whitelist_admit)
REGISTER_PLUGIN_FUNCTION(user_eshow_control_admit)
} // namespace feedas
} // namespace
