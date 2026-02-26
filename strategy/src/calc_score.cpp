#include "prepare.h"
#include "calc_score.h"
#include "feedas_defines.h"
#include "data_manager_module.h"
#include "strategy_plugin_manager.h"
#include "strategy_process_module.h"
#include "feedas_gflags.h"
#include "feedas_dict.h"
#include "feedas_debugpf_api.h"
#include "feedas_ubmonitor.h"
#include "data_prepare.h"
#include "bsl/var/GbkJsonDeserializer.h"
#include <xbuiltin/DictV2.h>
#include "req_process_module.h"
#include "price.h"

namespace feed {
namespace feedas {
extern char Bes_Eplay_Black_List_Dict[];
using im::remix::QueryContext;

extern char EPLAY_BLACKLIST_DICT[];
char EPLAY_CPM_RATIO_DICT[] = "eplay_cpm_ratio_dict";
char BES_EPLAY_DEEPQ_WHITELIST_DICT[] = "bes_eplay_deepq_whitelist_dict";
int calc_eplay_score(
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

    uint32_t src_id = 0;
    //使用run_level来获取srcid,插件能在gid和多广告位队列两种级别自适应
    src_id = get_src_by_run_level(q_ctx, gid, run_level);

   
    std::unordered_map<uint32_t, float> transtype_cpmratio_map;
    if (g_switches_on(enable_transtype_cpmratio)) {
        const SrcInfoDesc* src_info = PD()->get_src_info_conf(src_id);
        if (src_info != NULL) {
            const SrcParams& src_params = src_info->src_params();
                           
            for (size_t idx = 0; idx < src_params.transtype_cpmratio_size(); idx++) {
                const eplay_transtype_cpmratio_list& transtype_cpmratio = src_params.transtype_cpmratio(idx);
                int transtype = transtype_cpmratio.transtype();
                float cpmratio = transtype_cpmratio.cpmratio();

                transtype_cpmratio_map.emplace(std::make_pair(transtype, cpmratio));
                CDEBUG_LOG("trans_type[%d] eplay_cpm_ratio[%.2f]", 
                                                transtype, cpmratio);
            }
        }
    }

    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
        advt_data_t* adv = *iter;
        // 只对ocpc二阶段广告进行有效播放归因
        if (adv->bid_type != OCPC_BID_TYPE || adv->ocpc_level != OCPC_SECOND_LEVEL) {
            continue;
        }

        float max_eplay_duration_threshold = PD()->global_params_conf->max_eplay_duration_threshold();
        float min_eplay_duration_threshold = PD()->global_params_conf->min_eplay_duration_threshold();
        if (params->max_eplay_duration_threshold() > EPS) {
            max_eplay_duration_threshold = params->max_eplay_duration_threshold();
            adv->max_eplay_duration_threshold = max_eplay_duration_threshold;
        }
        if (params->min_eplay_duration_threshold() > EPS) {
            min_eplay_duration_threshold = params->min_eplay_duration_threshold();
            adv->min_eplay_duration_threshold = min_eplay_duration_threshold;
        }
        CDEBUG_LOG("adv[%lu] src_id[%u] max_threshold[%.2f], min_threshold[%.2f]",
            adv->unit_id, src_id, max_eplay_duration_threshold, min_eplay_duration_threshold);

        if (!g_switches_on(refactor_eplay_convq)) {
            if (EplayBlacklistDict::seek(USER_DIM, adv->user_id) != NULL ||
                EplayBlacklistDict::seek(UNIT_DIM, adv->unit_id) != NULL) {
                continue;
            }

            const std::string& use_eplay_gain_srcids = PD()->global_params_conf->use_eplay_gain_srcids();
            const std::string& use_eplay_gain_transforms = PD()->global_params_conf->use_eplay_gain_transforms();
            if (!is_src_in_config(use_eplay_gain_srcids, src_id) ||
                    !is_src_in_config(use_eplay_gain_transforms, adv->trans_form)) {
                continue;
            }

            // 不使用播放归因的转化类型
            const std::string& play_conv_transtype_blacklist = 
                            PD()->global_params_conf->play_conv_transtype_blacklist();
            if (is_intvalue_in_config(play_conv_transtype_blacklist, adv->trans_type)) {
                continue;
            }

            // 不生效类型 copy from lcx
            {
                std::tuple<uint32_t, uint64_t, uint32_t, uint32_t> new_keys[] = 
                    {
                        {USERID_DIM_NEW, adv->user_id, adv->cmatch, adv->trans_type},
                        {USERID_DIM_NEW, adv->user_id, 0, adv->trans_type},
                        {UNITID_DIM_NEW, adv->unit_id, adv->cmatch, adv->trans_type},
                        {UNITID_DIM_NEW, adv->unit_id, 0, adv->trans_type},
                        {ENTITY_DIM_NEW, adv->entity_id_new, adv->cmatch, adv->trans_type},
                        {ENTITY_DIM_NEW, adv->entity_id_new, 0, adv->trans_type},
                        {CMATCH_DIM_NEW, 0, adv->cmatch, adv->trans_type},
                    };
                if (BesEplayBlackListDict::seek_any(new_keys, 
                        [&](const auto* item) { 
                            return true; 
                        }) 
                    ) {
                    continue;
                }
            }

            // 老的变量，给后面配置有效播放归因使用
            adv->need_decode_duration = true;
        }

        // 如果不是请求视频模型的广告，跳过
        if (g_switches_on(refactor_eplay_convq) && !adv->is_need_eplay_convq) {
            continue;
        }

        // 计算有效播放带来的cpm增益
        float eplay_cpm_ratio = params->eplay_cpm_ratio() > EPS ? params->eplay_cpm_ratio() : 0.0;

        if (g_switches_on(enable_transtype_cpmratio)) {
            CDEBUG_LOG("before, idea:[%lu] trans_type:[%u] cpmratio:[%.2f]", 
                                                adv->idea_id, adv->trans_type, eplay_cpm_ratio);
                            
            auto transtype_it = transtype_cpmratio_map.find(adv->trans_type);
            if (transtype_it != transtype_cpmratio_map.end()) {
                eplay_cpm_ratio = transtype_it->second; 
                                                                                  
                CDEBUG_LOG("after, idea:[%lu] trans_type:[%u] cpmratio:[%.2f]", 
                                                    adv->idea_id, adv->trans_type, eplay_cpm_ratio);
            }
        }

        if (g_switches_on(refactor_eplay_convq)) {
            eplay_cpm_ratio *= adv->eplay_cpm_ratio; // 使用前面请求模型判断黑名单时拿到的ratio，未查到则是默认值1.0
            CDEBUG_LOG("ideaid[%lu] eplay_cpm_ratio[%f]", adv->idea_id, eplay_cpm_ratio);
        } else {
            if (g_switches_on(enable_eplay_cpm_ratio_dict)) {
                std::tuple<uint64_t, uint64_t> keys[] = 
                    {
                        {USER_DIM, adv->user_id},
                        {UNIT_DIM, adv->unit_id},
                    };
                float unit_user_eplay_cpm_ratio = 1.0;
                if (EplayCpmRatioDict::seek_any(keys,
                        [&](const auto* item) {
                            unit_user_eplay_cpm_ratio = item->value();
                            return true;
                        })
                    ) {
                    eplay_cpm_ratio = eplay_cpm_ratio * unit_user_eplay_cpm_ratio;
                    CDEBUG_LOG("userid[%lu] unitid[%lu] hit eplay cpm ratio dict, ratio [%.2f]", 
                            adv->user_id, adv->unit_id, unit_user_eplay_cpm_ratio);
                }
            }
        }
        // eplayq T变换幂次恒为1,不做调整
        adv->eplay_pricesort_q = convert_q(adv->ceplayq, Q_T_DFT_VALUE);
        CDEBUG_LOG("adv[%lu] ceplayq[%lu], eplay_pricesort_q[%u], eplay_convq[%u]",
                adv->unit_id, adv->ceplayq, adv->eplay_pricesort_q, adv->eplay_convq);

        if (g_switches_on(eplay_pricesortscore_use_pricesortq)) {
            adv->eplay_pricesort_q = adv->pricesort_q;
        }
        
        // 双出价下，eplay_pricesort_q != 1.0, 需要重新计算eplay_pricesort_score
        if (g_switches_on(add_eplay_deep_bid)) {
            if(g_switches_on(eplay_pricesortscore_use_pricesortq)){
                adv->eplay_pricesort_score =
                    (uint64_t)(adv->ocpc_bid * ((float)adv->eplay_convq / Q_FACTOR) * 
                    adv->pricesort_q * adv->reach_adjust_coe * adv->price_adjust_coe * 
                    adv->final_ocpx_bid_ratio * eplay_cpm_ratio);
            } else {
                // 不使用pricesortq计算eplay_pricesort_score（加深转之前的计算方式）
                adv->eplay_pricesort_score =
                    (uint64_t)(adv->ocpc_bid * ((float)adv->eplay_convq / 10) * 
                    adv->reach_adjust_coe * adv->price_adjust_coe * 
                    adv->final_ocpx_bid_ratio * eplay_cpm_ratio);
            }
        } else {
            adv->eplay_pricesort_score =
                    (uint64_t)(adv->ocpc_bid * ((float)adv->eplay_convq / Q_FACTOR) *
                    adv->eplay_pricesort_q * adv->reach_adjust_coe * adv->price_adjust_coe *
                    adv->final_ocpx_bid_ratio * eplay_cpm_ratio);
        }

        if (g_switches_on(eplay_charge_fix) && params->exchange_ratio_in_eplay_clk_cpm() > EPS) {
            uint64_t max_eplay_pricesort_score =
                (uint64_t)(params->exchange_ratio_in_eplay_clk_cpm() * adv->pricesort_score);
            if (adv->eplay_pricesort_score > max_eplay_pricesort_score) {
                adv->eplay_pricesort_score = max_eplay_pricesort_score;
                CDEBUG_LOG("adv[%lu] eplay_pricesort_score[%lu], pricesort_score[%lu]",
                        adv->unit_id, adv->eplay_pricesort_score, adv->pricesort_score); 
            }
        }

        // eplayq扶持, bid溢价
        adv->pricesort_score += adv->eplay_pricesort_score;
        adv->multarget_pricesort_score += (double)(adv->eplay_pricesort_score);
        
        if (g_switches_on(eplay_charge_fix)) {
            // eplay_cpm折合成点击出价,按照点击计费
            adv->eplay_bid = adv->pricesort_q <= 0 ? 0 :
                    static_cast<uint32_t>((double)(adv->eplay_pricesort_score) / adv->pricesort_q);
            CDEBUG_LOG("adv[%lu] pricesort_q[%lu], eplay_bid[%u] before eplay_bid_fix.",
                    adv->unit_id, adv->pricesort_q, adv->eplay_bid);

            // 对 adv->pricesort_q 做最小值截断，防止ctrq出现极低值导致bid极高，客户成本超出而索赔
            if (g_switches_on(eplay_bid_fix) && params->exchange_pricesortq_in_eplay() 
                    && adv->pricesort_q < params->exchange_pricesortq_in_eplay()) {
                uint64_t exchange_pricesortq = params->exchange_pricesortq_in_eplay();
                CDEBUG_LOG("adv[%lu] pricesort_q[%lu] < exchange_pricesortq_in_eplay[%lu]!", 
                    adv->unit_id, adv->pricesort_q, params->exchange_pricesortq_in_eplay());
                adv->eplay_bid = adv->pricesort_q <= 0 ? 0 :
                    static_cast<uint32_t>((double)(adv->eplay_pricesort_score) / exchange_pricesortq);
                CDEBUG_LOG("adv[%lu] eplay_bid[%u] after eplay_bid_fix!",
                    adv->unit_id, adv->eplay_bid);
            }
            // 双出价 deep_bid 计算
            if (g_switches_on(add_eplay_deep_bid) && adv->is_ocpc_deep) {
                uint32_t deep_bid = 0;
                {
                    if (g_switches_on(eplay_deep_bid_repair)) {
                        deep_bid = adv->pricesort_q <= 0 ? 0 :
                            (uint32_t)(adv->deep_ocpc_bid * ((float)adv->ceplayq / Q_FACTOR) * 
                            ((float)adv->eplay_convq / Q_FACTOR) / ((float)adv->pricesort_q / Q_FACTOR));
                    } else {
                        deep_bid = (uint32_t)(adv->deep_ocpc_bid * ((float)adv->ceplayq / Q_FACTOR) * 
                            ((float)adv->eplay_convq / Q_FACTOR));
                    }
                }
                
                // debug value for deep_bid
                CDEBUG_LOG("adv[%lu] deep_ocpc_bid[%u], eplay_deep_convq[%lu], eplay_convq[%u]", 
                    adv->idea_id, adv->deep_ocpc_bid, adv->ceplayq, adv->eplay_convq);

                adv->eplay_deep_bid = deep_bid;
                CDEBUG_LOG("adv[%lu],eplay_convq[%u],eplay_deep_convq[%lu], eplay_bid[%u], deep_eplay_bid[%u]",
                    adv->idea_id, adv->eplay_convq, adv->ceplayq, adv->eplay_bid, adv->eplay_deep_bid);
            }
            
            adv->bid += adv->eplay_bid; 
            CDEBUG_LOG("adv[%lu] pricesort_q[%lu], eplay_bid[%u], bid[%u]",
                    adv->unit_id, adv->pricesort_q, adv->eplay_bid, adv->bid());
            if (g_switches_on(enable_float_bid)) {
                adv->float_bid += adv->eplay_bid; 
                CDEBUG_LOG("adv[%lu] pricesort_q[%lu], eplay_bid[%u], float_bid[%f]",
                    adv->unit_id, adv->pricesort_q, adv->eplay_bid, adv->float_bid);
            }
        }
        
        CDEBUG_LOG("adv[%lu] eplayq[%u], ceplayq[%u], eplay_pricesort_q[%lu], eplay_convq[%u], "
                "eplay_pricesort_score[%lu], pricesort_score[%lu], "
                "eplay_cpm_ratio[%.2f], multarget_pricesort_score[%.2f]",
                adv->unit_id, adv->eplayq, adv->ceplayq, adv->eplay_pricesort_q, adv->eplay_convq,
                adv->eplay_pricesort_score, adv->pricesort_score,
                eplay_cpm_ratio, adv->multarget_pricesort_score);
    }
    return 0;
}

char ESHOW_CPM_RATIO_DICT[] = "eshow_cpm_ratio_dict";
int calc_eshow_score(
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

    uint32_t src_id = 0;
    //使用run_level来获取srcid,插件能在gid和多广告位队列两种级别自适应
    src_id = get_src_by_run_level(q_ctx, gid, run_level);
    
    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
        advt_data_t* adv = *iter;

        std::string attribution_eshow_srcids = PD()->global_params_conf->attribution_eshow_srcids();
        if (is_src_in_config(attribution_eshow_srcids, src_id)){
            adv->attribution_eshow_score = HIGH_FLOW_CLASS;
            CDEBUG_LOG("adv[%lu] is HIGH_FLOW_CLASS, attribute_list[%u]", 
                    adv->unit_id, adv->attribute_list);
        }

        // 只对ocpc二阶段&选择曝光归因&高流量等级的src_id的广告进行曝光归因
        if (adv->bid_type != OCPC_BID_TYPE || adv->ocpc_level != OCPC_SECOND_LEVEL
                || (adv->attribute_list & ESHOW_ATTRIBUTION) != ESHOW_ATTRIBUTION
                || adv->attribution_eshow_score != HIGH_FLOW_CLASS) {
            continue;
        }

        // 计算除点击和播放之外的曝光带来的cpm增益
        float eshow_cpm_ratio = params->eshow_cpm_ratio() > EPS ? params->eshow_cpm_ratio() : 0.0;
        if (g_switches_on(eshow_convq_dict)) {
            const feed::feedas::new_dict::z::EshowCpmRatioDict::V* res_ptr = NULL;
            if ((res_ptr = EshowCpmRatioDict::seek(USER_DIM, adv->user_id)) != NULL) {
                eshow_cpm_ratio = res_ptr->value();
                CDEBUG_LOG("adv[%lu] get eshow cpm ratio[%.2f]", adv->user_id, eshow_cpm_ratio);
            } else if ((res_ptr = EshowCpmRatioDict::seek(ENTITY_DIM, adv->entity_id_new)) != NULL) {
                eshow_cpm_ratio = res_ptr->value();
                CDEBUG_LOG("adv[%lu] entity_id_new[%lu] get eshow cpm ratio[%.2f]",
                        adv->user_id, adv->entity_id_new, eshow_cpm_ratio);
            }
        }
        if (g_switches_on(repair_eshow_pricesort_score)){
            adv->eshow_pricesort_score =
                (uint64_t)(adv->ocpc_bid * ((float)adv->eshow_convq / ESHOW_Q_FACTOR) *
                adv->reach_adjust_coe * adv->price_adjust_coe *
                adv->final_ocpx_bid_ratio * eshow_cpm_ratio);
        } else {
            uint32_t ori_bid = adv->ocpc_bid * ((float)adv->roiq / Q_FACTOR);
            // 计算bid调整前后的差异
            float eshow_bid_ratio = ori_bid > 0 ? ((float)adv->bid / ori_bid) : 1.0;
            adv->eshow_pricesort_score =
                (uint64_t)(adv->ocpc_bid * ((float)adv->eshow_convq / ESHOW_Q_FACTOR) *
                eshow_bid_ratio * eshow_cpm_ratio);
        }
        CDEBUG_LOG("adv[%lu] eshow_pricesort_score[%llu]",
                adv->unit_id, adv->eshow_pricesort_score);

        adv->pricesort_score += adv->eshow_pricesort_score;
        adv->multarget_pricesort_score += (double)(adv->eshow_pricesort_score);

        // eshow_cpm折合成点击出价,按照点击计费
        adv->eshow_bid = adv->pricesort_q <= 0 ? 0 :
                static_cast<uint32_t>((double)adv->eshow_pricesort_score / adv->pricesort_q);
        adv->bid += adv->eshow_bid;
        CDEBUG_LOG("adv[%lu] pricesort_q[%lu], eshow_bid[%u], bid[%u]",
                adv->unit_id, adv->pricesort_q, adv->eshow_bid, adv->bid());

        CDEBUG_LOG("adv[%lu] eshow_convq[%llu], eshow_cpm_ratio[%.2f], "
                "eshow_pricesort_score[%llu], pricesort_score[%llu], multarget_pricesort_score[%.2f]",
                adv->unit_id, adv->eshow_convq, eshow_cpm_ratio,
                adv->eshow_pricesort_score, adv->pricesort_score, adv->multarget_pricesort_score);
    }
    return 0;
}

int calc_eplayq_cpm(advt_data_t *cur_adv, QueryContext* q_ctx, const PluginParams* params) {
    if (cur_adv->ocpc_level != OCPC_SECOND_LEVEL || cur_adv->bid_type != OCPC_BID_TYPE) {
        // 非ocpc二阶段, return 0
        CDEBUG_LOG("adv[%lu] not ocpc second level, skip", cur_adv->winfo_id);
        return 0;    
    }
    float base_ratio = 1.0;
    float w_cpm_eplayq = 1.0;
    double eplayq_ratio = (double)cur_adv->eplay_bid * cur_adv->pricesort_q;
    cur_adv->bes_unify_rank.eplayq_score = w_cpm_eplayq * eplayq_ratio;

    if (eplayq_ratio < EPS){
        return 0;
    }

    // 赋值统一排序字段
    cur_adv->bes_unify_rank.unify_rank_type = 
                    cur_adv->bes_unify_rank.unify_rank_type | BES_UNIFY_RANK_TYPE_BIT(BES_RANK_EPLAYQ_BIT);
    cur_adv->bes_unify_rank.rank_q_value_vector[BES_RANK_EPLAYQ_BIT] = cur_adv->eplay_convq;
    cur_adv->bes_unify_rank.rank_base_ratio_vector[BES_RANK_EPLAYQ_BIT] = base_ratio;
    cur_adv->bes_unify_rank.rank_w_cpm_vector[BES_RANK_EPLAYQ_BIT] = w_cpm_eplayq;
    cur_adv->bes_unify_rank.multarget_score_vector[BES_RANK_EPLAYQ_BIT] = 
                cur_adv->bes_unify_rank.eplayq_score;
    CDEBUG_LOG("calc_eplayq_cpm: adv[%lu], base_ratio[%.4f] eplay_convq[%lu] eplayq_ratio[%.4f] "
            "w_cpm_eplayq[%.2f] eplayq_score[%.2f] unify_rank_type[%u] " 
            "rank_q_value_vector->[%lu] rank_base_ratio_vector->[%.4f] "
            "rank_w_cpm_vector->[%.2f] multarget_score_vector->[%.2f]",
            cur_adv->idea_id, base_ratio, cur_adv->eplay_convq, eplayq_ratio, w_cpm_eplayq,
            cur_adv->bes_unify_rank.eplayq_score, cur_adv->bes_unify_rank.unify_rank_type,
            cur_adv->bes_unify_rank.rank_q_value_vector[BES_RANK_EPLAYQ_BIT],
            cur_adv->bes_unify_rank.rank_base_ratio_vector[BES_RANK_EPLAYQ_BIT],
            cur_adv->bes_unify_rank.rank_w_cpm_vector[BES_RANK_EPLAYQ_BIT],
            cur_adv->bes_unify_rank.multarget_score_vector[BES_RANK_EPLAYQ_BIT]);

    
    // 叠加计算multarget_score
    CDEBUG_LOG("calc_eplayq_cpm: after adv[%lu], multarget_score[%.2f] eplayq_score[%.2f]", 
            cur_adv->winfo_id, cur_adv->bes_unify_rank.multarget_score,
            cur_adv->bes_unify_rank.eplayq_score); 

    return 0;
}

char CAL_DEEPROIQ_SCORE_PARAM_DICT[] = "cal_deeproiq_score_param_dict";
int calc_deeproiq_cpm(advt_data_t *cur_adv, QueryContext* q_ctx, const PluginParams* params) {
    if (cur_adv->ocpc_level != OCPC_SECOND_LEVEL || cur_adv->bid_type != OCPC_BID_TYPE 
            || cur_adv->is_ocpc_deep != true) {
        // not ocpc deep adv, return 0
        CDEBUG_LOG("adv[%lu] not ocpc deep adv, skip", cur_adv->winfo_id);
        return 0;    
    }
   
    uint64_t user_id = cur_adv->user_id;
    uint64_t unit_id = cur_adv->unit_id;
    uint32_t deep_trans_type = cur_adv->deep_trans_type;
    char* tu = TD(q_ctx).aspreq_data.chargelog[0].tu;
    char* app_sid = TD(q_ctx).aspreq_data.chargelog[0].app_sid;
    int64_t bes_level = (int64_t)TD(q_ctx).aspreq_data.bes_stra.bes_level;
    uint32_t srcid = (uint32_t)TD(q_ctx).aspreq_data.src_id[0];

    double w_cpm_deeproiq = 0.0;
    double base_ratio = 0.0;

    std::tuple<uint64_t, uint64_t, uint32_t, char*, char*, int64_t, uint32_t> keys[] = 
        {
            {user_id, unit_id, deep_trans_type, tu, app_sid, bes_level, srcid},
            {user_id, unit_id, deep_trans_type, "*", "*", -1, srcid},
            {user_id, 0, deep_trans_type, tu, "*", -1, srcid},
            {user_id, 0, deep_trans_type, "*", "*", -1, srcid},
            {0, 0, 0, tu, app_sid, bes_level, srcid},
            {0, 0, 0, "*", app_sid, bes_level, srcid},
            {0, 0, 0, "*", "*", bes_level, srcid},
            {0, 0, 0, "*", "*", -1, srcid},
        };
        
    if (CalDeepRoiqScoreParamDict::seek_any(keys, [&](const auto* item) {
                w_cpm_deeproiq = item->w_cpm_deeproiq();
                base_ratio = item->base_ratio();
                return true;
            })
        ) {
            CDEBUG_LOG("adv[%lu] hit dict, w_cpm_deeproiq[%.4f], base_ratio[%.4f]", 
                    cur_adv->winfo_id, w_cpm_deeproiq, base_ratio);
    } else {
        CDEBUG_LOG("adv[%lu] cannot find deeproiq_score keys", cur_adv->winfo_id);
        return -1;
    }
    
    cur_adv->bes_unify_rank.deeproiq_score = 0.0;
    if (cur_adv->deeproiq >= 0 && cur_adv->deeproiq <= Q_FACTOR) {
        double deeproiq_ratio = static_cast<double>(cur_adv->deeproiq) / Q_FACTOR - base_ratio;
        deeproiq_ratio = std::min(deeproiq_ratio, params->deeproiq_ratio_upper_bound());
        deeproiq_ratio = std::max(deeproiq_ratio, params->deeproiq_ratio_lower_bound());
        cur_adv->bes_unify_rank.deeproiq_score = w_cpm_deeproiq * deeproiq_ratio;

        // 对于deeproiq_ratio小于下限的，不进行打点，即非统一排序框架作用面
        if (g_switches_on(modify_correct_unify_rank_type)) {
            if (fabs(deeproiq_ratio - params->deeproiq_ratio_lower_bound()) < EPS) {
                CDEBUG_LOG("deeproiq_ratio is less than lower_bound");
                return 0;
            }
        }
        // 赋值统一排序字段
        cur_adv->bes_unify_rank.unify_rank_type = 
                        cur_adv->bes_unify_rank.unify_rank_type | BES_UNIFY_RANK_TYPE_BIT(BES_RANK_DEEPROIQ_BIT);
        cur_adv->bes_unify_rank.rank_q_value_vector[BES_RANK_DEEPROIQ_BIT] = cur_adv->deeproiq;
        cur_adv->bes_unify_rank.rank_base_ratio_vector[BES_RANK_DEEPROIQ_BIT] = base_ratio;
        cur_adv->bes_unify_rank.rank_w_cpm_vector[BES_RANK_DEEPROIQ_BIT] = w_cpm_deeproiq;
        cur_adv->bes_unify_rank.multarget_score_vector[BES_RANK_DEEPROIQ_BIT] = 
                    cur_adv->bes_unify_rank.deeproiq_score;
        CDEBUG_LOG("bes rank score: adv[%lu], base_ratio[%.4f] deeproiq[%lu] deeproiq_ratio[%.4f] "
                "w_cpm_deeproiq[%.2f] deeproiq_score[%.2f] unify_rank_type[%u] " 
                "rank_q_value_vector->[%lu] rank_base_ratio_vector->[%.4f] "
                "rank_w_cpm_vector->[%.2f] multarget_score_vector->[%.2f]",
                cur_adv->idea_id, base_ratio, cur_adv->deeproiq, deeproiq_ratio, w_cpm_deeproiq,
                cur_adv->bes_unify_rank.deeproiq_score, cur_adv->bes_unify_rank.unify_rank_type,
                cur_adv->bes_unify_rank.rank_q_value_vector[BES_RANK_DEEPROIQ_BIT],
                cur_adv->bes_unify_rank.rank_base_ratio_vector[BES_RANK_DEEPROIQ_BIT],
                cur_adv->bes_unify_rank.rank_w_cpm_vector[BES_RANK_DEEPROIQ_BIT],
                cur_adv->bes_unify_rank.multarget_score_vector[BES_RANK_DEEPROIQ_BIT]);
    }
    
    // 叠加计算multarget_score
    cur_adv->bes_unify_rank.multarget_score += cur_adv->bes_unify_rank.deeproiq_score;
    CDEBUG_LOG("adv[%lu], multarget_score[%.2f] deeproiq_score[%.2f]", 
            cur_adv->winfo_id, cur_adv->bes_unify_rank.multarget_score,
            cur_adv->bes_unify_rank.deeproiq_score); 

    return 0;
}

char CAL_RECALLQ_SCORE_PARAM_DICT[] = "cal_recallq_score_param_dict";
int calc_recallq_cpm(advt_data_t *cur_adv, QueryContext* q_ctx, const PluginParams* params) {
    if (cur_adv->ocpc_level != OCPC_SECOND_LEVEL || cur_adv->bid_type != OCPC_BID_TYPE) {
        // not recallq adv, return 0
        CDEBUG_LOG("adv[%lu] not ocpc second level, skip", cur_adv->winfo_id);
        return 0;    
    }
   
    int64_t mining_type = (int64_t)cur_adv->mining_type;
    uint64_t user_id = cur_adv->user_id;
    int64_t src_id = (int64_t)TD(q_ctx).aspreq_data.src_id[0];

    double w_cpm_recallq = 0.0;
    double base_ratio = 0.0;
    std::tuple<int64_t, uint64_t, int64_t> keys[] = 
        {
            {mining_type, user_id, src_id},
            {-1, user_id, src_id},
            {mining_type, 0, src_id},
            {mining_type, 0, 0},
        };
        
    if (CalRecallqScoreParamDict::seek_any(keys, [&](const auto* item) {
                w_cpm_recallq = item->w_cpm_recallq();
                base_ratio = item->base_ratio();
                return true;
            })
        ) {
            CDEBUG_LOG("adv[%lu] hit dict, w_cpm_recallq[%.4f], base_ratio[%.4f]", 
                    cur_adv->winfo_id, w_cpm_recallq, base_ratio);
    } else {
        CDEBUG_LOG("adv[%lu] cannot find recallq_score keys", cur_adv->winfo_id);
        return -1;
    }
    
    cur_adv->bes_unify_rank.recallq_score = 0.0;
    if (cur_adv->recallq >= 0 && cur_adv->recallq <= Q_FACTOR) {
        double recallq_ratio = static_cast<double>(cur_adv->recallq) / Q_FACTOR - base_ratio;
        recallq_ratio = std::min(recallq_ratio, params->recallq_ratio_upper_bound());
        recallq_ratio = std::max(recallq_ratio, params->recallq_ratio_lower_bound());
        cur_adv->bes_unify_rank.recallq_score = w_cpm_recallq * recallq_ratio;

        // 对于recallq_ratio小于下限的，不落入simu打点字段，即非统一排序框架作用面
        if (g_switches_on(modify_correct_unify_rank_type)) {
            if (fabs(recallq_ratio - params->recallq_ratio_lower_bound()) < EPS) {
                CDEBUG_LOG("recallq_ratio is less than lower_bound");
                return 0;
            }
        }

        // 赋值统一排序字段
        cur_adv->bes_unify_rank.unify_rank_type = 
                        cur_adv->bes_unify_rank.unify_rank_type | BES_UNIFY_RANK_TYPE_BIT(BES_RANK_RECALLQ_BIT);
        cur_adv->bes_unify_rank.rank_q_value_vector[BES_RANK_RECALLQ_BIT] = cur_adv->recallq;
        cur_adv->bes_unify_rank.rank_base_ratio_vector[BES_RANK_RECALLQ_BIT] = base_ratio;
        cur_adv->bes_unify_rank.rank_w_cpm_vector[BES_RANK_RECALLQ_BIT] = w_cpm_recallq;
        cur_adv->bes_unify_rank.multarget_score_vector[BES_RANK_RECALLQ_BIT] = 
                    cur_adv->bes_unify_rank.recallq_score;
        CDEBUG_LOG("bes rank score: adv[%lu], base_ratio[%.4f] recallq[%lu] recallq_ratio[%.4f] "
                "w_cpm_recallq[%.2f] recallq_score[%.2f] unify_rank_type[%u] " 
                "rank_q_value_vector->[%lu] rank_base_ratio_vector->[%.4f] "
                "rank_w_cpm_vector->[%.2f] multarget_score_vector->[%.2f]",
                cur_adv->idea_id, base_ratio, cur_adv->recallq, recallq_ratio, w_cpm_recallq,
                cur_adv->bes_unify_rank.recallq_score, cur_adv->bes_unify_rank.unify_rank_type,
                cur_adv->bes_unify_rank.rank_q_value_vector[BES_RANK_RECALLQ_BIT],
                cur_adv->bes_unify_rank.rank_base_ratio_vector[BES_RANK_RECALLQ_BIT],
                cur_adv->bes_unify_rank.rank_w_cpm_vector[BES_RANK_RECALLQ_BIT],
                cur_adv->bes_unify_rank.multarget_score_vector[BES_RANK_RECALLQ_BIT]);
    }
    
    // 叠加计算multarget_score
    cur_adv->bes_unify_rank.multarget_score += cur_adv->bes_unify_rank.recallq_score;
    CDEBUG_LOG("adv[%lu], multarget_score[%.2f] recallq_score[%.2f]", 
            cur_adv->winfo_id, cur_adv->bes_unify_rank.multarget_score,
            cur_adv->bes_unify_rank.recallq_score); 

    return 0;
}

char CAL_CPM_ASSISTQ_PARAM_DICT[] = "cal_assistq_score_param_dict";
int calc_assistq_cpm(advt_data_t *cur_adv, QueryContext* q_ctx, const PluginParams* params) {
    if (cur_adv->ocpc_level != OCPC_SECOND_LEVEL || cur_adv->bid_type != OCPC_BID_TYPE) {
        // not assistq adv, return 0
        CDEBUG_LOG("adv[%lu] not ocpc second level, skip", cur_adv->winfo_id);
        return 0;    
    }
   
    int64_t mining_type = (int64_t)cur_adv->mining_type;
    uint64_t userid = cur_adv->user_id;
    uint64_t planid = cur_adv->plan_id;
    uint64_t unitid = cur_adv->unit_id;
    char* tu = TD(q_ctx).aspreq_data.chargelog[0].tu;
    char* app_sid = TD(q_ctx).aspreq_data.chargelog[0].app_sid;
    int64_t bes_level = (int64_t)TD(q_ctx).aspreq_data.bes_stra.bes_level;
    int64_t srcid = (int64_t)TD(q_ctx).aspreq_data.src_id[0];

    double w_cpm_assistq = 0.0;
    double base_ratio = 0.0;
    if (g_switches_on(calc_new_param_v1)) {
        std::tuple<int64_t, uint64_t, uint64_t, uint64_t, char*, char*, int64_t, int64_t> new_keys[] = 
            {
                {mining_type, userid, planid, unitid, tu, app_sid, bes_level, srcid},
                {-1, userid, planid, unitid, "*", "*", -1, srcid},
                {mining_type, userid, 0, 0, "*", "*", -1, srcid},
                {-1, userid, 0, 0, "*", "*", -1, srcid},
                {mining_type, 0, 0, 0, "*", "*", -1, srcid},
                {-1, 0, 0, 0, tu, app_sid, bes_level, srcid},
                {-1, 0, 0, 0, "*", app_sid, bes_level, srcid},
                {-1, 0, 0, 0, "*", "*", bes_level, srcid},
                {-1, 0, 0, 0, "*", "*", bes_level, -1},
                {-1, 0, 0, 0, "*", "*", -1, srcid}
            };
        
        if (CalAssistqScoreParamDict::seek_any(new_keys,
                [&](const auto* item) {
                    w_cpm_assistq = item->w_cpm_assistq();
                    base_ratio = item->base_ratio();
                    return true;
                })
            ) {
                CDEBUG_LOG("adv[%lu] hit dict, w_cpm_assistq[%lf], base_ratio[%lf]", 
                        cur_adv->winfo_id, w_cpm_assistq, base_ratio);
        } else {
            CDEBUG_LOG("adv[%lu] hit dict, cannot find assistq_score keys", cur_adv->winfo_id);
            return -1;
        }
    } else {
    std::tuple<int64_t, uint64_t, uint64_t, uint64_t, char*, char*, int64_t, int64_t> keys[] = 
            {
                {mining_type, userid, planid, unitid, tu, app_sid, bes_level, srcid},
                {-1, userid, planid, unitid, "*", "*", -1, srcid},
                {-1, userid, planid, 0, "*", "*", -1, srcid},
                {-1, userid, 0, 0, "*", "*", -1, srcid},
                {mining_type, 0, 0, 0, "*", "*", -1, srcid},
                {-1, 0, 0, 0, tu, app_sid, bes_level, srcid},
                {-1, 0, 0, 0, "*", app_sid, bes_level, srcid},
                {-1, 0, 0, 0, "*", "*", bes_level, srcid},
                {-1, 0, 0, 0, "*", "*", bes_level, -1},
                {-1, 0, 0, 0, "*", "*", -1, srcid}
            };
        if (CalAssistqScoreParamDict::seek_any(keys,
                [&](const auto* item) {
                    w_cpm_assistq = item->w_cpm_assistq();
                    base_ratio = item->base_ratio();
                    return true;
                })
            ) {
                CDEBUG_LOG("adv[%lu], w_cpm_assistq[%lf], base_ratio[%lf]", 
                        cur_adv->winfo_id, w_cpm_assistq, base_ratio);
        } else {
            CDEBUG_LOG("adv[%lu], cannot find assistq_score keys", cur_adv->winfo_id);
            return -1;
        }
    }

    if (g_switches_on(calc_assistq_cpm_v1)) {
        cur_adv->bes_unify_rank.assistq_score = 0.0;
        uint32_t assistq = 0;
        bool is_valid_assistq = false;

        for (uint32_t i = 0; i < ASSISTQ_VALUE_SIZE && i < PD()->global_params_conf->assistq_num(); ++i) {
            assist_q_value_t &assistq_value = cur_adv->assistq_value[i];
            if (assistq_value.valid == false || assistq_value.qvalue <= 0
                    || assistq_value.params.his_val <= 0) {
                CDEBUG_LOG("invalid assistq_type[%u]", i);
                continue;
            }

            is_valid_assistq = true;
            double assistq_ratio = static_cast<double>(assistq_value.qvalue) / Q_FACTOR - base_ratio;
            assistq_ratio = std::min(assistq_ratio, params->assistq_ratio_upper_bound());
            assistq_ratio = std::max(assistq_ratio, params->assistq_ratio_lower_bound());
            double assistq_score = w_cpm_assistq * assistq_ratio;
        
            if (assistq_score > cur_adv->bes_unify_rank.assistq_score) {
                cur_adv->bes_unify_rank.assistq_score = assistq_score;
                cur_adv->bes_unify_rank.assistq_score_model_id = assistq_value.model_id;
                assistq = assistq_value.qvalue;
            }
        }

        // 赋值统一排序相关字段
        if (is_valid_assistq) {
            // 对于assistq_score小于下限的，不落入simu打点字段，即非统一排序框架作用面
            if (g_switches_on(modify_correct_unify_rank_type)) {
                // 对于助攻利用assistq_score来判断
                if (fabs(cur_adv->bes_unify_rank.assistq_score - params->assistq_ratio_lower_bound()) < EPS) {
                    CDEBUG_LOG("assistq_score is less than lower_bound");
                    return 0;
                }
            }

            cur_adv->bes_unify_rank.unify_rank_type = 
                    cur_adv->bes_unify_rank.unify_rank_type | BES_UNIFY_RANK_TYPE_BIT(BES_RANK_ASSISTQ_BIT);
            cur_adv->bes_unify_rank.rank_q_value_vector[BES_RANK_ASSISTQ_BIT] = assistq;
            cur_adv->bes_unify_rank.rank_base_ratio_vector[BES_RANK_ASSISTQ_BIT] = base_ratio;
            cur_adv->bes_unify_rank.rank_w_cpm_vector[BES_RANK_ASSISTQ_BIT] = w_cpm_assistq;
            cur_adv->bes_unify_rank.multarget_score_vector[BES_RANK_ASSISTQ_BIT] =  
                        cur_adv->bes_unify_rank.assistq_score;
            CDEBUG_LOG("bes rank score: adv[%lu], base_ratio[%.4f] assistq[%lu] "
                    "w_cpm_assistq[%.2f] assistq_score[%.2f] unify_rank_type[%u] " 
                    "rank_q_value_vector->[%lu] rank_base_ratio_vector->[%.4f] "
                    "rank_w_cpm_vector->[%.2f] multarget_score_vector->[%.2f]",
                    cur_adv->idea_id, base_ratio, assistq, w_cpm_assistq,
                    cur_adv->bes_unify_rank.assistq_score, cur_adv->bes_unify_rank.unify_rank_type,
                    cur_adv->bes_unify_rank.rank_q_value_vector[BES_RANK_ASSISTQ_BIT],
                    cur_adv->bes_unify_rank.rank_base_ratio_vector[BES_RANK_ASSISTQ_BIT],
                    cur_adv->bes_unify_rank.rank_w_cpm_vector[BES_RANK_ASSISTQ_BIT],
                    cur_adv->bes_unify_rank.multarget_score_vector[BES_RANK_ASSISTQ_BIT]);
        }

        // 叠加计算multarget_score
        cur_adv->bes_unify_rank.multarget_score += cur_adv->bes_unify_rank.assistq_score;
        CDEBUG_LOG("adv[%lu] assistq_score[%.2f] multarget_score[%.2f]",
                cur_adv->idea_id, cur_adv->bes_unify_rank.assistq_score,
                cur_adv->bes_unify_rank.multarget_score); 
    } else {
        cur_adv->assistq_score = 0.0;
        uint32_t assistq = 0;
    
        for (uint32_t i = 0; i < ASSISTQ_VALUE_SIZE && i < PD()->global_params_conf->assistq_num(); ++i) {
            assist_q_value_t &assistq_value = cur_adv->assistq_value[i];
            if (assistq_value.valid == false || assistq_value.qvalue <= 0
                    || assistq_value.params.his_val <= 0) {
                CDEBUG_LOG("invalid assistq_type[%u]", i);
            }
        
            double assistq_ratio = static_cast<double>(assistq_value.qvalue) / Q_FACTOR - base_ratio;
            assistq_ratio = std::min(assistq_ratio, params->assistq_ratio_upper_bound());
            assistq_ratio = std::max(assistq_ratio, params->assistq_ratio_lower_bound());
            double assistq_score = w_cpm_assistq * assistq_ratio;
        
            if (assistq_score > cur_adv->assistq_score) {
                cur_adv->assistq_score = assistq_score;
                cur_adv->assistq_score_model_id = assistq_value.model_id;
                assistq = assistq_value.qvalue;
            }
        }
        cur_adv->multarget_score += cur_adv->assistq_score;
        CDEBUG_LOG("adv[%lu], assistq[%u], assistq_score[%lf], "
                "assistq_model_id[%d], multarget_score[%lf]",
                cur_adv->winfo_id, assistq, cur_adv->assistq_score,
                cur_adv->assistq_score_model_id, cur_adv->multarget_score);   
    }

    return 0;
}

// 综合排序 依据场景设置统一ratio
char BES_SCENE_RATIO_DICT[] = "bes_scene_ratio_dict";
int bes_scene_unify_ratio(advt_data_t *cur_adv, QueryContext* q_ctx) {
    if (cur_adv == NULL) {
        CWARNING_LOG("adv_ptr is null");    
        return -1;
    }

    if (cur_adv->ocpc_level != OCPC_SECOND_LEVEL || cur_adv->bid_type != OCPC_BID_TYPE) {
        CDEBUG_LOG("adv[%lu] not ocpc second level, skip bes_scene ratio", cur_adv->winfo_id);
        return 0;
    }

    uint64_t user_id = cur_adv->user_id;
    uint64_t unit_id = cur_adv->unit_id;
    char* tu = TD(q_ctx).aspreq_data.chargelog[0].tu;
    char* app_sid = TD(q_ctx).aspreq_data.chargelog[0].app_sid;
    int64_t bes_level = (int64_t)TD(q_ctx).aspreq_data.bes_stra.bes_level;
    uint32_t srcid = (uint32_t)TD(q_ctx).aspreq_data.src_id[0];

    std::tuple<uint64_t, uint64_t, char*, char*, int64_t, uint32_t> keys[] = 
        {
            {user_id, unit_id, tu, app_sid, bes_level, srcid},
            {user_id, unit_id, "*", "*", -1, srcid},
            {user_id, 0, tu, "*", -1, srcid},
            {user_id, 0, "*", "*", -1, srcid},
            {0, 0, tu, app_sid, bes_level, srcid},
            {0, 0, "*", app_sid, bes_level, srcid},
            {0, 0, "*", "*", bes_level, srcid},
            {0, 0, "*", "*", -1, srcid},
        };
        
    if (BesSceneRatioDict::seek_any(keys, [&](const auto* item) {
                cur_adv->bes_unify_rank.bes_scene_ratio = item->bes_scene_ratio();
                return true;
            })
        ) {
            CDEBUG_LOG("adv[%lu] hit dict, bes_scene_ratio[%.4f]",
                    cur_adv->winfo_id, cur_adv->bes_unify_rank.bes_scene_ratio);
    } else {
        CDEBUG_LOG("adv[%lu] cannot find bes_scene_ratio keys", cur_adv->winfo_id);
        return 0;
    }

    // 修正multarget_score,先记录修正前数据打点，后进行修正
    cur_adv->bes_unify_rank.before_multarget_score = cur_adv->bes_unify_rank.multarget_score;
    cur_adv->bes_unify_rank.multarget_score = cur_adv->bes_unify_rank.bes_scene_ratio * 
                cur_adv->bes_unify_rank.before_multarget_score;
    CDEBUG_LOG("adv[%lu] before_multarget_score[%.2f] bes_scene_ratio[%.4f] multarget_score[%.2f]",
            cur_adv->idea_id, cur_adv->bes_unify_rank.before_multarget_score, 
            cur_adv->bes_unify_rank.bes_scene_ratio, cur_adv->bes_unify_rank.multarget_score);

    return 0;
}

// 对特定场景tu或客户进行排序打压
char BES_SUPPRESS_MULTARGET_SCORE_DICT[] = "bes_suppress_multarget_score_dict";
int suppress_multarget_score(advt_data_t *cur_adv, QueryContext* q_ctx) {
    if (cur_adv == NULL) {
        CWARNING_LOG("adv_ptr is null");    
        return -1;
    }

    uint64_t user_id = cur_adv->user_id;
    uint32_t bid_type = cur_adv->bid_type;
    uint32_t trans_type = cur_adv->trans_type;
    uint32_t deep_trans_type = cur_adv->deep_trans_type;
    char* tu = TD(q_ctx).aspreq_data.chargelog[0].tu;
    char* app_sid = TD(q_ctx).aspreq_data.chargelog[0].app_sid;
    CDEBUG_LOG("flow result tu[%s] app_sid[%s] userid[%llu] trans_type[%u] deep_trans_type[%u]",
            tu, app_sid, user_id, trans_type, deep_trans_type);

    std::tuple<uint64_t, uint32_t, uint32_t, uint32_t, char*, char*> keys[] = 
        {
            {user_id, bid_type, trans_type, deep_trans_type, tu, app_sid},
            {0, bid_type, trans_type, deep_trans_type, tu, app_sid},
            {user_id, bid_type, trans_type, deep_trans_type, "*", "*"},
        };
        
    if (BesSuppressMultargetScoreDict::seek_any(keys, [&](const auto* item) {
                // suppress_dim 1:cpc, 2:shallow, 3:deep, 4:userid
                cur_adv->bes_unify_rank.suppress_dim = item->suppress_dim();
                cur_adv->bes_unify_rank.suppress_ratio = item->suppress_ratio();
                cur_adv->bes_unify_rank.suppress_cpm = item->suppress_cpm();
                return true;
            })
        ) {
            CDEBUG_LOG("adv[%lu] hit suppress_multarget_dict, suppress_dim[%u] "
                    "suppress_ratio[%.2f] suppress_cpm[%.2f]", cur_adv->winfo_id, 
                    cur_adv->bes_unify_rank.suppress_dim, cur_adv->bes_unify_rank.suppress_ratio,
                    cur_adv->bes_unify_rank.suppress_cpm);
    } else {
        CDEBUG_LOG("adv[%lu] cannot find suppress_multarget_score_dict keys", cur_adv->winfo_id);
        return 0;
    }

    // multarget_score = suppress_ratio * multarget_score - suppress_cpm
    // 计算的multarget_score可以为负数
    CDEBUG_LOG("before adv[%lu] multarget_score[%.2f] bes_scene_ratio[%.2f]", cur_adv->winfo_id,
            cur_adv->bes_unify_rank.multarget_score, cur_adv->bes_unify_rank.bes_scene_ratio);
    cur_adv->bes_unify_rank.multarget_score = 
            cur_adv->bes_unify_rank.multarget_score * cur_adv->bes_unify_rank.suppress_ratio - 
            cur_adv->bes_unify_rank.suppress_cpm;
    cur_adv->bes_unify_rank.bes_scene_ratio *= cur_adv->bes_unify_rank.suppress_ratio;
    CDEBUG_LOG("after adv[%lu] multarget_score[%.2f] suppress_ratio[%.2f] suppress_cpm[%.2f] "
            "bes_scene_ratio[%.2f]", cur_adv->winfo_id, cur_adv->bes_unify_rank.multarget_score,
            cur_adv->bes_unify_rank.suppress_ratio, cur_adv->bes_unify_rank.suppress_cpm,
            cur_adv->bes_unify_rank.bes_scene_ratio);

    return 0;
}

// 计算multarget_pricesort_score统一逻辑, 后续计算关于multarget_pricesort_score调用该函数即可
int bes_multarget_pricesort_score(advt_data_t *cur_adv) {
    if (cur_adv == NULL) {
        CWARNING_LOG("adv_ptr is null");    
        return -1;
    }

    cur_adv->pricesort_score = cur_adv->bid * cur_adv->pricesort_q;
    cur_adv->multarget_score = cur_adv->bes_unify_rank.multarget_score;
    cur_adv->multarget_pricesort_score = 
                cur_adv->pricesort_score + cur_adv->multarget_score - cur_adv->ue_loss;
    
    //限定multarget_pricesort_score必须为大于0的数
    if (g_switches_on(limit_multarget_pricesort_score_lower_bound)) {
        cur_adv->multarget_pricesort_score = cur_adv->multarget_pricesort_score < EPS ? 
                0.0 : cur_adv->multarget_pricesort_score;
        CDEBUG_LOG("limit score lower bound multarget_pricesort_score[%.2f]", 
                cur_adv->multarget_pricesort_score);
    }
    CDEBUG_LOG("adv[%lu] com_idea_id[%u] bid[%u] pricesort_q[%lu] pricesort_score[%lu] multarget_score[%.2f] "
            "ue_loss[%.2f] multarget_pricesort_score[%.2f]", cur_adv->winfo_id, cur_adv->com_idea_id, cur_adv->bid(),
            cur_adv->pricesort_q, cur_adv->pricesort_score, cur_adv->bes_unify_rank.multarget_score,
            cur_adv->ue_loss, cur_adv->multarget_pricesort_score);
    return 0;
}

// 统一排序框架 退场工具
void bes_unify_rank_init(
        advt_data_t *cur_adv,
        const uint32_t unify_rank_bit
        ) {
    CDEBUG_LOG("bes_unify_rank_init->before_init, adv[%llu] unify_rank_type[%u] "
            "rank_q_value_vector->[%lu] rank_base_ratio_vector->[%.4f] "
            "rank_w_cpm_vector->[%.2f] multarget_score_vector->[%.2f]",
            cur_adv->idea_id, cur_adv->bes_unify_rank.unify_rank_type,
            cur_adv->bes_unify_rank.rank_q_value_vector[unify_rank_bit],
            cur_adv->bes_unify_rank.rank_base_ratio_vector[unify_rank_bit],
            cur_adv->bes_unify_rank.rank_w_cpm_vector[unify_rank_bit],
            cur_adv->bes_unify_rank.multarget_score_vector[unify_rank_bit]);
    
    // 退场初始化
    cur_adv->bes_unify_rank.unify_rank_type &= BES_UNIFY_RANK_TYPE_EXIT_BIT(unify_rank_bit);

    cur_adv->bes_unify_rank.rank_q_value_vector[unify_rank_bit] = 0;
    cur_adv->bes_unify_rank.rank_base_ratio_vector[unify_rank_bit] = 0.0;
    cur_adv->bes_unify_rank.rank_w_cpm_vector[unify_rank_bit] = 0.0;
    cur_adv->bes_unify_rank.multarget_score_vector[unify_rank_bit] = 0.0;

    CDEBUG_LOG("bes_unify_rank_init->after_init, adv[%llu] unify_rank_type[%u] "
            "rank_q_value_vector->[%lu] rank_base_ratio_vector->[%.4f] "
            "rank_w_cpm_vector->[%.2f] multarget_score_vector->[%.2f]",
            cur_adv->idea_id, cur_adv->bes_unify_rank.unify_rank_type,
            cur_adv->bes_unify_rank.rank_q_value_vector[unify_rank_bit],
            cur_adv->bes_unify_rank.rank_base_ratio_vector[unify_rank_bit],
            cur_adv->bes_unify_rank.rank_w_cpm_vector[unify_rank_bit],
            cur_adv->bes_unify_rank.multarget_score_vector[unify_rank_bit]);
}

// 统一排序框架 退场逻辑
char BES_UNIFY_RANK_QUIT_DICT[] = "bes_unify_rank_quit_dict";
int bes_unify_rank_quit(advt_data_t *cur_adv, QueryContext* q_ctx) {
    if (cur_adv == NULL) {
        CWARNING_LOG("adv_ptr is null");    
        return -1;
    }
    char* tu = TD(q_ctx).aspreq_data.chargelog[0].tu;
    char* app_sid = TD(q_ctx).aspreq_data.chargelog[0].app_sid;
    int64_t bes_level = (int64_t)TD(q_ctx).aspreq_data.bes_stra.bes_level;
    uint32_t cmatch = TD(q_ctx).aspreq_data.cmatch[0];
    uint32_t unify_rank_type = cur_adv->bes_unify_rank.unify_rank_type;
    
    double multarget_pricesort_score = cur_adv->multarget_pricesort_score;
    double multarget_pricesort_score_thr = PD()->global_params_conf->multarget_pricesort_score_thr();
        
    std::tuple<char*, char*, int64_t, uint32_t> keys[] = 
        {
            {tu, app_sid, bes_level, cmatch},
            {"*", app_sid, bes_level, cmatch},
            {"*", "*", bes_level, cmatch},
            {"*", "*", -1, cmatch},
        };
        
    if (BesUnifyRankQuitDict::seek_any(keys, [&](const auto* item) {
                multarget_pricesort_score_thr = item->multarget_pricesort_score_thr();
                return true;
            })
        ) {
            CDEBUG_LOG("adv[%lu] hit dict, multarget_pricesort_score_thr[%.2f]",
                    cur_adv->idea_id, multarget_pricesort_score_thr);
    } else {
        CDEBUG_LOG("adv[%lu] cannot find unify_rank_quit_dict keys", cur_adv->idea_id);
    }
    
    if (multarget_pricesort_score_thr > multarget_pricesort_score) {
        if ((cur_adv->bes_unify_rank.unify_rank_type & BES_UNIFY_RANK_TYPE_BIT(BES_RANK_ASSISTQ_BIT)) > 0) {
            const uint32_t unify_rank_bit = BES_RANK_ASSISTQ_BIT;
            bes_unify_rank_init(cur_adv, unify_rank_bit);
        }
        if ((cur_adv->bes_unify_rank.unify_rank_type & BES_UNIFY_RANK_TYPE_BIT(BES_RANK_RECALLQ_BIT)) > 0) {
            const uint32_t unify_rank_bit = BES_RANK_RECALLQ_BIT;
            bes_unify_rank_init(cur_adv, unify_rank_bit);
        }
        if ((cur_adv->bes_unify_rank.unify_rank_type & BES_UNIFY_RANK_TYPE_BIT(BES_RANK_DEEPROIQ_BIT)) > 0) {
            const uint32_t unify_rank_bit = BES_RANK_DEEPROIQ_BIT;
            bes_unify_rank_init(cur_adv, unify_rank_bit);
        }

        cur_adv->bes_unify_rank.multarget_score = 0.0;
        cur_adv->bes_unify_rank.bes_scene_ratio = 1.0;
        CDEBUG_LOG("adv[%llu] init multarget_score[%.2f] scene_ratio[%.2f]", cur_adv->idea_id,
                cur_adv->bes_unify_rank.multarget_score, cur_adv->bes_unify_rank.bes_scene_ratio);
        bes_multarget_pricesort_score(cur_adv);
    }
    return 0;
}

int bes_calc_adv_score(advt_data_t *cur_adv, QueryContext* q_ctx, const PluginParams* params) {
    if (cur_adv == NULL) {
        CWARNING_LOG("adv_ptr is null");    
        return -1;
    }
    
    cur_adv->pricesort_score = 0;
    cur_adv->bes_unify_rank.multarget_score = 0;
    cur_adv->multarget_score = 0;
    cur_adv->multarget_pricesort_score = 0;
    
    if (g_switches_on(bes_multarget_score_add_assistq_cpm)) {
        // calc bes assistq cpm
        calc_assistq_cpm(cur_adv, q_ctx, params);
    }

    if (g_switches_on(bes_multarget_score_add_recallq_cpm)) {
        // calc bes recallq cpm
        calc_recallq_cpm(cur_adv, q_ctx, params);
    }

    if (g_switches_on(bes_multarget_score_add_deeproiq_cpm)) {
        // calc bes deeproiq cpm
        calc_deeproiq_cpm(cur_adv, q_ctx, params);
    }
    // eplayq扶持(此处只做打点，无其他逻辑)
    if (g_switches_on(bes_multarget_score_add_eplayq_cpm)) {
        // eplayq cpm
        calc_eplayq_cpm(cur_adv, q_ctx, params);
    }


    // 计算multarget_pricesort_score逻辑
    if (g_switches_on(unify_calc_multarget_score)) {
        if (g_switches_on(enable_bes_scene_ratio_control)) {
            bes_scene_unify_ratio(cur_adv, q_ctx);
        }

        // 打压特定tu的排序score
        if (g_switches_on(enable_suppress_multarget_score)) {
            suppress_multarget_score(cur_adv, q_ctx);
        }

        // 排序score统计计算逻辑
        bes_multarget_pricesort_score(cur_adv);
    } else {
        cur_adv->pricesort_score = cur_adv->bid * cur_adv->pricesort_q;
        cur_adv->multarget_pricesort_score =
                cur_adv->pricesort_score + cur_adv->multarget_score - cur_adv->ue_loss;
        CDEBUG_LOG("adv[%lu], multarget_score[%lf], assistq_score[%lf] "
            "pricesort_score[%lu], multarget_pricesort_score[%lf], "
            "bid[%u], pricesort_q[%lu], ue_loss[%lf]",
            cur_adv->winfo_id, cur_adv->multarget_score, cur_adv->assistq_score, 
            cur_adv->pricesort_score, cur_adv->multarget_pricesort_score,
            cur_adv->bid(), cur_adv->pricesort_q, cur_adv->ue_loss);
    }

    // 统一排序框架退场逻辑
    if (g_switches_on(enable_bes_unify_rank_quit) && cur_adv->bes_unify_rank.unify_rank_type > 0) {
        bes_unify_rank_quit(cur_adv, q_ctx);
    }
    return 0;
    
}

int bes_calc_multarget_score(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CDEBUG_LOG("start bes_calc_multarget_score");
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    CHECK_STAT((params != NULL), -1, "params is null");
    if (advlist->empty()) {
        CDEBUG_LOG("advlist is empty");
        return 0;
    }

    uint32_t crowd_tag = TD(q_ctx).cvt_crowd;

    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
        advt_data_t* adv = *iter;
        bes_calc_adv_score(adv, q_ctx, params);

        // 在smart_bid走完所有bid截断插件后，估算真实的溢价值，用于确定后续下压计费的buffer
        if (g_switches_on(buy_sell_adcpm_protect) && crowd_tag > 0) {
            uint32_t max_bid = min(adv->ocpc_bid, adv->bid);
            if (max_bid > adv->buy_sell_ori_bid) {
                adv->buy_sell_bid_delta = max_bid - adv->buy_sell_ori_bid;
            } else {
                adv->buy_sell_bid_delta = 0;
            }
            CDEBUG_LOG("max_bid[%u] bid[%u] buy_sell_bid_delta[%u]", 
                    max_bid, adv->bid(), adv->buy_sell_bid_delta);
        }
    }
    return 0;
}

char MT_COMP_ACB_CONTROL_DICT[] = "mt_comp_acb_control_dict";
char MT_COMP_ACB_LEVEL_DICT[] = "mt_comp_acb_level_dict";
char MT_COMP_ACB_USERID_CONTROL_DICT[] = "mt_comp_acb_userid_control_dict";
int mt_comp_acb_control(advt_data_t *adv, QueryContext* q_ctx, const PluginParams* params, uint32_t acb_thr) {
    if (adv == NULL) {
        CWARNING_LOG("adv_ptr is null");    
        return -1;
    }


    ThreadData& td = TD(q_ctx);
    const char* app_sid = TD(q_ctx).aspreq_data.chargelog[0].app_sid;
    const char* tu = TD(q_ctx).aspreq_data.chargelog[0].tu;

    if (g_switches_on(mt_comp_v1_update_acb_thr_by_userid)) {
        std::tuple<uint32_t, const char*> keys[] = {
            {adv->user_id, tu},
            {adv->user_id, app_sid},
            {adv->user_id, "*"}
        };

        bool hit_flag = false;
        MtCompAcbUseridControlDict::seek_any(keys, [&acb_thr, &hit_flag] (const auto* item) {
            // userid维度的门槛优先级最高
            acb_thr = item->acb_thr();
            hit_flag = true;
            return true;
        });
        CDEBUG_LOG("adv[%u] appsid[%s] tu[%s] hit[%u] acb_thr[%u]",
                    adv->user_id, app_sid, tu, hit_flag, acb_thr);
    }


    bool fix_flag = false;
    if (g_switches_on(enable_acb_level_control)) {
        if ((adv->mt_comp_level > MT_COMP_LEVEL_DEFAULT) && (adv->mt_comp_level != MT_COMP_LEVEL_REVERT)) {
            uint32_t acb_res = 0;
            uint32_t comp_level = 0;
            uint32_t compare_level = 0;
            bool find_bucket = false;
            for (uint32_t i = 0; i < td.acb_level_bucket_list.size(); ++i) {
                acb_res = td.acb_level_bucket_list[i].acb_thr;
                comp_level = td.acb_level_bucket_list[i].comp_level;
                CDEBUG_LOG("trace acb_level_bucket_list acb_res[%u] comp_level[%u]", acb_res, comp_level);
                if (adv->bid >= acb_res) {
                    find_bucket = true;
                    compare_level = comp_level;
                    CDEBUG_LOG("adv[%lu] find acb_level_bucket, bid[%u] acb_res[%u] comp_level[%u]", 
                            adv->idea_id, adv->bid(), acb_res, comp_level);
                } else {
                    break;
                }
            }
            if (find_bucket) {
                uint32_t origin_comp_level = adv->mt_comp_level;
                adv->mt_comp_level = min(origin_comp_level, compare_level);
                if (g_switches_on(enable_boost_type_bit)) {
                    CDEBUG_LOG("mt_comp was bes_support_type_new[%u] bes_boost_type[%u] before update", adv->bes_support_type_new, adv->bes_boost_info.bes_boost_type);
                    adv->bes_support_type_new = adv->bes_support_type_new & (~BES_BOOST_TYPE_BIT(BES_BOOST_MT_COMP_BIT));
                    adv->bes_boost_info.bes_boost_type = adv->bes_boost_info.bes_boost_type & (~BES_BOOST_TYPE_BIT(BES_BOOST_MT_COMP_BIT));
                    CDEBUG_LOG("mt_comp was bes_support_type_new[%u] bes_boost_type[%u] after update", adv->bes_support_type_new, adv->bes_boost_info.bes_boost_type);
                }
                CDEBUG_LOG("adv[%llu] origin_comp_level[%u] compare_level[%u] final mt_comp_level[%u]", 
                        adv->idea_id, origin_comp_level, compare_level, adv->mt_comp_level);
                if (adv->mt_comp_level != origin_comp_level) {
                    adv->mt_comp_exit_status = 1;
                    adv->ctrq = adv->mt_comp_orig_ctrq;
                    adv->orig_ctrq = adv->mt_comp_orig_ctrq;
                    adv->bes_orig_ctrq = adv->mt_comp_orig_ctrq;
                    fix_flag = true;
                    CDEBUG_LOG("adv[%llu] bid[%u] mt_comp_level set[%u] ctrq[%llu] "
                        "orig_ctrq[%llu] bes_orig_ctrq[%llu] roll back mt_comp_orig_ctrq[%llu] mt_comp_exit_status[%u]", 
                        adv->idea_id, adv->bid(), adv->mt_comp_level, adv->ctrq, adv->orig_ctrq, 
                        adv->bes_orig_ctrq, adv->mt_comp_orig_ctrq, adv->mt_comp_exit_status);
                }
            }
        }

    } else {
        if ((adv->mt_comp_level > MT_COMP_LEVEL_DEFAULT) && (adv->mt_comp_level != MT_COMP_LEVEL_REVERT)
                    && (adv->bid < acb_thr)) {
            CDEBUG_LOG("before adv[%llu] bid[%u] mt_comp_level[%lu] ctrq[%llu] "
                "orig_ctrq[%llu] bes_orig_ctrq[%llu] mt_comp_orig_ctrq[%llu]", adv->idea_id, adv->bid(),
                adv->mt_comp_level, adv->ctrq, adv->orig_ctrq, adv->bes_orig_ctrq, adv->mt_comp_orig_ctrq);
            adv->mt_comp_level = MT_COMP_LEVEL_DEFAULT;
            if (g_switches_on(enable_boost_type_bit)) {
                CDEBUG_LOG("mt_comp was bes_support_type_new[%u] bes_boost_type[%u] before update", adv->bes_support_type_new, adv->bes_boost_info.bes_boost_type);
                adv->bes_support_type_new = adv->bes_support_type_new & (~BES_BOOST_TYPE_BIT(BES_BOOST_MT_COMP_BIT));
                adv->bes_boost_info.bes_boost_type = adv->bes_boost_info.bes_boost_type & (~BES_BOOST_TYPE_BIT(BES_BOOST_MT_COMP_BIT));
                CDEBUG_LOG("mt_comp was bes_support_type_new[%u] bes_boost_type[%u] after update", adv->bes_support_type_new, adv->bes_boost_info.bes_boost_type);
            }
            adv->mt_comp_exit_status = 1;
            adv->ctrq = adv->mt_comp_orig_ctrq;
            adv->orig_ctrq = adv->mt_comp_orig_ctrq;
            adv->bes_orig_ctrq = adv->mt_comp_orig_ctrq;
            fix_flag = true;
            CDEBUG_LOG("adv[%llu] bid[%u] is lower than acb_thr[%lu], mt_comp_level set[%u] ctrq[%llu] "
                "orig_ctrq[%llu] bes_orig_ctrq[%llu] roll back mt_comp_orig_ctrq[%llu] mt_comp_exit_status[%u]", 
                adv->idea_id, adv->bid(), acb_thr, adv->mt_comp_level, adv->ctrq, adv->orig_ctrq, 
                adv->bes_orig_ctrq, adv->mt_comp_orig_ctrq, adv->mt_comp_exit_status);
        }
    }

    if (fix_flag) {
        // model cali
        if(g_switches_on(enable_bes_ctrq_comp_level_aware) && adv->ctrq_cal_comp_level_weight_map.size() > 0 && adv->orig_ctrq != adv->bsq_value){
            float temp_ori_ctrq = adv->orig_ctrq * 1.0 / Q_FACTOR;
            if(temp_ori_ctrq < 1.0 && temp_ori_ctrq > 0){
                float temp_ori_digit = log(temp_ori_ctrq /( 1 - temp_ori_ctrq));
                std::string mt_comp_level_str = std::to_string(adv->mt_comp_level);
                adv->bes_orig_ctrq = adv->orig_ctrq;
                CDEBUG_LOG("before cali orig_ctrq is [%llu], bes_orig_ctrq is [%llu] ctrq is [%llu] mt_comp_level_str[%s]", 
                        adv->orig_ctrq, adv->bes_orig_ctrq, adv->ctrq, mt_comp_level_str.c_str());
                if(adv->ctrq_cal_comp_level_weight_map.count(mt_comp_level_str) > 0){
                    CDEBUG_LOG("ori_digit is [%f], comp_level_weight is [%f]", temp_ori_digit, adv->ctrq_cal_comp_level_weight_map[mt_comp_level_str]);
                    float comp_level_aware_digit = temp_ori_digit + adv->ctrq_cal_comp_level_weight_map[mt_comp_level_str];
                    float truncate_digit = min(max(comp_level_aware_digit, float(-10.0)), float(10.0));
                    float comp_level_ctrq = 1.0 / (1 + exp(-1.0 * truncate_digit));
                    adv->ctrq = (uint32_t) (comp_level_ctrq * Q_FACTOR);
                    adv->orig_ctrq = adv->ctrq;
                    besctrq_calibrate(q_ctx, adv);
                    CDEBUG_LOG("after cali orig_ctrq is [%llu], bes_orig_ctrq is [%llu] ctrq is [%llu]", 
                        adv->orig_ctrq, adv->bes_orig_ctrq, adv->ctrq);
                }
            }
        }

        // dict cali
        if (g_switches_on(mt_comp_tu_level_qcali_move)){
            float fctrq = float(adv->ctrq) / Q_FACTOR;
            CDEBUG_LOG("before calibration adv[%u], tu_id[%s], user_id[%lu], unit_id[%lu], fctrq[%f], ctrq[%u], comp_level[%u]",
                    adv->idea_id, tu, adv->user_id, adv->unit_id, fctrq, adv->ctrq, adv->mt_comp_level);
            int ret = adj_search_for_mt_comp(adv->mt_comp_level, tu, &fctrq);
            if (ret == 0) {
                float truncate_fctrq = min(max(fctrq, float(0.0)), float(1.0));
                adv->ctrq = truncate_fctrq * Q_FACTOR;
                CDEBUG_LOG("after calibration adv[%u], tu_id[%s], user_id[%lu], unit_id[%lu], fctrq[%f], truncate_fctrq[%f], ctrq[%u], comp_level[%u]",
                        adv->idea_id, tu, adv->user_id, adv->unit_id, fctrq, truncate_fctrq, adv->ctrq, adv->mt_comp_level);
            }
        }

        // adjust the pricesort_q with new ctrq
        if(g_switches_on(enable_bes_ctrq_comp_level_aware_fix_pricesortq)){
            adv->pricesort_q = convert_q(adv->ctrq, adv->q_t_value);
            CDEBUG_LOG("pricesort_q is [%llu], ctrq is [%llu]", adv->pricesort_q, adv->ctrq);
            if(adv->is_bes_tag_target_ad){
                CDEBUG_LOG("bes_tag_to_ad_support is on and adv[%lu] is tag target ad", adv->idea_id);
                if (params->has_bes_tag_target_ad_sort_ratio()) {
                    uint64_t pricesort_q_before = adv->pricesort_q;
                    float support_ratio = params->bes_tag_target_ad_sort_ratio();
                    adv->pricesort_q = static_cast<uint64_t>(adv->pricesort_q * support_ratio);
                    CDEBUG_LOG("adv[%lu] for bes_tag_target_ad support_ratio[%0.1f] pricesort_q_before[%u] and pricesort_q_now[%u]",
                            adv->idea_id, support_ratio, pricesort_q_before, adv->pricesort_q);
                }
            }
            CDEBUG_LOG("adjust pricesort_q using ratio: [%0.1f]", (adv)->adv_sort_ratio);
            uint64_t pricesort_q_before = adv->pricesort_q;
            adv->pricesort_q = static_cast<uint64_t>(adv->pricesort_q * adv->adv_sort_ratio);
            CDEBUG_LOG("for sort ratio: pricesort_q[%u], pricesort_q_before[%u], adv_sort_ratio[%0.1f]",
                adv->pricesort_q, pricesort_q_before, adv->adv_sort_ratio);
        }
    }
    
    return 0;
}

int mt_comp_exit (
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CDEBUG_LOG("start mt_comp_exit");
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    CHECK_STAT((params != NULL), -1, "params is null");
    if (advlist->empty()) {
        CDEBUG_LOG("advlist is empty");
        return 0;
    }

    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    const char* tu = TD(q_ctx).aspreq_data.chargelog[0].tu;
    uint32_t acb_thr = 0;
    if (g_switches_on(enable_acb_level_control)) {
        const feed::feedas::new_dict::z::MtCompAcbLevelDict::V* dict_ptr = NULL;
        if ((dict_ptr = MtCompAcbLevelDict::seek(tu)) != NULL) {
            acb_level_bucket_t new_bucket;
            for (int i = 0; i < dict_ptr->acb_level_bucket_size(); ++i) {
                const auto acb_level_bucket = dict_ptr->acb_level_bucket(i);
                new_bucket.acb_thr = acb_level_bucket.acb_thr();
                new_bucket.comp_level = acb_level_bucket.comp_level();
                td.acb_level_bucket_list.emplace_back(new_bucket);
            }
            CDEBUG_LOG("hit mt_comp_acb_level_dict tu[%s] acb_level_bucket_list[%u]",
                    tu, td.acb_level_bucket_list.size());
        }

        if (td.acb_level_bucket_list.size() <= 0) {
            CDEBUG_LOG("acb_level_bucket_list is zero, exit!!");
            return 0;
        }

    } else {
        if (g_switches_on(mt_comp_v1_update_acb_thr_by_userid)) {
            
            if (g_switches_on(enable_realtime_redis)) {
                // 功能迁移到as后，原adx下发的字段不再生效
                if (td.realtime_mt_comp_bid > 0) {
                    acb_thr = td.realtime_mt_comp_bid;
                    CDEBUG_LOG("set new acb_thr[%u]", td.realtime_mt_comp_bid);
                }
            } else if(g_switches_on(enable_realtime_mt_comp_bid) && aspreq_data.realtime_mt_comp_bid > 0) {

                acb_thr = aspreq_data.realtime_mt_comp_bid;
                CDEBUG_LOG("tu[%s] set acp thr[%lu] from aspreq_data realtime_mt_comp_bid", 
                    tu, acb_thr);
            }

            if (acb_thr == 0) {
                const feed::feedas::new_dict::z::MtCompAcbControlDict::V* dict_result_ptr = NULL;
                if ((dict_result_ptr = MtCompAcbControlDict::seek(tu)) != NULL) {
                    acb_thr = dict_result_ptr->acb_thr();
                    CDEBUG_LOG("tu[%s] hit mt_comp_acb_control_dict, find acp thr[%lu]", 
                        tu, acb_thr);
                }
            }

            // 即使acp_thr=0也不return，后续可能还会有userid粒度的门槛

        } else {
            if(g_switches_on(enable_realtime_mt_comp_bid)) {
                acb_thr = aspreq_data.realtime_mt_comp_bid;
                CDEBUG_LOG("tu[%s] set acp thr[%lu] from aspreq_data realtime_mt_comp_bid", 
                    tu, acb_thr);
            } else {
                const feed::feedas::new_dict::z::MtCompAcbControlDict::V* dict_result_ptr = NULL;
                if ((dict_result_ptr = MtCompAcbControlDict::seek(tu)) != NULL) {
                    acb_thr = dict_result_ptr->acb_thr();
                    CDEBUG_LOG("tu[%s] hit mt_comp_acb_control_dict, find acp thr[%lu]", 
                        tu, acb_thr);
                }
            }

            if (acb_thr <= 0) {
                CDEBUG_LOG("not hit mt_comp_acb_control_dict, exit!!");
                return 0;
            }
        }

    }

    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
        advt_data_t* adv = *iter;

        mt_comp_acb_control(adv, q_ctx, params, acb_thr);
    }
    return 0;
}

int bind_adv_and_inherit_only_q(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    if (!g_switches_on(enable_one_click_inherit_only_q)) {
        return 0;
    }
    return bind_adv_and_inherit_base(q_ctx, gid, params, advlist, extra_params, run_level);
}

int bind_adv_and_inherit(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    if (!g_switches_on(enable_one_click_inherit)) {
        return 0;
    }
    return bind_adv_and_inherit_base(q_ctx, gid, params, advlist, extra_params, run_level);
}


int bind_adv_and_inherit_base(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    
    CHECK_FATAL_RETURN(advlist);
    
    CDEBUG_LOG("one_click_inherit bind_adv_and_inherit start, gid: %lu, run_level: %d", gid, run_level);
    ThreadData& td = TD(q_ctx);
    advlist->sort(multarget_cpm_compare);

    std::unordered_map<uint64_t, advt_data_t*> parent_unit_id2adv_item;
    parent_unit_id2adv_item.reserve(advlist->size());
    for (adv_list_t::const_iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
        parent_unit_id2adv_item[(*iter)->unit_id] = *iter;
        CDEBUG_LOG("one_click_inherit parent_unit_id2adv_item added unit_id[%lu]", (*iter)->unit_id);
    }
    aspreq_data_t& aspreq_data = td.aspreq_data;
    uint32_t rank = 0;
    bool is_inherit_ctrq_black = false;
    if (g_switches_on(enable_one_click_inherit_ctrq_black)) {
        is_inherit_ctrq_black = set_inherit_ctrq_black_status(q_ctx);
    }
    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
        advt_data_t* adv = *iter;
        if(!adv) continue;
        rank++;
        if (adv->inherit_status == 1
            && adv->unit_ids_inherited_from.size() > 0
            && (is_inheritor(adv) || rank > aspreq_data.as_truncate_num || g_switches_on(enable_one_click_inherit_only_q))
            && !is_plan_consume_exceeds_thr(adv)) {

            if (g_switches_on(enable_one_click_inherit_ctrq_black)) {
                adv->is_inherit_ctrq_black = is_inherit_ctrq_black;
            }
            CDEBUG_LOG("one_click_inherit bind_adv_and_inherit_base The pre-check of inheritance passes, try to inherit");
            advt_data_t* bound_adv_being_inherited = nullptr;
            if (g_switches_on(enable_one_click_inherit_coe)) {
                select_adv_with_max_sort_score_coe(adv, parent_unit_id2adv_item, bound_adv_being_inherited);
            }
            else {
                select_adv_with_max_sort_score(adv, parent_unit_id2adv_item, bound_adv_being_inherited);
            }
            
            if (bound_adv_being_inherited) {
                adv->bound_adv_being_inherited = bound_adv_being_inherited;
                td.is_satisfy_q_inheritance_condition = true;
                adv->inheritor_state = INHERITOR_STATE_FILTERED_AT_AS;

                if (g_switches_on(enable_one_click_inherit_asp_parent_unitid)) {
                    bound_adv_being_inherited->inherit_unitid_child = adv->unit_id;
                    CDEBUG_LOG("one_click_inherit set child_adv[%lu] unit_id to parent_adv[%lu] inherit_unitid_child",
                        adv->unit_id, bound_adv_being_inherited->unit_id);
                }

                if (g_switches_on(enable_one_click_inherit_add_boost_type)) {
                    CDEBUG_LOG("one_click_inherit boost_type was bes_support_type_new[%u] bes_boost_type[%u] "
                        "is_bes_boost_adv[%u] before update", 
                        adv->bes_support_type_new, adv->bes_boost_info.bes_boost_type, adv->bes_boost_info.is_bes_boost_adv);

                    adv->bes_support_type_new = adv->bes_support_type_new | BES_BOOST_TYPE_BIT(BES_BOOST_ONE_CLICK_INHERIT_BIT);
                    adv->bes_boost_info.bes_boost_type = 
                        adv->bes_boost_info.bes_boost_type | BES_BOOST_TYPE_BIT(BES_BOOST_ONE_CLICK_INHERIT_BIT);
                    adv->bes_boost_info.is_bes_boost_adv = true;

                    CDEBUG_LOG("one_click_inherit boost_type was bes_support_type_new[%u] bes_boost_type[%u] "
                        "is_bes_boost_adv[%u] after update", 
                        adv->bes_support_type_new, adv->bes_boost_info.bes_boost_type, adv->bes_boost_info.is_bes_boost_adv);
                }

                if (g_switches_on(enable_one_click_inherit_only_q)) {
                    reuse_inherited_q(bound_adv_being_inherited, adv);
                } else {
                    reuse_inherited_value(bound_adv_being_inherited, adv);
                }
                ++td.inheritor_bound_num;
                CDEBUG_LOG("one_click_inherit bind_adv_and_inherit inheritor adv[%lu] inherited from adv[%lu] (unit_id[%lu])",
                        adv->idea_id, bound_adv_being_inherited->idea_id, bound_adv_being_inherited->unit_id);
            }
        } else {
            CDEBUG_LOG("one_click_inherit bind_adv_and_inherit skipped adv[%lu]: inherit_status=%d, inherited_from_size=%d, "
                "rank=%u, as_truncate_num=%u",
                adv->idea_id, adv->inherit_status, adv->unit_ids_inherited_from.size(), rank, aspreq_data.as_truncate_num);
        }
    }
    
    CDEBUG_LOG("one_click_inherit bind_adv_and_inherit end");

    return 0;
}

char ONE_CLICK_INHERIT_CTRQ_BLACK_DICT[] = "one_click_inherit_ctrq_black_dict";
bool set_inherit_ctrq_black_status(QueryContext* q_ctx) {
    if (q_ctx == NULL) {
        return false;
    }
    bool is_inherit_ctrq_black = false;
    ThreadData& td = TD(q_ctx);
    uint32_t cmatch = td.aspreq_data.cmatch[0];
    const char* tu = td.aspreq_data.chargelog[0].tu;
    const char* app_sid = td.aspreq_data.chargelog[0].app_sid;

    std::tuple<const uint32_t, const char*> keys[] = 
    {
        {INHERIT_CTRQ_BLACK_CMATCH_DIM, std::to_string(cmatch).c_str()},
        {INHERIT_CTRQ_BLACK_APPSID_DIM, app_sid},
        {INHERIT_CTRQ_BLACK_TU_DIM, tu},
    };

    if (OneClickInheritCtrqBlackDict::seek_any(keys, [&](const auto* item) {
        bool is_black = item->is_black();
        is_inherit_ctrq_black = is_black;
        return true;
    })) {
        CDEBUG_LOG("one_click_inherit cmatch [%u] appsid[%s] tu[%s] is_inherit_ctrq_black[%u] hit OneClickInheritCtrqBlackDict",
            cmatch, app_sid, tu, is_inherit_ctrq_black);
    }
    return is_inherit_ctrq_black;
}

char ONE_CLICK_INHERIT_PLAN_MAX_CONSUME_DICT[] = "one_click_inherit_plan_max_consume_dict";
bool is_plan_consume_exceeds_thr(advt_data_t* adv) {
    if (!adv) return false;
    // When the plan consumption of one-click inheritance exceeds the maximum threshold, 
    // the one-click inheritance strategy will be stopped (can only be controlled at the day level)
    CDEBUG_LOG("one_click_inherit is_plan_consume_exceeds_thr: Checking for adv[%lu]", adv->idea_id);
    std::string trans_type_str = std::to_string(adv->trans_type);
    const char* trans_type_c = trans_type_str.c_str();

    uint32_t p_conv = 0;
    uint32_t p_deep_conv = 0;
    uint32_t max_consume = 0;
    const char* star = "*";
    std::tuple<const uint32_t, const uint64_t, const char*> keys[] = 
    {
        {INHERIT_PLANID_DIM, adv->plan_id, star},
        {INHERIT_USERID_DIM, adv->user_id, trans_type_c},
        {INHERIT_USERID_DIM, adv->user_id, star},
        {INHERIT_USERID_DIM, adv->entity_id_new, trans_type_c},
        {INHERIT_ENTITY_DIM, adv->entity_id_new, star},
        {INHERIT_DEFAULT_DIM, 0, trans_type_c},
        {INHERIT_DEFAULT_DIM, 0, star},
    };
    if (OneClickInheritPlanMaxConsumeDict::seek_any(keys, [&](const auto* item) {
        p_conv = item->p_conv();
        p_deep_conv = item->p_deep_conv();
        max_consume = item->max_comsume();
        CDEBUG_LOG("one_click_inherit is_plan_consume_exceeds_thr: Thresholds found - p_conv: %u, p_deep_conv: %u, max_consume: %u", 
            p_conv, p_deep_conv, max_consume);
        return true;
    })) {
        CDEBUG_LOG("one_click_inherit is_plan_consume_exceeds_thr: Thresholds applied for adv[%lu]", adv->idea_id);
    }
    uint32_t consume_conv = adv->is_ocpc_deep ? adv->deep_ocpc_bid * p_deep_conv : adv->ocpc_bid * p_conv;
    uint32_t consumption_threshold = std::min(consume_conv, max_consume);
    uint32_t cur_plan_consume = adv->plan_total_consume;
    
    if (cur_plan_consume > consumption_threshold) {
        CDEBUG_LOG("one_click_inherit is_plan_consume_exceeds_thr: Consumption exceeds threshold for adv[%lu]", adv->idea_id);
        return true;
    }
    return false;
}

void select_adv_with_max_sort_score(advt_data_t* adv, const unordered_map<uint64_t, advt_data_t*>& unit_id2adv_item, advt_data_t*& adv_with_max_sort_score) {
    // Select the adv_item with the largest multarget_pricesort_score from the candidate ad unit_id set `candidate_unit_ids` and return it.
    if (!adv) return;
    double max_sort_score = 0.0;
    vector<uint64_t> unit_ids_inherited_from_filtered;
    unit_ids_inherited_from_filtered.reserve(adv->unit_ids_inherited_from.size());
    uint64_t max_Q = 0;
    uint64_t child_Q;
    if (g_switches_on(enable_one_click_inherit_ctrq_black) && adv->is_inherit_ctrq_black) {
        child_Q = adv->is_ocpc_deep ? adv->roiq * adv->deeproiq : adv->roiq;
    } else {
        child_Q = adv->is_ocpc_deep ? adv->ctrq * adv->roiq * adv->deeproiq : adv->ctrq * adv->roiq;
    }
    
    for (const auto& cur_unit_id: adv->unit_ids_inherited_from) {
        const auto& cur_found_iter = unit_id2adv_item.find(cur_unit_id);
        if (cur_found_iter != unit_id2adv_item.end() && cur_found_iter->second) {
            const auto& cur_adv = cur_found_iter->second;
            // The child ad and the parent ad must both be ocpc ads or both ocpm ads
            if (!(is_ocpc(cur_adv) && is_ocpc(adv)) && !(is_ocpm(cur_adv) && is_ocpm(adv))) {
                CDEBUG_LOG("one_click_inherit ocpc/ocpm verification failed, child ideaid[%lu] parent ideaid[%lu] ", adv->idea_id, cur_adv->idea_id);
                continue;
            }
            CDEBUG_LOG("one_click_inherit ocpc/ocpm verification passed, child ideaid[%lu] parent ideaid[%lu] ", adv->idea_id, cur_adv->idea_id);
            // For ad supported by boost, the inheritance relationship does not take effect.
            if (!g_switches_on(enable_one_click_inherit_parent_can_be_inherited_whose_boost_type_valid) 
                && g_switches_on(enable_one_click_inherit_add_boost_type)) {
                if (cur_adv->bes_support_type_new > BES_SUPPORT_NO && cur_adv->bes_support_type_new != BES_BOOST_ONE_CLICK_INHERIT_BIT) {
                    continue;
                }
            } else if (!g_switches_on(enable_one_click_inherit_parent_can_be_inherited_whose_boost_type_valid) 
                && cur_adv->bes_support_type_new > BES_SUPPORT_NO) {
                continue;
            }

            CDEBUG_LOG("one_click_inherit boost_type verification success, child ideaid[%lu] parent ideaid[%lu] bes_support_type_new[%u]",
                    adv->idea_id, cur_adv->idea_id, cur_adv->bes_support_type_new);

            unit_ids_inherited_from_filtered.emplace_back(cur_unit_id);
            if (g_switches_on(enable_one_click_inherit_only_q)) {
                uint64_t ctrq = static_cast<uint64_t>(cur_adv->ctrq);
                uint64_t roiq = static_cast<uint64_t>(cur_adv->roiq);
                uint64_t cur_Q;
                if (g_switches_on(enable_one_click_inherit_ctrq_black) && adv->is_inherit_ctrq_black) {
                    cur_Q = cur_adv->is_ocpc_deep ? roiq * static_cast<uint64_t>(cur_adv->deeproiq) : roiq;
                    CDEBUG_LOG("one_click_inherit ctrq black select_adv_with_max_q: unit_id[%lu] parent_Q[%llu] child_Q[%llu] ctrq[%u]"
                        "roiq[%u] deeproiq[%u]", cur_unit_id, cur_Q, child_Q, cur_adv->ctrq, cur_adv->roiq, cur_adv->deeproiq);
                } else {
                    cur_Q = cur_adv->is_ocpc_deep ? ctrq * roiq * static_cast<uint64_t>(cur_adv->deeproiq) : ctrq * roiq;
                }
                if (cur_Q > max_Q && cur_Q > child_Q) {
                    adv_with_max_sort_score = cur_adv;
                    max_Q = cur_Q;
                    CDEBUG_LOG("one_click_inherit select_adv_with_max_q: New max Q found, unit_id[%lu] q[%llu] ctrq[%u]"
                        "roiq[%u] deeproiq[%u]", cur_unit_id, cur_Q, cur_adv->ctrq, cur_adv->roiq, cur_adv->deeproiq);
                }
            } else {
                double cur_sort_score = cur_adv->multarget_pricesort_score;
                if (cur_sort_score > max_sort_score && cur_sort_score > adv->multarget_pricesort_score) {
                    adv_with_max_sort_score = cur_adv;
                    max_sort_score = cur_sort_score;
                    CDEBUG_LOG("one_click_inherit  select_adv_with_max_sort_score: New max sort score found for unit_id[%lu] with score [%f]", cur_unit_id, cur_sort_score);
                }
            }

        }
    }
    adv->unit_ids_inherited_from = unit_ids_inherited_from_filtered;
}

char ONE_CLICK_INHERIT_COE_WHITELIST[] = "one_click_inherit_coe_whitelist";
void select_adv_with_max_sort_score_coe(advt_data_t* adv, const unordered_map<uint64_t, advt_data_t*>& unit_id2adv_item, advt_data_t*& adv_with_max_sort_score) {
    // Select the adv_item with the largest multarget_pricesort_score from the candidate ad unit_id set `candidate_unit_ids` and return it.
    if (!adv) return;

    uint64_t userid = adv->user_id;
    uint64_t planid = adv->plan_id;
    uint64_t unitid = adv->unit_id;
    std::tuple<uint64_t, uint64_t, uint64_t> keys[] = 
    {
        {userid, planid, unitid},
        {userid, 0, unitid},
        {userid, planid, 0},
        {userid, 0, 0},
    };
    if (OneClickInheritCoeWhiteList::seek_any(keys, 
        [&](const auto* item) { 
            return true; 
        }) 
    ) {
        adv->is_inherit_coe_white = true;
    }
    else {
        return;
    }

    double max_sort_score = 0.0;
    vector<uint64_t> unit_ids_inherited_from_filtered;
    unit_ids_inherited_from_filtered.reserve(adv->unit_ids_inherited_from.size());
    double max_Q = 0.0;
    double child_Q = 0.0;
    double child_ctrq = static_cast<double>(adv->ctrq);
    double child_roiq = static_cast<double>(adv->roiq);
    double child_deeproiq = static_cast<double>(adv->deeproiq);
    double child_reach_adjust_coe = static_cast<double>(adv->reach_adjust_coe);
    double child_ocpc_deep_ad_coef = static_cast<double>(adv->ocpc_deep_ad_coef);
    
    child_Q = adv->is_ocpc_deep ? child_ctrq * child_roiq * child_deeproiq : child_ctrq * child_roiq;

    if(adv->is_ocpc_deep && adv->deep_trans_type != 28 && adv->deep_trans_type != 29) {
        child_Q *= child_ocpc_deep_ad_coef;
    }
    else {
        child_Q *= child_reach_adjust_coe;
    }
    
    for (const auto& cur_unit_id: adv->unit_ids_inherited_from) {
        const auto& cur_found_iter = unit_id2adv_item.find(cur_unit_id);
        if (cur_found_iter != unit_id2adv_item.end() && cur_found_iter->second) {
            const auto& cur_adv = cur_found_iter->second;
            // The child ad and the parent ad must both be ocpc ads or both ocpm ads
            if (!(is_ocpc(cur_adv) && is_ocpc(adv)) && !(is_ocpm(cur_adv) && is_ocpm(adv))) {
                CDEBUG_LOG("one_click_inherit ocpc/ocpm verification failed, child ideaid[%lu] parent ideaid[%lu] ", adv->idea_id, cur_adv->idea_id);
                continue;
            }
            CDEBUG_LOG("one_click_inherit ocpc/ocpm verification passed, child ideaid[%lu] parent ideaid[%lu] ", adv->idea_id, cur_adv->idea_id);
            // For ad supported by boost, the inheritance relationship does not take effect.
            if (!g_switches_on(enable_one_click_inherit_parent_can_be_inherited_whose_boost_type_valid) 
                && cur_adv->bes_support_type_new > BES_SUPPORT_NO) {
                continue;
            }

            CDEBUG_LOG("one_click_inherit boost_type verification success, child ideaid[%lu] parent ideaid[%lu] bes_support_type_new[%u]",
                    adv->idea_id, cur_adv->idea_id, cur_adv->bes_support_type_new);

            unit_ids_inherited_from_filtered.emplace_back(cur_unit_id);
            if (g_switches_on(enable_one_click_inherit_only_q)) {
                double ctrq = static_cast<double>(cur_adv->ctrq);
                double roiq = static_cast<double>(cur_adv->roiq);
                double deeproiq = static_cast<double>(cur_adv->deeproiq);
                double reach_adjust_coe = static_cast<double>(cur_adv->reach_adjust_coe);
                double ocpc_deep_ad_coef = static_cast<double>(cur_adv->ocpc_deep_ad_coef);
                double cur_Q = 0.0;

                cur_Q = cur_adv->is_ocpc_deep ? ctrq * roiq * deeproiq : ctrq * roiq;

                if(cur_adv->is_ocpc_deep && cur_adv->deep_trans_type != 28 && cur_adv->deep_trans_type != 29) {
                    if (ocpc_deep_ad_coef > child_ocpc_deep_ad_coef)
                        cur_Q *= child_ocpc_deep_ad_coef;
                    else
                        cur_Q *= ocpc_deep_ad_coef;
                    CDEBUG_LOG("one_click_inherit coe select_adv_with_max_q: userid[%lu] planid[%lu] unitid[%lu] "
                        "parent_Q[%f] ocpc_deep_ad_coef[%f] child_Q[%f] child_ocpc_deep_ad_coef[%f]",cur_adv->user_id,cur_adv->plan_id,cur_adv->unit_id,cur_Q,ocpc_deep_ad_coef,child_Q,child_ocpc_deep_ad_coef);
                }
                else {
                    if (reach_adjust_coe > child_reach_adjust_coe)
                        cur_Q *= child_reach_adjust_coe;
                    else
                        cur_Q *= reach_adjust_coe;
                    CDEBUG_LOG("one_click_inherit coe select_adv_with_max_q: userid[%lu] planid[%lu] unitid[%lu] "
                        "parent_Q[%f] reach_adjust_coe[%f] child_Q[%f] child_reach_adjust_coe[%f]",cur_adv->user_id,cur_adv->plan_id,cur_adv->unit_id,cur_Q,reach_adjust_coe,child_Q,child_reach_adjust_coe);
                } 
                
                if (cur_Q > max_Q && cur_Q > child_Q) {
                    adv_with_max_sort_score = cur_adv;
                    max_Q = cur_Q;
                    CDEBUG_LOG("one_click_inherit select_adv_with_max_q: New max Q found, unit_id[%lu] q[%f] ctrq[%f]"
                        "roiq[%f] deeproiq[%f] reach_adjust_coe[%f] ocpc_deep_ad_coef[%f]", cur_unit_id, cur_Q, ctrq, roiq, deeproiq, reach_adjust_coe, ocpc_deep_ad_coef);
                }
            } else {
                double cur_sort_score = cur_adv->multarget_pricesort_score;
                if (cur_sort_score > max_sort_score && cur_sort_score > adv->multarget_pricesort_score) {
                    adv_with_max_sort_score = cur_adv;
                    max_sort_score = cur_sort_score;
                    CDEBUG_LOG("one_click_inherit select_adv_with_max_sort_score: New max sort score found for unit_id[%lu] with score [%f]", cur_unit_id, cur_sort_score);
                }
            }

        }
    }
    adv->unit_ids_inherited_from = unit_ids_inherited_from_filtered;
}



int reuse_inherited_value(const advt_data_t* bound_adv_being_inherited, advt_data_t* inheritor_adv) {
    if (!bound_adv_being_inherited || !inheritor_adv) return 0;
    CDEBUG_LOG("one_click_inherit reuse_inherited_value: Start for inheritor adv[%lu]", inheritor_adv->idea_id);
# define COPY_ADV_VALUE(src_adv, dest_adv, value) \
    do { \
        dest_adv->value = src_adv->value; \
    } while(0)    

    CHECK_FATAL_RETURN(bound_adv_being_inherited);
    CHECK_FATAL_RETURN(inheritor_adv);
    COPY_ADV_VALUE(bound_adv_being_inherited, inheritor_adv, ctrq);
    COPY_ADV_VALUE(bound_adv_being_inherited, inheritor_adv, roiq);
    COPY_ADV_VALUE(bound_adv_being_inherited, inheritor_adv, deeproiq);
    COPY_ADV_VALUE(bound_adv_being_inherited, inheritor_adv, bid);
    return 0;
}

int reuse_inherited_q(const advt_data_t* parent_adv, advt_data_t* child_adv) {
    if (!parent_adv || !child_adv) return 0;
    bool is_inherit_coe_flag = false;

    CDEBUG_LOG("one_click_inherit reuse_inherited_value: Start for inheritor adv[%lu]", child_adv->idea_id);
# define COPY_ADV_VALUE(src_adv, dest_adv, value) \
    do { \
        dest_adv->value = src_adv->value; \
    } while(0)    

    CHECK_FATAL_RETURN(parent_adv);
    CHECK_FATAL_RETURN(child_adv);

    if (g_switches_on(enable_one_click_inherit_asp_parent_unitid)) {
        child_adv->final_unit_id_inherited_from = parent_adv->unit_id;
        CDEBUG_LOG("one_click_inherit set child_adv[%lu] final_unit_id_inherited_from to parent_adv->unit_id[%lu]",
            child_adv->unit_id, parent_adv->unit_id);
    }

    if (g_switches_on(enable_one_click_inherit_do_not_inherit_for_exp)) {
        CDEBUG_LOG("one_click_inherit open enable_one_click_inherit_do_not_inherit_for_exp");
        return 0;
    }

    if (!(g_switches_on(enable_one_click_inherit_ctrq_black) && child_adv->is_inherit_ctrq_black)) {
        COPY_ADV_VALUE(parent_adv, child_adv, ctrq);
        COPY_ADV_VALUE(parent_adv, child_adv, pricesort_q);
    } else {
        CDEBUG_LOG("one_click_inherit ctrq_black adv ideaid[%lu] ctrq[%lu] does not take effect inheritance", 
            child_adv->idea_id, child_adv->ctrq);
    }
    COPY_ADV_VALUE(parent_adv, child_adv, deeproiq);
    COPY_ADV_VALUE(parent_adv, child_adv, remain_deeproiq);
    if (g_switches_on(enable_one_click_inherit_coe)) {
        if (child_adv->roiq != 0) {
            child_adv->bid = child_adv->bid * parent_adv->roiq / child_adv->roiq;
        }
    } else {
        if (child_adv->roiq != 0) {
            child_adv->bid = (uint32_t) (child_adv->bid * parent_adv->roiq / child_adv->roiq);
            CDEBUG_LOG("one_click_inherit before roiq inheritance float_bid:[%f]", child_adv->float_bid);
            child_adv->float_bid = (float) (child_adv->float_bid * parent_adv->roiq / child_adv->roiq);
            CDEBUG_LOG("one_click_inherit after roiq inheritance float_bid:[%f], parent_roiq[%u], child_roiq[%u]", 
                child_adv->float_bid, parent_adv->roiq, child_adv->roiq);
        }
    }
    COPY_ADV_VALUE(parent_adv, child_adv, roiq);
    
    // duan zhi neng
    COPY_ADV_VALUE(parent_adv, child_adv, mt_comp_level);

    // 反馈系数
    if (g_switches_on(enable_one_click_inherit_coe) && child_adv->is_inherit_coe_white) {
        if(child_adv->is_ocpc_deep && child_adv->deep_trans_type != 28 && child_adv->deep_trans_type != 29) {
            if (parent_adv->ocpc_deep_ad_coef <= child_adv->ocpc_deep_ad_coef){
                COPY_ADV_VALUE(parent_adv, child_adv, ocpc_deep_ad_coef);
                child_adv->reach_adjust_coe_tag = DEEP_ONE_CLICK_INHERIT_COEF;
                is_inherit_coe_flag = true;
                child_adv->final_unit_id_inherited_from = child_adv->final_unit_id_inherited_from + 1e15;
                CDEBUG_LOG("one_click_inherit adjust child ocpc_deep_ad_coef: parent_ocpc_deep_ad_coef[%f], child_ocpc_deep_ad_coef[%f] child_final_unit_id_inherited_from[%llu]", parent_adv->ocpc_deep_ad_coef, child_adv->ocpc_deep_ad_coef, child_adv->final_unit_id_inherited_from);
            }
        } else {
            if (parent_adv->reach_adjust_coe <= child_adv->reach_adjust_coe) {
                if (std::fabs(child_adv->reach_adjust_coe - 0.0) > 1e-6) {
                    child_adv->bid = child_adv->bid * parent_adv->reach_adjust_coe / child_adv->reach_adjust_coe;
                }
                COPY_ADV_VALUE(parent_adv, child_adv, reach_adjust_coe);
                child_adv->reach_adjust_coe_tag = SHALLOW_ONE_CLICK_INHERIT_COEF;
                is_inherit_coe_flag = true;
                child_adv->final_unit_id_inherited_from = child_adv->final_unit_id_inherited_from + 1e15;
                CDEBUG_LOG("one_click_inherit adjust child reach_adjust_coe: parent_reach_adjust_coe[%f], child_reach_adjust_coe[%f] child_final_unit_id_inherited_from[%llu]", parent_adv->reach_adjust_coe, child_adv->reach_adjust_coe, child_adv->final_unit_id_inherited_from);
            }
        }
    }

    return 0;
}

REGISTER_PLUGIN_FUNCTION(calc_eplay_score)
REGISTER_PLUGIN_FUNCTION(calc_eshow_score)
REGISTER_PLUGIN_FUNCTION(bes_calc_multarget_score)
REGISTER_PLUGIN_FUNCTION(bind_adv_and_inherit)
REGISTER_PLUGIN_FUNCTION(bind_adv_and_inherit_only_q)
REGISTER_PLUGIN_FUNCTION(mt_comp_exit)
} // namespace feedas
} // namespace
