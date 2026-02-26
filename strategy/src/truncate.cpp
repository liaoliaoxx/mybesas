#include "truncate.h"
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
#include "strategy_plugin_dict.pb.h"
#include "redis_process_module.h"
#include "litesearch_redis_adv_info.pb.h"

namespace feed {
namespace feedas {
using im::remix::QueryContext;

const int get_src_id_req_index(QueryContext* q_ctx, int src_id) {
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    for (int index = 0; index < aspreq_data.src_num && index < MAX_SRC_NUM; ++index) {
        CDEBUG_LOG("get_src_id_req_index src_id[%u] index[%u] aspreq_data.src_id[%u]",src_id, index, aspreq_data.src_id[index]);
        if (src_id == aspreq_data.src_id[index]) {
            CDEBUG_LOG("src_id[%d] req_index[%d]", src_id, index);
            return index;
        }
    }
    return -1;
}

int post_set_status(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((advlist != NULL && params != NULL),
            -1, "advlist or params is null");

    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        advt_data_t* adv = *iter;

        if (g_switches_on(ocpc_exp_zero_start) && adv->roiq_bagging_mode == OCPC_ZERO_START_AT) {
            adv->ocpc_level = OCPC_FIRST_LEVEL;     
            CDEBUG_LOG("ocpc_exp_zero_start adv[%lu] ocpc_level[%d]", adv->idea_id, adv->ocpc_level);
        }
        if ((g_switches_on(ocpc_exp_zero_start) ||g_switches_on(ocpc_reverse_exp_as)) && 
                adv->roiq_bagging_mode == OCPC_SECOND_LEVEL_OFF) {
            adv->ocpc_level = OCPC_SECOND_LEVEL;
            CDEBUG_LOG("ocpc_exp_zero_start adv[%lu] ocpc_level[%d]", 
                    adv->idea_id, adv->ocpc_level);
        }

        if (g_switches_on(ocpc_mod_ori_bid)) {
            if (adv->bid_type == OCPC_BID_TYPE && adv->ocpc_level == OCPC_SECOND_LEVEL) {
                adv->ocpc_click_bid = adv->ori_bid;
                adv->ori_bid = adv->bid;
            }
            CDEBUG_LOG("ocpc_modify_ori_bid adv[%lu] ori_bid[%d] ocpc_click_bid[%d] bid[%d]",
                        adv->idea_id, adv->ori_bid, adv->ocpc_click_bid, adv->bid());
        }

        if (g_switches_on(ocpc_zero_start_mod_ori_bid)) {
            if (adv->bid_type == OCPC_BID_TYPE && 
                adv->ocpc_level == OCPC_SECOND_LEVEL && 
                adv->is_ocpc_cancel_1stage) {
                adv->ori_bid = adv->bid;
            }
        }

        ++iter;
    }

    return 0;
}

int show_control(
    QueryContext* q_ctx,
    uint64_t gid,
    const PluginParams* params,
    adv_list_t* advlist,
    void* extra_params, int run_level) {
    
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    advlist->print_advlist("truncate_advlist after cpm compare");

    for (int src_idx = 0; src_idx < TD(q_ctx).aspreq_data.src_num; ++src_idx) {
        if (src_idx >= MAX_SRC_NUM) {
            CFATAL_LOG("src_idx[%d] is more than MAX_SRC_NUM[%d]", src_idx, MAX_SRC_NUM);
            break;
        }
        pack_adv_to_multi_src(q_ctx, advlist, src_idx);
    }
    
    // set filter_id for unpack adv
    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        advt_data_t* adv = *iter;
        if (adv->cmatch != 0) {
            CDEBUG_LOG("adv[%lu] remain for cmatch[%d]", adv->idea_id, adv->cmatch);
            ++iter;
            continue;
        }
        RECORD_ADV_MONITOR(q_ctx, *iter, AS_TRUNCATE_NUM, -1);
        DEBUG_RECORD_DELETED_ADV(*iter, "truncated");
        iter = advlist->delete_adv(iter, AS_TRUNCATE_NUM);
    }
    return 0;
}

bool check_show_mt(
        im::remix::QueryContext *q_ctx, int src_id, iterator& iter) {
    CHECK_WARNING_RETURN(q_ctx != NULL);

    const ShowSrcExpConf* show_src_exp_conf = PD()->get_show_control_src_exp_conf(src_id); 
    if (show_src_exp_conf) {
        uint32_t show_mt_size = show_src_exp_conf->show_mt_size();
        if (0 == show_mt_size) {
            CDEBUG_LOG("src_id[%d] adv[%lu] no show_mt, success", src_id, (*iter)->idea_id);
            return true;
        }
        for (uint32_t i = 0; i < show_mt_size; ++i) {
            if ((*iter)->mt_id == show_src_exp_conf->show_mt(i)) {
                CDEBUG_LOG("src_id[%d] adv[%lu] hit show_mt[%d], success", 
                        src_id, (*iter)->idea_id, (*iter)->mt_id);
                return true;
            }
        }
    } else {
        CDEBUG_LOG("src_id[%d] adv[%lu] no show_src_conf, success", src_id, (*iter)->idea_id);
        return true;
    }
    CDEBUG_LOG("src_id[%d] adv[%lu] not hit show_mt[%d], fail", 
            src_id, (*iter)->idea_id, (*iter)->mt_id);
    return false;
}

int pack_adv_to_multi_src(
        im::remix::QueryContext *q_ctx,
        adv_list_t* advlist,
        int src_idx) {
    CHECK_WARNING_RETURN(q_ctx != NULL && advlist != NULL);

    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    int src_id = aspreq_data.src_id[src_idx];
    
    // set multi_truncate_num
    const ShowSrcExpConf* show_src_exp_conf = PD()->get_show_control_src_exp_conf(src_id); 
    if (show_src_exp_conf) {
        TD(q_ctx).multi_truncate_num[src_idx] = 
            std::min(show_src_exp_conf->truncate_num(), aspreq_data.req_num[src_idx]);
        CDEBUG_LOG("src_id[%d] truncate_num[%d] = min(conf[%d], req[%d])",
                src_id, TD(q_ctx).multi_truncate_num[src_idx], 
                show_src_exp_conf->truncate_num(), aspreq_data.req_num[src_idx]); 
    } else {
        TD(q_ctx).multi_truncate_num[src_idx] = aspreq_data.req_num[src_idx];
        CDEBUG_LOG("src_id[%d] truncate_num[%d] = req[%d]",
                src_id, TD(q_ctx).multi_truncate_num[src_idx], aspreq_data.req_num[src_idx]); 
    }

    uint32_t rank = 0;
    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
        if ((*iter)->cmatch != 0) {
            CDEBUG_LOG("adv[%lu] has been pack for cmatch[%d]", (*iter)->idea_id, (*iter)->cmatch);
            continue;
        }

        // show control add here
        if (!check_show_mt(q_ctx, src_id, iter)) {
            CDEBUG_LOG("adv[%lu] mt[%d] not show in src_id[%d]", 
                    (*iter)->idea_id, (*iter)->mt_id, src_id);
            continue;
        }
        (*iter)->cmatch = aspreq_data.cmatch[src_idx];
        (*iter)->chargelog = aspreq_data.chargelog[src_idx];
        (*iter)->rank = ++rank;

        if (rank >= TD(q_ctx).multi_truncate_num[src_idx]) {
            CDEBUG_LOG("src_id[%d] rank[%d] >= truncate_num[%d]", 
                    src_id, rank, TD(q_ctx).multi_truncate_num[src_idx]);
            return 0;
        }
    }
    return 0;
}




//该函数的功能是为了让出现在词表中中的adv尽可能出现在advt_list的前面
//该插件一定要是截断之前的最后一步过滤
char ENCOURAGE_VIDEO_REDUCE_COST_DICT[] = "encourage_video_reduce_cost_dict";
int encourage_video_add_cost(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((advlist != NULL && params != NULL),
            -1, "advlist or params is null");
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    //临时存放根据消费情况和词表的比例得到的是否挪到前面，避免同计划的多条广告反复查询词典
    std::map<uint64_t, bool> plan_need_add;
    CDEBUG_LOG("encourage_video_reduce_cost start running");
    if (g_switches_on(enable_advlist_compact)) {
        adv_list_t tmp_list("boost_adv_for_encourage_video");
        for (iterator iter = advlist->begin(); iter != advlist->end(); iter++) {
            std::map<uint64_t, bool>::iterator cost_iter = plan_need_add.find((*iter)->plan_id);
            if (cost_iter != plan_need_add.end()) {
                if (cost_iter->second) {
                    CDEBUG_LOG("encourage delete ad [%lu]", (*iter)->idea_id);
                    tmp_list.insert_adv(*iter);
                    advlist->remove_adv_new(iter);
                }
                continue;
            }
            const feed::feedas::new_dict::z::EncourageVideoReduceCost::V* reduce_cost_res_ptr = NULL;
            if ((reduce_cost_res_ptr = EncourageVideoReduceCost::seek(
                aspreq_data.cmatch[0], (*iter)->plan_id)) != NULL) {
                CDEBUG_LOG("reduce_cost change position, plan id [%lu], consume[%f] in cmatch", 
                        (*iter)->plan_id,  reduce_cost_res_ptr->consume());
                tmp_list.insert_adv(*iter);
                plan_need_add[(*iter)->plan_id] = true;
                advlist->remove_adv_new(iter);
            }
        }
        advlist->compact_list();
        for (iterator iter = tmp_list.begin(); iter != tmp_list.end(); iter++) {
            advlist->insert_front_adv(*iter);
        }
    } else {
        for (iterator iter = advlist->begin(); iter != advlist->end();) {
            iterator tmp_iter = iter;
            iter++;
            std::map<uint64_t, bool>::iterator cost_iter = plan_need_add.find((*tmp_iter)->plan_id);
            if (cost_iter != plan_need_add.end()) {
                if (cost_iter->second) {
                    CDEBUG_LOG("encourage delete ad [%lu]", (*tmp_iter)->idea_id);
                    advlist->remove_adv(tmp_iter);
                    advlist->insert_front_adv(*tmp_iter);
                }
                continue;
            }
            const feed::feedas::new_dict::z::EncourageVideoReduceCost::V* reduce_cost_res_ptr = NULL;
            if ((reduce_cost_res_ptr = EncourageVideoReduceCost::seek(
                aspreq_data.cmatch[0], (*tmp_iter)->plan_id)) != NULL) {
                CDEBUG_LOG("reduce_cost change position, plan id [%lu], consume[%f] in cmatch", 
                        (*tmp_iter)->plan_id,  reduce_cost_res_ptr->consume());
                advlist->remove_adv(tmp_iter);
                advlist->insert_front_adv(*tmp_iter);
                plan_need_add[(*tmp_iter)->plan_id] = true;
            }
        }
    }
    return 0;
}

int src_truncate_advlist(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((advlist != NULL && params != NULL),
            -1, "advlist or params is null");
    advlist->print_advlist("truncate_advlist after cpm compare");
    uint32_t src_id = 0;
    //使用run_level来获取srcid,插件能在gid和多广告位队列两种级别自适应
    src_id = get_src_by_run_level(q_ctx, gid, run_level);

    int src_index = get_src_id_req_index(q_ctx, src_id);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    // set multi_truncate_num
    const ShowSrcExpConf* show_src_exp_conf = PD()->get_show_control_src_exp_conf(src_id);
    if (show_src_exp_conf) {
        TD(q_ctx).multi_truncate_num[src_index] =
            std::min(show_src_exp_conf->truncate_num(), aspreq_data.req_num[src_index]);
        CDEBUG_LOG("src_id[%u] truncate_num[%d] = min(conf[%d], req[%d])",
            src_id, TD(q_ctx).multi_truncate_num[src_index],
            show_src_exp_conf->truncate_num(), aspreq_data.req_num[src_index]);
    } else {
        TD(q_ctx).multi_truncate_num[src_index] = aspreq_data.req_num[src_index];
        CDEBUG_LOG("src_id[%u] truncate_num[%d] = req[%d]",
            src_id, TD(q_ctx).multi_truncate_num[src_index], aspreq_data.req_num[src_index]);
    }
    uint32_t ocpc_adv_remain = 0;
    uint32_t ocpc_lab_adv_remain = 0;
    uint32_t adv_num = 0;
    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        if ((*iter)->cmatch != 0) {
            CDEBUG_LOG("adv[%lu] has been pack for cmatch[%d]", (*iter)->idea_id, (*iter)->cmatch);
            ++iter;
            continue;
        }
        if (adv_num < TD(q_ctx).multi_truncate_num[src_index]) {
            (*iter)->cmatch = aspreq_data.cmatch[src_index];
            (*iter)->chargelog = aspreq_data.chargelog[src_index];
            adv_num += 1;
            ++iter;
        } else {
            CDEBUG_LOG("src_id[%u] filter adv[%lu] for adv_num[%u] >= truncate_num[%u]",
                src_id, (*iter)->idea_id, adv_num, TD(q_ctx).multi_truncate_num[src_index]);
            RECORD_ADV_MONITOR(q_ctx, *iter, AS_TRUNCATE_NUM, -1);
            DEBUG_RECORD_DELETED_ADV(*iter, "truncate advlist");
            iter = advlist->delete_adv(iter, AS_TRUNCATE_NUM);
        }
    }
    return 0;
}

// 单数据源广告位show_control,一个广告位对应一个数据源
int default_show_control(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((advlist != NULL && params != NULL),
            -1, "advlist or params is null");

    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    advlist->print_advlist("truncate_advlist after cpm compare");
    uint32_t src_id = 0;
    //使用run_level来获取srcid,插件能在gid和多广告位队列两种级别自适应
    src_id = get_src_by_run_level(q_ctx, gid, run_level);

    int place_index = get_src_id_req_index(q_ctx, src_id);
    CDEBUG_LOG("default_show_control function gid[%u] place_id[%u], place_index[%u], src_num[%u] ",gid, src_id, place_index, aspreq_data.src_num);
    if (place_index < 0 || place_index >= aspreq_data.src_num) {
        return -1;
    }
    // set multi_truncate_num
    const ShowSrcExpConf* show_src_exp_conf = PD()->get_show_control_src_exp_conf(src_id);
    if (show_src_exp_conf) {
        const std::string& nar_switch_srcids = PD()->global_params_conf->nar_switch_srcids();
        if (g_switches_on(nar_sort_and_price_v2_increase_adv_num)
                && is_src_in_config(nar_switch_srcids, src_id)
                && aspreq_data.is_feed_async_ad == 0) {
            // cmatch=545 spcail truncate strategy, advlist real truncate in NAR module
            TD(q_ctx).multi_truncate_num[place_index] = show_src_exp_conf->truncate_num();
            // record real advlist length
            TD(q_ctx).adv_real_return_num = std::min(advlist->size(), show_src_exp_conf->truncate_num());
            CDEBUG_LOG("default_show_control adv_real_return_num[%d]", TD(q_ctx).adv_real_return_num);
        } else {
            TD(q_ctx).multi_truncate_num[place_index] =
                    std::min(show_src_exp_conf->truncate_num(), aspreq_data.req_num[place_index]);
        }
        
        CDEBUG_LOG("place_id[%u] truncate_num[%d] = min(conf[%d], req[%d])",
            src_id, TD(q_ctx).multi_truncate_num[place_index],
            show_src_exp_conf->truncate_num(), aspreq_data.req_num[place_index]);
    } else {
        TD(q_ctx).multi_truncate_num[place_index] = aspreq_data.req_num[place_index];
        CDEBUG_LOG("place_id[%u] truncate_num[%d] = req[%d]",
            src_id, TD(q_ctx).multi_truncate_num[place_index], aspreq_data.req_num[place_index]);
    }


    // 激励图集，广告队列不包含视频则调整truncate_num值
    if (g_switches_on(enable_encourage_pics) && TD(q_ctx)._is_support_encourage_pics
            && td.aspreq_data.encourage_pics_return_pics && td.aspreq_data.template_ad_num > 0) {
        TD(q_ctx).multi_truncate_num[place_index] = td.aspreq_data.template_ad_num;
        CDEBUG_LOG("default_show_control set truncate_num to templateAdNum[%u]", td.aspreq_data.template_ad_num);
    }

    uint32_t ocpc_adv_remain = 0;
    uint32_t ocpc_lab_adv_remain = 0;
    uint32_t adv_num = 0;
    uint32_t program_idea_adv_remain = 0;
    int32_t expand_quota = 0;
    std::unordered_set<std::string> apk_dedup_set;

    if (g_switches_on(enable_asn_expand) && td.expand_asn_params_ptr != nullptr) {
        expand_quota = td.expand_asn_params_ptr->expand_quota();
        CDEBUG_LOG("set expand_quota[%u]", expand_quota);
    }

    if (g_switches_on(bes_random_truncate) && TD(q_ctx)._ls_cache_info.cache_type != 0 && 
            params->has_random_truncate_coefficient()) {
        uint32_t random_truncate_num = (uint32_t)(params->random_truncate_coefficient() * 
                TD(q_ctx).multi_truncate_num[place_index]); 
        for (iterator iter = advlist->begin(); iter != advlist->end();) {
            if (adv_num < random_truncate_num) {
                ++iter;
                ++adv_num;
            } else {
                CDEBUG_LOG("place_id[%u] filter adv[%lu] for adv_num[%u] >= truncate_num[%u]",
                    src_id, (*iter)->idea_id, adv_num, TD(q_ctx).multi_truncate_num[place_index]);
                RECORD_ADV_MONITOR(q_ctx, *iter, AS_TRUNCATE_NUM, -1);
                DEBUG_RECORD_DELETED_ADV(*iter, "truncate advlist");
                iter = advlist->delete_adv(iter, AS_TRUNCATE_NUM);
            }
        }
        advlist->shuffle();
        adv_num = 0;
    }
    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        std::string apk_name = gen_apk_sign(*iter, td);
        if (adv_num < TD(q_ctx).multi_truncate_num[place_index]) {
            (*iter)->cmatch = aspreq_data.cmatch[place_index];
            (*iter)->chargelog = aspreq_data.chargelog[place_index];
            adv_num += 1;
            if ((*iter)->ocpc_level == OCPC_SECOND_LEVEL && (*iter)->bid_type == OCPC_BID_TYPE) {
                ocpc_adv_remain++;
            }
            if ((*iter)->match_type == MATCH_TYPE_OCPC_ANN) {
                ocpc_lab_adv_remain++;
            }
            if (g_switches_on(program_adv_filter_remain_monitor)) {
                if ((*iter)->is_program_idea) {
                    program_idea_adv_remain++;
                }
            }
            if (g_switches_on(enable_add_q_cache_monitor)) {
                if (td.filter_cache_unit_monitor_set.find((*iter)->unit_id) != td.filter_cache_unit_monitor_set.end()) {
                    CDEBUG_LOG("default show control, filter_cache_unit_monitor_set find unit_id[%lu]", (*iter)->unit_id);
                    td.show_control_cache_unit_num++;
                }
                if (td.filter_cache_idea_monitor_set.find((*iter)->com_idea_id) != td.filter_cache_idea_monitor_set.end()) {
                    CDEBUG_LOG("default show control, filter_cache_idea_monitor_set find idea_id[%lu]", (*iter)->com_idea_id);
                    td.show_control_cache_idea_num++;
                }
            } 
            if (g_switches_on(enable_asn_expand)) {
                apk_dedup_set.insert(apk_name);
            }
            ++iter;
        } else {
            CDEBUG_LOG("place_id[%u] filter adv[%lu] for adv_num[%u] >= truncate_num[%u]",
                src_id, (*iter)->idea_id, adv_num, TD(q_ctx).multi_truncate_num[place_index]);
            RECORD_ADV_MONITOR(q_ctx, *iter, AS_TRUNCATE_NUM, -1);
            DEBUG_RECORD_DELETED_ADV(*iter, "truncate advlist");

            if (g_switches_on(enable_asn_expand) 
                    && (*iter)->enable_asn_expand && td.enable_asn_expand[AS_TRUNCATE_NUM]
                    && expand_quota > 0 && apk_dedup_set.find(apk_name) == apk_dedup_set.end()) {
                expand_quota--;
                apk_dedup_set.insert(apk_name);
                if (!(*iter)->is_filtered_forward) {
                    (*iter)->is_filtered_forward = true;
                    (*iter)->filter_id = AS_TRUNCATE_NUM;
                }
                (*iter)->cmatch = aspreq_data.cmatch[place_index];
                (*iter)->chargelog = aspreq_data.chargelog[place_index];
                CDEBUG_LOG("recall adv[%u] for expand asn, filter_id[%u]", (*iter)->user_id, (*iter)->filter_id);
                iter++;
            } else {
                iter = advlist->delete_adv(iter, AS_TRUNCATE_NUM);
            }
        }
    }
    TD(q_ctx).ocpc_adv_remain_statistics[AS_TRUNCATE_REMAIN_NUM][OCPC_REMAIN] = ocpc_adv_remain;
    TD(q_ctx).ocpc_adv_remain_statistics[AS_TRUNCATE_REMAIN_NUM][OCPC_LAB_REMAIN] = ocpc_lab_adv_remain;
    if (g_switches_on(program_adv_filter_remain_monitor)) {
        TD(q_ctx).ocpc_adv_remain_statistics[AS_TRUNCATE_REMAIN_NUM][PROGRAM_IDEA_REMAIN] = program_idea_adv_remain;
    }
    return 0;
}

int set_mt_src_info(
        QueryContext* q_ctx,
        const PluginParams* params,
        std::map<uint32_t, uint32_t>& mt_src_info) {
    CHECK_STAT((q_ctx != NULL && params != NULL), -1, "q_ctx or params is null");
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    try {
        for (int i = 0; i < params->src_info_size(); ++i) {
            uint32_t src_id = params->src_info(i).src_id();
            std::string mt_list_conf = params->src_info(i).mt_list();
            CDEBUG_LOG("src_id[%u] mt_list_conf[%s]", src_id, mt_list_conf.c_str());
            std::vector<std::string> mt_vector;
            boost::split(mt_vector, mt_list_conf, boost::is_any_of(","));
            for (size_t i = 0; i < mt_vector.size(); ++i) {
                uint32_t mt_id  = boost::lexical_cast<uint32_t>(mt_vector[i].c_str());
                if (mt_src_info.find(mt_id) == mt_src_info.end()) {
                    mt_src_info.insert(std::pair<uint32_t, uint32_t>(mt_id, src_id));
                    CDEBUG_LOG("mt_src_info add mt_id[%u] src_id[%u]", mt_id, src_id);
                }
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
    return 0;
}

int ocpc_plus_postpro(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((advlist != NULL), -1, "advlist is null");

    advlist->print_advlist("truncate_advlist after cpm compare");

    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        advt_data_t* adv = *iter;

        CDEBUG_LOG("ideaid[%lu] bid[%u] ocpc_plus_strategy_type[%u]",
            adv->idea_id, adv->bid(), adv->ocpc_plus_strategy_type);

        //修改match_type=MATCH_TYPE_OCPC_ANN
        if(!g_switches_on(ocpc_lab_status)) {
            if (adv->is_ocpc_plus && adv->ocpc_plus_strategy_type != 0x00) {
                adv->match_type_before_ocpc_plus = adv->match_type;
                adv->match_type = MATCH_TYPE_OCPC_ANN;

                CDEBUG_LOG("ideadid[%lu] match_type_before_ocpc_plus[%u] match_type[%u]",
                        adv->idea_id, adv->match_type_before_ocpc_plus, adv->match_type);
            }
        }

        //ocpc_plus_strategy_type到ocpc_lab_status的映射
        if (g_switches_on(ocpc_lab_status)) {
            if (adv->ocpc_plus_strategy_type & OCPC_PLUS_ANN) {
                adv->ocpc_lab_status = OCPC_LAB_BS;
            }
            CDEBUG_LOG("ideadid[%lu] ocpc_plus_strategy_type[%x] ocpc_lab_status[%u]", 
                    adv->idea_id, adv->ocpc_plus_strategy_type, adv->ocpc_lab_status);
        }

        iter++;
    }

    return 0;
}

// 只针对阅后推异步请求进行截断
int feed_async_truncate(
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

    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        advt_data_t* adv = *iter;
        if (adv->bid_type == CPM_BID_TYPE || adv->ocpm_level == FROM_OCPC_SECOND_LEVEL) {
            adv->ori_ad_cpm = (uint64_t)(adv->price * (Q_FACTOR / 1000));
        } else {
            adv->ori_ad_cpm = (uint64_t)(adv->price * (*iter)->ctrq);
        }
        
        if (g_switches_on(feed_after_read_ming_type_filter)
                && aspreq_data.is_feed_async_ad == 6
                && adv->mining_type != MINING_TYPE_AFTER_READ_ADS_FROM_XBOX
                && adv->mining_type != MINING_TYPE_INFO_TITLE_ANN) {
            RECORD_ADV_MONITOR(q_ctx, *iter, FEED_ASYNC_FLT_NUM, -1);
            DEBUG_RECORD_DELETED_ADV(*iter, "feed_async_flt");
            iter = advlist->delete_adv(iter, FEED_ASYNC_FLT_NUM);
            continue;
        } 

        if (g_switches_on(reshow_ads_pass_flt_strategy) && adv->need_reshow) {
            CDEBUG_LOG("reshow ad[%lu] pass FEED_ASYNC_FLT", adv->idea_id);
            ++iter;
            continue;
        }

        CDEBUG_LOG("adv[%lu] ori_ad_cpm[%lu]", adv->idea_id, adv->ori_ad_cpm);
        bool is_cpm_pk_async_pv = false;
        if (g_switches_on(feed_async_truncate_new_config)) {
            // 通过读配置 cpm_pk_filter_async_list 判断当前异步pv是否走 cpm pk过滤逻辑
            if (is_src_in_config(params->cpm_pk_filter_async_list(), aspreq_data.is_feed_async_ad)) {
                is_cpm_pk_async_pv = true;
            }
        } else if (aspreq_data.is_feed_async_ad == 2) {
            is_cpm_pk_async_pv = true;
        }
        CDEBUG_LOG("cpm_pk_async_list[%s] feed_async_ad[%u] is_cpm_pk[%d] cpm_discount[%0.2lf] last_cpm[%lu]", 
                params->cpm_pk_filter_async_list().c_str(), aspreq_data.is_feed_async_ad, 
                (int)is_cpm_pk_async_pv, params->ori_ad_cpm_discount(), aspreq_data.last_cpm);

        if (g_switches_on(feed_async_truncate) 
                && is_cpm_pk_async_pv
                && adv->ori_ad_cpm < params->ori_ad_cpm_discount() * aspreq_data.last_cpm) {
            CDEBUG_LOG("place_id[%u] filter adv[%lu] for ori_ad_cpm[%lu] < ori_ad_cpm_discount[%0.2f] * last_cpm[%lu]",
                src_id, adv->idea_id, adv->ori_ad_cpm, params->ori_ad_cpm_discount(), aspreq_data.last_cpm);
            RECORD_ADV_MONITOR(q_ctx, *iter, FEED_ASYNC_FLT_NUM, -1);
            DEBUG_RECORD_DELETED_ADV(*iter, "feed_async_flt");
            iter = advlist->delete_adv(iter, FEED_ASYNC_FLT_NUM);
        } else {
            ++iter;
        }
    }
    return 0;
}

extern char BES_CPM_THR_DICT[];
int cache_and_filter_advs(
    QueryContext* q_ctx,
    uint64_t gid,
    const PluginParams* params,
    adv_list_t* advlist,
    void* extra_params, int run_level){
    CHECK_STAT((q_ctx != NULL && advlist != NULL && params != NULL),
            -1, "q_ctx or advlist or params is null");
    ThreadData& td = TD(q_ctx);
    ls_cache_info& cache_info = td._ls_cache_info;
    if (g_switches_on(add_bes_cache)) {
        if (cache_info.cache_type != 0 || (cache_info.cache_priority != FIRST_PRIORITY && 
                    td._ls_cache_info.cache_priority != BES_CACHE_PRIORITY)){
            return 0;
        }
    } else {
        if (cache_info.cache_priority != FIRST_PRIORITY) {
            return 0;
        }
    } 
    if ((td.aspreq_data.device_id[0] == '\0' && (!g_switches_on(supply_device_id) || td.device_id_cache[0] == '\0'))
            || (cache_info.cache_priority == FIRST_PRIORITY && 
                (cache_info.prefix.empty() || cache_info.tu_group.empty()))) {
        CWARNING_LOG("device_id or prefix or tu_group empty, skip redis process");
        if (td._ls_cache_info.cache_priority == BES_CACHE_PRIORITY) {
            cache_info.cache_priority = 0;
            return 0;
        }
        cache_info.cache_priority = 0;
    } else {
        uint32_t cache_truncate_num = 0;
        if (g_switches_on(add_bes_cache) && td._ls_cache_info.cache_priority == BES_CACHE_PRIORITY) {
            cache_truncate_num = params->bes_cache_truncate_num();
        } else {
            cache_truncate_num = params->cache_truncate_num();
        }
        int cache_count = 0;
        if (cache_truncate_num > 0){
            for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
                advt_data_t* adv = *iter;
                if (!adv) {
                    continue;
                }

                if (g_switches_on(recall_from_minbid_filter_not_cache) && adv->is_recall_from_minbid_filter) {
                    CDEBUG_LOG("adv[%lu] is recall from minbid filter, skip into cache", adv->idea_id);
                    continue;
                }

                if (FLAGS_enable_cache_multi_product && g_switches_on(enable_cache_multi_product)) {
                    bool skip = false;
                    switch(adv->ad_type) {
                        case PA_PRODUCT_AD_TYPE:
                        case PA_CAMPAIGN_AD_TYPE:
                        case PA_ECOMMENCE_STORE_CREATIVE_AD_TYPE:
                        case PA_ECOMMENCE_STORE_PRODUCT_AD_TYPE:
                        case STORE_PRODUCT_AD_TYPE:
                            if (td._ls_cache_info.cache_priority == BES_CACHE_PRIORITY && 
                                    bit_true(cache_info.cache_product, CACHE_PRODUCT_PA)) {
                                CDEBUG_LOG("cache pa is true, adv[%lu], cache_product[%u]", adv->idea_id, cache_info.cache_product);
                                break;
                            }

                            if (td._ls_cache_info.cache_priority == BES_CACHE_PRIORITY && 
                                    bit_true(cache_info.cache_product, CACHE_PRODUCT_PA_COMMON) && 
                                    adv->pa_is_from_adv) {
                                CDEBUG_LOG("cache pa common is true, adv[%lu], cache_product[%u]", adv->idea_id, cache_info.cache_product);
                                break;
                            }

                            if (g_switches_on(enable_check_bes_request_feeddnnbesq_status)) {
                                if (adv->is_bes_request_feeddnnbesq_succ) {
                                    skip = true;
                                }
                            }
                            break;
                        case BAICHUAN_AD_TYPE1:
                        case BAICHUAN_AD_TYPE2:
                        case BAICHUAN_FC_AD_TYPE:
                        case BAICHUAN_FC_PROXY_AD_TYPE:
                        case TIANYI_PRODUCT_AD_TYPE:
                        case GD_PRODUCT_AD_TYPE:
                            if (td._ls_cache_info.cache_priority == BES_CACHE_PRIORITY &&
                                    !bit_true(cache_info.cache_product, CACHE_PRODUCT_BES_OR_FEED)) {
                                skip = true;
                                break;
                            }
                            if(g_switches_on(enable_check_bes_request_feeddnnbesq_status)) {
                                if (!adv->is_bes_request_feeddnnbesq_succ) {
                                    CDEBUG_LOG("adv ideaid[%lu] requested feeddnnbesq failed, could not be writen into session cache", adv->idea_id);
                                    skip = true;
                                }
                            }
                            break;
                        default:
                            break;
                    }
                    if (skip) {
                        CDEBUG_LOG("cache adv in truncate, adv[%lu] ad_type[%u], skip", adv->idea_id, adv->ad_type);
                        continue;
                    }
                } else {
                    if (g_switches_on(enable_check_bes_request_feeddnnbesq_status)){
                        if (!adv->is_bes_request_feeddnnbesq_succ) {
                            CDEBUG_LOG("adv ideaid[%lu] requested feeddnnbesq failed, could not be writen into session cache", adv->idea_id);
                            continue;
                        }
                    }
                }
                cache_info.cache_adv_list.insert_adv(adv);
                CDEBUG_LOG("cache adv in truncate, adv[%lu] ad_type[%u], added pa_is_from_adv[%u]", 
                        adv->idea_id, adv->ad_type, adv->pa_is_from_adv);
                ++cache_count;
                if (FLAGS_enable_cache_multi_product && g_switches_on(enable_cache_multi_product)) {
                    if (adv->ad_type == PA_PRODUCT_AD_TYPE ||
                            adv->ad_type == PA_CAMPAIGN_AD_TYPE ||
                            adv->ad_type == PA_ECOMMENCE_STORE_CREATIVE_AD_TYPE ||
                            adv->ad_type == PA_ECOMMENCE_STORE_PRODUCT_AD_TYPE ||
                            adv->ad_type == STORE_PRODUCT_AD_TYPE) {
                        if (bit_true(cache_info.cache_product, CACHE_PRODUCT_PA)) {
                            ++cache_info.product_cache_count[CACHE_PRODUCT_PA];
                        } else if (bit_true(cache_info.cache_product, CACHE_PRODUCT_PA_COMMON)) {
                            ++cache_info.product_cache_count[CACHE_PRODUCT_PA_COMMON];
                        } 
                    } else {
                        ++cache_info.product_cache_count[CACHE_PRODUCT_BES_OR_FEED];
                    }
                }
                if (cache_count == cache_truncate_num){
                    break;
                }
            }
              
        }
        CDEBUG_LOG("ori_adv_num=%u, cache_count=%u, cache_truncate_num=%u", advlist->size(), cache_count, 
                cache_truncate_num);
        cache_info.ori_adv_num = advlist->size();
        cache_info.cache_count = cache_count;
        if (td._ls_cache_info.cache_priority == BES_CACHE_PRIORITY) {
            return 0;
        }
    }

    CacheItem cache_item;
    cache_item.timestamp = get_us_time();

    for (iterator iter = advlist->begin(); iter != advlist->end(); ) {
        advt_data_t* adv = *iter;
        if (!adv) {
            ++iter;
            continue;
        }
        if (td._ls_cache_info.cpm_filter_idea_set.find(adv->idea_id) != td._ls_cache_info.cpm_filter_idea_set.end()) {  // cpm filter
            //double cpm = adv->pricesort_q * adv->bid;
            CDEBUG_LOG("back_cpm_filter filter adv[%lu] for ctr[%u] bid[%u]  cpm_thr[%0.1f]",
                   adv->idea_id, adv->ctrq, adv->bid(), adv->cpm_thr);
            DEBUG_RECORD_DELETED_ADV(adv, "cpm filter");
            if (g_switches_on(refresh_count_cache_mincpm)) {
                cache_item.ideaid_list.push_back(adv->idea_id);
                cache_item.unitid_list.push_back(adv->unit_id);
                CDEBUG_LOG("insert adv to cache mincpm, ideaid[%lu], unitid[%lu]",
                                 adv->idea_id, adv->unit_id);
            }
            RECORD_ADV_MONITOR(q_ctx, adv, CPM_FLT_NUM, -1);
            iter = advlist->delete_adv(iter, CPM_FLT_NUM);
            continue;
        }
        ++iter;
    }
    td.cache_info.emplace_back(cache_item);
    return 0;
}
int set_rrate_price(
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
        uint32_t price = adv->price;
        const float EPSILON = 1e-6;
        if (adv->rrate > EPSILON) {
            adv->price = (uint32_t)(adv->price / adv->rrate + 0.5);
            CDEBUG_LOG("adv[%lu], price[%u] adjust to rrate_price[%u] by rrate[%0.3f]", 
                    adv->idea_id, price, adv->price(), adv->rrate);
        }
    }
    return 0;
}

int novel_adv_combine(
    QueryContext* q_ctx,
    uint64_t gid,
    const PluginParams* params,
    adv_list_t* advlist,
    void* extra_params, int run_level)
{
    CHECK_STAT((q_ctx != NULL && advlist != NULL && params != NULL),
            -1, "q_ctx or advlist or params is null");

    if (advlist->size() == 0) {
        CDEBUG_LOG("advlist is empty");
        return 0;
    }
    CDEBUG_LOG("novel_adv_combine begin!!!");
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    if (aspreq_data.src_num > 1) {
        CDEBUG_LOG("multi_srcid pv no need combine");
        return 0;
    }
    uint32_t first_mt = 0;
    uint32_t ad_num = 0;
    bool is_combine = false;
    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        advt_data_t* adv = *iter;
        if (ad_num == 0) {
            first_mt = adv->mt_id;
            ++iter;
        } else if (first_mt == SB_WAP_MULTI_PIC_STYLENO || first_mt == SB_WAP_SINGLE_PIC_STYLENO) {
            if (adv->mt_id != SB_WAP_MULTI_PIC_STYLENO && adv->mt_id != SB_WAP_SINGLE_PIC_STYLENO
                    && adv->mt_id != APP_DOWNLOAD_MULTI_PIC_STYLENO) {
                RECORD_ADV_MONITOR(q_ctx, adv, NOVEL_COMB_FLT_NUM, -1);
                DEBUG_RECORD_DELETED_ADV(adv, "novel adv comb filter");
                iter = advlist->delete_adv(iter, NOVEL_COMB_FLT_NUM);
            } else {
                is_combine = true;
                break;
            }
        } else if (first_mt == APP_DOWNLOAD_MULTI_PIC_STYLENO) {
            if (adv->mt_id != SB_WAP_MULTI_PIC_STYLENO && adv->mt_id != SB_WAP_SINGLE_PIC_STYLENO) {
                RECORD_ADV_MONITOR(q_ctx, adv, NOVEL_COMB_FLT_NUM, -1);
                DEBUG_RECORD_DELETED_ADV(adv, "novel adv comb filter");
                iter = advlist->delete_adv(iter, NOVEL_COMB_FLT_NUM);
            } else {
                is_combine = true;
                break;
            }
        } else {
            CDEBUG_LOG("first_mt [%d] is not comb_mt",first_mt);
            break;
        }
        ++ad_num;
    }

    if (!is_combine && aspreq_data.req_num[0] > 1) {
        --aspreq_data.req_num[0];
        CDEBUG_LOG("is_combine fail truncate num reduce to [%d]",aspreq_data.req_num[0]); 
    }

    return 0;
}
//猜你喜欢流量重排序
int query_title_sim_revise(
    QueryContext* q_ctx,
    uint64_t gid,
    const PluginParams* params,
    adv_list_t* advlist,
    void* extra_params, int run_level)
{
    CHECK_STAT((q_ctx != NULL && advlist != NULL && params != NULL),
            -1, "q_ctx or advlist or params is null");
    
    if (advlist->size() == 0) {
        CDEBUG_LOG("advlist is empty");
        return 0;
    }
    advlist->print_advlist("before query_title_sim_revise");
    CDEBUG_LOG("query_title_sim_revise begin!!!");

    float query_title_sim_thr = params->query_title_sim_thr();
    float query_title_sim_factor = params->query_title_sim_factor();
    adv_list_t query_title_sim_high_list("query_title_sim_high_list");   
    adv_list_t query_title_sim_low_list("query_title_sim_low_list");
    
    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
        advt_data_t* adv = *iter;
        if (!adv) {
            continue;
        }
        float query_title_sim = adv->query_title_sim;
        adv->query_title_sim_price = adv->price + query_title_sim_factor*query_title_sim;
        CDEBUG_LOG("adv[%lu] query_title_sim[%.3f] query_title_sim_factor[%.3f] price[%u] get query_title_sim_price[%.3f]",
                adv->idea_id, query_title_sim, query_title_sim_factor, adv->price(), adv->query_title_sim_price);
        if (adv->query_title_sim > query_title_sim_thr) {
            query_title_sim_high_list.insert_adv(adv);
            CDEBUG_LOG("adv[%lu] query_title_sim[%.3f] > query_title_sim_thr[%.3f] insert into query_title_sim_high_list",
                adv->idea_id, query_title_sim, query_title_sim_thr);
        } else {
            query_title_sim_low_list.insert_adv(adv);
            CDEBUG_LOG("adv[%lu] query_title_sim[%.3f] <= query_title_sim_thr[%.3f] insert into query_title_sim_low_list",
                adv->idea_id, query_title_sim, query_title_sim_thr);
        }
    }
    CDEBUG_LOG("query_title_sim_high_list_size[%u] query_title_sim_low_list_size[%u]",
        query_title_sim_high_list.size(), query_title_sim_low_list.size());
    ubmonitor::monitor_record_general_value(q_ctx, query_title_sim_high_list.size() * 1.0, "query_title_sim_high_list_size", "query_title_sim");
    ubmonitor::monitor_record_general_value(q_ctx, query_title_sim_low_list.size() *1.0, "query_title_sim_low_list_size", "query_title_sim");

    if (params->set_query_title_sim_high_before() == 1) {
        advlist->clear();
        advlist->append_advlist(&query_title_sim_high_list);
        advlist->append_advlist(&query_title_sim_low_list);
        CDEBUG_LOG("set query_title_sim_high_before");
        advlist->print_advlist("after set_query_title_sim_high_before");
    }
    
    if (params->sort_advlist_by_query_title_sim_price() == 1) {
        advlist->sort(compare_by_query_title_sim_price);
        CDEBUG_LOG("sort_advlist_by_query_title_sim_price");
        advlist->print_advlist("after sort_advlist_by_query_title_sim_price");
    }

    return 0;
}

int cache_nl_advs(
    QueryContext* q_ctx,
    uint64_t gid,
    const PluginParams* params,
    adv_list_t* advlist,
    void* extra_params, int run_level){
    CHECK_STAT((q_ctx != NULL && advlist != NULL && params != NULL),
            -1, "q_ctx or advlist or params is null");
    if (FLAGS_new_nl_platform) { 
        return 0;
    }
    if (!(FLAGS_nl_post_processing && g_switches_on(nl_post_processing))) {
        return 0;
    }
    ThreadData& td = TD(q_ctx);
    ls_nl_cache_info& nl_cache_info = td._ls_nl_cache_info;

    advlist->print_advlist("cache_nl_advs");
    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
        advt_data_t* adv = *iter;
        if (!adv) {
            continue;
        }
        nl_cache_info.nl_cache_adv_list.insert_adv(adv);
    }
    CDEBUG_LOG("[nl_cache_post] cache_nl_advs: %d", nl_cache_info.nl_cache_adv_list.size());
    return 0;
}

bool compare_by_query_title_sim_price(advt_data_t* const & left, advt_data_t* const & right) {
    if (left->query_title_sim_price != right->query_title_sim_price) {
        return left->query_title_sim_price > right->query_title_sim_price;
    }
    if (left->query_title_sim != right->query_title_sim) {
        return left->query_title_sim > right->query_title_sim;
    }
    return left->idea_id < right->idea_id;
}



REGISTER_PLUGIN_FUNCTION(show_control)
REGISTER_PLUGIN_FUNCTION(cache_and_filter_advs)
REGISTER_PLUGIN_FUNCTION(cache_nl_advs)
REGISTER_PLUGIN_FUNCTION(default_show_control)
REGISTER_PLUGIN_FUNCTION(feed_async_truncate)
REGISTER_PLUGIN_FUNCTION(post_set_status)
REGISTER_PLUGIN_FUNCTION(ocpc_plus_postpro)
REGISTER_PLUGIN_FUNCTION(encourage_video_add_cost)
REGISTER_PLUGIN_FUNCTION(set_rrate_price)
REGISTER_PLUGIN_FUNCTION(novel_adv_combine)
REGISTER_PLUGIN_FUNCTION(query_title_sim_revise)

} // namespace feedas
} // namespace
