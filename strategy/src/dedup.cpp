#include "dedup.h"
#include "feedas_defines.h"
#include "data_manager_module.h"
#include "strategy_plugin_manager.h"
#include "req_process_module.h"
#include "upin_process_module.h"
#include "strategy_process_module.h"
#include "time.h"
#include "upin_data.h"
#include "feedas_gflags.h"
#include "feedas_dict.h"
#include "predictor_api.h"
#include "feedas_debugpf_api.h"
#include "feedas_ubmonitor.h"
#include <math.h>
#include <xbuiltin/DictV2.h>
#include "data_prepare.h"
#include "price.h"
#include "filter.h"

namespace feed {
namespace feedas {
using im::remix::QueryContext;


int cpm_transfer(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    if (params->cpm_adv_sort_ratio() > 0) {
        for (iterator iter = advlist->begin(); iter != advlist->end();) {
            advt_data_t* adv = *iter;
            if (adv->bid_type == CPM_BID_TYPE) {
                adv->pricesort_score = 
                        params->cpm_adv_sort_ratio() * adv->pricesort_score;
                adv->multarget_pricesort_score = 
                        params->cpm_adv_sort_ratio() * adv->multarget_pricesort_score;
                CDEBUG_LOG("cpm_adv[%lu] cpm_adv_sort_ratio[%0.1f] update pricesort_score[%u] "
                        "multarget_pricesort_score[%0.1f]", adv->idea_id, 
                        params->cpm_adv_sort_ratio(), adv->pricesort_score, 
                        adv->multarget_pricesort_score);
            }
            iter++;        
        }
    }
    return 0;
}

int inheritance_dedup(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    // 一键继承中，对在同一条继承线上的广告进行去重。只有当子广告的父广告未被过滤且自广告cpm高于父广告时才继承，且一个父广告不能同时被超过一个继承者继承，具体地：
    //     1. 如果子广告所绑定的父广告不存在（未绑定或被过滤），删除子广告。
    //     2. 如果子广告cpm≥(1 + k) * 绑定的父广告cpm，删除父广告。
    //     3. 如果子广告cpm＜(1 + k) * 绑定的父广告cpm，删除子广告。
    CHECK_FATAL_RETURN(advlist);
    ThreadData& td = TD(q_ctx);
    unordered_set<const advt_data_t*> alive_advs(advlist->begin(), advlist->end());
    unordered_set<const advt_data_t*> advs_to_be_deleted;

    CDEBUG_LOG("alive size: %zu", alive_advs.size());

    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
        if (is_inheritor(*iter)) {
            advt_data_t* inheritor = *iter;
            const advt_data_t* parent = (*iter)->bound_adv_being_inherited;

            if (!parent) { // 正常情况下，继承者不请求roiq，且没有绑定的父广告会导致它roiq=bid=0，在min_bid被过滤掉而无法活到此处。
                advs_to_be_deleted.emplace(inheritor);
                ++td.inheritor_orphan_adv_num;
                CDEBUG_LOG("inheritor adv[%lu] has no bound parent adv and will be deleted.", inheritor->idea_id);
            } else if (!alive_advs.count(parent)) { // 父广告在中途被过滤掉。
                advs_to_be_deleted.emplace(inheritor);
                ++td.inheritor_parent_filtered_adv_num;
                CDEBUG_LOG("inheritor adv[%lu]'s bound parent adv[%lu] has been filtered "
                        "and the inheritor will be deleted.",
                        inheritor->idea_id, parent->idea_id);
            } else if (advs_to_be_deleted.count(parent)) { // 父广告已被其他子广告继承，当前子广告不可继承。
                advs_to_be_deleted.emplace(inheritor);
                ++td.inheritor_parent_preempted_adv_num;
                CDEBUG_LOG("inheritor adv[%lu]'s bound parent adv[%lu] has been preempted "
                        "by another inheritor and this one will be deleted.",
                        inheritor->idea_id, parent->idea_id);
            } else if (inheritor->multarget_pricesort_score >= parent->multarget_pricesort_score * (1 + params->inheritance_cpm_relative_diff_min())) {
                if (td.being_inherited_adv_dedup_num < params->max_inherited_num()) {
                    advs_to_be_deleted.emplace(parent);
                    ++td.being_inherited_adv_dedup_num;
                    inheritor->inheritor_state = feed::INHERITOR_STATE_FILTERED_AT_AS;
                    CDEBUG_LOG("inheritor adv[%lu]'s cpm[%f] >= [%fx] its bound parent adv[%lu]'s cpm[%f]. "
                            "The bound parent adv will be deleted.",
                            inheritor->idea_id, inheritor->multarget_pricesort_score,
                            1 + params->inheritance_cpm_relative_diff_min(), parent->idea_id, parent->multarget_pricesort_score);
                } else {
                    advs_to_be_deleted.emplace(inheritor);
                    CDEBUG_LOG("inheritor adv[%lu] reached max_inherited_num[%u] and will be deleted.",
                            inheritor->idea_id, params->max_inherited_num());
                }
            } else {
                advs_to_be_deleted.emplace(inheritor);
                ++td.inheritor_adv_dedup_num;
                CDEBUG_LOG("inheritor adv[%lu]'s cpm[%f] < [%fx] its bound parent adv[%lu]'s cpm[%f]. The inheritor adv will be deleted.",
                        inheritor->idea_id, inheritor->multarget_pricesort_score,
                        1 + params->inheritance_cpm_relative_diff_min(), parent->idea_id, parent->multarget_pricesort_score);
            }
        }
    }

    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        if (*iter && advs_to_be_deleted.count(*iter)) {
            RECORD_ADV_MONITOR(q_ctx, *iter, INHERITANCE_DEDUP_NUM, -1);
            iter = advlist->delete_adv(iter, INHERITANCE_DEDUP_NUM);
        } else {
            ++iter;
        }
    }

    return 0;
}

//this plugin should be put in feedproxy
int program_adv_dedup(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    CHECK_STAT((params != NULL), -1, "params is null");
    if(g_switches_on(multarget_weight_price) && params->is_multarget_weight_sort()) {
        advlist->print_advlist("sorted dvlist before multarget_cpm_compare in program_adv_dedup");
        advlist->sort(multarget_weight_compare);
        CDEBUG_LOG("sort by multarget_weight_compare");
        advlist->print_advlist("sorted dvlist after multarget_cpm_compare in program_adv_dedup");
    }else{
        advlist->sort(multarget_cpm_compare);
        CDEBUG_LOG("bef dedup_proc adv sort by mulscore");
        
        if (params->is_dedup_sim_cpm_sort()) {
            advlist->sort(sim_cpm_compare);
            CDEBUG_LOG("bef dedup_proc adv sort by sim_cpm_compare");
        } 
        if (g_switches_on(copy_advlist_req_q)) {
            advlist = &(TD(q_ctx).program_copy_advlist);
            advlist->sort(ctrq_roiq_compare);
            CDEBUG_LOG("dedup adv sort by ctrq");
        }    
    }
    
    std::set<uint32_t> idea_dedup_set;
    CDEBUG_LOG("the size[%u] of advlist before dedup", advlist->size());
    advlist->print_advlist("before dedup for prog advlist");
    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        advt_data_t* adv = *iter;
        if (!adv->is_program_idea && adv->is_hit_programmatic_creative == 0) {
            CDEBUG_LOG("adv[%lu] is not program idea, continue", adv->idea_id);
            ++iter;
            continue;
        }
        if (idea_dedup_set.find(adv->idea_id) != idea_dedup_set.end()) {
            CDEBUG_LOG("new filter adv[%lu] for idea_id[%lu] dedup",
                    adv->idea_id, adv->idea_id);
            DEBUG_RECORD_DELETED_ADV(adv, "idea_id dedup for ord_program");
            RECORD_ADV_MONITOR(q_ctx, adv, PROG_ADV_IDEA_DEDUP_NUM, -1);
            iter = advlist->delete_adv(iter, PROG_ADV_IDEA_DEDUP_NUM);
            continue;
        }
        idea_dedup_set.insert(adv->idea_id);
        CDEBUG_LOG("insert adv[%lu] for idea_id[%u] dedup", adv->idea_id, adv->idea_id);
        iter++;
    }
    CDEBUG_LOG("the size[%u] of advlist after dedup", advlist->size());
    advlist->print_advlist("after dedup for prog advlist");

    return 0;
}

int mt_dedup(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    CHECK_STAT((params != NULL), -1, "params is null");
    if (g_switches_on(mts_dedup)) {
        std::set<uint32_t> dedup_mts_set;
        for (size_t i = 0; i < params->dedup_mt_ids_size(); ++i) {
            dedup_mts_set.insert(params->dedup_mt_ids(i));
        }   
        if (dedup_mts_set.empty()) {
            return 0;
        }
        std::set<uint32_t> appear_mt_set; 
        for (iterator iter = advlist->begin(); iter != advlist->end();) {
            advt_data_t* adv = *iter;
            if (!adv) {
                iter++;
                continue;
            }
            if (dedup_mts_set.find(adv->mt_id) != dedup_mts_set.end()) {
                if (appear_mt_set.find(adv->mt_id) != appear_mt_set.end()) {
                    CDEBUG_LOG("new filter adv[%lu] for mt_id[%u] mt dedup",
                        adv->idea_id, adv->mt_id);
                    DEBUG_RECORD_DELETED_ADV(adv, "mt_id dedup");
                    RECORD_ADV_MONITOR(q_ctx, adv, MT_DEDUP_FLT_NUM, -1);
                    iter = advlist->delete_adv(iter, MT_DEDUP_FLT_NUM);
                    continue; 
                } else {
                    appear_mt_set.insert(adv->mt_id);
                }
            }
            iter++;
        }
    } else {
        if (params->has_dedup_mt_id()){
            uint32_t dedup_mt_id = params->dedup_mt_id();
            bool first_appear = false;
            for (iterator iter = advlist->begin(); iter != advlist->end();) {
                advt_data_t* adv = *iter;
                if (!adv) {
                    iter++;
                    continue;
                }
                if (adv->mt_id == dedup_mt_id) {
                    if (first_appear) {
                        CDEBUG_LOG("new filter adv[%lu] for mt_id[%u] mt dedup",
                            adv->idea_id, adv->mt_id);
                        DEBUG_RECORD_DELETED_ADV(adv, "mt_id dedup");
                        RECORD_ADV_MONITOR(q_ctx, adv, MT_DEDUP_FLT_NUM, -1);
                        iter = advlist->delete_adv(iter, MT_DEDUP_FLT_NUM);
                        continue; 
                    }
                    first_appear = true;
                }
                iter++;
            }
            
        }
    }

    return 0;
}

int live_ads_dedup(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    bool first_appear = false;
    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        advt_data_t* adv = *iter;
        if (adv && adv->is_live_room_ad) {
            if (first_appear) {
                CDEBUG_LOG("new filter adv[%lu] for liveroom dedup",
                    adv->idea_id);
                DEBUG_RECORD_DELETED_ADV(adv, "liveroom dedup filter");
                RECORD_ADV_MONITOR(q_ctx, adv, LIVEROOM_DEDUP_FLT_NUM, -1);
                iter = advlist->delete_adv(iter, LIVEROOM_DEDUP_FLT_NUM);
                continue; 
            }
            first_appear = true;
        }
        iter++;
    }
    return 0;
}

int dedup_truncate(
        QueryContext* q_ctx,
        const PluginParams* params,
        adv_list_t* advlist,
        uint32_t src_id) {

    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    CHECK_STAT((params != NULL), -1, "params is null");

    //遍历数据源队列读取广告请求数req_num
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    std::vector<int>& place_id_list = aspreq_data.place_id_list;
    int place_id_size = std::min(int(place_id_list.size()), MAX_SRC_NUM);
    uint32_t req_num = aspreq_data.req_num[0];
    for (int i = 0; i < place_id_size; ++i) {
        if (src_id == place_id_list[i]) {
            req_num = aspreq_data.req_num[i];
            break;
        } 
    }

    if ((params->video_dedup_truncate_ratio() < 1e-6) || (params->video_dedup_truncate_ratio() > 1)) {
        CFATAL_LOG("pic_dedup_truncate_ratio in dedup_truncate < 0 or > 1");
        return -1;
    }

    uint32_t dedup_truncate_num = std::max(params->dedup_truncate_num(), req_num + 1);
    uint32_t video_dedup_truncate_num = std::max(uint32_t(1), 
                uint32_t(dedup_truncate_num * params->video_dedup_truncate_ratio() + 0.5));
    uint32_t pic_dedup_truncate_num = dedup_truncate_num - video_dedup_truncate_num;
    uint32_t video_reserve_num = 0;
    uint32_t pic_reserve_num = 0;

    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        advt_data_t* adv = *iter;
        if (adv->is_video && (video_reserve_num < video_dedup_truncate_num)) {
            ++video_reserve_num;
            ++iter;
            continue;
        }
        if (!adv->is_video && (pic_reserve_num < pic_dedup_truncate_num)) {
            ++pic_reserve_num;
            ++iter;
            continue;
        }
        RECORD_ADV_MONITOR(q_ctx, adv, TRUNCATE_BEFORE_DEDUP, -1);
        DEBUG_RECORD_DELETED_ADV(adv, "dedup truncate");
        iter = advlist->delete_adv(iter, TRUNCATE_BEFORE_DEDUP);
        CDEBUG_LOG("dedup_truncate delete adv[%lu], is_video[%d] pic[%u,%u] video[%u,%u]", 
                adv->idea_id, adv->is_video, pic_reserve_num, pic_dedup_truncate_num, 
                video_reserve_num, video_dedup_truncate_num);
    }

    CDEBUG_LOG("after dedup_truncate, remains video_adv[%u] pic_adv[%u]", 
            video_reserve_num, pic_reserve_num);

    return 0;
}

int cpm_compare_split(advt_data_t* const & left, advt_data_t* const & right) {
    
    // cpm from high to low
    double multarget_pricesort_score_diff = fabs(left->multarget_pricesort_score_video_split -
            right->multarget_pricesort_score_video_split);

    if (!(multarget_pricesort_score_diff < 1e-6)) {
        return left->multarget_pricesort_score_video_split > right->multarget_pricesort_score_video_split;
    }

    // idea_id from low to high
    if (left->idea_id != right->idea_id) {
        return left->idea_id < right->idea_id;
    }

    return false;
}

int dedup_video_split_and_truncate(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    uint32_t dedup_type = 0;
    CHECK_STAT((params != NULL), -1, "params is null");

    // 物料加权
    float video_dedup_ratio_b = params->video_dedup_ratio_b();
    float video_dedup_ratio_w = 1.0;
    if (params->video_dedup_ratio_w() < 1e-6) {
        video_dedup_ratio_w = 1.0;
    } else {
        video_dedup_ratio_w = params->video_dedup_ratio_w();
    }

    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        advt_data_t* adv = *iter;
        if (adv->is_video) {
            adv->multarget_pricesort_score_video_split = adv->multarget_pricesort_score *
                    video_dedup_ratio_w + video_dedup_ratio_b;
        } else {
            adv->multarget_pricesort_score_video_split = adv->multarget_pricesort_score;
        }
        ++iter;
    }

    return 0;
    
}

int dedup_proc(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    uint32_t dedup_type = 0;
    CHECK_STAT((params != NULL), -1, "params is null");
    if (params->has_dedup_type()) {
        dedup_type = params->dedup_type();
    }
    CDEBUG_LOG("gid:[%lu], plugin_param dedup_type:[%u].", gid, dedup_type);

    // 监控过滤阶段后剩下的广告数
    CDEBUG_LOG("after filter, the size of advlist is:[%u]", advlist->size());
    ubmonitor::monitor_record_general_value(q_ctx, advlist->size(), 
            "after_filter_ad_num", "candidate_indicators");
    ThreadData& td = TD(q_ctx);
    td.after_filter_ad_num = advlist->size();
    int src_id = td.aspreq_data.src_id[0];

    // 视频冷启动广告扶持
    if (TD(q_ctx).need_video_coldboot && params->is_need_video_coldboot()) {
        video_coldboot_support(q_ctx, advlist);
    }
    if(g_switches_on(multarget_weight_price) && params->is_multarget_weight_sort()) {
        advlist->print_advlist("sorted dvlist before multarget_cpm_compare in dedup_proc");
        advlist->sort(multarget_weight_compare);
        CDEBUG_LOG("sort by multarget_weight_compare");
        advlist->print_advlist("sorted dvlist after multarget_cpm_compare in dedup_proc");
    }else{
        if (params->enable_dedup_sort_video_split()) {
            advlist->print_advlist("sorted advlist before ubmq_quota_video_split ratio assign!");
            advlist->sort(cpm_compare_split);
            advlist->print_advlist("sorted advlist after ubmq_quota_video_split ratio assign!");
        } else {
            advlist->sort(multarget_cpm_compare);
            CDEBUG_LOG("bef dedup_proc adv sort by mulscore");
            
            if (params->is_dedup_sim_cpm_sort()) {
                advlist->sort(sim_cpm_compare);
                CDEBUG_LOG("bef dedup_proc adv sort by sim_cpm_compare");
            } 
        }
    }
    
    if (g_switches_on(boost_adv_cpm_sort)) {
        boost_adv_resort(advlist);
        CDEBUG_LOG("bef dedup_proc adv sort by boost_adv_cpm_sort");
    }
    std::set<uint32_t> user_dedup_set;
    std::set<uint64_t> unit_dedup_set;
    std::set<uint64_t> plan_dedup_set;
    
    std::map<uint64_t, uint32_t> idea_cnt;
    uint32_t idea_limit_per_unit = params->idea_limit_per_unit();

    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        advt_data_t* adv = *iter;
        if (g_switches_on(enable_dedup_whitelist)) {
            set_dedup_whitelist_status(adv, src_id);
        }

        if (g_switches_on(simns_prog_not_dedup) && adv->is_prog_adv) {
            CDEBUG_LOG("simns_prog_not_dedup, idea_limit_per_unit:%d", idea_limit_per_unit);
            if (idea_cnt.find(adv->unit_id) == idea_cnt.end()) {
                CDEBUG_LOG("init map unit_id[%lu], adv[%lu]", adv->unit_id, adv->idea_id);
                idea_cnt[adv->unit_id] = 0;
            } 
            if (idea_cnt[adv->unit_id] < idea_limit_per_unit) {
                ++idea_cnt[adv->unit_id];
                CDEBUG_LOG("map counter unit_id[%lu], adv[%lu], unitcount[%d]", 
                        adv->unit_id, adv->idea_id, idea_cnt[adv->unit_id]);
            } else {
                CDEBUG_LOG("new filter adv[%lu] for unit_id[%lu] dedup",
                            adv->idea_id, adv->unit_id);
                DEBUG_RECORD_DELETED_ADV(adv, "unit_id dedup");
                RECORD_ADV_MONITOR(q_ctx, adv, SIMNS_PROG_UNIT_FLT_NUM, -1);
                iter = advlist->delete_adv(iter, SIMNS_PROG_UNIT_FLT_NUM);
                continue;
            }
        } else {
            if (dedup_type & USERID_DEDUP) {
                CDEBUG_LOG("gid:[%lu], dedup_type:[%u], userid_dedup on.", gid, dedup_type);
                if (user_dedup_set.find(adv->user_id) != user_dedup_set.end()) {
                    CDEBUG_LOG("new filter adv[%lu] for user_id[%u] dedup",
                            adv->idea_id, adv->user_id);
                    if (g_switches_on(enable_dedup_whitelist) && (adv->dedup_ignore_level & USERID_DEDUP)) {
                        CDEBUG_LOG("user_id[%lu] hit whitelist, skip user dedup.", adv->user_id);
                    } else {
                        DEBUG_RECORD_DELETED_ADV(adv, "user_id dedup");
                        RECORD_ADV_MONITOR(q_ctx, adv, USER_DEDUP_NUM, -1);
                        iter = advlist->delete_adv(iter, USER_DEDUP_NUM);
                        continue;
                    }
                }
            }
            if (dedup_type & PLANID_DEDUP) {
                CDEBUG_LOG("gid:[%lu], dedup_type:[%u], planid_dedup on.", gid, dedup_type);
                if (plan_dedup_set.find(adv->plan_id) != plan_dedup_set.end()) {
                    CDEBUG_LOG("new filter adv[%lu] for plan_id[%lu] dedup",
                            adv->idea_id, adv->plan_id);
                    DEBUG_RECORD_DELETED_ADV(adv, "plan_id dedup");
                    RECORD_ADV_MONITOR(q_ctx, adv, PLAN_DEDUP_NUM, -1);
                    iter = advlist->delete_adv(iter, PLAN_DEDUP_NUM);
                    continue;
                }
            }
            if (dedup_type & UNITID_DEDUP) {
                CDEBUG_LOG("gid:[%lu], dedup_type:[%u], unitid_dedup on.", gid, dedup_type);
                if (unit_dedup_set.find(adv->unit_id) != unit_dedup_set.end()) {
                    CDEBUG_LOG("new filter adv[%lu] for unit_id[%lu] dedup",
                            adv->idea_id, adv->unit_id);
                    DEBUG_RECORD_DELETED_ADV(adv, "unit_id dedup");
                    RECORD_ADV_MONITOR(q_ctx, adv, UNIT_DEDUP_NUM, -1);
                    iter = advlist->delete_adv(iter, UNIT_DEDUP_NUM);
                    continue;
                }
            }
            user_dedup_set.insert(adv->user_id);
            plan_dedup_set.insert(adv->plan_id);
            unit_dedup_set.insert(adv->unit_id);
            CDEBUG_LOG("insert adv[%lu] for user_id[%u], unit_id[%lu], plan_id[%lu] dedup",
                adv->idea_id, adv->user_id, adv->unit_id, adv->plan_id);
        }
        // 视频冷启动广告恢复原始cpm
        if (params->is_need_video_coldboot()
                && adv->is_hit_video_coldboot_support
                && adv->video_coldboot_ori_pricesort_score > 0) {
            adv->pricesort_score = adv->video_coldboot_ori_pricesort_score;
            adv->multarget_pricesort_score = adv->video_coldboot_ori_multarget_pricesort_score;
            adv->video_coldboot_ori_pricesort_score = 0;
            adv->video_coldboot_ori_multarget_pricesort_score = 0.0;
            adv->video_coldboot_support_ratio = 1.0;
            CDEBUG_LOG("adv[%lu] dedup_proc reset cpm[%lu][%.2f] after video coldboot",
                    adv->idea_id, adv->pricesort_score, adv->multarget_pricesort_score);
        }
        iter++;
        continue;
    }
    return 0;
}

char IDEA_NEXT_PV_CPM_DECAY[] = "idea_next_pv_cpm_decay";
int dna_next_pv_cpm_revise(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    CHECK_STAT((params != NULL), -1, "params is null");
    ThreadData& td = TD(q_ctx);
    adv_list_t dedup_delete_record_advlist = td.dedup_delete_record_advlist;
    adv_list_t dedup_revise_cpm_advlist("dedup_revise_cpm_advlist");
    dedup_revise_cpm_advlist.clear();
    bsl::string& notice_log = td.notice_log_buffer;

    uint32_t swap_num = 0;
    uint32_t swap_num_thr = params->swap_num_thr();
    float default_decay_ratio = params->default_decay_ratio();
    const feed::feedas::new_dict::z::IdeaNextPvCpmDecay::V* idea_cpm_decay_ptr = NULL;
    const feed::feedas::new_dict::z::IdeaNextPvCpmDecay::V* del_idea_cpm_decay_ptr = NULL;
    std::map<uint64_t, float> idea2decay;

    // 1. check if adv + adv_next cpm sum less than deleted_adv + delete_adv_next cpm sum then swap
    iterator iter = advlist->begin();
    for (; iter != advlist->end();) {
        advt_data_t* adv = *iter;
        uint64_t idea_id = adv->idea_id;
        bool is_swap = false;
        double max_pvs_cpm_gap = 0;
        if ((idea_cpm_decay_ptr = IdeaNextPvCpmDecay::seek(idea_id)) != NULL) {
            CDEBUG_LOG("idea_id[%lu] find next_pv_cpm_decay[%f]", idea_id, idea_cpm_decay_ptr->cpm_decay());
        } else {
            CDEBUG_LOG("idea_id[%lu] not find next_pv_cpm_decay", idea_id);
            iter++;
            continue;
        }

        iterator local_iter = dedup_delete_record_advlist.begin();
        for (iterator del_iter = dedup_delete_record_advlist.begin(); del_iter != dedup_delete_record_advlist.end();) {
            advt_data_t* del_adv = *del_iter;
            CHECK_STAT((del_adv != NULL), -1, "adv is null");
            uint64_t del_idea_id = del_adv->idea_id;
            float idea_decay_value = 0;
            if (!(adv->user_id == del_adv->user_id || adv->brand == del_adv->brand)) {
                del_iter++;
                continue;
            }
            if (idea2decay.find(del_idea_id) == idea2decay.end()) { 
                if ((del_idea_cpm_decay_ptr = IdeaNextPvCpmDecay::seek(del_idea_id)) != NULL) {
                    idea_decay_value = del_idea_cpm_decay_ptr->cpm_decay();
                    idea2decay.emplace(del_idea_id, idea_decay_value);
                    CDEBUG_LOG("idea_id[%lu] find next_pv_cpm_decay[%f]", del_idea_id, del_idea_cpm_decay_ptr->cpm_decay());
                } else {
                    CDEBUG_LOG("idea_id[%lu] not find next_pv_cpm_decay", del_idea_id);
                    del_iter++;
                    continue;
                }
            } else {
                idea_decay_value = idea2decay[del_idea_id];
            }
            double pvs_cpm = (1 + default_decay_ratio * idea_cpm_decay_ptr->cpm_decay()) * adv->pricesort_score;          
            double del_pvs_cpm = (1 + default_decay_ratio * idea_decay_value) * del_adv->pricesort_score;
            if (del_pvs_cpm > pvs_cpm && 
                    del_pvs_cpm - pvs_cpm > max_pvs_cpm_gap &&
                    (adv->user_id == del_adv->user_id || adv->brand == del_adv->brand) &&
                    swap_num < swap_num_thr) {
                CDEBUG_LOG("idea_id[%lu] pvs_cpm[%f] less than del_idea_id[%lu] del_pvs_cpm[%f]", 
                            idea_id, pvs_cpm, del_idea_id, del_pvs_cpm); 
                max_pvs_cpm_gap = del_pvs_cpm - pvs_cpm;
                local_iter = del_iter;
                is_swap = true;
            }
            del_iter++;
        }
        if (is_swap) {
            // adv be deleted
            CDEBUG_LOG("max_pvs_cpm_gap[%f] idea_id[%lu] del_idea_id[%lu]", 
                        max_pvs_cpm_gap, idea_id, (*local_iter)->idea_id);
            dedup_revise_cpm_advlist.insert_adv(*local_iter);
            DEBUG_RECORD_DELETED_ADV(adv, "dna idea_id dedup for swap");
            RECORD_ADV_MONITOR(q_ctx, adv, IDEA_CPM_DECAY_SWAP_NUM, -1);
            iter = advlist->delete_adv(iter, IDEA_CPM_DECAY_SWAP_NUM);
            local_iter = dedup_delete_record_advlist.delete_adv(local_iter, IDEA_CPM_DECAY_SWAP_NUM);
            swap_num++;
        } else {
            iter++;
        }
    }
    if (!dedup_revise_cpm_advlist.empty()) {
        advlist->insert_advlist(iter, &dedup_revise_cpm_advlist);
        CDEBUG_LOG("advlist add dedup_revise_cpm_advlist");
    }
    return 0;
}

int dedup_proc_quality(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    uint32_t dedup_type = 0;
    CHECK_STAT((params != NULL), -1, "params is null");
    if (params->has_dedup_type()) {
        dedup_type = params->dedup_type();
    }
    CDEBUG_LOG("gid:[%lu], plugin_param dedup_type:[%u].", gid, dedup_type);

    // 视频冷启动广告扶持
    if (TD(q_ctx).need_video_coldboot && params->is_need_video_coldboot()) {
        video_coldboot_support(q_ctx, advlist);
    }
    
    if(g_switches_on(multarget_weight_price) && params->is_multarget_weight_sort()) {
        advlist->print_advlist("sorted dvlist before multarget_cpm_compare in dedup_proc_quality");
        advlist->sort(multarget_weight_compare);
        CDEBUG_LOG("sort by multarget_weight_compare");
        advlist->print_advlist("sorted dvlist after multarget_cpm_compare in dedup_proc_quality");
    }else{
        if (params->enable_dedup_sort_video_split()) {
            advlist->print_advlist("sorted advlist before ubmq_quota_video_split ratio assign! - dedup_proc_quality");
            advlist->sort(cpm_compare_split);
            advlist->print_advlist("sorted advlist after ubmq_quota_video_split ratio assign! - dedup_proc_quality");
        } else {
            advlist->sort(multarget_cpm_compare);
            CDEBUG_LOG("bef dedup_proc_quality adv sort by mulscore");
        }
    }
    if (g_switches_on(boost_adv_cpm_sort)) {
        boost_adv_resort(advlist);
        CDEBUG_LOG("bef dedup_proc_quality adv sort by boost_adv_cpm_sort");
    }
    std::set<std::string> subject_dedup_set;
    std::set<std::string> brand_dedup_set;
    std::set<std::string> mt_brand_dedup_set;
    std::set<std::string> title_dedup_set;
    std::set<uint32_t> trade2_dedup_set;
    std::set<uint32_t> datu_trade2_dedup_set;
    std::set<uint64_t> entity_sign_dedup_set;
    std::set<uint64_t> video_sign_dedup_set;
    std::set<uint64_t> csid_dedup_set;

    std::vector<std::string> trade2_vector;
    if (params->has_pv_dedup_trade2_list()) {
        std::string pv_dedup_trade2_list_conf = params->pv_dedup_trade2_list();
        boost::split(trade2_vector, pv_dedup_trade2_list_conf, boost::is_any_of(","));
        CDEBUG_LOG("gid:[%lu], pv_dedup_trade2_list[%s].", gid, pv_dedup_trade2_list_conf.c_str());
    }
    std::vector<std::string> mt_id_vector;
    if (params->has_pv_dedup_mt_id_list()) {
        std::string pv_dedup_mt_id_list_conf = params->pv_dedup_mt_id_list();
        boost::split(mt_id_vector, pv_dedup_mt_id_list_conf, boost::is_any_of(","));
        CDEBUG_LOG("gid:[%lu], pv_dedup_mt_id_list[%s].", gid, pv_dedup_mt_id_list_conf.c_str());
    }

    std::string brand_filter_mt_mtids = PD()->global_params_conf->brand_filter_mt_mtids();
    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        advt_data_t* adv = *iter;
        if (dedup_type & SUBJECT_DEDUP) {
            CDEBUG_LOG("gid:[%lu], dedup_type:[%u], subject_dedup on.", gid, dedup_type);
            if (subject_dedup_set.find(adv->subject) != subject_dedup_set.end() && !adv->subject.empty()) {
                CDEBUG_LOG("new filter adv idea_id[%lu] for subject[%s] dedup",
                        adv->idea_id, adv->subject.c_str());
                if (g_switches_on(enable_dedup_whitelist) && (adv->dedup_ignore_level & SUBJECT_DEDUP)) {
                    CDEBUG_LOG("user_id[%lu] hit whitelist, skip subject dedup.", adv->user_id);
                } else {
                    DEBUG_RECORD_DELETED_ADV(adv, "subject dedup");
                    RECORD_ADV_MONITOR(q_ctx, adv, SUBJECT_DEDUP_NUM, -1);
                    iter = advlist->delete_adv(iter, SUBJECT_DEDUP_NUM);
                    continue;
                }
            }
        }
        if (dedup_type & BRAND_DEDUP) {
            CDEBUG_LOG("gid:[%lu], dedup_type:[%u], brand_dedup on.", gid, dedup_type);
            if (brand_dedup_set.find(adv->brand) != brand_dedup_set.end() && !adv->brand.empty()) {
                CDEBUG_LOG("new filter adv idea_id[%lu] for brand[%s] dedup",
                        adv->idea_id, adv->brand.c_str());
                if (g_switches_on(enable_dedup_whitelist) && (adv->dedup_ignore_level & BRAND_DEDUP)) {
                    CDEBUG_LOG("user_id[%lu] hit whitelist, skip brand dedup.", adv->user_id);
                } else {
                    DEBUG_RECORD_DELETED_ADV(adv, "brand dedup");
                    RECORD_ADV_MONITOR(q_ctx, adv, BRAND_DEDUP_NUM, -1);
                    iter = advlist->delete_adv(iter, BRAND_DEDUP_NUM);
                    continue;
                }
            }
        }
        if (g_switches_on(enable_brand_filter_mt) && (dedup_type & MT_BRAND_DEDUP)) {
            CDEBUG_LOG("gid:[%lu], dedup_type:[%u], mt_brand_dedup on.", gid, dedup_type);
            uint32_t mt_id = adv->mt_id;
            if (mt_brand_dedup_set.find(adv->brand) != mt_brand_dedup_set.end() && !adv->brand.empty()
                    && is_mt_in_config(brand_filter_mt_mtids, mt_id)) {
                CDEBUG_LOG("new mt filter adv idea_id[%lu] for brand[%s] dedup",
                        adv->idea_id, adv->brand.c_str());
                if (g_switches_on(enable_dedup_whitelist) && (adv->dedup_ignore_level & MT_BRAND_DEDUP)) {
                    CDEBUG_LOG("user_id[%lu] hit whitelist, skip mt_brand dedup.", adv->user_id);
                } else {
                    DEBUG_RECORD_DELETED_ADV(adv, "brand dedup");
                    RECORD_ADV_MONITOR(q_ctx, adv, BRAND_DEDUP_NUM, -1);
                    iter = advlist->delete_adv(iter, BRAND_DEDUP_NUM);
                    continue;
                }
            }
        }
        if (dedup_type & TITLE_DEDUP) {
            CDEBUG_LOG("gid:[%lu], dedup_type:[%u], title_dedup on.", gid, dedup_type);
            if (title_dedup_set.find(adv->title) != title_dedup_set.end() && !adv->title.empty()) {
                CDEBUG_LOG("new filter adv idea_id[%lu] for title[%s] dedup",
                        adv->idea_id, adv->title.c_str());
                DEBUG_RECORD_DELETED_ADV(adv, "title dedup");
                RECORD_ADV_MONITOR(q_ctx, adv, TITLE_DEDUP_NUM, -1);
                iter = advlist->delete_adv(iter, TITLE_DEDUP_NUM);
                continue;
            }
        }

        if (g_switches_on(trade2_pv_dedup) && (dedup_type & TRADE2_DEDUP)) {
            CDEBUG_LOG("gid:[%lu], dedup_type:[%u], trade2_dedup on.", gid, dedup_type);
            double ctr_thr = 0.0;
            ctr_thr = params->trade2_pv_dedup_ctr_thr();
            if (is_hit_trade_dedup(adv, ctr_thr, trade2_vector, trade2_dedup_set)) {
                CDEBUG_LOG("new filter adv idea_id[%lu] for trade2[%u] dedup "
                        "ctr_thr[%0.1f] advctrq[%u] bid_type[%u]",
                        adv->idea_id, adv->trade2, ctr_thr, adv->ctrq, adv->bid_type);
                DEBUG_RECORD_DELETED_ADV(adv, "trade2 dedup");
                RECORD_ADV_MONITOR(q_ctx, adv, TRADE2_DEDUP_NUM, -1);
                iter = advlist->delete_adv(iter, TRADE2_DEDUP_NUM);
                continue;
            }
        }

        if ((dedup_type & ENTITY_DEDUP) && adv->entity_item_list.size() > 0) {
            CDEBUG_LOG("gid:[%lu], dedup_type:[%u], entity_dedup on.", gid, dedup_type);
            uint32_t entity_num = 1;
            bool hit_entity_dedup = false;
            for (int i = 0; i < entity_num; i++) {
                uint64_t entity_sign = adv->entity_item_list[i].entity_sign;
                if (entity_sign != 0 && entity_sign_dedup_set.find(entity_sign) != entity_sign_dedup_set.end()) {
                    CDEBUG_LOG("new filter adv idea_id[%lu] for entity_sign[%lu] dedup",
                        adv->idea_id, entity_sign);
                    hit_entity_dedup = true;
                    break;
                }
            }
            if (hit_entity_dedup) {
                DEBUG_RECORD_DELETED_ADV(adv, "entity dedup");
                RECORD_ADV_MONITOR(q_ctx, adv, ENTITY_DEDUP_NUM, -1);
                iter = advlist->delete_adv(iter, ENTITY_DEDUP_NUM);
                continue;
            }
        }

        if ((dedup_type & VIDEO_SIGN_DEDUP) && adv->video_sign != 0) {
            CDEBUG_LOG("gid:[%lu], dedup_type:[%u], video_sign_dedup on.", gid, dedup_type);
            if (adv->video_sign != 0 && video_sign_dedup_set.find(adv->video_sign) != video_sign_dedup_set.end()) {
                CDEBUG_LOG("new filter adv idea_id[%lu] for video_sign[%lu] dedup",
                    adv->idea_id, adv->video_sign);
                DEBUG_RECORD_DELETED_ADV(adv, "video sign dedup");
                RECORD_ADV_MONITOR(q_ctx, adv, VIDEO_SIGN_DEDUP_NUM, -1);
                iter = advlist->delete_adv(iter, VIDEO_SIGN_DEDUP_NUM);
                continue;
            }
        }

        if (dedup_type & CSID_DEDUP) {
            CDEBUG_LOG("gid:[%lu], dedup_type:[%u], csid_dedup on.", gid, dedup_type);
            std::vector<uint64_t>& pic_csid64 = adv->pic_csid64;
            bool hit_csid_dedup = false;
            for (int i = 0; i < pic_csid64.size(); ++i) {
                uint64_t& csid = pic_csid64[i];
                if (csid != 0 && csid_dedup_set.find(csid) != csid_dedup_set.end()) {
                    CDEBUG_LOG("new filter adv idea_id[%lu] for csid[%lu] dedup",
                        adv->idea_id, csid);
                    hit_csid_dedup = true;
                    break;
                }
            }
            if (hit_csid_dedup) {
                DEBUG_RECORD_DELETED_ADV(adv, "csid dedup");
                RECORD_ADV_MONITOR(q_ctx, adv, CSID_DEDUP_NUM, -1);
                iter = advlist->delete_adv(iter, CSID_DEDUP_NUM);
                continue;
            }
        }

        subject_dedup_set.insert(adv->subject);
        
        brand_dedup_set.insert(adv->brand);
        mt_brand_dedup_set.insert(adv->brand);
        title_dedup_set.insert(adv->title);
        trade2_dedup_set.insert(adv->trade2);
        if (adv->entity_item_list.size() > 0) {
            uint32_t entity_num = 1;
            for (int i = 0; i < entity_num; i++) {
                uint64_t entity_sign = adv->entity_item_list[i].entity_sign;
                if (entity_sign != 0) {
                    entity_sign_dedup_set.insert(entity_sign);
                    CDEBUG_LOG("insert entity sign [%lu] to pv entity dedup set.", 
                        entity_sign);
                }
            }
        }
        if (adv->video_sign != 0) {
            video_sign_dedup_set.insert(adv->video_sign);
            CDEBUG_LOG("insert video_sign [%lu] to pv video sign dedup set.", adv->video_sign);
        }
        for (int i = 0; i < adv->pic_csid64.size(); ++i) {
            if (adv->pic_csid64[i] != 0) {
                csid_dedup_set.insert(adv->pic_csid64[i]);
                CDEBUG_LOG("insert csid [%lu] to pv csid dedup set.", adv->pic_csid64[i]);
            }
        }
        CDEBUG_LOG("insert adv idea_id[%lu] for subject[%s], brand[%s], title[%s], "
                "trade2[%u] dedup",
                adv->idea_id, adv->subject.c_str(),
                adv->brand.c_str(), adv->title.c_str(), adv->trade2);
        if (params->is_need_video_coldboot()
                && adv->is_hit_video_coldboot_support
                && adv->video_coldboot_ori_pricesort_score > 0) {
            adv->pricesort_score = adv->video_coldboot_ori_pricesort_score;
            adv->multarget_pricesort_score = adv->video_coldboot_ori_multarget_pricesort_score;
            adv->video_coldboot_ori_pricesort_score = 0;
            adv->video_coldboot_ori_multarget_pricesort_score = 0.0;
            adv->video_coldboot_support_ratio = 1.0;
            CDEBUG_LOG("adv[%lu] dedup_proc_quality reset cpm[%lu][%.2f] after video coldboot",
                    adv->idea_id, adv->pricesort_score, adv->multarget_pricesort_score);
        }
        iter++;
    }
    return 0;
}

int is_hit_trade_dedup(
        advt_data_t * adv,
        double ctr_thr,
        std::vector<std::string> trade2_vector,
        std::set<uint32_t> trade2_dedup_set) {
    if (trade2_vector.empty()) {
        return 0;
    }
    try {
        std::string adv_trade2 = boost::lexical_cast<std::string>(adv->trade2);
        std::vector<std::string>::iterator iter_tmp = find(trade2_vector.begin(),
            trade2_vector.end(), adv_trade2);
        if (iter_tmp == trade2_vector.end()) {
            return 0;
        }
    } catch (const boost::bad_lexical_cast &e) {
        CFATAL_LOG("exception:%s", e.what());
        return 1;
    }
    
    
    if (trade2_dedup_set.find(adv->trade2) == trade2_dedup_set.end()) {
        return 0;
    }
    return 1;
}

int is_hit_trade_datu_dedup(
        advt_data_t * adv,
        std::set<uint32_t> datu_trade2_dedup_set,
        std::vector<std::string> trade2_vector,
        std::vector<std::string> mt_id_vector) {
    if (trade2_vector.empty() || mt_id_vector.empty()) {
        CDEBUG_LOG("empty vector trade2[%u] mt_id[%u]", trade2_vector.size(), mt_id_vector.size());
        return 0;
    }
    std::string adv_trade2 = "";
    try {
        adv_trade2 = boost::lexical_cast<std::string>(adv->trade2);
        std::vector<std::string>::iterator iter_tmp = find(trade2_vector.begin(),
            trade2_vector.end(), adv_trade2);
        if (iter_tmp == trade2_vector.end()) {
            CDEBUG_LOG("trade2 not in trade2list adv_trade2[%s]", adv_trade2.c_str());
            return 0;
        }
    } catch (const boost::bad_lexical_cast &e) {
        CFATAL_LOG("exception:%s", e.what());
        return 1;
    }
    
    try {
        std::string adv_mt_id = boost::lexical_cast<std::string>(adv->mt_id);
        std::vector<std::string>::iterator iter_tmp_adv = find(mt_id_vector.begin(),
            mt_id_vector.end(), adv_mt_id);
        if (iter_tmp_adv == mt_id_vector.end()) {
            CDEBUG_LOG("mt id not in mt_id list adv_mt_id[%s]", adv_mt_id.c_str());
            return 0;
        }
        if (datu_trade2_dedup_set.find(adv->trade2) == datu_trade2_dedup_set.end()) {
            CDEBUG_LOG("trade2 did not occur before adv_trade2[%s]", adv_trade2.c_str());
            return 0;
        }
    } catch (const boost::bad_lexical_cast &e) {
        CFATAL_LOG("exception:%s", e.what());
        return 1;
    }
    return 1;
}

char MULTARGET_WEIGHT_PRICE_DICT[] = "multarget_weight_price_dict";
int cal_multarget_weight_price(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((q_ctx != NULL && params != NULL), -1, "q_ctx is null or params is null");
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    uint64_t frea_ideaid = TD(q_ctx)._latest_freq_control_idea.ideaid;
    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
        advt_data_t* adv = *iter;
        if(adv == NULL) {
            continue;
        }
        const feed::feedas::new_dict::z::MultargetWeightPriceDict::V* res_ptr = NULL;
        float weight_cpm = 0.0;
        if ((res_ptr = MultargetWeightPriceDict::seek(frea_ideaid, adv->idea_id)) != NULL) {
            weight_cpm = res_ptr->multarget_score();
            float random_num = 0.0;
            float weight_cpm_random_res = 0.0;
            float adv_multarget_weight_prob = 0.0;
            int adv_multarget_weight_randmax = RAND_MAX;
            std::srand(unsigned(std::time(0)));
            const double EPSILON = 1e-9;
            if(params->has_adv_multarget_weight_randmax() && fabs(params->adv_multarget_weight_randmax() - 0) > EPSILON) {
                adv_multarget_weight_randmax = params->adv_multarget_weight_randmax();
            }
            CDEBUG_LOG("hit frea_ideaid [%lu], candidate_ideaid [%lu]",frea_ideaid, adv->idea_id);
            for(int i = 0; i < params->adv_multarget_weight_level_size(); ++i) {
                CDEBUG_LOG("adv_multarget_weight_level[%u] value[%u]", i, params->adv_multarget_weight_level(i));
                if(weight_cpm > params->adv_multarget_weight_level(i)) {
                    if(i < params->adv_multarget_weight_prob_size()) {
                        adv_multarget_weight_prob = static_cast<float>(params->adv_multarget_weight_prob(i));
                        random_num = std::rand() / static_cast<float>(adv_multarget_weight_randmax);
                        if (FLAGS_bda_test) {
                            random_num = 0.0;
                        }
                        if(random_num > adv_multarget_weight_prob) {
                            adv->is_multarget_weight_score = true;
                            CDEBUG_LOG("set ture, frea_ideaid [%lu], candidate_ideaid [%lu]", frea_ideaid, adv->idea_id);
                        }
                    }
                    break;
                }
            }
        }
        if(adv->is_multarget_weight_score) {
            adv->multarget_weight_score = weight_cpm;
            CDEBUG_LOG("convert to weight cpm, frea_ideaid [%lu], candidate_ideaid [%lu]", frea_ideaid, adv->idea_id);
        }else{
            adv->multarget_weight_score = adv->multarget_pricesort_score;
            CDEBUG_LOG("not to weight cpm, frea_ideaid [%lu], candidate_ideaid [%lu]", frea_ideaid, adv->idea_id);
        }
        CDEBUG_LOG("adv ideaid[%lu], multarget_weight_score [%.2f]", adv->idea_id, adv->multarget_weight_score);
    }
    return 0;
}

int apk_name_dedup_filter(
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
    const char* app_sid = td.aspreq_data.chargelog[0].app_sid;
    const char* tu = td.aspreq_data.chargelog[0].tu;
    std::unordered_set<std::string> apk_name_set;
    std::unordered_set<std::string> app_id_set;
    const std::string& apk_name_dedup_appsid = params->apk_name_dedup_appsid();
    const std::string& apk_name_dedup_tu = params->apk_name_dedup_tu();
    if((g_switches_on(bes_apkname_dedup_tu) && (BesApknameDedupTuDict::seek(tu) != NULL)) ||
        (is_string_in_config(apk_name_dedup_appsid, app_sid) && is_string_in_config(apk_name_dedup_tu,tu))){
        CDEBUG_LOG("apk_name_dedup for appsid[%s], tu[%s]", app_sid, tu);

        if (g_switches_on(apk_dedup_sort_advlist)) {
            advlist->sort(multarget_cpm_compare);
            CDEBUG_LOG("apk dedup sort advlist");
        }
        for (iterator iter = advlist->begin(); iter != advlist->end();) {
            advt_data_t* adv = *iter;
            if (!adv) {
                ++iter;
                continue;
            }
            if (g_switches_on(bes_ios_appid_dedup) && td.aspreq_data.os_id != MOB_OS_ID_ANDROID) {
                if (adv->app_id.empty()) {
                    CDEBUG_LOG("besas: ios appid dedup find empty user_id[%u], unit_id",
                        adv->user_id, adv->unit_id);
                    ++iter;
                    continue;
                }
                CDEBUG_LOG("besas: ios dedup for app_id[%s]", adv->app_id.c_str());
                if (app_id_set.find(adv->app_id.c_str()) != app_id_set.end()){
                    CDEBUG_LOG("besas: ios dedup filter adv, app_id[%s]", adv->app_id.c_str());
                    DEBUG_RECORD_DELETED_ADV(*iter, "apk_name_dedup filter");
                    RECORD_ADV_MONITOR(q_ctx, *iter, APK_NAME_DEDUP_FLT_NUM, -1);
                    iter = advlist->delete_adv(iter, APK_NAME_DEDUP_FLT_NUM);
                    continue;
                } else{
                    CDEBUG_LOG("besas: insert_app_id_set, app_id[%s]", adv->app_id.c_str());
                    app_id_set.insert(adv->app_id.c_str());
                }
                ++iter;
            } else {
                if (adv->apk_name.empty()){
                    ++iter;
                    continue;
                }
                CDEBUG_LOG("apk_name_dedup for apk_name[%s]", adv->apk_name.c_str());
                if (apk_name_set.find(adv->apk_name.c_str()) != apk_name_set.end()){
                    CDEBUG_LOG("apk_name_dedup filter adv, apk_name[%s]", adv->apk_name.c_str());
                    DEBUG_RECORD_DELETED_ADV(*iter, "apk_name_dedup filter");
                    RECORD_ADV_MONITOR(q_ctx, *iter, APK_NAME_DEDUP_FLT_NUM, -1);
                    iter = advlist->delete_adv(iter, APK_NAME_DEDUP_FLT_NUM);
                    continue;
                } else{
                    CDEBUG_LOG("insert_apk_name_set, apk_name[%s]", adv->apk_name.c_str());
                    apk_name_set.insert(adv->apk_name.c_str());
                }
                ++iter;
            }
        }
    }
    return 0;
}

char USER_DEDUP_WHITELIST[] = "user_dedup_whitelist";
int set_dedup_whitelist_status(advt_data_t* adv, int src_id) {
    if (adv == nullptr) {
        CWARNING_LOG("adv is null");
        return -1;
    }
  
    std::tuple<uint32_t, uint64_t> keys[] = {{adv->user_id, 0}, {adv->user_id, src_id}};
    if (UserDedupWhiteList::seek_any(keys, 
            [&](const auto* item){
                adv->dedup_ignore_level = item->dedup_ignore_level();
                return true;
            })
        ) {
            CDEBUG_LOG("user[%lu] got dedup ignore level[%lu].", adv->user_id, adv->dedup_ignore_level);
        } else {
            CDEBUG_LOG("user[%lu] src_id[%d] not in whitelist.", adv->user_id, src_id);
        }   
    return 0;
}

REGISTER_PLUGIN_FUNCTION(cpm_transfer)
REGISTER_PLUGIN_FUNCTION(inheritance_dedup)
REGISTER_PLUGIN_FUNCTION(cal_multarget_weight_price)
REGISTER_PLUGIN_FUNCTION(dedup_video_split_and_truncate)
REGISTER_PLUGIN_FUNCTION(dedup_proc)
REGISTER_PLUGIN_FUNCTION(mt_dedup)
REGISTER_PLUGIN_FUNCTION(live_ads_dedup)
REGISTER_PLUGIN_FUNCTION(dedup_proc_quality)
REGISTER_PLUGIN_FUNCTION(dna_next_pv_cpm_revise)
REGISTER_PLUGIN_FUNCTION(program_adv_dedup)
REGISTER_PLUGIN_FUNCTION(apk_name_dedup_filter)
} // namespace feedas
} // namespace
