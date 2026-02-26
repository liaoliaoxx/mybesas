/***************************************************************************
 *
 * Copyright (c) 2020 Baidu.com, Inc. All Rights Reserved
 *
 **************************************************************************/



/**
 * @file style_process.cpp
 * @author zhangshijing01@baidu.com
 * @date 2020/03/06
 * @brief
 *
 **/

#include "style_process.h"
#include "post_process_module.h"
#include "adrest_process_module.h"
#include "feedas_adv_data.h"
#include "common_data_struct.h"
#include "feedas_thread_data.h"
#include "req_process_module.h"
#include "upin_process_module.h"
#include "upin_data.h"
#include "usercenter_process_module.h"
#include "feedas_rcv_url.h"
#include "feedas_dict.h"
#include "feedas_lib_md5.h"
#include "libsfenc.h"
#include "enc_util/karea_util.h"
#include "el_string.h"
#include "feedas_ubmonitor.h"
#include "feedas_utils.h"
#include "kaiwu_process_module.h"
#include "data_prepare.h"
#include "user_locations.pb.h"
#include "predict_schema_defines.h"
#include "feedas_process_data.h"
#include "ul_sign.h"
#include "sshell.h"
#include "landing_page_process.h"
#include <algorithm>
#include <cmath>
#include <time.h>
#include <xbuiltin/DictV2.h>
#include <google/protobuf/descriptor.h>
#include <google/protobuf/message.h>
#include <google/protobuf/generated_message_util.h>
#include <google/protobuf/repeated_field.h>
#include <google/protobuf/extension_set.h>
#include <google/protobuf/generated_message_reflection.h>
#include <base/base64.h>
#include "novel_label_user_dict.pb.h"
#include "bsl/var/GbkJsonDeserializer.h"
#include "bes_adcpm_fea_dict_post.pb.h"
#include "zhitou_device_url.pb.h"
#include "style_plugin_dict.pb.h"
#include "intentservice_process_module.h"
#include "zhitou_url_whitelist_dict.pb.h"
#include "k12_whitelist_unitid_srcid.pb.h"
#include "rcv_url_handler.h"
#include "pa_constants.h"
#include "base/string_printf.h"
#include "tianlu_interface.pb.h"
#include "style_optimization_request.pb.h"

namespace feed {
namespace feedas {
using::uap::utility::ei_transformer::mizong::UserLocations;
extern char BCP_AUTH_USERID[];
extern char MINI_PROG_APPID[];
char DOWNLOAD_CMATCH_BAIDULITEID_BLACKLIST_DICT[] = "download_cmatch_baiduliteid_blacklist_dict";
char Tu_User_Eplay_Time_Dict[] = "tu_user_eplay_time_dict";
char EPLAY_BLACKLIST_DICT[] = "eplay_blacklist_dict";
char Bes_Eplay_Black_List_Dict[] = "bes_eplay_black_list_dict";
char Bes_Eplay_White_List_Dict[] = "bes_eplay_white_list_dict";
char GOV_USERID_DICT[] = "gov_userid_dict";
char URL_WILDCARD_BUNDLE_ID_WHITE_DICT[] = "url_wildcard_bundle_id_white_dict";
char BDVID_APPEND_DICT[] = "bdvid_append_dict";
char CLICKID_REWRITE_DICT[] = "clickid_rewrite_dict";

//stage_name : pv_prepare
//strategy_name : truncate
//多队列pv级广告截断
int multiadvlist_pv_truncate(
        im::remix::QueryContext* q_ctx,
        const StylePluginParams* params) {
    CHECK_WARNING_RETURN(NULL != q_ctx);
    CDEBUG_LOG("do multiadvlist_pv_truncate in style process");
    BEGIN_FUNC_TIME_TRACKER(q_ctx, "post_multiadvlist_pv_truncate");
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    uint32_t as_truncate_num = aspreq_data.as_truncate_num;
    adv_list_t& src_show_advlist = td.src_show_advlist;
    //广告队列 若通过exp方式后置 as_truncate 针对 src_info.src_advlist 做截断
    src_res_t& src_res = td.src_adv_res;

    // calculate final truncate num
    uint32_t truncate_num = 0;
    for (int src_idx = 0; src_idx < aspreq_data.src_num; ++src_idx) {
        if (src_idx >= MAX_SRC_NUM) {
            CFATAL_LOG("src_idx[%d] is more than MAX_SRC_NUM[%d]", src_idx, MAX_SRC_NUM);
            break;
        }
        truncate_num += td.multi_truncate_num[src_idx];
        if (g_switches_on(bes_multiadvlist_pv_truncate_advlist_exp)) {
            truncate_num += aspreq_data.req_num[src_idx];
            CDEBUG_LOG("besas: multiadvlist_pv_truncate add truncate_num = req_num[%d]",
                aspreq_data.req_num[src_idx]);
        }
    }

    uint32_t final_truncate_num = min(as_truncate_num, truncate_num);
    CDEBUG_LOG("final_truncate_num[%u] = min(as_truncate_num[%u], truncate_num[%u])",
        final_truncate_num, as_truncate_num, truncate_num);
    
    // 激励图集流量，返回广告不包含视频，则调整截断值
    if (g_switches_on(enable_encourage_pics) && TD(q_ctx)._is_support_encourage_pics
            && td.aspreq_data.encourage_pics_return_pics && td.aspreq_data.template_ad_num > 0) {
        final_truncate_num = td.aspreq_data.template_ad_num;
        CDEBUG_LOG("multiadvlist_pv_truncate in style_process set final_truncate_num[%u]=templateAdNum[%u]", 
            final_truncate_num,td.aspreq_data.template_ad_num);
    }

    uint32_t rank = 0;
    uint32_t ocpc_adv_remain = 0;
    uint32_t ocpc_lab_adv_remain = 0;
    uint32_t program_idea_adv_remain = 0;

    // pv_truncate
    if (g_switches_on(bes_multiadvlist_pv_truncate_advlist_exp)) {
        
        CDEBUG_LOG("besas: style process multiadvlist_pv_truncate exp");

        for (int src_idx = 0; src_idx < src_res.src_res_num; ++src_idx) {
            src_adv_t& src_info = src_res.src_info[src_idx];
            adv_list_t& show_advlist = src_info.src_advlist;
            for (adv_list_t::iterator iter = show_advlist.begin(); iter != show_advlist.end();) {
                advt_data_t* adv = *iter;
                if (++rank > final_truncate_num) {
                    CDEBUG_LOG("besas: style process filter adv[%lu] for rank[%u] > truncate_num[%u]",
                        adv->idea_id, rank, final_truncate_num);
                    RECORD_ADV_MONITOR(q_ctx, *iter, AS_TRUNCATE_NUM, -1);
                    DEBUG_RECORD_DELETED_ADV(*iter, "multiadvlist_pv_truncate");
                    iter = show_advlist.delete_adv(iter, AS_TRUNCATE_NUM);
                } else {
                    CDEBUG_LOG("besas: style process remain adv[%lu] for rank[%u] <= truncate_num[%u]",
                        adv->idea_id, rank, final_truncate_num);
                    ++iter;
                    if ((iter != show_advlist.end()) && (*iter) != NULL) {
                        adv->next_bid = (*iter)->bid;
                        adv->next_qleft = (*iter)->orig_ctrq;
                        adv->next_pricesort_score = (*iter)->pricesort_score;
                    }
                    CDEBUG_LOG("besas: style process add_next_bid adv[%lu] bid[%u] next_bid[%u] next_qleft[%u]"
                            " next_price_sort_score[%lu]",
                            adv->idea_id, adv->bid(), adv->next_bid, adv->next_qleft,
                            adv->next_pricesort_score);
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
                }
            }
        }
    } else {
        // sort src_show_advlist
        src_show_advlist.print_advlist("src_show_advlist after cpm compare");
        for (adv_list_t::iterator iter = src_show_advlist.begin(); iter != src_show_advlist.end();) {
            advt_data_t* adv = *iter;
            if (++rank > final_truncate_num) {
                CDEBUG_LOG("filter adv[%lu] for rank[%u] > truncate_num[%u]",
                    adv->idea_id, rank, final_truncate_num);
                RECORD_ADV_MONITOR(q_ctx, *iter, AS_TRUNCATE_NUM, -1);
                DEBUG_RECORD_DELETED_ADV(*iter, "multiadvlist_pv_truncate");

                if (g_switches_on(enable_asn_expand) && (*iter)->is_filtered_forward) {
                    // 这里广告quota已经在default_show_control中保证了，不再做二次确认
                    CDEBUG_LOG("recall adv[%u] for expand asn, filter_id[%u]", (*iter)->user_id, (*iter)->filter_id);
                    iter++;
                } else {
                    iter = src_show_advlist.delete_adv(iter, AS_TRUNCATE_NUM);
                }
            } else {
                CDEBUG_LOG("remain adv[%lu] for rank[%u] <= truncate_num[%u]",
                    adv->idea_id, rank, final_truncate_num);
                ++iter;
                if ((iter != src_show_advlist.end()) && (*iter) != NULL) {
                    adv->next_bid = (*iter)->bid;
                    adv->next_qleft = (*iter)->orig_ctrq;
                    adv->next_pricesort_score = (*iter)->pricesort_score;
                }
                CDEBUG_LOG("add_next_bid adv[%lu] bid[%u] next_bid[%u] next_qleft[%u]"
                        " next_price_sort_score[%lu]",
                        adv->idea_id, adv->bid(), adv->next_bid, adv->next_qleft,
                        adv->next_pricesort_score);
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
            }
        }
        src_show_advlist.print_advlist("src_show_advlist after pv truncate");
    }
    TD(q_ctx).ocpc_adv_remain_statistics[AS_TRUNCATE_REMAIN_NUM][OCPC_REMAIN] = ocpc_adv_remain;
    TD(q_ctx).ocpc_adv_remain_statistics[AS_TRUNCATE_REMAIN_NUM][OCPC_LAB_REMAIN] = ocpc_lab_adv_remain;
    if (g_switches_on(program_adv_filter_remain_monitor)) {
        TD(q_ctx).ocpc_adv_remain_statistics[AS_TRUNCATE_REMAIN_NUM][PROGRAM_IDEA_REMAIN] = program_idea_adv_remain;
    }
    END_FUNC_TIME_TRACKER(q_ctx, "post_multiadvlist_pv_truncate");
    return 0;
}

//stage_name : pv_prepare
//strategy_name : truncate
//打包展现广告
int pack_src_adv(
        im::remix::QueryContext* q_ctx,
        const StylePluginParams* params) {
    CHECK_WARNING_RETURN(NULL != q_ctx);
    CDEBUG_LOG("do pack_src_adv in style process");
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    src_res_t& src_res = TD(q_ctx).src_adv_res;
    adv_list_t& show_list = TD(q_ctx).original_advlist;
    src_res.src_res_num = 0;
    for (int src_idx = 0; src_idx < aspreq_data.src_num; ++src_idx) {
        // 虽然解析的时候确保src_num不会大于MAX_SRC_NUM，这里是防止中间被修改
        if (src_idx >= MAX_SRC_NUM) {
            CFATAL_LOG("src_idx[%d] is more than MAX_SRC_NUM[%d]",
                    src_idx, MAX_SRC_NUM);
            break;
        }
        src_adv_t& src_info = src_res.src_info[src_idx];
        src_info.src_id = aspreq_data.src_id[src_idx];
        src_info.cmatch = aspreq_data.cmatch[src_idx];
        {
            adv_list_t& src_show_list = TD(q_ctx).src_show_advlist;
            if (g_switches_on(bes_pack_src_adv_add_adv_cmatch_exp)) {
                for (adv_list_t::iterator iter = src_show_list.begin(); iter != src_show_list.end();) {
                    (*iter)->cmatch = src_info.cmatch;
                    CDEBUG_LOG("besas: pack_src_adv add adv cmatch[%d]", src_info.cmatch);
                    ++iter;
                }
            }
            pack_advlist_to_src(q_ctx, src_info, src_show_list);
        }
        ++src_res.src_res_num;
        CDEBUG_LOG("src_id[%d]'s adv_list", src_info.src_id);
        src_info.src_advlist.print_advlist();
    }
    return 0;
}


bool has_boost_adv(im::remix::QueryContext* q_ctx, advt_data_t *adv) {
    if (NULL == q_ctx || adv == NULL) {
        return false;
    }
    CDEBUG_LOG("do pack_src_adv in style process");
    ThreadData& td = TD(q_ctx);
    
    if (td.subject_boost_advlist.find((adv->subject).c_str()) == td.subject_boost_advlist.end()) {
        CDEBUG_LOG("subject_id: [%s] idea_id: [%lu] don't have boost adv", (adv->subject).c_str(), adv->idea_id);
        return false;
    }
   
    td.as_end_have_boost_adv_subject_num++; 
    CDEBUG_LOG("subject_id: [%s] idea_id: [%lu] have boost adv", (adv->subject).c_str(), adv->idea_id);
    return true;
}

char COLD_BOOST_REPLACE_OLD_BY_NEW_PROB_DICT[] = "coldboost_replace_old_by_new_prob_dict";
bool need_replaced_by_boost_adv_randomly(const StylePluginParams* params, advt_data_t *adv) {
    if (params == NULL || adv == NULL) {
        return false;
    }
    
    double rand_pro = ((double)std::rand() / RAND_MAX);
    
    if (FLAGS_bda_test) {
        rand_pro = 0.5;
    }

    if (g_switches_on(enable_replace_old_adv_prob_dict)) {
        const feed::feedas::new_dict::z::ColdBoostReplaceOldByNewProbDict::V* prob_result = NULL;
        double prob_for_replace = 0;
        if ((prob_result = ColdBoostReplaceOldByNewProbDict::seek(adv->unit_id)) != NULL) {
            prob_for_replace = prob_result->prob_for_replace();
            CDEBUG_LOG("adv[%lu] unitid[%lu] get prob_for_replace[%f]", 
                    adv->idea_id, adv->unit_id, prob_for_replace);
            if (rand_pro < prob_for_replace) {
                CDEBUG_LOG("adv[%lu] unitid[%lu] rand_pro[%f] less than prob_for_replace[%f]", 
                        adv->idea_id, adv->unit_id, rand_pro, prob_for_replace);
                return true;
            } else {
                CDEBUG_LOG("adv[%lu] unitid[%lu] rand_pro[%f] not less than prob_for_replace[%f]", 
                        adv->idea_id, adv->unit_id, rand_pro, prob_for_replace);
                return false;
            }
        } else {
            CDEBUG_LOG("adv[%lu] unitid[%lu] not in ColdBoostReplaceOldByNewProbDict", 
                    adv->idea_id, adv->unit_id);
            return false;
        }
    } else {
        CDEBUG_LOG("rand_pro: [%lf] replaced_by_boost_prob_thr: [%lf]", rand_pro, params->replaced_by_boost_prob_thr());
        if (rand_pro > params->replaced_by_boost_prob_thr()) {
            return false;
        }
    }
    
    return true;
}

char COLDBOOST_REPLACE_OLD_BY_NEW_WHITELIST[] = "coldboost_replace_old_by_new_whitelist";
bool need_replaced_by_boost_adv(im::remix::QueryContext* q_ctx, const StylePluginParams* params, advt_data_t *adv) {
    if (NULL == q_ctx || params == NULL || adv == NULL) {
        return false;
    }
    CDEBUG_LOG("do pack_src_adv in style process");
    ThreadData& td = TD(q_ctx);
   
    if (adv->boost_info.is_boost_adv) {
        CDEBUG_LOG("boost adv needn't replace subject_id: [%s] idea_id: [%lu] ", (adv->subject).c_str(), adv->idea_id);
        return false;
    }

    if (adv->subject.empty()) {
        return false;
    }

    if (!has_boost_adv(q_ctx, adv)) {
        return false;
    }

    //only when unitid hit whitelist then replace old by new advs
    if (g_switches_on(enable_whitelist_for_replace_old_adv) 
            && ColdBoostReplaceOldByNewWhitelist::seek(adv->unit_id) == NULL) {
        CDEBUG_LOG("adv[%lu] unitid[%lu] not hit coldboost whitelist for replace old advs", 
                adv->idea_id, adv->unit_id);
        return false;
    }
    CDEBUG_LOG("adv[%lu] unitid[%lu] hit coldboost whitelist for replace old advs", adv->idea_id, adv->unit_id);

    if (g_switches_on(first_refresh_pos_4_not_replace)) {
        uint32_t refresh_state = 0;
        if (TD(q_ctx).aspreq_data.refresh_state != NULL && TD(q_ctx).aspreq_data.refresh_state[0] != '-') {
            convert_to_uint32(TD(q_ctx).aspreq_data.refresh_state, &(refresh_state)); 
            CDEBUG_LOG("cuid_refresh refresh_count[%u]", refresh_state);
        }
        if (refresh_state != 7 && adv->rank == 1) {
            CDEBUG_LOG("subject_id: [%s] idea_id: [%lu] don't replace refresh_state[%s], adv rank[%u]", 
                    (adv->subject).c_str(), adv->idea_id, TD(q_ctx).aspreq_data.refresh_state, adv->rank);
            return false;
        } 
    }

    CDEBUG_LOG("subject_id: [%s] idea_id: [%lu] have have boost adv", (adv->subject).c_str(), adv->idea_id);
    
    adv->can_replace_old = 1;
    switch (params->replace_old_adv_strategy()) {
        case REPLACE_OLD_ADV_RANDOMLY:
            return need_replaced_by_boost_adv_randomly(params, adv);
        default:
            return false;
    }

    return false;
}

advt_data_t* select_boost_adv_randomly(vector<advt_data_t*>& subject_boost_advlist, advt_data_t *adv) {
    
    if (subject_boost_advlist.size() == 0 || adv == NULL) {
        return NULL;
    }
    
    uint32_t rand_selected_idx = std::rand() % subject_boost_advlist.size();
    if (FLAGS_bda_test) {
        rand_selected_idx = 0;
    }

    advt_data_t* selected_boost_adv = subject_boost_advlist[rand_selected_idx];
    if (selected_boost_adv == NULL) {
        return NULL;
    }
    
    CDEBUG_LOG("old subject_id: [%s] idea_id: [%lu] new subject_id: [%s] idea_id: [%lu]", 
            (adv->subject).c_str(), adv->idea_id,  ((selected_boost_adv)->subject).c_str(), (selected_boost_adv)->idea_id);
    
    return selected_boost_adv; 
}

advt_data_t* select_boost_adv(im::remix::QueryContext* q_ctx, const StylePluginParams* params, advt_data_t *adv) {
    if (q_ctx == NULL || adv == NULL || params == NULL) {
        return NULL;
    }
    ThreadData& td = TD(q_ctx);
    vector<advt_data_t*>& subject_boost_advlist = td.subject_boost_advlist[(adv->subject).c_str()];
    
    switch (params->select_boost_adv_strategy()) {
        case SELECT_BOOST_ADV_RANDOMLY:
            return select_boost_adv_randomly(subject_boost_advlist, adv);
        default:
            return NULL;
    }

    return NULL;
} 

void change_boost_adv_field(im::remix::QueryContext* q_ctx, advt_data_t *old_adv, advt_data_t *new_adv) {
    if (q_ctx == NULL || old_adv == NULL || new_adv == NULL) {
        return ;
    }

    ThreadData& td = TD(q_ctx);
    new_adv->src_id = old_adv->src_id;
    new_adv->cmatch = old_adv->cmatch;
    new_adv->rank = old_adv->rank;
    new_adv->ad_cpm = old_adv->ad_cpm;
    new_adv->position = old_adv->position;
    new_adv->position_step = old_adv->position_step;
    new_adv->position_change_reason = old_adv->position_change_reason;
    new_adv->positionq = old_adv->positionq;
    new_adv->old_idea_id = old_adv->idea_id;
    new_adv->ubmq = old_adv->ubmq;

    //reshow adv need recovery origin bid
    if (g_switches_on(fix_reshow_new_adv_bid) && new_adv->is_fixed_reshow_bid) {
        float reshow_bid_ratio = PD()->global_params_conf->reshow_bid_ratio() < 1e-6 ? 1.0 : 
                PD()->global_params_conf->reshow_bid_ratio();
        new_adv->bid = (uint32_t)(new_adv->reshow_ori_bid / reshow_bid_ratio);
        CDEBUG_LOG("adv[%lu] is reshow adv and need recovery origin bid[%u], adjust_bid[%u]", 
                new_adv->unit_id, new_adv->bid(), new_adv->reshow_ori_bid);
    }
    
    new_adv->price = static_cast<uint32_t>(new_adv->bid);
    if (g_switches_on(fix_bank_accont)) {
        new_adv->price_before_bank_accont = new_adv->price;
    }

    //add new bat assignment code for replace_old_by_new
    if (g_switches_on(enable_delta_price_bank_account)) {
        new_adv->price_before_bank_accont = new_adv->price;
    }
    
    if (new_adv->ocpm_level == FROM_OCPC_SECOND_LEVEL) {
        if (new_adv->ubmq != 0) {
            new_adv->price = new_adv->price * new_adv->ubmq / 1000;
        } else {
            new_adv->price = new_adv->price * new_adv->ctrq / 1000;
        }
    }
    new_adv->can_replace_old = 1;
    new_adv->replace_old_adv = 1;
    
    CDEBUG_LOG("old subject_id: [%s] idea_id: [%lu] new subject_id: [%s] idea_id: [%lu]", 
            (old_adv->subject).c_str(), old_adv->idea_id,  (new_adv->subject).c_str(), new_adv->idea_id);
}

bool is_natural_win_replace_old_adv(advt_data_t *adv) {
    if (adv == NULL) {
        return false;
    }

    if (adv->boost_info.is_boost_adv && adv->boost_info.boost_type == BOOST_COLD_BOOT) {
        CDEBUG_LOG("adv subject_id: [%s] idea_id: [%lu] is natural_win_replace_old_adv", 
                (adv->subject).c_str(), adv->idea_id);
        return true;
    }
    CDEBUG_LOG("adv subject_id: [%s] idea_id: [%lu] is not natural_win_replace_old_adv", 
            (adv->subject).c_str(), adv->idea_id);
    return false;

}

// if boost adv win, then don't use this adv for repalce old
void remove_adv_from_subject_boost_advlist(im::remix::QueryContext* q_ctx, advt_data_t *boost_adv) {
    if (TD(q_ctx).subject_boost_advlist.find((boost_adv->subject).c_str()) != TD(q_ctx).subject_boost_advlist.end()) {
        vector<advt_data_t*> &boost_adv_list = TD(q_ctx).subject_boost_advlist[(boost_adv->subject).c_str()]; 
        for (std::vector<advt_data_t*>::iterator iter = boost_adv_list.begin(); iter != boost_adv_list.end();) {
            if (*iter == boost_adv) {
                iter = boost_adv_list.erase(iter);
                CDEBUG_LOG("boost_adv subject_id: [%s] idea_id: [%lu] remove success", 
                        (boost_adv->subject).c_str(), boost_adv->idea_id);
                break;
            } else {
                iter++;
            }
        } 
    }
}

int replace_old_adv(
        im::remix::QueryContext* q_ctx,
        const StylePluginParams* params) {
    CHECK_WARNING_RETURN(NULL != q_ctx);
    CHECK_WARNING_RETURN(NULL != params);
    CDEBUG_LOG("do pack_src_adv in style process");
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    src_res_t& src_res = TD(q_ctx).src_adv_res;
    
    for (int src_idx = 0; src_idx < aspreq_data.src_num; ++src_idx) {
        // 虽然解析的时候确保src_num不会大于MAX_SRC_NUM，这里是防止中间被修改
        if (src_idx >= MAX_SRC_NUM) {
            CFATAL_LOG("src_idx[%d] is more than MAX_SRC_NUM[%d]",
                    src_idx, MAX_SRC_NUM);
            break;
        }
        src_adv_t& src_info = src_res.src_info[src_idx];
        if (src_info.src_id != td.cached_src_id) {
            continue;
        }
        CDEBUG_LOG("replace adv src_id[%d]", src_info.src_id);
        adv_list_t& show_list = src_info.src_advlist;
        show_list.print_advlist("before replaced adv list");
       
        if (g_switches_on(replace_old_adv_dedup)) { 
            for (iterator iter = show_list.begin(); iter != show_list.end(); iter++) {
                advt_data_t* adv = *iter;
                if (is_natural_win_replace_old_adv(adv)) {
                    remove_adv_from_subject_boost_advlist(q_ctx, adv);
                    CDEBUG_LOG("remove replace adv ideaid[%lu]", adv->idea_id);
                }
            }
        }

        for (iterator iter = show_list.begin(); iter != show_list.end();) {
            advt_data_t* old_adv = *iter;
            if (need_replaced_by_boost_adv(q_ctx, params, old_adv)) {
                advt_data_t *boost_adv = select_boost_adv(q_ctx, params, old_adv);
                if (boost_adv != NULL) {
                    td.final_replace_old_num++;
                    remove_adv_from_subject_boost_advlist(q_ctx, boost_adv);
                    change_boost_adv_field(q_ctx, old_adv, boost_adv);
                    if (g_switches_on(enable_advlist_compact)) {
                        *iter = boost_adv;
                    } else {
                        show_list.insert_adv_pos(iter, boost_adv);
                        iter = show_list.remove_adv(iter);
                        continue;
                    }
                }
            }
            iter++;
        }
        show_list.print_advlist("after replaced adv list");
    }

    return 0;
}

//stage_name : pv_prepare
//strategy_name : truncate
int cali_adcpm_by_rank(
        im::remix::QueryContext* q_ctx,
        const StylePluginParams* params) {
    CHECK_WARNING_RETURN(NULL != q_ctx); 
    CDEBUG_LOG("do cali_adcpm_by_rank in style process");
    if (g_switches_on(enable_cali_adcpm_by_rank)) {
        CaliAdcpmByRank(q_ctx);
    }
    return 0;
}

//stage_name : pv_prepare
//strategy_name : truncate
int novel_bid_layer(
        im::remix::QueryContext* q_ctx,
        const StylePluginParams* params) {
    CHECK_WARNING_RETURN(NULL != q_ctx); 
    CDEBUG_LOG("do novel_bid_layer in style process");
    if (g_switches_on(enable_novel_bid_layer)) {
        AdcpmToLayerTag(q_ctx);
    }
    return 0;
}

//stage_name : pv_prepare
//strategy_name : truncate
int bes_protect_adcpm_func(
        im::remix::QueryContext* q_ctx,
        const StylePluginParams* params) {
    CHECK_WARNING_RETURN(NULL != q_ctx); 
    CDEBUG_LOG("do bes_protect_adcpm in style process");
    ThreadData& td = TD(q_ctx);

    if (g_switches_on(adcpm_unify_framework)) {
        bool is_sum_flag = false;
        if (td._is_support_encourage_pics && !td.aspreq_data.is_contain_video) {
            is_sum_flag = true;
        }

        uint32_t src_id = td.aspreq_data.src_id[0];
        const std::string& multi_adcpm_srcid_list = PD()->global_params_conf->multi_adcpm_srcid_list();

        if (td._is_multi_adcpm_tu && 
                is_src_in_config(multi_adcpm_srcid_list, src_id)) {
            is_sum_flag = true;
            CDEBUG_LOG("multi ads is_sum_adcpm[%u]", is_sum_flag);
        }

        if (is_sum_flag) {
            // 针对特殊类型通过标记, 广告队列计算adcpm_sum对外报价逻辑
            ProtectAdcpmNew(q_ctx);
            CDEBUG_LOG("ProtectAdcpmNew: switch on");
        } else {
            CDEBUG_LOG("bes_proctect_ad_cpm_online: switch on");
            // 单个广告依次与报价门槛比较对外报价, 大部分媒体走该默认逻辑, 特殊走上述求和逻辑
            bes_protect_adcpm(q_ctx);
        }
    } else {
        //BesAdcpm控制逻辑
        if (!g_switches_on(bes_proctect_ad_cpm)) {
            if (g_switches_on(bes_proctect_ad_cpm_online) &&
                (is_src_in_config(PD()->global_params_conf->bes_protect_adcpm_srcids(), TD(q_ctx).aspreq_data.src_id[0]))) {
                CDEBUG_LOG("bes_proctect_ad_cpm_online: switch on");
                bes_protect_adcpm(q_ctx);
            } else {
                if (g_switches_on(proctect_ad_cpm_by_mincpm_fix)) {
                    ProtectAdcpmNew(q_ctx);
                }
            }
        } else {
            CDEBUG_LOG("bes_proctect_ad_cpm: switch on");
            bes_protect_adcpm(q_ctx);
        }
    }
    return 0;
}

//stage_name : pv_prepare
//strategy_name : truncate
int apk_name_dedup_func(
        im::remix::QueryContext* q_ctx,
        const StylePluginParams* params) {
    CHECK_WARNING_RETURN(NULL != q_ctx); 
    CDEBUG_LOG("besas: do apk_name_dedup_func in style process");
    ThreadData& td = TD(q_ctx);
    const char* tu = td.aspreq_data.chargelog[0].tu;
    //广告队列
    src_res_t& src_res = td.src_adv_res;

    std::unordered_set<std::string> apk_name_set;

    if(g_switches_on(bes_apk_name_dedup_2_style_process_exp)
        && g_switches_on(bes_apkname_dedup_tu) && (BesApknameDedupTuDict::seek(tu) != NULL)){
        CDEBUG_LOG("besas: style process apk_name_dedup for tu[%s]", tu);

        for (int src_idx = 0; src_idx < src_res.src_res_num; ++src_idx) {
            src_adv_t& src_info = src_res.src_info[src_idx];
            adv_list_t& show_advlist = src_info.src_advlist;
            for (adv_list_t::iterator iter = show_advlist.begin(); iter != show_advlist.end();) {
                advt_data_t* adv = *iter;
                if (!adv) {
                    ++iter;
                    continue;
                }
                if (adv->apk_name.empty()){
                    ++iter;
                    continue;
                }
                CDEBUG_LOG("besas: style process apk_name_dedup for apk_name[%s]", adv->apk_name.c_str());
                if (apk_name_set.find(adv->apk_name.c_str()) != apk_name_set.end()){
                    CDEBUG_LOG("besas: style process apk_name_dedup filter adv, apk_name[%s]",
                        adv->apk_name.c_str());
                    DEBUG_RECORD_DELETED_ADV(*iter, "apk_name_dedup filter");
                    RECORD_ADV_MONITOR(q_ctx, *iter, APK_NAME_DEDUP_FLT_NUM, -1);
                    iter = show_advlist.delete_adv(iter, APK_NAME_DEDUP_FLT_NUM);
                    continue;
                } else{
                    CDEBUG_LOG("besas: style process insert_apk_name_set, apk_name[%s]", adv->apk_name.c_str());
                    apk_name_set.insert(adv->apk_name.c_str());
                }
                ++iter;
            }
        }
    }
    return 0;
}


//stage_name : pv_prepare
//strategy_name : truncate
//小说按章节价格过滤
extern char Chapter_Price_Cpm_Ratio_Dict[];
int ChapterPriceFilter(
        im::remix::QueryContext* q_ctx,
        const StylePluginParams* params) {
    CHECK_WARNING_RETURN(NULL != q_ctx);
    CDEBUG_LOG("do ChapterPriceFilter in style process");
    if (!g_switches_on(novel_chapter_price_filter)) {
        return 0;
    }
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    src_res_t& src_res = td.src_adv_res;

    uint64_t chapter_price = 0;

    if (g_switches_on(novel_chapter_price_ratio)) {
        float chapter_price_ratio = PD()->global_params_conf->chapter_price_ratio();
        chapter_price = aspreq_data.chapter_price * Q_FACTOR;
        chapter_price = (uint64_t)(chapter_price * chapter_price_ratio);
        CDEBUG_LOG("chapter_price_ratio[%f],chapter_price[%lu]", chapter_price_ratio,chapter_price);
    } else {
        chapter_price = aspreq_data.chapter_price * 1000;
    }
    if (g_switches_on(chapter_price_dynamic_ratio)) {
        const feed::feedas::new_dict::z::ChapterPriceCpmRatioDict::V* chapter_price_ratio_dict_ptr = NULL;
        uint32_t cmatch = aspreq_data.cmatch[0];
        uint32_t os_id = TD(q_ctx).aspreq_data.os_id;
        uint64_t orig_chapter_price = aspreq_data.chapter_price;
        if ((chapter_price_ratio_dict_ptr = ChapterPriceCpmRatioDict::seek(cmatch, os_id, orig_chapter_price)) != NULL){
            chapter_price = (uint64_t)(orig_chapter_price * Q_FACTOR * chapter_price_ratio_dict_ptr->ratio());
            CDEBUG_LOG("hit chapter_price_ratio_dict, cmatch[%u] os_id[%u] chapter_price[%lu] ratio[%f],"
                   " get new_chapter_price[%lu]",
                cmatch, os_id, orig_chapter_price, chapter_price_ratio_dict_ptr->ratio(), chapter_price);
        }
    }
    std::string chapter_price_srcids = PD()->global_params_conf->chapter_price_srcids();

    for (int src_idx = 0; src_idx < src_res.src_res_num; ++src_idx) {
        src_adv_t& src_info = src_res.src_info[src_idx];
        adv_list_t& show_advlist = src_info.src_advlist;
        adv_list_t::iterator it = show_advlist.begin();
        int src_id = aspreq_data.src_id[src_idx];

        if (is_src_in_config(chapter_price_srcids, src_id)) {
            for (; it != show_advlist.end();) {
                if (chapter_price > (*it)->ad_cpm) {
                    CDEBUG_LOG("novel_cpm_filter chapter_price[%lu],ad_cpm[%lu]",
                            chapter_price,(*it)->ad_cpm);
                    DEBUG_RECORD_DELETED_ADV(*it, "chapter_price_filter");
                    RECORD_ADV_MONITOR(q_ctx, *it, CHAPTER_CPM_FLT_NUM, -1);
                    it = show_advlist.delete_adv(it, CHAPTER_CPM_FLT_NUM);
                } else {
                    CDEBUG_LOG("novel_cpm_no_filter chapter_price[%lu],ad_cpm[%lu]",
                            chapter_price,(*it)->ad_cpm);
                    it++;
                }
            }
        }
    }
    return 0;
}

//stage_name : pv_prepare
//strategy_name : init_data
int fill_general_wildcard_map(
        im::remix::QueryContext* q_ctx,
        const StylePluginParams* params) {
    CHECK_WARNING_RETURN(NULL != q_ctx);
    CDEBUG_LOG("do fill_general_wildcard_map in style process");
    adv_list_t& show_list = TD(q_ctx).original_advlist;
    fill_adv_url_map_new(q_ctx, show_list);
    CDEBUG_LOG("fill_adv_url_map run over");
    prepare_cibao_generalize(q_ctx);
    prepare_aod_cibao(q_ctx);
    return 0;
}

//stage_name : pv_prepare
//strategy_name : init_data
int req_material_xbox(
        im::remix::QueryContext* q_ctx,
        const StylePluginParams* params) {
    CHECK_WARNING_RETURN(NULL != q_ctx);
    CDEBUG_LOG("do req_material_xbox in style process");
    CDEBUG_LOG("start material_tongtou_opt");
    get_best_key(q_ctx);
    req_xbox_for_material(q_ctx);
    return 0;
}

//stage_name : pv_prepare
//strategy_name : init_data
//组件样式处理
int newstyle_material_select(
        im::remix::QueryContext* q_ctx,
        const StylePluginParams* params) {
    CHECK_WARNING_RETURN(NULL != q_ctx);
    CDEBUG_LOG("do newstyle_material_select in style process");
    ThreadData& td = TD(q_ctx);
    src_res_t& src_res = td.src_adv_res;
    for (size_t src_idx = 0; src_idx < src_res.src_res_num; ++src_idx) {
        src_adv_t& src_info = src_res.src_info[src_idx];
        adv_list_t& show_advlist = src_info.src_advlist;
        adv_list_t::iterator it = show_advlist.begin();

        CDEBUG_LOG("show_advlist size is %u", show_advlist.size());

        for (; it != show_advlist.end(); ++it) {
            // 1. newstyle样式处理
            CHECK_FUNC(newstyle_material_process(q_ctx, *(*it)), -1, "failed to newstyle_material_process");

            if (!g_switches_on(update_newstyle_mt_filter)) {
                advt_data_t* adv = *it;
                if (NULL == adv) {
                    CWARNING_LOG("adv is NULL");
                    continue;
                }

                if (!g_switches_on(move_downgrade_to_filter)) {
                    //判断是否存在有效的组件样式物料
                    bool has_valid_comp_material = false;
                    std::vector<adrest_newstyle_info_t>::iterator newstyle_item =
                        adv->adrest_newstyle_list.begin();
                    for (; newstyle_item != adv->adrest_newstyle_list.end(); ++newstyle_item) {
                        if (!newstyle_item->is_filtered) {
                            has_valid_comp_material = true;
                            CDEBUG_LOG("adv[%lu] has newstyle_res", adv->idea_id);
                            break;
                        }
                    }

                    //该广告在业务端绑定了组件样式，且已发生组件降级行为
                    if (!adv->comp_info.empty() && !has_valid_comp_material &&
                            adv->ad_type != PA_PRODUCT_AD_TYPE &&
                            adv->ad_type != PA_CAMPAIGN_AD_TYPE &&
                            (!g_switches_on(add_store_product) || (adv->ad_type != STORE_PRODUCT_AD_TYPE &&
                             adv->ad_type != PA_ECOMMENCE_STORE_CREATIVE_AD_TYPE &&
                             adv->ad_type != PA_ECOMMENCE_STORE_PRODUCT_AD_TYPE))) {

                        //该广告不允许降级，删除该广告
                        if (!(adv->open_flag & OPEN_FLAG_COMP_DEGRADE)) {
                            CDEBUG_LOG("remove adv[%lu] mt_id[%u] for open_flag no degrade",
                                    adv->idea_id, adv->mt_id);
                            RECORD_ADV_MONITOR(q_ctx, *it, OPEN_FLAG_NO_DEGRADE_FLT_NUM, -1);
                            DEBUG_RECORD_DELETED_ADV(*it, "open_flag no degrade filter");
                            it = show_advlist.delete_adv(it, OPEN_FLAG_NO_DEGRADE_FLT_NUM);
                            --it;
                        }
                    }
                }
            }
        }
    }
    return 0;
}

//stage_name : pv_prepare
//strategy_name : init_data
//橱窗广告转置，访问xbox,返回的广告必须是相同尺寸比例
int req_pc_window_xbox(
        im::remix::QueryContext* q_ctx,
        const StylePluginParams* params) {
    CHECK_WARNING_RETURN(NULL != q_ctx);
    CDEBUG_LOG("do req_pc_window_xbox in style process");
    get_max_cpm_weight_height(q_ctx);
    std::string pc_window_trans_xbox_table_name = "";
    if (params->has_pc_window_trans_xbox_table_name()) {
        pc_window_trans_xbox_table_name = params->pc_window_trans_xbox_table_name();
    } else {
        CWARNING_LOG("no pc_window_trans_xbox_table_name");
        return 0;
    }
    XboxParallelRequestManager xbox_parallel_request_manager;
    PcWindowTransParallelRequest pc_window_trans_request;
    pc_window_trans_request.set_data(q_ctx);
    if (xbox_parallel_request_manager.register_request(
                pc_window_trans_xbox_table_name.c_str(), &pc_window_trans_request) < 0) {
        CWARNING_LOG("register pc_window_trans_request[%s] fail", pc_window_trans_xbox_table_name.c_str());
    }
    CDEBUG_LOG("pc_window_trans table_name:%s", pc_window_trans_xbox_table_name.c_str());
    xbox_parallel_request_manager.wait_all_done();
    return 0;
}

void GeneratePluginParam(
    const feed::feedas::style_optimization_request::Plugin & plugin_canditate,   
    feed::tianlu::SlotOptimizeResult * slot){
    // 随机填充优选参数
    for(int plugin_param_index = 0; plugin_param_index < plugin_canditate.plugin_param_candidates_size(); plugin_param_index++){
        const feed::feedas::style_optimization_request::PluginParam & plugin_param_candidate = plugin_canditate.plugin_param_candidates(plugin_param_index);
        std::string name = plugin_param_candidate.name();
        int val_size = plugin_param_candidate.val_size();

        feed::tianlu::Pair * param = slot->add_plugin_param_optimize_result();
        param->set_key(name);
        if(g_switches_on(set_random_to_constant)){
            param->set_value(plugin_param_candidate.val(0)); 
        }else{
            int random_select_val_index = rand() % val_size;
            param->set_value(plugin_param_candidate.val(random_select_val_index));
        }
//        CDEBUG_LOG("fill style_optimization_res plugin_id[%s],param_name[%s],param_val[%s]", slot->plugin_id().c_str(), param->key().c_str(), param->value().c_str());   
    }
    return;
}

void GenerateLegalParam(
    const feed::feedas::style_optimization_request::Plugin & plugin_canditate,   
    feed::tianlu::SlotOptimizeResult * slot){
    // 填充合规参数
    for(int plugin_param_index = 0; plugin_param_index < plugin_canditate.legal_params_size(); plugin_param_index++){
        const feed::feedas::style_optimization_request::PluginParam & legal_param = plugin_canditate.legal_params(plugin_param_index);
        std::string name = legal_param.name();
        std::string val = legal_param.val(0);

        feed::tianlu::Pair * param = slot->add_legal_param_result();
        param->set_key(name);
        param->set_value(val);
//        CDEBUG_LOG("fill style_optimization_res plugin_id[%s], legal_param_name[%s],legal_param_val[%s]", slot->plugin_id().c_str(), param->key().c_str(), param->value().c_str());
    }
    return;
}

void GeneratePluginParamNew(
    const feed::feedas::style_optimization_request::Plugin & plugin_canditate,   
    feed::tianlu::SlotOptimizeResult * slot, std::string & str){
    // 随机填充优选参数
    for(int plugin_param_index = 0; plugin_param_index < plugin_canditate.plugin_param_candidates_size(); plugin_param_index++){
        const feed::feedas::style_optimization_request::PluginParam & plugin_param_candidate = plugin_canditate.plugin_param_candidates(plugin_param_index);
        std::string name = plugin_param_candidate.name();
        int val_size = plugin_param_candidate.val_size();
        if(val_size == 0){
            continue;
        }
        feed::tianlu::Pair * param = slot->add_plugin_param_optimize_result();
        param->set_key(name);
        if(g_switches_on(set_random_to_constant)){
            param->set_value(plugin_param_candidate.val(0)); 
            if(str.empty()){
                str = base::string_printf("%s:%s", name.c_str(), plugin_param_candidate.val(0).c_str());
            }else{
                base::string_appendf(&str, ",%s:%s", name.c_str(), plugin_param_candidate.val(0).c_str());
            }
        }else{
            int random_select_val_index = rand() % val_size;
            param->set_value(plugin_param_candidate.val(random_select_val_index));
            if(str.empty()){
                str = base::string_printf("%s:%s", name.c_str(), plugin_param_candidate.val(random_select_val_index).c_str());
            }else{
                base::string_appendf(&str, ",%s:%s", name.c_str(), plugin_param_candidate.val(random_select_val_index).c_str());
            }
        }
    }
    return;
}

void GenerateLegalParamNew(
    const feed::feedas::style_optimization_request::Plugin & plugin_canditate,   
    feed::tianlu::SlotOptimizeResult * slot, std::string & str){
    // 填充合规参数
    for(int plugin_param_index = 0; plugin_param_index < plugin_canditate.legal_params_size(); plugin_param_index++){
        const feed::feedas::style_optimization_request::PluginParam & legal_param = plugin_canditate.legal_params(plugin_param_index);
        std::string name = legal_param.name();
        if(legal_param.val_size() == 0){
            continue;
        }
        std::string val = legal_param.val(0);

        feed::tianlu::Pair * param = slot->add_legal_param_result();
        param->set_key(name);
        param->set_value(val);
        if(str.empty()){
            str = base::string_printf("%s:%s", name.c_str(), val.c_str());
        }else{
            base::string_appendf(&str, ",%s:%s", name.c_str(), val.c_str());
        }
    }
    return;
}

void GenerateStyleDetailNew(
    im::remix::QueryContext* q_ctx, advt_data_t* adv,
    feed::tianlu::TemplateOptimizeResult & style_optimization_res,
    const std::string & template_res){
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    std::vector<std::string> template_res_vec;
    if (multichar_split(template_res, STYLE_OPTIMIZATION_SEP1, &template_res_vec) != 0) {
        return;
    }
    if (template_res_vec.size() != 2){
        return;
    }
    for (int template_index = 0; template_index < aspreq_data.style_candidates.template_candidates_size(); ++template_index){
        const feed::feedas::style_optimization_request::TemplateCandidates & template_candidate = aspreq_data.style_candidates.template_candidates(template_index);
        if(template_candidate.template_id() != template_res_vec[0]){
            continue;
        }
        style_optimization_res.set_template_id(template_res_vec[0]);
        if(adv->template_id_list.empty()){
            adv->template_id_list = base::string_printf("%s", template_res_vec[0].c_str());
        }else{
            base::string_appendf(&adv->template_id_list, ",%s", template_res_vec[0].c_str());
        }
        CDEBUG_LOG("template_id_list add [%s]", template_res_vec[0].c_str());
        // 填充合规组件
        for(int legal_plugin_index = 0; legal_plugin_index < template_candidate.legal_plugins_size(); legal_plugin_index++){
            const feed::feedas::style_optimization_request::Plugin & legal_plugin = template_candidate.legal_plugins(legal_plugin_index);
            feed::tianlu::SlotOptimizeResult * slot = style_optimization_res.add_legal_optimize_result();
            slot->set_plugin_id(legal_plugin.plugin_id());
            if(adv->legal_plugin_list.empty()){
                adv->legal_plugin_list = base::string_printf("%s", legal_plugin.plugin_id().c_str());
            }else{
                base::string_appendf(&adv->legal_plugin_list, ",%s", legal_plugin.plugin_id().c_str());
            }
            GenerateLegalParamNew(legal_plugin, slot, adv->legal_param_list);
        }
        std::vector<std::string> slot_res_vec;
        if (multichar_split(template_res_vec[1], STYLE_OPTIMIZATION_SEP2, &slot_res_vec) != 0) {
            continue;
        }
        int slot_res_index = 0;
            // 填充子模板组
        for(int child_template_group_index = 0; child_template_group_index < template_candidate.child_template_groups_size(); child_template_group_index++){
            const feed::feedas::style_optimization_request::ChildTemplateGroup & child_template_group = template_candidate.child_template_groups(child_template_group_index);
            const std::string & child_template_group_id = child_template_group.child_template_group_id();
            feed::tianlu::ChildTemplateGroupOptimizeResult * child_template_res = style_optimization_res.add_child_template_group_optimize_result();
            child_template_res->set_child_template_group_id(child_template_group_id);
            // 填充子模板
            for(int child_template_index = 0; child_template_index < child_template_group.child_template_candidates_size(); child_template_index++){
                const feed::feedas::style_optimization_request::ChildTemplateCandidates & child_template_candidate = child_template_group.child_template_candidates(child_template_index);
                const std::string & child_template_id = child_template_candidate.child_template_id();
                if (slot_res_index >= slot_res_vec.size()){
                    break;
                }
                std::vector<std::string> child_template_res_vec;
                if (multichar_split(slot_res_vec[slot_res_index], STYLE_OPTIMIZATION_SEP3, &child_template_res_vec) != 0) {
                    continue;
                }
                if (child_template_res_vec.size() < 1 || child_template_res_vec.size() > 2){
                    continue;
                }
                if(child_template_res_vec[0] != child_template_id){
                    continue;
                }
                child_template_res->set_child_template_id(child_template_id);
                if(adv->template_id_list.empty()){
                    adv->template_id_list = base::string_printf("%s:%s", child_template_group_id.c_str(), child_template_id.c_str());
                }else{
                    base::string_appendf(&adv->template_id_list, ",%s:%s", child_template_group_id.c_str(), child_template_id.c_str());
                }
                if (child_template_res_vec.size() != 2){
                    slot_res_index++;
                    break;
                }
                std::vector<std::string> child_slot_res_vec;
                if (multichar_split(child_template_res_vec[1], STYLE_OPTIMIZATION_SEP4, &child_slot_res_vec) != 0) {
                    continue;
                }
                int child_slot_res_index = 0;
                // 填充子模板槽位
                for(int slot_index = 0; slot_index < child_template_candidate.slot_candidates_size(); slot_index++){
                    const feed::feedas::style_optimization_request::SlotCandidates & slot_candidate = child_template_candidate.slot_candidates(slot_index);
                    if(slot_candidate.plugin_candidates_size() <= 0){
                        continue;
                    }
                    feed::tianlu::SlotOptimizeResult * slot = child_template_res->add_slot_optimize_result();
                    slot->set_slot_id(slot_candidate.slot_id());
                    if(adv->slot_id_list.empty()){
                        adv->slot_id_list = base::string_printf("%s", slot_candidate.slot_id().c_str());
                    }else{
                        base::string_appendf(&adv->slot_id_list, ",%s", slot_candidate.slot_id().c_str());
                    }
                    if(child_slot_res_index >= child_slot_res_vec.size()){
                        break;
                    }
                    // 填充子模板组件
                    for(int plugin_index = 0; plugin_index < slot_candidate.plugin_candidates_size(); plugin_index++){
                        const feed::feedas::style_optimization_request::Plugin & plugin_canditate = slot_candidate.plugin_candidates(plugin_index);
                        if(plugin_canditate.plugin_id() != child_slot_res_vec[child_slot_res_index]){
                            continue;
                        }
                        slot->set_plugin_id(plugin_canditate.plugin_id());
                        if(adv->plugin_id_list.empty()){
                            adv->plugin_id_list = base::string_printf("%s", plugin_canditate.plugin_id().c_str());
                        }else{
                            base::string_appendf(&adv->plugin_id_list, ",%s", plugin_canditate.plugin_id().c_str());
                        }                       
                        GeneratePluginParamNew(plugin_canditate, slot, adv->plugin_param_list);
                        GenerateLegalParamNew(plugin_canditate, slot, adv->legal_param_list);
                        child_slot_res_index++;
                        break;
                    }
                }
                slot_res_index++;
                break;
            }
        }
        
        // 填充槽位
        for(int slot_index = 0; slot_index < template_candidate.slot_candidates_size(); slot_index++){
            const feed::feedas::style_optimization_request::SlotCandidates & slot_candidate = template_candidate.slot_candidates(slot_index);
            if(slot_candidate.plugin_candidates_size() <= 0){
                continue;
            }
            feed::tianlu::SlotOptimizeResult * slot = style_optimization_res.add_slot_optimize_result();
            slot->set_slot_id(slot_candidate.slot_id());
            if(adv->slot_id_list.empty()){
                adv->slot_id_list = base::string_printf("%s", slot_candidate.slot_id().c_str());
            }else{
                base::string_appendf(&adv->slot_id_list, ",%s", slot_candidate.slot_id().c_str());
            }
            if(slot_res_index >= slot_res_vec.size()){
                break;
            }
            // 填充组件
            for(int plugin_index = 0; plugin_index < slot_candidate.plugin_candidates_size(); plugin_index++){
                const feed::feedas::style_optimization_request::Plugin & plugin_canditate = slot_candidate.plugin_candidates(plugin_index);
                if(plugin_canditate.plugin_id() != slot_res_vec[slot_res_index]){
                    continue;
                }
                slot->set_plugin_id(plugin_canditate.plugin_id());
                if(adv->plugin_id_list.empty()){
                    adv->plugin_id_list = base::string_printf("%s", plugin_canditate.plugin_id().c_str());
                }else{
                    base::string_appendf(&adv->plugin_id_list, ",%s", plugin_canditate.plugin_id().c_str());
                }  
                GeneratePluginParamNew(plugin_canditate, slot, adv->plugin_param_list);
                GenerateLegalParamNew(plugin_canditate, slot, adv->legal_param_list);
                slot_res_index++;
                break;
            }
        }
    }
    return;
}

void GenerateStyleDetail(
    im::remix::QueryContext* q_ctx,
    feed::tianlu::TemplateOptimizeResult & style_optimization_res,
    const std::string & template_res){
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    std::vector<std::string> template_res_vec;
    if (multichar_split(template_res, STYLE_OPTIMIZATION_SEP1, &template_res_vec) != 0) {
        return;
    }
    if (template_res_vec.size() != 2){
        return;
    }
    for (int template_index = 0; template_index < aspreq_data.style_candidates.template_candidates_size(); ++template_index){
        const feed::feedas::style_optimization_request::TemplateCandidates & template_candidate = aspreq_data.style_candidates.template_candidates(template_index);
        if(template_candidate.template_id() != template_res_vec[0]){
            continue;
        }
        style_optimization_res.set_template_id(template_res_vec[0]);
        // 填充合规组件
        for(int legal_plugin_index = 0; legal_plugin_index < template_candidate.legal_plugins_size(); legal_plugin_index++){
            const feed::feedas::style_optimization_request::Plugin & legal_plugin = template_candidate.legal_plugins(legal_plugin_index);
            feed::tianlu::SlotOptimizeResult * slot = style_optimization_res.add_legal_optimize_result();
            slot->set_plugin_id(legal_plugin.plugin_id());
            CDEBUG_LOG("fill style_optimization_res legal plugin template_id:[%s], plugin_id[%s]",style_optimization_res.template_id().c_str(), slot->plugin_id().c_str() );
            GenerateLegalParam(legal_plugin, slot);
        }
        std::vector<std::string> slot_res_vec;
        if (multichar_split(template_res_vec[1], STYLE_OPTIMIZATION_SEP2, &slot_res_vec) != 0) {
            continue;
        }
        int slot_res_index = 0;
        if(g_switches_on(enable_style_optimizaiton_support_rewardvideo)){
            // 填充子模板组
            for(int child_template_group_index = 0; child_template_group_index < template_candidate.child_template_groups_size(); child_template_group_index++){
                const feed::feedas::style_optimization_request::ChildTemplateGroup & child_template_group = template_candidate.child_template_groups(child_template_group_index);
                const std::string & child_template_group_id = child_template_group.child_template_group_id();
                feed::tianlu::ChildTemplateGroupOptimizeResult * child_template_res = style_optimization_res.add_child_template_group_optimize_result();
                child_template_res->set_child_template_group_id(child_template_group_id);
                // 填充子模板
                for(int child_template_index = 0; child_template_index < child_template_group.child_template_candidates_size(); child_template_index++){
                    const feed::feedas::style_optimization_request::ChildTemplateCandidates & child_template_candidate = child_template_group.child_template_candidates(child_template_index);
                    const std::string & child_template_id = child_template_candidate.child_template_id();
                    if (slot_res_index >= slot_res_vec.size()){
                        break;
                    }
                    std::vector<std::string> child_template_res_vec;
                    if (multichar_split(slot_res_vec[slot_res_index], STYLE_OPTIMIZATION_SEP3, &child_template_res_vec) != 0) {
                        continue;
                    }
                    if (child_template_res_vec.size() < 1 || child_template_res_vec.size() > 2){
                        continue;
                    }
                    if(child_template_res_vec[0] != child_template_id){
                        continue;
                    }
                    child_template_res->set_child_template_id(child_template_id);
                    if (child_template_res_vec.size() != 2){
                        slot_res_index++;
                        break;
                    }
                    std::vector<std::string> child_slot_res_vec;
                    if (multichar_split(child_template_res_vec[1], STYLE_OPTIMIZATION_SEP4, &child_slot_res_vec) != 0) {
                        continue;
                    }
                    int child_slot_res_index = 0;
                    // 填充子模板槽位
                    for(int slot_index = 0; slot_index < child_template_candidate.slot_candidates_size(); slot_index++){
                        const feed::feedas::style_optimization_request::SlotCandidates & slot_candidate = child_template_candidate.slot_candidates(slot_index);
                        if(slot_candidate.plugin_candidates_size() <= 0){
                            continue;
                        }
                        feed::tianlu::SlotOptimizeResult * slot = child_template_res->add_slot_optimize_result();
                        slot->set_slot_id(slot_candidate.slot_id());
                        if(child_slot_res_index >= child_slot_res_vec.size()){
                            break;
                        }
                        // 填充子模板组件
                        for(int plugin_index = 0; plugin_index < slot_candidate.plugin_candidates_size(); plugin_index++){
                            const feed::feedas::style_optimization_request::Plugin & plugin_canditate = slot_candidate.plugin_candidates(plugin_index);
                            if(plugin_canditate.plugin_id() != child_slot_res_vec[child_slot_res_index]){
                                continue;
                            }
                            slot->set_plugin_id(plugin_canditate.plugin_id());
                            GeneratePluginParam(plugin_canditate, slot);
                            GenerateLegalParam(plugin_canditate, slot);
                            child_slot_res_index++;
                            break;
                        }
                    }
                    slot_res_index++;
                    break;
                }
            }
        }
        
        // 填充槽位
        for(int slot_index = 0; slot_index < template_candidate.slot_candidates_size(); slot_index++){
            const feed::feedas::style_optimization_request::SlotCandidates & slot_candidate = template_candidate.slot_candidates(slot_index);
            if(slot_candidate.plugin_candidates_size() <= 0){
                continue;
            }
            feed::tianlu::SlotOptimizeResult * slot = style_optimization_res.add_slot_optimize_result();
            slot->set_slot_id(slot_candidate.slot_id());
            if(slot_res_index >= slot_res_vec.size()){
                break;
            }
            // 填充组件
            for(int plugin_index = 0; plugin_index < slot_candidate.plugin_candidates_size(); plugin_index++){
                const feed::feedas::style_optimization_request::Plugin & plugin_canditate = slot_candidate.plugin_candidates(plugin_index);
                if(plugin_canditate.plugin_id() != slot_res_vec[slot_res_index]){
                    continue;
                }
                slot->set_plugin_id(plugin_canditate.plugin_id());
 //               CDEBUG_LOG("fill style_optimization_res template_id:[%s], slot_id:[%s], plugin_id:[%s]",style_optimization_res.template_id().c_str(), slot->slot_id().c_str(), slot->plugin_id().c_str());
                GeneratePluginParam(plugin_canditate, slot);
                GenerateLegalParam(plugin_canditate, slot);
                slot_res_index++;
                break;
            }
        }
    }
    return;
}

void CalStyleCombination(std::vector<std::vector<std::string>> & tVec, std::vector<std::string> * tOut, const std::string & template_id,
    const std::string & sep1, const std::string & sep2){
    // 笛卡尔积计算不同槽位下的组件组合方式
    // 候选集大小阈值
    int style_optimization_candidates_max_nums = PD()->global_params_conf->style_optimization_candidates_max_nums();
    int max_tVec_size = 0;
    int cur_candidate_size = 1;
    // 先计算出到第几个槽位时会超出候选集阈值
    for (int j = 0; j < tVec.size(); j++){
        cur_candidate_size *= tVec[j].size();
        if (cur_candidate_size > style_optimization_candidates_max_nums){
            break;
        }
        max_tVec_size += 1;
    }
    queue<std::string> tQueue;
    int length_of_queue = 1;
    tQueue.push("");
    // 算笛卡尔积 算到max_tVec_size截止
    for (int i = 0; i < max_tVec_size; i++){
        for (int k = 0; k <length_of_queue; k++){
            std::string a = tQueue.front();
            tQueue.pop();
            if(!a.empty()){
                a.append(sep2);
            }
            for(auto iter = tVec[i].begin(); iter != tVec[i].end(); ++iter){
                std::string c;
                c = a + *iter;
                tQueue.push(c);
            }
        }
        length_of_queue *= tVec[i].size();
    }
    if(max_tVec_size < tVec.size()){
        std::vector<std::string *> random_vec;
        int cur_size = 0;
        // 未计算槽位，随机选择一个组件
        for(;max_tVec_size < tVec.size(); max_tVec_size++){
            cur_size = tVec[max_tVec_size].size();
            if(cur_size > 0){
                if(g_switches_on(set_random_to_constant)){
                    random_vec.emplace_back(&tVec[max_tVec_size][0]);
                }else{
                    random_vec.emplace_back(&tVec[max_tVec_size][rand() % cur_size]);
                }
            }
        }
        // 对queue中已有组合补上剩余的随机组件
        for(int m = 0; m < length_of_queue; m++){
            std::string b = tQueue.front();
            tQueue.pop();
            for(auto iter = random_vec.begin(); iter != random_vec.end(); ++iter){
                if(b == ""){
                    b += **iter;   
                }else{
                    b += sep2 + **iter;
                }
            }
            tQueue.push(b);
        }
    }
    while(!tQueue.empty()){
//        CDEBUG_LOG("tOut.emplace_back is %s", (template_id + sep1 +  tQueue.front()).c_str());
        (*tOut).emplace_back(template_id + sep1 +  tQueue.front());
        tQueue.pop();
    }
    CDEBUG_LOG("CalStyleCombination limit size is [%d], real output size is [%d]", style_optimization_candidates_max_nums, (*tOut).size());
    return;
}

//stage_name : pv_prepare
//strategy_name : init_data
int req_style_optimization_xbox(
        im::remix::QueryContext* q_ctx,
        const StylePluginParams* params) {
    CHECK_WARNING_RETURN(NULL != q_ctx);
    if(g_switches_on(enable_bes_ctrq_use_style_optimization_schemas)){
        return 0;
    }
    CDEBUG_LOG("do req_style_optimization_xbox in style process");
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    if (g_switches_on(enable_req_style_optimization_xbox)
            && aspreq_data.style_candidates.template_candidates_size() > 0) {
        if(!g_switches_on(enable_style_optimzation_to_proxy)){
            for(int template_index = 0; template_index < aspreq_data.style_candidates.template_candidates_size(); ++template_index){
                const feed::feedas::style_optimization_request::TemplateCandidates & template_candidate = aspreq_data.style_candidates.template_candidates(template_index);
                const std::string & template_id = template_candidate.template_id();
                int template_type = template_candidate.template_type();
                std::vector<std::vector<std::string>> template_vec;
                for(int slot_index = 0; slot_index < template_candidate.slot_candidates_size(); slot_index++){
                    const feed::feedas::style_optimization_request::SlotCandidates & slot_candidate = template_candidate.slot_candidates(slot_index);
                    const std::string & slot_id = slot_candidate.slot_id();
                    if(slot_candidate.plugin_candidates_size() <= 0){
                        continue;
                    } 
                    std::vector<std::string> plugin_vec;
                    for(int plugin_index = 0; plugin_index < slot_candidate.plugin_candidates_size(); plugin_index++){
                        const feed::feedas::style_optimization_request::Plugin & plugin_canditate = slot_candidate.plugin_candidates(plugin_index);
                        const std::string & plugin_id = plugin_canditate.plugin_id();
                        plugin_vec.emplace_back(plugin_id);
                    }
                    template_vec.emplace_back(plugin_vec);
                }
                if(template_vec.size() > 0){
                    // xbox key格式 : template_id1^Aplugin_id1^Bplugin_id2...
                    if(template_type == TEMPLATE_TYPE_IMG){
                        // 图片候选集
                        CalStyleCombination(template_vec, &aspreq_data.style_optimizaiton_template_pic_vec, template_id, STYLE_OPTIMIZATION_SEP1, STYLE_OPTIMIZATION_SEP2);
                    }else if(template_type == TEMPLATE_TYPE_VIDEO){
                        // 视频候选集
                        CalStyleCombination(template_vec, &aspreq_data.style_optimizaiton_template_video_vec, template_id, STYLE_OPTIMIZATION_SEP1, STYLE_OPTIMIZATION_SEP2);
                    }
                }
            }
        }

        if(g_switches_on(enable_use_bs_style_optimize_result) && g_switches_on(enable_style_optimzation_to_proxy)){
            src_res_t& src_res = td.src_adv_res;
            for (size_t src_idx = 0; src_idx < src_res.src_res_num ; ++src_idx){
                src_adv_t& src_info = src_res.src_info[src_idx];
                adv_list_t& show_advlist = src_info.src_advlist;
                adv_list_t::iterator it = show_advlist.begin();
                for (; it != show_advlist.end(); ++it) {
                    if ((*it)->is_get_style_optimizaiton_result_from_bs){
                        if(g_switches_on(enable_style_optimizaiton_support_rewardvideo)){
                            if(aspreq_data.style_optimizaiton_template_pic_vec.size() > 0 
                                && (*it)->style_optimizaiton_result_from_bs < aspreq_data.style_optimizaiton_template_pic_vec.size()){
                                (*it)->style_optimization_template_res = aspreq_data.style_optimizaiton_template_pic_vec[(*it)->style_optimizaiton_result_from_bs];
                                CDEBUG_LOG("cur ideaid [%lu], style_optimization_template_res is [%s]", (*it)->idea_id, (*it)->style_optimization_template_res.c_str());
                            }                          
                        }else{
                            if (is_video_mtid((*it)->mt_id)){
                                if(aspreq_data.style_optimizaiton_template_video_vec.size() > 0 
                                    && (*it)->style_optimizaiton_result_from_bs < aspreq_data.style_optimizaiton_template_video_vec.size()){
                                    (*it)->style_optimization_template_res = aspreq_data.style_optimizaiton_template_video_vec[(*it)->style_optimizaiton_result_from_bs];
                                    CDEBUG_LOG("cur video ideaid [%lu], style_optimization_template_res is [%s]", (*it)->idea_id, (*it)->style_optimization_template_res.c_str());
                                }
                            }else{
                                if(aspreq_data.style_optimizaiton_template_pic_vec.size() > 0 
                                    && (*it)->style_optimizaiton_result_from_bs < aspreq_data.style_optimizaiton_template_pic_vec.size()){
                                    (*it)->style_optimization_template_res = aspreq_data.style_optimizaiton_template_pic_vec[(*it)->style_optimizaiton_result_from_bs];
                                    CDEBUG_LOG("cur pic ideaid [%lu], style_optimization_template_res is [%s]", (*it)->idea_id, (*it)->style_optimization_template_res.c_str());
                                }                            
                            }
                        }
                    }
                    // 拿到模板优选结果后，填充返回给tianlu的字段
                    if ((*it)->style_optimization_template_res != ""){
                        GenerateStyleDetail(q_ctx, (*it)->style_optimization_res, (*it)->style_optimization_template_res);
                    }
                }
            }
        }else{
            float style_optimization_random_rate = PD()->global_params_conf->style_optimization_random_rate();
            float rand_prob = 0.5;
            if(!g_switches_on(set_random_to_constant)){
                rand_prob = (double)rand() / RAND_MAX;
            }
            if( rand_prob > style_optimization_random_rate && params->has_style_optimization_ctrq_xbox_table_name()){
                // 走访问xbox逻辑
                const std::string& style_optimization_ctrq_xbox_table = 
                        params->style_optimization_ctrq_xbox_table_name();
                XboxParallelRequestManager xbox_parallel_request_manager;
                StyleOptimizationCtrqParllelRequest style_optimization_ctrq_xbox_request;
                style_optimization_ctrq_xbox_request.set_data(q_ctx);

                if (xbox_parallel_request_manager.register_request(
                            style_optimization_ctrq_xbox_table.c_str(), &style_optimization_ctrq_xbox_request) < 0) {
                    CWARNING_LOG("register style_optimization_ctrq_xbox_request[%s] fail", style_optimization_ctrq_xbox_table.c_str());
                }
                CDEBUG_LOG("style_optimization_ctrq_xbox_table_name:%s", style_optimization_ctrq_xbox_table.c_str());
                xbox_parallel_request_manager.wait_all_done();
            }

            src_res_t& src_res = td.src_adv_res;
            for (size_t src_idx = 0; src_idx < src_res.src_res_num ; ++src_idx){
                src_adv_t& src_info = src_res.src_info[src_idx];
                adv_list_t& show_advlist = src_info.src_advlist;
                adv_list_t::iterator it = show_advlist.begin();
                for (; it != show_advlist.end(); ++it) {
                    if (!(*it)->style_optizization_from_xbox){
                        // 随机探索逻辑
                        int size = 0;
                        if (is_video_mtid((*it)->mt_id)){
                            if(aspreq_data.style_optimizaiton_template_video_vec.size() > 0){
                                size = aspreq_data.style_optimizaiton_template_video_vec.size();
                                if(g_switches_on(set_random_to_constant)){
                                    (*it)->style_optimization_template_res = aspreq_data.style_optimizaiton_template_video_vec[0];
                                }else{
                                    (*it)->style_optimization_template_res = aspreq_data.style_optimizaiton_template_video_vec[rand() % size];
                                }
                            }
                        }else {
                            if (aspreq_data.style_optimizaiton_template_pic_vec.size() > 0){
                                size = aspreq_data.style_optimizaiton_template_pic_vec.size();
                                if(g_switches_on(set_random_to_constant)){
                                    (*it)->style_optimization_template_res = aspreq_data.style_optimizaiton_template_pic_vec[0];
                                }else{
                                    (*it)->style_optimization_template_res = aspreq_data.style_optimizaiton_template_pic_vec[rand() % size];
                                }
                            }
                        }
                        CDEBUG_LOG("ideaid[%lu] random get style_optimization_template_res is [%s]",  (*it)->idea_id, (*it)->style_optimization_template_res.c_str());
                    }
                    // 拿到模板优选结果后，填充返回给tianlu的字段
                    if ((*it)->style_optimization_template_res != ""){
                        GenerateStyleDetail(q_ctx, (*it)->style_optimization_res, (*it)->style_optimization_template_res);
                    }
                }
            }
        }
    }
    return 0;
}

//stage_name : pv_prepare
//strategy_name : init_data
int req_webp_material_xbox(
        im::remix::QueryContext* q_ctx,
        const StylePluginParams* params) {
    CHECK_WARNING_RETURN(NULL != q_ctx);
    CDEBUG_LOG("do req_webp_material_xbox in style process");
    
    if (g_switches_on(set_webp_video_material) 
            && params->has_novel_webp_material_xbox_table_name()) {
        
        if (set_webp_xbox_key(q_ctx, params) == 0) {
            CDEBUG_LOG("no ad need request webp_material_xbox");
            return 0;
        }

        const std::string& novel_webp_material_xbox_table = 
            params->novel_webp_material_xbox_table_name();
        XboxParallelRequestManager xbox_parallel_request_manager;
        NovelWebpMaterialParllelRequest novel_webp_material_xbox_request;
        novel_webp_material_xbox_request.set_data(q_ctx);

        if (xbox_parallel_request_manager.register_request(
                    novel_webp_material_xbox_table.c_str(), &novel_webp_material_xbox_request) < 0) {
            CWARNING_LOG("register novel_webp_material_xbox_request[%s] fail", novel_webp_material_xbox_table.c_str());
        }
        CDEBUG_LOG("novel_webp_material_xbox_table_name:%s", novel_webp_material_xbox_table.c_str());
        xbox_parallel_request_manager.wait_all_done(); 
    }
    return 0;
}

int set_webp_xbox_key(im::remix::QueryContext *q_ctx, 
        const StylePluginParams* params) {
    CHECK_WARNING_RETURN(NULL != q_ctx);
    std::string need_webp_material_mt_list;
    if (params->has_need_webp_material_mt_list()) {
        need_webp_material_mt_list = params->need_webp_material_mt_list();
    } else { 
        CWARNING_LOG("need_webp_material_mt_list is null");
        return 0;
    }

    int key_count = 0;
    ThreadData& td = TD(q_ctx);
    src_res_t& src_res = td.src_adv_res;
    for (size_t src_idx = 0; src_idx < src_res.src_res_num; ++src_idx) {
        src_adv_t& src_info = src_res.src_info[src_idx];
        adv_list_t& show_advlist = src_info.src_advlist;
        adv_list_t::iterator it = show_advlist.begin();
        for (; it != show_advlist.end(); ++it) {
            if (is_mt_in_config(need_webp_material_mt_list, (*it)->mt_id)) {
                try {
                    bsl::ResourcePool* p_resource_pool = REQ_RP(q_ctx);
                    bsl::var::GBKJsonDeserializer jd(*p_resource_pool);
                    bsl::var::IVar& json_dict = jd.deserialize((*it)->mt_json);
                    if (!json_dict["video_url"].is_null()) {
                        (*it)->req_webp_xbox_key = json_dict["video_url"].c_str();
                        ++key_count;
                    }
                } catch (...) {
                    CWARNING_LOG("ideaid[%lu] set webp_xbox_key failed", (*it)->idea_id);

                }
            }
        }
    }

    return key_count;
}


//stage_name : adv_mt_json_process
//strategy_name : set_adv_status
int program_idea_set_status(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    CHECK_WARNING_RETURN(NULL != q_ctx && p_resource_pool != NULL);
    CDEBUG_LOG("do program_idea_set_status in style process");
    // 如果是程序化转自定义实验，策略走完后，需要将程序化的flag修改回1
    if (adv_data.is_program_idea || (g_switches_on(prog_super_framework) && adv_data.is_prog_adv)) {
        //asq用的title，不能有通配符，在通配符替换之前
        adv_data.program_real_show_title = adv_data.title;
    }
    return 0;
}

//stage_name : adv_mt_json_process
//strategy_name : set_adv_status
int download_filter(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    CHECK_WARNING_RETURN(NULL != q_ctx && p_resource_pool != NULL);
    CDEBUG_LOG("do download_filter in style process");
    ThreadData& td = TD(q_ctx);
    td.download_filter_work++;
    aspreq_data_t& aspreq_data = td.aspreq_data;
    if (g_switches_on(update_download_filter)) {
        if (DownloadCmatchBaiduliteidBlacklistDict::seek(adv_data.cmatch, \
                    aspreq_data.baidulite, aspreq_data.os_id) != NULL) {
            CWARNING_LOG("cur adv[%llu][%llu][%u] hit download_filter", 
                    adv_data.user_id, adv_data.unit_id, adv_data.cmatch);
            adv_data.is_json_invalid = true;
            td.download_filter_count++;
        } else {
            CDEBUG_LOG("cur adv[%llu][%llu][%u] not hit download_filter", 
                    adv_data.user_id, adv_data.unit_id, adv_data.cmatch);
        }
    }
    return 0;
}


//stage_name : adv_mt_json_process
////strategy_name : set_adv_status
extern char FEED_TRADE_NAME_DICT[];
char BES_USERID_APK_NAME_DICT[] = "bes_userid_apk_name_dict";
char BES_DEEPLINK_DOMAIN_TO_APK_NAME_DICT[] = "bes_deeplink_domain_to_apk_name_dict";
int general_status_set(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    CHECK_WARNING_RETURN(NULL != q_ctx && p_resource_pool != NULL);
    CDEBUG_LOG("do general_status_set in style process");
    //1.set trade2
    const feed::feedas::new_dict::z::TradeNameDict::V* feed_trade_name_dict_ptr = NULL;
    if ((feed_trade_name_dict_ptr = TradeNameDict::seek(adv_data.trade2)) != NULL) {
        adv_data.trade2_name = feed_trade_name_dict_ptr->trade_name().c_str();
        CDEBUG_LOG("adv[%lu] trade2[%u] get trade_name[%s] from dict",
                adv_data.idea_id, adv_data.trade2, adv_data.trade2_name.c_str());
    } else {
        CDEBUG_LOG("adv[%lu] trade2[%u] not find trade_name in dict",
                adv_data.idea_id, adv_data.trade2);
    }

    // 2. reserved字段处理
    bsl::AutoBuffer* p_reserved = TD(q_ctx).p_auto_buf;
    p_reserved->clear();
    if (!json_dict["reserved"].is_null()) {
        bsl::var::JsonSerializer js;
        js.set_input_encoding(bsl::var::JsonSerializer::GBK); 
        js.serialize(json_dict["reserved"], *p_reserved);
        snprintf(adv_data.mt_reserved, sizeof(adv_data.mt_reserved), "%s", p_reserved->c_str());
        CDEBUG_LOG("adv[%lu] get mt_reserved[%s]", adv_data.idea_id, adv_data.mt_reserved);
        if (!json_dict["reserved"]["sjhAppid"].is_null()) {
            adv_data.sjh_appid = json_dict["reserved"]["sjhAppid"].to_int32();
            CDEBUG_LOG("get sjh_appid[%d] from reserved", adv_data.sjh_appid);
        }
        if (g_switches_on(enable_gif_ziduan_parse) && !json_dict["reserved"]["hasGif"].is_null()) {
            adv_data.is_gif = json_dict["reserved"]["hasGif"].to_uint32();
            CDEBUG_LOG("get is_gif[%d] from reserved", adv_data.is_gif);
        }
    } else {
        CDEBUG_LOG("reserved is null");
    }


    //取出json的na_url并url_encode,赋值给当前adv的通配符中去，支持{{DEEPLINK_URL}}和__DEEPLINK_URL__
    if (!json_dict["na_url"].is_null() && strlen(json_dict["na_url"].c_str())) {

        // 放宽deeplink长度512->2048
        if (g_switches_on(expand_deeplink_url_len)) {
            char na_url_encode[DEEPLINK_URL_LEN];
            na_url_encode[0] = 0;
            if (!im_url_encode(na_url_encode, sizeof(na_url_encode), json_dict["na_url"].c_str())) {
                CWARNING_LOG("na_url[%s] im_url_encode fail", json_dict["na_url"].c_str());
            } else {
                char buffer[DEEPLINK_URL_LEN] = {'\0'};
                FILL_DEEPLINK_URL_MAP_FORMAT(adv_data.adv_url_wildcard_map, "%s", URL_WILDCARD_DEEPLINK_URL, na_url_encode);
                FILL_DEEPLINK_URL_MAP_FORMAT(adv_data.adv_url_wildcard_map, "%s", MZ_URL_WILDCARD_DEEPLINK_URL, na_url_encode);
                CDEBUG_LOG("general_status_set na_url: adv[%lu], deeplink[%s], size[%u]", 
                        adv_data.idea_id, na_url_encode, sizeof(na_url_encode));
            }
        } else {
            char na_url_encode[NORMAL_BUFFER_LEN];
            na_url_encode[0] = 0;
            if (!im_url_encode(na_url_encode, sizeof(na_url_encode), json_dict["na_url"].c_str())) {
                CWARNING_LOG("na_url[%s] im_url_encode fail", json_dict["na_url"].c_str());
            } else {
                char buffer[MAX_URL_MAP_VALUE_LEN] = {'\0'};
                FILL_URL_MAP_FORMAT(adv_data.adv_url_wildcard_map, "%s", URL_WILDCARD_DEEPLINK_URL, na_url_encode);
                FILL_URL_MAP_FORMAT(adv_data.adv_url_wildcard_map, "%s", MZ_URL_WILDCARD_DEEPLINK_URL, na_url_encode);
                CDEBUG_LOG("general_status_set na_url: adv[%lu], deeplink[%s], size[%u]", 
                        adv_data.idea_id, na_url_encode, sizeof(na_url_encode));
            }
        }
    }

    // vivo apk_name 兜底处理
    if (g_switches_on(enable_as_fill_apk_name) && json_dict["apk_name"].is_null()) {
        CDEBUG_LOG("apk_name is null and as fill");
        ThreadData& td = TD(q_ctx);
        const char* app_sid  = td.aspreq_data.chargelog[0].app_sid;
        uint64_t user_id = adv_data.user_id;
        if (app_sid != NULL && app_sid[0] != '\0') {
            const feed::feedas::new_dict::z::BesUseridApkNameDict::V* bes_userid_apk_name_ptr = NULL;
            if ((bes_userid_apk_name_ptr = BesUseridApkNameDict::seek(app_sid, user_id)) != NULL) {
                CDEBUG_LOG("bes_userid_apk_name find userid");
                try {
                    json_dict["apk_name"] = p_resource_pool->create<bsl::var::String>(
                            bes_userid_apk_name_ptr->apk_name().c_str());
                    CDEBUG_LOG("BesUseridApkNameDict user_id[%lu], app_sid[%s], apk_name[%s]",
                            user_id, app_sid, json_dict["apk_name"].c_str());
                } catch (...) {
                    CWARNING_LOG("change json dict and add apk_name failed");
                }
            }
        }
    }

    // deeplink adv fill apk_name for bes
    if (!g_switches_on(bes_deeplink_adv_fill_apk_name_v2) || json_dict["apk_name"].is_null()) {
        if (g_switches_on(bes_deeplink_adv_fill_apk_name)
            && !json_dict["na_url"].is_null() && json_dict["na_url"].c_str_len()) {
            CDEBUG_LOG("feedas: bes deeplink adv fill apk_name through na_url[%s]",
                json_dict["na_url"].c_str());
            const feed::feedas::new_dict::z::BesDeeplinkDomainToApkNameDict::V* bes_deeplink_domain_to_apk_name_ptr = NULL; 
            std::string domain = json_dict["na_url"].c_str();
            size_t index = domain.find_first_of("://");
            if (index != std::string::npos) {
                domain.resize(index+3);
                CDEBUG_LOG("feedas: substr domain[%s] success", domain.c_str());
                if ((bes_deeplink_domain_to_apk_name_ptr = BesDeeplinkDomainToApkNameDict::seek(domain.c_str())) != NULL) {
                    CDEBUG_LOG("feedas: bes deeplink domain find apk name");
                    try {
                        json_dict["apk_name"] = p_resource_pool->create<bsl::var::String>(
                                bes_deeplink_domain_to_apk_name_ptr->apk_name().c_str());
                        CDEBUG_LOG("feedas: bes deeplink domain[%s],find apk_name[%s]",
                                domain.c_str(), json_dict["apk_name"].c_str());
                    } catch (...) {
                        CWARNING_LOG("bes deeplink domain to apkname change json dict and add apk_name failed");
                    }
                }
            }
        }
    }

    return 0;
}

//stage_name : adv_mt_json_process
////strategy_name : set_adv_status
int bes_set_desc_content( 
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    CHECK_WARNING_RETURN(NULL != q_ctx && p_resource_pool != NULL);
    std::string brand_t = adv_data.brand;
    if (brand_t.empty()){
        CDEBUG_LOG("adv[%lu] brand is empty", adv_data.idea_id);
        return 0;
    }
    CDEBUG_LOG("do bes set desc content");
    adv_data.desc1 = brand_t;
    adv_data.desc2 = brand_t;
    if (!json_dict["app_name"].is_null()) {
        json_dict["app_name"] =  p_resource_pool->create<bsl::var::String>(brand_t.c_str());
        CDEBUG_LOG("after replace app_name[%s]", json_dict["app_name"].c_str());
    }
    CDEBUG_LOG("adv[%lu]: brand[%s], desc1[%s], desc2[%s]", adv_data.idea_id,
            adv_data.brand.c_str(), adv_data.desc1.c_str(), adv_data.desc2.c_str());
    return 0;
}

//stage_name : adv_mt_json_process
////strategy_name : set_adv_status
int bes_set_video_info(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    // video一些字段在此设置
    CHECK_WARNING_RETURN(NULL != q_ctx && p_resource_pool != NULL);
    uint32_t mt_id = adv_data.mt_id;
    const MtSizeInfoDesc* mtid_size_info = PD()->get_mtid_size_info(mt_id);
    if (mtid_size_info == NULL) {
        CWARNING_LOG("mt_id[%u] can not get mtid_size_info", mt_id);
        return 0;
    }
    if (!mtid_size_info->has_width() || !mtid_size_info->has_height()) {
        CWARNING_LOG("mtid_size_info can not get width and height by mt_id[%u]", mt_id);
        return 0;
    }

    if (g_switches_on(split_video_size_from_mt_size)) {
        uint32_t width = mtid_size_info->has_video_width() ? 
            mtid_size_info->video_width() : mtid_size_info->width();
        uint32_t height = mtid_size_info->has_video_height() ? 
            mtid_size_info->video_height() : mtid_size_info->height();
        json_dict["video_height"] = p_resource_pool->create<bsl::var::Int32>(height);
        json_dict["video_width"] = p_resource_pool->create<bsl::var::Int32>(width);
        CDEBUG_LOG("set bes video size width[%u] and height[%u] by mt_id[%u] for adv[%lu]",
            width, height, mt_id, adv_data.idea_id);
        width = mtid_size_info->width();
        height = mtid_size_info->height();
        json_dict["video_poster_height"] = p_resource_pool->create<bsl::var::Int32>(height);
        json_dict["video_poster_width"] = p_resource_pool->create<bsl::var::Int32>(width);
        CDEBUG_LOG("set bes video poster size width[%u] and height[%u] by mt_id[%u] for adv[%lu]",
            width, height, mt_id, adv_data.idea_id);
        return 0;
    }

    uint32_t width = mtid_size_info->width();
    uint32_t height = mtid_size_info->height();
    json_dict["video_height"] = p_resource_pool->create<bsl::var::Int32>(height);
    json_dict["video_width"] = p_resource_pool->create<bsl::var::Int32>(width);
    json_dict["video_poster_height"] = p_resource_pool->create<bsl::var::Int32>(height);
    json_dict["video_poster_width"] = p_resource_pool->create<bsl::var::Int32>(width);
    CDEBUG_LOG("get width[%u] and height[%u] by mt_id[%u] for adv[%lu]",
            width, height, mt_id, adv_data.idea_id);
    return 0;
}

//stage_name : adv_mt_json_process
////strategy_name : set_adv_status
int reset_global_bid_adjustment_for_log(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    // 在feedbs经过全局调价策略的广告，ocpc_bid已经变更，不再是广告主的原始出价。
    // 为了保证日志中ocpc_bid等出价字段为广告主原始出价，在此处将ocpc_bid字段（即调价之后的出价）保存在global_bid_adjustment字段中，并将ocpc_bid恢复为广告主原始出价。

#define RESET_GLOBAL_BID_ADJUSTMENT_FOR_BID_NAME(bid_name) \
    do { \
        if (adv_data.global_bid_adjustment.advertiser_ori_bid().bid_name()) { \
            adjusted_bid->set_##bid_name(adv_data.bid_name); \
            adv_data.bid_name = adv_data.global_bid_adjustment.advertiser_ori_bid().bid_name(); \
        } \
    } while(0)
    
    auto adjusted_bid = adv_data.global_bid_adjustment.mutable_adjusted_bid();
    CDEBUG_LOG("adv[%lu] before resetting global_bid_adjustment: ocpc_bid[%u], deep_ocpc_bid[%u], "
            "auto_bid_upper_bound[%u], auto_bid_deep_upper_bound[%u]",
        adv_data.idea_id, adv_data.ocpc_bid, adv_data.deep_ocpc_bid,
        adv_data.auto_bid_upper_bound, adv_data.auto_bid_deep_upper_bound);

    RESET_GLOBAL_BID_ADJUSTMENT_FOR_BID_NAME(ocpc_bid);
    RESET_GLOBAL_BID_ADJUSTMENT_FOR_BID_NAME(deep_ocpc_bid);
    RESET_GLOBAL_BID_ADJUSTMENT_FOR_BID_NAME(auto_bid_upper_bound);
    RESET_GLOBAL_BID_ADJUSTMENT_FOR_BID_NAME(auto_bid_deep_upper_bound);

    // 对于自动出价的广告，不能直接恢复为广告主的原始出价，而要恢复为广告主原始出价+自动出价策略作用后的出价。
    if (adv_data.auto_bid_upper_bound && adjusted_bid->ocpc_bid() &&
            adv_data.global_bid_adjustment.advertiser_ori_bid().auto_bid_upper_bound()) {
        adv_data.ocpc_bid = min(adjusted_bid->ocpc_bid(), adv_data.global_bid_adjustment.advertiser_ori_bid().auto_bid_upper_bound());
    }

    if (adv_data.auto_bid_deep_upper_bound && adjusted_bid->deep_ocpc_bid() &&
            adv_data.global_bid_adjustment.advertiser_ori_bid().auto_bid_deep_upper_bound()) {
        adv_data.deep_ocpc_bid = min(adjusted_bid->deep_ocpc_bid(), adv_data.global_bid_adjustment.advertiser_ori_bid().auto_bid_deep_upper_bound());
    }

    CDEBUG_LOG("adv[%lu] after resetting global_bid_adjustment: ocpc_bid[%u], deep_ocpc_bid[%u], "
            "auto_bid_upper_bound[%u], auto_bid_deep_upper_bound[%u]",
        adv_data.idea_id, adv_data.ocpc_bid, adv_data.deep_ocpc_bid,
        adv_data.auto_bid_upper_bound, adv_data.auto_bid_deep_upper_bound);

    return 0;
}

//stage_name : adv_mt_json_process
//strategy_name : program_idea_process
//程序化物料组装
int program_idea_assemble(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    CHECK_WARNING_RETURN(NULL != q_ctx && p_resource_pool != NULL);
    CDEBUG_LOG("do program_idea_assemble in style process");
    if (!(FLAGS_program_idea && g_switches_on(program_idea))) {
        return 0;
    }
    ////in prog_super_framework, if is_prog_adv, no need run this plugin
    if (!adv_data.is_program_idea && !adv_data.is_program_idea_to_normal) {
        CDEBUG_LOG("p_rp is NULL or program idea invalid");
        return 0;
    }

    if (p_resource_pool == NULL || adv_data.pro_pic.empty()) {
        CDEBUG_LOG("p_rp is NULL or program idea invalid");
        return 0;
    }

    if (adv_data.title.empty()) {
        CWARNING_LOG("program idea title empty");
        return 0;
    }

    if (g_switches_on(prog_set_pic_size)) {
        set_prog_pic_size(adv_data);
    }

    json_dict["title"] = p_resource_pool->create<bsl::var::String>(adv_data.title.c_str());
    CDEBUG_LOG("set program idea title[%s]", adv_data.title.c_str());
    std::vector<std::string> desc1_vec;
    std::vector<std::string> desc2_vec;
    mt_json_pictures_debug(json_dict["pictures"], "before program idea assemble");
    bsl::var::Array& pic_array = p_resource_pool->create<bsl::var::Array>();
    for (uint32_t pic_idx = 0; pic_idx < adv_data.pro_pic.size(); ++pic_idx) {
        std::string& pic_url = adv_data.pro_pic[pic_idx];
        bsl::var::Dict& pic_dict  = p_resource_pool->create<bsl::var::Dict>();
        pic_dict.clear();
        pic_dict["image"] = p_resource_pool->create<bsl::var::String>(pic_url.c_str());
        pic_array[pic_idx] = p_resource_pool->create<bsl::var::Dict>(pic_dict);
    }
    json_dict["pictures"] = p_resource_pool->create<bsl::var::Array>(pic_array);
    mt_json_pictures_debug(json_dict["pictures"], "after program idea assemble");

    if (g_switches_on(program_idea_video) && adv_data.pro_video.size() == 4) {
        try {
            std::string& video_url = adv_data.pro_video[0];
            std::string& poster_url = adv_data.pro_video[2];
            uint64_t video_id = boost::lexical_cast<uint64_t>(
                    adv_data.pro_video[1].c_str());
            uint32_t duration = boost::lexical_cast<uint32_t>(
                    adv_data.pro_video[3].c_str());
            json_dict["video_url"] = p_resource_pool->create<bsl::var::String>(video_url.c_str());
            json_dict["videoid"] = p_resource_pool->create<bsl::var::Int64>(video_id);
            json_dict["poster"] = p_resource_pool->create<bsl::var::String>(poster_url.c_str());
            json_dict["duration"] = p_resource_pool->create<bsl::var::Int32>(duration);

            CDEBUG_LOG("program idea video_id[%lu] duration[%u] url[%s] poster_url[%s]",
                    video_id, duration, video_url.c_str(), poster_url.c_str());

        } catch (...) {
            CWARNING_LOG("convert video to int failed");
        }
    }
	return 0;
}

//stage_name : adv_mt_json_process
//strategy_name : program_idea_process
//普通创意程序化组装
int ord_adv_program_assemble(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    CHECK_WARNING_RETURN(NULL != q_ctx && p_resource_pool != NULL);
    CDEBUG_LOG("do ord_adv_program_assemble in style process");
    return 0;
}


//stage_name : adv_mt_json_process
//strategy_name : picture_strategy
//轮播样式，短期在检索端替换图片和样式，验证收益，长期需要到业务端
int rotation_mt_adv_change_pic(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    CHECK_WARNING_RETURN(NULL != q_ctx && p_resource_pool != NULL && params != NULL);
    ThreadData& td = TD(q_ctx);
    CDEBUG_LOG("adv mt_id[%u], ideaid[%lu] is_trans_to_rotation_mt_adv[%u]", 
        adv_data.mt_id, adv_data.idea_id, adv_data.is_trans_to_rotation_mt_adv);
    if (!g_switches_on(enable_rotation_mt)) {
        return 0;
    }
    if (!adv_data.is_trans_to_rotation_mt_adv) {
        return 0;
    }
    if ((td._trans_to_rotation_mt_set.find(adv_data.mt_id) == td._trans_to_rotation_mt_set.end()) 
            && (adv_data.mt_id != ROTATION_MT)) {
        td._fail_trans_to_rotation_adv_num++;
        CDEBUG_LOG("adv mt_id[%u], ideaid[%lu] fail_trans_to_rotation_adv[%lu]", 
            adv_data.mt_id, adv_data.idea_id, td._fail_trans_to_rotation_adv_num);
        return 0;
    }
    if (adv_data.rotation_mt_pic_url.size() < 3) {
        td._fail_trans_to_rotation_adv_num++;
        CDEBUG_LOG("adv ideaid[%lu] rotation_mt_pic_url size[%lu] fail_trans_to_rotation_adv[%lu]",
            adv_data.idea_id, adv_data.rotation_mt_pic_url.size(), td._fail_trans_to_rotation_adv_num);
        return 0;
    }

    std::string duration = std::to_string(params->rotation_mt_duration()).c_str();
    try {
        if (!json_dict["pictures"].is_null()) {
            mt_json_pictures_debug(json_dict["pictures"], "before rotation_mt_adv_change_pic");
        }
        
        bsl::var::Array& pic_array = p_resource_pool->create<bsl::var::Array>();
        pic_array.clear();
        if (g_switches_on(rotation_mt_first_pic_nochange) && !json_dict["item"].is_null() &&
            json_dict["item"].size() > 0 && !json_dict["item"][0]["url"].is_null()) {
            std::set<std::string> rotation_mt_pic_url_set;
            bsl::var::Dict& pic_dict  = p_resource_pool->create<bsl::var::Dict>();
            pic_dict.clear();
            uint32_t rotation_pic_num = 1;
            pic_dict["pid"] = p_resource_pool->create<bsl::var::String>(std::to_string(0).c_str());
            pic_dict["image"] = p_resource_pool->create<bsl::var::String>(json_dict["item"][0]["url"].c_str());
            pic_dict["time"] = p_resource_pool->create<bsl::var::String>(duration.c_str());
            if (!json_dict["url"].is_null()) {
                pic_dict["url"] = p_resource_pool->create<bsl::var::String>(json_dict["url"].c_str());
            }
            if (!json_dict["na_url"].is_null()) {
                pic_dict["na_url"] = p_resource_pool->create<bsl::var::String>(json_dict["na_url"].c_str());
            }
            if (!json_dict["ulkUrl"].is_null()) {
                pic_dict["ulkUrl"] = p_resource_pool->create<bsl::var::String>(json_dict["ulkUrl"].c_str());
            }
            if (!json_dict["ulkScheme"].is_null()) {
                pic_dict["ulkScheme"] = p_resource_pool->create<bsl::var::String>(json_dict["ulkScheme"].c_str());
            }
            pic_array[0] = p_resource_pool->create<bsl::var::Dict>(pic_dict);
            rotation_mt_pic_url_set.insert(json_dict["item"][0]["url"].c_str());
            for (uint32_t pic_iter = 0; pic_iter < adv_data.rotation_mt_pic_url.size(); ++pic_iter) {
               pic_dict.clear();
               if (rotation_mt_pic_url_set.find(adv_data.rotation_mt_pic_url[pic_iter]) == rotation_mt_pic_url_set.end()) {
                   pic_dict["pid"] = p_resource_pool->create<bsl::var::String>(std::to_string(rotation_pic_num).c_str());
                   pic_dict["image"] = p_resource_pool->create<bsl::var::String>(adv_data.rotation_mt_pic_url[pic_iter].c_str());
                   pic_dict["time"] = p_resource_pool->create<bsl::var::String>(duration.c_str());
                   
                   if (!json_dict["url"].is_null()) {
                       pic_dict["url"] = p_resource_pool->create<bsl::var::String>(json_dict["url"].c_str());
                   }
                   if (!json_dict["na_url"].is_null()) {
                       pic_dict["na_url"] = p_resource_pool->create<bsl::var::String>(json_dict["na_url"].c_str());
                   }
                   if (!json_dict["ulkUrl"].is_null()) {
                       pic_dict["ulkUrl"] = p_resource_pool->create<bsl::var::String>(json_dict["ulkUrl"].c_str());
                   }
                   if (!json_dict["ulkScheme"].is_null()) {
                       pic_dict["ulkScheme"] = p_resource_pool->create<bsl::var::String>(json_dict["ulkScheme"].c_str());
                   }
                   pic_array[rotation_pic_num] = p_resource_pool->create<bsl::var::Dict>(pic_dict);
                   rotation_pic_num += 1;
                   rotation_mt_pic_url_set.insert(adv_data.rotation_mt_pic_url[pic_iter].c_str());
                   if (rotation_pic_num >= PD()->global_params_conf->rotation_mt_pic_num()) {
                       CDEBUG_LOG("rotation_pic_num pic_url is [%u], enough", rotation_pic_num);
                       break;
                   }
               }
            }
            rotation_mt_pic_url_set.clear();
            if (rotation_pic_num < PD()->global_params_conf->rotation_mt_pic_num()) {
                for (uint32_t pic_iter = 0; pic_iter < adv_data.rotation_mt_pic_url.size(); ++pic_iter) { 
                    bsl::var::Dict& pic_dict  = p_resource_pool->create<bsl::var::Dict>();
                    pic_dict.clear();
                    pic_dict["pid"] = p_resource_pool->create<bsl::var::String>(std::to_string(pic_iter).c_str());
                    pic_dict["image"] = p_resource_pool->create<bsl::var::String>(adv_data.rotation_mt_pic_url[pic_iter].c_str());
                    pic_dict["time"] = p_resource_pool->create<bsl::var::String>(duration.c_str());    
                    
                    if (!json_dict["url"].is_null()) {
                        pic_dict["url"] = p_resource_pool->create<bsl::var::String>(json_dict["url"].c_str());
                    }
                    if (!json_dict["na_url"].is_null()) {
                        pic_dict["na_url"] = p_resource_pool->create<bsl::var::String>(json_dict["na_url"].c_str());
                    }
                    if (!json_dict["ulkUrl"].is_null()) {
                        pic_dict["ulkUrl"] = p_resource_pool->create<bsl::var::String>(json_dict["ulkUrl"].c_str());
                    }
                    if (!json_dict["ulkScheme"].is_null()) {
                        pic_dict["ulkScheme"] = p_resource_pool->create<bsl::var::String>(json_dict["ulkScheme"].c_str());
                    }
                    pic_array[pic_iter] = p_resource_pool->create<bsl::var::Dict>(pic_dict); 
                    CDEBUG_LOG("adv[%lu] add image[%s] pid[%u] time[%s]", 
                            adv_data.idea_id, adv_data.rotation_mt_pic_url[pic_iter].c_str(), pic_iter, duration.c_str());
                }
            }
        } else {
            for (uint32_t pic_iter = 0; pic_iter < adv_data.rotation_mt_pic_url.size(); ++pic_iter) { 
                bsl::var::Dict& pic_dict  = p_resource_pool->create<bsl::var::Dict>();
                pic_dict.clear();
                pic_dict["pid"] = p_resource_pool->create<bsl::var::String>(std::to_string(pic_iter).c_str());
                pic_dict["image"] = p_resource_pool->create<bsl::var::String>(adv_data.rotation_mt_pic_url[pic_iter].c_str());
                pic_dict["time"] = p_resource_pool->create<bsl::var::String>(duration.c_str());    
                
                if (!json_dict["url"].is_null()) {
                    pic_dict["url"] = p_resource_pool->create<bsl::var::String>(json_dict["url"].c_str());
                }
                if (!json_dict["na_url"].is_null()) {
                    pic_dict["na_url"] = p_resource_pool->create<bsl::var::String>(json_dict["na_url"].c_str());
                }
                if (!json_dict["ulkUrl"].is_null()) {
                    pic_dict["ulkUrl"] = p_resource_pool->create<bsl::var::String>(json_dict["ulkUrl"].c_str());
                }
                if (!json_dict["ulkScheme"].is_null()) {
                    pic_dict["ulkScheme"] = p_resource_pool->create<bsl::var::String>(json_dict["ulkScheme"].c_str());
                }
                pic_array[pic_iter] = p_resource_pool->create<bsl::var::Dict>(pic_dict); 
                CDEBUG_LOG("adv[%lu] add image[%s] pid[%u] time[%s]", 
                        adv_data.idea_id, adv_data.rotation_mt_pic_url[pic_iter].c_str(), pic_iter, duration.c_str());
            }
        }
        if (g_switches_on(rotation_mt_first_pic_nochange)) {
            for (uint32_t pic_iter = 0; pic_iter < pic_array.size(); ++pic_iter) {
                CDEBUG_LOG("index [%u] add image[%s] pid[%s]", pic_iter, pic_array[pic_iter]["image"].c_str(), pic_array[pic_iter]["pid"].c_str());
            }
        }

        json_dict["pictures"] = p_resource_pool->create<bsl::var::Array>(pic_array);
        mt_json_pictures_debug(json_dict["pictures"], "after rotation_mt_adv_change_pic");
        if (g_switches_on(rotation_mt_brand_fix)) {
            if (!json_dict["user_name"].is_null()) {
                json_dict["brand"] = p_resource_pool->create<bsl::var::String>(json_dict["user_name"].c_str());
                json_dict.del("user_name");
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
    // replace mt and pic
    if (!g_switches_on(change_rotation_mt_before_predictor)) {
        if (g_switches_on(rotation_mt_first_pic_nochange) && adv_data.pic_csid.size() > 0) {
            std::set<uint32_t> rotation_mt_pic_csid64_set;
            std::string ori_big_pic_csid = adv_data.pic_csid[0];
            uint64_t ori_big_pic_csid64 = csid_to_uint64(ori_big_pic_csid);
            CDEBUG_LOG("ori big pic csid is [%s]", ori_big_pic_csid.c_str());
            adv_data.pic_csid64.clear();
            adv_data.pic_csid.clear();
            adv_data.pic_csid64.emplace_back(ori_big_pic_csid64);
            adv_data.pic_csid.emplace_back(ori_big_pic_csid);
            rotation_mt_pic_csid64_set.insert(ori_big_pic_csid64);
            uint32_t rotation_pic_num = 1;
            for (uint32_t csid_iter = 0; csid_iter < adv_data.rotation_mt_pic_csid.size(); ++csid_iter) {
                uint64_t pic_csid64 = csid_to_uint64(adv_data.rotation_mt_pic_csid[csid_iter]);
                if (rotation_mt_pic_csid64_set.find(pic_csid64) == rotation_mt_pic_csid64_set.end()) {
                    adv_data.pic_csid64.emplace_back(pic_csid64);
                    adv_data.pic_csid.emplace_back(adv_data.rotation_mt_pic_csid[csid_iter]);
                    rotation_mt_pic_csid64_set.insert(pic_csid64);
                    rotation_pic_num += 1;
                    if (rotation_pic_num >= PD()->global_params_conf->rotation_mt_pic_num()) {
                        CDEBUG_LOG("rotation_pic_num is [%u], enough", rotation_pic_num);
                        break;
                    }
                }
            }
            rotation_mt_pic_csid64_set.clear();
            if (rotation_pic_num < PD()->global_params_conf->rotation_mt_pic_num()) {
                CDEBUG_LOG("rotation_pic_num is [%u], not enough, go ori path", rotation_pic_num);
                adv_data.pic_csid64.clear();
                adv_data.pic_csid.clear();
                for (uint32_t csid_iter = 0; csid_iter < adv_data.rotation_mt_pic_csid.size(); ++csid_iter) {
                    adv_data.pic_csid64.emplace_back(csid_to_uint64(adv_data.rotation_mt_pic_csid[csid_iter]));
                    adv_data.pic_csid.emplace_back(adv_data.rotation_mt_pic_csid[csid_iter]);
                }
            }
        } else {
            adv_data.pic_csid64.clear();
            adv_data.pic_csid.clear();
            for (uint32_t csid_iter = 0; csid_iter < adv_data.rotation_mt_pic_csid.size(); ++csid_iter) {
                adv_data.pic_csid64.emplace_back(csid_to_uint64(adv_data.rotation_mt_pic_csid[csid_iter]));
                adv_data.pic_csid.emplace_back(adv_data.rotation_mt_pic_csid[csid_iter]);
            }
        }
        if (g_switches_on(rotation_mt_first_pic_nochange)) {
            for (uint32_t pic_iter = 0; pic_iter < adv_data.pic_csid64.size(); ++pic_iter) {
                CDEBUG_LOG("index[%u] adv_data.pic_csid64[%u] adv_data.pic_csid[%s]", 
                     pic_iter, adv_data.pic_csid64[pic_iter], adv_data.pic_csid[pic_iter].c_str()); 
            }
        }

        adv_data.ori_mt_id = adv_data.mt_id;
        adv_data.mt_id = ROTATION_MT;
        CDEBUG_LOG("adv change mt_id[%lu] pic_csid size[%lu]", adv_data.mt_id, adv_data.rotation_mt_pic_csid.size());
    }
    td._trans_to_rotation_adv_num++;
    return 0;
}




//stage_name : adv_mt_json_process
//strategy_name : picture_strategy
//存量互动图换序, 短期在检索端对存量互动图的图片互换位置,长期需要运营手段下掉存量物料，并下线这个功能
int old_interact_pic_exchange_order(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    CHECK_WARNING_RETURN(NULL != q_ctx && p_resource_pool != NULL);
    CDEBUG_LOG("adv mt_id[%u], idea open flag[%lu]", adv_data.mt_id, adv_data.idea_open_flag);

    // 判断是否为存量
    if (((adv_data.idea_open_flag & NEW_INTERACT_PIC_FLAG) != NEW_INTERACT_PIC_FLAG)
            && params->has_interact_pic_exchange_mt_list()) {

        uint32_t cur_mt_id = 0;
        if (!json_dict["realMaterialStyle"].is_null()) {
            cur_mt_id = json_dict["realMaterialStyle"].to_uint32();
            CDEBUG_LOG("have real_mt_id, cur mt_id[%u]", cur_mt_id);
        } else {
            cur_mt_id = adv_data.mt_id;
            CDEBUG_LOG("no real_mt_id, cur mt_id[%u]", cur_mt_id);
        }
        // 判断是否为指定样式的互动图，自定义用realmt, 程序化用mt
        if (is_mt_in_config(params->interact_pic_exchange_mt_list(), cur_mt_id)) {
            if (!json_dict["pictures"].is_null() && json_dict["pictures"].size() == 2) {

                std::string image1 = json_dict["pictures"][0]["image"].c_str();
                std::string image2 = json_dict["pictures"][1]["image"].c_str();
                CDEBUG_LOG("before exchange, image1: [%s] image2: [%s]", image1.c_str(), image2.c_str());

                json_dict["pictures"][0].del("image");
                json_dict["pictures"][1].del("image");

                json_dict["pictures"][0]["image"] = p_resource_pool->create<bsl::var::String>(image2.c_str());
                json_dict["pictures"][1]["image"] = p_resource_pool->create<bsl::var::String>(image1.c_str());

                CDEBUG_LOG("after exchange, image1: [%s] image2: [%s]",
                        json_dict["pictures"][0]["image"].c_str(), json_dict["pictures"][1]["image"].c_str());
            }

        }
    }

    return 0;
}

//stage_name : adv_mt_json_process
//strategy_name : picture_strategy
int andersen_selfimg_url_replace(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
	if (!g_switches_on(andersen_selfimg_replace)) {
		return 0;
	}
    if (p_resource_pool == NULL) {
        return 0;
    }
    if (!json_dict["pictures"].is_null() && adv_data.andersen_selfimg_edit_mode != 0) {
        size_t adv_img_num = json_dict["pictures"].size();
        std::vector<std::string> change_imgurls = adv_data.selfimg_edit_imgurls;
        size_t img_size = change_imgurls.size();
        if (adv_img_num == img_size) {
            bsl::var::Array& pic_array = p_resource_pool->create<bsl::var::Array>();
            pic_array.clear();
            for (size_t pic_idx = 0; pic_idx < adv_img_num; pic_idx++) {
                bsl::var::Dict& pic_dict  = p_resource_pool->create<bsl::var::Dict>();
                pic_dict.clear();
                pic_dict["image"] =
                    p_resource_pool->create<bsl::var::String>(
                            change_imgurls[pic_idx].c_str());
                pic_array[pic_idx] = p_resource_pool->create<bsl::var::Dict>(pic_dict);
            }
            CDEBUG_LOG("adv[%lu] ori self image[%s]", adv_data.idea_id, json_dict["pictures"][0]["image"].c_str());
            json_dict["pictures"] = p_resource_pool->create<bsl::var::Array>(pic_array);
            CDEBUG_LOG("adv[%lu] changed image[%s]", adv_data.idea_id, json_dict["pictures"][0]["image"].c_str());
            CDEBUG_LOG("adv[%lu] change selfimg url success", adv_data.idea_id);
        }
    }
    return 0;
}

//stage_name : adv_mt_json_process
//strategy_name : picture_strategy
int process_imageq_optimal_func(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    if (process_imageq_optimal(json_dict, p_resource_pool, adv_data) < 0) {
        CDEBUG_LOG("adv[%lu] process imageq optimal failed", adv_data.idea_id);
        adv_data.dynamic_ad = 0;
    }
	return 0;
}

//stage_name : adv_mt_json_process
//strategy_name : picture_strategy
//橱窗广告转置，实际上替换每个广告的图片url
int process_pc_window_trans_func(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    CHECK_WARNING_RETURN(NULL != q_ctx && p_resource_pool != NULL);
    CDEBUG_LOG("do pc_bes_gif_pic_dict in style process");
    ThreadData& td = TD(q_ctx);
    try {
        std::string url;
        if (bsl::HASH_EXIST == td.ideaid_image_url.get(adv_data.idea_id, &url)) {
            mt_json_pictures_debug(json_dict["pictures"], "pc window trans before replace");
            bsl::var::Array& new_pic_array = p_resource_pool->create<bsl::var::Array>();
            new_pic_array.clear();
            bsl::var::Dict& pic_dict = p_resource_pool->create<bsl::var::Dict>();
            pic_dict.clear();
            pic_dict["image"] = p_resource_pool->create<bsl::var::String>(url.c_str());
            new_pic_array[0] = pic_dict;
            json_dict["pictures"] = new_pic_array;
            mt_json_pictures_debug(json_dict["pictures"], "pc window after replace");
            //被转化的mt默认为16570
            uint32_t mt_id = BES_PC_INFORMATION_FLOW_SIGNLE;
            td.ideaid_image_mt.get(adv_data.idea_id, &mt_id);
            adv_data.mt_id = mt_id;
            CDEBUG_LOG("process_pc_window_trans_func image_url[%s] mt is [%u]", url.c_str(), adv_data.mt_id);
        } 
    } catch (const bsl::Exception &cre) {
        CWARNING_LOG("bsl except msg:%s", cre.what());
        CWARNING_LOG("bsl except stack:%s", cre.stack());
        return 0;
    } catch (const std::exception &cre) {
        CWARNING_LOG("std except msg:%s", cre.what());
        return 0;
    } catch (...) {
        CWARNING_LOG("other except");
        return 0;
    }
    return 0;
}
//stage_name : adv_mt_json_process
//strategy_name : picture_strategy 
char Pc_Bes_Gif_Pic_Dict[] = "pc_bes_gif_pic_dict";
int process_pc_bes_get_gif_func(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    CHECK_WARNING_RETURN(NULL != q_ctx && p_resource_pool != NULL);
    CDEBUG_LOG("do pc_bes_gif_pic_dict in style process");
    // ideadid为key查词表
    const feed::feedas::new_dict::z::PcBesGifPicDict::V* dict_res_ptr = NULL;
    if ((dict_res_ptr = PcBesGifPicDict::seek(adv_data.idea_id)) != NULL) {
        std::string url = dict_res_ptr->url().c_str();
        try {
            mt_json_pictures_debug(json_dict["pictures"], "before replace");
            bsl::var::Array& new_pic_array = p_resource_pool->create<bsl::var::Array>();
            new_pic_array.clear();
            bsl::var::Dict& pic_dict = p_resource_pool->create<bsl::var::Dict>();
            pic_dict.clear();
            pic_dict["image"] = p_resource_pool->create<bsl::var::String>(url.c_str());
            new_pic_array[0] = pic_dict;
            json_dict["pictures"] = new_pic_array;
            mt_json_pictures_debug(json_dict["pictures"], "after replace");
            CDEBUG_LOG("process_pc_bes_get_gif_func target_url[%s] mt is [%u]", adv_data.target_url, adv_data.mt_id);
        } catch (const bsl::Exception &cre) {
            CWARNING_LOG("bsl except msg:%s", cre.what());
            CWARNING_LOG("bsl except stack:%s", cre.stack());
            return 0;
        } catch (const std::exception &cre) {
            CWARNING_LOG("std except msg:%s", cre.what());
            return 0;
        } catch (...) {
            CWARNING_LOG("other except");
            return 0;
        }
    }
    return 0;
}

//stage_name : adv_mt_json_process
//strategy_name : video_strategy
//激励视频物料处理
int encourage_video_assemble(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    CHECK_WARNING_RETURN(q_ctx != NULL && p_resource_pool != NULL);
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    std::string no_rp_srcids = PD()->global_params_conf->video_lp_no_replace_srcids();
    for (int src_idx = 0; src_idx < aspreq_data.src_num; ++src_idx) {
        int src_id = aspreq_data.src_id[src_idx];
        if (is_src_in_config(no_rp_srcids, src_id)) {

            // 第一部分：在接入激励视频的尾帧项目中添加的返回字段
            //1.透传视频的高度
            json_dict["video_height"] =
                p_resource_pool->create<bsl::var::Int32>(adv_data.video_height);

            //2.透传视频的宽度
            json_dict["video_width"] =
                p_resource_pool->create<bsl::var::Int32>(adv_data.video_width);

            //3,透传视频的尾帧的高度
            json_dict["video_poster_height"] =
                p_resource_pool->create<bsl::var::Int32>(adv_data.video_poster_height);

            //4,透传视频的尾帧的高度
            json_dict["video_poster_width"] =
                p_resource_pool->create<bsl::var::Int32>(adv_data.video_poster_width);

            CDEBUG_LOG("video_height[%u], video_width[%u], video_poster_height[%u],"
                "video_poster_width[%u], mt[%u]",
                adv_data.video_height,
                adv_data.video_width,
                adv_data.video_poster_height,
                adv_data.video_poster_width,
                adv_data.mt_id);


            // 第二部分：对接vungle的时候，按照需求新加字段，add by hengleike
            if (g_switches_on(return_reward_video_vungle_fields)) {
                //1.透传视频的文件大小，跟afd的接口是video_size，与子文确认修改为video_file_size
                json_dict["video_file_size"] =
                    p_resource_pool->create<bsl::var::Int32>(adv_data.video_file_size);

                //2.透传视频的比特率,PM确定是写固定的数值,原生检索还没有这个数据来源
                std::string video_bitrate = "520";
                json_dict["video_bitrate"] =
                    p_resource_pool->create<bsl::var::String>(video_bitrate.c_str());

                //3.透传视频的编码,pm确定是写固定的数值，原生检索还没有这个数据来源
                std::string video_encoding = "h.262";
                json_dict["video_encoding"] =
                    p_resource_pool->create<bsl::var::String>(video_encoding.c_str());

                CDEBUG_LOG("post_process video_file_size[%u],video_bitrate[%s],video_encoding[%s],",
                    adv_data.video_file_size,
                    video_bitrate.c_str(),
                    video_encoding.c_str());
            } // if (g_switches_on(return_reward_video_vungle_fields)) end

        } // if (is_src_in_config(no_rp_srcids, src_id)) end
    } // for end
    return 0;
}

//stage_name : adv_mt_json_process
//strategy_name : video_strategy
//视频（669）增加多模板浮层卡片
char DOWNLOAD_TEMPLATE_ANDROID_FLAOTING_CARD_DICT[] = "download_template_android_floating_card";
char DOWNLOAD_TEMPLATE_IOS_FLAOTING_CARD_DICT[] = "download_template_ios_floating_card";
char RETAILERS_TEMPLATE_FLAOTING_CARD_DICT[] = "retailers_template_floating_card";
char FLAOTING_BUTTON_TEXT_DICT[] = "floating_card_button_text";
int video_add_multiple_template_floating_card(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    CHECK_WARNING_RETURN(q_ctx != NULL && p_resource_pool != NULL);
    ThreadData& td = TD(q_ctx);
    uint32_t mt_id = adv_data.mt_id;
    uint32_t floating_type = COMMON_TEMPLATE_FLOATING_CARD;
    if (g_switches_on(enable_add_download_template_floating_card)) {
        std::string download_template_floating_card_mtids = "";
        if (params->has_download_template_floating_card_mtids()) {
            download_template_floating_card_mtids = params->download_template_floating_card_mtids().c_str();
        }
        // 1 判断 是否命中了下载模板
        if (is_mt_in_config(download_template_floating_card_mtids,mt_id)) {
            CDEBUG_LOG("the mt id is[%u] hit download template", adv_data.mt_id);
            uint32_t os_type = td.aspreq_data.os_id;
            if (os_type == MOB_OS_ID_ANDROID) {
                CDEBUG_LOG("the idea_id [%lu] hit the os type is[%d]", adv_data.idea_id, os_type);
                const feed::feedas::new_dict::z::DownloadTemplateAndroidFloatingCard::V* download_template_android_floating_card_res_ptr = NULL;
                if ((download_template_android_floating_card_res_ptr = DownloadTemplateAndroidFloatingCard::seek(adv_data.idea_id)) != NULL) {
                    CDEBUG_LOG("anroid download template floating card execute");
                    try {
                        std::string floating_popularity_count = download_template_android_floating_card_res_ptr->floating_popularity_count().c_str();
                        std::string floating_icon = json_dict["user_portrait"].c_str();
                        if (floating_popularity_count.empty() || floating_icon.empty()) {
                            CDEBUG_LOG("the idea_id[%lu] downgrade from android download template to common template and floating icon=[%s],floating_popularity_count=[%s]", adv_data.idea_id,floating_icon.c_str(),floating_popularity_count.c_str());
                        } else {
                            floating_type = DOWNLOAD_TEMPLATE_FLOATING_CARD;
                            json_dict["floating_popularity_count"] = p_resource_pool->create<bsl::var::String>(floating_popularity_count.c_str());
                            json_dict["floating_icon"] = p_resource_pool->create<bsl::var::String>(floating_icon.c_str());
                            double android_floating_score_threshold = MAX_SCORE_THRESHOLD;
                            if (params->has_android_floating_score_threshold()) {
                                 android_floating_score_threshold = params->android_floating_score_threshold();
                            }
                            double floating_score = download_template_android_floating_card_res_ptr->floating_score();
                            if (floating_score >= android_floating_score_threshold) {
                                json_dict["floating_score"] = p_resource_pool->create<bsl::var::Double>(floating_score);
                                CDEBUG_LOG("the idea_id[%lu] anroid floating score[%.2f] is display and icon=[%s],floating_popularity_count=[%s]", adv_data.idea_id, floating_score,floating_icon.c_str(),floating_popularity_count.c_str());
                            } else {
                                CDEBUG_LOG("the idea_id[%lu] anroid floating score[%.2f] is lower and not display and icon=[%s],floating_popularity_count=[%s]", adv_data.idea_id,floating_score,floating_icon.c_str(),floating_popularity_count.c_str());
                            }
                        }
                    
                    } catch (...) {
                        CWARNING_LOG("change json dict  add andorid downloadload template info failed idea_id[%lu]", adv_data.idea_id);
                    }
                } else {
                    CDEBUG_LOG("idea_id[%lu] not hit android download template", adv_data.idea_id);
                }
    
            }
            if (os_type == MOB_OS_ID_IPHONE ) {
                CDEBUG_LOG("the idea_id [%lu] hit the os type is[%d] ", adv_data.idea_id,os_type);
                const feed::feedas::new_dict::z::DownloadTemplateIOSFloatingCard::V* download_template_ios_floating_card_res_ptr = NULL;
                if ((download_template_ios_floating_card_res_ptr = DownloadTemplateIOSFloatingCard::seek(adv_data.idea_id)) != NULL) {
                    CDEBUG_LOG("ios download template floating card execute");
                    try {
                        std::string floating_popularity_count = download_template_ios_floating_card_res_ptr->floating_popularity_count().c_str();
                        std::string floating_icon = json_dict["user_portrait"].c_str();
                        if (floating_popularity_count.empty() || floating_icon.empty()) {
                            CDEBUG_LOG("the idea_id[%lu] downgrade from ios download template to common template and icon=[%s],floating_popularity_count=[%s]", adv_data.idea_id,floating_icon.c_str(),floating_popularity_count.c_str());
                        
                        } else {
                            floating_type = DOWNLOAD_TEMPLATE_FLOATING_CARD;
                            json_dict["floating_popularity_count"] = p_resource_pool->create<bsl::var::String>(floating_popularity_count.c_str());
                            json_dict["floating_icon"] = p_resource_pool->create<bsl::var::String>(floating_icon.c_str());
                            std::string floating_rank = download_template_ios_floating_card_res_ptr->floating_rank().c_str();
                            int is_display_rank = 0;
                            if (!floating_rank.empty()) {
                                is_display_rank = 1;
                                json_dict["floating_rank"] =  p_resource_pool->create<bsl::var::String>(floating_rank.c_str());
                                CDEBUG_LOG("the idea_id[%lu] ios floating rank[%s] is display and icon=[%s],floating_popularity_count=[%s]", adv_data.idea_id, floating_rank.c_str(),floating_icon.c_str(),floating_popularity_count.c_str());
        
                            } 
                            if (is_display_rank == 0) {
                                double ios_floating_score_threshold = MAX_SCORE_THRESHOLD;
                                if (params->has_ios_floating_score_threshold()) {
                                    ios_floating_score_threshold = params->ios_floating_score_threshold();
                                }
                                double floating_score = download_template_ios_floating_card_res_ptr->floating_score();
                                if (floating_score >= ios_floating_score_threshold) {
                                    json_dict["floating_score"] =  p_resource_pool->create<bsl::var::Double>(floating_score);
                                    CDEBUG_LOG("the idea_id[%lu] ios floating score[%.2f] is display and icon=[%s],floating_popularity_count=[%s]", adv_data.idea_id,floating_score,floating_icon.c_str(),floating_popularity_count.c_str());
                                } else {
                                    CDEBUG_LOG("the idea_id[%lu] ios floating score[%.2f] is lower and not display and icon=[%s],floating_popularity_count=[%s]", adv_data.idea_id,floating_score,floating_icon.c_str(),floating_popularity_count.c_str());
                                }
                            }
                        }
                        
                    } catch (...) {
                        CWARNING_LOG("change json dict add ios downloadload template info failed idea_id[%lu]", adv_data.idea_id);
                    }
                } else {
                    CDEBUG_LOG("idea_id[%lu] not hit ios download template", adv_data.idea_id);
                }
            }
        }
        
    }
    if (g_switches_on(enable_add_retailers_template_floating_card)) {
        // 2 判断是否命中了二类电商的创意
        const feed::feedas::new_dict::z::RetailersTemplateFloatingCard::V* retailers_template_floating_card_res_ptr = NULL;
        if ((retailers_template_floating_card_res_ptr = RetailersTemplateFloatingCard::seek(adv_data.idea_id)) != NULL) {
            CDEBUG_LOG("the idea_id id is[%lu] hit retailers template", adv_data.idea_id);
            try {
                std::string goods_title = retailers_template_floating_card_res_ptr->goods_title().c_str();
                std::string goods_pictures = retailers_template_floating_card_res_ptr->goods_pictures().c_str();
                std::string goods_floating_price = retailers_template_floating_card_res_ptr->goods_price().c_str();
                std::string goods_floating_origin_price = retailers_template_floating_card_res_ptr->goods_origin_price().c_str();
                std::string goods_tags = retailers_template_floating_card_res_ptr->goods_tags().c_str();
                if ((goods_title.empty() || goods_pictures.empty()) || (goods_floating_price.empty() && goods_tags.empty())) {
                     CDEBUG_LOG("the idea_id[%lu] downgrade from retailers template to common template and title=[%s],icon=[%s],price=[%s],tags=[%s]", adv_data.idea_id,goods_title.c_str(),goods_pictures.c_str(),goods_floating_price.c_str(),goods_tags.c_str());
                } else {
                    floating_type = RETAILERS_TEMPLATE_FLOATING_CARD;
                    json_dict["floating_title"] = p_resource_pool->create<bsl::var::String>(goods_title.c_str());
                    json_dict["floating_icon"] = p_resource_pool->create<bsl::var::String>(goods_pictures.c_str());
                    if (!goods_floating_price.empty()) {
                        json_dict["floating_price"] = p_resource_pool->create<bsl::var::String>(goods_floating_price.c_str());
                        CDEBUG_LOG("the idea_id[%lu] display retailers template and tilte=[%s],icon=[%s],price=[%s]",adv_data.idea_id,goods_title.c_str(),goods_pictures.c_str(),goods_floating_price.c_str());
                    }
                    if (!goods_floating_origin_price.empty() && !goods_floating_price.empty() ) {
                        json_dict["floating_origin_price"] = p_resource_pool->create<bsl::var::String>(goods_floating_origin_price.c_str());
                        CDEBUG_LOG("the idea_id[%lu] display retailers template and tilte=[%s],icon=[%s],price=[%s],origin_price=[%s]",adv_data.idea_id,goods_title.c_str(),goods_pictures.c_str(),goods_floating_price.c_str(),goods_floating_origin_price.c_str());
                    }
                    if (!goods_tags.empty()) {
                        base::StringSplitter goods_tag_iter(goods_tags.c_str(), '##');
                        std::vector<std::string> temp_tag_vector;
                        while (goods_tag_iter) {
                            std::string tag(goods_tag_iter.field(), goods_tag_iter.length());
                            temp_tag_vector.push_back(tag);
                            ++goods_tag_iter;
                        }
                        bsl::var::Array& goods_tag_array =  p_resource_pool->create<bsl::var::Array>();
                        for (int index =0; index < temp_tag_vector.size(); index ++) {
                            bsl::var::Dict& goods_tag_dict =  p_resource_pool->create<bsl::var::Dict>();
                            goods_tag_dict["name"] =  p_resource_pool->create<bsl::var::String>(temp_tag_vector[index].c_str());
                            goods_tag_array[index] =  p_resource_pool->create<bsl::var::Dict>(goods_tag_dict);
                        }
                        json_dict["floating_taglist"] =  p_resource_pool->create<bsl::var::Array>(goods_tag_array);
                        CDEBUG_LOG("the idea_id[%lu] display retailers template and tilte=[%s],icon=[%s],price=[%s],origin_price=[%s],tag_list=[%s]",adv_data.idea_id,goods_title.c_str(),goods_pictures.c_str(),goods_floating_price.c_str(),goods_floating_origin_price.c_str(),goods_tags.c_str());
                    }
                }
                
            } catch (...) {
                CWARNING_LOG("change json dict add retailers template info failed idea_id[%lu]", adv_data.idea_id);
            }
        } else {
            CDEBUG_LOG("idea_id[%lu] not hit retailers template", adv_data.idea_id);
        }
    }

    if (g_switches_on(enable_add_common_template_floating_card) && floating_type == COMMON_TEMPLATE_FLOATING_CARD) {
        // 3 如果前两种模板都没命中，则展示普通模板 
        // 3.1 对于程序化创意，key = ideaid+elementid+cisd
        // 3.2 对于非程序化创意，key = idea_id
        std::string key;
        uint64_t idea_id = adv_data.idea_id;
        std::string str_idea_id;
        anytype_to_string(idea_id,str_idea_id);
        if (adv_data.is_program_idea) {
            int size = adv_data.pic_csid64.size();
            CDEBUG_LOG("the pic csid size is [%d]", size);
            CDEBUG_LOG("the program tile id  is [%d]", adv_data.program_title_id);
            if (size >0) {
                uint64_t  pic_csid = adv_data.pic_csid64[0];
                uint64_t program_title_id =  adv_data.program_title_id;
                std::string str_program_title_id;
                std::string str_pic_csid;
                anytype_to_string(program_title_id,str_program_title_id);
                anytype_to_string(pic_csid,str_pic_csid);
                key = str_idea_id + "#" + str_program_title_id + "#" + str_pic_csid;
                CDEBUG_LOG("the program idea key is[%s]", key.c_str());
            }
        } else {
            key = str_idea_id;
        }
        if (key.empty()) {
            CDEBUG_LOG("the common dict key is empty ,idea_id=[%lu]", adv_data.idea_id);
        } else {
            //先做图片的兜底逻辑，如果命中词表，则替换。
            if (adv_data.mt_id == SB_WAP_BIG_PIC_VIDEO_STYLENO || 
            adv_data.mt_id == APP_DOWNLOAD_BIG_PIC_VIDEO_STYLENO) {
                if (!json_dict["poster"].is_null()) {
                    json_dict["floating_icon"] = json_dict["poster"];
                    CDEBUG_LOG("the common template mt_id =[%u] hit default floating icon =[%s]", 
                        adv_data.mt_id,json_dict["floating_icon"].c_str());
                }

            }
            if (adv_data.mt_id == SB_ERECT_VIDEO_SYTLENO || 
            adv_data.mt_id == SB_ERECT_VIDEO_DOWNLOAD_STYLENO) {
                if (!json_dict["horizontalCover"].is_null()) {
                    json_dict["floating_icon"] = json_dict["horizontalCover"];
                    CDEBUG_LOG("the common template mt_id =[%u] hit default floating icon =[%s]", 
                        adv_data.mt_id,json_dict["floating_icon"].c_str());
                }
            }
            CDEBUG_LOG("the common dict key is [%s]", key.c_str());
            deal_common_template_floating_card(q_ctx,json_dict,p_resource_pool,adv_data,key);
        }
    }

    if (g_switches_on(enable_floating_card_button_text)) {
        // 4 对所有模板处理按钮文案,命中词表，替换按钮文案，否则用兜底的文案
        const feed::feedas::new_dict::z::FloatingCardButtonText::V* floating_card_button_text_res_ptr = NULL;
        if ((floating_card_button_text_res_ptr = FloatingCardButtonText::seek(adv_data.idea_id)) != NULL) {
                CDEBUG_LOG("floating button text execute");
                try {
                    std::string floating_button = floating_card_button_text_res_ptr->floating_button_text().c_str();
                    std::string button = select_floating_button(floating_button);
                    if (!button.empty()) {
                        json_dict["floating_button"] = p_resource_pool->create<bsl::var::String>(button.c_str());
                        CDEBUG_LOG("idea_id[%lu] hit floating button and button text=[%s]", 
                            adv_data.idea_id,json_dict["floating_button"].c_str());
                    }
                } catch (...) {
                    CWARNING_LOG("change json dict add floating button info failed idea_id[%lu]", adv_data.idea_id);
                }
        } else {
            CDEBUG_LOG("idea_id[%lu] not hit floating button text", adv_data.idea_id);
        }

    }
    // 在最终的物料里面增加 floaitng_type 字段
    json_dict["floating_type"] = p_resource_pool->create<bsl::var::Int32>(floating_type);
    CDEBUG_LOG("the idea_id[%lu] finally float type is [%d]", adv_data.idea_id,floating_type);
    return 0;
}

//stage_name : adv_mt_json_process
//strategy_name : video_strategy
//好看视频669 topview开屏广告增加背景图
char TOPVIEW_HORIZONTAL_POSTER_TRADE_MAP_IMAGE[] = "topview_trade_map_poster_dict";
int topview_add_horizontal_poster(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    CHECK_WARNING_RETURN(q_ctx != NULL && p_resource_pool != NULL);
    CDEBUG_LOG("topview_add_horizontal_poster execute");
    const feed::feedas::new_dict::z::TopviewTradeMapPoster::V* topview_trade_map_poster_ptr = NULL;
    uint32_t default_trade = 0;
    if ((topview_trade_map_poster_ptr = TopviewTradeMapPoster::seek(adv_data.meg_trade1)) != NULL ||
        (topview_trade_map_poster_ptr = TopviewTradeMapPoster::seek(default_trade)) != NULL) {
        try {
            json_dict["horizontal_background"] = p_resource_pool->create<bsl::var::String>(topview_trade_map_poster_ptr->image_url().c_str());
	    CDEBUG_LOG("idea_id[%lu] hit topview poster image url=[%s]", 
                adv_data.idea_id, json_dict["horizontal_background"].c_str());
        } catch (...) {
            CWARNING_LOG("add topview image url info failed idea_id[%lu]", adv_data.idea_id);
        }
    } 
    return 0;
}

//stage_name : adv_mt_json_process
//strategy_name : video_strategy
//下载前置
extern char VIDEO_DOWNLOAD_PREPOSE_INFOS_DICT[];
int video_download_prepose(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    if (!g_switches_on(enable_video_download_prepose)) {
        return 0;
    }
    CHECK_WARNING_RETURN(q_ctx != NULL && p_resource_pool != NULL);
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    uint32_t os_type = td.aspreq_data.os_id;
    if (os_type != MOB_OS_ID_ANDROID) {
        CDEBUG_LOG("the os type is[%u] not hit", os_type);
        return 0;
    }
    uint32_t mt_id = adv_data.mt_id;
    std::string video_download_prepose_mtids = PD()->global_params_conf->video_download_prepose_mtids();
    if (mt_id <= 0 || ! is_mt_in_config(video_download_prepose_mtids,mt_id)) {
        CDEBUG_LOG("the mt id is[%u] not hit", adv_data.mt_id);
        return 0;
    }
    int flag = 0;
    std::string video_download_prepose_srcids = PD()->global_params_conf->video_download_prepose_srcids();
    for (int src_idx = 0; src_idx < aspreq_data.src_num; ++src_idx) {
        int src_id = aspreq_data.src_id[src_idx];
        if (is_src_in_config(video_download_prepose_srcids, src_id)) {
            flag = 1;
            break;
        } else {
            CDEBUG_LOG("the src id is[%d] not hit", src_id);
            continue;
        }
    }
    if (flag == 0) {
        return 0;
    }
    const feed::feedas::new_dict::z::VideoDownloadPreposeInfo::V* video_download_prepose_res_ptr = NULL;
    if ((video_download_prepose_res_ptr = VideoDownloadPreposeInfo::seek(adv_data.idea_id)) != NULL) {
        CDEBUG_LOG("video download prepose execute");
        try {
            json_dict["download_url"] = p_resource_pool->create<bsl::var::String>(video_download_prepose_res_ptr->download_url().c_str());
            json_dict["apk_name"] = p_resource_pool->create<bsl::var::String>(video_download_prepose_res_ptr->apk_name().c_str());
            CDEBUG_LOG("video_download_prepose_dict idea_id[%lu],mt_id=[%u],download_url[%s],apk_name[%s]",
                        adv_data.idea_id, adv_data.mt_id,json_dict["download_url"].c_str(), json_dict["apk_name"].c_str());

        } catch (...) {
            CWARNING_LOG("change json dict  add download prepose info failed");
            return -1;
        }
    } else {
        CDEBUG_LOG("video_download_prepose idea_id[%lu] not hit", adv_data.idea_id);
    }
    return 0;
}

//stage_name : adv_mt_json_process
//strategy_name : video_strategy
//视频质量增强
int dynamic_video_url_change(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    return 0;
}

//stage_name : adv_mt_json_process
//strategy_name : video_strategy
// 竖版视频封面图替换
// // 竖版视频样式在545上出横版封面
// // 程序化创意物料在之前准备完
char CHA_KAN_XIANG_QING_ENC[] = "%b2%e9%bf%b4%cf%ea%c7%e9";
char LI_JI_XIA_ZAI_ENC[] = "%c1%a2%bc%b4%cf%c2%d4%d8";
char V2H_PLAYER_HEIGHT_CLIP_RATIO_DICT[] = "v2h_player_height_clip_ratio";
int video_adv_poster_replace(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    if (!g_switches_on(add_heng_pic_to_videomt)) {
        return 0;
    }
    CHECK_WARNING_RETURN(q_ctx != NULL && p_resource_pool != NULL);
    // v2h pic auto, check bottom pic & cover pic, reuse secret delivery strategy
    ThreadData& td = TD(q_ctx);
    if (params && (adv_data.poster_replace_type == VERTI_VIDEO_VERTI_TO_HORI_AUTO ||
            (td.program_poster_replace_type == VERTICAL_VIDEO_V2H_AUTO && !g_switches_on(fix_v2h_prog_auto)))) {
        // 如果是自动且竖版封面来自huitu，处理失败
        std::string auto_pic_url = json_dict["poster"].c_str();
        if (params->has_huitu_base_url() 
            && auto_pic_url.find(params->huitu_base_url()) != string::npos 
            && !adv_data.vertical_video_horizon_media_mingshi) {
            adv_data.is_json_invalid = true;
            CWARNING_LOG("enable_auto_v2h_pic synthesis fail, poster [%s] from huitu", json_dict["poster"].c_str());
            return -1;         
        }
        if (params->has_v2h_pic_auto_base_url() && params->has_v2h_title_trunc_length() && 
                (g_switches_on(enable_auto_v2h_pic) || g_switches_on(enable_auto_v2h_pic_prog)) &&
                !json_dict["poster"].is_null()) {
            int src_id = adv_data.src_id;
            const MtInfoDesc* mt_info_desc = PD()->get_src_mt_info_desc(src_id, adv_data.mt_id);
            if (!mt_info_desc || !mt_info_desc->has_bottom_template() ||
                    !mt_info_desc->has_cover_template() || !mt_info_desc->has_cover_tag() ||
                    !mt_info_desc->has_width_heigth_ratio() || !mt_info_desc->has_right_margin_ratio()) {
                return -1;
            }
            std::string auto_pic_button;
            if (adv_data.mt_id == SB_ERECT_VIDEO_DOWNLOAD_STYLENO) {
                auto_pic_button = LI_JI_XIA_ZAI_ENC;
            } else {
                auto_pic_button = CHA_KAN_XIANG_QING_ENC;
            }
            std::string bottom_template = mt_info_desc->bottom_template();
            std::string cover_template = mt_info_desc->cover_template();
            uint32_t cover_tag = mt_info_desc->cover_tag();
            float width_heigth_ratio = mt_info_desc->width_heigth_ratio();
            float right_margin_ratio = mt_info_desc->right_margin_ratio();
            std::string base_url = params->v2h_pic_auto_base_url();
            int trunc_length = params->v2h_title_trunc_length();
            std::string pic_title = adv_data.title;
            std::string pic_brand = adv_data.brand;
            bool equal_to_action_success = false; 
            if (g_switches_on(enable_v2h_auto_pic_use_material) 
                && !equal_to_action_success && !json_dict["videoButton"].is_null() 
                && std::string(json_dict["videoButton"].c_str()).length()) {
                std::string video_button = json_dict["videoButton"].c_str();
                char button_encode[NORMAL_BUFFER_LEN] = {0};
                if (im_url_encode(button_encode, sizeof(button_encode), video_button.c_str())) {
                    auto_pic_button.assign(button_encode);
                    CDEBUG_LOG("adv[%lu] use material button", adv_data.idea_id);
                }
            }
            if (g_switches_on(enable_v2h_auto_pic_use_material) &&
                    !json_dict["videoText1"].is_null() &&
                    std::string(json_dict["videoText1"].c_str()).length()) {
                pic_brand.assign(json_dict["videoText1"].c_str());
                CDEBUG_LOG("adv[%lu] use material brand", adv_data.idea_id);
            }
            if (g_switches_on(enable_v2h_auto_pic_use_material) &&
                    !json_dict["videoText2"].is_null() &&
                    std::string(json_dict["videoText2"].c_str()).length()) {
                pic_title.assign(json_dict["videoText2"].c_str());
                CDEBUG_LOG("adv[%lu] use material title[%s]", adv_data.idea_id, pic_title.c_str());
            } else if (gbk_str_length(pic_title) > trunc_length) {
                pic_title.assign(extract_title(pic_title, trunc_length));
                CDEBUG_LOG("adv[%lu] use extract title[%s]", adv_data.idea_id, pic_title.c_str());
            }
            std::string auto_bottom_url = genetrate_v2h_auto_pic(
                    base_url,
                    pic_title,
                    pic_brand,
                    auto_pic_button,
                    bottom_template,
                    auto_pic_url,
                    trunc_length);
            std::string auto_cover_url;        
            // 明投部分横版封面用用户提供的
            if (adv_data.vertical_video_horizon_media_mingshi
                && !json_dict["horizontalCover"].is_null()) {
                auto_cover_url = json_dict["horizontalCover"].to_string().c_str();
                // 如果是自提且竖版封面来自huitu，清空底图，走一期高斯模糊逻辑
                if (params->has_huitu_base_url() 
                    && auto_pic_url.find(params->huitu_base_url()) != string::npos) {
                    CWARNING_LOG("mingshi adv enable_auto_v2h_pic synthesis fail, poster [%s] from huitu", 
                            json_dict["poster"].c_str());
                    auto_bottom_url.clear();         
                }
            } else {
                auto_cover_url = genetrate_v2h_auto_pic(
                        base_url,
                        pic_title,
                        pic_brand,
                        auto_pic_button,
                        cover_template,
                        auto_pic_url,
                        trunc_length);
            }
            adv_data.bottom_pic = auto_bottom_url;
            adv_data.cover_tag = cover_tag;
            adv_data.width_heigth_ratio = width_heigth_ratio;
            adv_data.right_margin_ratio = right_margin_ratio;
            if (!json_dict["pictures"].is_null() && json_dict["pictures"].size() > 0) {
                if (!json_dict["pictures"][0]["image"].is_null()) {
                    CDEBUG_LOG("old poster url is [%s]", json_dict["pictures"][0]["image"].c_str());
                    adv_data.poster_ext_url = auto_cover_url;
                    json_dict["pictures"][0]["image"] = p_resource_pool->create<bsl::var::String>(adv_data.poster_ext_url.c_str());
                    CDEBUG_LOG("poster ext replace success [%s]", json_dict["pictures"][0]["image"].c_str());
                }
            }
            CDEBUG_LOG("adv[%lu] v2h pic auto replace success", adv_data.idea_id);
        }
    }

    // dpa二期商品库，为了保持逻辑一致，从bs透传的json获取底图、封面，保存到adv_data
    if (adv_data.is_pa_prod_vv2h 
        && !json_dict["bottomPicture"].is_null()
        && !json_dict["horizontalCover"].is_null()) {
        int src_id = adv_data.src_id;
        const MtInfoDesc* mt_info_desc = PD()->get_src_mt_info_desc(src_id, adv_data.mt_id);
        if (!mt_info_desc || !mt_info_desc->has_cover_tag() ||
                !mt_info_desc->has_width_heigth_ratio() || !mt_info_desc->has_right_margin_ratio()) {
            return -1;
        }
        adv_data.cover_tag = mt_info_desc->cover_tag();
        adv_data.width_heigth_ratio = mt_info_desc->width_heigth_ratio();
        adv_data.right_margin_ratio = mt_info_desc->right_margin_ratio();
        adv_data.bottom_pic = json_dict["bottomPicture"].to_string().c_str();
        adv_data.poster_ext_url =  json_dict["horizontalCover"].to_string().c_str();  
        if (!json_dict["pictures"].is_null() && json_dict["pictures"].size() > 0) {
            if (!json_dict["pictures"][0]["image"].is_null()) {
                CDEBUG_LOG("old poster url is [%s]", json_dict["pictures"][0]["image"].c_str());
                json_dict["pictures"][0]["image"] = p_resource_pool->create<bsl::var::String>(adv_data.poster_ext_url.c_str());
                CDEBUG_LOG("dpa poster ext replace success [%s]", json_dict["pictures"][0]["image"].c_str());
            }
        }     
    }

    // ---二期暗投---
    // 有底图，是二期暗投
    if (!adv_data.bottom_pic.empty()) {
        json_dict["bottomPicture"] = p_resource_pool->create<bsl::var::String>(adv_data.bottom_pic.c_str());
        json_dict["coverShadowSwitch"] = p_resource_pool->create<bsl::var::Int32>(adv_data.cover_tag);
        json_dict["playerWidthRatio"] = p_resource_pool->create<bsl::var::Double>(adv_data.width_heigth_ratio);
        json_dict["rightMarginRatio"] = p_resource_pool->create<bsl::var::Double>(adv_data.right_margin_ratio);
        CDEBUG_LOG("bottomPicture[%s] coverShadowSwitch[%d] playerWidthHeigthRatio[%f] rightMarginRatio[%f]",
                json_dict["bottomPicture"].c_str(),
                json_dict["coverShadowSwitch"].to_int32(),
                json_dict["playerWidthRatio"].to_double(),
                json_dict["rightMarginRatio"].to_double());
        // 新增播放器上下裁剪比例
        if (params && params->has_default_player_height_clipping_ratio()) {
            try { 
                double player_height_clipping_ratio = params->default_player_height_clipping_ratio();
                const feed::feedas::new_dict::z::V2hPlayerHeightClipRatioDict::V* v2h_player_height_clip_ratio_ptr = NULL;
                if (!json_dict["videoid"].is_null()) {
                    uint64_t video_id = boost::lexical_cast<uint64_t>(
                        std::string(json_dict["videoid"].to_string().c_str()));
                    if ((v2h_player_height_clip_ratio_ptr = V2hPlayerHeightClipRatioDict::seek(video_id)) != NULL) {
                        player_height_clipping_ratio = v2h_player_height_clip_ratio_ptr->player_height_clipping_ratio();
                        CDEBUG_LOG("find videoid[%s] in dict, player_height_clipping_ratio[%f]", 
                            json_dict["videoid"].c_str(), player_height_clipping_ratio);
                    } 
                }
                json_dict["player_height_clipping_ratio"] = 
                    p_resource_pool->create<bsl::var::Double>(player_height_clipping_ratio);
                CDEBUG_LOG("add_player_height_ratio player_height_clipping_ratio[%f]", 
                    json_dict["player_height_clipping_ratio"].to_double());
            }  catch (...) {
                CWARNING_LOG("convert adv[%lu] videoid to int failed", adv_data.idea_id);
            }
        }
        //只为打印日志，后续删除
        int src_id = adv_data.src_id;
        std::string prog_verti_video_frame_trans_srcids = "";
        if (PD()->global_params_conf->has_prog_verti_video_frame_trans_srcids()) {
            prog_verti_video_frame_trans_srcids = PD()->global_params_conf->prog_verti_video_frame_trans_srcids();
        }
        //if is_prog_adv, no need do this
        if (g_switches_on(enable_prog_video_poster_ext) 
                && adv_data.is_program_idea 
                && is_src_in_config(prog_verti_video_frame_trans_srcids, src_id)
                && is_vertical_video_mt(adv_data.mt_id)) {
            CDEBUG_LOG("program vertical video adv[%lu] json_dict add bottomPicture[%s] "
                    "coverShadowSwitch[%d] playerWidthHeigthRatio[%f] rightMarginRatio[%f]", adv_data.idea_id,
                    json_dict["bottomPicture"].c_str(),
                    json_dict["coverShadowSwitch"].to_int32(),
                    json_dict["playerWidthRatio"].to_double(),
                    json_dict["rightMarginRatio"].to_double());    
        }
    }
    
    const std::string poster_verti_to_hori_blacklist_srcids = 
            PD()->global_params_conf->poster_verti_to_hori_blacklist_srcids();
    // 是二期暗投则跳过明投
    // 在竖转横封面图替换的黑名单则跳过
    // ---明示逻辑---
    if (g_switches_on(add_heng_pic_video_mingtou) 
            && adv_data.bottom_pic.empty()
            && !is_src_in_config(poster_verti_to_hori_blacklist_srcids, adv_data.src_id)) {
        // 对于特定place_id（如好看大屏模式）跳过竖转横封面图替换
        const std::string verti2square_placeid_blacklist = 
            PD()->global_params_conf->verti2square_placeid_blacklist();
        aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
        if (is_string_in_config(verti2square_placeid_blacklist, aspreq_data.place_id)) {
            CDEBUG_LOG("place_id[%s] skip verti2hori", aspreq_data.place_id);
            return 0;
        }

        // 横版封面图使用horizontalCover字段
        if (adv_data.vertical_video_horizon_media_mingshi) {
            if (json_dict["horizontalCover"].is_null() ||
                !json_dict["horizontalCover"].is_string() ||
                json_dict["horizontalCover"].c_str_len() == 0) {
                CWARNING_LOG("adv[%lu] vertical_video_horizon_media_mingshi invalid json", adv_data.idea_id);
                return -1;
            }
            // 图片物料替换
            std::string heng_pic(json_dict["horizontalCover"].c_str());
            if (!json_dict["pictures"].is_null() && json_dict["pictures"].size() > 0) {
                if (!json_dict["pictures"][0]["image"].is_null()) {
                    CDEBUG_LOG("vertical_video_horizon_media_mingshi old poster url is [%s]",
                        json_dict["pictures"][0]["image"].c_str());
                    json_dict["pictures"][0]["image"] = p_resource_pool->create<bsl::var::String>(heng_pic.c_str());
                    CDEBUG_LOG("vertical_video_horizon_media_mingshi replace success pic[0] is [%s]",
                        json_dict["pictures"][0]["image"].c_str());
                }
            }
            return 0;
        }
    }
    // 二期暗投也走以下逻辑：
    // ---原有暗投逻辑---
    // 保证命中了指定的src和mt
    // 同时保证了在之前取到横图物料
    if (adv_data.poster_ext_csid == 0) {
        CDEBUG_LOG("adv[%lu] dont need poster_ext replace", adv_data.idea_id);
        return 0;
    }
    // 图片替换 (与render确认，替换该list第0个图片）
    if (!json_dict["pictures"].is_null() && json_dict["pictures"].size() > 0) {
        if (!json_dict["pictures"][0]["image"].is_null()) {
            CDEBUG_LOG("old poster url is [%s]", json_dict["pictures"][0]["image"].c_str());
            json_dict["pictures"][0]["image"] = p_resource_pool->create<bsl::var::String>(adv_data.poster_ext_url.c_str());
            CDEBUG_LOG("poster ext replace success [%s]", json_dict["pictures"][0]["image"].c_str());
        }
    }
    // 如果过滤开关关了 或者不是闪投、电商店铺广告，签名更新
    if (adv_data.pic_csid64.size() > 0) {
        adv_data.pic_csid64[0] = adv_data.poster_ext_csid;
        CDEBUG_LOG("pic_csid64[0] change to [%lu]", adv_data.pic_csid64[0]);
    }
    return 0;
}

char RETAILERS_DICT[] = "retailers_dict";
int jude_retailers_template(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    CHECK_WARNING_RETURN(q_ctx != NULL && p_resource_pool != NULL);
    try {
        std::string target_url(adv_data.target_url);
        if (target_url.empty()) {
            return 0;
        }
        size_t position = target_url.find('?');
        std::string str_key = "";
        if (position != std::string::npos) {
            str_key = target_url.substr(0, position);
        } else {
            str_key = target_url;
        }
        CDEBUG_LOG("the url is =[%s]", str_key.c_str());
        uint64_t key =  get_creat_sign64(str_key.c_str());
        if (RetailersDict::seek(key) != NULL) {
            CDEBUG_LOG("adv target_url [%s] hit retailers Dict key =[%lu]", target_url.c_str(), key);
            json_dict["is_duxiaodian"] = p_resource_pool->create<bsl::var::Int32>(1);
        }
        CDEBUG_LOG("the adv is retailers and is_duxiaodian = [%d]", json_dict["is_duxiaodian"].to_int32());
    } catch(...) {
        CDEBUG_LOG("add duxiaodian flag fail");
    }
    return 0;
}

char HORIZONTAL_VIDEO_BOTTOM_PIC_DICT [] = "horizontal_video_bottom_pic_dict";
int horizontal_video_add_background_image(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    CDEBUG_LOG("enter the plugin");
    CHECK_WARNING_RETURN(q_ctx != NULL && p_resource_pool != NULL);
    int src_id = adv_data.src_id;
    const MtInfoDesc* mt_info_desc = PD()->get_src_mt_info_desc(src_id, adv_data.mt_id);
    if (!mt_info_desc || !mt_info_desc->has_bottom_template()) {
        CDEBUG_LOG("the srcid = [%u] or mt_id =[%lu] loss conf", src_id,adv_data.mt_id);
        return 0;
    }
    if (!params->has_h2v_pic_base_url() || !params->has_h2v_title_trunc_length()) {
        CDEBUG_LOG("the plugin loss params");
        return 0;
    }
    std::string base_url = params->h2v_pic_base_url();
    std::string pic_model = mt_info_desc->bottom_template();
    int trunc_length = params->h2v_title_trunc_length();
    std::string pic_url = json_dict["poster"].c_str();
    std::string title = adv_data.brand;
    std::string subtitle = "";
    const feed::feedas::new_dict::z::HorizontalVideoBottomPicDict::V* horizontal_video_bottom_pic_dict_ptr = NULL;
    if ((horizontal_video_bottom_pic_dict_ptr = HorizontalVideoBottomPicDict::seek(adv_data.idea_id)) != NULL) {
        CDEBUG_LOG("the idea_id = [%lu] hit the bottom pic dict", adv_data.idea_id);
        try {
            std::string dict_pic_url = horizontal_video_bottom_pic_dict_ptr->pic_url().c_str();
            if(!dict_pic_url.empty()) {
                pic_url = dict_pic_url;
            }
            std::string dict_title = horizontal_video_bottom_pic_dict_ptr->title().c_str();
            if (!dict_title.empty()) {
                title = dict_title;
            }
            std::string dict_subtitle = horizontal_video_bottom_pic_dict_ptr->subtitle().c_str();
            if (!dict_subtitle.empty()) {
                subtitle = dict_subtitle;
            }
        } catch (...) {
            CWARNING_LOG("get dict info fail");
            return -1;
        }
    } else {
        CDEBUG_LOG("the idea_id = [%lu] not hit the bottom pic", adv_data.idea_id);
    }
    if (pic_url.empty() || title.empty() || subtitle.empty()) {
        CWARNING_LOG("the bottom pic materieal is not ready");
        return 0;
    }
    std::string auto_bottom_url = genetrate_h2v_auto_pic(
        base_url,
        title,
        subtitle,
        pic_model,
        pic_url,
        trunc_length
    );
    if (auto_bottom_url.empty()) {
        CWARNING_LOG("genetrate the bottom pic url failed");
        return 0;
    }
    json_dict["video_background_image"] = p_resource_pool->create<bsl::var::String>(auto_bottom_url.c_str());
    CDEBUG_LOG("idea_id = [%lu] hit the video background image =[%s]", adv_data.idea_id, json_dict["video_background_image"].c_str());
    return 0;
    
}

//stage_name : adv_mt_json_process
//strategy_name : mt_transfer
//高级样式组件
int process_advanced_style(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    if (p_resource_pool == NULL) {
        return -1;
    }
    advanced_style_info style_info = adv_data.advanced_style;
    std::vector<uint32_t> plug_id_list = style_info.plug_id_list;
    size_t plug_size = plug_id_list.size();
    for (size_t i = 0; i < plug_size; i++) {
        process_plugin(json_dict, adv_data, p_resource_pool, plug_id_list[i]);
    }
    return 0;
}

int process_advanced_style_new(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    if (!(g_switches_on(advanced_style_plugin_by_thompson) && adv_data.advanced_mt_id > 0)) {
        return 0;
    }
    
    if (p_resource_pool == NULL) {
        return -1;
    }
    advanced_style_info style_info = adv_data.advanced_style;
    std::vector<uint32_t> plug_id_list = style_info.plug_id_list;
    size_t plug_size = plug_id_list.size();
    for (size_t i = 0; i < plug_size; i++) {
        process_plugin(json_dict, adv_data, p_resource_pool, plug_id_list[i]);
    }
    return 0;
}

//stage_name : adv_mt_json_process
//strategy_name : mt_transfer
//bes开屏图片裁剪
int bes_open_screen_cut(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* /*params*/) {
    CHECK_WARNING_RETURN(q_ctx != NULL && p_resource_pool != NULL);
    if (adv_data.open_screen_size_adapt_url[0] == '\0') {
        CDEBUG_LOG("ideaid[%lu] no need open screen cut", adv_data.idea_id);
        return 0;
    }
    try {
        mt_json_pictures_debug(json_dict["pictures"], "before replace");
        bsl::var::Array& new_pic_array = p_resource_pool->create<bsl::var::Array>();
        new_pic_array.clear();
        bsl::var::Dict& pic_dict = p_resource_pool->create<bsl::var::Dict>();
        pic_dict.clear();
        pic_dict["image"] = p_resource_pool->create<bsl::var::String>(
            adv_data.open_screen_size_adapt_url.c_str());
        new_pic_array[0] = pic_dict;
        json_dict["pictures"] = new_pic_array;
        mt_json_pictures_debug(json_dict["pictures"], "after replace");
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

//stage_name : adv_mt_json_process
//strategy_name : mt_transfer
//bes开屏图片实时裁剪
int bes_open_screen_cut_realtime(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    CHECK_WARNING_RETURN(q_ctx != NULL && p_resource_pool != NULL);
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    int src_id = aspreq_data.src_id[0];
    const char* tu = aspreq_data.chargelog[0].tu;
    CDEBUG_LOG("adv[%lu] mt_id[%u] bes_open_screen_cut_realtime", adv_data.idea_id, adv_data.mt_id);

    try {
        if (adv_data.ad_pic_width == 0 || adv_data.ad_pic_height == 0) {
            CWARNING_LOG("adv width or height is zero");
            return 0;
        }
        if (json_dict["pictures"].is_null() || json_dict["pictures"].size() == 0 || json_dict["pictures"][0]["image"].is_null()) {
            CWARNING_LOG("adv has no image url");
            return 0;
        }

        // 1. get params
        if (!params->has_cut_threshold_ratio() || !params->has_y_offset() || !params->has_bos_cut_suffix()) {
            CWARNING_LOG("style plugin bes_open_screen_cut_readltime miss params");
            return 0;
        }
        uint32_t cut_threshold_ratio = params->cut_threshold_ratio();
        uint32_t y_offset_cut_height = params->y_offset();
        const std::string& bos_cut_suffix = params->bos_cut_suffix();


        // 2. calculate aspect_ratio
        float req_aspect_ratio = 0.0;
        uint32_t adv_mt_id = adv_data.mt_id;
        for (size_t i = 0; i < aspreq_data.mt_group_list.size(); ++i) {
            uint32_t req_mt_id = 0;
            if (convert_to_uint32(aspreq_data.mt_group_list[i].mt_id.c_str(), &req_mt_id) != 0) {
                CWARNING_LOG("convert req_mt_id fail");
                continue;
            }
            if (adv_mt_id != req_mt_id) {
                CDEBUG_LOG("adv_mt_id[%u] req_mt_id[%u] not match", adv_mt_id, req_mt_id);
                continue;
            }
            uint32_t req_width = aspreq_data.mt_group_list[i].width;
            uint32_t req_height = aspreq_data.mt_group_list[i].height;
            if (req_height == 0) {
                CDEBUG_LOG("src_id[%u] tu[%s] req_mt_id[%u] req_height[%u] has no aspect_ratio", src_id, tu, req_mt_id, req_height);
                continue;
            }
            req_aspect_ratio = (float)(req_width) / req_height;
            CDEBUG_LOG("src_id[%u] tu[%s] req_mt_id[%u] req_width[%u] req_height[%u] req_aspect_ratio[%f]",
                                src_id, tu, req_mt_id, req_width, req_height, req_aspect_ratio);
            break;
        }
        if (req_aspect_ratio < 1e-5) {
            return 0;
        }


        // 3. calculate width, height, offset
        uint32_t candidate_width = (uint32_t)(adv_data.ad_pic_height * req_aspect_ratio);
        uint32_t candidate_height = (uint32_t)(adv_data.ad_pic_width / req_aspect_ratio);
        uint32_t x_offset = 0;
        uint32_t y_offset = 0;

        if (candidate_width < adv_data.ad_pic_width) {
            // cut width
            uint32_t cut_ratio = (uint32_t)((1.0 - adv_data.ad_pic_height * req_aspect_ratio / adv_data.ad_pic_width) * 100);
            if (cut_ratio > cut_threshold_ratio) {
                CDEBUG_LOG("width cut_ratio[%u] cut_threshold_ratio[%u]", cut_ratio, cut_threshold_ratio);
                return 0;
            }
            x_offset = (adv_data.ad_pic_width - candidate_width) / 2;
            adv_data.ad_pic_width = candidate_width;
        } else {
            // cut height
            uint32_t cut_ratio = (uint32_t)((1.0 - adv_data.ad_pic_width / req_aspect_ratio / adv_data.ad_pic_height) * 100);
            if (cut_ratio > cut_threshold_ratio) {
                CDEBUG_LOG("height cut_ratio[%u] cut_threshold_ratio[%u]", cut_ratio, cut_threshold_ratio);
                return 0;
            }
            y_offset = y_offset_cut_height;
            adv_data.ad_pic_height = candidate_height;
        }


        // 4. replace url
        mt_json_pictures_debug(json_dict["pictures"], "before replace");
        const char* ori_url = json_dict["pictures"][0]["image"].c_str();
        std::string cut_url;
        base::string_appendf(&cut_url, "%s%s,x_%u,y_%u,w_%u,h_%u",
                            ori_url, bos_cut_suffix.c_str(), x_offset, y_offset,
                            adv_data.ad_pic_width, adv_data.ad_pic_height);
        bsl::var::Array& new_pic_array = p_resource_pool->create<bsl::var::Array>();
        new_pic_array.clear();
        bsl::var::Dict& pic_dict = p_resource_pool->create<bsl::var::Dict>();
        pic_dict.clear();
        pic_dict["image"] = p_resource_pool->create<bsl::var::String>(cut_url.c_str());
        new_pic_array[0] = pic_dict;
        json_dict["pictures"] = new_pic_array;
        mt_json_pictures_debug(json_dict["pictures"], "after replace");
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

//stage_name : adv_mt_json_process
//strategy_name : mt_transfer
//bes 图片转置
int do_bes_mt_transform_func(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {

    if (!(TD(q_ctx).bes_mt_transform_need == 1 && adv_data.bes_mt_transform_candidate.size() > 0)) {
        bool pa_skip_open_screen_cut = false;
        if (g_switches_on(enable_pa_skip_open_screen_cut) && is_pa_ad_type(adv_data.ad_type)) {
            // 闪投有单独图片尺寸策略，默认跳过开屏裁剪
            pa_skip_open_screen_cut = true;

            // 闪投广告分ad_type接开屏裁剪策略
            if (g_switches_on(enable_pa_open_screen_cut_by_adtype) &&
                PD()->global_params_conf->has_pa_open_screen_cut_ad_type() &&
                is_mt_in_config(PD()->global_params_conf->pa_open_screen_cut_ad_type(), adv_data.ad_type)) {
                pa_skip_open_screen_cut = false;
                CDEBUG_LOG("adv[%lu] ad_type[%u] enable pa open screen cut", adv_data.idea_id, adv_data.ad_type);
            }
        }
        if (g_switches_on(bes_open_screen_size_adapt_v2) && !TD(q_ctx).skip_splice_open_screen && !pa_skip_open_screen_cut &&
            (adv_data.mt_id == BES_OPEN_SCREEN || adv_data.mt_id == BES_OPEN_SCREEN_DOWNLOAD)) {
            CDEBUG_LOG("adv[%lu] mt_id[%u] bes_mt_transform_candidate_size[%u]",
                            adv_data.idea_id, adv_data.mt_id, adv_data.bes_mt_transform_candidate.size());
            if (do_bes_mt_transform(q_ctx, &adv_data, json_dict, p_resource_pool, params) == -1) {
                CDEBUG_LOG("adv[%lu] mt_id[%u] do_bes_mt_transform failed, bes_open_screen_cut_realtime",
                                    adv_data.idea_id, adv_data.mt_id);
                bes_open_screen_cut_realtime(q_ctx, json_dict, p_resource_pool, adv_data, params);
            }
        }
        return 0;
    }
    CDEBUG_LOG("do_bes_mt_transform_func skip_splice_open_screen");
    do_bes_mt_transform(q_ctx, &adv_data, json_dict, p_resource_pool, params);
    return 0;
}

//stage_name : adv_mt_json_process
//strategy_name : mt_transfer
//openscreen 图片视频转置
int do_openscreen_mt_transform_func(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* /*params*/) {
    
    CHECK_WARNING_RETURN(q_ctx != NULL && p_resource_pool != NULL && !json_dict.is_null());
    if (adv_data.openscreen_mt_transform_flag == 0) {
        CDEBUG_LOG("no openscreen material need transform"); 
        return 0;
    }
    
    if (!do_openscreen_mt_transform(q_ctx, &adv_data, json_dict, p_resource_pool)) {
        CDEBUG_LOG("openscreen transform failed!"); 
    }
    
    return 0;
}
char GESTURE_LOTTIE_TYPE_BLACK_CITY[] = "gesture_lottie_type_black_city";
int do_openscreen_gesture_lottie_type(
		im::remix::QueryContext* q_ctx,
		bsl::var::IVar& json_dict,
		bsl::ResourcePool* p_resource_pool,
		advt_data_t& adv_data,
		const StylePluginParams* /*params*/) {
	CHECK_WARNING_RETURN(NULL != q_ctx);
	CDEBUG_LOG("do openscreen_gesture_lottie_type in style process");
	if (g_switches_on(openscreen_gesture_lottie_type)) {
		BEGIN_FUNC_TIME_TRACKER(q_ctx, "do_openscreen_gesture_lottie_type");
		ThreadData& td = TD(q_ctx);
		if (!(td.aspreq_data.is_openscreen_src || td.aspreq_data.is_topview_placeid)) {
			return 0;
		}
		int p_id = td.aspreq_data.region_idx[0];
		int c_id = td.aspreq_data.region_idx[1];
		int src_id = adv_data.src_id;
		if ((SrcPidCidLottieBlackDict::seek(src_id, p_id) != NULL) ||
				(SrcPidCidLottieBlackDict::seek(src_id, c_id) != NULL)) {
			//gesture_lottie_type 1 摇一摇 2 滑一滑 0 关闭动效
			adv_data.gesture_lottie_type = 2;
			CDEBUG_LOG("srcid[%d] opencreen yaoyiyao meet pid_cid[%d]-[%d] black",
					src_id, p_id, c_id);
		} else {
			CDEBUG_LOG("srcid[%d] opencreen yaoyiyao not meet pid_cid[%d]-[%d] black",
					src_id, p_id, c_id);
		}
		json_dict["gesture_lottie_type"] = 
			p_resource_pool->create<bsl::var::Int32>(adv_data.gesture_lottie_type);
	}
	return 0;
}

//stage_name : adv_mt_json_process
//strategy_name : mt_transfer
//保留配置中前缀的图片，其他广告一律过滤，清明节用到了一次
char PIC_COLOR_ONLY_BW_SWITCH_DICT[] = "pic_color_only_bw_switch_dict";
int pic_color_only_bw(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    
    //use dict instead of a switch to update online service quickly.
    //no need deploy production confs. just change the dict to deploy.
    uint32_t switch_key = 1;
    if (PicColorOnlyBwSwitchDict::seek(switch_key) == NULL) {
        CDEBUG_LOG("pic_color_only_bw_switch_dict seek 1 fail");
        return 0;
    }
    if (!g_switches_on(pic_color_only_bw)) {
        return 0;
    }
    CHECK_WARNING_RETURN(q_ctx != NULL && p_resource_pool != NULL);
    CDEBUG_LOG("do pic_color_only_bw!");
    if (PD()->global_params_conf->has_pic_color_only_bw_srcids()) {
        std::string pic_color_only_bw_srcids = PD()->global_params_conf->pic_color_only_bw_srcids();
        int src_id = adv_data.src_id;
        if (!is_src_in_config(pic_color_only_bw_srcids, src_id)) {
            return 0;
        }
    }
    //default feed
    std::string pic_color_bw_white_list = PD()->global_params_conf->pic_color_bw_white_list_feed();
    if (is_pa_ad_type(adv_data.ad_type)) {
        pic_color_bw_white_list = PD()->global_params_conf->pic_color_bw_white_list_pa();
    } else if (is_store_ad_type(adv_data.ad_type)) {
        pic_color_bw_white_list = PD()->global_params_conf->pic_color_bw_white_list_store();
    } else if (is_estore_ad_type(adv_data.ad_type)) {
        pic_color_bw_white_list =PD()->global_params_conf->pic_color_bw_white_list_estore();
    }
    std::string pic_color_bw_processed_list = PD()->global_params_conf->pic_color_bw_processed_list();

    for (size_t pic_idx = 0; pic_idx < json_dict["pictures"].size(); pic_idx++) {
        if (!json_dict["pictures"][pic_idx]["image"].is_null()) {
            std::string cur_pic = json_dict["pictures"][pic_idx]["image"].c_str();
            if (!is_contain_config_strings(cur_pic, pic_color_bw_white_list, ',')) {
                adv_data.is_json_invalid = true;
                CWARNING_LOG("cmatch[%d] adv[%lu] adtype[%d] pic[%s] not in pic_color_bw_white_list",
                        adv_data.cmatch, adv_data.idea_id, adv_data.ad_type, cur_pic.c_str());
                return 0;
            }
            CDEBUG_LOG("adv[%lu] pictures[%s] is in pic_color_bw_white_list",
                    adv_data.idea_id, cur_pic.c_str());
            if (g_switches_on(pic_color_only_bw_add_params)) {
                //闪投的一部分广告可以不用加参数直接放过去
                if (is_contain_config_strings(cur_pic, pic_color_bw_processed_list, ',')) {
                    CDEBUG_LOG("adv[%lu] pictures[%s] no need add params",
                            adv_data.idea_id, cur_pic.c_str());
                } else if (cur_pic.find("?") == std::string::npos && cur_pic.find("@") == std::string::npos) {
                    //1.no ? or @, just add @gs_1
                    cur_pic += "@gs_1";
                } else if (cur_pic.find("@") != std::string::npos) {
                    //2. can find @, just add ",gs_1"
                    cur_pic += ",gs_1";
                } else if (cur_pic.find("x-bce-process=") != std::string::npos && 
                        std::count(cur_pic.begin(), cur_pic.end(), '=') == 1) {
                    //3. can find ? and x-bce-process= and only one '='
                    cur_pic += "/grayscale";
                } else {
                    CWARNING_LOG("cmatch[%d] adv[%lu] adtype[%d] pic[%s] is illegal",
                            adv_data.cmatch, adv_data.idea_id, adv_data.ad_type, cur_pic.c_str());
                    adv_data.is_json_invalid = true;
                    return 0;
                }
                CDEBUG_LOG("adv[%lu] pictures[%s] after pic_color_bw process",
                        adv_data.idea_id, cur_pic.c_str());
                json_dict["pictures"][pic_idx]["image"] = p_resource_pool->create<bsl::var::String>(cur_pic.c_str());
            }
        }
    }
    if (!json_dict["poster"].is_null() && strlen(json_dict["poster"].c_str()) > 0) {
        std::string cur_pic = json_dict["poster"].c_str();
        if (!is_contain_config_strings(cur_pic, pic_color_bw_white_list, ',')) {
            adv_data.is_json_invalid = true;
            CWARNING_LOG("cmatch[%d] adv[%lu] adtype[%d] poster[%s] not in pic_color_bw_white_list",
                    adv_data.cmatch, adv_data.idea_id, adv_data.ad_type, cur_pic.c_str());
            return 0;
        }
        CDEBUG_LOG("adv[%lu] poster[%s] is in pic_color_bw_white_list",
                adv_data.idea_id, cur_pic.c_str());
        if (g_switches_on(pic_color_only_bw_add_params)) {
            //闪投的一部分广告可以不用加参数直接放过去
            if (is_contain_config_strings(cur_pic, pic_color_bw_processed_list, ',')) {
                CDEBUG_LOG("adv[%lu] poster[%s] no need add params",
                        adv_data.idea_id, cur_pic.c_str());
            } else if (cur_pic.find("?") == std::string::npos && cur_pic.find("@") == std::string::npos) {
                //1.no ? or @, just add @gs_1
                cur_pic += "@gs_1";
            } else if (cur_pic.find("@") != std::string::npos) {
                //2. can find @, just add ",gs_1"
                cur_pic += ",gs_1";
            } else if (cur_pic.find("x-bce-process=") != std::string::npos && 
                    std::count(cur_pic.begin(), cur_pic.end(), '=') == 1) {
                //3. can find ? and x-bce-process= and only one '='
                cur_pic += "/grayscale";
            } else {
                CWARNING_LOG("cmatch[%d] adv[%lu] adtype[%d] poster[%s] is illegal",
                        adv_data.cmatch, adv_data.idea_id, adv_data.ad_type, cur_pic.c_str());
                adv_data.is_json_invalid = true;
                return 0;
            }
            CDEBUG_LOG("adv[%lu] poster[%s] after pic_color_bw process",
                    adv_data.idea_id, cur_pic.c_str());
            json_dict["poster"] = p_resource_pool->create<bsl::var::String>(cur_pic.c_str());
        }
    }
    return 0;
} 

//stage_name : adv_mt_json_process
//strategy_name : mt_transfer
//手百转置框架
int shoubai_mt_transfer(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    const MtProcessInfo* mt_info = PD()->get_mt_info_conf(adv_data.mt_id);
    if (!mt_info) {
        CWARNING_LOG("mt_id[%d] not in mt_info_conf", adv_data.mt_id);
        return 0;
    }
    const MtExperInfo* mt_exper = PD()->get_mt_exper_info(mt_info);
    if (!mt_exper) {
        CWARNING_LOG("mt_id[%d] mt exper info not found", adv_data.mt_id);
        return 0;
    }
    int proc_id_size = mt_exper->proc_id_size();
    for (int idx = 0; idx < proc_id_size; ++idx) {
        uint32_t proc_id = mt_exper->proc_id(idx);
        CHECK_FUNC(mt_process(q_ctx, adv_data, json_dict, proc_id, p_resource_pool),
                -1, "adv[%lu] mt_id[%d] run mt proc[%d] failed",
                adv_data.idea_id, adv_data.mt_id, proc_id);
    }
    return 0;
}

// 自定义互动图降级
// 选择一张图片作为降级后基础样式的图片
// 新增互动图样式需要在配置文件 advanced_mt_info.conf 中写明原图的 img_idx
//stage_name : adv_mt_json_process
//strategy_name : mt_transfer
int advanced_style_mt_degrade(
        im::remix::QueryContext *q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    CHECK_WARNING_RETURN(q_ctx != NULL && p_resource_pool != NULL);
    if (adv_data.advanced_style_degrade_flag != 0) {
        CDEBUG_LOG("advanced_style_mt_degrade image process");
        if (!json_dict["pictures"].is_null()) {
            CDEBUG_LOG("json_dict has pictures");
            bsl::var::Array& pic_array = p_resource_pool->create<bsl::var::Array>();
            pic_array.clear();
            bsl::var::Dict& pic_dict = p_resource_pool->create<bsl::var::Dict>();
            pic_dict.clear();
            uint32_t degraded_image_idx = adv_data.degraded_image_idx;
            if (json_dict["pictures"].size() > degraded_image_idx) {
                pic_dict["image"] = p_resource_pool->create<bsl::var::String>(
                        json_dict["pictures"][degraded_image_idx]["image"].c_str());
            } else {
                CWARNING_LOG("json_dict pictures size less than degraded_image_idx");
            }
            pic_array[0] = p_resource_pool->create<bsl::var::Dict>(pic_dict);
            json_dict["pictures"] = p_resource_pool->create<bsl::var::Array>(pic_array);
            json_dict["advancedStyleDegraded"] = p_resource_pool->create<bsl::var::String>(pic_dict["image"].to_string().c_str());
            CDEBUG_LOG("advanced style degrade to degraded_image_dict[%s]", pic_dict["image"].to_string().c_str());
        } else {
            CWARNING_LOG("json_dict pictures is null");
        }
    }
    return 0;
}

// stage_name : adv_mt_json_process
// strategy_name : mt_transfer
// 新增样式支持点赞转发组件
int likes_add_user_name(
    im::remix::QueryContext *q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {

    CHECK_WARNING_RETURN(q_ctx != NULL && p_resource_pool != NULL);
    if (!json_dict["brand"].is_null()) {
        json_dict["user_name"] = p_resource_pool->create<bsl::var::String>(json_dict["brand"].c_str());
        CDEBUG_LOG("adv[%lu] set username[%s] in json", 
                    adv_data.idea_id, json_dict["user_name"].c_str());
    }
    return 0;
}
bool pic_color_bw_process_is_invalid(advt_data_t& adv_data, std::string& cur_pic, 
    std::string& pic_color_bw_processed_list) {
    if (g_switches_on(pic_color_only_bw_add_params)) {
        if (is_contain_config_strings(cur_pic, pic_color_bw_processed_list, ',')) {
            CDEBUG_LOG("adv[%lu] pictures[%s] no need add params",
                    adv_data.idea_id, cur_pic.c_str());
        } else if (cur_pic.find("?") == std::string::npos && cur_pic.find("@") == std::string::npos) {
            //1.no ? or @, just add @gs_1
            cur_pic += "@gs_1";
        } else if (cur_pic.find("@") != std::string::npos) {
            //2. can find @, just add ",gs_1"
            cur_pic += ",gs_1";
        } else if (cur_pic.find("x-bce-process=") != std::string::npos && 
                std::count(cur_pic.begin(), cur_pic.end(), '=') == 1) {
            //3. can find ? and x-bce-process= and only one '='
            cur_pic += "/grayscale";
        } else {
            CWARNING_LOG("cmatch[%d] adv[%lu] adtype[%d] pic[%s] is illegal",
                    adv_data.cmatch, adv_data.idea_id, adv_data.ad_type, cur_pic.c_str());
            adv_data.is_json_invalid = true;
            return true;
        }
        CDEBUG_LOG("new adv[%lu] pictures[%s] after pic_color_bw process",
                adv_data.idea_id, cur_pic.c_str());
    }
    return false; 
}

int last_pic_color_only_bw(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    
    //use dict instead of a switch to update online service quickly.
    //no need deploy production confs. just change the dict to deploy.
    uint32_t switch_key = 1;
    if (PicColorOnlyBwSwitchDict::seek(switch_key) == NULL) {
        CDEBUG_LOG("pic_color_only_bw_switch_dict seek 1 fail");
        return 0;
    }
    if (!g_switches_on(pic_color_only_bw)) {
        return 0;
    }
    CHECK_WARNING_RETURN(q_ctx != NULL && p_resource_pool != NULL);
    CDEBUG_LOG("do pic_color_only_bw!");
    if (PD()->global_params_conf->has_pic_color_only_bw_srcids()) {
        std::string pic_color_only_bw_srcids = PD()->global_params_conf->pic_color_only_bw_srcids();
        int src_id = adv_data.src_id;
        if (!is_src_in_config(pic_color_only_bw_srcids, src_id)) {
            return 0;
        }
    }
    std::string pic_color_bw_white_list = PD()->global_params_conf->pic_color_bw_white_list_feed();
    if (is_pa_ad_type(adv_data.ad_type)) {
        pic_color_bw_white_list = PD()->global_params_conf->pic_color_bw_white_list_pa();
    } else if (is_store_ad_type(adv_data.ad_type)) {
        pic_color_bw_white_list = PD()->global_params_conf->pic_color_bw_white_list_store();
    } else if (is_estore_ad_type(adv_data.ad_type)) {
        pic_color_bw_white_list =PD()->global_params_conf->pic_color_bw_white_list_estore();
    }
    std::string pic_color_bw_processed_list = PD()->global_params_conf->pic_color_bw_processed_list();
    if (!json_dict["user_portrait"].is_null() && strlen(json_dict["user_portrait"].c_str()) > 0) {
        std::string cur_pic = json_dict["user_portrait"].c_str();
        if (!is_contain_config_strings(cur_pic, pic_color_bw_white_list, ',')) {
            adv_data.is_json_invalid = true;
            CWARNING_LOG("cmatch[%d] adv[%lu] adtype[%d] pic[%s] not in pic_color_bw_white_list",
                    adv_data.cmatch, adv_data.idea_id, adv_data.ad_type, cur_pic.c_str());
            return 0;
        }
        CDEBUG_LOG("adv[%lu] pictures[%s] is in pic_color_bw_white_list",
                adv_data.idea_id, cur_pic.c_str());
        if (pic_color_bw_process_is_invalid(adv_data, cur_pic, pic_color_bw_processed_list)) {
            return 0;
        }
        CDEBUG_LOG("adv[%lu] user_portrait[%s] after pic_color_bw process",
                adv_data.idea_id, cur_pic.c_str());
        json_dict["user_portrait"] = p_resource_pool->create<bsl::var::String>(cur_pic.c_str());
    }
    if (!json_dict["user_icon"].is_null() && strlen(json_dict["user_icon"].c_str()) > 0) {
        std::string cur_pic = json_dict["user_icon"].c_str();
        if (!is_contain_config_strings(cur_pic, pic_color_bw_white_list, ',')) {
            adv_data.is_json_invalid = true;
            CWARNING_LOG("cmatch[%d] adv[%lu] adtype[%d] pic[%s] not in pic_color_bw_white_list",
                    adv_data.cmatch, adv_data.idea_id, adv_data.ad_type, cur_pic.c_str());
            return 0;
        }
        CDEBUG_LOG("adv[%lu] pictures[%s] is in pic_color_bw_white_list",
                adv_data.idea_id, cur_pic.c_str());
        if (pic_color_bw_process_is_invalid(adv_data, cur_pic, pic_color_bw_processed_list)) {
            return 0;
        }
        CDEBUG_LOG("adv[%lu] user_icon[%s] after pic_color_bw process",
                adv_data.idea_id, cur_pic.c_str());
        json_dict["user_icon"] = p_resource_pool->create<bsl::var::String>(cur_pic.c_str());
    }
    return 0;
} 	 
//stage_name : adv_mt_json_process
//strategy_name : title_process
//title log
int print_title_log(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    CHECK_WARNING_RETURN(q_ctx != NULL && p_resource_pool != NULL);
    if (g_switches_on(set_tit_t)) {
        // set feed title replace status 
        print_tit_t_log(json_dict, p_resource_pool, adv_data);
    }
    // set feed title id
    if (g_switches_on(smart_title)) {
        print_tit_id_log(json_dict, p_resource_pool, adv_data);
    }
    // set smart_title_info
    if (g_switches_on(print_smart_title_info)) {
        print_smart_title_info_log(json_dict, p_resource_pool, adv_data);
    }
    return 0;
}

//stage_name : adv_mt_json_process
//strategy_name : title_process
//idea title relpace
int idea_title_replace(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    CHECK_WARNING_RETURN(q_ctx != NULL && p_resource_pool != NULL);
    if (g_switches_on(smart_title) &&
            !adv_data.ideaid_title.empty() &&
            !json_dict["title"].is_null()) {
        CDEBUG_LOG("feed ideaid json title replace from %s to %s",json_dict["title"].c_str(), adv_data.ideaid_title.c_str());
        json_dict["title"] =
            p_resource_pool->create<bsl::var::String>(adv_data.ideaid_title.c_str());
    }
    if (g_switches_on(smart_title) && !adv_data.ideaid_title.empty()) {
        CDEBUG_LOG("feed title replace adv[%lu] from %s to %s",
                adv_data.idea_id, adv_data.title.c_str(), adv_data.ideaid_title.c_str());
        adv_data.title = adv_data.ideaid_title;
    }
    return 0;
}

//stage_name : adv_mt_json_process
//strategy_name : title_process
//feed_notification_bar_title
char NOTIFICATION_BAR_TITLE_DICT[] = "notification_bar_title_dict";
int feed_notification_bar_title(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    CHECK_WARNING_RETURN(q_ctx != NULL && p_resource_pool != NULL);

    // 插屏通知栏替换标题
    ThreadData& td = TD(q_ctx);
    if (g_switches_on(enable_notification_bar_title)) {
        uint32_t cmatch = td.aspreq_data.cmatch[0];
        char* app_sid = td.aspreq_data.chargelog[0].app_sid;
        char* tu = td.aspreq_data.chargelog[0].tu;

        uint64_t entity_id = adv_data.entity_id_new;
        uint32_t user_id = adv_data.user_id;
        uint64_t unit_id = adv_data.unit_id;

        std::tuple<uint64_t, uint32_t, char*, char*, uint64_t, uint32_t> keys[] = 
        {
            {entity_id, user_id, app_sid, tu, unit_id, cmatch},
            {entity_id, user_id, app_sid, tu, 0, cmatch},
            {entity_id, user_id, app_sid, "*", unit_id, cmatch},
            {entity_id, user_id, app_sid, "*", 0, cmatch},
            {entity_id, user_id, "*", tu, unit_id, cmatch},
            {entity_id, user_id, "*", "*", 0, cmatch},
            {entity_id, 0, app_sid, tu, unit_id, cmatch},
            {entity_id, 0, app_sid, tu, 0, cmatch},
            {entity_id, 0, app_sid, "*", unit_id, cmatch},
            {entity_id, 0, app_sid, "*", 0, cmatch},
            {entity_id, 0, "*", "*", unit_id, cmatch},
            {entity_id, 0, "*", "*", 0, cmatch},
        };
        if (NotificationBarTitleDict::seek_any(keys, [&](const auto* item) {
                json_dict["noti_bar_title"] =
                    p_resource_pool->create<bsl::var::String>(item->title().c_str());
                return true;
            })
        ) {
            CDEBUG_LOG("feed adv[%lu] notification bar title with %s, original title %s",
                adv_data.idea_id, json_dict["noti_bar_title"].c_str(), adv_data.title.c_str());
        }
        CDEBUG_LOG("feed_notification_bar_title");
    }
    return 0;
}

//stage_name : adv_mt_json_process
//strategy_name : title_process_dup
char TITLE_REPLACE_EXP_DICT[] = "title_replace_exp_dict";
int title_replace_process(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    CHECK_WARNING_RETURN(q_ctx != NULL && p_resource_pool != NULL);
    const feed::feedas::new_dict::z::TitleReplaceExpDict::V* title_replace_exp_res_ptr = NULL;
    std::vector<uint64_t> key_list{adv_data.com_idea_id, adv_data.idea_id};
    for (uint32_t key_idx = 0; key_idx < key_list.size(); ++key_idx) {
        uint64_t key_id = key_list[key_idx];
        if ((title_replace_exp_res_ptr = TitleReplaceExpDict::seek(key_id, key_idx)) != NULL) {
            CDEBUG_LOG("key_id[%llu] key_idx[%u] hit title_replace_exp_dict",
                    key_id, key_idx);
        } else{
            continue;
        }
        const char* candidate_title = title_replace_exp_res_ptr->title().c_str();
        CDEBUG_LOG("adv[%llu] title[%s] is replaced with candidate_title[%s]",
                key_id, adv_data.title.c_str(), candidate_title);
        adv_data.title = candidate_title;
        break; // 任一key命中则退出
    }
    return 0;
}

//stage_name : adv_mt_json_process
//strategy_name : title_process
int title_normalize(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    CHECK_WARNING_RETURN(q_ctx != NULL && p_resource_pool != NULL);
    // feed normalized title replace
    if (((FLAGS_enable_title_normalize &&
            g_switches_on(enable_title_normalize)) ||
            g_switches_on(json_title_normalize)) &&
            !adv_data.normalized_title.empty() &&
            !adv_data.is_program_idea &&
            !json_dict["title"].is_null()) {
        CDEBUG_LOG("feed json title befor normalize [%s]",
                json_dict["title"].c_str());
        json_dict["title"] =
            p_resource_pool->create<bsl::var::String>(adv_data.normalized_title.c_str());
        CDEBUG_LOG("feed json title after normalize [%s]",
                json_dict["title"].c_str());
    }
    return 0;
}

//stage_name : adv_mt_json_process
//strategy_name : title_process
//tieba title process
int tieba_title_process(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    CHECK_WARNING_RETURN(q_ctx != NULL && p_resource_pool != NULL);
    //tieba title wildcard
    std::string ori_tieba_title = adv_data.title;
    if (g_switches_on(enable_tieba_title_individuation) && TD(q_ctx).aspreq_data.is_tieba_title_individuation
            && TIEBA_TITLE_HAS_WILDCARD(FEED_TIEBA_TITLE_WILDCARD)) {
        tieba_title_individuation(q_ctx, adv_data, adv_data.title, adv_data.title);
        CDEBUG_LOG("tieba_title_individuation adv title from ori[%s] to show[%s]",
            ori_tieba_title.c_str(), adv_data.title.c_str());
    }

    //tieba long title replace
    if (g_switches_on(enable_tieba_long_title_replace) && TD(q_ctx).aspreq_data.is_tieba_long_title_replace) {
        tieba_long_title_replace(q_ctx, adv_data, adv_data.title, adv_data.title);
    }

    if (json_dict["title"].is_null()) {
        CDEBUG_LOG("title is null, no need wildcard");
        return 0;
    }
    if (!json_dict["title"].is_string()) {
        CDEBUG_LOG("title is not a string obj");
        return 0;
    }
 
    if (g_switches_on(enable_tieba_title_individuation) && TD(q_ctx).aspreq_data.is_tieba_title_individuation
            && TIEBA_TITLE_HAS_WILDCARD(FEED_TIEBA_TITLE_WILDCARD)) {
        std::string ori_tieba_mt_title = json_dict["title"].c_str();
        std::string show_tieba_mt_title = json_dict["title"].c_str();
        tieba_title_individuation(q_ctx, adv_data, show_tieba_mt_title, show_tieba_mt_title);
        json_dict["title"] = p_resource_pool->create<bsl::var::String>(show_tieba_mt_title.c_str());
        CDEBUG_LOG("tieba_title_individuation mt title from ori[%s] to show[%s]",
        ori_tieba_mt_title.c_str(), json_dict["title"].c_str());
    }
    if (g_switches_on(enable_tieba_long_title_replace) && TD(q_ctx).aspreq_data.is_tieba_long_title_replace) {
        std::string ori_tieba_mt_title = json_dict["title"].c_str();
        std::string show_tieba_mt_title = json_dict["title"].c_str();
        tieba_long_title_replace(q_ctx, adv_data, show_tieba_mt_title, show_tieba_mt_title);
        json_dict["title"] = p_resource_pool->create<bsl::var::String>(show_tieba_mt_title.c_str());
        CDEBUG_LOG("tieba_long_title_replace mt title from ori[%s] to show[%s]",
        ori_tieba_mt_title.c_str(), json_dict["title"].c_str());
    }
    if (!json_dict.get("thread_title").is_null()) {
        std::string ori_tieba_title = json_dict["thread_title"].c_str();
        if (g_switches_on(enable_tieba_title_individuation) && TD(q_ctx).aspreq_data.is_tieba_title_individuation
                && TIEBA_TITLE_HAS_WILDCARD(FEED_TIEBA_TITLE_WILDCARD)) {
            std::string ori_tieba_thread_title = json_dict["thread_title"].c_str();
            std::string show_tieba_thread_title = json_dict["thread_title"].c_str();
            tieba_title_individuation(q_ctx, adv_data, show_tieba_thread_title, show_tieba_thread_title);
            json_dict["thread_title"] = p_resource_pool->create<bsl::var::String>(show_tieba_thread_title.c_str());
            CDEBUG_LOG("tieba_title_individuation thread title from ori[%s] to show[%s]",
            ori_tieba_thread_title.c_str(), json_dict["thread_title"].c_str());
        }
        if (g_switches_on(enable_tieba_long_title_replace) && TD(q_ctx).aspreq_data.is_tieba_long_title_replace) {
            std::string ori_tieba_thread_title = json_dict["thread_title"].c_str();
            std::string show_tieba_thread_title = json_dict["thread_title"].c_str();
            tieba_long_title_replace(q_ctx, adv_data, show_tieba_thread_title, show_tieba_thread_title);
            json_dict["thread_title"] = p_resource_pool->create<bsl::var::String>(show_tieba_thread_title.c_str());
            CDEBUG_LOG("tieba_long_title_replace thread title from ori[%s] to show[%s]",
            ori_tieba_thread_title.c_str(), json_dict["thread_title"].c_str());
        }
    }
    return 0;
}

//stage_name : adv_mt_json_process
//strategy_name : title_process
//feed title wildcard
int feed_title_wildcard(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    CHECK_WARNING_RETURN(q_ctx != NULL && p_resource_pool != NULL);
    std::string ori_title = adv_data.title;
    cibao_general_wildcard_replace(q_ctx, adv_data, adv_data.title, adv_data.title);
    if (ori_title != adv_data.title) {
        adv_data.wctrl = "1";
        CDEBUG_LOG("wildcard in title is replaced");
    } else {
        adv_data.wctrl = "0";
        CDEBUG_LOG("no wildcard is replaced");
    }
    CDEBUG_LOG("fix_title_wildcard adv[%lu] from %s to %s",
            adv_data.idea_id, ori_title.c_str(), adv_data.title.c_str());

    if (!json_dict["title"].is_null()) {
        if (json_dict["title"].is_string()) {
            ori_title = json_dict["title"].c_str();
            std::string show_title;
            cibao_general_wildcard_replace(q_ctx, adv_data, ori_title, show_title);
            json_dict["title"] =  p_resource_pool->create<bsl::var::String>(show_title.c_str());
            CDEBUG_LOG("feed_title_wildcard : adv[%lu] from ori_title[%s] to show_title[%s]",
                        adv_data.idea_id, ori_title.c_str(), json_dict["title"].c_str());
        } else {
            CDEBUG_LOG("title is not a string obj");
        }
    } else {
        CDEBUG_LOG("title is null, no need wildcard");
    }
    if (!json_dict.get("thread_title").is_null()) {
        ori_title = json_dict["thread_title"].c_str();
        std::string show_title;
        cibao_general_wildcard_replace(q_ctx, adv_data, ori_title, show_title);
        json_dict["thread_title"] =  p_resource_pool->create<bsl::var::String>(show_title.c_str());
        CDEBUG_LOG("feed_thread_title_wildcard : adv[%lu] from ori_title[%s] to show_title[%s]",
                adv_data.idea_id, ori_title.c_str(), json_dict["thread_title"].c_str());
    } else {
        CDEBUG_LOG("thread_title is null, no need wildcard");
    }
    return 0;
}
 
//stage_name : adv_mt_json_process
//strategy_name : title_process
//appsid+tu粒度的标题控制逻辑（trunc_bottom~trunc_top个字符范围内）
int appsid_tu_title_trunc_func(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    CHECK_WARNING_RETURN(q_ctx != NULL && p_resource_pool != NULL);
    if (g_switches_on(enable_appsid_tu_advdata_title_trunc)) {
        appsid_tu_title_trunc(q_ctx, adv_data, adv_data.title);
        CDEBUG_LOG("in appsid_tu_advdata_title_trunc (PostProcessModule) advdata_title[%s]", adv_data.title.c_str());
    }
    if (json_dict["title"].is_null()) {
        CDEBUG_LOG("title is null, no need wildcard");
        return 0;
    }
    if (!json_dict["title"].is_string()) {
        CDEBUG_LOG("title is not a string obj");
        return 0;
    }
    std::string show_title = json_dict["title"].c_str();
    if (g_switches_on(enable_appsid_tu_title_trunc)) {
        appsid_tu_title_trunc(q_ctx, adv_data, show_title);
        json_dict["title"] =  p_resource_pool->create<bsl::var::String>(show_title.c_str());
    }
    return 0;
}

std::string to_full_width(const std::string& src) {
    std::string result = "";  
    unsigned char tmp = '\0'; 
    int length = src.length();
    for (int i = 0; i < length; i++) {
        tmp = src[i];
        if (tmp>32 && tmp<128) { // 是半角字符
            result += 163; // 第一个字节设置为163
            result += (unsigned char)src[i]+128; // 第二个字节+128;  
        } else if (tmp == 32) { // 空格
            result += 161; 
            result += 161; 
        } else { // 其他都认为全角处理
            result += src.substr(i, 2);
            i++;
        }
    }

    return result;
}

// stage_name : adv_mt_json_process
// strategy_name : full_width_title_func
// title中半角字符转全角字符
int full_width_title_func(
    im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    CHECK_WARNING_RETURN(q_ctx != NULL && p_resource_pool != NULL);

    if (!TD(q_ctx).need_full_width_title) {
        return 0;
    }

    std::string ori_title = adv_data.title;
    if (uconv_is_gbk(ori_title.c_str())) {
        adv_data.title = std::move(to_full_width(ori_title));
        CDEBUG_LOG("ori_title[%s], new_title[%s]", ori_title.c_str(), adv_data.title.c_str());
    } else {
        CDEBUG_LOG("title[%s] is not gbk", ori_title.c_str());
    }

    if (json_dict["title"].is_null()) {
        CDEBUG_LOG("title is null");
        return 0;
    }
    if (!json_dict["title"].is_string()) {
        CDEBUG_LOG("title is not a string obj");
        return 0;
    }

    // 从turing查的结果来看，title应该和json里的title是一样的，但是也加上不同的时候的处理逻辑
    if (ori_title == json_dict["title"].c_str()) {
        if (adv_data.title == ori_title) {
            CDEBUG_LOG("json_title[%s] not need process", json_dict["title"].c_str());
        } else {
            json_dict["title"] = p_resource_pool->create<bsl::var::String>(adv_data.title.c_str());
            CDEBUG_LOG("new_json_title[%s]", json_dict["title"].c_str());
        }
    } else {
        std::string old_json_title = json_dict["title"].c_str();
        if (uconv_is_gbk(old_json_title.c_str())) {
            json_dict["title"] = p_resource_pool->create<bsl::var::String>(to_full_width(json_dict["title"].c_str()).c_str());
            CDEBUG_LOG("ori_json_title[%s], new_json_title[%s]", old_json_title.c_str(), json_dict["title"].c_str());
        } else {
            CDEBUG_LOG("json_title[%s] is not gbk", old_json_title.c_str());
        }
        
    }

    return 0;
}

int open_screen_default_title(
    im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {

    if (adv_data.ori_mt_id != BES_OPEN_SCREEN && adv_data.ori_mt_id != BES_OPEN_SCREEN_DOWNLOAD) {
        return 0;
    }

    adv_data.title = params->open_screen_default_title();
    json_dict["title"] = p_resource_pool->create<bsl::var::String>(adv_data.title.c_str());

    CDEBUG_LOG("ideaid[%lu] title[%s] json_title[%s]", adv_data.idea_id, adv_data.title.c_str(), json_dict["title"].c_str());

    return 0;
}

int aigc_title_replace(
    im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    if (adv_data.aigc_title.empty()) {
        return 0;
    }

    adv_data.title = adv_data.aigc_title;
    json_dict["title"] = p_resource_pool->create<bsl::var::String>(adv_data.aigc_title.c_str());

    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    if (!(aspreq_data.aigc_style.empty())) { // 记录style，方便评估效果
        json_dict["aigc_style"] = p_resource_pool->create<bsl::var::String>(aspreq_data.aigc_style.c_str());
    }

    CDEBUG_LOG("ideaid[%lu] title[%s] json_title[%s]", adv_data.idea_id, adv_data.title.c_str(), json_dict["title"].c_str());
    return 0;
}

int aigc_product_title_replace(
    im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    CHECK_WARNING_RETURN(NULL != q_ctx && p_resource_pool != NULL);
    CDEBUG_LOG("aigc_pro_tit_2 function aigc_product_title_replace running");
    if (adv_data.aigc_prod_title.empty()) {
        return 0;
    }

    adv_data.title = adv_data.aigc_prod_title;
    json_dict["title"] = p_resource_pool->create<bsl::var::String>(adv_data.aigc_prod_title.c_str());
    json_dict["is_aigc_prod_tit"] = p_resource_pool->create<bsl::var::String>("1"); // For statistical convenience only
    CDEBUG_LOG("aigc_pro_tit_2 aigc_product_title_replace, new_title[%s]", adv_data.aigc_prod_title.c_str());

    return 0;
}

int live_haokan_mt(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    if (!g_switches_on(enable_liveroom_dynamic_style)
            || !adv_data.is_live_room_ad) {
        return 0;
    }
    if (!adv_data.live_room.room_pb.has_live_screen()) {
        CDEBUG_LOG("liveroom. miss live screen. ");
        return 0;
    }
    if (g_switches_on(enable_liveroom_style_filter) && 
            adv_data.live_room.pass_field_check == 0) {
        CDEBUG_LOG("liveroom. not pass_field_check. ");
        return 0;
    }
    if (g_switches_on(enable_liveroom_to_new_style) && adv_data.is_liveroom_to_new_style){
        CDEBUG_LOG("liveroom ads is in newstyle, pass live_haokan_mt");
        return 0;
    }
    
    LiveRoom& room = adv_data.live_room.room_pb;
    
    if (room.live_screen() == LIVE_SCREEN_VERTICAL) {
        adv_data.mt_id = SB_LIVE_VERTICAL;
    } else if (room.live_screen() == LIVE_SCREEN_HORIZONTAL) {
        adv_data.mt_id = SB_LIVE_HORIZONTAL;
    } else {
        // pass
    }

    CDEBUG_LOG("liveroom. live_screen[%d]. mt[%d]. ",
            room.live_screen(), adv_data.mt_id);
    return 0;
}

int live_mt_dark_exp_replace(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    CHECK_WARNING_RETURN(NULL != q_ctx && p_resource_pool != NULL);
    if (g_switches_on(enable_liveroom_to_new_style) && adv_data.is_liveroom_to_new_style){
        CDEBUG_LOG("liveroom ads is in newstyle, pass live_mt_dark_exp_replace");
        return 0;
    }
    CDEBUG_LOG("do live_mt_dark_exp_replace in style process");
    std::string live_room_id_replace = adv_data.live_room.live_room_id_replace;
    if (g_switches_on(enable_target_url_replace_roomid_fix)) {
        live_room_id_replace = adv_data.live_room_id_replace;
    }
    if (live_room_id_replace != "") { 
        json_dict["room_id"] = p_resource_pool->create<bsl::var::String>(live_room_id_replace.c_str());
        adv_data.mt_id = SB_LIVE_STYLENO;
        //16515->16562
        CDEBUG_LOG("live_mt_dark_exp_replace unit_id[%lu] mt_id[%u] room_id[%s]", adv_data.unit_id, adv_data.mt_id, 
                live_room_id_replace.c_str());
    } 
    return 0;
}

//stage_name : adv_mt_json_process
//strategy_name : labels
//互动图加json参数
int add_animation_info_to_json(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    if (!g_switches_on(animation_style)) {
        return 0;
    }
    CHECK_WARNING_RETURN(q_ctx != NULL && p_resource_pool != NULL);
    const AnimationMtInfo* animation_mt_info = PD()->get_animation_mt_desc(adv_data.mt_id);
    if (animation_mt_info == NULL) {
        return 0;
    }
    /*在mt_json里添加一个这样的结构
    "animateInfo": {
        "animation": [
            {
                "alphaEnd": 1,
                "alphaStart": 0.1,
                "endX": 0,
                "endY": 0,
                "startX": 0,
                "startY": 0
            }
        ],
        "cell_move": {
            "endY": 0.3,
            "startY": 0.4
        }
    }
    */
    bsl::var::Dict& animation_dict = p_resource_pool->create<bsl::var::Dict>();
    animation_dict.clear();
    animation_dict["alphaEnd"] = p_resource_pool->create<bsl::var::Double>(animation_mt_info->alpha_end());
    animation_dict["alphaStart"] = p_resource_pool->create<bsl::var::Double>(animation_mt_info->alpha_start());
    animation_dict["endX"] = p_resource_pool->create<bsl::var::Double>(animation_mt_info->end_x());
    animation_dict["endY"] = p_resource_pool->create<bsl::var::Double>(animation_mt_info->end_y());
    animation_dict["startX"] = p_resource_pool->create<bsl::var::Double>(animation_mt_info->start_x());
    animation_dict["startY"] = p_resource_pool->create<bsl::var::Double>(animation_mt_info->start_y());
    bsl::var::Dict& cell_move_dict = p_resource_pool->create<bsl::var::Dict>();
    cell_move_dict.clear();
    cell_move_dict["endY"] = p_resource_pool->create<bsl::var::Double>(animation_mt_info->cell_move_end_y());
    cell_move_dict["startY"] = p_resource_pool->create<bsl::var::Double>(animation_mt_info->cell_move_start_y());
    bsl::var::Array& animation_array = p_resource_pool->create<bsl::var::Array>();
    animation_array.clear();
    animation_array[0] = p_resource_pool->create<bsl::var::Dict>(animation_dict);
    bsl::var::Dict& animation_info_dict = p_resource_pool->create<bsl::var::Dict>();
    animation_info_dict["animation"] = p_resource_pool->create<bsl::var::Array>(animation_array);
    animation_info_dict["cell_move"] = p_resource_pool->create<bsl::var::Dict>(cell_move_dict);
    if (g_switches_on(enable_new_style_with_direction)) {
        if (animation_mt_info->enable_direction_tag()) {
            std::string direction = animation_mt_info->direction();
            animation_info_dict["direction"] =  p_resource_pool->create<bsl::var::String>(direction.c_str());
            CDEBUG_LOG("mt_id[%u] add direction info", adv_data.mt_id);
        }
    }
    json_dict["animateInfo"] = p_resource_pool->create<bsl::var::Dict>(animation_info_dict);
    CDEBUG_LOG("mt_id[%u] add animateinfo done", adv_data.mt_id);
    return 0;
}

//stage_name : adv_mt_json_process
//strategy_name : labels
//comment
int add_comment(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    if (g_switches_on(enable_add_comment)) {
        if (g_switches_on(add_comment_show)) {
            uint32_t comment_flag = adv_data.idea_open_flag << 60 >> 61;
            add_comment_mingshi_to_json(q_ctx, adv_data, json_dict, p_resource_pool, comment_flag);
        }
    }
    if (g_switches_on(form_prepose_comment)) {
        add_comment_to_json_for_form_prepose(q_ctx, adv_data, json_dict, p_resource_pool);
    }
    return 0;
}

//stage_name : adv_mt_json_process
//strategy_name : labels
//add style to json
extern char TRANSFER_STYLE[];
int add_style_to_json(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    if (!g_switches_on(add_style_json)) {
        return 0;
    }
    const feed::feedas::new_dict::z::TransferStyle::V* transfer_style_ptr = NULL;

    if (q_ctx == NULL || p_resource_pool == NULL) {
        return 0;
    }

    try {
        uint32_t baidulite = TD(q_ctx).aspreq_data.baidulite;
        uint32_t os_type = TD(q_ctx).aspreq_data.os_id;
        uint32_t cmatch = adv_data.cmatch;
        uint32_t mt_id = adv_data.mt_id;

        if ((transfer_style_ptr = TransferStyle::seek(baidulite, os_type, TD(q_ctx).aspreq_data.app_version, cmatch, mt_id)) == NULL) {
            CDEBUG_LOG("the ideaid[%lu] style[%u] doesn't hit transfer_style dict", adv_data.idea_id, 0);
            return 0;
        }
        adv_data.transfer_style = transfer_style_ptr->style();
        json_dict["style"] = p_resource_pool->create<bsl::var::Int32>(adv_data.transfer_style);
        CDEBUG_LOG("the ideaid[%lu]'s  add style[%u], os_type[%u], baidulite[%u], cmatch[%u], mt_id[%u], app_version[%s]",
                adv_data.idea_id, adv_data.transfer_style,
                os_type, baidulite, cmatch, mt_id, TD(q_ctx).aspreq_data.app_version);
    } catch (bsl::Exception& cre) {
        CWARNING_LOG("add style json error:%s", cre.what());
    } catch (...) {
        CWARNING_LOG("add style json error");
    }
    return 0;
}

//stage_name : adv_mt_json_process
//strategy_name : labels
extern char QUERY_RELATE_DICT[];
int add_after_reding_word_to_json(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    if (q_ctx == NULL || p_resource_pool == NULL) {
        return 0;
    }
    const feed::feedas::new_dict::z::QueryRelateDict::V* query_relate_dict_ptr = NULL;
    uint32_t max_after_reding_word_number = PD()->global_params_conf->max_after_reding_word_number();
    CDEBUG_LOG("get max_after_reding_word_number[%u] from global_params_conf",
            max_after_reding_word_number);
    uint64_t key = 0;
    if (g_switches_on(query_relate_dict_use_title_sign_as_key)) {
        key = adv_data.title_sign;
        CDEBUG_LOG("adv[%lu] use title_sign[%lu] as query_relate_dict key", adv_data.idea_id, key);
    } else {
        key = adv_data.trade3[0];
    }
    
    try {
        bsl::var::Array& word_array = p_resource_pool->create<bsl::var::Array>();
        word_array.clear();
        if ((query_relate_dict_ptr = QueryRelateDict::seek(key)) == NULL) {
            CDEBUG_LOG("ideaid[%lu] key[%lu] doesn't hit query_relate dict", adv_data.idea_id, key);
            return 0;
        }
        if (max_after_reding_word_number > query_relate_dict_ptr->word_size()) {
            max_after_reding_word_number = query_relate_dict_ptr->word_size();
        }
        for (uint32_t index = 0; index < max_after_reding_word_number; index++ ) {
            bsl::var::Dict& word_dict  = p_resource_pool->create<bsl::var::Dict>();
            word_dict.clear();
            word_dict["word"] = p_resource_pool->create<bsl::var::String>(query_relate_dict_ptr->word(index).c_str());
            word_array[index] = p_resource_pool->create<bsl::var::Dict>(word_dict);
            CDEBUG_LOG("ideaid[%lu] add after_reding_word[%s]", adv_data.idea_id, query_relate_dict_ptr->word(index).c_str());
        }
        json_dict["query_relate"] = p_resource_pool->create<bsl::var::Array>(word_array);
        CDEBUG_LOG("ideaid[%lu] succeed add after_reding_word", adv_data.idea_id);

    } catch (bsl::Exception& cre) {
        CWARNING_LOG("add after reding word json error:%s", cre.what());
    } catch (...) {
        CWARNING_LOG("add after reding word json error");
    }
    return 0;
}

//stage_name : adv_mt_json_process
//strategy_name : labels
//阅后推橱窗开关控制，控制545上哪些广告在点击之后可以出橱窗
char AFTER_READ_DISPLAY_WINDOW_DICT[] = "after_read_display_window_dict";
int add_as_render_flag_to_json(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    if (q_ctx == NULL || p_resource_pool == NULL) {
        return 0;
    }
    
    ThreadData& td = TD(q_ctx);
    int as_render_flag = 0;
    try {
        if (AfterReadDisplayWindowDict::seek(adv_data.idea_id) != NULL) {
            as_render_flag = as_render_flag | AFTER_READ_DISPLAY_WINDOW;
            CDEBUG_LOG("ideaid[%lu] hit after_read_display_window dict set as_render_flag[%d]", adv_data.idea_id, as_render_flag);
        }

        
        json_dict["as_render_flag"] =
                        p_resource_pool->create<bsl::var::Int32>(as_render_flag);
        CDEBUG_LOG("ideaid[%lu] succeed add as_render_flag[%d]", adv_data.idea_id, as_render_flag);

    } catch (bsl::Exception& cre) {
        CWARNING_LOG("add as_render_flag json error:%s", cre.what());
    } catch (...) {
        CWARNING_LOG("add as_render_flag json error");
    }
    return 0;
}
 
extern char TRADE_USER_PORTRAIT_DICT[];
//stage_name : adv_mt_json_process
//strategy_name : labels
//bes行业id回传
int add_bes_trade_id(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    if (q_ctx == NULL || p_resource_pool == NULL) {
        return 0;
    }
    //8. bes行业id回传
    if (g_switches_on(use_meg_user_trade_v2)) {
        std::string bes_need_trade_id_src_id = "";
        bes_need_trade_id_src_id = PD()->global_params_conf->bes_need_trade_id_src_id();
        if (is_src_in_config(bes_need_trade_id_src_id, adv_data.src_id)) {
            if (g_switches_on(enable_default_bes_trade_id)) {
                if (adv_data.trade2_meg != 0) {
                    json_dict["bes_trade_id"] = p_resource_pool->create<bsl::var::Int32>(adv_data.trade2_meg);
                } else {
                    json_dict["bes_trade_id"] = p_resource_pool->create<bsl::var::Int32>(DEFAULT_BES_TRADE_ID);
                }
            } else {
                json_dict["bes_trade_id"] = p_resource_pool->create<bsl::var::Int32>(adv_data.trade2_meg);
            }
            CDEBUG_LOG("bes src [%d], bes_trade_id v2 is [%d]", adv_data.src_id, adv_data.trade2_meg);
        } else {
            CDEBUG_LOG("bes src [%d] not in bes_need_trade_id_src_id v2", adv_data.src_id);
        }
    } else if (g_switches_on(enable_bes_trade_id)) {
        std::string bes_need_trade_id_src_id = "";
        bes_need_trade_id_src_id = PD()->global_params_conf->bes_need_trade_id_src_id();
        if (is_src_in_config(bes_need_trade_id_src_id, adv_data.src_id)){
            json_dict["bes_trade_id"] = p_resource_pool->create<bsl::var::Int32>(adv_data.trade2);
            CDEBUG_LOG("bes src [%d], bes_trade2_id is [%d]", adv_data.src_id, adv_data.trade2);
        } else {
            CDEBUG_LOG("bes src [%d] not in bes_need_trade_id_src_id", adv_data.src_id);
        }
    }
    return 0;
} 

// stage_name : adv_mt_json_process
// strategy_name : labels
// 添加转置模板id
int add_trans_tpl(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    if (q_ctx == NULL || p_resource_pool == NULL) {
        return 0;
    }

    json_dict["trans_tpl"] = p_resource_pool->create<bsl::var::Int32>(adv_data.trans_tpl);
    CDEBUG_LOG("json add trans_tpl[%u]", json_dict["trans_tpl"].to_uint32());

    return 0;
}

//stage_name : adv_mt_json_process
//strategy_name : labels
int get_video_id(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    if (q_ctx == NULL || p_resource_pool == NULL) {
        return 0;
    }
    if (!json_dict["videoid"].is_null()) {
        adv_data.videoid = std::string(json_dict["videoid"].to_string().c_str());
        CDEBUG_LOG("fix set adv_data videoid[%s]", adv_data.videoid.c_str());
    }
    std::string video_mts = PD()->global_params_conf->video_mts();
    if (g_switches_on(novel_force_video) && TD(q_ctx).aspreq_data.is_force_video_cuid
            && is_mt_in_config(video_mts, adv_data.mt_id)) {
        adv_data.is_force_video = 1;
        CDEBUG_LOG("is_force_video in post is [%d]", adv_data.is_force_video);
    }
    return 0;
}

//stage_name : adv_mt_json_process
//strategy_name : labels
int add_sub_tag(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    if (q_ctx == NULL || p_resource_pool == NULL) {
        return 0;
    }
    
    if (g_switches_on(enable_gov_userid_dict)) {
        auto* gov_userid_ptr = GovUseridDict::seek(adv_data.user_id);
        if (gov_userid_ptr != NULL) {
            uint32_t tag_index = gov_userid_ptr->tag_index();
            if (tag_index >= GOV_TAG_COUNT) {
                tag_index = 0;
            }
            json_dict["subTag"] = p_resource_pool->create<bsl::var::String>(GOV_GBK_SUBTAG[tag_index]);

            CDEBUG_LOG("set adv[%lu] subTag[%s]", adv_data.idea_id, json_dict["subTag"].c_str());
        }

        return 0;
    }

    if (!PD()->global_params_conf->has_gov_userid_list()) {
        //配置,返回0
        return 0;
    }

    if (!is_src_in_config(PD()->global_params_conf->gov_userid_list(),
                adv_data.user_id)) {
        //非政府客户,返回0
        return 0;
    }
    //政府客户,增加subTag,注意需要配置里gbk编码
    uint32_t tag_index = PD()->global_params_conf->gov_gbk_chinese_tag_index();
    if (tag_index >= GOV_TAG_COUNT) {
        tag_index = 0;
    }
    json_dict["subTag"] = p_resource_pool->create<bsl::var::String>(GOV_GBK_SUBTAG[tag_index]);
    CDEBUG_LOG("the adv[%lu], add subTag[%s]", adv_data.idea_id, json_dict["subTag"].c_str());
    return 0;
}

//stage_name : adv_mt_json_process
//strategy_name : labels
extern char ZHITOU_URL_WHITELIST_DICT[];
char ZHITOU_MEDIA_BLACKLIST[] = "zhitou_media_blacklist";
int set_whitelist_zhitou_url (
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    if (!g_switches_on(zhitou_url_whitelist)) {
        return 0;
    }
    if (q_ctx == NULL || p_resource_pool == NULL){
        return 0;
    }
    try {
        //业务端下发zhitou_url升级：
        //升级前：原始直投广告zhitou_url为直投连接
        //升级后: 直投广告 zhitou_url:1、非直投广告zhitou_url:0
        CDEBUG_LOG("bes_zhitou_update is on!");
        ThreadData& td = TD(q_ctx);
        const string& download_mts = PD()->global_params_conf->ssp_app_download_mts();

        aspreq_data_t& aspreq_data = td.aspreq_data;
        const char* app_sid = aspreq_data.chargelog[0].app_sid;
        const char* tu = aspreq_data.chargelog[0].tu;
        uint32_t cmatch = aspreq_data.cmatch[0];
        base::StringSplitter dev_info(td.aspreq_data.dev_tp, '-');

        //只对bes流量、单元百青藤、下载样式处理
        if (adv_data.ad_lib_src != F_TYPE_BES || !is_mt_in_config(download_mts, adv_data.mt_id)) {
            CDEBUG_LOG("adv[%lu] has not bes or ftype[%lu] not bes ftype or mt[%lu] not download", 
                    adv_data.idea_id, adv_data.ad_lib_src, adv_data.mt_id); 
            return 0;
        }
        
        // 流量不适合应用直投 关闭功能
        if (g_switches_on(zhitou_update_v1)) {
            uint32_t mode = 0;
            bool return_flag = false;

            std::tuple<uint32_t, const char*, const char*, uint32_t> keys[] = {
                {cmatch, app_sid, tu, adv_data.user_id},
                {cmatch, app_sid, "*", adv_data.user_id},
                {cmatch, "*", "*", adv_data.user_id},
                {0, "*", "*", adv_data.user_id},
                {cmatch, app_sid, tu, 0},
                {cmatch, app_sid, "*", 0},
                {cmatch, "*", "*", 0},
                {0, "*", "*", 0},
            };

            if (ZhitouMediaBlacklist::seek_any(keys, [&](const auto* item){
                    mode = item->mode();

                    CDEBUG_LOG("cmatch[%d] appsid[%s] tu[%s] userid[%d] hit zhitou_media_blakclist[%d]",
                            cmatch, app_sid, tu, adv_data.user_id, mode);
                    if (mode == ZHITOU_ALL) {
                        return_flag = true;
                    } else {
                        if (dev_info) {
                            std::string device_brand(dev_info.field(), dev_info.length());
                            
                            for (uint32_t i = 0; i < item->brands_size(); i++) {
                                std::string brand(item->brands(i).c_str());
                                if (device_brand.compare(brand) == 0) {
                                    return_flag = true;
                                    CDEBUG_LOG("adv[%u] brand[%s] hit brands", adv_data.user_id, device_brand.c_str());
                                    break;
                                }
                            }
                        }
                        return_flag = (mode == ZHITOU_WHITELIST) ^ return_flag;
                    }
                    return true;
                })) {
                if (return_flag) {
                    // 直投url存在时置空
                    if (!json_dict.get("zhitou_url").is_null()) {
                        json_dict["zhitou_url"] = "";
                    }
                    CDEBUG_LOG("cmatch[%d] appsid[%s] tu[%s] userid[%d] disable zhitou", 
                            cmatch, app_sid, tu, adv_data.user_id);
                    return 0;
                } else {
                    CDEBUG_LOG("cmatch[%d] appsid[%s] tu[%s] userid[%d] enable zhitou", 
                            cmatch, app_sid, tu, adv_data.user_id);
                }
            }
        }

        //zhitou_url为空串的情况 置为0
        if (g_switches_on(bes_zhitou_null_fix)) {
            if (json_dict.get("zhitou_url").is_null() ||
                    json_dict["zhitou_url"].c_str_len() == 0) {
                json_dict["zhitou_url"] = p_resource_pool->create<bsl::var::String>("0");
                CDEBUG_LOG("adv[%lu] plan_id[%lu] has no zhitou_url and set 0",
                        adv_data.user_id, adv_data.plan_id);
            } else {
                CDEBUG_LOG("parse zhitou url:adv[%lu] plan_id[%lu] get zhitou_url[%s]", adv_data.user_id,
                        adv_data.plan_id, json_dict["zhitou_url"].c_str()); 
            }
        }

        const char* ori_zhitou_url = json_dict["zhitou_url"].c_str();
        const char* zhitou_open_flag = "1";
        const char* zhitou_close_flag = "0";
        const string& default_zhitou_prefix = PD()->global_params_conf->default_zhitou_prefix();
        std::string zhitou_url_tmp;
        //zhitou_url为1 开启直投
        if (strcmp(ori_zhitou_url, zhitou_open_flag) == 0) {
            CDEBUG_LOG("adv userid[%lu] unit_id[%lu] ideaid[%lu] zhitou_url[%s] open zhitou",
                    adv_data.user_id, adv_data.unit_id, adv_data.idea_id, json_dict["zhitou_url"].c_str());
            // 包名存在 apkname, 默认zhutou_url前缀不为空， 拼接zhitou_url
            if (!json_dict["apk_name"].is_null() 
                    && json_dict["apk_name"].c_str_len() != 0 
                    && !default_zhitou_prefix.empty()) {
                zhitou_url_tmp.append(default_zhitou_prefix.c_str()).append(json_dict["apk_name"].c_str());
                //设置直投url
                json_dict["zhitou_url"] = p_resource_pool->create<bsl::var::String>(zhitou_url_tmp.c_str());
                CDEBUG_LOG("adv[%lu], use apkname[%s] and prefix[%s] set zhitou_url[%s]", 
                        adv_data.idea_id, json_dict["apk_name"].c_str(),
                        default_zhitou_prefix.c_str(), json_dict["zhitou_url"].c_str());
                return 0;
            } else {
                json_dict["zhitou_url"] = "";
                CDEBUG_LOG("adv[%lu] no apk_name[%s] or no zhitou_prefix[%s] set null",
                        adv_data.idea_id, json_dict["apk_name"].c_str(), default_zhitou_prefix.c_str());
            }
        } else if (strcmp(ori_zhitou_url, zhitou_close_flag) == 0) {
            //zhitou_url 为0， 不开启直投，将直投url置空
            json_dict["zhitou_url"] = "";
            CDEBUG_LOG("adv userid[%lu] unit_id[%lu] ideaid[%lu] not open zhitou, set null[%s]",
                    adv_data.user_id, adv_data.unit_id, adv_data.idea_id, json_dict["zhitou_url"].c_str());
        } else if (!json_dict["zhitou_url"].is_null() 
                && json_dict["zhitou_url"].c_str_len() != 0) {
            //zhitou_url已存在
            CDEBUG_LOG("adv userid[%lu] unit_id[%lu] ideaid[%lu] zhitou url[%s] already exists, skip",
                    adv_data.user_id, adv_data.unit_id, adv_data.idea_id, json_dict["zhitou_url"].c_str()); 
            return 0;
        } else {
            //zhitou_url为空
            CDEBUG_LOG("adv userid[%lu] unit_id[%lu] ideaid[%lu] no zhitou_url[%s]",
                    adv_data.user_id, adv_data.unit_id, adv_data.idea_id, json_dict["zhitou_url"].c_str());
        }

        //以下为暗投直投处理
        const feed::feedas::new_dict::z::ZhitouUrlWhitelistDict::V* zhitou_url_whitelist_dict_ptr = NULL;
        if ((zhitou_url_whitelist_dict_ptr = ZhitouUrlWhitelistDict::seek(adv_data.user_id)) != NULL) {
            //前缀不存在
            if (zhitou_url_whitelist_dict_ptr->url_prefix().empty()) {
                CDEBUG_LOG("userid[%lu] has not url_prefix", adv_data.user_id);
                return 0;
            }

            std::string zhitou_url_new(zhitou_url_whitelist_dict_ptr->url_prefix().c_str());
            //apk_name是否存在
            if (json_dict["apk_name"].is_null() ||
                json_dict["apk_name"].c_str_len() == 0) {
                
                //词典apk_name为空
                if (zhitou_url_whitelist_dict_ptr->apk_name().empty()) {
                    CDEBUG_LOG("userid[%lu] has not apk_name", adv_data.user_id);
                    return 0;
                }

                zhitou_url_new.append(zhitou_url_whitelist_dict_ptr->apk_name().c_str());
            } else {
                //apk_name存在
                zhitou_url_new.append(json_dict["apk_name"].c_str());
            }
 
            //设置直投url
            json_dict["zhitou_url"] = p_resource_pool->create<bsl::var::String>(zhitou_url_new.c_str());
            CDEBUG_LOG("the adv[%lu], set zhitou_url[%s]", adv_data.idea_id, json_dict["zhitou_url"].c_str());
            return 0;
        }
    } catch (...) {
        CWARNING_LOG("set whitelist zhitou url exception");
        return -1;
    }
    return 0;
}

//stage_name : adv_mt_json_process
//strategy_name : labels
extern char ZHITOU_DEVICE_URL_DICT[];
extern char ZHITOU_DEVICE_STORE_TAG_DICT[];
int add_zhitou_url(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    if (!g_switches_on(bes_zhitou_url)) {
        return 0;
    }
    if (q_ctx == NULL || p_resource_pool == NULL) {
        return 0;
    }
    try {
        ThreadData& td = TD(q_ctx);
        if (json_dict.get("zhitou_url").is_null() || json_dict["zhitou_url"].c_str_len() == 0) {
            CDEBUG_LOG("idea_id[%lu] has no zhitou_url or not bes", adv_data.idea_id);
            return 0;
        }

        
        if (g_switches_on(enable_storetag)) {
            base::StringSplitter device_info(td.aspreq_data.dev_tp, '-');
            const feed::feedas::new_dict::z::StoreTagDict::V* storetag_dict_ptr = NULL;
            if(device_info) {
                std::string device_brand_info(device_info.field(), device_info.length());
                if ((storetag_dict_ptr = StoreTagDict::seek(device_brand_info.c_str())) != NULL) {
                    uint64_t storetag = storetag_dict_ptr->onstoretag();
                    if (storetag & adv_data.on_store_tag) { // 按位与等于1表示对应商店上有上架
                        CDEBUG_LOG("the adv[%lu] has storetag on brand[%s], storetag [%lu] from dict, storetag [%lu] from adv", adv_data.idea_id, device_brand_info.c_str(), storetag, adv_data.on_store_tag);
                    } else {
                        CDEBUG_LOG("the adv[%lu] has no storetag on brand[%s], delete zhitou_url", adv_data.idea_id, device_brand_info.c_str());
                        del_json_key(json_dict, "zhitou_url");
                        return 0;
                    }
                }
            } else {
                del_json_key(json_dict, "zhitou_url");
                CDEBUG_LOG("adv[%lu], no brand info, delete zhitou_url", adv_data.idea_id);
                return 0;
            }
        }
        


        // bes流量下根据用户设备信息,直接跳转到厂商应用商店
        // 客户在业务端投放url为market://details?id=或gapps://ProductDetail/(三星)
        std::string wildcard_zhitou_url_prefix = PD()->global_params_conf->wildcard_zhitou_url_prefix();
        base::StringSplitter sp(wildcard_zhitou_url_prefix.c_str(), ',');
        while (sp) {
            std::string wildcard_url(sp.field(), sp.length());
            base::StringSplitter dev_info(td.aspreq_data.dev_tp, '-');
            if (dev_info) {
                std::string device_brand(dev_info.field(), dev_info.length());
                CDEBUG_LOG("get dev brand %s", device_brand.c_str());
                const feed::feedas::new_dict::z::ZhitouDeviceUrlDict::V* zhitou_url_dict_ptr = NULL;
                // 不同设备跳转到不同的应用商店中
                if ((zhitou_url_dict_ptr = ZhitouDeviceUrlDict::seek(device_brand.c_str())) != NULL) {
                    CDEBUG_LOG("set zhitou url wildcard [%s] with [%s]",
                          wildcard_url.c_str(), zhitou_url_dict_ptr->url_prefix().c_str());
                    // replace zhitou url
                    if (strncmp(json_dict["zhitou_url"].c_str(), wildcard_url.c_str(), wildcard_url.length()) == 0) {
                        std::string zhitou_url_new(json_dict["zhitou_url"].c_str());
                        size_t begin = zhitou_url_new.find(wildcard_url);
                        if (begin == std::string::npos) {
                            CWARNING_LOG("zhitou url dont include prefix, skip");
                            return 0;
                        }
                        zhitou_url_new.replace(begin, wildcard_url.length(), zhitou_url_dict_ptr->url_prefix().c_str());
                        json_dict["zhitou_url"] = p_resource_pool->create<bsl::var::String>(zhitou_url_new.c_str());
                        td.is_bes_zhitou_url = true;
                        adv_data.bes_zhitou_dev = device_brand;
                        CDEBUG_LOG("the adv[%lu], replace zhitou_url[%s]", adv_data.idea_id, json_dict["zhitou_url"].c_str());
                        return 0;
                    }
                }
            }
            ++sp;
        }
        del_json_key(json_dict, "zhitou_url");
        CDEBUG_LOG("the adv[%lu], dev %s delete zhitou_url", adv_data.idea_id, td.aspreq_data.dev_tp);
    } catch (...) {
        CWARNING_LOG("bes zhitou url replace exception");
        return -1;
    }
    return 0;
}

static const std::string XIAOMI_RSA_PRIVATE_KEY = "-----BEGIN RSA PRIVATE KEY-----\n\
MIIEpAIBAAKCAQEAruNFsIrZFds/C3jll1W8oKTd3uCQYfTyVF9Chea8fk4+PrLP\n\
h7hZCm9EgamK90z/nBI+AotqUWJ9wktTHjofyDPuNZs+S+wnZ3iBqjtJEmW3RnHV\n\
YKgQTW5TT8siHygK4ugDgd8X2dI0QC4tBNSEq+RuLvAhxyLHndpqqHvMirg7l4rX\n\
Ajt9TP7kbdLOakXw6K5PUDY/axVyFLjRpae3kyvfaF0LMQkTNc0Q8JmQORIrfvIU\n\
lsmFnbVglNhQseHc/Jcxr5stqy+aRbBp/0wApmZp5zEPrLFx8sjrsbrMXMtPO8VF\n\
YY34Ip1yO+DNKc1uy/ZjrQ4JrMoR+6a1+0H9MwIDAQABAoIBABy6Dj9yfzgc3F05\n\
DZVvKt3EVwF+J5k/j/KV9yphfULN/WF1I6uqd03Eex9FRyNaDX6IbJEkb2FQ6VFZ\n\
6BxF9eR/yzgY+QGll89iNwJMXLNd693xYthOoublIWAxALjXbfpZnAHgMF3CLn0A\n\
WLq7YdOOYR7qqNG5/8oJD43/T9jVJseZiCq8ju1tyoGcXZNcsqlALjttU0C4QiEE\n\
ZOHdhR0Ga7oVJuYGJ/rkIAhKYiPWWZ/ImyQBQnOSOFim5A3Z79RaALaNvX913FUf\n\
VWQc1n0LM6AxaHhysKNQ6GUvj+9XUDhdYuN+cqDM+/VExvmBHXqMhSSZVOLPiAVL\n\
j+WZw7ECgYEA1rT93DrQjfNw+SB8tgAzyR2Dzu/23sp6SBlnf+7vADZT6BMozr9i\n\
3FJwscr8YDK3eal65eNZe2hoJ+yxnDjSmxqdwKCBrhnmJ43p4ysNzXevR0ipW2vE\n\
QyMk+QYbrMhe6oN87PtpfBJ7n4CQMAV+2O+tTc6Dv/jidDUbHJN6yVkCgYEA0IXM\n\
XGSFICX08GGyGUbkhQP1UPFSH9Ld0zkQWj6wwA2wQhZs+jvtXcrXITxWqtjlxwTz\n\
RbTInMXrmmwxuPMmeZgdg/mpj51h/qsJdRP4UVbdW9ml9hUMEnDEFSZ5W0usEKOB\n\
77HylvQCOWk631c+Ra4CFVfh1lCoXQxmPC5O3WsCgYEAoivQ93BhKGbxNOrJ57pd\n\
YxHtBfgQUpVDKYQuvd3eHh3q4IbgMtEyPdHzFweH+q00EivmDQ/c/a6NxWItgR8W\n\
TFsdPmq9qKAdTFEPkStq4H//H2uNp+TNOByqh4GKk8ZAkwe/60u2kCVxxLcZsXvl\n\
JLxb/UH4F59IhJe8I6htfPkCgYBU7WmiZ75grZTpIqEq8li4ZDhR0zejhnqaQK+M\n\
UeQjFHApOoEAGdA/VxHvk2epBdXwDPAX/92FHIcsycwmi8Gr3GyJB/Irb+otkvOz\n\
H4MPfdWCR070vvW/vPXft1/N8zANRsrxGQS4voD5aQZ1WE8gihKHJtfwNcGcxCQP\n\
drzgKQKBgQCzh1f0vrvM8hnijMU5+eQ15GsuUOQMSiIpbHjyhPQYd8mT3X1SEsFi\n\
q7INvmj9GXcfBQW7oQp4+BqcpNSkMYnjV2nlHAAryvJahOoYPFbv947WyILcjgM9\n\
nTrCUvjoctgV6Zva/XqBaWAcDdvBtlk+l6hwvwyElb4ygwKC1B3uzA==\n\
-----END RSA PRIVATE KEY-----";
char XIAOMI_DEEPLINK_USERID_DICT[] = "xiaomi_deeplink_userid_dict";
//处理小米机型的下载类广告
int xiaomi_zhitou_url_process(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    (void) params;
    if (q_ctx == NULL || p_resource_pool == NULL) {
        return 0;
    }
    ThreadData& td = TD(q_ctx);
    const string& download_mts = PD()->global_params_conf->ssp_app_download_mts();
    //只在bes流量 针对下载类广告生效
    if (!g_switches_on(update_xiaomi_deeplink_url) || !is_mt_in_config(download_mts, adv_data.mt_id)) {
        CDEBUG_LOG("update_xiaomi_deeplink_url not open or not bes or mt not download");
        return 0;
    }
    //非小米机型
    if (!td._use_xiaomi_mobile) {
        CDEBUG_LOG("pv not use xiaomi brand", td._use_xiaomi_mobile);
        return 0;
    }
    //命中客户白名单
    if (XiaomiDeeplinkUseridDict::seek(adv_data.user_id) == NULL) {
        CDEBUG_LOG("adv[%lu] not in whitelist", adv_data.user_id);
        return 0;
    }
    //处理zhitou_url
    CDEBUG_LOG("xiaomi_zhitou_url_process start");
    try{
        std::string res_url_1 = "";
        std::string res_url_2 = "";
        //拼接格式：prefix + detailStyle& dmCode& id& sdkVersion& timeStamp&  sign
        //1. 添加prefix
        res_url_1.append(PD()->global_params_conf->xiaomi_prefix());
        CDEBUG_LOG("res1 append xiaomi_prefix[%s]", 
                PD()->global_params_conf->xiaomi_prefix().c_str());
        //2. 添加detailStyle
        res_url_1.append("detailStyle=")
                .append(PD()->global_params_conf->deeplink_detail_style()) 
                .append("&");
        res_url_2.append("detailStyle=")
                .append(PD()->global_params_conf->deeplink_detail_style()) 
                .append("&");
        CDEBUG_LOG("res1 res2 append detailStyle[%s]", 
                PD()->global_params_conf->deeplink_detail_style().c_str());
        //3. 添加dmcode
        res_url_1.append("dmCode=")
                .append(PD()->global_params_conf->xiaomi_dmcode())
                .append("&");
        res_url_2.append("dmCode=")
                .append(PD()->global_params_conf->xiaomi_dmcode())
                .append("&");
        CDEBUG_LOG("res1 res2 append dmCode[%s]", 
                PD()->global_params_conf->xiaomi_dmcode().c_str());
        //4. 添加id
        res_url_1.append("id=")
                .append(json_dict["apk_name"].c_str())
                .append("&");
        res_url_2.append("id=")
                .append(json_dict["apk_name"].c_str())
                .append("&");
        CDEBUG_LOG("res1 res2 append id[%s]", json_dict["apk_name"].c_str());
        //5. 添加sdk版本号
        res_url_1.append("sdkVersion=")
                .append(td.aspreq_data.app_version).append("&");
        res_url_2.append("sdkVersion=")
                .append(td.aspreq_data.app_version).append("&");
        CDEBUG_LOG("res1 res2 append sdkversion[%s]", td.aspreq_data.app_version);
        //6. 添加媒体包名
        if (g_switches_on(bes_xiaomi_package_name)) {
            const cm::Mobile& mobile = td.aspreq_data.adx_trans_req.mobile();
            res_url_2.append("senderPackageName=")
                    .append(mobile.app_identifier().c_str())
                    .append("&");
            CDEBUG_LOG("res2 append new senderPackageName[%s]", 
                    mobile.app_identifier().c_str());
        } else {
            res_url_2.append("senderPackageName=")
                    .append(td.aspreq_data.app_pkg_name)
                    .append("&");
            CDEBUG_LOG("res2 append senderPackageName[%s]", td.aspreq_data.app_pkg_name);
        }
        //7. 添加时间戳
        std::string cur_timestamp_str = std::to_string(get_us_time() / 1000);
        if (FLAGS_bda_test) {
            cur_timestamp_str = "1616730343807";
        }
        res_url_1.append("timeStamp=").append(cur_timestamp_str);
        res_url_2.append("timeStamp=").append(cur_timestamp_str);
        CDEBUG_LOG("res1 res2 timeStamp[%s]", cur_timestamp_str.c_str());

        CDEBUG_LOG("generate res_url_1:[%s] res_url_2:[%s]", res_url_1.c_str(), res_url_2.c_str());
        
        //使用sha256算法，通过密钥a对上面生成的url进行加密
        const string& secret_key_a = PD()->global_params_conf->xiaomi_key_a();
        CDEBUG_LOG("get xiaomi_key_a[%s]", secret_key_a.c_str());
        std::string sha256_res;
        if (!gen_hmac_sha256(res_url_2, secret_key_a, sha256_res)) {
            CDEBUG_LOG("gen sha256 failed!");
            return 0;
        }
        CDEBUG_LOG("gen sha256 res:[%s]", sha256_res.c_str());
        
        //使用rsa算法，通过密钥b对上面的加密串二次加密
        CDEBUG_LOG("get XIAOMI_RSA_PRIVATE_KEY[%s]", XIAOMI_RSA_PRIVATE_KEY.c_str());
        std::string rsa_res;
        if (!gen_RSA_str(sha256_res, XIAOMI_RSA_PRIVATE_KEY, rsa_res)) {
            CDEBUG_LOG("gen rsa failed");
            return 0;
        }
        CDEBUG_LOG("gen rsa res:[%s]", rsa_res.c_str());
        
        //url_encode编码
        char url_encoded_res[MAX_STR_BUFF_LEN*2] = {0};
        size_t rsa_res_len = rsa_res.length();
        if (url_encode(rsa_res.c_str(), rsa_res_len, url_encoded_res, MAX_STR_BUFF_LEN*2) <= 0) {
            CDEBUG_LOG("get url_encode str failed");
            return 0;
        }
        std::string url_encoded_res_str = url_encoded_res;
        CDEBUG_LOG("gen url_encode res:[%s]", url_encoded_res_str.c_str());

        //最终跳转url：res_url_1 + url_encoded_res
        res_url_1.append("&sign=").append(url_encoded_res_str);
        json_dict["zhitou_url"] = p_resource_pool->create<bsl::var::String>(res_url_1.c_str());
        CDEBUG_LOG("set adv[%lu] final zhitou_url:[%s]", 
                adv_data.idea_id, json_dict["zhitou_url"].c_str());            
    } catch (...) {
        CWARNING_LOG("xiaomi_zhitou_url_process exception");
        return -1;
    }
    return 0;
}
//stage_name : adv_mt_json_process
//strategy_name : labels
extern char POP_VIEW_BLACKLIST_DICT[];
int cal_pop_view_time(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    if (!g_switches_on(enable_cal_pop_view_time)) {
        return 0;
    }
    if (q_ctx == NULL || p_resource_pool == NULL) {
        return 0;
    }
    // 判断srcid
    int src_id = TD(q_ctx).aspreq_data.src_id[0];
    if (!PD()->global_params_conf->has_pop_view_time_srcids() || !is_src_in_config(PD()->global_params_conf->pop_view_time_srcids(), src_id)) {
        CDEBUG_LOG("srcid[%d] not in pop_view_time_srcids", src_id);
        return 0;
    }

    // 判断os
    int os_id = TD(q_ctx).aspreq_data.os_id;
    if (!PD()->global_params_conf->has_pop_view_time_os() || !is_src_in_config(PD()->global_params_conf->pop_view_time_os(), os_id)) {
        CDEBUG_LOG("os_id[%d] not in pop_view_time_os", os_id);
        return 0;
    }

    // 判断mt
    if (!PD()->global_params_conf->has_pop_view_time_mts() || !is_src_in_config(PD()->global_params_conf->pop_view_time_mts(), adv_data.mt_id)) {
        CDEBUG_LOG("mt_id[%u] not in pop_view_time_mt", adv_data.mt_id);
        return 0;
    }

    bsl::var::Dict& policy_dict = p_resource_pool->create<bsl::var::Dict>();
    policy_dict.clear();

    //  尾帧暂时由配置控制 后续策略化
    //  >0是正常值, -1功能关闭 其他值不下发由render 控制
    if (PD()->global_params_conf->tail_show() > 0 || PD()->global_params_conf->tail_show() == -1) {
        policy_dict["tail_show"] = p_resource_pool->create<bsl::var::Int32>(PD()->global_params_conf->tail_show());
        CDEBUG_LOG("idea[%lu] set tail_show[%d]", adv_data.idea_id, policy_dict["tail_show"].to_int32());
    }

    int32_t pop_view_time = 0;
    int32_t duration = 0;
    if (!json_dict["duration"].is_null()) {
        duration = json_dict["duration"].to_int32();
    }
    if (duration <= 0) {
        CWARNING_LOG("ideaid[%lu] duration <=0", adv_data.idea_id);
        return -1;
    }
    bool is_rand_time = false;

    if (is_rand_time) {
        // 随机范围[min, max) max代表不出
        uint32_t rand_min = PD()->global_params_conf->pop_time_random_min();
        uint32_t rand_max = PD()->global_params_conf->pop_time_random_max();

        if (rand_max < rand_min) {
            CWARNING_LOG("random pop time setting wrong: max[%u] < min[%u]", rand_max, rand_min);
            return -1;
        }
        rand_max = rand_max > duration ? duration : rand_max;
        if (rand_min >= duration) {
            pop_view_time = -1;
        } else {
            pop_view_time = std::rand() % (rand_max - rand_min + 1) + rand_min;
            //  用max代表不出浮层
            if (pop_view_time == rand_max) {
                pop_view_time = -1;
            }
            if (FLAGS_bda_test) {
                pop_view_time = 10;
            }
        }
        CDEBUG_LOG("random pop time in [%u, %u) pop_time[%d] duration[%d]", rand_min, rand_max, pop_view_time, duration);
    //  >0是正常值, -1功能关闭, 0基于浮层弹出时机计算 其他值不下发由render 控制
    } else if (PD()->global_params_conf->pop_view_time() > 0 || PD()->global_params_conf->pop_view_time() == -1) {
        pop_view_time = PD()->global_params_conf->pop_view_time();
    } else if (PD()->global_params_conf->pop_view_time() == 0 && adv_data.is_need_eplayq) {
        try {
            if (PD()->global_params_conf->has_pop_view_time_eplayq_infos()) {
                std::string pop_view_time_eplayq_infos = PD()->global_params_conf->pop_view_time_eplayq_infos();
                // 循环取参数计算pop view time
                for (base::StringSplitter s(pop_view_time_eplayq_infos.c_str(), '#'); s; ++s) {
                    std::string qinfo(s.field(), s.length());
                    uint32_t q_bound = 0;
                    double q_weight = 0.0;
                    double q_bias = 0.0;
                    uint32_t index = 0;
                    for (base::StringSplitter sp(qinfo.c_str(), ','); sp; ++sp) {
                        std::string cur_str(sp.field(), sp.length());
                        if (index == 0) {
                            q_bound = boost::lexical_cast<uint32_t>(cur_str.c_str());
                        } else if (index == 1) {
                            q_weight = boost::lexical_cast<double>(cur_str.c_str());
                        } else if (index == 2) {
                            q_bias = boost::lexical_cast<double>(cur_str.c_str());
                        }
                        ++index;
                    }
                    if (index < 3) {
                        CWARNING_LOG("pop_view_time_eplayq_infos[%d] format wrong!", index);
                        continue;
                    }
                    if (adv_data.eplayq <= q_bound) {
                        pop_view_time = (int32_t)(adv_data.eplayq * q_weight + q_bias);
                        CDEBUG_LOG("idea[%lu] pop_view_time[%d]: eplayq[%u] weight[%f] bias[%f]", adv_data.idea_id, pop_view_time, adv_data.eplayq, q_weight, q_bias);
                        break;
                    }
                }
            } else {
                CWARNING_LOG("not set pop_view_time_eplayq_infos");
                return -1;
            }

            // 从参数取pop view time min 
            if (PD()->global_params_conf->has_pop_view_time_min()) {
                if (pop_view_time < PD()->global_params_conf->pop_view_time_min()) {
                    CDEBUG_LOG("idea[%lu] ori pop_view_time[%d] too small, set as [%d]", adv_data.idea_id, pop_view_time, PD()->global_params_conf->pop_view_time_min());
                    pop_view_time = PD()->global_params_conf->pop_view_time_min();
                }
            }

            // 从参数取pop view time max
            if (PD()->global_params_conf->pop_view_time_max() > 0) {
                if (pop_view_time > PD()->global_params_conf->pop_view_time_max()) {
                    CDEBUG_LOG("idea[%lu] ori pop_view_time[%d] too large, set as [%d]", adv_data.idea_id, pop_view_time, PD()->global_params_conf->pop_view_time_max());
                    pop_view_time = PD()->global_params_conf->pop_view_time_max();
                }
            // 从参数取pop view time max(duration - gap)
            } else if (PD()->global_params_conf->has_pop_view_time_max_gap()) {
                int32_t max_gap = PD()->global_params_conf->pop_view_time_max_gap();
                if (pop_view_time > (duration - max_gap)) {
                    CDEBUG_LOG("idea[%lu] ori pop_view_time[%d] too large, set [%d] before duration[%d] end", adv_data.idea_id, pop_view_time, PD()->global_params_conf->pop_view_time_max_gap(), duration);
                    pop_view_time = duration - max_gap;
                }
            }
        } catch (const bsl::Exception &cre) {
            CWARNING_LOG("bsl except msg:%s", cre.what());
            CWARNING_LOG("bsl except stack:%s", cre.stack());
            return -1;
        } catch (...) {
            CWARNING_LOG("other except");
            return -1;
        }
    }

    std::string pop_srcid_list = PD()->global_params_conf->user_pop_srcids();
    if (g_switches_on(enable_user_pop_block) && is_src_in_config(pop_srcid_list, src_id) &&
            params->has_pop_confi_eshow() && params->has_pop_close_epsilon()) {
        int32_t pop_confi_eshow = params->pop_confi_eshow();
        double pop_close_epsilon = params->pop_close_epsilon();
        int32_t pop_eshow_sum = TD(q_ctx)._user_pop_sum.sum_pop_eshow;
        int32_t pop_close_sum = TD(q_ctx)._user_pop_sum.sum_pop_close;
        if (pop_eshow_sum > 0 && pop_eshow_sum >= pop_confi_eshow) {
            double close_ratio = (double)pop_close_sum / (double)pop_eshow_sum;
            if (close_ratio >= pop_close_epsilon) {
                pop_view_time = -1;
                policy_dict["pop_block"] = p_resource_pool->create<bsl::var::Int32>(1);
                CDEBUG_LOG("adv[%lu] pop close ratio [%f] hit pop close strategy", adv_data.idea_id, close_ratio);
            }
        }
    }	
    if ((pop_view_time > 0 && pop_view_time < duration) || pop_view_time == -1) {
        policy_dict["popover_show"] = p_resource_pool->create<bsl::var::Int32>(pop_view_time);
        CDEBUG_LOG("idea[%lu] set pop_view_time[%d]", adv_data.idea_id, policy_dict["popover_show"].to_int32());
    }
    // 乘系数换单位 与端上对齐
    int32_t duration_w = duration * PD()->global_params_conf->btn_time_w();

    //  >0是正常值, -1功能关闭, 0基于浮层弹出时机计算 其他值不下发由render 控制
    if ((PD()->global_params_conf->btn_show_time() > 0 && PD()->global_params_conf->btn_show_time() < duration_w)
            || PD()->global_params_conf->btn_show_time() == -1) {
        policy_dict["btn_show"] = p_resource_pool->create<bsl::var::Int32>(PD()->global_params_conf->btn_show_time());
        CDEBUG_LOG("idea[%lu] set btn_show[%d]", adv_data.idea_id, policy_dict["btn_show"].to_int32());
    } else if (PD()->global_params_conf->btn_show_time() == 0) {
        int32_t btn_show_time = pop_view_time * PD()->global_params_conf->btn_time_w() - PD()->global_params_conf->btn_show_time_gap();
        if (btn_show_time > 0 && btn_show_time < duration_w) {
            policy_dict["btn_show"] = p_resource_pool->create<bsl::var::Int32>(btn_show_time);
            CDEBUG_LOG("idea[%lu] set btn_show[%d]", adv_data.idea_id, policy_dict["btn_show"].to_int32());
        } else {
            CWARNING_LOG("cal btn_show <= 0 or btn_show_time >= duration");
        }
    }

    if ((PD()->global_params_conf->btn_enhanced_time() > 0 && PD()->global_params_conf->btn_enhanced_time() < duration_w)
            || PD()->global_params_conf->btn_enhanced_time() == -1) {
        policy_dict["btn_enhanced"] = p_resource_pool->create<bsl::var::Int32>(PD()->global_params_conf->btn_enhanced_time());
        CDEBUG_LOG("idea[%lu] set btn_enhanced[%d]", adv_data.idea_id, policy_dict["btn_enhanced"].to_int32());
    } else if (PD()->global_params_conf->btn_enhanced_time() == 0) {
        int32_t btn_enhanced_time = pop_view_time * PD()->global_params_conf->btn_time_w() - PD()->global_params_conf->btn_enhanced_time_gap();
        if (btn_enhanced_time > 0 && btn_enhanced_time < duration_w) {
            policy_dict["btn_enhanced"] = p_resource_pool->create<bsl::var::Int32>(btn_enhanced_time);
            CDEBUG_LOG("idea[%lu] set btn_enhanced[%d]", adv_data.idea_id, policy_dict["btn_enhanced"].to_int32());
        } else {
            CWARNING_LOG("cal btn_enhanced <= 0 or btn_enhanced_time >= duration");
        }
    }

    if (policy_dict.size() > 0) {
        json_dict["policy"] = p_resource_pool->create<bsl::var::Dict>(policy_dict);
    }
    return 0;
}


char VIDEO_BUTTON_COLOR_FRAME_DICT[] = "video_button_color_frame_dict";
char VIDEO_BUTTON_COLOR_ICON_DICT[] = "video_button_color_icon_dict";
int cal_button_color(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    
    if (q_ctx == NULL || p_resource_pool == NULL) {
        return 0;
    }
    int color_type = -1;
    int flag = 0;
    if (json_dict["video_url"].is_null() || json_dict["user_portrait"].is_null()) {
        return 0;
    }
    if (!json_dict["video_url"].is_null() && g_switches_on(enable_video_button_color_by_frame)) {
        uint64_t key =  get_creat_sign64(json_dict["video_url"].c_str());
        color_type = 1;
        const feed::feedas::new_dict::z::VideoButtonColorByFrame::V* video_button_color_by_frame_ptr = NULL;
        if ((video_button_color_by_frame_ptr = VideoButtonColorByFrame::seek(key)) != NULL) {
            CDEBUG_LOG("video button color by frame execute");
            try {
                int pop_time = 0;
                if (!json_dict["policy"].is_null() && !json_dict["policy"]["popover_show"].is_null()) {
                    pop_time = json_dict["policy"]["popover_show"].to_int32();
                }
                std::string select_color = "";
                int min_gap = 100;
                if (!json_dict["duration"].is_null()) {
                    min_gap = json_dict["duration"].to_int32();
                }
                std::string button_color_list = video_button_color_by_frame_ptr->button_color_list().c_str();
                if (!button_color_list.empty()) {
                    base::StringSplitter color_list_iter(button_color_list.c_str(), '@@');
                    std::vector<std::string> temp_vector;
                    while (color_list_iter) {
                        std::string color(color_list_iter.field(), color_list_iter.length());
                        temp_vector.push_back(color);
                        ++color_list_iter;
                    }
                    for (int index =0; index < temp_vector.size(); index ++) {
                        int count = 0;
                        int color_time  = 0;
                        std::string color = "";
                        for (base::StringSplitter sp(temp_vector[index].c_str(), '_'); sp; ++sp) {
                            std::string cur_str(sp.field(), sp.length());
                            if (count == 0) {
                                color_time = boost::lexical_cast<int32_t>(cur_str.c_str());
                            } 
                            if (count == 1) {
                                color = cur_str.c_str();
                            }
                            count++;
                        }
                        int gap = pop_time - color_time;
                        CDEBUG_LOG("the gap =[%d]", gap);
                        if (gap < 0) {
                            gap = gap * (-1);
                        }
                        if (gap < min_gap ) {
                            min_gap = gap;
                            select_color = color; 
                            CDEBUG_LOG("the select color =[%s]", select_color.c_str());
                        }
                    }
                }
                if (!select_color.empty()) {
                    if (!json_dict.is_null() && !json_dict["policy"].is_null()) {
                        json_dict["policy"]["btn_background_color"] = p_resource_pool->create<bsl::var::String>(select_color.c_str());
                        json_dict["policy"]["color_type"] = p_resource_pool->create<bsl::var::Int32>(color_type);

                    } else {
                        bsl::var::Dict& policy_dict = p_resource_pool->create<bsl::var::Dict>();
                        policy_dict.clear();
                        policy_dict["btn_background_color"] = p_resource_pool->create<bsl::var::String>(select_color.c_str());
                        policy_dict["color_type"] = p_resource_pool->create<bsl::var::Int32>(color_type);

                        if (policy_dict.size() > 0) {
                            json_dict["policy"] = p_resource_pool->create<bsl::var::Dict>(policy_dict);
                        }
                    }
                    flag = 1;
                    CDEBUG_LOG("video =[%s] pop time =[%d] button color display by frame =[%s]",
                        json_dict["video_url"].c_str(), pop_time, json_dict["policy"]["btn_background_color"].c_str());

                } else {
                    CDEBUG_LOG("the video=[%s] has not  frame color", json_dict["video_url"].c_str());
                }
                
            } catch (...) {
                CWARNING_LOG("change json dict  add button color failed");
            }
        } else {
            CDEBUG_LOG("video url =[%s] and key [%lu] not hit", json_dict["video_url"].c_str(),key);
        }
    }
    if(flag != 1 && !json_dict["user_portrait"].is_null() && g_switches_on(enable_video_button_color_by_icon)) {
        uint64_t key =  get_creat_sign64(json_dict["user_portrait"].c_str()); 
        color_type = 2;
        const feed::feedas::new_dict::z::VideoButtonColorByIcon::V* video_button_color_by_icon_ptr = NULL;
        if ((video_button_color_by_icon_ptr = VideoButtonColorByIcon::seek(key)) != NULL) {
            CDEBUG_LOG("video button color by icon execute");
            try {
                std::string select_color = video_button_color_by_icon_ptr->button_color().c_str();
                if (!select_color.empty()) {
                    if (!json_dict["policy"].is_null()) {
                        json_dict["policy"]["btn_background_color"] = p_resource_pool->create<bsl::var::String>(select_color.c_str());
                        json_dict["policy"]["color_type"] = p_resource_pool->create<bsl::var::Int32>(color_type);

                    } else {
                        bsl::var::Dict& policy_dict = p_resource_pool->create<bsl::var::Dict>();
                        policy_dict.clear();
                        policy_dict["btn_background_color"] = p_resource_pool->create<bsl::var::String>(select_color.c_str());
                        policy_dict["color_type"] = p_resource_pool->create<bsl::var::Int32>(color_type);

                        if (policy_dict.size() > 0) {
                            json_dict["policy"] = p_resource_pool->create<bsl::var::Dict>(policy_dict);
                        }
                    }
                    CDEBUG_LOG("video =[%s] button color display by icon =[%s]",
                        json_dict["video_url"].c_str(), json_dict["policy"]["btn_background_color"].c_str());

                } 
            }catch (...) {
                CWARNING_LOG("change json dict  add button color failed");
            }
        } else {
             CDEBUG_LOG("icon url =[%s] and key [%lu] not hit", json_dict["user_portrait"].c_str(),key);
        }
    }
    
    return 0;
    
}

//stage_name : adv_mt_json_process
//strategy_name : labels
char VIDEO_MAX_SPLIT_DICT[] = "video_max_split_dict";
char CROPPED_VIDEO_DICT[] = "cropped_video_dict";
int video_max_front(
        im::remix::QueryContext *q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    if (q_ctx == NULL || p_resource_pool == NULL || !params) {
        return 0;
    }
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;

    std::string max_split_netype_block_srcids = params->max_split_netype_block_srcids();
    if (is_src_in_config(max_split_netype_block_srcids, adv_data.src_id)) {
        std::string net_whitelist = params->max_front_net_white_list();
        if (!is_src_in_config(net_whitelist, aspreq_data.nettype)) {
            CDEBUG_LOG("adv[%lu] is not allowed and escape video max", adv_data.idea_id);
            return 0;
        }
    }

    CDEBUG_LOG("video_max_front execute");
    const std::string& cropped_video_update_srcids = params->cropped_video_update_srcids();
    if (g_switches_on(cropped_video_update)
        && is_src_in_config(cropped_video_update_srcids, adv_data.src_id)) {
        CDEBUG_LOG("adv[%lu] cropped_video_update execute", adv_data.idea_id);
        //check DYNC switches on and adv_data->srcid is in the list
        if (json_dict["duration"].is_null() || json_dict["video_file_size"].is_null() 
                || json_dict["videoid"].is_null() || json_dict["video_url"].is_null()) {
            CDEBUG_LOG("adv[%lu] info is incomplete", adv_data.idea_id);
            return -1;
        }
        const ShowSrcExpDesc* show_src_exp_conf = PD()->get_show_control_src_exp_desc(adv_data.src_id);
        int32_t max_duration = 30;
        if (g_switches_on(huawei_sixty_update) && aspreq_data.max_video_duration > 0){
            max_duration = aspreq_data.max_video_duration;
        }
        else if (show_src_exp_conf != NULL){
            max_duration = show_src_exp_conf->video_split_max_duration();
        }
        if (json_dict["duration"].to_int32() <= max_duration && json_dict["duration"].to_int32() > 0){
            CDEBUG_LOG("adv[%lu] skip cropped_video_update for the qualified duration", adv_data.idea_id);
            return 0;
        } else {
            const feed::feedas::new_dict::z::CroppedVideoDict::V* cropped_video_res_ptr = NULL;
            cropped_video_res_ptr = CroppedVideoDict::seek(json_dict["video_url"].c_str(), adv_data.src_id);
            if (cropped_video_res_ptr != NULL){
                //get the cropped video info
                CDEBUG_LOG("adv[%lu] hits the cropped video dict", adv_data.idea_id);
                const char* new_url = cropped_video_res_ptr->new_url().c_str();
                int32_t new_duration = cropped_video_res_ptr->duration();
                //int32_t new_videoid = cropped_video_res_ptr->videoid();
                int32_t new_video_file_size = cropped_video_res_ptr->video_file_size();
                if (new_duration <= max_duration && new_duration > 0 && new_video_file_size > 0){
                    //the normal cropped video info
                    CDEBUG_LOG("adv[%lu] get the normal cropped video info", adv_data.idea_id);
                    json_dict["video_url"] =  p_resource_pool->create<bsl::var::String>(new_url);
                    json_dict["duration"] = p_resource_pool->create<bsl::var::Int32>(new_duration);
                    //json_dict["videoid"] = p_resource_pool->create<bsl::var::Int32>(new_videoid);
                    json_dict["video_file_size"] = p_resource_pool->create<bsl::var::Int32>(new_video_file_size);
                    //adv_data.videoid = to_string(new_videoid);
                    adv_data.video_duration = new_duration;
                    adv_data.video_file_size = new_video_file_size;
                    CDEBUG_LOG("cropped_video_update json_dict idea_id[%lu],video_url[%s],duration[%u],videoid[%u],video_file_size[%u]",
                        adv_data.idea_id, 
                        json_dict["video_url"].c_str(),
                        json_dict["duration"].to_int32(), 
                        json_dict["videoid"].to_int32(),
                        json_dict["video_file_size"].to_int32());
                    return 0;
                } else {
                    //get a abnormal video info
                    CDEBUG_LOG("adv[%lu] skip the abnormal cropped video", adv_data.idea_id);
                    adv_data.is_json_invalid = true;
                    return 0;
                }
            } else {
                //dict has no relative cropped vdieo info
                CDEBUG_LOG("adv[%lu] no relative cropped video in dict", adv_data.idea_id);
                adv_data.is_json_invalid = true;
                return 0;
            }
        }
    }
    // Read show_src_exp_conf
    const ShowSrcExpDesc* show_src_exp_conf = PD()->get_show_control_src_exp_desc(adv_data.src_id);
    int32_t limit_duration = show_src_exp_conf->video_split_limit_duration();
    int32_t max_duration = show_src_exp_conf->video_split_max_duration();
    // Read old json field
    int32_t duration = 0;
    std::string ori_url;
    std::string ori_poster;
    int32_t ori_videoid = 0;
    std::string new_url;
    int32_t new_duration = 0;
    int32_t new_videoid = 0;
    bool if_hit_dict = false;
    if (!json_dict["duration"].is_null() && !json_dict["video_url"].is_null()
            && !json_dict["poster"].is_null() && !json_dict["videoid"].is_null()) {
        duration = json_dict["duration"].to_int32();
        ori_url = json_dict["video_url"].c_str();
        ori_poster = json_dict["poster"].c_str();
        ori_videoid = json_dict["videoid"].to_int32();
    }
    if (duration <= 0) {
        CWARNING_LOG("ideaid[%lu] duration <=0", adv_data.idea_id);
        return -1;
    }
    // Read dict with key url & srcid
    const feed::feedas::new_dict::z::VideoMaxSplitDict::V* video_max_split_res_ptr = NULL;
    if ((video_max_split_res_ptr = VideoMaxSplitDict::seek(ori_url.c_str(),
            adv_data.src_id)) != NULL) {
        if_hit_dict = true;
        new_url = video_max_split_res_ptr->new_url().c_str();
        new_duration = video_max_split_res_ptr->duration();
        new_videoid = video_max_split_res_ptr->videoid();
        if (new_duration < 0) {
            CWARNING_LOG("ideaid[%lu] front duration <=0", adv_data.idea_id);
            return -1;
        }
    } else {
        // drop ad whose duration larger than max duration
        std::string max_split_duration_limit_srcids = params->max_split_duration_limit_srcids();
        if (duration > max_duration && is_src_in_config(max_split_duration_limit_srcids, adv_data.src_id)) {
            CWARNING_LOG("video duration of adv[%lu] is larger than max duration and will be droped",
                adv_data.idea_id);
            adv_data.is_json_invalid = true;
            return -1;
        }
        new_url = ori_url;
        new_duration = duration;
        new_videoid = ori_videoid;
    }
    // Add new field
    if (json_dict["video_front"].is_null()) {
        bsl::var::Dict& item_dict = p_resource_pool->create<bsl::var::Dict>();
        json_dict["video_front"] = p_resource_pool->create<bsl::var::Dict>(item_dict);
    }
    json_dict["video_front"]["video_url"] = p_resource_pool->create<bsl::var::String>(new_url.c_str());
    json_dict["video_front"]["duration"] = p_resource_pool->create<bsl::var::Int32>(new_duration);
    json_dict["video_front"]["poster"] = p_resource_pool->create<bsl::var::String>(ori_poster.c_str());
    json_dict["video_front"]["start_frame"] = p_resource_pool->create<bsl::var::String>(ori_poster.c_str());
    json_dict["video_front"]["videoid"] = p_resource_pool->create<bsl::var::Int32>(new_videoid);

    if (!json_dict["item"].is_null()) {
        if (json_dict["item"].size() > 0) {
            if (!json_dict["item"][0]["url"].is_null()) {
                json_dict["video_front"]["poster"] = json_dict["item"][0]["url"];
                json_dict["video_front"]["start_frame"] = json_dict["item"][0]["url"];
                CDEBUG_LOG("adv[%lu] use new split poster", adv_data.idea_id);
            }
        }  
    } else if (!json_dict["pictures"].is_null()) {
        if (json_dict["pictures"].size() > 0) {
            if (!json_dict["pictures"][0]["image"].is_null()) {
                json_dict["video_front"]["poster"] = json_dict["pictures"][0]["url"];
                json_dict["video_front"]["start_frame"] = json_dict["pictures"][0]["url"];
                CDEBUG_LOG("adv[%lu] use new split poster", adv_data.idea_id);
            }
        }
    }

    if (if_hit_dict) {
        json_dict["video_split_type"] = p_resource_pool->create<bsl::var::Int32>(1);
        CDEBUG_LOG("adv[%lu] use video_split_dict_first", adv_data.idea_id);
    } else if (new_duration <= limit_duration && duration <= limit_duration) {
        json_dict["video_split_type"] = p_resource_pool->create<bsl::var::Int32>(0);
    } else if (new_duration <= limit_duration && duration > limit_duration) {
        json_dict["video_split_type"] = p_resource_pool->create<bsl::var::Int32>(1);
    } else if (new_duration > limit_duration && duration > limit_duration) {
        json_dict["video_split_type"] = p_resource_pool->create<bsl::var::Int32>(2);
    } else {
        json_dict["video_split_type"] = p_resource_pool->create<bsl::var::Int32>(3);
    }
    CDEBUG_LOG("video_max_split adv[%lu],video_url[%s],duration[%u],poster[%s],start_frame[%s],videoid[%u]",
        adv_data.idea_id, json_dict["video_front"]["video_url"].c_str(),
        json_dict["video_front"]["duration"].to_int32(), json_dict["video_front"]["poster"].c_str(),
        json_dict["video_front"]["start_frame"].c_str(), json_dict["video_front"]["videoid"].to_int32());
    return 0;
    
}

//stage_name : adv_mt_json_process
////strategy_name : labels
char VIDEO_MAX_BLACKLIST[] = "video_max_blacklist";
char VIDEO_MAX_WHITELIST[] = "video_max_whitelist";
int video_max_black_and_white(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    if (q_ctx == NULL || p_resource_pool == NULL) {
        return 0;
    }

    CDEBUG_LOG("video_max_black_and_white execute");
    std::string max_list_type;
    if (VideoMaxBlacklist::seek(adv_data.idea_id) != NULL) {
        CDEBUG_LOG("adv[%lu] hit idea id blacklist", adv_data.idea_id);
        max_list_type = "1";
    } else if (VideoMaxWhitelist::seek(adv_data.user_id, 1) != NULL) {
        CDEBUG_LOG("adv[%lu] hit user id whitelist", adv_data.idea_id);
        max_list_type = "2";
    } else if (VideoMaxWhitelist::seek(adv_data.plan_id, 2) != NULL) {
        CDEBUG_LOG("adv[%lu] hit plan id whitelist", adv_data.idea_id);
        max_list_type = "2";
    } else if (VideoMaxWhitelist::seek(adv_data.unit_id, 3) != NULL) {
        CDEBUG_LOG("adv[%lu] hit unit id whitelist", adv_data.idea_id);
        max_list_type = "2";
    } else {
        CDEBUG_LOG("adv[%lu] hit nothing", adv_data.idea_id);
        max_list_type = "0";
    }

    try {
        if (json_dict["policy"].is_null()) {
            bsl::var::Dict& item_dict = p_resource_pool->create<bsl::var::Dict>();
            item_dict.clear();
            item_dict["max_entry_type"] = p_resource_pool->create<bsl::var::String>(max_list_type.c_str());
            json_dict["policy"] = p_resource_pool->create<bsl::var::Dict>(item_dict);
        } else {        
            json_dict["policy"]["max_entry_type"] = p_resource_pool->create<bsl::var::String>(max_list_type.c_str());
        }
    } catch (...) {
        CDEBUG_LOG("change json dict max_list_type failed");
    }
    return 0;
}

//stage_name : adv_mt_json_process
//strategy_name : labels
extern char VIDEO_MAX_IMAGE_DICT[];
int video_max_image(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    if (q_ctx == NULL || p_resource_pool == NULL) {
        return 0;
    }
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;

    std::string video_max_image_srcids = PD()->global_params_conf->video_max_image_srcids();
    std::string video_max_image_mtids = PD()->global_params_conf->video_max_image_mtids();

    int src_id = adv_data.src_id;
    if (!is_src_in_config(video_max_image_srcids, src_id)){
        CDEBUG_LOG("src_id[%u] not hit", src_id);
        return 0;
    }

    uint32_t mt_id = adv_data.mt_id;
    if (mt_id <= 0 || ! is_src_in_config(video_max_image_mtids, mt_id)) {
        CDEBUG_LOG("the mt id is[%u] not hit", adv_data.mt_id);
        return 0;
    }

    CDEBUG_LOG("video_max_image execute");
    const feed::feedas::new_dict::z::VideoMaxImageDict::V* video_max_image_res_ptr = NULL;
    if ((video_max_image_res_ptr = VideoMaxImageDict::seek(adv_data.idea_id)) == NULL) {
        CDEBUG_LOG("video_max_image_dict idea_id[%lu] not hit", adv_data.idea_id);
        return 0;
    }

    try {
        json_dict["video_background_image"] = p_resource_pool->create<bsl::var::String>(
            video_max_image_res_ptr->background_image().c_str());

        CDEBUG_LOG(
            "video_max_image_dict idea_id[%lu],background_image[%s]",
            adv_data.idea_id,
            json_dict["video_background_image"].c_str());
    } catch (...) {
        CWARNING_LOG("change josn_dict video max image failed");
        return -1;
    }

    return 0;
}

char COMMON_STYLE_FIELD_DICT[] = "common_style_field_dict";
int process_common_style_exp(
        im::remix::QueryContext *q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    CHECK_WARNING_RETURN(q_ctx != NULL && p_resource_pool != NULL);
    const feed::feedas::new_dict::z::CommonStyleFieldDict::V* common_style_field_dict_res_ptr = NULL;
    std::vector<uint64_t> key_array{adv_data.idea_id, adv_data.unit_id, adv_data.plan_id, adv_data.user_id};
    if (g_switches_on(enable_prog_common_style_exp)) {
        key_array.emplace(key_array.begin(), adv_data.com_idea_id);
    }
    int array_length = key_array.size();
    for (int key_num = 0; key_num < array_length; key_num++) {
        // Search hitted items from fine grain to coarse
        if ((common_style_field_dict_res_ptr = CommonStyleFieldDict::seek(key_array[key_num], 
                key_num, adv_data.src_id, adv_data.mt_id)) != NULL) {
            CDEBUG_LOG("[%lu][%u] find [%u][%u] res in common_style_field_dict", 
                    key_array[key_num], key_num, adv_data.src_id, adv_data.mt_id);
        } else if ((common_style_field_dict_res_ptr = CommonStyleFieldDict::seek(key_array[key_num], 
                key_num, 0, adv_data.mt_id)) != NULL) {
            CDEBUG_LOG("[%lu][%u] find [%u] res in common_style_field_dict", 
                    key_array[key_num], key_num, adv_data.mt_id);
        } else if ((common_style_field_dict_res_ptr = CommonStyleFieldDict::seek(key_array[key_num], 
                key_num, adv_data.src_id, 0)) != NULL) {
            CDEBUG_LOG("[%lu][%u] find [%u] res in common_style_field_dict", 
                    key_array[key_num], key_num, adv_data.src_id);
        } else if ((common_style_field_dict_res_ptr = CommonStyleFieldDict::seek(key_array[key_num], 
                key_num, 0, 0)) != NULL) {
            CDEBUG_LOG("[%lu][%u] find common res in common_style_field_dict", key_array[key_num], key_num);
        } else {
            CDEBUG_LOG("[%lu][%u] find no res in common_style_field_dict", key_array[key_num], key_num);
            continue;
        }
        int custom_json_size = common_style_field_dict_res_ptr->custom_json_size();
        CDEBUG_LOG("common_style_filed start to load field in adv[%lu], find[%u]",
                adv_data.idea_id, custom_json_size);
        for (int custom_json_num = 0; custom_json_num < custom_json_size; custom_json_num++) {
            std::string custom_json = common_style_field_dict_res_ptr->custom_json(custom_json_num).c_str();
            CDEBUG_LOG("custom json string is [%s]", custom_json.c_str());
            try {
                bsl::var::GBKJsonDeserializer jd(*p_resource_pool);
                bsl::var::IVar& custom_json_dict = jd.deserialize(custom_json.c_str());
                if (!custom_json_dict["k"].is_null() && !custom_json_dict["v"].is_null()
                        && !custom_json_dict["d"].is_null() && !custom_json_dict["t"].is_null()) {
                    // Check field json's deep and write into mt_json
                    // t: 0--new field;   1--replace current field
                    // Example 1: {"k":"duration", "v":30, "d":1, "t":1}
                    // Example 2: {"k":"policy", "v":{"k":"btn_color","v":"#233333"}, "d":2, "t":0}
                    if (custom_json_dict["d"].to_int32() <= 1) {
                        if (custom_json_dict["t"].to_int32() == 0) {
                            CWARNING_LOG("adv[%lu] old field[%s] will be replaced",
                                adv_data.idea_id, custom_json_dict["k"].c_str());
                        }
                        json_dict[custom_json_dict["k"].c_str()] = custom_json_dict["v"];
                        CDEBUG_LOG("adv[%lu] write costumed style field [%s]",
                                adv_data.idea_id, custom_json_dict["k"].c_str());
                    } else if(!custom_json_dict["v"]["k"].is_null() && !custom_json_dict["v"]["v"].is_null()) {
                        if (json_dict[custom_json_dict["k"].c_str()].is_null()) {
                            bsl::var::Dict& item_dict = p_resource_pool->create<bsl::var::Dict>();
                            json_dict[custom_json_dict["k"].c_str()] = p_resource_pool->create<bsl::var::Dict>(item_dict);
                        }
                        if (custom_json_dict["t"].to_int32() == 0) {
                            CWARNING_LOG("adv[%lu] old field[%s][%s] will be replaced",
                                adv_data.idea_id, custom_json_dict["k"].c_str(), custom_json_dict["v"]["k"].c_str());
                        }
                        json_dict[custom_json_dict["k"].c_str()][custom_json_dict["v"]["k"].c_str()] = custom_json_dict["v"]["v"];
                        CDEBUG_LOG("adv[%lu] write costumed style field [%s][%s]", adv_data.idea_id,
                            custom_json_dict["k"].c_str(), custom_json_dict["v"]["k"].c_str());
                    }
                }
            } catch (...) {
                CWARNING_LOG("adv[%lu] find wrong customed style json[%s]", adv_data.idea_id, custom_json);
                continue;
            }
        }
        break; 
    }
    return 0;
}

char RECOMMEND_TAG_DICT[] = "recommend_tag_dict";
int add_recommend_tag(
        im::remix::QueryContext *q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    CHECK_WARNING_RETURN(q_ctx != NULL && p_resource_pool != NULL);
    // 读取物料
    uint64_t idea_id = adv_data.idea_id;
    uint64_t user_id = adv_data.user_id;
    int flag = 0;
    const feed::feedas::new_dict::z::RecommendTagDict::V* recommend_tag_res_ptr = NULL;
    if ((recommend_tag_res_ptr = RecommendTagDict::seek(idea_id)) != NULL) {
        flag = 1;
        CDEBUG_LOG("adv idea_id[%lu]  hit RecommendTagDict", idea_id);
    } else if ((recommend_tag_res_ptr = RecommendTagDict::seek(user_id)) != NULL) {
        flag = 1;
        CDEBUG_LOG("adv user_id[%lu]  hit RecommendTagDict", user_id);
    } else {
        CDEBUG_LOG("adv not hit RecommendTagDict");
    }
    if (flag > 0) {
        try {
            int tags_size = recommend_tag_res_ptr->tags_size();
            bsl::var::Array& recommend_tag_array = p_resource_pool->create<bsl::var::Array>();
            for (int index = 0; index < tags_size; index ++) {
                bsl::var::Dict& tag_dict = p_resource_pool->create<bsl::var::Dict>();
                tag_dict["word"] = p_resource_pool->create<bsl::var::String>(recommend_tag_res_ptr->tags(index).c_str());
                recommend_tag_array[index] = p_resource_pool->create<bsl::var::Dict>(tag_dict);
            }
            json_dict["tag_list"] = p_resource_pool->create<bsl::var::Array>(recommend_tag_array);

            if (tags_size > 0 && json_dict["tag_list"].size() > 0) {
                adv_data.rec_reason_sign = get_creat_sign64(json_dict["tag_list"][0]["word"].c_str());
                CDEBUG_LOG("adv add rec reason sign [%s] success", json_dict["tag_list"][0]["word"].c_str());
            } else {
                CDEBUG_LOG("adv add non RecommendTagDict");
            }

            CDEBUG_LOG("adv add RecommendTagDict success");
        } catch(...) {
            CDEBUG_LOG("add json data fail");
        }
    }
    
    return 0;
}

//stage_name : adv_mt_json_process
//strategy_name : labels
char NEW_RECOMMEND_TAG_DICT[] = "new_recommend_tag_dict";

int set_recommend_tag_template_new(
        im::remix::QueryContext *q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data) {
    CHECK_WARNING_RETURN(q_ctx != NULL && p_resource_pool != NULL);
    // 业务端开关控制
    if (adv_data.rec_reason_discard_flag > 0) {
        CDEBUG_LOG("adv userid[%u] ideaid[%lu] discard rec_reason because of rec_reason_discard_flag is [%u]",
                adv_data.user_id, adv_data.idea_id, adv_data.rec_reason_discard_flag);
        return -1;
    }

    int src_id = adv_data.src_id;
    const MtInfoDesc* mt_info_desc = PD()->get_src_mt_info_desc(src_id, adv_data.mt_id);
    if (!mt_info_desc || !mt_info_desc->has_tag_type() || mt_info_desc->tag_type() == "") {
        CDEBUG_LOG("adv miss tag_type");
        return -1;
    }
    std::string tag_type = mt_info_desc->tag_type();
    int rec_reason_flag = 0;
    int rec_tag_flag = 0;
    if (is_intvalue_in_config(tag_type, REC_REASON_TEMPLATE)){
        rec_reason_flag = 1;
    }
    if (is_intvalue_in_config(tag_type, REC_TAG_TEMPLATE)){
        rec_tag_flag = 1;
    }

    if (rec_reason_flag == 0 && rec_tag_flag == 0) {
        CDEBUG_LOG("adv[%lu] no need rec reason and rec tag", adv_data.idea_id);
        return -1;
    }

    // check rec_reason_srcid
    int keep_recommend_tag_priority = 0;
    if (rec_reason_flag == 0 && rec_tag_flag > 0) {
        CDEBUG_LOG("adv[%lu] no need rec reason", adv_data.idea_id);
        keep_recommend_tag_priority = 1;
    }
    
    // 频控物料
    UserCenterProcessQueryCtx* uc_ctx = dynamic_cast<UserCenterProcessQueryCtx*>(
        GET_MODULE_CONTEXT(q_ctx, UserCenterProcessModule));
    CHECK_STAT(uc_ctx != NULL, -1, "uc_ctx is NULL");
    std::set<uint64_t>& rec_reason_freq_control_set = uc_ctx->get_us_rec_reason_freq_control_set();
    
    // 读取多标签物料
    uint64_t idea_id = adv_data.idea_id;
    uint64_t user_id = adv_data.user_id;
    dict::NewRecommendTagDict recommend_tag_res_ptr;
    int tag_in_dict = 0;
    if (rec_tag_flag > 0){
        if (MDict::seek<NEW_RECOMMEND_TAG_DICT,
                dict::NewRecommendTagDict>(idea_id, &recommend_tag_res_ptr) 
                == xbuiltin::RESULT_FOUND) {
            tag_in_dict = 1;
            CDEBUG_LOG("adv idea_id[%lu] hit NewRecommendTagDict", idea_id);
        } else if (MDict::seek<NEW_RECOMMEND_TAG_DICT,
                dict::NewRecommendTagDict>(user_id, &recommend_tag_res_ptr) 
                == xbuiltin::RESULT_FOUND) {
            tag_in_dict = 1;
            CDEBUG_LOG("adv user_id[%lu] hit NewRecommendTagDict", user_id);
        } else {
            CDEBUG_LOG("adv not hit NewRecommendTagDict");
        }
    }
    
    int tags_index = 0;
    bsl::var::Array& recommend_tag_array = p_resource_pool->create<bsl::var::Array>();
    if (tag_in_dict > 0) {
        try {
            int tag_materials_size = recommend_tag_res_ptr.materials_size();
            for (int material_index = 0; material_index < tag_materials_size; material_index++) {
                dict::RecommendTagMaterial material;
                material = recommend_tag_res_ptr.materials(material_index);
                if (!material.has_srcids() || !material.has_tags()) {
                    CWARNING_LOG("adv[%lu] material[%d] recommend tag miss field",
                            adv_data.idea_id, material_index);
                    continue;
                }

                const std::string srcids = material.srcids().c_str();
                const std::string tags = material.tags().c_str();
                
                // 多标签频控
                if (g_switches_on(rec_reason_freq_filter)) {
                    bool tag_available = false;
                    tag_available = rec_reason_freq_control(q_ctx, adv_data, rec_reason_freq_control_set, tags);
                    if (!tag_available) {
                        CDEBUG_LOG("adv[%lu] material[%d] skip for freq control",
                            adv_data.idea_id, material_index);
                        continue;
                    }
                }

                int tag_valid_flag = 0;
                if (is_src_in_config(srcids, src_id)) {
                    recommend_tag_array[tags_index] = p_resource_pool->create<bsl::var::String>(tags.c_str());
                    tags_index++;
                    tag_valid_flag = 1;
                }

                // 不需要优选直接出多标签
                if (tag_valid_flag > 0 && keep_recommend_tag_priority) {
                    CDEBUG_LOG("keep_recommend_tag_priority");
                    bsl::var::Array& tags_toshow_array = p_resource_pool->create<bsl::var::Array>();
                    std::vector<std::string> tags_array;
                    tags_array.reserve(10);

                    static const char* content_sep = "@_@";
                    multichar_split(recommend_tag_array[tags_index-1].c_str(), content_sep, &tags_array);

                    for (size_t tags_toshow_index = 0; tags_toshow_index < tags_array.size(); ++tags_toshow_index) {
                        bsl::var::Dict& tag_dict = p_resource_pool->create<bsl::var::Dict>();
                        tag_dict["word"] = p_resource_pool->create<bsl::var::String>(tags_array[tags_toshow_index].c_str());
                        tags_toshow_array[tags_toshow_index] = p_resource_pool->create<bsl::var::Dict>(tag_dict);
                    }
                    json_dict["tag_list"] = p_resource_pool->create<bsl::var::Array>(tags_toshow_array);
                    adv_data.rec_reason_sign = get_creat_sign64(recommend_tag_array[tags_index-1].c_str());
                    CDEBUG_LOG("adv[%lu] set recommend tag[%s]", adv_data.idea_id, recommend_tag_array[tags_index-1].c_str());
                    return 0;
                }
            }
        } catch(...) {
            CDEBUG_LOG("add json data fail");
        }
    }

    // rec reason condition
    int reason_materials_size = 0;
    std::string target_url(adv_data.target_url);
    bool is_tieba_flow = false;
    const feed::feedas::new_dict::z::RecReasonDict::V* rec_dict_result_ptr = NULL;
    const feed::feedas::new_dict::z::RecReasonUserDict::V* user_dict_result_ptr = NULL;
    const feed::feedas::new_dict::z::RecReasonLpUrlDict::V* lp_dict_result_ptr = NULL;
    bool is_not_in_idea_dict = false;
    bool is_not_in_user_dict = false;
    
    if (g_switches_on(enable_tieba_rec_reason) &&
            is_src_in_config(PD()->global_params_conf->tieba_profile_srcids(), src_id)) {
        if ((rec_dict_result_ptr = TiebaRecReasonDict::seek(idea_id)) != NULL) {
            reason_materials_size = rec_dict_result_ptr->materials_size();
            is_tieba_flow = true;
            CDEBUG_LOG("adv[%lu] get tieba_rec_reason from TiebaRecReasonDict", idea_id);
        }
    } else {
        if (rec_reason_flag > 0){    
            if ((rec_dict_result_ptr = RecReasonDict::seek(idea_id)) == NULL) {
                CDEBUG_LOG("adv[%lu] not hit RecReasonDict", idea_id);
                is_not_in_idea_dict = true;
            } else {
                reason_materials_size = rec_dict_result_ptr->materials_size(); 
                if (g_switches_on(fix_bug) && reason_materials_size > 0) { 
                    CDEBUG_LOG("adv[%lu] get rec_reason from RecReasonDict", idea_id);
                }
            }

            if (is_not_in_idea_dict) {
                if ((user_dict_result_ptr = RecReasonUserDict::seek(user_id)) == NULL) {
                    CDEBUG_LOG("adv[%lu] of user[%lu] not hit RecReasonUserDict", idea_id, user_id);
                    is_not_in_user_dict = true;
                } else {
                    reason_materials_size = user_dict_result_ptr->materials_size();
                    if (g_switches_on(fix_bug) && reason_materials_size > 0) { 
                        CDEBUG_LOG("adv[%lu] get rec_reason from RecReasonUserDict",idea_id);
                    }
                }
            }

            if (is_not_in_user_dict) {
                size_t found_index = target_url.find_first_of('?');
                if (found_index != target_url.npos) {
                    target_url = target_url.substr(0, found_index);
                }
                uint64_t lp_url_sign = get_creat_sign64(target_url.c_str());
                if ((lp_dict_result_ptr = RecReasonLpUrlDict::seek(lp_url_sign)) == NULL) {    
                    CDEBUG_LOG("adv[%lu] lp_url[%s] not hit RecReasonLpUrlDict", idea_id, target_url.c_str());
                } else {
                    reason_materials_size = lp_dict_result_ptr->materials_size();
                    if (g_switches_on(fix_bug) && reason_materials_size > 0) { 
                        CDEBUG_LOG("adv[%lu] get rec_reason from RecReasonLpUrlDict", idea_id);
                    }
                }
            }
        }
    }

    std::vector<std::string> candidate_recreason_list;
    std::vector<thompson_opt_info_t> recreason_thompson_opt_info_list;
    // rec_reason + rec_tag + image_reason
    candidate_recreason_list.reserve(reason_materials_size + tags_index + 1);
    recreason_thompson_opt_info_list.reserve(reason_materials_size + tags_index + 1);
    
    // candidate reason
    uint32_t meg_trade2_new = adv_data.trade2_meg;
    std::string trade_blklist_new = PD()->image_replace_conf->rec_reason_thompson_opt_blacklist_new();
    bool trade_thompson_available = false;
    if (!is_src_in_config(trade_blklist_new, meg_trade2_new)) {
        trade_thompson_available = true;
    }

    for (int reason_index = 0; reason_index < reason_materials_size; ++reason_index) {
        feed::feedas::new_dict::z::RecReasonMaterial material;
        if (g_switches_on(enable_tieba_rec_reason) && is_tieba_flow) {
            material = rec_dict_result_ptr->materials(reason_index);
        } else {
            if (is_not_in_user_dict) {
                material = lp_dict_result_ptr->materials(reason_index);
            } else {
                if (is_not_in_idea_dict) {
                    material = user_dict_result_ptr->materials(reason_index);
                } else {
                    material = rec_dict_result_ptr->materials(reason_index);
                }
            }
        }
        const std::string condition = material.condition().c_str();
        const std::string reason = material.reason().c_str();
        bool rec_reason_available = false;
        if (condition.empty() || reason.empty()) {    
            CWARNING_LOG("adv[%lu], material[%d] rec reason miss field",
                    adv_data.idea_id, reason_index);
            continue;
        }

        if (g_switches_on(rec_reason_freq_filter)) {
            rec_reason_available = is_need_rec_reason(q_ctx, condition, adv_data, rec_reason_freq_control_set, reason);
        } else {
            rec_reason_available = analyzing_condition(q_ctx, condition, adv_data);
        }
        if (rec_reason_available) {
            if (trade_thompson_available) {
                candidate_recreason_list.emplace_back(reason);
            } else {
                json_dict["recommendReason"] = p_resource_pool->create<bsl::var::String>(reason.c_str());
                adv_data.rec_reason_sign = get_creat_sign64(reason.c_str());
                CDEBUG_LOG("adv[%lu] set rec reason[%s]", adv_data.idea_id, reason.c_str());
                return 0;
            }
        } else {
            CDEBUG_LOG("adv[%lu] recreason[%s] condition[%s] match fail", 
                    idea_id, reason.c_str(), condition.c_str());
        }
    }

    // 候选加上多标签
    for (int valid_tag_index = 0; valid_tag_index < tags_index; ++valid_tag_index) {
        candidate_recreason_list.emplace_back(recommend_tag_array[valid_tag_index].c_str());
    }
    // 候选加上图片样式
    if (!json_dict["tag_image"].is_null()){
        candidate_recreason_list.emplace_back("image_reason");
    }
    
    // 优选决定样式
    std::string select_reason = "";
    if (trade_thompson_available) {
        if (candidate_recreason_list.size() != 0) {
            candidate_recreason_list.emplace_back("noreason");
            select_reason = select_recreason_thompson_opt_stra(adv_data,\
                    candidate_recreason_list, recreason_thompson_opt_info_list);
        } else {
            CDEBUG_LOG("adv[%lu] candidate_recreason_list is empty and do not add reason", idea_id);
        }
    }
    if (select_reason == "") {
        CDEBUG_LOG("adv[%lu] no reason available", idea_id);
        return -1;
    }
    
    if (select_reason != "noreason") {
        if (select_reason == "image_reason") {
            CDEBUG_LOG("adv[%lu] select image_reason", adv_data.idea_id);
        } else {
            json_dict.del("tag_image");
            size_t pos = select_reason.find("@_@");
            if (pos != bsl::string::npos) {
                bsl::var::Array& tags_toshow_array = p_resource_pool->create<bsl::var::Array>();
                std::vector<std::string> tags_array;
                tags_array.reserve(10);

                static const char* content_sep = "@_@";
                multichar_split(recommend_tag_array[tags_index-1].c_str(), content_sep, &tags_array);

                for (size_t tags_toshow_index = 0; tags_toshow_index < tags_array.size(); ++tags_toshow_index) {
                    bsl::var::Dict& tag_dict = p_resource_pool->create<bsl::var::Dict>();
                    tag_dict["word"] = p_resource_pool->create<bsl::var::String>(tags_array[tags_toshow_index].c_str());
                    tags_toshow_array[tags_toshow_index] = p_resource_pool->create<bsl::var::Dict>(tag_dict);
                }
                json_dict["tag_list"] = p_resource_pool->create<bsl::var::Array>(tags_toshow_array);
                adv_data.rec_reason_sign = get_creat_sign64(select_reason.c_str());
                CDEBUG_LOG("adv[%lu] select rec_tag[%s]", adv_data.idea_id, select_reason.c_str());
            } else {
                json_dict["recommendReason"] = p_resource_pool->create<bsl::var::String>(select_reason.c_str());
                CDEBUG_LOG("adv[%lu] select rec_reason[%s]", adv_data.idea_id, select_reason.c_str());
            }
        }
        adv_data.rec_reason_sign = get_creat_sign64(select_reason.c_str());
    } else {
        json_dict.del("tag_image");
        CDEBUG_LOG("adv[%lu] noreason is selected by thompson opt", idea_id);
        return -1;
    }

    return 0;
}

extern char SRCID_CALL_TO_ACTION_THOMPSON_DATA_DICT[];
int add_floating_button(
        im::remix::QueryContext *q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    CHECK_WARNING_RETURN(q_ctx != NULL && p_resource_pool != NULL);
    if (params == NULL) {
        CDEBUG_LOG("parameter[params] in rec_reason_style_upgrade is null");
    }
    // 读取物料(同545上行动号召获取物料逻辑),先用idea_id查，再用user_id查
    const feed::feedas::new_dict::z::SrcidCallToActionThompsonDataDict::V* newstyle_info_res_ptr = NULL;
    if (g_switches_on(add_floating_button_trade2)){
        if ((newstyle_info_res_ptr = SrcidCallToActionThompsonDataDict::seek(adv_data.src_id, IDEA_ID_TYPE, adv_data.idea_id)) == NULL) { 
            if ((newstyle_info_res_ptr = SrcidCallToActionThompsonDataDict::seek(adv_data.src_id, USER_ID_TYPE, adv_data.user_id)) == NULL) { 
                if ((newstyle_info_res_ptr = SrcidCallToActionThompsonDataDict::seek(adv_data.src_id, MEG_TRADE2_TYPE, adv_data.trade2_meg)) == NULL){
                    CDEBUG_LOG("user_id[%u] adv_data[%lu] trade2_meg[%u] not hit call to action dict", adv_data.user_id, adv_data.idea_id, adv_data.trade2_meg);
                    return 0;
                } else {
                     CDEBUG_LOG("user_id[%u] adv_data[%lu] trade2_meg[%u] hit call to action dict", adv_data.user_id, adv_data.idea_id, adv_data.trade2_meg);
                }
            }
        }
    } else { //推全后删除
        if ((newstyle_info_res_ptr = SrcidCallToActionThompsonDataDict::seek(adv_data.src_id, IDEA_ID_TYPE, adv_data.idea_id)) == NULL) { 
            if ((newstyle_info_res_ptr = SrcidCallToActionThompsonDataDict::seek(adv_data.src_id, USER_ID_TYPE, adv_data.user_id)) == NULL) { 
                CDEBUG_LOG("user_id[%u] adv_data[%lu] not hit call to action dict", adv_data.user_id, adv_data.idea_id);
                return 0;
            }
        }
    }
    std::map<std::string, thompson_opt_info_t> thompson_opt_info_map;
    if (0 == get_srcid_text_eshow_clk_conv(&adv_data, thompson_opt_info_map, newstyle_info_res_ptr)
        && !thompson_opt_info_map.empty()) {
        std::string select_mt_json;
        if (0 == main_text_thompson_opt(&adv_data, thompson_opt_info_map, select_mt_json)) {
            bsl::var::GBKJsonDeserializer jd(*p_resource_pool);
            bsl::var::IVar& mt_json_dict = jd.deserialize(select_mt_json.c_str());
            json_dict["floating_button"] = p_resource_pool->create<bsl::var::String>(mt_json_dict["buttonName"].c_str());
            CDEBUG_LOG("get floating button[%s] from call to action dict userid[%u] adv_data[%lu]",\
                json_dict["floating_button"].c_str(), adv_data.user_id, adv_data.idea_id);

            if (g_switches_on(enable_cta_button_name_to_asp_fix)) {
                // bes cta 字段
                adv_data.dynamic_stepback_features = std::string(mt_json_dict["buttonName"].c_str());
                CDEBUG_LOG("adv[%lu] set cta_button_name=dynamic_stepback_features[%s].", adv_data.idea_id, adv_data.dynamic_stepback_features.c_str());
            }
            if (g_switches_on(enable_srcid_call_to_action_tag_asp)) {
                adv_data.call_to_action_text = std::string(mt_json_dict["buttonName"].c_str());
                CDEBUG_LOG("set userid[%llu] adv[%llu] call_to_action_text[%s]",\
                        adv_data.user_id, adv_data.idea_id, adv_data.call_to_action_text.c_str());
            }
        }
    }
    
    return 0;
}

//stage_name : adv_mt_json_process
//strategy_name : labels
// 手百短小融合新增动态浮层
char DYNAMIC_FLOATING_LAYER_DICT[] = "dynamic_floating_layer_dict";
int dynamic_floating_layer(
        im::remix::QueryContext *q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    CHECK_WARNING_RETURN(q_ctx != NULL && p_resource_pool != NULL);
    const feed::feedas::new_dict::z::DynamicFloatingLayerDict::V* dynamic_floating_layer_ptr = NULL;
    
    if ((dynamic_floating_layer_ptr = DynamicFloatingLayerDict::seek(adv_data.unit_id)) == NULL) {
        CDEBUG_LOG("unitid[%lu] does not hit dynamic_floating_layer_dict", adv_data.unit_id);
        return 0;
    } else{
        CDEBUG_LOG("unitid[%lu] hit dynamic_floating_layer_dict", adv_data.unit_id);
        json_dict["dynamic_floating_layer_icon"] = p_resource_pool->create<bsl::var::String>(dynamic_floating_layer_ptr->floating_icon().c_str());
        json_dict["dynamic_floating_layer_title"] = p_resource_pool->create<bsl::var::String>(dynamic_floating_layer_ptr->floating_title().c_str());
        CDEBUG_LOG("unitid[%lu] set dynamic_floating_layer_icon[%s] dynamic_floating_layer_title[%s] succ",
                adv_data.unit_id, dynamic_floating_layer_ptr->floating_icon().c_str(), dynamic_floating_layer_ptr->floating_title().c_str());
    }
    return 0;
}

int set_recommend_tag_template(
    bsl::var::IVar& json_dict,
    bsl::ResourcePool* p_resource_pool,
    advt_data_t& adv_data){
    uint64_t idea_id = adv_data.idea_id;
    uint64_t user_id = adv_data.user_id;
    int flag = 0;
    const feed::feedas::new_dict::z::RecommendTagDict::V* recommend_tag_res_ptr = NULL;
    if ((recommend_tag_res_ptr = RecommendTagDict::seek(idea_id)) != NULL) {
        flag = 1;
        CDEBUG_LOG("adv idea_id[%lu]  hit RecommendTagDict", idea_id);
    } else if ((recommend_tag_res_ptr = RecommendTagDict::seek(user_id)) != NULL) {
        flag = 1;
        CDEBUG_LOG("adv user_id[%lu]  hit RecommendTagDict", user_id);
    } else {
        CDEBUG_LOG("adv not hit RecommendTagDict");
    }
    if (flag > 0) {
        try {
            int tags_size = recommend_tag_res_ptr->tags_size();
            bsl::var::Array& recommend_tag_array = p_resource_pool->create<bsl::var::Array>();
            for (int index = 0; index < tags_size; index ++) {
                bsl::var::Dict& tag_dict = p_resource_pool->create<bsl::var::Dict>();
                tag_dict["word"] = p_resource_pool->create<bsl::var::String>(recommend_tag_res_ptr->tags(index).c_str());
                recommend_tag_array[index] = p_resource_pool->create<bsl::var::Dict>(tag_dict);
            }
            json_dict["tag_list"] = p_resource_pool->create<bsl::var::Array>(recommend_tag_array);

            if (tags_size > 0 && json_dict["tag_list"].size() > 0) {
                adv_data.rec_reason_sign = get_creat_sign64(json_dict["tag_list"][0]["word"].c_str());
                CDEBUG_LOG("adv add rec reason sign [%s] success", json_dict["tag_list"][0]["word"].c_str());
            } else {
                CDEBUG_LOG("adv add non RecommendTagDict");
            }
    
            CDEBUG_LOG("adv add RecommendTagDict success");
            return 0;
        } catch(...) {
            CDEBUG_LOG("add json data fail");
        }
    }
    return -1;
}
char DOWNLOAD_TEMPLATE_DICT[] = "download_template_dict";
int set_download_template(
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        double download_display_minscore){
    const feed::feedas::new_dict::z::DownloadTemplateDict::V* download_template_res_ptr = NULL;
    download_template_res_ptr = DownloadTemplateDict::seek(adv_data.idea_id);
    if (download_template_res_ptr != NULL) {
        try {
            std::string floating_popularity_count = download_template_res_ptr->floating_popularity_count().c_str();
            double floating_score = download_template_res_ptr->floating_score();
            CDEBUG_LOG("floating_score[%.2f] and download_display_minscore[%.2f]", floating_score, download_display_minscore);
            if (!floating_popularity_count.empty() && floating_score >= download_display_minscore) {
                json_dict["floating_popularity_count"] = p_resource_pool->create<bsl::var::String>(floating_popularity_count.c_str());
                json_dict["floating_score"] = p_resource_pool->create<bsl::var::Double>(floating_score);                
                CDEBUG_LOG("the idea_id[%lu] floating score[%.2f] is display,floating_popularity_count=[%s]", adv_data.idea_id, floating_score, floating_popularity_count.c_str());
                return 0;
            }         
        } catch (...) {
            CWARNING_LOG("change json dict  add downloadload template info failed idea_id[%lu]", adv_data.idea_id);
        }
    } else {
        CDEBUG_LOG("idea_id[%lu] not hit download template", adv_data.idea_id);
    }
    return -1;
}

// 整合好看、手百、小视频等前卡交互模板插件，支持可配置模板id
int new_interact_module_plugin(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    CHECK_WARNING_RETURN(q_ctx != NULL && p_resource_pool != NULL);
    ThreadData& td = TD(q_ctx);
    int src_id = adv_data.src_id;
    const MtInfoDesc* mt_info_desc = PD()->get_src_mt_info_desc(src_id, adv_data.mt_id);
    if (!mt_info_desc || !mt_info_desc->has_interact_module_type()){
        return -1;
    }
    double download_display_minscore = MAX_SCORE_THRESHOLD;        
    if (params->has_download_display_minscore()) {
        download_display_minscore = params->download_display_minscore();
        CDEBUG_LOG("download_display_minscore[%.2f]", download_display_minscore);  
    }
    std::string template_type = mt_info_desc->interact_module_type();

    if (is_intvalue_in_config(template_type, INTERACT_DOWNLOAD_TEMPLATE)
        && 0 == set_download_template(json_dict, p_resource_pool, adv_data, download_display_minscore)){
        uint32_t interact_module_type  = INTERACT_DOWNLOAD_TEMPLATE;
        json_dict["interact_module_type"] = p_resource_pool->create<bsl::var::Int32>(interact_module_type);
        CDEBUG_LOG("get interact_module_type[%u] success", interact_module_type);
        return 0;
    }
    if (is_intvalue_in_config(template_type, INTERACT_TAG_TEMPLATE)){
        CDEBUG_LOG("hit template_type[%u]", INTERACT_TAG_TEMPLATE);
        if (!mt_info_desc || !mt_info_desc->has_tag_type()){
            CDEBUG_LOG("template_type[%u] miss tag_type", INTERACT_TAG_TEMPLATE);
            return -1;
        }
        if (0 == set_recommend_tag_template_new(q_ctx, json_dict, p_resource_pool, adv_data)){
            uint32_t interact_module_type = INTERACT_TAG_TEMPLATE;
            json_dict["interact_module_type"] = p_resource_pool->create<bsl::var::Int32>(interact_module_type);
            CDEBUG_LOG("get interact_module_type[%u] success", interact_module_type);
            return 0;
        }
    }
    return 0;
}

//stage_name : adv_mt_json_process
//strategy_name : labels
char REC_REASON_STYLE_UPGRADE_DICT[] = "rec_reason_style_upgrade_dict";
int rec_reason_style_upgrade(
        im::remix::QueryContext *q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    CHECK_WARNING_RETURN(q_ctx != NULL && p_resource_pool != NULL);

    uint64_t idea_id = adv_data.idea_id;
    uint64_t user_id = adv_data.user_id;
    int flag = 0;

    if (params == NULL) {
        CDEBUG_LOG("parameter[params] in rec_reason_style_upgrade is null");
    }

    const feed::feedas::new_dict::z::RecReasonStyleUpgradeDict::V* rec_reason_style_upgrade_res_ptr = NULL;
    if ((rec_reason_style_upgrade_res_ptr = RecReasonStyleUpgradeDict::seek(idea_id, IDEA_ID_TYPE)) != NULL) {
        flag = 1;
        CDEBUG_LOG("user[%u] adv[%lu] in rec_reason_style_upgrade dict on ideaid", 
                user_id, idea_id);
    } else if ((rec_reason_style_upgrade_res_ptr = RecReasonStyleUpgradeDict::seek(user_id, USER_ID_TYPE)) != NULL) {
        flag = 1;
        CDEBUG_LOG("user[%u] adv[%lu] in rec_reason_style_upgrade dict on userid", 
                user_id, idea_id);
    } else {
        CDEBUG_LOG("user[%u] adv[%lu] not in rec_reason_style_upgrade dict", 
                user_id, idea_id);
    }

    if (flag == 0) {
        return 0;
    }
    
    try {
        const std::string day_url = rec_reason_style_upgrade_res_ptr->day_url().c_str();
        const std::string dark_url = rec_reason_style_upgrade_res_ptr->dark_url().c_str();
        double img_ratio = rec_reason_style_upgrade_res_ptr->img_ratio();

        bsl::var::Dict& tag_image_dict = p_resource_pool->create<bsl::var::Dict>();
        tag_image_dict.clear();
        tag_image_dict["url"] = p_resource_pool->create<bsl::var::String>(day_url.c_str());
        tag_image_dict["dark_url"] = p_resource_pool->create<bsl::var::String>(dark_url.c_str());
        tag_image_dict["ratio"] = p_resource_pool->create<bsl::var::Double>(img_ratio);
        json_dict["tag_image"] = p_resource_pool->create<bsl::var::Dict>(tag_image_dict);
        CDEBUG_LOG("adv add RecReasonStyleUpgradeDict success, "
                "set tag_image: day_url[%s], dark_url[%s], img_ratio[%.3f]",
                json_dict["tag_image"]["url"].c_str(), 
                json_dict["tag_image"]["dark_url"].c_str(),
                json_dict["tag_image"]["ratio"].to_double());

    } catch(...) {
        CDEBUG_LOG("adv add RecReasonStyleUpgradeDict fail");
    }
    return 0;
}

//stage_name : adv_mt_json_process
//strategy_name : labels
char REBATE_STYLE_DICT[] = "rebate_style_dict";
int rebate_style(
        im::remix::QueryContext *q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    CHECK_WARNING_RETURN(q_ctx != NULL && p_resource_pool != NULL);

    uint64_t idea_id = adv_data.idea_id;
    uint64_t unit_id = adv_data.unit_id;
    uint64_t user_id = adv_data.user_id;
    uint64_t plan_id = adv_data.plan_id;
    int flag = 0;

    const feed::feedas::new_dict::z::RebateStyleDict::V* rebate_style_res_ptr = NULL;
    if ((rebate_style_res_ptr = RebateStyleDict::seek(IDEA_ID_TYPE, idea_id)) != NULL) {
        flag = 1;
        CDEBUG_LOG("adv[%lu] in rebate_style dict on idea_id", idea_id);
    } else if ((rebate_style_res_ptr = RebateStyleDict::seek(UNIT_ID_TYPE, unit_id)) != NULL) {
        flag = 1;
        CDEBUG_LOG("adv[%lu] in rebate_style dict on unit_id", unit_id);
    } else if ((rebate_style_res_ptr = RebateStyleDict::seek(PLAN_ID_TYPE, plan_id)) != NULL) {
        flag = 1;
        CDEBUG_LOG("adv[%lu] in rebate_style dict on plan_id", plan_id);
    } else if ((rebate_style_res_ptr = RebateStyleDict::seek(USER_ID_TYPE, user_id)) != NULL) {
        flag = 1;
        CDEBUG_LOG("adv[%lu] in rebate_style dict on user_id", user_id);
    } else {
        CDEBUG_LOG("adv[%lu] not in rebate_style dict", idea_id);
    }

    if (flag == 0) {
        return 0;
    }
    
    try {
        uint32_t rebate_method = rebate_style_res_ptr->rebate_method();
        double rebate_proportion = rebate_style_res_ptr->rebate_proportion();
        std::string img_url = rebate_style_res_ptr->img_url().c_str();
        std::string remind_word = rebate_style_res_ptr->remind_word().c_str();
        uint32_t target_person = rebate_style_res_ptr->target_person();
        uint64_t rebate_last_day = rebate_style_res_ptr->rebate_last_day();
        // uint64_t rebate_max_num = rebate_style_res_ptr->rebate_max_num(); // 最大优惠次数，本期不用
        
        // 判断退场要求
        time_t now;
        struct tm _tm;
        struct tm *ptime;
        time(&now);
        ptime = (g_switches_on(use_localtime_r) ? localtime_r(&now, &_tm) : localtime(&now));
        bsl::string day_str;
        day_str.appendf("%04d%02d%02d", 1900 + ptime->tm_year, 1 + ptime->tm_mon, ptime->tm_mday);
        uint64_t day_int = atoi(day_str.c_str());
        if (day_int > rebate_last_day) {
            CDEBUG_LOG("no rebate style: time more than rebate_last_day[%lu]", rebate_last_day);
            return 0;
        }

        // 判断目标用户
        if (target_person == 1) {
            if (TD(q_ctx).aspreq_data.passport_user_id  == 0) {
                CDEBUG_LOG("no rebate style: not target cuid with no passport_user_id");
                return 0;
            }
        }

        // 判断转化类型
        if (!is_src_in_config(
                    PD()->global_params_conf->rebate_style_support_trans_type(), 
                    adv_data.trans_type)) {
            CDEBUG_LOG("no rebate style: not target trans_type");
            return 0;
        }

        //判断返利门槛
        double rebate_max_money;
        if (rebate_method == 1 && adv_data.bid_type == OCPC_BID_TYPE){
            // 按照绝对金额
            rebate_max_money = adv_data.rrate * (double)adv_data.ocpc_bid * 0.8;
            CDEBUG_LOG("rebate_method = 1");
        } else if (rebate_method == 2 && adv_data.roi_ratio != 0){
            //按照返现比例
            rebate_max_money = adv_data.rrate * 0.8 * 100 / (double)adv_data.roi_ratio;
            CDEBUG_LOG("rebate_method = 2");
        } else {
            return 0;
        }
        
        if (rebate_proportion >= rebate_max_money) {
            CDEBUG_LOG("no rebate style: money more than rebate_max_money[%f]", rebate_max_money);
            return 0;
        }
        
        bsl::var::Dict& tag_image_dict = p_resource_pool->create<bsl::var::Dict>();
        tag_image_dict.clear();
        tag_image_dict["url"] = p_resource_pool->create<bsl::var::String>(img_url.c_str());
        tag_image_dict["dark_url"] = p_resource_pool->create<bsl::var::String>(img_url.c_str());
        json_dict["tag_image"] = p_resource_pool->create<bsl::var::Dict>(tag_image_dict);

        adv_data.is_rebate_adv = true;
        adv_data.rebate_method = rebate_method;
        adv_data.rebate_proportion = rebate_proportion;

        CDEBUG_LOG("adv add rebate style success, "
                "set tag_image: url[%s]", json_dict["tag_image"]["url"].c_str());

    } catch(...) {
        CWARNING_LOG("adv[%lu] add rebate style fail", idea_id);
    }
    return 0;
}


//stage_name : adv_mt_json_process
//strategy_name : labels
//暗投表单前置
char FORM_FRONT_WHITELIST[] = "form_front_whitelist";
int form_front_process(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    if (q_ctx == NULL || p_resource_pool == NULL) {
        return 0;
    }
    CDEBUG_LOG("do form front in style process");

    // 是否为移动营销页(delete)、trans_type=3 且命中词表
    const feed::feedas::new_dict::z::FormFrontWhiteListDict::V* table_whitelist_ptr = NULL;
    if (adv_data.trans_type != TRANS_TYPE_FORM ||
            (table_whitelist_ptr = FormFrontWhiteListDict::seek(adv_data.idea_id)) == NULL) {
        CDEBUG_LOG("adv[%lu] does not meet the conditions for antou form front. ignore it", adv_data.idea_id);
        return 0;
    }
    try {
        CDEBUG_LOG("adv[%lu] meet the conditions for antou form front.", adv_data.idea_id);
        std::vector<adrest_newstyle_info_t>& adrest_newstyle_list =
                adv_data.adrest_newstyle_list;
        for (uint32_t i = 0; i < adrest_newstyle_list.size(); i++) {
            adrest_newstyle_info_t& newstyle_item = adrest_newstyle_list[i];
            if (newstyle_item.newstyle_id == FORM_COMP_STYLENO){
                // 处理16545叠加mt的文案信息
                CHECK_FUNC(form_front_process_newstyle(q_ctx, adv_data, newstyle_item, table_whitelist_ptr, true),
                        -1, "failed to form_front_process_newstyle");
                CDEBUG_LOG("adv[%lu] table front process success by origin newstyle_item", adv_data.idea_id);
            }
        }
        if (g_switches_on(enable_form_front_add) && adv_data.adrest_newstyle_list.size() < 1){
            // 新增一个16545的newstyle_item，并处理
            adrest_newstyle_info_t newstyle_info;
            newstyle_info.newstyle_id = FORM_COMP_STYLENO;
            newstyle_info.is_filtered = false;
            newstyle_info.mt_json = "{}";
            if (form_front_process_newstyle(q_ctx, adv_data, newstyle_info, table_whitelist_ptr, false) == 0) {
                adv_data.adrest_newstyle_list.push_back(newstyle_info);
                CDEBUG_LOG("adv[%lu] table front process success by adding a new newstyle_item", adv_data.idea_id);
            }
        }
    }catch (...) {
        CWARNING_LOG("form front process exception");
        return -1;
    }
    return 0;
}

//stage_name : adv_mt_json_process
//strategy_name : labels
//增加节日氛围样式标签，形如: "special_style":"1"
char SPECIAL_STYLE_WHITE_USER_DICT[] = "special_style_white_user_dict";
int add_special_style_to_json(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    if (q_ctx == NULL || p_resource_pool == NULL) {
        return 0;
    }

    if (SpecialStyleWhiteUserDict::seek(adv_data.user_id) != NULL) {
        CDEBUG_LOG("user_id[%u] hit white userid list, pack special_style_tag", adv_data.user_id);
        json_dict["special_style"] = p_resource_pool->create<bsl::var::String>("1");
    } else {
        CDEBUG_LOG("user_id[%u] skip pack special_style_tag", adv_data.user_id);
    }
    
    return 0;
}

int handle_monitor_url_field_blacklist(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    if (q_ctx == NULL || p_resource_pool == NULL || !g_switches_on(enable_monitor_url_blacklist)) {
        return 0;
    }
    
    advt_data_t* adv = &adv_data;
    bool user_id_filter = (MonitorUrlBlackList::seek(
            MonitorExposureUrlValueType::MONITOR_USER_ID, adv->user_id) != nullptr);
    bool entity_id_filter = (MonitorUrlBlackList::seek(
            MonitorExposureUrlValueType::MONITOR_ENTITY_ID, adv->entity_id_new) != nullptr);
    adv->is_monitor_url_blacklist = user_id_filter || entity_id_filter;

    CDEBUG_LOG("MonitorUrlBlackList adv[%llu] filter true user_id[%d] entity_id[%d]",
            adv->idea_id, user_id_filter, entity_id_filter);

    if (adv->is_monitor_url_blacklist) {
        bool trans_from_filter = (MonitorUrlBlackList::seek(
                MonitorExposureUrlValueType::MONITOR_TRANS_FROM, adv->trans_form) != nullptr);
        bool trans_type_filter = (MonitorUrlBlackList::seek(
                MonitorExposureUrlValueType::MONITOR_TRANS_TYPE, adv->trans_type) != nullptr);
        if (trans_from_filter || trans_type_filter) {
            adv->is_monitor_url_blacklist = false;
            CDEBUG_LOG("MonitorUrlBlackList adv[%llu] filter false tran_from[%d] trans_type[%d]",
                    adv->idea_id, trans_from_filter, trans_type_filter);
        }
    }

    return 0;
}

//stage_name : adv_mt_json_process
//strategy_name : url_process
int landing_anchor_process(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    if (q_ctx == NULL || p_resource_pool == NULL) {
        return 0;
    }
    // 域名校验
    std::string anchor_url_hosts = params->anchor_url_hosts();
    bsl::string target_url = bsl::string(adv_data.target_url);    

    if (!is_contain_config_strings(target_url, anchor_url_hosts, ',') || adv_data.adrest_newstyle_list.size() != 0 || adv_data.trans_type != TRANS_TYPE_FORM) {
        CDEBUG_LOG("adv[%lu] does not meet the conditions for setting anchor url, filter it", adv_data.idea_id);
        return 0;
    }
    try {
        bsl::var::Dict& pack_dict = p_resource_pool->create<bsl::var::Dict>();
        //add jump info to adv_data.target_url
        std::string anchor_url = std::string(adv_data.target_url);
        add_params_to_url(anchor_url, "jumpTo=Form");
        
        pack_dict["anchorUrl"] = p_resource_pool->create<bsl::var::String>(anchor_url.c_str());
        pack_dict["buttonName"] = p_resource_pool->create<bsl::var::String>("立即查看");
        // buttonRcvUrl在post阶段会自动填入
        pack_dict["formTitle"] = p_resource_pool->create<bsl::var::String>("立即查看");
        adrest_newstyle_info_t newstyle_info;
        newstyle_info.newstyle_id = FORM_COMP_STYLENO;
        newstyle_info.is_filtered = false;

        bsl::AutoBuffer* p_buf = TD(q_ctx).p_auto_buf;
        p_buf->clear();
        bsl::var::JsonSerializer new_js;
        new_js.serialize(pack_dict, *p_buf);
        newstyle_info.mt_json = p_buf->c_str();
        adv_data.adrest_newstyle_list.push_back(newstyle_info);
        CDEBUG_LOG("add landing page anchor info for adv[%lu] success!", adv_data.idea_id);
    }catch (...) {
        CWARNING_LOG("landing page anchor url process exception");
        return -1;
    }
    return 0;
}


//stage_name : adv_mt_json_process
//strategy_name : url_process
char BES_CALL_TO_ACTION_BUTTON_NAME_DICT[] = "bes_call_to_action_button_name_dict";
extern char CALL_TO_ACTION_BUTTON_NAME_FIX_DICT[];
int bes_call_to_action_process(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    if (q_ctx == NULL || p_resource_pool == NULL) {
        return 0;
    }
    (void) params;
    try {
        ThreadData& td = TD(q_ctx);
        // bes cta查词表
        if (g_switches_on(enable_cta_button_name_to_asp_fix)) {
            uint32_t cmatch = td.aspreq_data.cmatch[0];

            std::tuple<uint64_t, uint32_t, uint32_t> keys[] = {
                        {adv_data.entity_id_new, adv_data.user_id, cmatch},
                        {adv_data.entity_id_new, adv_data.user_id, 0},
                        {adv_data.entity_id_new, 0, cmatch},
                        {adv_data.entity_id_new, 0, 0},
            };
            if(CallToActionButtonNameFixDict::seek_any(keys, [&](auto* item) {
                adv_data.dynamic_stepback_features = std::string(item->content().c_str());
                return true;
            })) {
                CDEBUG_LOG("adv[%lu] entity[%llu] user_id[%lu] cmatch[%lu] fix buttonname[%s]", 
                    adv_data.idea_id, adv_data.entity_id_new, adv_data.user_id, cmatch, adv_data.dynamic_stepback_features);
            } else {
                CDEBUG_LOG("adv[%lu] miss call_to_action_button_name dict, use adrest cta style.", adv_data.idea_id);
            }
        }

        std::vector<adrest_newstyle_info_t>::iterator newstyle_item =
                adv_data.adrest_newstyle_list.begin();
        for (; newstyle_item != adv_data.adrest_newstyle_list.end(); ++newstyle_item) {
            if (newstyle_item->is_filtered) {
                CDEBUG_LOG("adv[%lu] newstyle[%u] is filtered, skip bes call to action process", \
                                    adv_data.idea_id, newstyle_item->newstyle_id);
                continue;
            }
            if (newstyle_item->newstyle_id != CALL_TO_ACTION_STYLENO) {
                CDEBUG_LOG("adv[%lu] newstyle[%u] is not call to action", adv_data.idea_id, newstyle_item->newstyle_id);
                continue;
            }
            bsl::var::GBKJsonDeserializer jd(*p_resource_pool);
            bsl::var::IVar& mt_json_dict = jd.deserialize(newstyle_item->mt_json.c_str());

            // anchor url
            mt_json_dict["anchorUrl"] = p_resource_pool->create<bsl::var::String>(adv_data.target_url);
            CDEBUG_LOG("adv[%lu] newstyle[%u] anchorUrl[%s]", adv_data.idea_id, newstyle_item->newstyle_id, mt_json_dict["anchorUrl"].c_str());

            // desc
            mt_json_dict["desc"] = p_resource_pool->create<bsl::var::String>("");
            CDEBUG_LOG("adv[%lu] newstyle[%u] desc[%s]", adv_data.idea_id, newstyle_item->newstyle_id, mt_json_dict["desc"].c_str());

            // button name
            if (mt_json_dict["actionCallType"].to_uint32() == CALL_TO_ACTION_AUTO) {
                // 自动生成
                const feed::feedas::new_dict::z::BesCallToActionButtonNameDict::V* res_ptr = NULL;
                if (!json_dict["url_type"].is_null() &&
                    (json_dict["url_type"].to_uint32() == APPTYPE_ANDROID || json_dict["url_type"].to_uint32() == APPTYPE_IOS)) {
                    // 应用下载类广告查询词典
                    res_ptr = BesCallToActionButtonNameDict::seek(BES_CALL_TO_ACTION_APP_DOWNLOAD);
                    CDEBUG_LOG("adv[%lu] mt[%u] newstyle[%u] url_type[%u] use app download button", \
                                        adv_data.idea_id, adv_data.mt_id, newstyle_item->newstyle_id, json_dict["url_type"].to_uint32());
                } else {
                    // 非应用下载类广告，按二级行业查询词典
                    res_ptr = BesCallToActionButtonNameDict::seek(adv_data.trade2_meg);
                    CDEBUG_LOG("adv[%lu] mt[%u] newstyle[%u] url_type[%u] trade2_meg[%u] use trade button", \
                                        adv_data.idea_id, adv_data.mt_id, newstyle_item->newstyle_id, json_dict["url_type"].to_uint32(), adv_data.trade2_meg);
                }
                if (!res_ptr) {
                    // 都未查询到，查询通用文案
                    res_ptr = BesCallToActionButtonNameDict::seek(BES_CALL_TO_ACTION_COMMON);
                    CDEBUG_LOG("adv[%lu] mt[%u] newstyle[%u] url_type[%u] trade2_meg[%u] use common button", \
                                        adv_data.idea_id, adv_data.mt_id, newstyle_item->newstyle_id, json_dict["url_type"].to_uint32(), adv_data.trade2_meg);
                }

                if (!res_ptr) {
                    // 查询失败，使用默认文案
                    mt_json_dict["buttonName"] = p_resource_pool->create<bsl::var::String>("点击查看");
                    CDEBUG_LOG("adv[%lu] mt[%u] newstyle[%u] url_type[%u] trade2_meg[%u] use default button name", \
                                        adv_data.idea_id, adv_data.mt_id, newstyle_item->newstyle_id, json_dict["url_type"].to_uint32(), adv_data.trade2_meg);
                    continue;
                }

                if (g_switches_on(bes_call_to_action_random_button)) {
                    // 随机选择文案
                    uint32_t button_chosen = 0;
                    if (!FLAGS_bda_test) {
                        if (res_ptr->words_size() > 0) {
                            button_chosen = rand_r(&(td.rand_seed)) % (res_ptr->words_size());
                            CDEBUG_LOG("adv[%lu] mt[%u] newstyle[%u] choose button index[%u]", \
                                                adv_data.idea_id, adv_data.mt_id, newstyle_item->newstyle_id, button_chosen);
                        } else {
                            mt_json_dict["buttonName"] = p_resource_pool->create<bsl::var::String>("点击查看");
                            CDEBUG_LOG("adv[%lu] mt[%u] newstyle[%u] random button is empty, use default button name", \
                                                adv_data.idea_id, adv_data.mt_id, newstyle_item->newstyle_id);
                            return 0;
                        }
                    }
                    mt_json_dict["buttonName"] = p_resource_pool->create<bsl::var::String>(res_ptr->words(button_chosen).c_str());
                    CDEBUG_LOG("adv[%lu] mt[%u] newstyle[%u] buttonName[%s]", \
                                        adv_data.idea_id, adv_data.mt_id, newstyle_item->newstyle_id, mt_json_dict["buttonName"].c_str());
                }
            } else if (mt_json_dict["actionCallType"].to_uint32() == CALL_TO_ACTION_CUSTOMIZE) {
                // 自定义
                mt_json_dict["buttonName"] = p_resource_pool->create<bsl::var::String>(mt_json_dict["words"].c_str());
                CDEBUG_LOG("adv[%lu] mt[%u] newstyle[%u] buttonName[%s]", \
                                    adv_data.idea_id, adv_data.mt_id, newstyle_item->newstyle_id, mt_json_dict["buttonName"].c_str());
            } else {
                CDEBUG_LOG("adv[%lu] mt[%u] newstyle[%u] has wrong actionCallType[%u]", \
                                    adv_data.idea_id, adv_data.mt_id, newstyle_item->newstyle_id, json_dict["actionCallType"].to_uint32());
            }
            // 序列化json
            bsl::AutoBuffer* p_buf = TD(q_ctx).p_auto_buf;
            p_buf->clear();
            bsl::var::JsonSerializer new_js;
            new_js.serialize(mt_json_dict, *p_buf);

            // 回传给newstyle的mt_json
            newstyle_item->mt_json = p_buf->c_str();
        }
    } catch (...) {
        CWARNING_LOG("bes call to action button process exception");
        return -1;
    }
    return 0;
}


//stage_name : adv_mt_json_process
//strategy_name : url_process
int call_to_action_anchor_process(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    if (g_switches_on(enable_call_to_action_anchor_process)) {
        if (q_ctx == NULL || p_resource_pool == NULL) {
            return 0;
        }
        // 域名校验
        std::string anchor_url_hosts = params->anchor_url_hosts();
        bsl::string target_url = bsl::string(adv_data.target_url);

        try {
            std::vector<adrest_newstyle_info_t>::iterator newstyle_item =
                    adv_data.adrest_newstyle_list.begin();
            for (; newstyle_item != adv_data.adrest_newstyle_list.end(); ++newstyle_item) {
                if (newstyle_item->is_filtered != false || newstyle_item->newstyle_id != 16578){
                    CDEBUG_LOG("newstyle[%u] is filtered and is_filtered=[%d]",
                            newstyle_item->newstyle_id, newstyle_item->is_filtered);
                    continue;
                }
                // 解析newstyle mt_json
                bsl::var::GBKJsonDeserializer jd(*p_resource_pool);
                bsl::var::IVar& mt_json_dict = jd.deserialize(newstyle_item->mt_json.c_str());
                std::string anchor_url = std::string(adv_data.target_url);

                if (is_contain_config_strings(target_url, anchor_url_hosts, ',')
                        && adv_data.trans_type == TRANS_TYPE_FORM) { // 移动营销页和表单转化目标的设置跳转
                    CDEBUG_LOG("adv[%lu] trans_type[%u] meet the conditions for setting anchor url",\
                            adv_data.idea_id, adv_data.trans_type) ;
                    add_params_to_url(anchor_url, "jumpTo=Form"); // 设置锚点url
                }
                mt_json_dict["anchorUrl"] = p_resource_pool->create<bsl::var::String>(anchor_url.c_str());
                // 计费串buttonRcvUrl在post阶段build_newstyle_rcv_url填入

                // 记录打点信息
                adv_data.call_to_action_text = std::string(mt_json_dict["buttonName"].c_str());
                CDEBUG_LOG("newstyle[%u] text[%s]", newstyle_item->newstyle_id, adv_data.call_to_action_text.c_str());

                // 序列化json
                bsl::AutoBuffer* p_buf = TD(q_ctx).p_auto_buf;
                p_buf->clear();
                bsl::var::JsonSerializer new_js;
                new_js.serialize(mt_json_dict, *p_buf);

                // 传回给newstyle的mt_json
                newstyle_item->mt_json = p_buf->c_str();

                CDEBUG_LOG("adv[%lu] mt_json[%s] add anchor url success!",\
                        adv_data.idea_id, newstyle_item->mt_json.c_str());
            }
        }catch (...) {
            CWARNING_LOG("call to action anchor url process exception");
            return -1;
        }
    }
    return 0;
}

char PA_ESTORE_C2S_USERID_WHITELIST_DICT[] = "pa_estore_c2s_userid_whitelist_dict";
int set_c2s_status(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    if (q_ctx == NULL || p_resource_pool == NULL) {
        return 0;
    }
    if (PaEstoreC2sUseridWhitelistDict::seek(adv_data.user_id) != NULL) {
        bool enable_c2s = false;
        for (const uint32_t& adtype : PD()->global_params_conf->enable_c2s_adtypes()) {
            if (adtype == 0) {
                enable_c2s = true;
                CDEBUG_LOG("enable all adtypes for c2s");
                break;
            } else if (adtype == adv_data.ad_type) {
                enable_c2s = true;
                CDEBUG_LOG("enable adtype[%i] for c2s", adv_data.ad_type);
                break;
            }
        }
        if (enable_c2s) {
            adv_data.is_c2s = 1;
            json_dict["is_c2s"] =  p_resource_pool->create<bsl::var::Int32>(adv_data.is_c2s);
            CDEBUG_LOG("get is_c2s[%i] from pa estore c2s userid whitelist dict, "
                    "need to set c2s status[%i]", 
                    adv_data.is_c2s, 
                    json_dict["is_c2s"].to_int32());
        }
    }
    return 0;
}


//stage_name : adv_mt_json_process
//strategy_name : url_process
// BES再营销userid白名单
char BES_REMARKET_USERID_WHITELIST_DICT[] = "bes_remarket_userid_whitelist_dict";
char BES_HUAWEI_OAID_CUSTOMER_WHITELIST_DICT[] = "bes_huawei_oaid_customer_whitelist_dict";
int monitor_url_process(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    if (q_ctx == NULL || p_resource_pool == NULL) {
        return 0;
    }
    // api回传:   替换monitor_url中的通配符, 存入feedback_url
    // 非api回传：替换target_url中的通配符
    // 有monitor_url一律走api回传
    // target_url中的通配符一律替换
    if (!json_dict.get("monitor_url").is_null() && strlen(json_dict["monitor_url"].c_str())) {

        // 针对BES流量的再营销广告, 屏蔽moniter_url
        if (g_switches_on(bes_remark_drop_monitor_url) &&
                (is_intvalue_in_config(
                    PD()->global_params_conf->bes_remarket_miningtype_list(), adv_data.mining_type) || 
                 (g_switches_on(auto_media_update_feedas_v6) && is_intvalue_in_config(
                    PD()->global_params_conf->automedia_drop_monitor_url_mining_type_list(), adv_data.mining_type))
                )
        ) {
            CDEBUG_LOG("bes_remark_drop_monitor_url: adv[%llu] mining_type[%u] monitor_url[%s]", 
                    adv_data.idea_id, adv_data.mining_type, json_dict["monitor_url"].c_str());

            if (BesRemarketUseridWhitelistDict::seek(adv_data.user_id) != NULL) {
                CDEBUG_LOG("bes_remark_drop_monitor_url: hit adv[%llu] mining_type[%u]", 
                        adv_data.idea_id, adv_data.mining_type);
                json_dict.del("monitor_url");
                return 0;
            }
        }

        char tmp_url[MAX_ADV_URL_LEN] = {0};
        int ret = 0;
        // 往monitor_url里添加ocpx_extinfos字段,用于填充一些额外字段, 中间用";"分割
        // 示例: "1;2;3", 前端限制20个字节，否则会截断
        // 一期添加ocpm level字段，区分ocpm和ocpc转化
        if (g_switches_on(monitor_url_add_ocpm_flag) &&
                (adv_data.bid_type == OCPC_BID_TYPE || adv_data.ocpm_level)) {
            if (std::string(json_dict["monitor_url"].c_str()).find("?")
                    != std::string::npos) {
                ret = snprintf(tmp_url, MAX_ADV_URL_LEN, "%s&ocpx_extinfos=%u",
                        json_dict["monitor_url"].c_str(), adv_data.ocpm_level);
                CDEBUG_LOG("add ocpx_extinfos to monitor_url");
            } else {
                ret = snprintf(tmp_url, MAX_ADV_URL_LEN, "%s",
                        json_dict["monitor_url"].c_str());
                if (g_switches_on(monito_url_ocpx_para_check)) {
                    CFATAL_LOG("ocpx_monitor_url has no parameters, unit[%lu], url[%s]",
                            adv_data.unit_id, json_dict["monitor_url"].c_str());
                }
            }
        } else {
            ret = snprintf(tmp_url, MAX_ADV_URL_LEN, "%s", json_dict["monitor_url"].c_str());
        }

        // warining(!!!): 注意如果对monitor_url存在改动，请放在该位置之前!!!!!!!!!!!
        // 荣耀设备兼容华为oaid
        if (g_switches_on(bes_adapt_honor_oaid) && TD(q_ctx).aspreq_data.oaid_r[0] != 0) {
            
            std::string url_hw = std::string(json_dict["monitor_url"].c_str());
            char tmp_hw_url[MAX_ADV_URL_LEN] = {0};
            int hw_ret = 0;

            // 判断是否命中白名单, 如果命中的话，兼容透传huawei url
            if (BesHuaweiOaidCustomerWhitelistDict::seek(adv_data.entity_id_new, 1) != NULL 
                    || BesHuaweiOaidCustomerWhitelistDict::seek(adv_data.user_id, 2) != NULL) {
                adv_data.is_hit_huawei_oaid_whitelist = true;

                CDEBUG_LOG("hit huawei oaid whitelist, before adv[%llu] url_hw[%s]", adv_data.idea_id,  url_hw.c_str());
                for (const auto& [source, target] : REPLACE_HONOR_OAID) {
                    replace_title_wildcard(url_hw, target, source);
                }
                CDEBUG_LOG("hit huawei oaid whitelist, after adv[%llu] url_hw[%s]", adv_data.idea_id, url_hw.c_str());
                hw_ret = snprintf(tmp_hw_url, MAX_ADV_URL_LEN, "%s", url_hw.c_str());
            }

            if (hw_ret > 0) {
                replace_adv_wildcard_url_with_map(q_ctx, adv_data, tmp_hw_url, true);
                json_dict["monitor_url_hw"] = p_resource_pool->create<bsl::var::String>(tmp_hw_url);
                adv_data.feedback_url_hw = std::string(json_dict["monitor_url_hw"].c_str());
                CDEBUG_LOG("monitor_url_hw[%s], feedback_url_hw[%s]", 
                        json_dict["monitor_url_hw"].c_str(), adv_data.feedback_url_hw.c_str());
            }
        }


        if (ret > 0) {
            replace_adv_wildcard_url_with_map(q_ctx, adv_data, tmp_url, true);
            json_dict["monitor_url"] = p_resource_pool->create<bsl::var::String>(tmp_url);
            adv_data.feedback_url = std::string(json_dict["monitor_url"].c_str());
            CDEBUG_LOG("monitor_url[%s], feedback_url[%s]",
                    json_dict["monitor_url"].c_str(), adv_data.feedback_url.c_str());
        }
    }
    return 0;
}

int append_k12_keid_wildcard_to_url(bsl::string& tmp_url, advt_data_t& adv) {
    size_t pos1 = tmp_url.find("{{KEID}}");
    size_t pos2 = tmp_url.find("__KEID__");
    if ((pos1 != bsl::string::npos) || (pos2 != bsl::string::npos)) {
        CDEBUG_LOG("adv[%lu] userid[%u] tmp_url[%s] contains KEID ", adv.idea_id, adv.user_id, tmp_url.c_str());
        return 0;
    }
    size_t pos = tmp_url.find('?');
    if (pos == bsl::string::npos) {
        tmp_url.appendf("?");
    } else {
        if (pos != tmp_url.length() - 1) {
            tmp_url.appendf("&");
        }
    }
    tmp_url.appendf("KEID={{KEID}}");
    CDEBUG_LOG("success add KEID, tmp_url is [%s]", tmp_url.c_str());
    return 0;
}

int add_dict_keid_wildcard_to_all_url(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv) {
    if (q_ctx == NULL || p_resource_pool == NULL) {
        return 0;
    }
    if (!adv.need_deliver_keid) {
        return 0;
    }

    // target_url
    bsl::string target_url = bsl::string(adv.target_url);
    append_k12_keid_wildcard_to_url(target_url, adv);
    snprintf(adv.target_url, sizeof(adv.target_url), "%s", target_url.c_str());
    CDEBUG_LOG("add_dict_keid_wildcard to target_url[%s] success", adv.target_url);

    // video_target_rcv_url
    if (!json_dict.get("video_target_rcv_url").is_null() 
        && (strlen(json_dict["video_target_rcv_url"].c_str()) != 0)) {
        bsl::string tmp_url = bsl::string(json_dict["video_target_rcv_url"].c_str());
        append_k12_keid_wildcard_to_url(tmp_url, adv);
        json_dict["video_target_rcv_url"] = p_resource_pool->create<bsl::var::String>(tmp_url.c_str());
        CDEBUG_LOG("add_dict_keid_wildcard to video_target_rcv_url[%s] success", tmp_url.c_str());
    }
    // url
    if (!json_dict.get("url").is_null() 
        && (strlen(json_dict["url"].c_str()) != 0)) {
        bsl::string tmp_url = bsl::string(json_dict["url"].c_str());
        append_k12_keid_wildcard_to_url(tmp_url, adv);
        json_dict["url"] = p_resource_pool->create<bsl::var::String>(tmp_url.c_str());
        CDEBUG_LOG("add_dict_keid_wildcard to url[%s] success", tmp_url.c_str());
    }
    // monitor_url
    if (!json_dict.get("monitor_url").is_null() 
        && (strlen(json_dict["monitor_url"].c_str()) != 0)) {
        bsl::string tmp_url = bsl::string(json_dict["monitor_url"].c_str());
        append_k12_keid_wildcard_to_url(tmp_url, adv);
        json_dict["monitor_url"] = p_resource_pool->create<bsl::var::String>(tmp_url.c_str());
        CDEBUG_LOG("add_dict_keid_wildcard to monitor_url[%s] success", tmp_url.c_str());
    }
    // exposure_url
    if (!json_dict.get("exposure_url").is_null() 
        && (strlen(json_dict["exposure_url"].c_str()) != 0)) {
        bsl::string tmp_url = bsl::string(json_dict["exposure_url"].c_str());
        append_k12_keid_wildcard_to_url(tmp_url, adv);
        json_dict["exposure_url"] = p_resource_pool->create<bsl::var::String>(tmp_url.c_str());
        CDEBUG_LOG("add_dict_keid_wildcard to exposure_url[%s] success", tmp_url.c_str());
    }

    return 0;
}

//stage_name : append_k12_keid_wildcard
//strategy_name : url_process
int append_k12_keid_wildcard(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv,
        const StylePluginParams* params) {
    if (q_ctx == NULL || p_resource_pool == NULL) {
        return 0;
    }
    if (!g_switches_on(enable_deliver_k12fl_expinfo)) {
        return 0;
    }

    if (g_switches_on(add_keid_from_dict)) {
        int ret = add_dict_keid_wildcard_to_all_url(q_ctx, json_dict, p_resource_pool, adv);
        if (ret != 0) {
            CDEBUG_LOG("add_dict_keid_wildcard_to_all_url failed");
        } else {
            CDEBUG_LOG("add_dict_keid_wildcard_to_all_url success");
        }
        return 0;
    }
 
    if (!adv.need_deliver_k12fl_expinfo) {
        return 0;
    }

    // url video_target_rcv_url monitor_url anchorUrl imlpUrl
    if (g_switches_on(fix_k12fl_replace_landingpage_url)) { 
        if (!json_dict.get("video_target_rcv_url").is_null() 
            && (strlen(json_dict["video_target_rcv_url"].c_str()) != 0)) {
            bsl::string tmp_url = bsl::string(json_dict["video_target_rcv_url"].c_str());
            append_k12_keid_wildcard_to_url(tmp_url, adv);
            json_dict["video_target_rcv_url"] = p_resource_pool->create<bsl::var::String>(tmp_url.c_str());
            CDEBUG_LOG("add k12_keid_wildcard to video_target_rcv_url[%s] success", tmp_url.c_str());
        }
        if (!json_dict.get("url").is_null() 
            && (strlen(json_dict["url"].c_str()) != 0)) {
            bsl::string tmp_url = bsl::string(json_dict["url"].c_str());
            append_k12_keid_wildcard_to_url(tmp_url, adv);
            json_dict["url"] = p_resource_pool->create<bsl::var::String>(tmp_url.c_str());
            CDEBUG_LOG("add k12_keid_wildcard to url[%s] success", tmp_url.c_str());
        }
        if (!json_dict.get("monitor_url").is_null() 
            && (strlen(json_dict["monitor_url"].c_str()) != 0)) {
            bsl::string tmp_url = bsl::string(json_dict["monitor_url"].c_str());
            append_k12_keid_wildcard_to_url(tmp_url, adv);
            json_dict["monitor_url"] = p_resource_pool->create<bsl::var::String>(tmp_url.c_str());
            CDEBUG_LOG("add k12_keid_wildcard to monitor_url[%s] success", tmp_url.c_str());
        }
    }

    bsl::string target_url = bsl::string(adv.target_url);
    size_t pos1 = target_url.find("{{KEID}}");
    size_t pos2 = target_url.find("__KEID__");
    if ((pos1 != bsl::string::npos) || (pos2 != bsl::string::npos)) {
        CDEBUG_LOG("adv[%lu] userid[%u] target_url[%s] contains KEID ", 
            adv.idea_id, adv.user_id, target_url.c_str());
        return 0;
    }
    size_t pos = target_url.find('?');
    if (pos == bsl::string::npos) {
        target_url.appendf("?KEID={{KEID}}");
        CDEBUG_LOG("adv[%lu] target_url[%s] add ?KEID={{KEID}}", adv.idea_id, target_url.c_str());
    } else {
        if (pos != target_url.length() - 1) {
            target_url.appendf("&");
            CDEBUG_LOG("adv[%lu] target_url[%s] add &", adv.idea_id, target_url.c_str());
        }
        target_url.appendf("KEID={{KEID}}");
        CDEBUG_LOG("adv[%lu] target_url[%s] add KEID={{KEID}}", adv.idea_id, target_url.c_str());
    }
    snprintf(adv.target_url, MAX_ADV_URL_LEN, "%s", target_url.c_str());
    CDEBUG_LOG("success add KEID, target_url is [%s]", adv.target_url);

    return 0;
}
 
//stage_name : adv_mt_json_process
//strategy_name : url_process
int target_url_wildcard_replace(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    if (q_ctx == NULL || p_resource_pool == NULL) {
        return 0;
    }

    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    uint32_t cmatch = aspreq_data.cmatch[0];
    const char* app_sid = aspreq_data.chargelog[0].app_sid;
    const char* tu = aspreq_data.chargelog[0].tu;

    CHECK_FUNC(replace_adv_wildcard_url_with_map(q_ctx, adv_data, adv_data.target_url), -1,
            "replace target wildcard url failed");
    CDEBUG_LOG("after replacing wildcard, target_url[%s]", adv_data.target_url);
    
    if (g_switches_on(quick_app_enable_reward) && adv_data.target_url[0] != '\0' && json_dict["powerUrl"].is_null()) {
        uint32_t percent = 0;
        std::tuple<uint32_t, const char*, uint32_t> keys[] = {
            {cmatch, tu, adv_data.user_id},
            {cmatch, app_sid, adv_data.user_id},
            {cmatch, "*", adv_data.user_id},
        };

        if (RewardBrowseHack::seek_any(keys, [&percent](const auto* item) {
                percent = item->percent();
                return true;
            })) {
            if (FLAGS_bda_test || percent > (std::rand() % 100)) {
                CDEBUG_LOG("adv[%u] mt_id[%u] cmatch[%u] appsid[%s] tu[%s] hack reward browse",
                        adv_data.user_id, adv_data.mt_id, cmatch, app_sid, tu);

                adv_data.reward_browse_hack_flag = true;
                // adv_data.mt_id = REWARD_BROWSE_DOWNLOAD;
            }
        }
    }
    return 0;
}

//stage_name : adv_mt_json_process
//strategy_name : url_process
char TOPON_DOCID_JUMP_URL[] = "topon_docid_jump_url_dict";
int ori_landing_url_process(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    if (q_ctx == NULL || p_resource_pool == NULL) {
        return 0;
    }

    // 4. 为所有主mt添加广告主落地页裸链
    json_dict["ori_landing_url"] = p_resource_pool->create<bsl::var::String>(adv_data.target_url);
    CDEBUG_LOG("adv[%ld] mt_id[%d] add ori_landing_url[%s]", adv_data.idea_id, adv_data.mt_id,
            json_dict["ori_landing_url"].c_str());
    if (adv_data.is_parallel_charge) {
        json_dict["ori_landing_url"] = p_resource_pool->create<bsl::var::String>(adv_data.target_url);
        std::string parallel_charge_url = PD()->global_params_conf->parallel_charge_url();
        replace_target_url(adv_data, parallel_charge_url.c_str());
        CDEBUG_LOG("adv[%lu] mt_id[%d] is_parallel_charge[%u] ori_landing_url[%s] target_url[%s]",
                adv_data.idea_id, adv_data.mt_id, adv_data.is_parallel_charge,
                json_dict["ori_landing_url"].c_str(), adv_data.target_url);
    }

    return 0;
}

//stage_name : adv_mt_json_process
//strategy_name : url_process
int url_wildcard_replace(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    if (q_ctx == NULL || p_resource_pool == NULL) {
        return 0;
    }
    
    // bdvid
    if (g_switches_on(enable_bdvid_append)) {
        auto* bdvid_res = BdvidAppendDict::seek(adv_data.user_id);
        if (nullptr != bdvid_res) {
            if (!json_dict.get("url").is_null() && strlen(json_dict["url"].c_str())) {
                CDEBUG_LOG("url adv[%llu] before append url[%s]", adv_data.idea_id, json_dict["url"].c_str());
                std::string json_dict_url = json_dict["url"].c_str();
                std::string bd_vid_key = "bd_vid=";
                std::string bd_vid_item = bd_vid_key + MZ_URL_WILDCARD_BD_VID;
                if (json_dict_url.find(bd_vid_key) == std::string::npos) {
                    add_params_to_url(json_dict_url, bd_vid_item.c_str());
                    json_dict["url"] = 
                        p_resource_pool->create<bsl::var::String>(json_dict_url.c_str());
                }
                CDEBUG_LOG("url adv[%llu] after append url[%s]", adv_data.idea_id, json_dict["url"].c_str());
            }
        }
    }
    
    //为支持线索API的并行计费，替换原始物料的url中的通配符
    if (!json_dict.get("url").is_null() && strlen(json_dict["url"].c_str())) {
        char tmp_url[MAX_ADV_URL_LEN] = {0};
        int ret = 0;
        ret = snprintf(tmp_url, MAX_ADV_URL_LEN, "%s", json_dict["url"].c_str());
        if (ret > 0) {
            replace_adv_wildcard_url_with_map(q_ctx, adv_data, tmp_url);
            json_dict["url"] = p_resource_pool->create<bsl::var::String>(tmp_url);
            CDEBUG_LOG("after replacing wildcard, url[%s]", json_dict["url"].c_str());
        }
    }
    return 0;
}
 
//stage_name : adv_mt_json_process
//strategy_name : url_process
int exposure_url_process(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    if (q_ctx == NULL || p_resource_pool == NULL) {
        return 0;
    }
    //cpm广告设置曝光检测URL
    if (g_switches_on(exposure_url_enable) && !json_dict["exposure_url"].is_null() &&
            strlen(json_dict["exposure_url"].c_str()) != 0) {

        char tmp_url[MAX_ADV_URL_LEN] = {0};
        int ret = 0;
        ret = snprintf(tmp_url, MAX_ADV_URL_LEN, "%s",
                json_dict["exposure_url"].c_str());
        if (ret > 0) {
            replace_adv_wildcard_url_with_map(q_ctx, adv_data, tmp_url, true);
            adv_data.exposure_url = std::string(tmp_url);
            json_dict.del("exposure_url");
            CDEBUG_LOG("idea[%lu] add exposure_url s_url[%s]",
                    adv_data.idea_id, adv_data.exposure_url.c_str());
        }
    }
    return 0;
}

//stage_name : adv_mt_json_process
//strategy_name : url_process
// BES再营销userid->deeplink_url字典
char BES_REMARKET_USERID_MAP_DEEPLINK_UEL_DICT[] = "bes_remarket_userid_map_deeplink_url_dict";
char BES_REMARKET_USERID_MAP_DIAOQI_DEEPLINK_UEL_DICT[] = "bes_remarket_userid_map_diaoqi_deeplink_url_dict";
char BES_NAURL_USERID[] = "bes_na_url_userid";
char IOS_DEL_DP_USERID_DICT[] = "ios_del_dp_userid_dict";
char ADV_NA_URL_DICT[] = "adv_na_url_dict";
int na_url_process(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    if (q_ctx == NULL || p_resource_pool == NULL) {
        return 0;
    }

    const aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;

    // android上激活广告传了包名，在已安装未激活的情况下可以通过包名调起app产生激活
    // ios没有包名调起功能，因此补充调起链接，若调起失败仍会正常触发下载
    // 未安装app的时候，如果有调起链接会触发调起，失败后跳转落地页下载，去调dp后会转变为半屏下载，缩短下载链路

    if (g_switches_on(ios_active_add_na_url)
            && aspreq_data.os_id == MOB_OS_ID_IPHONE
            && !aspreq_data.ios_iad_effective_appid_set.empty()
            && adv_data.trans_type == TRANS_TYPE_ACTIVATE) {

        bool na_url_empty = (json_dict["na_url"].is_null() || json_dict["na_url"].c_str_len() == 0);
        bool ulkUrl_empty = (json_dict["ulkUrl"].is_null() || json_dict["ulkUrl"].c_str_len() == 0);

        // 判断app安装状态
        uint32_t app_install_state = UNKNOWN_INSTALL;
        if (!adv_data.adappid_from_json_apkname.empty() && adv_data.adappid_from_json_apkname != "-") {
            uint64_t adappid_from_json_apkname = strtoul(adv_data.adappid_from_json_apkname.c_str(), NULL, 10);
            if (aspreq_data.iad_applist_appid.find(adappid_from_json_apkname) != aspreq_data.iad_applist_appid.end()) {
                app_install_state = INSTALLED;
            } else if (aspreq_data.ios_iad_effective_appid_set.find(adappid_from_json_apkname) != aspreq_data.ios_iad_effective_appid_set.end()) {
                app_install_state = UNINSTALLED;
            }
        }
        CDEBUG_LOG("user_id[%llu] app_id[%s] app_install_state[%u]", 
            adv_data.user_id, adv_data.adappid_from_json_apkname.c_str(), app_install_state);

        // 未安装/未知状态，如果有dp，则删除，缩短下载链路
        // 已安装/未知状态，如果没有dp，则添加，触发调起，增加安装未激活情况下的激活cv
        if (((g_switches_on(del_dp_ulk_for_uninstalled_active) && app_install_state == UNINSTALLED)
                    || (g_switches_on(del_dp_ulk_for_unknown_active) && app_install_state == UNKNOWN_INSTALL))
                && (!na_url_empty || !ulkUrl_empty)
                && IosDelDpUseridDict::seek(adv_data.user_id) != NULL) {
            if (!na_url_empty) {
                CDEBUG_LOG("user_id[%llu] del na_url[%s]", adv_data.user_id, json_dict["na_url"].c_str());
                json_dict.del("na_url");
            }

            if (!ulkUrl_empty) {
                CDEBUG_LOG("user_id[%llu] del ulk_url[%s]", adv_data.user_id, json_dict["ulkUrl"].c_str());
                json_dict.del("ulkUrl");
                json_dict.del("ulkScheme");
            }
        } else if (((g_switches_on(add_dp_ulk_for_installed_active) && app_install_state == INSTALLED)
                    || (g_switches_on(add_dp_ulk_for_unknown_active) && app_install_state == UNKNOWN_INSTALL))
                && (na_url_empty || ulkUrl_empty)) {
            const feed::feedas::new_dict::z::AdvNaUrlDict::V* dict_ptr = NULL;
            if ((dict_ptr = AdvNaUrlDict::seek(USERID_DIM_NEW, adv_data.user_id)) != NULL) {
                CDEBUG_LOG("seek user_id[%llu] in AdvNaUrlDict", adv_data.user_id);
            } else if ((dict_ptr = AdvNaUrlDict::seek(ENTITY_DIM_NEW, adv_data.entity_id_new)) != NULL) {
                CDEBUG_LOG("seek entity_id_new[%llu] in AdvNaUrlDict", adv_data.entity_id_new);
            }

            if (dict_ptr != NULL) {
                if (na_url_empty && !dict_ptr->na_url().empty()) {
                    json_dict["na_url"] = p_resource_pool->create<bsl::var::String>(dict_ptr->na_url().c_str());
                    CDEBUG_LOG("add na_url[%s]", json_dict["na_url"].c_str());
                }

                if (ulkUrl_empty) {
                    if (!dict_ptr->ulk_url().empty()) {
                        json_dict["ulkUrl"] = p_resource_pool->create<bsl::var::String>(dict_ptr->ulk_url().c_str());
                        CDEBUG_LOG("add ulkUrl[%s]", json_dict["ulkUrl"].c_str());
                    }

                    if (!dict_ptr->ulk_scheme().empty()) {
                        json_dict["ulkScheme"] = p_resource_pool->create<bsl::var::String>(dict_ptr->ulk_scheme().c_str());
                        CDEBUG_LOG("add ulkScheme[%s]", json_dict["ulkScheme"].c_str());
                    }
                }
            }
        }
    }
    
    // bdvid
    if (g_switches_on(enable_bdvid_append)) {
        auto* bdvid_res = BdvidAppendDict::seek(adv_data.user_id);
        if (nullptr != bdvid_res) {
            if (!json_dict.get("na_url").is_null() && strlen(json_dict["na_url"].c_str())) {
                CDEBUG_LOG("na url adv[%llu] before append url[%s]", adv_data.idea_id, json_dict["na_url"].c_str());
                std::string json_dict_url = json_dict["na_url"].c_str();
                std::string bd_vid_key = "bd_vid=";
                std::string bd_vid_item = bd_vid_key + MZ_URL_WILDCARD_BD_VID;
                if (json_dict_url.find(bd_vid_key) == std::string::npos) {
                    add_params_to_url(json_dict_url, bd_vid_item.c_str());
                    json_dict["na_url"] = 
                        p_resource_pool->create<bsl::var::String>(json_dict_url.c_str());
                }
                CDEBUG_LOG("na url adv[%llu] after append url[%s]", adv_data.idea_id, json_dict["na_url"].c_str());
            }
        }
    }
    
    //10. 获取na_url状态
    if (!json_dict["na_url"].is_null() && strlen(json_dict["na_url"].c_str())) {
        adv_data.is_deeplink = 1;

        //deeplink广告na_url通配符替换
        if (g_switches_on(enable_deeplink_wildcard)) {
            char tmp_url[MAX_ADV_URL_LEN] = {0};
            int ret = 0;
            ret = snprintf(tmp_url, MAX_ADV_URL_LEN, "%s", json_dict["na_url"].c_str());
            if (ret > 0) {
                replace_adv_wildcard_url_with_map(q_ctx, adv_data, tmp_url);
                json_dict["na_url"] = p_resource_pool->create<bsl::var::String>(tmp_url);
                CDEBUG_LOG("after replacing wildcard, na_url[%s]",
                        json_dict["na_url"].c_str());
            }
        }
    }

    // bes再营销广告如果是调起再营销, 直接按字典deeplink_url进行填充
    if (g_switches_on(enable_bes_remark_diaoqi_deeplink) &&
            (is_intvalue_in_config(
                PD()->global_params_conf->bes_remarket_miningtype_list(), adv_data.mining_type) || 
             (g_switches_on(auto_media_update_feedas_v6) && is_intvalue_in_config(
                PD()->global_params_conf->automedia_add_deeplink_url_mining_type_list(), adv_data.mining_type))
            )
    ) {

        const feed::feedas::new_dict::z::BesRemarketUseridMapDiaoqiDeeplinkUrlDict::V* 
            bes_remarket_userid_map_diaoqi_deeplink_url_dict_ptr = NULL;
        if ((bes_remarket_userid_map_diaoqi_deeplink_url_dict_ptr = 
                    BesRemarketUseridMapDiaoqiDeeplinkUrlDict::seek(adv_data.user_id)) != NULL) {

            const char* tmp_diaoqi_deeplink_url = bes_remarket_userid_map_diaoqi_deeplink_url_dict_ptr->deeplink_url().c_str();

            adv_data.is_deeplink = 1;
            char tmp_diaoqi_url[MAX_ADV_URL_LEN] = {0};
            int ret = 0;
            ret = snprintf(tmp_diaoqi_url, MAX_ADV_URL_LEN, "%s", tmp_diaoqi_deeplink_url);
            if (ret > 0) {
                replace_adv_wildcard_url_with_map(q_ctx, adv_data, tmp_diaoqi_url);
                json_dict["na_url"] = p_resource_pool->create<bsl::var::String>(tmp_diaoqi_url);
                CDEBUG_LOG("after diaoqi replacing wildcard, na_url[%s]",
                        json_dict["na_url"].c_str());
            }

            CDEBUG_LOG("bes_remark_add_diaoqi_deeplink_url: adv[%llu] mining_type[%u] na_url[%s]",
                    adv_data.idea_id, adv_data.mining_type, json_dict["na_url"].c_str());
        }
    }

    // bes再营销广告如果没有deeplink_url, 就直接按字典deeplink_url进行填充
    if (g_switches_on(bes_remark_add_deeplink_url) &&
            adv_data.is_deeplink <= 0 && 
            (is_intvalue_in_config(
                PD()->global_params_conf->bes_remarket_miningtype_list(), adv_data.mining_type) || 
             (g_switches_on(auto_media_update_feedas_v6) && is_intvalue_in_config(
                PD()->global_params_conf->automedia_add_deeplink_url_mining_type_list(), adv_data.mining_type))
            )
    ) {

        const feed::feedas::new_dict::z::BesRemarketUseridMapDeeplinkUrlDict::V* 
            bes_remarket_userid_map_deeplink_url_dict_ptr = NULL;
        if ((bes_remarket_userid_map_deeplink_url_dict_ptr = 
                    BesRemarketUseridMapDeeplinkUrlDict::seek(adv_data.user_id)) != NULL) {

            const char* tmp_deeplink_url = bes_remarket_userid_map_deeplink_url_dict_ptr->deeplink_url().c_str();

            adv_data.is_deeplink = 1;
            char tmp_url[MAX_ADV_URL_LEN] = {0};
            int ret = 0;
            ret = snprintf(tmp_url, MAX_ADV_URL_LEN, "%s", tmp_deeplink_url);
            if (ret > 0) {
                replace_adv_wildcard_url_with_map(q_ctx, adv_data, tmp_url);
                json_dict["na_url"] = p_resource_pool->create<bsl::var::String>(tmp_url);
                CDEBUG_LOG("after replacing wildcard, na_url[%s]",
                        json_dict["na_url"].c_str());
            }

            CDEBUG_LOG("bes_remark_add_deeplink_url: adv[%llu] mining_type[%u] na_url[%s]",
                    adv_data.idea_id, adv_data.mining_type, json_dict["na_url"].c_str());
        }
    }

    CDEBUG_LOG("set adv_data is_deeplink[%u]", adv_data.is_deeplink);
    
    //bes流量上
    if (g_switches_on(bes_naurl_set_null)) {
        //命中账户名单词表，将na_url置空
        if (!json_dict["na_url"].is_null() &&
                json_dict["na_url"].c_str_len() != 0 &&
                BesNaurlUserid::seek(adv_data.user_id) != NULL) {
            json_dict.del("na_url");
            CDEBUG_LOG("find adv user_id[%lu] in bes_na_url_userid dict and del na_url", 
                    adv_data.user_id);
        }
    }
    
    if (g_switches_on(enable_delete_wildcard_url)
            && !json_dict["na_url"].is_null() && strlen(json_dict["na_url"].c_str())) {
        //为了IOS流量可以调起广告，去掉通配符
        if (MOB_OS_ID_IPHONE == TD(q_ctx).aspreq_data.os_id) {

            char tmp_url[MAX_ADV_URL_LEN] = {0};
            int ret = 0;
            ret = snprintf(tmp_url, MAX_ADV_URL_LEN, "%s", json_dict["na_url"].c_str());
            if (ret>0) {

                CDEBUG_LOG("before wildcard deleted, na_url[%s]",
                                        json_dict["na_url"].c_str());
                delete_adv_wildcard_url(q_ctx, tmp_url);

                json_dict["na_url"] = p_resource_pool->create<bsl::var::String>(tmp_url);

                CDEBUG_LOG("after wildcard deleted, na_url[%s]",
                                        json_dict["na_url"].c_str());
            }
        }
    }
    if (g_switches_on(enable_delete_wildcard_ulk) && !json_dict["ulkUrl"].is_null() 
        && strlen(json_dict["ulkUrl"].c_str()) && MOB_OS_ID_IPHONE == TD(q_ctx).aspreq_data.os_id) {
        char ulk_url[MAX_ADV_URL_LEN] = {0};
        int ret = 0;
        ret = snprintf(ulk_url, MAX_ADV_URL_LEN, "%s", json_dict["ulkUrl"].c_str());
        if (ret > 0) {

            CDEBUG_LOG("before wildcard deleted, ulkUrl[%s]",
                                    json_dict["ulkUrl"].c_str());
            delete_adv_wildcard_url(q_ctx, ulk_url);

            json_dict["ulkUrl"] = p_resource_pool->create<bsl::var::String>(ulk_url);

            CDEBUG_LOG("after wildcard deleted, ulkUrl[%s]",
                                    json_dict["ulkUrl"].c_str());
        }
    }
    
    if (g_switches_on(wechat_add_dp_type)) {
        // 当且仅当
        // 微信小程序预算 & adx流量 & na_url无填充或为空
        if (TD(q_ctx).bes_adcpm_flow_type == BES_ADX_FLOW && adv_data.wechat_field_append_ptr != nullptr &&
                (json_dict["na_url"].is_null() || json_dict["na_url"].c_str_len() == 0)) {
            json_dict["na_url"] =  p_resource_pool->create<bsl::var::String>(adv_data.target_url);
            CDEBUG_LOG("set wechat adv na_url by target_url");
        }
    }

    return 0;
}

int integrate_ad_na_url_process(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    if (q_ctx == NULL || p_resource_pool == NULL) {
        return 0;
    }
    std::string author_ad_na_url = PD()->global_params_conf->author_ad_na_url();
    CDEBUG_LOG("cur srcid[%u] mt_id[%u] author_ad_na_url[%s]", 
            adv_data.src_id, adv_data.mt_id, author_ad_na_url.c_str());
    if (json_dict["na_url"].is_null()) {
        json_dict["na_url"] = p_resource_pool->create<bsl::var::String>(author_ad_na_url.c_str());
        CDEBUG_LOG("adv[%lu] na_url[%s]", adv_data.idea_id, json_dict["na_url"].c_str());
    }
    return 0;
}
//stage_name : adv_mt_json_process
//strategy_name : url_process
char ULK_URL_EXP_DICT[] = "ulk_url_exp_dict";
int ulk_url_process(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    if (q_ctx == NULL || p_resource_pool == NULL) {
        return 0;
    }
    //10. 获取ulk_url状态
    if (!json_dict["ulkUrl"].is_null() && strlen(json_dict["ulkUrl"].c_str())) {
        char tmp_url[MAX_ADV_URL_LEN] = {0};
        int ret = 0;
        ret = snprintf(tmp_url, MAX_ADV_URL_LEN, "%s", json_dict["ulkUrl"].c_str());
        if (ret > 0) {
            replace_adv_wildcard_url_with_map(q_ctx, adv_data, tmp_url);
            json_dict["ulkUrl"] = p_resource_pool->create<bsl::var::String>(tmp_url);
            CDEBUG_LOG("after replacing wildcard, ulkUrl[%s]",
                    json_dict["ulkUrl"].c_str());
        }
    }
    CDEBUG_LOG("set adv_data ukl");

    return 0;
}

//strategy_name : video_rcv_url_process
int video_rcv_url_process(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    if (q_ctx == NULL || p_resource_pool == NULL) {
        return 0;
    }
    // 获取video_target_rcv_url状态
    if (!json_dict["video_target_rcv_url"].is_null() && strlen(json_dict["video_target_rcv_url"].c_str())) {
        char tmp_url[MAX_ADV_URL_LEN] = {0};
        int ret = 0;
        ret = snprintf(tmp_url, MAX_ADV_URL_LEN, "%s", json_dict["video_target_rcv_url"].c_str());
        if (ret > 0) {
            replace_adv_wildcard_url_with_map(q_ctx, adv_data, tmp_url);
            add_params_to_landingpage_url(q_ctx, &adv_data, tmp_url);
            CDEBUG_LOG("video_target_rcv_url[%s] after wildcard and add_params[%s]",
                    json_dict["video_target_rcv_url"].c_str(), tmp_url);
            json_dict["video_target_rcv_url"] = p_resource_pool->create<bsl::var::String>(tmp_url);
            CDEBUG_LOG("process video_target_rcv_url replace of adv[%lu] done.", adv_data.idea_id);
            adv_data.is_video_rcv_url_replaced = true;
        }
    }
    return 0;
}

//stage_name : adv_mt_json_process
//strategy_name : url_process
int add_fid_to_jimuyu(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    if (q_ctx == NULL || p_resource_pool == NULL) {
        return 0;
    }
    if (g_switches_on(add_new_download_url) &&
            !json_dict.get("jump_url").is_null() && strlen(json_dict["jump_url"].c_str())) {
        //jump_url如果是基木鱼的也需要加fid, 目前add_new_download_url开关已关，不处理
        std::string jump_url = json_dict["jump_url"].c_str();
        std::string yidongyingxiaoye_urls = PD()->global_params_conf->yidongyingxiaoye_urls();
        if (is_contain_config_strings(jump_url, yidongyingxiaoye_urls, ',')) {
            std::string fid_params = generate_fid(q_ctx, adv_data);
            add_params_to_url(jump_url, fid_params);
            if (g_switches_on(enable_bd_vid_v2_update)) {
                add_bd_vid_v2(TD(q_ctx), adv_data, jump_url);
                CDEBUG_LOG("add_fid_to_jimuyu jump_url add bd_vid_v2");
            }
            json_dict["jump_url"] = p_resource_pool->create<bsl::var::String>(jump_url.c_str());
            CDEBUG_LOG("jump_url add fid, url is[%s]", jump_url.c_str());
        }
    }
    
    bool is_url_yidongyingxiaoye = false;
    // 判断url是否符合移动营销页host
    std::string yidongyingxiaoye_urls = PD()->global_params_conf->yidongyingxiaoye_urls();
    if (!json_dict.get("url").is_null() && strlen(json_dict["url"].c_str())) {
        std::string url_json = json_dict["url"].c_str();
        if (is_contain_config_strings(url_json, yidongyingxiaoye_urls, ',')) {
            is_url_yidongyingxiaoye = true;
            CDEBUG_LOG("json_dict url has yidongyingxiaoye host.");
        }
    }

    //为移动营销页的target_url末尾添加bd_vid(明文为fid)
    if (g_switches_on(change_domain_name_by_appid)) {
        bsl::string target_url = bsl::string(adv_data.target_url);
        std::string yidongyingxiaoye_urls = PD()->global_params_conf->yidongyingxiaoye_urls();
        if (adv_data.sjh_appid != SJH_APPID_DEFAULT || is_contain_config_strings(target_url, yidongyingxiaoye_urls, 
                ',') || is_url_yidongyingxiaoye) {
            if (g_switches_on(fix_url_fid)) {
                //generate fid
                std::string fid_params = generate_fid(q_ctx, adv_data);
                //add fid to adv_data.target_url
                std::string target_url = std::string(adv_data.target_url);
                add_params_to_url(target_url, fid_params);
                if (g_switches_on(enable_bd_vid_v2_update)) {
                    add_bd_vid_v2(TD(q_ctx), adv_data, target_url);
                    CDEBUG_LOG("add_fid_to_jimuyu generate bd_vid_v2 for target_url");
                }
                snprintf(adv_data.target_url, MAX_ADV_URL_LEN, "%s", target_url.c_str());
                CDEBUG_LOG("after add fid, adv_data target_url is [%s]", adv_data.target_url);
                //add fid to json_dict["url"]
                if (!json_dict.get("url").is_null() && strlen(json_dict["url"].c_str())) {
                    std::string json_dict_url = json_dict["url"].c_str();
                    add_params_to_url(json_dict_url, fid_params);
                    if (g_switches_on(enable_bd_vid_v2_update)) {
                        add_bd_vid_v2(TD(q_ctx), adv_data, json_dict_url);
                        CDEBUG_LOG("add_fid_to_jimuyu generate bd_vid_v2 for json_dict_url");
                    }
                    json_dict["url"] = p_resource_pool->create<bsl::var::String>(json_dict_url.c_str());
                    CDEBUG_LOG("after add fid, json_dict_url is [%s]", json_dict["url"].c_str());
                }

                //add fid to 16545 comp style ["anchorUrl"] , 目前开关已经关,故不再添加fid和bfid
                std::vector<adrest_newstyle_info_t>& adrest_newstyle_list =
                        adv_data.adrest_newstyle_list;
                if (g_switches_on(process_anchor_url_jimuyu) && adrest_newstyle_list.size() > 0) {
                    for (uint32_t i = 0; i < adrest_newstyle_list.size(); i++) {
                        adrest_newstyle_info_t& newstyle_item = adrest_newstyle_list[i];
                        if (newstyle_item.newstyle_id == FORM_COMP_STYLENO){
                            bsl::var::GBKJsonDeserializer jd(*p_resource_pool);
                            bsl::var::IVar& anchor_json_dict = jd.deserialize(newstyle_item.mt_json.c_str());
                            if (anchor_json_dict.get("anchorUrl").is_null() || !strlen(anchor_json_dict["anchorUrl"].c_str())) {
                                CDEBUG_LOG("anchor_json_dict anchorUrl is null");
                                break;
                            }
                            std::string anchor_url = anchor_json_dict["anchorUrl"].c_str();
                            add_params_to_url(anchor_url, fid_params);
                            if (g_switches_on(enable_bd_vid_v2_update)) {
                                add_bd_vid_v2(TD(q_ctx), adv_data, anchor_url);
                                CDEBUG_LOG("add_fid_to_jimuyu generate bd_vid_v2 for anchor_url");
                            }
                            anchor_json_dict["anchorUrl"] = p_resource_pool->create<bsl::var::String>(anchor_url.c_str());
                            CDEBUG_LOG("after add fid, anchor_url is [%s]", anchor_json_dict["anchorUrl"].c_str());

                            bsl::AutoBuffer* p_buf = TD(q_ctx).p_auto_buf;
                            p_buf->clear();
                            bsl::var::JsonSerializer new_js;
                            new_js.serialize(anchor_json_dict, *p_buf);
                            newstyle_item.mt_json = p_buf->c_str();
                        }
                    }
                }
            } else if(!g_switches_on(enable_bd_vid_v2_update)) {
                add_bdvid_to_target_url(adv_data, q_ctx);
            }

            //添加bfid
            if (g_switches_on(add_bfid_and_bd_bxst_to_url) && !g_switches_on(enable_bd_bxst_v2_update)){
                CDEBUG_LOG("execute add bfid process");
                std::string bfid_params = "bfid=" + generate_bfid(q_ctx, adv_data);
                std::string target_url = std::string(adv_data.target_url);
                add_params_to_url(target_url, bfid_params);
                snprintf(adv_data.target_url, MAX_ADV_URL_LEN, "%s", target_url.c_str());
                CDEBUG_LOG("after add bfid, adv_data target_url is [%s]", adv_data.target_url);
                if (!json_dict.get("url").is_null() && strlen(json_dict["url"].c_str())) {
                    std::string json_dict_url = json_dict["url"].c_str();
                    add_params_to_url(json_dict_url, bfid_params);
                    json_dict["url"] = p_resource_pool->create<bsl::var::String>(json_dict_url.c_str());
                    CDEBUG_LOG("after add bfid, json_dict_url is [%s]", json_dict["url"].c_str());
                }
            } 
            if (g_switches_on(enable_bd_bxst_v2_update)){
                CDEBUG_LOG("execute add bd_bxst process");
                std::string target_url = std::string(adv_data.target_url);
                std::string bdbxst_str = "bd_bxst=";
                generate_bdbxst_v2(TD(q_ctx), adv_data, bdbxst_str);
                add_params_to_url(target_url, bdbxst_str);
                CDEBUG_LOG("add_fid_to_jimuyu add bd_bxst[%s] to target_url", bdbxst_str.c_str());
                snprintf(adv_data.target_url, MAX_ADV_URL_LEN, "%s", target_url.c_str());
                CDEBUG_LOG("after add bd_bxst, adv_data target_url is [%s]", adv_data.target_url);
                if (!json_dict.get("url").is_null() && strlen(json_dict["url"].c_str())) {
                    std::string json_dict_url = json_dict["url"].c_str();
                    add_params_to_url(json_dict_url, bdbxst_str);
                    CDEBUG_LOG("add_fid_to_jimuyu add bd_bxst[%s] to json_dict_url", bdbxst_str.c_str());
                    json_dict["url"] = p_resource_pool->create<bsl::var::String>(json_dict_url.c_str());
                    CDEBUG_LOG("after add bd_bxst, json_dict_url is [%s]", json_dict["url"].c_str());
                }
            } 

            CDEBUG_LOG("domain changed by sjh_id, sjh_appid[%d]", adv_data.sjh_appid);
        }
    } else if(!g_switches_on(enable_bd_vid_v2_update)) {
        bsl::string target_url = bsl::string(adv_data.target_url);

        std::string yidongyingxiaoye_urls = PD()->global_params_conf->yidongyingxiaoye_urls();
        if (is_contain_config_strings(target_url, yidongyingxiaoye_urls, ',')) {
            add_bdvid_to_target_url(adv_data, q_ctx);
        } else {
            CDEBUG_LOG("not cip url");
        }
    }
    return 0;
}

//stage_name : adv_mt_json_process
//strategy_name : url_process
//基木鱼落地页替换通用化框架
char JIMUYU_URL_GENERAL_REPLACE_DICT[] = "jimuyu_url_general_replace_dict";
int jimuyu_url_general_replace(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    if (q_ctx == NULL || p_resource_pool == NULL || params == NULL) {
        return 0;
    }
    std::string target_url = adv_data.target_url;
    //先获取host和path，括号之前的，作为key
    size_t position = target_url.find('?');
    std::string key = "";
    bool question_mark = false;
    if (position != std::string::npos) {
        key = target_url.substr(0, position);
        question_mark = true;
    } else {
        key = target_url;
        question_mark = false;
    }
    //获取当前时间
    uint64_t cur_timestamp = std::time(NULL);
    if (FLAGS_bda_test) {
        cur_timestamp = 1602502590;
    }
    //获取当前pv支持的基木鱼落地页策略id
    std::string jimuyu_url_general_replace_strategy_ids = 
        params->jimuyu_url_general_replace_strategy_ids();
    CDEBUG_LOG("jimuyu_url_general_replace target_url[%s] key[%s] time[%u] strategy[%s]", 
            target_url.c_str(), key.c_str(), cur_timestamp, jimuyu_url_general_replace_strategy_ids.c_str());
    const feed::feedas::new_dict::z::JimuyuUrlGeneralReplaceDict::V* jimuyu_url_general_replace_dict_ptr = NULL;
    //用落地页的host和path作为key查询词表
    if ((jimuyu_url_general_replace_dict_ptr = JimuyuUrlGeneralReplaceDict::seek(
                key.c_str())) != NULL) {
        if (cur_timestamp < jimuyu_url_general_replace_dict_ptr->end_time() &&
                cur_timestamp > jimuyu_url_general_replace_dict_ptr->start_time() &&
                is_src_in_config(jimuyu_url_general_replace_strategy_ids, 
                    jimuyu_url_general_replace_dict_ptr->strategy_id())) {
            //必须key命中词表、时间在起始时间内、且策略id命中，才替换落地页
            std::string new_url = jimuyu_url_general_replace_dict_ptr->replace_url().c_str();
            if (!question_mark) {
                //若原落地页没有问号，直接替换
                target_url.replace(0, key.length(), new_url);
            } else {
                if (new_url.find('?') == std::string::npos) {
                    //若目标落地页没有问号
                    target_url.replace(0, key.length(), new_url);
                } else {
                    //目标落地页有问号，需要把原落地页的问号也替换掉并添加&
                    target_url.replace(0, key.length() + 1, new_url + "&");
                }
            }
            CDEBUG_LOG("jimuyu_url_general_replace target_url[%s] to [%s]",
                    adv_data.target_url, target_url.c_str());
            replace_target_url(adv_data, target_url.c_str());
        } else {
            CDEBUG_LOG("jimuyu_url_general_replace not in time or strategy");
        }
    } else {
        CDEBUG_LOG("jimuyu_url_general_replace [%s] not in dict", key.c_str());
    }

    if (json_dict.get("url").is_null() || !strlen(json_dict["url"].c_str())) {
        CDEBUG_LOG("json_dict url is null");
        return 0;
    }
    std::string json_dict_url = json_dict["url"].c_str();
    position = json_dict_url.find('?');
    if (position != std::string::npos) {
        key = json_dict_url.substr(0, position);
        question_mark = true;
    } else {
        key = json_dict_url;
        question_mark = false;
    }
    CDEBUG_LOG("jimuyu_url_general_replace json_dict url[%s] key[%s]",
            json_dict_url.c_str(), key.c_str());
    if ((jimuyu_url_general_replace_dict_ptr = JimuyuUrlGeneralReplaceDict::seek(key.c_str())) != NULL) {
        if (cur_timestamp < jimuyu_url_general_replace_dict_ptr->end_time() &&
                cur_timestamp > jimuyu_url_general_replace_dict_ptr->start_time() &&
                is_src_in_config(jimuyu_url_general_replace_strategy_ids, 
                    jimuyu_url_general_replace_dict_ptr->strategy_id())) {
            //必须key命中词表、时间在起始时间内、且策略id命中，才替换落地页
            std::string new_url = jimuyu_url_general_replace_dict_ptr->replace_url().c_str();
            if (!question_mark) {
                //若原落地页没有问号，直接替换
                json_dict_url.replace(0, key.length(), new_url);
            } else {
                if (new_url.find('?') == std::string::npos) {
                    //若目标落地页没有问号
                    json_dict_url.replace(0, key.length(), new_url);
                } else {
                    //目标落地页有问号，需要把原落地页的问号也替换掉并添加&
                    json_dict_url.replace(0, key.length() + 1, new_url + "&");
                }
            }
            CDEBUG_LOG("jimuyu_url_general_replace json_dict_url[%s] to [%s]",
                    json_dict["url"].c_str(), json_dict_url.c_str());
            json_dict["url"] = p_resource_pool->create<bsl::var::String>(json_dict_url.c_str());
        } else {
            CDEBUG_LOG("jimuyu_url_general_replace json_dict_url not in time or strategy");
        }
    } else {
        CDEBUG_LOG("jimuyu_url_general_replace [%s] not in dict", key.c_str());
    }
    return 0;
}

//stage_name : adv_mt_json_process
//strategy_name : url_process
//基木鱼动态域名替换，查词表替换域名
char JZ_DYNAMIC_HOST_FILE[] = "jz_dynamic_host_file";
int jimuyu_dynamic_host_replace(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    if (q_ctx == NULL || p_resource_pool == NULL) {
        return 0;
    }
    uln_set_multi_schemes(1);
    uln_url_t parsed_url;
    if (0 == uln_parse_url(adv_data.target_url, &parsed_url)) {
        CDEBUG_LOG("parse target_url[%s], host[%s]", adv_data.target_url, parsed_url.host);
        const feed::feedas::new_dict::z::JzDynamicHostFile::V* jz_dynamic_host_file_ptr = NULL;
        if ((jz_dynamic_host_file_ptr = JzDynamicHostFile::seek(
                    parsed_url.host, TD(q_ctx).aspreq_data.region_idx[0])) != NULL) {
            CDEBUG_LOG("jz_dynamic_host_file find orihost[%s]pid[%u]backuphost[%s]",
                    parsed_url.host, TD(q_ctx).aspreq_data.region_idx[0], jz_dynamic_host_file_ptr->backuphost().c_str());
            std::string target_url = adv_data.target_url;
            target_url.replace(target_url.find(parsed_url.host),
                    strlen(parsed_url.host), jz_dynamic_host_file_ptr->backuphost().c_str());
            replace_target_url(adv_data, target_url.c_str());
            json_dict["is_jmy_dynamic_domain"] = p_resource_pool->create<bsl::var::Int32>(1);
        } else {
            CDEBUG_LOG("jz_dynamic_host_file cannot find orihost[%s]pid[%u]",
                    parsed_url.host, TD(q_ctx).aspreq_data.region_idx[0]);
        }
    } else {
        CWARNING_LOG("uln_parse_url target_url failed [%s]", adv_data.target_url);
    }
    
    if (json_dict.get("url").is_null() || !strlen(json_dict["url"].c_str())) {
        CDEBUG_LOG("json_dict url is null");
        return 0;
    }

    std::string json_dict_url = json_dict["url"].c_str();
    if (0 == uln_parse_url(json_dict_url.c_str(), &parsed_url)) {
        CDEBUG_LOG("parse json_dict_url[%s], host[%s]", json_dict_url.c_str(), parsed_url.host);
        const feed::feedas::new_dict::z::JzDynamicHostFile::V* jz_dynamic_host_file_ptr = NULL;
        if ((jz_dynamic_host_file_ptr = JzDynamicHostFile::seek(
                    parsed_url.host, TD(q_ctx).aspreq_data.region_idx[0])) != NULL) {
            CDEBUG_LOG("jz_dynamic_host_file find orihost[%s]pid[%u]backuphost[%s]",
                    parsed_url.host, TD(q_ctx).aspreq_data.region_idx[0], jz_dynamic_host_file_ptr->backuphost().c_str());
            json_dict_url.replace(json_dict_url.find(parsed_url.host),
                    strlen(parsed_url.host), jz_dynamic_host_file_ptr->backuphost().c_str());
            json_dict["url"] = p_resource_pool->create<bsl::var::String>(json_dict_url.c_str());
            json_dict["is_jmy_dynamic_domain"] = p_resource_pool->create<bsl::var::Int32>(1);
            CDEBUG_LOG("after jmy_dynamic_host_replace, json_dict_url is [%s]", json_dict["url"].c_str());
        } else {
            CDEBUG_LOG("jz_dynamic_host_file cannot find orihost[%s]pid[%u]",
                    parsed_url.host, TD(q_ctx).aspreq_data.region_idx[0]);
        }
    } else {
        CWARNING_LOG("uln_parse_url json_dict_url failed [%s]", json_dict_url.c_str());
    }
    return 0;
}  
 
//stage_name : adv_mt_json_process
//strategy_name : url_process
//激励浏览广告基木鱼url, 加入参数fid, bd_vid, ch, reward_type
char REWARD_BROWSE_HACK[] = "reward_browse_hack";
int jimuyu_reward_url_replace(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* /*params*/) {
    if (q_ctx == NULL || p_resource_pool == NULL) {
        return 0;
    }

    std::string tmp_url;

    if (g_switches_on(quick_app_enable_reward) &&  adv_data.reward_browse_hack_flag) {
        tmp_url = adv_data.target_url;
    }

    try {
        if (g_switches_on(quick_app_enable_reward) && adv_data.reward_browse_hack_flag) {
            ;
        } else if (!json_dict["powerUrl"].is_null() && strlen(json_dict["powerUrl"].c_str())) {
            tmp_url = json_dict["powerUrl"].c_str();
        }

        if (!tmp_url.empty()) {
            std::string fid_params = generate_fid(q_ctx, adv_data);
            add_params_to_url(tmp_url, fid_params);
            json_dict["jimuyu_reward_url"] = p_resource_pool->create<bsl::var::String>(tmp_url.c_str());
            json_dict.del("powerUrl");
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

//stage_name : adv_mt_json_process
//strategy_name : url_process
//video bd264 plus
char VIDEO_URL_REPLACE_BD264_PLUS_DICT[] = "video_url_replace_bd264_plus_dict";
int video_cdn_bd264_plus(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    if (q_ctx == NULL || p_resource_pool == NULL) {
        return 0;
    }
    ThreadData& td = TD(q_ctx);
    CHECK_STAT_FATAL((td.src_info != NULL), -1, "td.src_info is null");
    if (json_dict["video_url"].is_null() || 0 == json_dict["video_url"].c_str_len()) {
        CDEBUG_LOG("idea_id[%lu] has no video-url ", adv_data.idea_id);
        return 0;
    }
    auto* res_ptr = VideoUrlReplaceBD264PlusDict::seek(json_dict["video_url"].c_str());
    if (res_ptr) {
        ubmonitor::monitor_record_general_value(q_ctx, 1, "hit_bd264_plus_video_dict", "video_cdn");
        CDEBUG_LOG("video url replace ori[%s] to [%s]",
                json_dict["video_url"].c_str(), res_ptr->bd264_plus_video_url().c_str());
        json_dict["video_url"] = p_resource_pool->create<bsl::var::String>(res_ptr->bd264_plus_video_url().c_str());
        if (!json_dict["reserved"].is_null()) {
            json_dict["reserved"]["bitRate"] = p_resource_pool->create<bsl::var::Double>(res_ptr->bitRate());
            json_dict["reserved"]["moovSize"] = p_resource_pool->create<bsl::var::Int32>(res_ptr->moovSize());
            CDEBUG_LOG("video replace bitRate[%.2lf] moovSize[%d]", res_ptr->bitRate(), res_ptr->moovSize());
        }
    } else {
        ubmonitor::monitor_record_general_value(q_ctx, 0, "hit_bd264_plus_video_dict", "video_cdn");
    }

    CDEBUG_LOG("video url replace bd264 plus finish [%s]", json_dict["video_url"].c_str());
    return 0;
}



//stage_name : adv_mt_json_process
//strategy_name : url_process
//video bd265 url 
char VIDEO_URL_REPLACE_BD265_DICT[] = "video_url_replace_bd265_dict";
int video_cdn_bd265(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    if (q_ctx == NULL || p_resource_pool == NULL) {
        return 0;
    }
    ThreadData& td = TD(q_ctx);
    CHECK_STAT_FATAL((td.src_info != NULL), -1, "td.src_info is null");
    if (g_switches_on(bd265_add_record)) {
        if (json_dict["video_url"].is_null() || 0 == json_dict["video_url"].c_str_len()) {
            CDEBUG_LOG("idea_id[%lu] has no video-url ", adv_data.idea_id);
            return 0;
        }
    }
    if (!g_switches_on(close_bd265_video_score_threshold) && (0 == td.src_info->enable_video_bd265() ||
            td.bd265_video_play_score < td.src_info->bd265_video_play_score_threshold() ||
            td.bd265_video_device_score < td.src_info->bd265_video_device_score_threshold())) {
        CDEBUG_LOG("this pv no need video_cdn_bd265");
        if (g_switches_on(bd265_add_record)) {
            ubmonitor::monitor_record_general_value(q_ctx, 0, "over_bd265_user_score", "video_cdn");
        }
        return 0;
    }

    if (g_switches_on(bd265_add_record)) {
        ubmonitor::monitor_record_general_value(q_ctx, 1, "over_bd265_user_score", "video_cdn");
    } else {
        if (json_dict["video_url"].is_null() || 0 == json_dict["video_url"].c_str_len()) {
            CDEBUG_LOG("idea_id[%lu] has no video-url ", adv_data.idea_id);
            return 0;
        }
    }
    auto* res_ptr = VideoUrlReplaceBD265Dict::seek(json_dict["video_url"].c_str());
    if (res_ptr) {
        if (g_switches_on(bd265_add_record)) {
            ubmonitor::monitor_record_general_value(q_ctx, 1, "hit_bd265_video_dict", "video_cdn");
        }
        CDEBUG_LOG("video url replace ori[%s] to [%s]",
                json_dict["video_url"].c_str(), res_ptr->bd265_video_url().c_str());
        json_dict["video_url"] = p_resource_pool->create<bsl::var::String>(res_ptr->bd265_video_url().c_str());
        if (!json_dict["reserved"].is_null()) {
            json_dict["reserved"]["bitRate"] = p_resource_pool->create<bsl::var::Double>(res_ptr->bitRate());
            json_dict["reserved"]["moovSize"] = p_resource_pool->create<bsl::var::Int32>(res_ptr->moovSize());
            CDEBUG_LOG("video replace bitRate[%.2lf] moovSize[%d]", res_ptr->bitRate(), res_ptr->moovSize());
        }
    } else {
        if (g_switches_on(bd265_add_record)) {
            ubmonitor::monitor_record_general_value(q_ctx, 0, "hit_bd265_video_dict", "video_cdn");
        }
    }

    CDEBUG_LOG("video url replace bd265 finish [%s]", json_dict["video_url"].c_str());
    return 0;
}

//stage_name : adv_mt_json_process
//strategy_name : url_process
//优化视频cdn带宽限速
int video_cdn_restrict(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    if (q_ctx == NULL || p_resource_pool == NULL) {
        return 0;
    }
    if (g_switches_on(video_cdn_restrict_by_src)) {
        if (!TD(q_ctx).enable_video_cdn_restrict) {
            CDEBUG_LOG("this pv no need video_cdn_restrict");
            return 0;
        }
    }
    if (json_dict["video_url"].is_null() || 0 == json_dict["video_url"].c_str_len()) {
        CDEBUG_LOG("idea_id[%lu] has no video-url ", adv_data.idea_id);
        return 0;
    }
    
    double bitrate = 0;
    int moov_size = 0;
    if (g_switches_on(video_cdn_restrict_fix)) {
        if (json_dict["reserved"].is_null() || json_dict["reserved"]["bitRate"].is_null() || json_dict["reserved"]["moovSize"].is_null()) {
            if (g_switches_on(bd265_add_record)) {
                ubmonitor::monitor_record_general_value(q_ctx, 0, "has_bitrate", "video_cdn");
            }
            CDEBUG_LOG("idea_id[%lu] bitrate or moov_size is null", adv_data.idea_id);
            return 0;
        }
        bitrate = json_dict["reserved"]["bitRate"].to_double();
        moov_size = json_dict["reserved"]["moovSize"].to_int32();
    } else {
        if (json_dict["bitRate"].is_null() || json_dict["moovSize"].is_null()) {
            CDEBUG_LOG("idea_id[%lu] bitrate or moov_size is null", adv_data.idea_id);
            return 0;
        }
        bitrate = json_dict["bitRate"].to_double();
        moov_size = json_dict["moovSize"].to_int32();
    }
    if (bitrate <= 0 || moov_size <= 0) {
        if (g_switches_on(bd265_add_record)) {
            ubmonitor::monitor_record_general_value(q_ctx, 0, "has_bitrate", "video_cdn");
        }
        CDEBUG_LOG("idea_id[%lu] illegal bitrate or moov_size", adv_data.idea_id);
        return 0;
    }
    if (g_switches_on(bd265_add_record)) {
        ubmonitor::monitor_record_general_value(q_ctx, 1, "has_bitrate", "video_cdn");
    }
    std::string video_url = std::string(json_dict["video_url"].c_str());
    std::string video_url_new = video_url;

    float video_speed_control_download_times = params->video_speed_control_download_times();
    if (g_switches_on(video_cdn_restrict_by_src)) {
        video_speed_control_download_times = TD(q_ctx).video_speed_control_download_times;
    }
    int sl = (int)(video_speed_control_download_times * bitrate);
    float video_speed_control_split_second = params->video_speed_control_split_second();
    if (g_switches_on(video_cdn_restrict_by_src)) {
        video_speed_control_split_second = TD(q_ctx).video_speed_control_split_second;
    }
    int split = (int)(video_speed_control_split_second * bitrate + moov_size);
    bsl::string video_speed_params = "";
    video_speed_params.appendf("sle=1&sl=%d&split=%d", sl, split);
    add_params_to_url(video_url_new, std::string(video_speed_params.c_str()));
        CDEBUG_LOG("video url replace cdn restrict, origin[%s] to [%s]",
                video_url.c_str(), video_url_new.c_str());
    json_dict["video_url"] = p_resource_pool->create<bsl::var::String>(video_url_new.c_str());
    CDEBUG_LOG("video url replace cdn restrict finish, origin[%s] to [%s]",
                video_url.c_str(), video_url_new.c_str());
    return 0;
}

//stage_name : adv_mt_json_process
//strategy_name : url_process
int add_video_cdn_params(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    if (q_ctx == NULL || p_resource_pool == NULL) {
        return 0;
    }
    CHECK_STAT_FATAL((TD(q_ctx).src_info != NULL), -1, "td.src_info is null");
    if (g_switches_on(add_video_cdn_params_by_src) && 
            TD(q_ctx).src_info->enable_video_cdn_params() == 0) {
        CDEBUG_LOG("skip add_video_cdn_params");
        return 0;
    }
    if (json_dict["video_url"].is_null() || 0 == json_dict["video_url"].c_str_len()) {
        CDEBUG_LOG("idea_id[%lu] has no video-url ", adv_data.idea_id);
        return 0;
    }
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    
    std::string video_url = std::string(json_dict["video_url"].c_str());
    std::string video_url_new = video_url;
    
    int net_type = 4;//unknown
    if (aspreq_data.nettype == MOB_NET_TYPE_WIFI) {
        net_type = 0;
    } else if (aspreq_data.nettype == MOB_NET_TYPE_2G) {
        net_type = 3;
    } else if (aspreq_data.nettype == MOB_NET_TYPE_3G) {
        net_type = 2;
    } else if (aspreq_data.nettype == MOB_NET_TYPE_4G) {
        net_type = 1;
    }

    int os = 4;//unknown
    if (aspreq_data.os_id == MOB_OS_ID_ANDROID) {
        os = 0;
    } else if (aspreq_data.os_id == MOB_OS_ID_IPHONE) {
        os = 1;
    } else if (aspreq_data.os_id == MOB_OS_ID_WINDOWS) {
        os = 2;
    } else if (aspreq_data.os_id == MOB_OS_ID_PC) {
        os = 3;
    }

    bsl::string video_cdn_params = "";
    video_cdn_params.appendf("pd=%d&pt=%d&nt=%d&cm=%u", 
            aspreq_data.video_cdn_product_type, os, net_type, adv_data.cmatch);
    if (params->has_replace_video_url_eid()) {
        std::string replace_video_url_eid =  params->replace_video_url_eid();
        if (replace_video_url_eid.length() > 0) {
            video_cdn_params.appendf("&abtest=%s", replace_video_url_eid.c_str());
        }
    }

    if (g_switches_on(video_support_xcdn)) {
        if (TD(q_ctx).src_info->cdn_video_type() != 0) {
            video_cdn_params.appendf("&vt=%d", TD(q_ctx).src_info->cdn_video_type());
        }
        if (TD(q_ctx).src_info->enable_video_xcdn() == 1) {
            video_cdn_params.appendf("&is_xcdn=1");
        }
    }

    if (g_switches_on(enable_sdk_xcdn)) {
        if (TD(q_ctx).src_info->enable_sdk_xcdn() == 1) {
            video_cdn_params.appendf("&sdk_xcdn=1");
        }
    }
        
    add_params_to_url(video_url_new, std::string(video_cdn_params.c_str()));
    json_dict["video_url"] = p_resource_pool->create<bsl::var::String>(video_url_new.c_str());
    CDEBUG_LOG("add_video_cdn_params finish, origin[%s] to [%s]",
                video_url.c_str(), video_url_new.c_str());
    return 0;
}

int duxiaodian_order_optimize_process(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {

    if (q_ctx == NULL || p_resource_pool == NULL) {
        return 0;
    }

    // 未命中度小店的策略
    if (!(adv_data.is_hit_dxd_order_opt)) {
        return 0;
    }

    // 对于双URL不为空的广告，设置is_dxd_order_opt_whitelist为true
    if (!g_switches_on(duxiaodian_url_upgrade)
            && !adv_data.dxd_floating_button_url.empty()
            && !adv_data.dxd_floating_detail_url.empty()) {
        adv_data.is_dxd_order_opt_whitelist = true;
        CDEBUG_LOG("adv[%lu] skip duxiaodian_whitelist_judge because two urls are not empty", 
                adv_data.idea_id);
    }

    uint32_t src_id = TD(q_ctx).aspreq_data.src_id[0];
    if (g_switches_on(enable_duxiaodian_src_mtid_limit) || g_switches_on(enable_duxiaodian_placeid_limit)) {
        for (int i = 0; i < params->dxd_src_info_size(); ++i) {
            if (is_src_in_config(params->dxd_src_info(i).src_id(), src_id)) {
                if (g_switches_on(enable_duxiaodian_src_mtid_limit) 
                        && !is_mt_in_config(params->dxd_src_info(i).mt_ids(), adv_data.mt_id)) {
                    CDEBUG_LOG("adv[%lu] src_id[%u] mt_id[%u] not in duxiaodian config[%s]",
                            adv_data.idea_id,
                            src_id,
                            adv_data.mt_id,
                            params->dxd_src_info(i).mt_ids().c_str());
                    return 0;
                }
                if (g_switches_on(enable_duxiaodian_placeid_limit) && params->dxd_src_info(i).has_place_ids()) {
                    if (!is_string_in_config(params->dxd_src_info(i).place_ids(), TD(q_ctx).aspreq_data.place_id)) {
                        CDEBUG_LOG("place_id[%s] not hit duxiaodian place_id whitelist!",
                                TD(q_ctx).aspreq_data.place_id);
                        return 0;
                    }
                }
                break;
            }
        }
    }
    

    // 对于检索成功的度小店视频广告，删除16533叠加样式
    if (is_video_mtid(adv_data.mt_id)
            && adv_data.is_dxd_order_opt_whitelist) {
        std::vector<adrest_newstyle_info_t>& adrest_newstyle_list = adv_data.adrest_newstyle_list;
        for (auto iter = adrest_newstyle_list.begin(); iter != adrest_newstyle_list.end();) {
            if (iter->newstyle_id == MINI_PROGRAM_MT_ID) {
                CDEBUG_LOG("idea[%lu] newstyle_id[%u] hit dxd_order_opt, filtered", 
                        adv_data.idea_id,
                        iter->newstyle_id);
                iter = adrest_newstyle_list.erase(iter);
                continue;
            }
            ++iter;
        }
        for (auto iter = adv_data.comp_info.begin(); iter != adv_data.comp_info.end();) {
            if (iter->comp_mt_id == MINI_PROGRAM_MT_ID) {
                iter = adv_data.comp_info.erase(iter);
                CDEBUG_LOG("idea[%lu] comp_mt_id[%u] hit dxd_order_opt, filtered", 
                        adv_data.idea_id,
                        iter->comp_mt_id);
                continue;
            }
            ++iter;
        }
    }
    
    // 二电广告走半屏逻辑，替换target_url
    bool is_erdian_replace_url = false;
    if (g_switches_on(enable_duxiaodian_order_optimize_erdian_url)
                && is_src_in_config(params->erdian_url_replace_srcids(), src_id)
                && (g_switches_on(enable_duxiaodian_nocheck_url)
                || !adv_data.is_dxd_order_opt_whitelist)) {
        std::string target_url = get_noblank_target_url(&adv_data);
        if (!target_url.empty()) {
            is_erdian_replace_url = true;
            adv_data.dxd_floating_button_url = target_url;
            adv_data.dxd_floating_detail_url = target_url;
        }
    }

    std::string fid_params = generate_fid(q_ctx, adv_data);
    if (!g_switches_on(duxiaodian_url_upgrade)) {
        // duxiaodian_url_upgrade 推全后，这段代码要废弃
        // url必选字段拼接fid
        std::string feedad_param = "feedAd=1";
        if (!adv_data.dxd_floating_detail_url.empty()) {
            add_params_to_url(adv_data.dxd_floating_detail_url, fid_params);
            add_params_to_url(adv_data.dxd_floating_detail_url, feedad_param);
            if (g_switches_on(enable_bd_vid_v2_update)) {
                add_bd_vid_v2(TD(q_ctx), adv_data, adv_data.dxd_floating_detail_url);
                CDEBUG_LOG("duxiaodian_order_optimize_process generate bd_vid_v2 for dxd_floating_detail_url");
            }
            json_dict["url"] = p_resource_pool->create<bsl::var::String>(adv_data.dxd_floating_detail_url.c_str());
        }
        if (!adv_data.dxd_floating_button_url.empty()) {
            add_params_to_url(adv_data.dxd_floating_button_url, fid_params);
            add_params_to_url(adv_data.dxd_floating_button_url, feedad_param);
            if (g_switches_on(enable_bd_vid_v2_update)) {
                add_bd_vid_v2(TD(q_ctx), adv_data, adv_data.dxd_floating_button_url);
                CDEBUG_LOG("duxiaodian_order_optimize_process generate bd_vid_v2 for dxd_floating_button_url");
            }
            if (g_switches_on(enable_duxiaodian_using_detail_url)
                    && !adv_data.dxd_floating_detail_url.empty()) {
                json_dict["floating_button_url"] = 
                    p_resource_pool->create<bsl::var::String>(adv_data.dxd_floating_detail_url.c_str());
                CDEBUG_LOG("floating_button_url using detail url[%s]", adv_data.dxd_floating_detail_url.c_str());
            } else {
                json_dict["floating_button_url"] = 
                    p_resource_pool->create<bsl::var::String>(adv_data.dxd_floating_button_url.c_str());
            }
        }
    } else if (adv_data.is_dxd_order_opt_whitelist
            || (g_switches_on(erdian_url_upgrade)
            && is_erdian_replace_url)) {
        if (is_erdian_replace_url) {
            CDEBUG_LOG("erdian_url upgrades too");
        }
        try {
            CDEBUG_LOG("duxiaodian_url start upgrade");
            add_params_to_url(adv_data.dxd_floating_detail_url, fid_params);
            add_params_to_url(adv_data.dxd_floating_button_url, fid_params);
            if (g_switches_on(enable_bd_vid_v2_update)) {
                add_bd_vid_v2(TD(q_ctx), adv_data, adv_data.dxd_floating_detail_url);
                add_bd_vid_v2(TD(q_ctx), adv_data, adv_data.dxd_floating_button_url);
                CDEBUG_LOG("duxiaodian_order_optimize_process generate bd_vid_v2 for "\
                        "dxd_floating_detail_url and dxd_floating_button_url");
            }
            // 将dxd_floating_button_url、dxd_floating_detail_url拆成4个url
            // 置于duxiaodian_url结构下，透传给render端
            std::string fullScreen_param = "isFullScreen=false";
            std::string half_screen_url = ""; // 半屏url
            std::string full_screen_url = ""; // 全屏url
            // 先拆分dxd_floating_detail_url            
            full_screen_url = adv_data.dxd_floating_detail_url;
            half_screen_url = adv_data.dxd_floating_detail_url;
            add_params_to_url(half_screen_url, fullScreen_param); // 半屏url需要拼接屏幕参数
            
            if (json_dict["duxiaodian_url"].is_null()) {
                bsl::var::Dict& url_dict = p_resource_pool->create<bsl::var::Dict>();
                url_dict.clear();
                url_dict["duxiaodian_half_detail"] = 
                    p_resource_pool->create<bsl::var::String>(half_screen_url.c_str());
                url_dict["duxiaodian_full_detail"] = 
                    p_resource_pool->create<bsl::var::String>(full_screen_url.c_str());
                json_dict["duxiaodian_url"] = p_resource_pool->create<bsl::var::Dict>(url_dict);
            } else {        
                json_dict["duxiaodian_url"]["duxiaodian_half_detail"] = 
                    p_resource_pool->create<bsl::var::String>(half_screen_url.c_str());
                json_dict["duxiaodian_url"]["duxiaodian_full_detail"] = 
                    p_resource_pool->create<bsl::var::String>(full_screen_url.c_str());
            }
            CDEBUG_LOG("dxd_floating_detail_url[%s] convert to half_detail[%s] and full_detail[%s] success",
                    adv_data.dxd_floating_detail_url.c_str(),
                    json_dict["duxiaodian_url"]["duxiaodian_half_detail"].c_str(), 
                    json_dict["duxiaodian_url"]["duxiaodian_full_detail"].c_str());

            // 再拆分dxd_floating_button_url
            full_screen_url = adv_data.dxd_floating_button_url;
            half_screen_url = adv_data.dxd_floating_button_url;

            if (g_switches_on(enable_duxiaodian_using_detail_url)
                    && !adv_data.dxd_floating_detail_url.empty()) {
                full_screen_url = adv_data.dxd_floating_detail_url;
                half_screen_url = adv_data.dxd_floating_detail_url;
                CDEBUG_LOG("floating_button_url using detail url[%s]", adv_data.dxd_floating_detail_url.c_str());
            }
            add_params_to_url(half_screen_url, fullScreen_param);
            json_dict["duxiaodian_url"]["duxiaodian_half_sku"] = 
                    p_resource_pool->create<bsl::var::String>(half_screen_url.c_str());
            json_dict["duxiaodian_url"]["duxiaodian_full_sku"] = 
                    p_resource_pool->create<bsl::var::String>(full_screen_url.c_str());
            CDEBUG_LOG("dxd_floating_button_url[%s] convert to half_sku[%s] and full_sku[%s] success",
                    adv_data.dxd_floating_button_url.c_str(),
                    json_dict["duxiaodian_url"]["duxiaodian_half_sku"].c_str(), 
                    json_dict["duxiaodian_url"]["duxiaodian_full_sku"].c_str());
        } catch (...) {
            CFATAL_LOG("duxiaodian_url split failed");
            return 0;
        }
    }
    
    // 可选字段
    if (!adv_data.dxd_floating_icon.empty()) {
        json_dict["floating_icon"] = 
            p_resource_pool->create<bsl::var::String>(adv_data.dxd_floating_icon.c_str());
    }
    if (!adv_data.dxd_floating_title.empty()) {
        json_dict["floating_title"] = 
            p_resource_pool->create<bsl::var::String>(adv_data.dxd_floating_title.c_str());
    }
    if (!adv_data.dxd_floating_subtitle.empty()) {
        json_dict["floating_subtitle"] = 
            p_resource_pool->create<bsl::var::String>(adv_data.dxd_floating_subtitle.c_str());
    }
    // 价格字段，price必选，origin_price可选
    if (!(adv_data.dxd_floating_price < EPS)) {
        json_dict["floating_price"] = 
            p_resource_pool->create<bsl::var::Double>(adv_data.dxd_floating_price);
    }
    if (!(adv_data.dxd_floating_origin_price < EPS)) {
        json_dict["floating_origin_price"] = 
            p_resource_pool->create<bsl::var::Double>(adv_data.dxd_floating_origin_price);
    }

    // 营销标签（卖点），按数组处理
    if (!adv_data.dxd_floating_taglist.empty()) {
        bsl::var::Array& taglist_array =  p_resource_pool->create<bsl::var::Array>();
        const char* str_to_split = adv_data.dxd_floating_taglist.c_str();
        base::StringSplitter sp(str_to_split, ';');
        uint32_t index = 0;
        while(sp) {
            std::string tag_name(sp.field(), sp.length());
            bsl::var::Dict& taglist_dict =  p_resource_pool->create<bsl::var::Dict>();
            taglist_dict["name"] =  p_resource_pool->create<bsl::var::String>(tag_name.c_str());
            taglist_array[index] =  p_resource_pool->create<bsl::var::Dict>(taglist_dict);
            ++index;
            ++sp;
        }
        json_dict["floating_taglist"] =  p_resource_pool->create<bsl::var::Array>(taglist_array);
    }
    
    // floating_type
    // 二店广告在打开开关的情况下，请求xbox时相应字段已填充target_url，floating_type赋值为6
    int floating_type = 0;
    if (adv_data.is_dxd_order_opt_whitelist || is_erdian_replace_url) {
        json_dict["floating_type"] = p_resource_pool->create<bsl::var::Int32>(DUXIAODIAN_ORDER_OPTIMIZE);
        floating_type = DUXIAODIAN_ORDER_OPTIMIZE;
    } else {
        json_dict["floating_type"] = p_resource_pool->create<bsl::var::Int32>(RETAILERS_TEMPLATE);
        floating_type = RETAILERS_TEMPLATE;
    }
    CDEBUG_LOG("duxiaodian_order_optimize_process[%lu] add floating_type[%d]",
            adv_data.idea_id, floating_type);

    // 下发浮层展现时机，不同src_id & floating_type，对应不同的时机
    int32_t popover_show_time = -1;
    bool is_find = false;
    for (int i = 0; i < params->dxd_src_info_size() && !is_find; ++i) {
        if (is_src_in_config(params->dxd_src_info(i).src_id(), src_id)) {
            for (int j = 0; j < params->dxd_src_info(i).floating_type_size(); j++) {
                if (floating_type == params->dxd_src_info(i).floating_type(j)) {
                    popover_show_time = params->dxd_src_info(i).popover_show();
                    is_find = true;
                    break;
                }
            }
        }
    }
    CDEBUG_LOG("duxiaodian_order_optimize_process[%lu] set popover_show_time[%u]",
            adv_data.idea_id, popover_show_time);

    // 横版max标记，始终标记为2 && 填充 popover_show字段
    try {
        std::string max_list_type = "2";
        if (json_dict["policy"].is_null()) {
            bsl::var::Dict& item_dict = p_resource_pool->create<bsl::var::Dict>();
            item_dict.clear();
            item_dict["max_entry_type"] = p_resource_pool->create<bsl::var::String>(max_list_type.c_str());
            item_dict["popover_show"] = p_resource_pool->create<bsl::var::Int32>(popover_show_time);
            json_dict["policy"] = p_resource_pool->create<bsl::var::Dict>(item_dict);
        } else {        
            json_dict["policy"]["max_entry_type"] = p_resource_pool->create<bsl::var::String>(max_list_type.c_str());
            json_dict["policy"]["popover_show"] = p_resource_pool->create<bsl::var::Int32>(popover_show_time);
        }
    } catch (...) {
        CDEBUG_LOG("change json dict max_list_type failed in duxiaodian_order_optimize_process");
    }

    return 0;
}

//stage_name : adv_mt_json_process
//strategy_name : url_process
int add_bdvid_process(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    if (q_ctx == NULL || p_resource_pool == NULL) {
        return 0;
    }
    try {
        // add bdvid to target_url,ori_landing_url,url
        if (!adv_data.is_bdvid_replaced && (adv_data.trans_form == OCPC_XS_API || BcpAuthUserid::seek(adv_data.user_id) 
                    != NULL)) {
            std::string bdvid_str;
            if (g_switches_on(enable_bd_vid_v2_update)) {
                bdvid_str = "bd_vid=";
                generate_bdvid_v2(TD(q_ctx), adv_data, bdvid_str);
                CDEBUG_LOG("add_bdvid_process generate bd_vid_v2[%s]", bdvid_str.c_str());
            } else {
                bdvid_str = "bd_vid=" + generate_bdvid_for_clue(q_ctx, adv_data);
            }

            std::string target_url = std::string(adv_data.target_url);
            add_params_to_url(target_url, bdvid_str);
            snprintf(adv_data.target_url, MAX_ADV_URL_LEN, "%s", target_url.c_str());
            CDEBUG_LOG("add bdvid to target_url success!!!");

            if (!json_dict.get("ori_landing_url").is_null() && strlen(json_dict["ori_landing_url"].c_str())) {
                std::string ori_landing_url = std::string(json_dict["ori_landing_url"].c_str());
                add_params_to_url(ori_landing_url, bdvid_str);
                json_dict["ori_landing_url"] = p_resource_pool->create<bsl::var::String>(ori_landing_url.c_str());
                CDEBUG_LOG("add bdvid to ori_landing_url success!!!");
            }

            if (!json_dict.get("url").is_null() && strlen(json_dict["url"].c_str())) {
                std::string url = std::string(json_dict["url"].c_str());
                add_params_to_url(url, bdvid_str);
                json_dict["url"] = p_resource_pool->create<bsl::var::String>(url.c_str());
                CDEBUG_LOG("add bdvid to url success!!!");
            }

            if (!json_dict.get("video_target_rcv_url").is_null() && strlen(
                    json_dict["video_target_rcv_url"].c_str())) {
                std::string video_target_rcv_url = std::string(json_dict["video_target_rcv_url"].c_str());
                add_params_to_url(video_target_rcv_url, bdvid_str);
                json_dict["video_target_rcv_url"] = p_resource_pool->create<bsl::var::String>(
                        video_target_rcv_url.c_str());
                CDEBUG_LOG("add bdvid to video_target_rcv_url success!!!");
            }
            adv_data.is_bdvid_replaced = true;
        }
    } catch (...) {
        CWARNING_LOG("add bdvid to url exception");
        return -1;
    }

    return 0;
}

//stage_name : adv_mt_json_process
//strategy_name : url_process
int get_form_anchor_process( 
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    if (q_ctx == NULL || p_resource_pool == NULL) {
        return 0;
    }
    try {
        if (json_dict.get("url").is_null() || !strlen(json_dict["url"].c_str())) {
            CDEBUG_LOG("json_dict url is NULL");
            return 0;
        }
        // 域名校验
        const std::string& anchor_url_hosts = params->anchor_url_hosts();
        if (!is_contain_config_strings(json_dict["url"].c_str(), anchor_url_hosts, ',')) { // 移动营销页设置跳转
            CDEBUG_LOG("adv[%lu] fail to set form anchor url", adv_data.idea_id);
            return 0;
        }
        std::string url_json = json_dict["url"].c_str();
        add_params_to_url(url_json, "yxtScrollTo=Form"); // 设置锚点url
        json_dict["url"] = p_resource_pool->create<bsl::var::String>(url_json.c_str());
        CDEBUG_LOG("after add form anchor params, mt_json url is [%s]", json_dict["url"].c_str());
    }catch (...) {
        CWARNING_LOG("get form anchor process exception");
        return -1;
    }
    return 0;
}

//stage_name : adv_mt_json_process
//strategy_name : url_process
//修改度小店na_url, 只对userid白名单中广告处理
char BES_DUXIAODIAN_DP_REPLACE_USER_DICT[] = "bes_duxiaodian_dp_replace_user_dict";
int change_bes_duxiaodian_naurl( 
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    if (q_ctx == NULL || p_resource_pool == NULL) {
        return 0;
    }
    CDEBUG_LOG("do change_bes_duxiaodian_naurl in style process");
    if (!g_switches_on(bes_duxiaodian_dp_change)) {
        return 0;
    }

    if (g_switches_on(bes_duxiaodian_dp_use_eshoptype)) {
        if (adv_data.eshop_type.length() < 1) {
            return 0;
        }
        std::string adv_eshop_type = adv_data.eshop_type;
        if (adv_data.eshop_type.find('-') != std::string::npos) {
            adv_eshop_type = adv_data.eshop_type.substr(0, adv_data.eshop_type.find('-'));
        }
        // 当前广告eshoptype不在eshoptypelist中则不替换调起链接
        const char* eshoptype = adv_eshop_type.c_str();
        if (!is_string_in_config(PD()->global_params_conf->bes_duxiaodian_eshoptype(), eshoptype)) {
            CDEBUG_LOG("adv eshop_type[%s] is not in eshoptype list", adv_data.eshop_type.c_str());
            return 0;
        }
    }

    //度小店规格页链接存在时，配置规格页
    if (g_switches_on(bes_duxiaodian_dp_change_sku) && !adv_data.dxd_floating_button_url.empty()) { 
        CDEBUG_LOG("duxiaodian sku url is [%s]", adv_data.dxd_floating_button_url.c_str());
        std::string fullScreen_param = "isFullScreen=false";
        std::string half_screen_url = ""; // 半屏url
        std::string full_screen_url = ""; // 全屏url
        try {
            std::string fid_params = generate_fid(q_ctx, adv_data);
            add_params_to_url(adv_data.dxd_floating_button_url, fid_params);
            add_bd_vid_v2(TD(q_ctx), adv_data, adv_data.dxd_floating_button_url);
            CDEBUG_LOG("duxiaodian sku url add fid and bdvid");

            full_screen_url = adv_data.dxd_floating_button_url;
            half_screen_url = adv_data.dxd_floating_button_url;
            add_params_to_url(half_screen_url, fullScreen_param); // 半屏url在全屏基础上加参数
            if (json_dict["duxiaodian_url"].is_null()) {
                bsl::var::Dict& sku_url_dict = p_resource_pool->create<bsl::var::Dict>();
                sku_url_dict.clear();
                sku_url_dict["duxiaodian_full_sku"] = 
                    p_resource_pool->create<bsl::var::String>(full_screen_url.c_str());
                sku_url_dict["duxiaodian_half_sku"] = 
                    p_resource_pool->create<bsl::var::String>(half_screen_url.c_str());
                json_dict["duxiaodian_url"] = p_resource_pool->create<bsl::var::Dict>(sku_url_dict);
            } else {
                json_dict["duxiaodian_url"]["duxiaodian_full_sku"] = 
                    p_resource_pool->create<bsl::var::String>(full_screen_url.c_str());
                json_dict["duxiaodian_url"]["duxiaodian_half_sku"] = 
                    p_resource_pool->create<bsl::var::String>(half_screen_url.c_str());
            }
            CDEBUG_LOG("duxiaodian get full_sku[%s] and half_sku[%s] success", 
                        json_dict["duxiaodian_url"]["duxiaodian_full_sku"].c_str(),
                        json_dict["duxiaodian_url"]["duxiaodian_half_sku"].c_str());

        } catch (...) {
            CFATAL_LOG("duxiaodian_sku_url get failed");
            return 0;
        }

        if (g_switches_on(enable_dxd_style_info_conv) && !adv_data.dxd_spuid.empty()) {  // NA化度小店调起链接,替换通配
            // dxd_page_type
            std::string sku_page_type = "chooseSku";
            // dxd_spuid
            json_dict["spuid"] = p_resource_pool->create<bsl::var::String>(adv_data.dxd_spuid.c_str());
            CDEBUG_LOG("set [%s] dxd_spuid to json", adv_data.dxd_spuid.c_str());
            std::string bes_duxiaodian_diaoqi_url_na = PD()->global_params_conf->bes_duxiaodian_diaoqi_url_na();
            const std::string& bes_duxaiodian_page_type_sign = 
                                PD()->global_params_conf->bes_duxaiodian_page_type_sign();
            const std::string& bes_duxiaodian_spuid_sign = 
                                PD()->global_params_conf->bes_duxiaodian_spuid_sign();
            const std::string& bes_duxiaodian_page_url_sign = 
                                PD()->global_params_conf->bes_duxiaodian_page_url_sign();
            // dxd_page_type替换标志位
            std::size_t page_type_pos = bes_duxiaodian_diaoqi_url_na.find(bes_duxaiodian_page_type_sign);
            if (page_type_pos == std::string::npos) {
                CWARNING_LOG("bes_duxiaodian_diaoqi_url_na not found bes_duxaiodian_page_type_sign, skip");
                return 0;
            }
            bes_duxiaodian_diaoqi_url_na.replace(page_type_pos, bes_duxaiodian_page_type_sign.length(), sku_page_type);

            // dxd_spuid替换标志位
            std::size_t spuid_pos = bes_duxiaodian_diaoqi_url_na.find(bes_duxiaodian_spuid_sign);
            if (spuid_pos == std::string::npos) {
                CWARNING_LOG("bes_duxiaodian_diaoqi_url_na not found bes_duxiaodian_spuid_sign, skip");
                return 0;
            }
            bes_duxiaodian_diaoqi_url_na.replace(spuid_pos, bes_duxiaodian_spuid_sign.length(), adv_data.dxd_spuid.c_str());

            // page_url替换标志位并编码
            std::size_t page_url_pos = bes_duxiaodian_diaoqi_url_na.find(bes_duxiaodian_page_url_sign);
            if (page_url_pos == std::string::npos) {
                CWARNING_LOG("bes_duxiaodian_diaoqi_url_na not found bes_duxiaodian_page_url_sign, skip");
                return 0;
            }
            char page_url_encode[FEED_MAX_TARGET_URL_LEN] = {0};
            if (!im_url_encode(page_url_encode, sizeof(page_url_encode), full_screen_url.c_str())) {
                CWARNING_LOG("page_url_encode[%s] im_url_encode fail", full_screen_url.c_str());
                return 0;
            } 
            bes_duxiaodian_diaoqi_url_na.replace(page_url_pos, bes_duxiaodian_page_url_sign.length(), page_url_encode);
            json_dict["na_url"] = p_resource_pool->create<bsl::var::String>(bes_duxiaodian_diaoqi_url_na.c_str());
            CDEBUG_LOG("json_dict na_url use sku is [%s] in enable_dxd_style_info_conv", json_dict["na_url"].c_str());
        } else if (g_switches_on(bes_duxiaodian_dp_change_half_sku)) {   // 半屏规格页
            std::string bes_duxiaodian_half_diaoqi_url = PD()->global_params_conf->bes_duxiaodian_half_diaoqi_url();
            const std::string& bes_duxiaodian_half_url_sign = 
                                PD()->global_params_conf->bes_duxiaodian_half_url_sign();
            const std::string& bes_duxiaodian_half_height_ratio_sign = 
                                PD()->global_params_conf->bes_duxiaodian_half_height_ratio_sign();
            // height_ratio表示半屏占整个屏幕高度的占比，无此参数默认0.7
            float height_ratio = PD()->global_params_conf->bes_duxiaodian_half_height_ratio();

            // 查找通配符位置并替换
            std::size_t url_pos = bes_duxiaodian_half_diaoqi_url.find(bes_duxiaodian_half_url_sign);
            if (url_pos == std::string::npos) {
                CWARNING_LOG("bes_duxiaodian_half_diaoqi_url not found half_url_sign, skip");
                return 0;
            }
            // 对半屏规格页url编码并替换标记位
            char half_url_encode[FEED_MAX_TARGET_URL_LEN] = {0};
            if (!im_url_encode(half_url_encode, sizeof(half_url_encode), half_screen_url.c_str())) {
                CWARNING_LOG("half_screen_url[%s] im_url_encode fail", half_screen_url.c_str());
                return 0;
            } 
            CDEBUG_LOG("half_screen_url[%s] is encode to [%s]", half_screen_url.c_str(), half_url_encode);
            bes_duxiaodian_half_diaoqi_url.replace(url_pos, bes_duxiaodian_half_url_sign.length(), half_url_encode);

            // 半屏高度占比参数替换
            std::size_t ratio_pos = bes_duxiaodian_half_diaoqi_url.find(bes_duxiaodian_half_height_ratio_sign);
            if (ratio_pos == std::string::npos) {
                CWARNING_LOG("bes_duxiaodian_half_diaoqi_url not found height_ratio_sign, skip");
                return 0;
            }
            bes_duxiaodian_half_diaoqi_url.replace(ratio_pos, 
                            bes_duxiaodian_half_height_ratio_sign.length(), std::to_string(height_ratio).c_str());

            json_dict["na_url"] = p_resource_pool->create<bsl::var::String>(bes_duxiaodian_half_diaoqi_url.c_str());
            CDEBUG_LOG("json_dict na_url use half sku is [%s]", json_dict["na_url"].c_str());
        } else {    // 度小店调起链接，使用全屏规格页url替换通配符
            std::string bes_duxiaodian_diaoqi_url = PD()->global_params_conf->bes_duxiaodian_diaoqi_url();
            const std::string& bes_duxiaodian_wildcard_target_url = 
                                PD()->global_params_conf->bes_duxiaodian_wildcard_target_url();

            // 查找通配符位置
            std::size_t pos = bes_duxiaodian_diaoqi_url.find(bes_duxiaodian_wildcard_target_url);
            if (pos == std::string::npos) {
                CWARNING_LOG("bes_duxiaodian_diaoqi_url not found wildcard_target_url, skip");
                return 0;
            }

            // 取url, 并编码
            char json_url_encode[FEED_MAX_TARGET_URL_LEN] = {0};
            if (!im_url_encode(json_url_encode, sizeof(json_url_encode), full_screen_url.c_str())) {
                CWARNING_LOG("duxiaodian full sku[%s] im_url_encode fail", full_screen_url.c_str());
                return 0;
            } 
            CDEBUG_LOG("duxiaodian full sku[%s] is encode to [%s]", full_screen_url.c_str(), json_url_encode);

            bes_duxiaodian_diaoqi_url.replace(pos, bes_duxiaodian_wildcard_target_url.length(), json_url_encode);
            json_dict["na_url"] = p_resource_pool->create<bsl::var::String>(bes_duxiaodian_diaoqi_url.c_str());
            CDEBUG_LOG("json_dict na_url use full sku is [%s]", json_dict["na_url"].c_str());
        }
        return 0;
    }


    if (json_dict.get("url").is_null() || !strlen(json_dict["url"].c_str())) {
        CDEBUG_LOG("json_dict url is null");
        return 0;
    }

    // 不使用eshoptype判断时查词表，不在词表则不替换
    if ((!g_switches_on(bes_duxiaodian_dp_use_eshoptype)) 
            && BesDuxiaodianDpReplaceUserDict::seek(adv_data.user_id) == NULL) {
        CDEBUG_LOG("the user_id[%lu] is not int duxiaodian white Dict", adv_data.user_id);
        return 0;
    }

    if (g_switches_on(enable_dxd_style_info_conv) && !adv_data.dxd_spuid.empty()) { // NA化度小店调起链接
        // dxd_page_type
        std::string gd_page_type = "goodsDetail";
        // dxd_spuid
        json_dict["spuid"] = p_resource_pool->create<bsl::var::String>(adv_data.dxd_spuid.c_str());
        CDEBUG_LOG("set [%s] dxd_spuid to json in goodsDetail", adv_data.dxd_spuid.c_str());
        
        std::string bes_duxiaodian_diaoqi_url_na = PD()->global_params_conf->bes_duxiaodian_diaoqi_url_na();
        const std::string& bes_duxaiodian_page_type_sign = 
                            PD()->global_params_conf->bes_duxaiodian_page_type_sign();
        const std::string& bes_duxiaodian_spuid_sign = 
                            PD()->global_params_conf->bes_duxiaodian_spuid_sign();
        const std::string& bes_duxiaodian_page_url_sign = 
                            PD()->global_params_conf->bes_duxiaodian_page_url_sign();
        // dxd_page_type替换标志位
        std::size_t page_type_pos = bes_duxiaodian_diaoqi_url_na.find(bes_duxaiodian_page_type_sign);
        if (page_type_pos == std::string::npos) {
            CWARNING_LOG("bes_duxiaodian_diaoqi_url_na not found bes_duxaiodian_page_type_sign in goods detail, skip");
            return 0;
        }
        bes_duxiaodian_diaoqi_url_na.replace(page_type_pos, bes_duxaiodian_page_type_sign.length(), gd_page_type);

        // dxd_spuid替换标志位
        std::size_t spuid_pos = bes_duxiaodian_diaoqi_url_na.find(bes_duxiaodian_spuid_sign);
        if (spuid_pos == std::string::npos) {
            CWARNING_LOG("bes_duxiaodian_diaoqi_url_na not found bes_duxiaodian_spuid_sign in goods detail, skip");
            return 0;
        }
        bes_duxiaodian_diaoqi_url_na.replace(spuid_pos, bes_duxiaodian_spuid_sign.length(), adv_data.dxd_spuid.c_str());

        // page_url替换标志位并编码
        std::size_t page_url_pos = bes_duxiaodian_diaoqi_url_na.find(bes_duxiaodian_page_url_sign);
        if (page_url_pos == std::string::npos) {
            CWARNING_LOG("bes_duxiaodian_diaoqi_url_na not found bes_duxiaodian_page_url_sign in goods detail, skip");
            return 0;
        }
        char page_url_encode[FEED_MAX_TARGET_URL_LEN] = {0};
        if (!im_url_encode(page_url_encode, sizeof(page_url_encode), json_dict["url"].c_str())) {
            CWARNING_LOG("page_url_encode[%s] im_url_encode fail", json_dict["url"].c_str());
            return 0;
        } 
        bes_duxiaodian_diaoqi_url_na.replace(page_url_pos, bes_duxiaodian_page_url_sign.length(), page_url_encode);
        json_dict["na_url"] = p_resource_pool->create<bsl::var::String>(bes_duxiaodian_diaoqi_url_na.c_str());
        CDEBUG_LOG("json_dict na_url use goodsDetail is [%s] in enable_dxd_style_info_conv", json_dict["na_url"].c_str());
    } else {
        // 度小店调起链接，使用url替换通配符
        std::string bes_duxiaodian_diaoqi_url = PD()->global_params_conf->bes_duxiaodian_diaoqi_url();
        const std::string& bes_duxiaodian_wildcard_target_url = 
                            PD()->global_params_conf->bes_duxiaodian_wildcard_target_url();

        // 查找通配符位置
        std::size_t pos = bes_duxiaodian_diaoqi_url.find(bes_duxiaodian_wildcard_target_url);
        if (pos == std::string::npos) {
            CWARNING_LOG("bes_duxiaodian_diaoqi_url not found wildcard_target_url, skip");
            return 0;
        }

        // 取url, 并编码
        if (g_switches_on(url_len_change_for_duxiaodian)) { 
            char json_url_encode[NORMAL_BUFFER_LEN_DXD] = {0};
            if (!im_url_encode(json_url_encode, sizeof(json_url_encode), json_dict["url"].c_str())) {
                CWARNING_LOG("json_dict url[%s] im_url_encode fail", json_dict["url"].c_str());
                return 0;
            }
            CDEBUG_LOG("new: json_dict url [%s] is encode to [%s]", json_dict["url"].c_str(), json_url_encode);
            bes_duxiaodian_diaoqi_url.replace(pos, bes_duxiaodian_wildcard_target_url.length(), json_url_encode);
            json_dict["na_url"] = p_resource_pool->create<bsl::var::String>(bes_duxiaodian_diaoqi_url.c_str());
        } else {
            char json_url_encode[NORMAL_BUFFER_LEN] = {0};
            if (!im_url_encode(json_url_encode, sizeof(json_url_encode), json_dict["url"].c_str())) {
                CWARNING_LOG("json_dict url[%s] im_url_encode fail", json_dict["url"].c_str());
                return 0;
            }
            CDEBUG_LOG("json_dict url[%s] is encode to [%s]", json_dict["url"].c_str(), json_url_encode);
            bes_duxiaodian_diaoqi_url.replace(pos, bes_duxiaodian_wildcard_target_url.length(), json_url_encode);
            json_dict["na_url"] = p_resource_pool->create<bsl::var::String>(bes_duxiaodian_diaoqi_url.c_str());
        } 
    }

    

    CDEBUG_LOG("json_dict na_url is [%s]", json_dict["na_url"].c_str());

    return 0;
}


//stage_name : adv_mt_json_process
//strategy_name : url_process
int v2h_resolution_mt_after_predictor_process(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    if (q_ctx == NULL || p_resource_pool == NULL) {
        return 0;
    }
    
    if (g_switches_on(v2h_resolution_mt_after_predictor)) {
        if (!json_dict["trans_h2v_tag"].is_null()
            && json_dict["trans_h2v_tag"].to_int32() == VERTICAL_2_HORIZIONTAL_STATUS) {
            if (adv_data.mt_id == SB_WAP_BIG_PIC_VIDEO_STYLENO) {
                adv_data.mt_id = SB_ERECT_VIDEO_SYTLENO;
            }
            if (adv_data.mt_id == APP_DOWNLOAD_BIG_PIC_VIDEO_STYLENO) {
                adv_data.mt_id = SB_ERECT_VIDEO_DOWNLOAD_STYLENO;
            }
            CDEBUG_LOG("adv_data mt_id is [%u], ori_mt_id is [%u]", adv_data.mt_id, adv_data.ori_mt_id);
        }
    }

    return 0;
}

//stage_name : adv_mt_json_process
//strategy_name : general_mt_process
char BES_HUDONGYE_USER_URL_DICT [] = "bes_hudongye_user_url_dict";
int hudongye_url_process(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    CHECK_WARNING_RETURN(NULL != q_ctx && p_resource_pool != NULL);
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    CDEBUG_LOG("do hudongye_url_process style");

    if ((g_switches_on(bes_hudongye_v1)) && (aspreq_data.is_hudongye_req)) {
        // seek bes_hudongye_user_url_dict
        const feed::feedas::new_dict::z::BesHudongyeUserUrlDict::V* res_ptr = NULL;
        if ((res_ptr = BesHudongyeUserUrlDict::seek(adv_data.user_id, adv_data.mt_id)) != NULL) {
            // check mt_id
            CDEBUG_LOG("hudongye_url_process hit user_id and mt_id: userid[%lu], mt_id[%u]", 
                        adv_data.user_id, adv_data.mt_id);
            uint32_t mt_id = adv_data.mt_id;
            std::string replace_tag = "*";
            std::string hudongye_target_mts = PD()->global_params_conf->hudongye_target_mts();
            if (is_mt_in_config(hudongye_target_mts, mt_id)) {
                // check json_dict
                if (json_dict.get("url").is_null() || !strlen(json_dict["url"].c_str())) {
                    CDEBUG_LOG("json_dict url is null");
                    return 0;
                }
                
                if (json_dict.get("ori_landing_url").is_null() || !strlen(json_dict["ori_landing_url"].c_str())) {
                    CDEBUG_LOG("json_dict ori_landing_url is null");
                    return 0;
                }

                if (json_dict["title"].is_null()) {
                    CDEBUG_LOG("title is null");
                    return 0;
                }
                if (!json_dict["title"].is_string()) {
                    CDEBUG_LOG("title is not a string obj");
                    return 0;
                }

                if (json_dict["user_name"].is_null()) {
                    CDEBUG_LOG("user_name is null");
                    return 0;
                }

                if (json_dict["item"].is_null()) {
                    CDEBUG_LOG("json_dict item is null");
                    return 0;
                }
                if (json_dict["item"].size() == 0) {
                    CDEBUG_LOG("json_dict item size is zero");
                    return 0;
                }
                if (json_dict["item"][0]["url"].is_null()) {
                    CDEBUG_LOG("json_dict item url is null");
                    return 0;
                }

                // replace json_dict
                CDEBUG_LOG("ori json_dict_url [%s], ori json_title [%s], ori json_brand [%s], ori json_picture_url [%s]", 
                        json_dict["url"].c_str(), json_dict["title"].c_str(),
                        json_dict["user_name"].c_str(), json_dict["item"][0]["url"].c_str());
                
                std::string hudongye_url = res_ptr->hudongye_url().c_str();
                if (hudongye_url.empty()) {
                    CDEBUG_LOG("hudongye_url is empty: userid[%lu], mt_id[%u]", 
                        adv_data.user_id, adv_data.mt_id);
                    return 0;
                }
                std::string hudongye_picture_url = res_ptr->picture_url().c_str();
                if (hudongye_picture_url.empty()) {
                    CDEBUG_LOG("hudongye_picture_url is empty: userid[%lu], mt_id[%u]", 
                        adv_data.user_id, adv_data.mt_id);
                    return 0;
                }
                std::string hudongye_title = res_ptr->title().c_str();
                if (hudongye_title.empty()) {
                    CDEBUG_LOG("hudongye_title is empty: userid[%lu], mt_id[%u]", 
                        adv_data.user_id, adv_data.mt_id);
                    return 0;
                }
                std::string hudongye_brand = res_ptr->brand().c_str();
                if (hudongye_brand.empty()) {
                    CDEBUG_LOG("hudongye_brand is empty: userid[%lu], mt_id[%u]", 
                        adv_data.user_id, adv_data.mt_id);
                    return 0;
                }                
                
                std::string hudongye_trade = res_ptr->hudongye_trade().c_str();
                if (hudongye_trade.empty()) {
                    CDEBUG_LOG("hudongye_trade is empty: userid[%lu], mt_id[%u]", 
                        adv_data.user_id, adv_data.mt_id);
                    return 0;
                }

                // 1. taregt_url replace
                std::string target_url = adv_data.target_url;
                std::string key = "";
                bool question_mark = false;
                size_t position = target_url.find('?');
                if (position != std::string::npos) {
                    key = target_url.substr(0, position);
                    question_mark = true;
                } else {
                    question_mark = false;
                }
                if (!question_mark) {
                    CDEBUG_LOG("target_url has not question");
                    return 0;
                } else {
                    target_url.replace(0, key.length(), hudongye_url);
                }
                // add trade to target_url
                target_url.append("&trade=").append(hudongye_trade);
                // add url_head to target_url
                char ori_url_head_encode[NORMAL_BUFFER_LEN] = {0};
                std::string ori_url_head_encode_string = "";
                if (!im_url_encode(ori_url_head_encode, sizeof(ori_url_head_encode), key.c_str())) {
                    CWARNING_LOG("json_dict url head [%s] im_url_encode fail", key.c_str());
                    return 0;
                } else {
                    ori_url_head_encode_string = ori_url_head_encode;
                    CDEBUG_LOG("json_dict url head [%s] is encode to [%s]", key.c_str(), ori_url_head_encode_string.c_str());
                }
                target_url.append("&realOrigin=").append(ori_url_head_encode_string);
                CDEBUG_LOG("hudongye_url_process target_url[%s] to [%s]",
                        adv_data.target_url, target_url.c_str());
                replace_target_url(adv_data, target_url.c_str());

                // 2. json_dict url replace
                std::string json_dict_url = json_dict["url"].c_str();
                position = json_dict_url.find('?');
                if (position != std::string::npos) {
                    key = json_dict_url.substr(0, position);
                    question_mark = true;
                } else {
                    question_mark = false;
                }
                if (!question_mark) {
                    CDEBUG_LOG("json_dict_url has not question");
                    return 0;
                } else {
                    json_dict_url.replace(0, key.length(), hudongye_url);
                }
                // add trade to json_dict_url
                json_dict_url.append("&trade=").append(hudongye_trade);
                // add url_head to json_dict_url
                json_dict_url.append("&realOrigin=").append(ori_url_head_encode_string);
                json_dict["url"] = p_resource_pool->create<bsl::var::String>(json_dict_url.c_str());

                // 3. ori_landing_url replacce
                std::string ori_landing_url = std::string(json_dict["ori_landing_url"].c_str());
                CDEBUG_LOG("before replace ori_landing_url [%s]", ori_landing_url.c_str());
                position = ori_landing_url.find('?');
                if (position != std::string::npos) {
                    key = ori_landing_url.substr(0, position);
                    question_mark = true;
                } else {
                    question_mark = false;
                }
                if (!question_mark) {
                    CDEBUG_LOG("ori_landing_url has not question");
                    return 0;
                } else {
                    ori_landing_url.replace(0, key.length(), hudongye_url);
                }
                // add trade to ori_landing_url
                ori_landing_url.append("&trade=").append(hudongye_trade);
                // add url_head to ori_landing_url
                ori_landing_url.append("&realOrigin=").append(ori_url_head_encode_string);
                CDEBUG_LOG("after replace ori_landing_url [%s]", ori_landing_url.c_str());
                json_dict["ori_landing_url"] = p_resource_pool->create<bsl::var::String>(ori_landing_url.c_str());
                
                // 判断视频样式,替换video_target_rcv_url
                // 4. video_target_rcv_url replace
                std::string hudongye_target_video_mts = PD()->global_params_conf->hudongye_target_video_mts();
                if (g_switches_on(bes_hudongye_video_v2) && (is_mt_in_config(hudongye_target_video_mts, mt_id))) {
                    if (!json_dict.get("video_target_rcv_url").is_null() 
                        && (strlen(json_dict["video_target_rcv_url"].c_str()) != 0)) {
                        std::string ori_video_target_rcv_url = std::string(json_dict["video_target_rcv_url"].c_str());
                        CDEBUG_LOG("userid[%lu], mt_id[%u], before replace video_target_rcv_url [%s]", adv_data.user_id, adv_data.mt_id, ori_video_target_rcv_url.c_str());
                        position = ori_video_target_rcv_url.find('?');
                        if (position != std::string::npos) {
                            key = ori_video_target_rcv_url.substr(0, position);
                            question_mark = true;
                        } else {
                            question_mark = false;
                        }
                        if (!question_mark) {
                            CDEBUG_LOG("ori_video_target_rcv_url has not question");
                            return 0;
                        } else {
                            ori_video_target_rcv_url.replace(0, key.length(), hudongye_url);
                        }
                        // add trade to ori_video_target_rcv_url
                        ori_video_target_rcv_url.append("&trade=").append(hudongye_trade);
                        // add url_head to ori_video_target_rcv_url
                        ori_video_target_rcv_url.append("&realOrigin=").append(ori_url_head_encode_string);
                        CDEBUG_LOG("userid[%lu], mt_id[%u], after replace ori_video_target_rcv_url [%s]", adv_data.user_id, adv_data.mt_id, ori_video_target_rcv_url.c_str());
                        json_dict["video_target_rcv_url"] = p_resource_pool->create<bsl::var::String>(ori_video_target_rcv_url.c_str());
                    }
                }
                
                if (hudongye_title == replace_tag) {
                    CDEBUG_LOG("replace_tag [%s], json_dict_title not replace", replace_tag.c_str());
                } else {
                    json_dict["title"] = p_resource_pool->create<bsl::var::String>(hudongye_title.c_str());
                }
                if (hudongye_picture_url == replace_tag) {
                    CDEBUG_LOG("replace_tag [%s], json_picture_url not replace", replace_tag.c_str());
                } else {
                    json_dict["item"][0]["url"] = p_resource_pool->create<bsl::var::String>(hudongye_picture_url.c_str());
                }
                if (hudongye_brand == replace_tag) {
                    CDEBUG_LOG("replace_tag [%s], json_brand not replace", replace_tag.c_str());
                } else {
                    json_dict["user_name"] = p_resource_pool->create<bsl::var::String>(hudongye_brand.c_str());
                }
                CDEBUG_LOG("after json_dict_url [%s], after json_title [%s], after json_brand [%s], after json_picture_url [%s]", 
                        json_dict["url"].c_str(), json_dict["title"].c_str(),
                        json_dict["user_name"].c_str(), json_dict["item"][0]["url"].c_str());
            }
        }
    }
    return 0;
}

//stage_name : adv_mt_json_process
//strategy_name : url_process
char MULTI_FORM_ANCHOR_WHITELIST [] = "multi_form_anchor_whitelist";
int multi_form_anchor_process(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    if (q_ctx == NULL || p_resource_pool == NULL) {
        return 0;
    }

    if (adv_data.trans_type != TRANS_TYPE_FORM) {
        CDEBUG_LOG("adv trans_type not TRANS_TYPE_FORM");
        return 0;
    }

    if (json_dict.get("url").is_null() || !strlen(json_dict["url"].c_str())) {
        CDEBUG_LOG("json_dict url is NULL");
        return 0;
    }

    bsl::string target_url = bsl::string(adv_data.target_url);
    if (target_url.empty()) {
        CDEBUG_LOG("target url is empty");
        return 0;
    }

    uint32_t src_id = TD(q_ctx).aspreq_data.src_id[0];
    bsl::string url_json = json_dict["url"].c_str();
    
    if (g_switches_on(multi_form_anchor_whitelist)) {
        //const feed::feedas::new_dict::z::MultiFormAnchorWhitelist::V* multi_form_anchor_whitelist_ptr = NULL;
        if (MultiFormAnchorWhitelist::seek(adv_data.user_id) != NULL) {
            CDEBUG_LOG("the user_id = [%lu] hit the multi form anchor whitelist", adv_data.user_id);
            return 0;
        }
    }

    for (size_t i = 0; i < params->form_src_info_size(); ++i) {
        if (is_src_in_config(params->form_src_info(i).src_id(), src_id)) {
            if (!is_mt_in_config(params->form_src_info(i).mt_ids(), adv_data.mt_id)) {
                CDEBUG_LOG("adv[%lu] src_id[%u] mt_id[%u] not in form config",
                            adv_data.idea_id,
                            src_id,
                            adv_data.mt_id);
                return 0;
            }
            if (!is_contain_config_strings(url_json, params->form_src_info(i).anchor_url_hosts(), ',')) {
                CDEBUG_LOG("adv[%lu] src_id[%u] url[%s] not in form config",
                           adv_data.idea_id,
                           src_id,
                           json_dict["url"].c_str());
                return 0;
            }
            if (!is_contain_config_strings(target_url, params->form_src_info(i).anchor_url_hosts(), ',')) {
                CDEBUG_LOG("adv[%lu] src_id[%u] target url[%s] not in form config",
                           adv_data.idea_id,
                           src_id,
                           adv_data.target_url);
                return 0;
            }

            break;
        }
    }

    add_params_to_url(url_json, "yxtScrollTo=Form");
    json_dict["url"] = p_resource_pool->create<bsl::var::String>(url_json.c_str());
    CDEBUG_LOG("after add multi form anchor params, mt_json url is [%s]", json_dict["url"].c_str());
    
    add_params_to_url(target_url, "yxtScrollTo=Form");
    snprintf(adv_data.target_url, MAX_ADV_URL_LEN, "%s", target_url.c_str());
    CDEBUG_LOG("after add multi form anchor params, target_url is [%s]", adv_data.target_url);

    if (!json_dict.get("video_target_rcv_url").is_null() &&
        (std::string(json_dict["video_target_rcv_url"].c_str()).length() != 0)) {
        bsl::string video_target_rcv_url_json = json_dict["video_target_rcv_url"].c_str();
        add_params_to_url(video_target_rcv_url_json, "yxtScrollTo=Form");
        json_dict["video_target_rcv_url"] = p_resource_pool->create<bsl::var::String>(video_target_rcv_url_json.c_str());
        CDEBUG_LOG("after add multi form anchor params, video_target_rcv_url_json is [%s]", json_dict["video_target_rcv_url"].c_str());
    }
    
    return 0;
}

//strategy_name : get_adv_status
char EPLAY_CHECK_TIME_DICT[] = "eplay_check_time_dict";
int general_status_get(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    CHECK_WARNING_RETURN(NULL != q_ctx && p_resource_pool != NULL);
    CDEBUG_LOG("do general_status_get in style process");

    // 确保一定是点击归因兜底，预防出现末尾是0的情况
    if (g_switches_on(enable_attribute_list)) {
        adv_data.attribute_list |= CLICK_ATTRIBUTION;
        CDEBUG_LOG("adv[%lu] guarantee attribute_list[%u]", adv_data.idea_id, adv_data.attribute_list);
    }

    // play conv white list
    int hit_bes_eplay_white_list_flag = 0;
    if (g_switches_on(enable_bes_eplay_white_list)) {
        std::tuple<uint32_t, uint64_t, uint32_t, uint32_t> bes_eplay_white_list_keys[] = 
            {
                {USERID_DIM_NEW, adv_data.user_id, adv_data.cmatch, adv_data.trans_type},
                {USERID_DIM_NEW, adv_data.user_id, 0, adv_data.trans_type},
                {UNITID_DIM_NEW, adv_data.unit_id, adv_data.cmatch, adv_data.trans_type},
                {UNITID_DIM_NEW, adv_data.unit_id, 0, adv_data.trans_type},
                {ENTITY_DIM_NEW, adv_data.entity_id_new, adv_data.cmatch, adv_data.trans_type},
                {ENTITY_DIM_NEW, adv_data.entity_id_new, 0, adv_data.trans_type},
                {CMATCH_DIM_NEW, 0, adv_data.cmatch, adv_data.trans_type},
            };

        if (BesEplayWhiteListDict::seek_any(bes_eplay_white_list_keys)) {
            hit_bes_eplay_white_list_flag = 1;
            CDEBUG_LOG("hit bes_eplay_white_list user_id[%u] unit_id[%lu] entity_id[%lu] "
                            "cmatch[%u] trans_type[%u]", adv_data.user_id, adv_data.unit_id, adv_data.entity_id_new,
                            adv_data.cmatch, adv_data.trans_type);
        }
    }

    if (g_switches_on(refactor_eplay_convq)) {
        if (adv_data.bid_type != OCPC_BID_TYPE || adv_data.ocpc_level != OCPC_SECOND_LEVEL) {
            CDEBUG_LOG("idea_id[%lu] is not ocpc_second_level", adv_data.idea_id);
            return 0;
        }

       
        if (g_switches_on(enable_bes_eplay_white_list) && hit_bes_eplay_white_list_flag == 1) {
            CDEBUG_LOG("hit bes_eplay_white_list, skip black_list part");
        } else {
            const std::string& use_eplay_gain_srcids = PD()->global_params_conf->use_eplay_gain_srcids();
            const std::string& use_eplay_gain_transforms = PD()->global_params_conf->use_eplay_gain_transforms();
            const std::string& play_conv_transtype_blacklist = PD()->global_params_conf->play_conv_transtype_blacklist();
            if (!is_src_in_config(use_eplay_gain_srcids, adv_data.src_id) 
                    || !is_src_in_config(use_eplay_gain_transforms, adv_data.trans_form)
                    || is_intvalue_in_config(play_conv_transtype_blacklist, adv_data.trans_type)) {
                CDEBUG_LOG("src_id[%u] not in use_eplay_gain_srcids[%s] or trans_form[%u] not in use_eplay_gain_transforms[%s]"
                    " or trans_type[%u] in play_conv_transtype_blacklist[%s]",
                    adv_data.src_id, use_eplay_gain_srcids.c_str(), adv_data.trans_form, use_eplay_gain_transforms.c_str(),
                    adv_data.trans_type, play_conv_transtype_blacklist.c_str());
                return 0;
            }

            if (EplayBlacklistDict::seek(USER_DIM, adv_data.user_id) != NULL 
                    || EplayBlacklistDict::seek(UNIT_DIM, adv_data.unit_id) != NULL) {
                CDEBUG_LOG("userid[%u] unit_id[%lu] hit eplay blacklist", adv_data.user_id, adv_data.unit_id);
                return 0;
            }

            const std::string& eplay_blacklist_cmatchs = PD()->global_params_conf->eplay_blacklist_cmatchs();
            bool is_flow_hit_flag = false;
            if (is_src_in_config(eplay_blacklist_cmatchs, adv_data.cmatch)) {
                std::tuple<uint32_t, uint64_t, uint32_t, uint32_t> keys[] = 
                    {
                        {USERID_DIM_NEW, adv_data.user_id, adv_data.cmatch, adv_data.trans_type},
                        {USERID_DIM_NEW, adv_data.user_id, 0, adv_data.trans_type},
                        {UNITID_DIM_NEW, adv_data.unit_id, adv_data.cmatch, adv_data.trans_type},
                        {UNITID_DIM_NEW, adv_data.unit_id, 0, adv_data.trans_type},
                        {ENTITY_DIM_NEW, adv_data.entity_id_new, adv_data.cmatch, adv_data.trans_type},
                        {ENTITY_DIM_NEW, adv_data.entity_id_new, 0, adv_data.trans_type},
                        {CMATCH_DIM_NEW, 0, adv_data.cmatch, adv_data.trans_type},
                    };
                if (BesEplayBlackListDict::seek_any(keys, 
                        [&](const auto* item) { 
                            return true; 
                        }) 
                    ) {
                    CDEBUG_LOG("hit bes_eplay_blacklist user_id[%u] unit_id[%lu] entity_id[%lu] "
                            "cmatch[%u] trans_type[%u]", adv_data.user_id, adv_data.unit_id, adv_data.entity_id_new,
                            adv_data.cmatch, adv_data.trans_type);
                    return 0;
                }
            }
        }

        adv_data.need_decode_duration = true;
    }

    // 1.get duration
    if (adv_data.need_decode_duration
            && !json_dict["duration"].is_null()) {
        float max_eplay_duration_threshold = PD()->global_params_conf->max_eplay_duration_threshold();
        float min_eplay_duration_threshold = PD()->global_params_conf->min_eplay_duration_threshold();
        if (g_switches_on(modify_eplay_threshold_conf)) {
           if (adv_data.max_eplay_duration_threshold > EPS) {
               max_eplay_duration_threshold = adv_data.max_eplay_duration_threshold;
           }
           if (adv_data.min_eplay_duration_threshold > EPS) {
               min_eplay_duration_threshold = adv_data.min_eplay_duration_threshold;
           }
        }

        // 有效播放时长个性化设置
        if (g_switches_on(eplay_check_time_personalized)) {
            const feed::feedas::new_dict::z::EplayCheckTimeDict::V* eplay_check_time_dict_ptr = NULL;
            if ((eplay_check_time_dict_ptr = EplayCheckTimeDict::seek(USER_DIM, adv_data.user_id)) != NULL) {
                max_eplay_duration_threshold =
                    std::min(max_eplay_duration_threshold, float(eplay_check_time_dict_ptr->value()));
                CDEBUG_LOG("adv[%lu] hit eplay check time", adv_data.user_id);
            } else if ((eplay_check_time_dict_ptr = EplayCheckTimeDict::seek(ENTITY_DIM, adv_data.entity_id_new)) != NULL) {
                max_eplay_duration_threshold =
                    std::min(max_eplay_duration_threshold, float(eplay_check_time_dict_ptr->value()));
                CDEBUG_LOG("adv[%lu] entity_id[%lu] hit eplay check time",
                        adv_data.user_id, adv_data.entity_id_new);
            }
        }

        uint32_t ori_duration = json_dict["duration"].to_uint32();
        if (ori_duration > 0) {
            adv_data.eplay_check_time = std::max(min_eplay_duration_threshold,
                    std::min(max_eplay_duration_threshold, float(ori_duration) - MIN_VIDEO_DURATION_BUFFER));
            CDEBUG_LOG("adv[%lu] ori_duration[%u], set eplay_check_time[%.2f]",
                    adv_data.idea_id, ori_duration, adv_data.eplay_check_time);
        }
        
        // 归因方式拼上播放归因
        if (g_switches_on(enable_attribute_list) && adv_data.eplay_check_time > EPS){
            adv_data.attribute_list |= EPLAY_ATTRIBUTION;
            CDEBUG_LOG("adv[%u] modify attribute_list[%u]", adv_data.idea_id, adv_data.attribute_list);
        }

        // 修改有效播放时长 eplay_check_time
        if (g_switches_on(modify_eplay_check_time)) {
            ThreadData& td = TD(q_ctx);

            const char* app_sid = td.aspreq_data.chargelog[0].app_sid;
            const char* tu = td.aspreq_data.chargelog[0].tu;

            CDEBUG_LOG("modify_eplay_check_time cmatch[%u] app_sid[%s] tu[%s], user_id[%u]",
                    adv_data.cmatch, app_sid, tu, adv_data.user_id);

            if (tu == NULL || tu[0] == '\0'){
                CDEBUG_LOG("modify_eplay_check_time tu invalid");
                return 0;
            }

            // 查询词表 cmatch, tu, userid 为key，获取新的有效时长上下限，roiq门槛
            const feed::feedas::new_dict::z::TuUserEplayTimeDict::V* result_ptr = NULL;
            bool hint_flag = false;
            if ((result_ptr = TuUserEplayTimeDict::seek(adv_data.cmatch, tu, adv_data.user_id)) != NULL) {
                hint_flag = true;
            } else if ((result_ptr = TuUserEplayTimeDict::seek(adv_data.cmatch, "0", adv_data.user_id)) != NULL) {
                hint_flag = true;
            } else if ((result_ptr = TuUserEplayTimeDict::seek(adv_data.cmatch, tu, 0)) != NULL) {
                hint_flag = true;
            } else if ((result_ptr = TuUserEplayTimeDict::seek(0, "0", adv_data.user_id)) != NULL) {
                hint_flag = true;
            }
            
            if (hint_flag && result_ptr) {
                const float min_eplay_duration_threshold = result_ptr->min_eplay_duration_threshold();
                const float max_eplay_duration_threshold = result_ptr->max_eplay_duration_threshold();
                const uint32 roiq_threshold = result_ptr->roiq_threshold();
                CDEBUG_LOG("fix modify_eplay_check_time min_eplay_duration_threshold[%f] "
                    "max_eplay_duration_threshold[%f] roiq_threshold[%u], roiq[%u]",
                    min_eplay_duration_threshold, max_eplay_duration_threshold, roiq_threshold, adv_data.roiq);
                    
                if (roiq_threshold == 0 || adv_data.roiq >= roiq_threshold) {
                    if (ori_duration > 0) {
                        adv_data.eplay_check_time = std::max(min_eplay_duration_threshold,
                                std::min(max_eplay_duration_threshold, 
                                float(ori_duration) - MIN_VIDEO_DURATION_BUFFER));
                        CDEBUG_LOG("fix adv[%lu] ori_duration[%u], modify eplay_check_time[%.2f]",
                                adv_data.idea_id, ori_duration, adv_data.eplay_check_time);
                    }
                }
            }
        }

        // 对命中播放归因的黑名单对应userid/unitid/实体id维度的trans_type进行屏蔽
        // ALS会对eplay_check_time字段判断进行后续播放归因，将eplay_check_time置0则不会进入ALS播放归因逻辑
        if (!g_switches_on(refactor_eplay_convq)) {
            ThreadData& td = TD(q_ctx);
            const std::string& eplay_blacklist_cmatchs = PD()->global_params_conf->eplay_blacklist_cmatchs();
            bool is_flow_hit_flag = false;
            if (is_src_in_config(eplay_blacklist_cmatchs, adv_data.cmatch)) {
                is_flow_hit_flag = true;
                CDEBUG_LOG("eplay_blacklist hit cmatch[%u] flag[%d]", adv_data.cmatch, is_flow_hit_flag);
            }

            if (is_flow_hit_flag) {
                CDEBUG_LOG("before block eplay_check_time[%.2f]", adv_data.eplay_check_time);
                const feed::feedas::new_dict::z::BesEplayBlackListDict::V* result_ptr = NULL;
                if (BesEplayBlackListDict::seek(USERID_DIM_NEW, adv_data.user_id, adv_data.cmatch, 
                        adv_data.trans_type) != NULL) {
                    adv_data.eplay_check_time = 0.0;
                    CDEBUG_LOG("hit eplay_blacklist user_id[%lu] cmatch[%u] trans_type[%u] eplay_check_time[%.2f]", 
                            adv_data.user_id, adv_data.cmatch, adv_data.trans_type, adv_data.eplay_check_time);
                } else if (BesEplayBlackListDict::seek(USERID_DIM_NEW, adv_data.user_id, 0, adv_data.trans_type) != NULL) {
                    adv_data.eplay_check_time = 0.0;
                    CDEBUG_LOG("hit eplay_blacklist user_id[%lu] trans_type[%u] eplay_check_time[%.2f]", 
                            adv_data.user_id, adv_data.trans_type, adv_data.eplay_check_time);
                } else if (BesEplayBlackListDict::seek(UNITID_DIM_NEW, adv_data.unit_id, adv_data.cmatch, 
                        adv_data.trans_type) != NULL) {
                    adv_data.eplay_check_time = 0.0;
                    CDEBUG_LOG("hit eplay_blacklist unit_id[%lu] cmatch[%u] trans_type[%u] eplay_check_time[%.2f]", 
                            adv_data.unit_id, adv_data.cmatch, adv_data.trans_type, adv_data.eplay_check_time);
                } else if (BesEplayBlackListDict::seek(UNITID_DIM_NEW, adv_data.unit_id, 0, adv_data.trans_type) != NULL){
                    adv_data.eplay_check_time = 0.0;
                    CDEBUG_LOG("hit eplay_blacklist unit_id[%lu] trans_type[%u] eplay_check_time[%.2f]", 
                            adv_data.unit_id, adv_data.trans_type, adv_data.eplay_check_time);
                } else if (BesEplayBlackListDict::seek(ENTITY_DIM_NEW, adv_data.entity_id_new, adv_data.cmatch, 
                        adv_data.trans_type) != NULL) {
                    adv_data.eplay_check_time = 0.0;
                    CDEBUG_LOG("hit eplay_blacklist entity_id[%lu] cmatch[%u] trans_type[%u] eplay_check_time[%.2f]", 
                            adv_data.entity_id_new, adv_data.cmatch, adv_data.trans_type, adv_data.eplay_check_time);
                } else if (BesEplayBlackListDict::seek(ENTITY_DIM_NEW, adv_data.entity_id_new, 0, 
                        adv_data.trans_type) != NULL) {
                    adv_data.eplay_check_time = 0.0;
                    CDEBUG_LOG("hit bes eplay_blacklist entity_id[%lu] trans_type[%u] eplay_check_time[%.2f]", 
                            adv_data.entity_id_new, adv_data.trans_type, adv_data.eplay_check_time);
                } else if (BesEplayBlackListDict::seek(CMATCH_DIM_NEW, 0, adv_data.cmatch, adv_data.trans_type) != NULL) {
                    adv_data.eplay_check_time = 0.0;
                    CDEBUG_LOG("hit bes eplay_blacklist cmatch[%u] trans_type[%u] eplay_check_time[%.2f]", 
                            adv_data.cmatch, adv_data.trans_type, adv_data.eplay_check_time);
                } 
            }
        }
    }

    return 0;
}

//stage_name : adv_mt_json_process
//strategy_name : general_mt_process
char EXCITE_VIDEO_TASK_TIME_DICT[] = "excite_video_task_time_dict";
int get_excite_video_task_time(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    CHECK_WARNING_RETURN(q_ctx != NULL && p_resource_pool != NULL);
    ThreadData& td = TD(q_ctx);
    uint32_t src_id = TD(q_ctx).aspreq_data.src_id[0];

    CDEBUG_LOG("run get_excite_video_task_time plug in style process");
    
    for (size_t i = 0; i < params->tasktime_src_info_size(); ++i) {
        if (is_src_in_config(params->tasktime_src_info(i).src_id(), src_id)) {
            // 将时长配置为默认值
            uint32_t task_duration = params->tasktime_src_info(i).excite_video_task_time();
            adv_data.task_duration = task_duration;

            // 不允许同时打开get_duration_from_ad和get_duration_from_dict
            if (params->tasktime_src_info(i).get_duration_from_ad() && params->tasktime_src_info(i).get_duration_from_dict()) {
                CWARNING_LOG("not allowed get duration from ad and dict same time, get task_duration fail");
                return 0;
            }

            // 使用视频时长作为激励时长
            if (params->tasktime_src_info(i).get_duration_from_ad()) {
                if (adv_data.video_duration == 0) {
                    CDEBUG_LOG("idea_id[%lu] not has duration time, get task_duration fail", adv_data.idea_id);
                    return 0;
                } 
                task_duration = adv_data.video_duration;
                CDEBUG_LOG("get task_duration from adv[%u], the task_duration is [%u]s", adv_data.idea_id, task_duration);
            }

            // 激励视频金币时长词表查询
            if (params->tasktime_src_info(i).get_duration_from_dict()) {
                uint64_t ad_cpm = adv_data.ad_cpm;
                uint64_t cpm_bucket_size = params->tasktime_src_info(i).duration_cpm_bucket_size();
                if (0 == cpm_bucket_size) { 
                    CWARNING_LOG("get task_duration from dict failed, bucket_size is 0");
                    return 0;
                }
                // 若ad_cpm >= max_cpm_bucket_value，则取最小时长
                task_duration = params->tasktime_src_info(i).min_excite_video_task_time();
                feedas::dict::ExciteVideoTaskTimeDict result_dict;
                if (ad_cpm < params->tasktime_src_info(i).max_cpm_bucket_value()) {
                    uint64_t bucket_id = ad_cpm / cpm_bucket_size;
                    CDEBUG_LOG("adv[%lu] with ad_cpm:[%llu] and bucket_id:[%llu]", 
                            adv_data.idea_id, ad_cpm, bucket_id);
                    if (xbuiltin::RESULT_FOUND == MDict::seek<EXCITE_VIDEO_TASK_TIME_DICT, 
                            dict::ExciteVideoTaskTimeDict>(bucket_id, &result_dict)) {
                        CDEBUG_LOG("adv[%lu] get task duration[%lu] from dict", adv_data.idea_id, result_dict.task_duration());
                        task_duration = result_dict.task_duration(); 
                    } else {
                        CWARNING_LOG("get task_duration from dict failed, bucket_id:[%llu] not in dict", bucket_id);
                        return 0;
                    }
                }
                CDEBUG_LOG("get task_duration from dict, the task_duration is [%u]s", task_duration);
            }
    
            // 时长上下限限制
            adv_data.task_duration = std::min(
                    std::max(task_duration, params->tasktime_src_info(i).min_excite_video_task_time()), 
                    params->tasktime_src_info(i).max_excite_video_task_time()); 
            CDEBUG_LOG("run get_excite_video_task_time success, the task_duration is [%u]s", adv_data.task_duration);
            return 0;
        }
    }
    return 0;
}

//stage_name : adv_mt_json_process
//strategy_name : general_mt_process
char NOVEL_INTERVAL_STRATEGY_DICT[] = "novel_interval_strategy_dict";
char NOVEL_INTERVAL_QLEARNING_DICT[] = "novel_interval_qlearning_dict";
int novel_interval_strategy(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    CHECK_WARNING_RETURN(q_ctx != NULL && p_resource_pool != NULL);
    ThreadData& td = TD(q_ctx);
    uint32_t src_id = TD(q_ctx).aspreq_data.src_id[0];

    const IntervalSrcInfo* interval_src_info = params->get_interval_src_info_by_key(src_id);
    if (NULL == interval_src_info) {
        CDEBUG_LOG("not novel_interval_strategy src_id");
        return 0;
    }
    const uint32_t open_dynamic_interval = interval_src_info->open_dynamic_interval();
    if (open_dynamic_interval == 0) {
        CDEBUG_LOG("src_id[%u] not open dynamici_interval", src_id);
        return 0;
    }
    // 设置插屏频次默认值
    uint32_t interval = interval_src_info->interval_default_num();
    uint32_t interval_max_num = interval_src_info->interval_max_num();
    uint32_t interval_min_num = interval_src_info->interval_min_num();
    adv_data.novel_adv_page_interval = interval;
    CDEBUG_LOG("set default novel_adv_page_interval[%u] min_num is[%u] max_num is[%u]", 
        adv_data.novel_adv_page_interval, interval_min_num, interval_max_num);

    // 动态插屏词表词表查询
    if (interval_src_info->get_interval_from_dict()) {
        uint64_t ad_cpm = adv_data.ad_cpm;
        uint64_t cpm_bucket_size = interval_src_info->interval_cpm_bucket_size();
        if (0 == cpm_bucket_size) { 
            CWARNING_LOG("get param cpm_bucket_size failed, bucket_size is 0");
            return 0;
        }
        const feed::feedas::new_dict::z::NovelIntervalStrategyDict::V* interval_ptr = NULL;
        uint64_t max_bucket_id = interval_src_info->max_bucket_id();
        uint64_t bucket_id = std::min(ad_cpm / cpm_bucket_size , max_bucket_id);
        CDEBUG_LOG("adv[%lu] with ad_cpm:[%llu] and bucket_id:[%llu]", 
            adv_data.idea_id, ad_cpm, bucket_id);
        if ((interval_ptr = NovelIntervalStrategyDict::seek(src_id, bucket_id)) != NULL) {
            CDEBUG_LOG("adv[%lu] get novel_adv_page_interval[%lu] from dict", adv_data.idea_id, interval_ptr->interval());
            interval = interval_ptr->interval(); 
        } else {
            CDEBUG_LOG("get novel_adv_page_interval from dict failed, bucket_id:[%llu] not in dict", bucket_id);
            return 0;
        }
        CDEBUG_LOG("get novel_adv_page_interval from dict, the novel_adv_page_interval is [%u]", interval);
    }

    if (interval_src_info->get_interval_from_random()) {
        std::srand(unsigned(std::time(0)));
        uint32_t interval_length = interval_max_num - interval_min_num + 1;
        if (interval_length <= 0) { 
            CDEBUG_LOG("get param interval_length failed, interval_length <= 0");
            return 0;
        }
        interval = std::rand() % interval_length + interval_min_num;
        if (FLAGS_bda_test) {
            interval = interval_src_info->interval_default_num();
        }
        CDEBUG_LOG("get novel_adv_page_interval random, the novel_adv_page_interval is [%u]", interval);
    }
    
    if (interval_src_info->get_interval_from_qlearning()) {
        // 分桶size配置读取
        uint64_t cpm_bucket_size = interval_src_info->interval_cpm_bucket_size();
        uint32_t pagespeed_bucket_size = interval_src_info->pagespeed_bucket_size();
        uint32_t duration_bucket_size = interval_src_info->duration_bucket_size();
        uint32_t rfmtype_bucket_size = interval_src_info->rfmtype_bucket_size();
        if (cpm_bucket_size == 0 || pagespeed_bucket_size == 0 || duration_bucket_size == 0 || rfmtype_bucket_size == 0) {
            CDEBUG_LOG("get params bucket_size failed, cpm_bucket_size is [%u], pagespeed_bucket_size is [%u], duration_bucket_size is [%u], rfmtype_bucket_size is [%u]", 
                cpm_bucket_size, pagespeed_bucket_size, duration_bucket_size, rfmtype_bucket_size);
            return 0;
        }
        // adcpm引入
        uint64_t ad_cpm = adv_data.ad_cpm;
        uint64_t max_cpm_id = interval_src_info->max_bucket_id();
        std::string cpm_id = std::to_string(std::min(ad_cpm / cpm_bucket_size , max_cpm_id));
        // pagespeed引入
        std::string pagespeed_id = std::to_string(interval_src_info->default_pagespeed_id());
        uint32_t max_pagespeed_id = interval_src_info->max_pagespeed_id();
        if (atoi(TD(q_ctx).aspreq_data.chapter_info.pagespeed) >= 0) {
            uint32_t pagespeed = atoi(TD(q_ctx).aspreq_data.chapter_info.pagespeed);
            pagespeed_id = std::to_string(std::min(pagespeed / pagespeed_bucket_size, max_pagespeed_id));
        }
        // novel_duration引入
        uint32_t novel_duration = TD(q_ctx).aspreq_data.chapter_info.novel_duration;
        uint32_t max_duration_id = interval_src_info->max_duration_id();
        std::string duration_id = std::to_string(std::min(novel_duration / duration_bucket_size , max_duration_id));
        if (0 == novel_duration) {
            // 传值为0特殊处理
            duration_id = std::to_string(interval_src_info->duration_default_id());
            CDEBUG_LOG("novel_duration is zero, get default id [%u] from qlearning", interval_src_info->duration_default_id());
        }
        // rfmtype引入
        uint32_t rfmtype = TD(q_ctx).aspreq_data.chapter_info.rfmtype;
        uint32_t max_rfmtype_id = interval_src_info->max_rfmtype_id();
        std::string rfmtype_id = std::to_string(std::min(rfmtype / rfmtype_bucket_size , max_rfmtype_id));
        // os_type引入
        std::string os_type = std::to_string(td.aspreq_data.os_id);
        
        // 查qlearning model dict
        std::string suffix = interval_src_info->interval_suffix();
        std::string key = cpm_id + '#' + pagespeed_id + '#' + duration_id + '#' + rfmtype_id + '#' + os_type;
        std::string true_key = (suffix != "") ? (key + "___" + suffix) : (key);
        CDEBUG_LOG("true key is [%s]", true_key.c_str());
        const feed::feedas::new_dict::z::NovelIntervalQlearningDict::V* interval_ptr = NULL;
        if ((interval_ptr = NovelIntervalQlearningDict::seek(src_id, true_key.c_str())) != NULL) {
            CDEBUG_LOG("get novel_adv_page_interval[%lu] from qlearning", interval_ptr->interval());
            interval = interval_ptr->interval(); 
        }
    }
    // 插屏频次上下限限制
    adv_data.novel_adv_page_interval = std::min(
            std::max(interval, interval_min_num), interval_max_num);
    CDEBUG_LOG("run novel_interval_strategy success, the interval is [%u]", adv_data.novel_adv_page_interval);
    return 0;
}

//========================================分割线=======================================//
//函数调用区域
void replace_target_url(
        advt_data_t &adv_data,
        const char *new_target_url) {
    CDEBUG_LOG("replace adv[%lu]'s target_url[%s] to [%s]", adv_data.winfo_id, adv_data.target_url, new_target_url);
    snprintf(adv_data.target_url, sizeof(adv_data.target_url), "%s", new_target_url);

    // target_url_sign
    uint32_t target_url_sign_tmp[2];
    creat_sign_fs64(adv_data.target_url, strlen(adv_data.target_url),
            &target_url_sign_tmp[0], &target_url_sign_tmp[1]);
    adv_data.target_url_sign = ((uint64_t)(target_url_sign_tmp[0]) << 32) | target_url_sign_tmp[1];
}

extern char CIBAO_GENERAL_DICT[];
extern char CIBAO_BASE_INFO_DICT[];
extern char COLLEGE_ABBR_WILDCARD_LIST[];
int prepare_cibao_generalize(im::remix::QueryContext *q_ctx) {
    CHECK_WARNING_RETURN(NULL != q_ctx);
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    UpinProcessQueryCtx* upin_ctx =
        dynamic_cast<UpinProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, UpinProcessModule));
    CHECK_STAT((upin_ctx != NULL), -1, "upin_ctx is null");
    KaiwuProcessQueryCtx* kaiwu_ctx =
        dynamic_cast<KaiwuProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, KaiwuProcessModule));
    CHECK_STAT((kaiwu_ctx != NULL), -1, "kaiwu_ctx is null");
    IntentServiceProcessQueryCtx* intent_ctx = dynamic_cast<IntentServiceProcessQueryCtx*>
                (GET_MODULE_CONTEXT(q_ctx, IntentServiceProcessModule));
    CHECK_STAT((intent_ctx != NULL), -1, "intent_ctx is null");
    const wise_dt_attr_info_t& wise_dt_attr_info = upin_ctx->get_wise_dt_attr_info();

    // 1. age
    FILL_CIBAO_GENERAL_MAP(q_ctx, wise_dt_attr_info.age_id, FEED_TITLE_AGE_WILDCARD,
            FEED_TITLE_AGE_DEFAULT);
    // 2. region
    std::vector<bsl::string> region_vec;
    if (g_switches_on(upin_lbs_degrade) && td.is_use_default_region_wildcard) {
        // 使用默认的通配符替换值
        fill_cibao_general_map(q_ctx, FEED_TITLE_REGION_WILDCARD,
                FEED_TITLE_REGION_DEFAULT, region_vec);
        CDEBUG_LOG("use title region default wildcard");
    } else {
        bsl::string region_info;
        region_info.appendf("%u_%u", aspreq_data.region_idx[0], aspreq_data.region_idx[1]);
        region_vec.push_back(region_info);
        fill_cibao_general_map(q_ctx, FEED_TITLE_REGION_WILDCARD,
                FEED_TITLE_REGION_DEFAULT, region_vec);
    }

    // 3. time
    std::vector<bsl::string> time_vec;
    bsl::string time_info;
    time_t t;
    struct tm _tm;
    struct tm *ptime;
    time(&t);
    ptime = (g_switches_on(use_localtime_r) ? localtime_r(&t, &_tm) : localtime(&t));
    time_info.appendf("%d月%d日", 1 + ptime->tm_mon, ptime->tm_mday);
    time_vec.push_back(time_info);
    fill_cibao_general_map(q_ctx, FEED_TITLE_TIME_WILDCARD, time_info.c_str(), time_vec);
    // 4. college
    fill_cibao_general_college_map(q_ctx);
    // 5. trade
    FILL_CIBAO_GENERAL_MAP(q_ctx, wise_dt_attr_info.trade_id, FEED_TITLE_TRADE_WILDCARD,
            FEED_TITLE_TRADE_NEW_DEFAULT);
    // 6. income
    FILL_CIBAO_GENERAL_MAP(q_ctx, wise_dt_attr_info.income_id, FEED_TITLE_INCOME_WILDCARD,
            FEED_TITLE_INCOME_NEW_DEFAULT);
    // 7. constellation
    FILL_CIBAO_GENERAL_MAP(q_ctx, wise_dt_attr_info.constellation_id, FEED_TITLE_CONSTELLATION_WILDCARD,
            FEED_TITLE_CONSTELLATION_NEW_DEFAULT);
    // 8. gender
    FILL_CIBAO_GENERAL_MAP(q_ctx, wise_dt_attr_info.gender_id, FEED_TITLE_GENDER_WILDCARD,
            FEED_TITLE_GENDER_DEFAULT);
    // 9. education
    // 9. education
    if (g_switches_on(add_new_intent) && td._is_req_intent) {
        FILL_CIBAO_GENERAL_MAP(q_ctx, intent_ctx->_kaiwu_education, FEED_TITLE_EDU_WILDCARD,
                FEED_TITLE_EDU_NEW_DEFAULT);
    } else {
        FILL_CIBAO_GENERAL_MAP(q_ctx, kaiwu_ctx->_kaiwu_education, FEED_TITLE_EDU_WILDCARD,
                FEED_TITLE_EDU_NEW_DEFAULT);
    }
    // 10. os
    FILL_CIBAO_GENERAL_MAP(q_ctx, aspreq_data.os_id, FEED_TITLE_OS_WILDCARD,
            FEED_TITLE_OS_DEFAULT);
    // 11. new os
    FILL_CIBAO_GENERAL_MAP(q_ctx, aspreq_data.os_id, FEED_TITLE_OS_NEW_WILDCARD,
            FEED_TITLE_OS_DEFAULT);
    // 12. wday
    FILL_CIBAO_GENERAL_MAP(q_ctx, ptime->tm_wday, FEED_TITLE_WDAY_WILDCARD,
            FEED_TITLE_WDAY_DEFAULT);
    // 13. stage
    FILL_CIBAO_GENERAL_MAP(q_ctx, wise_dt_attr_info.stage_id, FEED_TITLE_STAGE_WILDCARD,
            FEED_TITLE_STAGE_DEFAULT);
    // 14. business_area
    std::vector<bsl::string> business_area_vec;
    bsl::string business_area_info;
    // 填充实时位置
    const UserLocations* user_locations;
    if (g_switches_on(add_new_intent) && td._is_req_intent) {
        user_locations = &intent_ctx->_kaiwu_attr.kaiwu_user_locations;
    } else {
        user_locations = &kaiwu_ctx->_kaiwu_attr.kaiwu_user_locations;
    }
    for (uint32_t idx = 0; idx < user_locations->current_locations_size(); idx++) {
        const ::uap::utility::ei_transformer::mizong::Location cur_item =
            user_locations->current_locations(idx);
        for (uint32_t in_idx = 0; in_idx < cur_item.region_size(); in_idx++) {
            uint64_t region_id = cur_item.region(in_idx);
            business_area_info.appendf("%lu", region_id);
            business_area_vec.push_back(business_area_info);
            business_area_info.clear();
        }
    }
    fill_cibao_general_map(q_ctx, FEED_TITLE_BUSINESS_AREA_WILDCARD,
        FEED_TITLE_BUSINESS_AREA_DEFAULT, business_area_vec);
    // 15. district
    std::vector<bsl::string> district_vec;
    bsl::string district_info;
    // 填充实时位置
    for (uint32_t idx = 0; idx < user_locations->current_locations_size(); idx++) {
        const ::uap::utility::ei_transformer::mizong::Location cur_item =
            user_locations->current_locations(idx);
        uint64_t district_id = cur_item.district();
            district_info.appendf("%lu", district_id);
            district_vec.push_back(district_info);
            district_info.clear();
    }
    //开关打开,不在这里执行
    fill_cibao_general_map(q_ctx, FEED_TITLE_DISTRICT_WILDCARD, FEED_TITLE_DISTRICT_DEFAULT,
            district_vec);
    
    if (g_switches_on(update_new_cibao_wildcard)) {
        // 用餐类型 
        std::vector<bsl::string> meal_type_vec;
        bsl::string meal_type_str;
        int meal_type = get_meal_type(ptime->tm_hour);
        meal_type_str.appendf("%d", meal_type);
        meal_type_vec.push_back(meal_type_str);
        fill_cibao_general_map(q_ctx, FEED_TITLE_MEAL_TYPE, FEED_TITLE_MEAL_TYPE_DEFAULT, meal_type_vec);
        // 省份
        uint32_t pid = TD(q_ctx).aspreq_data.region_idx[0];
        std::vector<bsl::string> pid_vec;
        bsl::string pid_str;
        pid_str.appendf("%u", pid);
        pid_vec.push_back(pid_str);
        fill_cibao_general_map(q_ctx, FEED_TITLE_PROVINCE, FEED_TITLE_PROVINCE_DEFAULT, pid_vec);
        // 月份 没有默认词
        bsl::string month_str;
        month_str.appendf("%d月", 1 + ptime->tm_mon);
        std::vector<bsl::string> month_vec;
        month_vec.push_back(month_str);
        fill_cibao_general_map(q_ctx, FEED_TITLE_MONTH, month_str.c_str(), month_vec);
        // 节日
        bsl::string day_str;
        day_str.appendf("%04d_%02d_%02d", 1900 + ptime->tm_year, 1 + ptime->tm_mon, ptime->tm_mday);
        std::vector<bsl::string> day_vec;
        day_vec.push_back(day_str);
        fill_cibao_general_map(q_ctx, FEED_TITLE_FESTIVAL, FEED_TITLE_FESTIVAL_DEFAULT, day_vec);
        // 网络环境
        bsl::string nettype_str;
        nettype_str.appendf("%u", aspreq_data.nettype);
        std::vector<bsl::string> nettype_vec;
        nettype_vec.push_back(nettype_str);
        fill_cibao_general_map(q_ctx, FEED_TITLE_NETTYPE, FEED_TITLE_NETTYPE_DEFAULT, nettype_vec);
        // 运营商
        bsl::string operator_type_str;
        operator_type_str.appendf("%s", aspreq_data.operator_type);
        std::vector<bsl::string> operator_type_vec;
        operator_type_vec.push_back(operator_type_str);
        fill_cibao_general_map(q_ctx, FEED_TITLE_OPERATOR_TYPE, FEED_TITLE_OPERATOR_TYPE_DEFAULT, operator_type_vec);
    }
    return 0;
}

uint32_t get_meal_type(int hour) {
    uint32_t res = DINNER_TAG; // 默认晚餐标识
    if (hour >= HUOR_3 && hour < HUOR_10) {
        res = BREAKFAST_TAG; // 早餐标识
    } else if (hour >= HUOR_10 && hour < HUOR_16) {
        res = LUNCH_TAG; // 午餐标识
    } else if (hour >= HUOR_20 || hour < HUOR_3) {
        res = SUPPER_TAG; //夜宵标识
    }
    CDEBUG_LOG("now time hour[%d] meal type[%u]", hour, res);
    return res;
}
int fill_cibao_general_map(im::remix::QueryContext *q_ctx, const char* wildcard,
        const char* code_deault_value, std::vector<bsl::string>& search_vec) {
    CHECK_WARNING_RETURN(NULL != q_ctx);
    ThreadData& td = TD(q_ctx);
    cibao_info_t cibao_item;
    uint32_t is_use_default_vaule = 0;
    // 读取词包基础词典,获取基础信息
    const feed::feedas::new_dict::z::CBBaseInfoDict::V* cb_base_res_ptr = NULL;
    if ((cb_base_res_ptr = CBBaseInfoDict::seek(wildcard)) != NULL)  {
        cibao_item.type_id = cb_base_res_ptr->type_id();
        // 词典默认值
        if (!cb_base_res_ptr->default_value().empty()) {
            cibao_item.replace_words = cb_base_res_ptr->default_value().c_str();
        }
        cibao_item.source = 1;
        CDEBUG_LOG("cibao wildcard[%s] get type_id[%u] replace_words[%s] source[%u] from dict",
                wildcard, cibao_item.type_id, cibao_item.replace_words.c_str(),
                cibao_item.source);
    } else {
        CDEBUG_LOG("cibao wildcard[%s] not exists in cibao_base_info_dict",
            wildcard);
    }

    // 开关控制是否采用词典替换值,支持实验
    const CBDesc* cibao_desc_conf = PD()->get_cibao_desc_conf(cibao_item.type_id);
    if (cibao_desc_conf) {
        is_use_default_vaule = cibao_desc_conf->is_use_default_vaule();
    }
    CDEBUG_LOG("cibao type_id[%u] is_use_default_vaule[%u]", cibao_item.type_id, is_use_default_vaule);

    if (!is_use_default_vaule) {
        const feed::feedas::new_dict::z::CBGeneralDict::V* cb_general_res_ptr = NULL;
        for (uint32_t i = 0; i < search_vec.size(); i++) {
            if ((cb_general_res_ptr = CBGeneralDict::seek(
                    wildcard, search_vec[i].c_str())) != NULL) {
                if (!cb_general_res_ptr->res().empty()) {
                    cibao_item.replace_words = cb_general_res_ptr->res().c_str();
                    cibao_item.source = 2;
                    CDEBUG_LOG("cibao wildcard[%s] key[%s] get replace_words[%s] from dict",
                            wildcard, search_vec[i].c_str(), cibao_item.replace_words.c_str());
                    break;
                }
            }
        }
    }

    // 代码默认值
    if (cibao_item.replace_words.empty()) {
        cibao_item.replace_words = code_deault_value;
        cibao_item.source = 3;
    }

    td.cibao_wildcard_map.insert(std::pair<std::string,
            cibao_info_t>(std::string(wildcard), cibao_item));
    CDEBUG_LOG("cibao_wildcard_map insert wildcard[%s] replace_words[%s] source[%u]",
            wildcard, cibao_item.replace_words.c_str(), cibao_item.source);
    return 0;

}

int fill_cibao_general_college_map(im::remix::QueryContext *q_ctx) {
    CHECK_WARNING_RETURN(NULL != q_ctx);
    ThreadData& td = TD(q_ctx);
    cibao_info_t cibao_item;
    uint32_t is_use_default_vaule = 0;
    std::string wildcard = std::string(FEED_TITLE_COLLEGE_WILDCARD);
    // 读取词包基础词典,获取基础信息
    const feed::feedas::new_dict::z::CBBaseInfoDict::V* cb_base_res_ptr = NULL;
    if ((cb_base_res_ptr = CBBaseInfoDict::seek(wildcard.c_str())) != NULL)  {
        cibao_item.type_id = cb_base_res_ptr->type_id();
        CDEBUG_LOG("cibao wildcard[%s] get type_id[%u] from dict",
                wildcard.c_str(), cibao_item.type_id);
    } else {
        CDEBUG_LOG("cibao wildcard[%s] not exists in cibao_base_info_dict",
            wildcard.c_str());
    }

    // 开关控制是否采用词典替换值,支持实验
    const CBDesc* cibao_desc_conf = PD()->get_cibao_desc_conf(cibao_item.type_id);
    if (cibao_desc_conf) {
        is_use_default_vaule = cibao_desc_conf->is_use_default_vaule();
    }
    CDEBUG_LOG("cibao type_id[%u] is_use_default_vaule[%u]", cibao_item.type_id, is_use_default_vaule);
    KaiwuProcessQueryCtx* kaiwu_ctx = dynamic_cast<KaiwuProcessQueryCtx*>(
            GET_MODULE_CONTEXT(q_ctx, KaiwuProcessModule));
    IntentServiceProcessQueryCtx* intent_ctx = dynamic_cast<IntentServiceProcessQueryCtx*>
                (GET_MODULE_CONTEXT(q_ctx, IntentServiceProcessModule));
    if (!is_use_default_vaule && kaiwu_ctx != NULL && intent_ctx != NULL) {
        const UserLocations* user_locations;
        if (g_switches_on(add_new_intent) && td._is_req_intent) {
            user_locations = &intent_ctx->_kaiwu_attr.kaiwu_user_locations;
        } else {
            user_locations = &kaiwu_ctx->_kaiwu_attr.kaiwu_user_locations;
        }
        if (user_locations->current_locations_size() > 0 &&
                user_locations->current_locations(0).has_unsigned_poi_name()) {
            std::string poi_name = user_locations->current_locations(0).unsigned_poi_name();
            if ((poi_name.find("大学") != std::string::npos) ||
                    (poi_name.find("学院") != std::string::npos)) {
                std::string college_item;
                //大学名称使用缩写
                dict::CollegeAbbrWildcardList res;
                if (xbuiltin::RESULT_FOUND == Dict::seek<COLLEGE_ABBR_WILDCARD_LIST>(poi_name.c_str(), &res) && res.has_college_abbr()) {
                    cibao_item.replace_words = res.college_abbr();
                    cibao_item.source = 2;
                    CDEBUG_LOG("match college poi name: [%s], college abbr_name: [%s] by college whole_name[%s]",
                            poi_name.c_str(), cibao_item.replace_words.c_str(), res.college().c_str());
                } else {
                    xbuiltin::TSVDict<dict::CollegeAbbrWildcardList>::iterator
                        college_iter = InnerDict<dict::CollegeAbbrWildcardList, COLLEGE_ABBR_WILDCARD_LIST>::instance().begin();
                    for (; college_iter != InnerDict<dict::CollegeAbbrWildcardList, COLLEGE_ABBR_WILDCARD_LIST>::instance().end(); ++college_iter) {
                        if (college_iter->has_college()) {
                            college_item = college_iter->college();
                            if (poi_name.find(college_item) != std::string::npos && college_iter->has_college_abbr()) {
                                //大学名称使用缩写
                                cibao_item.replace_words = college_iter->college_abbr();
                                cibao_item.source = 2;
                                CDEBUG_LOG("college abbr_name is [%s] for poi_name [%s]",
                                        cibao_item.replace_words.c_str(), poi_name.c_str());
                                break;
                            }
                        }
                    }
                }
            }
        }
    }

    // 代码默认值
    if (cibao_item.replace_words.empty()) {
        get_region_name_province(q_ctx, cibao_item.replace_words);
        cibao_item.replace_words += FEED_TITLE_COLLEGE_DEFAULT;
        cibao_item.source = 3;
    }

    td.cibao_wildcard_map.insert(std::pair<std::string,
            cibao_info_t>(std::string(FEED_TITLE_COLLEGE_WILDCARD), cibao_item));
    CDEBUG_LOG("cibao_wildcard_map insert wildcard[%s] replace_words[%s] source[%u]",
            wildcard.c_str(), cibao_item.replace_words.c_str(), cibao_item.source);
    return 0;
}

int fill_aod_cibao_map(im::remix::QueryContext *q_ctx, const char* wildcard,
        const char* default_value) {
    CHECK_WARNING_RETURN(NULL != q_ctx);
    ThreadData& td = TD(q_ctx);
    std::map<std::string, std::string>& aod_cibao_wildcard_map = td.aod_cibao_wildcard_map;

    if (aod_cibao_wildcard_map.find(wildcard) != aod_cibao_wildcard_map.end()) {
        CDEBUG_LOG("wildcard[%s], replace_word[%s] already exists in aod_cibao_wildcard_map",
                wildcard, aod_cibao_wildcard_map[wildcard].c_str());
        return 0;
    }

    const feed::feedas::new_dict::z::CBBaseInfoDict::V* cb_base_res_ptr = NULL;
    if ((cb_base_res_ptr = CBBaseInfoDict::seek(wildcard)) != NULL &&
            !cb_base_res_ptr->default_value().empty())  {
        // 词表结果填充
        aod_cibao_wildcard_map.insert(std::pair<std::string, std::string>(
                    wildcard, std::string(cb_base_res_ptr->default_value().c_str())));
        CDEBUG_LOG("aod cibao wildcard[%s] get replace word[%s] from dict",
                wildcard, cb_base_res_ptr->default_value().c_str());
    } else {
        // 默认词填充
        aod_cibao_wildcard_map.insert(std::pair<std::string, std::string>(
                    wildcard, default_value));
        CDEBUG_LOG("aod cibao wildcard[%s] not exists in cibao_base_info_dict, "
                "set default replace word[%s]",
                wildcard, default_value);
    }

    return 0;
}

int prepare_aod_cibao(im::remix::QueryContext *q_ctx) {
    CHECK_WARNING_RETURN(NULL != q_ctx);

    // 1. anti sex
    fill_aod_cibao_map(q_ctx, FEED_TITLE_ANTI_SEX_WILDCARD, FEED_TITLE_ANTI_SEX_DEFAULT);
    // 2. work place
    fill_aod_cibao_map(q_ctx, FEED_TITLE_WORK_PLACE_WILDCARD, FEED_TITLE_WORK_PLACE_DEFAULT);
    // 3. work place
    fill_aod_cibao_map(q_ctx, FEED_TITLE_HOT_GAME_WILDCARD, FEED_TITLE_HOT_GAME_DEFAULT);
    // 4. close person
    fill_aod_cibao_map(q_ctx, FEED_TITLE_CLOSE_PERSON_WILDCARD, FEED_TITLE_CLOSE_PERSON_DEFAULT);
    // 5. money scene
    fill_aod_cibao_map(q_ctx, FEED_TITLE_MONEY_SCENE_WILDCARD, FEED_TITLE_MONEY_SCENE_DEFAULT);
    // 6. subway station
    fill_aod_cibao_map(q_ctx, FEED_TITLE_SUBWAY_STATION_WILDCARD, FEED_TITLE_SUBWAY_STATION_DEFAULT);
    // 7. social circle
    fill_aod_cibao_map(q_ctx, FEED_TITLE_SOCIAL_CIRCLE_WILDCARD, FEED_TITLE_SOCIAL_CIRCLE_DEFAULT);
    // 8. mall
    fill_aod_cibao_map(q_ctx, FEED_TITLE_MALL_WILDCARD, FEED_TITLE_MALL_DEFAULT);

    return 0;
}

//获得cpm最高的广告宽高，橱窗流量专用
int get_max_cpm_weight_height(im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(NULL != q_ctx);
    ThreadData& td = TD(q_ctx);
    src_res_t& src_res = td.src_adv_res;
    for (size_t src_idx = 0;
         src_idx < src_res.src_res_num; ++src_idx) {
        src_adv_t& src_info = src_res.src_info[src_idx];
        adv_list_t& show_advlist = src_info.src_advlist;
        adv_list_t::iterator it = show_advlist.begin();
        if (it != show_advlist.end()) {
            td.window_max_cpm_width[src_idx] = (*it)->ad_pic_width;
            td.window_max_cpm_height[src_idx] = (*it)->ad_pic_height;
        }
    }
    return 0;
}

int get_best_key(im::remix::QueryContext *q_ctx) {
    CHECK_WARNING_RETURN(NULL != q_ctx);
    ThreadData& td = TD(q_ctx);
    src_res_t& src_res = td.src_adv_res;
    for (size_t src_idx = 0; src_idx < src_res.src_res_num; ++src_idx) {
        src_adv_t& src_info = src_res.src_info[src_idx];
        adv_list_t& show_advlist = src_info.src_advlist;
        adv_list_t::iterator it = show_advlist.begin();
        for (; it != show_advlist.end(); ++it) {
            select_best_pic_key(*it);
            (*it)->need_req_mt_xbox = need_req_material_xbox(*it);
        }
    }
    return 0;
}

std::string select_best_pic_key(advt_data_t* adv_data) {
    if (NULL == adv_data) {
        return "";
    }
    CDEBUG_LOG("search best material key for adv[%lu] with thompson", adv_data->idea_id);
    std::string best_key = "";
    int best_key_idx = 0;
    double epsilon = EPSILON;
    int confi_eshow = 0;
    int confi_click = 0;
    int material_info_size = 0;
    std::vector<thompson_opt_info_t> thompson_opt_info_list;
    thompson_opt_info_list.clear();

    material_info_size = adv_data->material_vec.size();
    if (material_info_size <= 0) {
        return "";
    }

    const StrategyInfoDesc* strategy_info_desc = PD()->get_pic_3to1_strategy_info_desc(adv_data->cmatch, STRATEGY_NAME);

    if (strategy_info_desc) {
        bool success_flag = true;
        try {
            epsilon = strategy_info_desc->epsilon();
            confi_eshow = strategy_info_desc->confi_eshow();
            confi_click = strategy_info_desc->confi_click();
            CDEBUG_LOG("confi_eshow[%u], confi_click[%u] and epsilon[%.3f]",
                    confi_eshow, confi_click, epsilon);

        } catch (...) {
            CWARNING_LOG("get epsilon | confi_eshow | confi_click false!");
             return "";
        }

        for (int material_idx = 0; material_idx < material_info_size; ++material_idx) {
            std::string tmp = adv_data->material_vec[material_idx];
            std::vector<std::string> pic_info_detail;
            boost::split(pic_info_detail, tmp, boost::is_any_of("$"));

            if (pic_info_detail.size() != 3) {
                CDEBUG_LOG("pic_info_detail size[%u] error!", pic_info_detail.size());
                success_flag = false;
                break;
            }
            uint64_t eshow = 0;
            uint64_t click = 0;
            std::string key = pic_info_detail[0];
            try{
                eshow = boost::lexical_cast<uint64_t>(pic_info_detail[1].c_str());
                click = boost::lexical_cast<uint64_t>(pic_info_detail[2].c_str());
            } catch (...) {
                CWARNING_LOG("trans eshow|click from string to uint64_t failed!");
                success_flag = false;
                break;
            }
            CDEBUG_LOG("eshow[%lu] and click[%lu] for adv[%lu] and key[%s]",
                    eshow, click, adv_data->idea_id, key.c_str());
            thompson_opt_info_t thompson_opt_info;
            thompson_opt_info.clear();
            thompson_opt_info.set(eshow, click, key);
            thompson_opt_info_list.push_back(thompson_opt_info);
        }

        if (success_flag) {
            best_key_idx = thompson_opt(thompson_opt_info_list, confi_eshow,
                    confi_click, epsilon, material_info_size);
            CDEBUG_LOG("the best key index is:%u for adv[%lu]", best_key_idx, adv_data->idea_id);
        }
    }

    std::string best_material_info = adv_data->material_vec[best_key_idx];
    std::vector<std::string> best_material_vec;
    boost::split(best_material_vec, best_material_info, boost::is_any_of("$"));
    if (best_material_vec.size() > 0) {
        best_key = best_material_vec[0];
        adv_data->material_key = best_key;
        CDEBUG_LOG("the best key for adv[%lu] is:%s", adv_data->idea_id, best_key.c_str());
    }
    return best_key;
}

// get best material with thompson opt algorithm
uint32_t thompson_opt(
        std::vector<thompson_opt_info_t> &thompson_opt_info_list,
        int confi_eshow,
        int confi_click,
        double epsilon,
        int material_info_size) {
    double max_beta_val = 0;
    uint32_t best_key_idx = 0;
    int cold_boot_num = 0;

    bool *cold_boot = new bool[material_info_size];
    for (int i = 0; i < material_info_size; ++i) {
        cold_boot[i] = false;
    }

    for (int material_idx = 0; material_idx != material_info_size; ++material_idx) {
        uint64_t eshow = thompson_opt_info_list[material_idx].get_eshow();
        uint64_t click = thompson_opt_info_list[material_idx].get_click();
        std::string key = thompson_opt_info_list[material_idx].get_key();

        if ((eshow < confi_eshow && click < confi_click) || eshow == 0 || click == 0) {
            cold_boot[material_idx] = true;
            cold_boot_num++;
            CDEBUG_LOG("eshow[%lu] or click[%lu] unbelievable and need cold boot", eshow, click);
            continue;
        }
        double beta_val = 0;
        beta_val = beta(eshow, click);
        if (beta_val > max_beta_val) {
            max_beta_val = beta_val;
            best_key_idx = material_idx;
        }
    }

    int cold_boot_select_idx = best_key_idx;

    // has unbelievable material
    if (cold_boot_num != 0) {
        CDEBUG_LOG("the number of cold boot image is [%u] and the default key index is [%d]",cold_boot_num, best_key_idx);
        cold_boot_select_idx = select_pic_with_epsilon_opt(cold_boot, best_key_idx, material_info_size, epsilon);
        if (cold_boot_select_idx >= material_info_size || cold_boot_select_idx < 0) {
            CDEBUG_LOG("cold_boot_select_idx[%u] is error!", cold_boot_select_idx);
            cold_boot_select_idx = best_key_idx;
        }
        best_key_idx = cold_boot_select_idx;
    }
    delete [] cold_boot;
    return best_key_idx;
}

// 冷启动图片选择
int select_pic_with_epsilon_opt(
        bool *cold_boot, int idx, int pic_num, double epsilon) {
    if (cold_boot == NULL) {
        CDEBUG_LOG("cold_boot is null");
        return idx;
    }
    uint32_t cold_boot_num = 0;
    for (uint32_t i = 0; i < pic_num; ++i) {
        if (cold_boot[i]) {
            cold_boot_num++;
        }
    }
    double var = uniform();
    CDEBUG_LOG("the random variable[%.3f] is generated with uniform method", var);
    if (epsilon < 0.001) {
        //防止除0
        epsilon = 1;
    }
    int sec = int(cold_boot_num / epsilon * var) + 1; //标记随机变量落在的区间
    CDEBUG_LOG("the section[%u] is selected", sec);
    int count = 1;
    int select_idx = idx;
    for (int i = 0; i < pic_num; ++i) {
        if (cold_boot[i]) {
            // 第i张图片冷启动且与随机变量落在了同一个区间
            if (count == sec) {
                select_idx = i;
                break;
            }
            ++count;
        }
    }
    CDEBUG_LOG("the picture[%u] is selected", sec);
    return select_idx;
}

bool need_req_material_xbox(advt_data_t* adv_data) {
    if (NULL == adv_data || adv_data->material_status == 0) {
        return false;
    }
    const CmatchInfoDesc* cmatch_info_desc = PD()->get_pic_3to1_cmatch_info_desc(adv_data->cmatch);
    if (cmatch_info_desc) {
        try{
            int is_sign = cmatch_info_desc->is_sign();
            CDEBUG_LOG("adv[%lu]'s is_sign is [%u]", adv_data->idea_id, is_sign);
            return is_sign == 1 ? true : false;
        } catch (...) {
            CWARNING_LOG("search sign false!");
            return false;
        }
    }
    return false;
}

int req_xbox_for_material(im::remix::QueryContext *q_ctx) {
    CHECK_WARNING_RETURN(q_ctx);
    if (PD()->pic_3to1_cmatch_info_conf->pic_3to1_cmatch_info_size() <= 0) {
        CWARNING_LOG("can not get material_content_table");
        return -1;
    }
    std::string material_content_table =
        PD()->pic_3to1_cmatch_info_conf->pic_3to1_cmatch_info(0).material_content_table();
    XboxParallelRequestManager xbox_Parallel_request_manager;
    MaterialParllelRequest material_content_xbox_request;
    material_content_xbox_request.set_data(q_ctx);
    if (xbox_Parallel_request_manager.register_request(
            material_content_table.c_str(), &material_content_xbox_request) < 0) {
        CWARNING_LOG("register material_content_xbox[%s] fail", material_content_table.c_str());
    }
    CDEBUG_LOG("material_content table_name:%s", material_content_table.c_str());
    xbox_Parallel_request_manager.wait_all_done();
    return 0;
}

const std::string DEFAULT_K12FL_KEID = "0";
char K12FL_EXPINFO[] = "k12fl_expinfo";
int set_adv_keid(im::remix::QueryContext *q_ctx, advt_data_t* adv) {
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    CHECK_STAT((adv != NULL), -1, "adv is null");
    const std::string& k12fl_keid = PD()->global_params_conf->k12fl_keid();
    ThreadData& td = TD(q_ctx);

    adv->need_deliver_k12fl_expinfo = false;

    const feed::feedas::new_dict::z::K12FLExpInfo::V* result_ptr = NULL;
    if ((result_ptr = K12FLExpInfo::seek(adv->user_id)) != NULL) {
        adv->need_deliver_k12fl_expinfo = true;
        adv->keid = DEFAULT_K12FL_KEID;
        CDEBUG_LOG("adv[%lu] user_id[%u] keid[%s] need_deliver_k12fl_expinfo=true", 
            adv->idea_id, adv->user_id, adv->keid.c_str());
        if (!result_ptr->exp_ids().empty()) {
            const std::string exp_ids = result_ptr->exp_ids().c_str();
            std::vector<std::string> adv_expid_vector;
            string_split(adv_expid_vector, exp_ids.c_str(), ',', 1);
            for (size_t i = 0; i < adv_expid_vector.size(); i++) {
                if (td.ovlexp_set.find(adv_expid_vector[i]) != td.ovlexp_set.end()) {
                    adv->keid = k12fl_keid;
                    CDEBUG_LOG("adv[%lu] user_id[%u] keid=[%s], expid[%s] found in ovl_exp", 
                        adv->idea_id, adv->user_id, adv->keid.c_str(), adv_expid_vector[i].c_str());
                    break;
                }
            }
        }
    }

    return 0;
}
const std::string ps_flow = "ps";
char ADV_EXPID_KEID_DICT[] = "adv_expid_keid_dict";
int set_adv_keid_from_dict(im::remix::QueryContext *q_ctx, advt_data_t* adv) {
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    CHECK_STAT((adv != NULL), -1, "adv is null");
    ThreadData& td = TD(q_ctx);

    adv->need_deliver_keid = false;
    int src_id = TD(q_ctx).aspreq_data.src_id[0];
    const std::string &deliver_keid_srcids = PD()->global_params_conf->deliver_keid_srcids();

    // 只下发一部分src_id
    if (is_src_in_config(deliver_keid_srcids, src_id) == false) {
        CDEBUG_LOG("srcid[%d] not in deliver_keid_srcids[%s]", src_id, deliver_keid_srcids.c_str());
        return 0;
    }

    const feed::feedas::new_dict::z::AdvExpidKeidDict::V* result_ptr = NULL;
    // 支持三个层级， unit_id、user_id、entity_id
    if (((result_ptr = AdvExpidKeidDict::seek(UNIT_ID, adv->unit_id)) != NULL)
       || ((result_ptr = AdvExpidKeidDict::seek(USER_ID, adv->user_id)) != NULL)
       || ((result_ptr = AdvExpidKeidDict::seek(ENTITY_ID, adv->entity_id_new)) != NULL)) {
        // expid => keid 数组大小不为0
        if (result_ptr->expid_keid_size() != 0) {
            // 遍历每个元素，看实验号是否为 ps 或者 实验号在当前流量的实验号中查询到
            for (size_t i = 0; i < result_ptr->expid_keid_size(); i++) {
                auto & expid_keid_item = result_ptr->expid_keid(i);
                std::string expid = expid_keid_item.expid().c_str();
                std::string keid = expid_keid_item.keid().c_str();
                // ps或者查询到实验号
                if ((expid == ps_flow) || (td.ovlexp_set.find(expid) != td.ovlexp_set.end())) {
                    adv->need_deliver_keid = true;
                    adv->keid = keid;
                    CDEBUG_LOG(
                        "set_keid_from_dict unitid[%lu] userid[%u] entityid[%lu], expid[%s], keid[%s]", 
                        adv->unit_id, adv->user_id, adv->entity_id_new, 
                        expid.c_str(), adv->keid.c_str());
                    break;
                }
            }
        } else {
            CDEBUG_LOG("unitid[%lu] userid[%u] entityid[%lu] expid_keid_size[0]",
                            adv->unit_id, adv->user_id, adv->entity_id_new);
        }
    } else {
        CDEBUG_LOG("unitid[%lu] userid[%u] entityid[%lu] found no item in adv_expid_keid_dict",
                        adv->unit_id, adv->user_id, adv->entity_id_new);
    }
    return 0;
}

int fill_adv_url_map_new(im::remix::QueryContext *q_ctx, adv_list_t& show_list) {
    char buffer[MAX_URL_MAP_VALUE_LEN] = {'\0'};

    if (g_switches_on(enable_deliver_k12fl_expinfo)) {
        ThreadData& td = TD(q_ctx);
        std::vector<std::string> ovlexp_vector;
        string_split(ovlexp_vector, td.ovlexp_id_list, '_', 1);
        for (size_t i = 0; i < ovlexp_vector.size(); i++) {
            td.ovlexp_set.insert(ovlexp_vector[i]);
        }
    }

    adv_list_t::iterator it = show_list.begin();
    for (; it != show_list.end(); it++) {
        if (0 != (*it)->adv_url_wildcard_map.create(ADV_MAP_LEN)) {
            CFATAL_LOG("create adv_url_wildcard_map fail");
        }
        if (g_switches_on(unit_plan_name_wildcard)) {
            if (g_switches_on(unit_plan_name_url_encode) && (*it)->unit_name.length() > 0) {
                char encoded_tmp_value[MAX_ADV_JSON_LEN] = {0};
                if (!im_url_encode(encoded_tmp_value, sizeof(encoded_tmp_value), (*it)->unit_name.c_str())) {
                    CWARNING_LOG("url_encode fail[%s]", (*it)->unit_name.c_str());
                } else {
                    FILL_URL_MAP_FORMAT((*it)->adv_url_wildcard_map, "%s", 
                            URL_WILDCARD_UNIT_NAME, encoded_tmp_value);
                    FILL_URL_MAP_FORMAT((*it)->adv_url_wildcard_map, "%s", 
                            MZ_URL_WILDCARD_UNIT_NAME, encoded_tmp_value);
                }
            }
            if (g_switches_on(unit_plan_name_url_encode) && (*it)->plan_name.length() > 0) {
                char encoded_tmp_value[MAX_ADV_JSON_LEN] = {0};
                if (!im_url_encode(encoded_tmp_value, sizeof(encoded_tmp_value), (*it)->plan_name.c_str())) {
                    CWARNING_LOG("url_encode fail[%s]", (*it)->plan_name.c_str());
                } else {
                    FILL_URL_MAP_FORMAT((*it)->adv_url_wildcard_map, "%s", 
                            URL_WILDCARD_PLAN_NAME, encoded_tmp_value);
                    FILL_URL_MAP_FORMAT((*it)->adv_url_wildcard_map, "%s", 
                            MZ_URL_WILDCARD_PLAN_NAME, encoded_tmp_value);
                }
            }
            if (!g_switches_on(unit_plan_name_url_encode)) {
                FILL_URL_MAP_FORMAT((*it)->adv_url_wildcard_map, "%s", 
                        URL_WILDCARD_UNIT_NAME, (*it)->unit_name.c_str());
                FILL_URL_MAP_FORMAT((*it)->adv_url_wildcard_map, "%s", 
                        MZ_URL_WILDCARD_UNIT_NAME, (*it)->unit_name.c_str());
                FILL_URL_MAP_FORMAT((*it)->adv_url_wildcard_map, "%s", 
                        URL_WILDCARD_PLAN_NAME, (*it)->plan_name.c_str());
                FILL_URL_MAP_FORMAT((*it)->adv_url_wildcard_map, "%s", 
                        MZ_URL_WILDCARD_PLAN_NAME, (*it)->plan_name.c_str());
            }
        }
        if (g_switches_on(url_wildcard_rta_convs_control)) {
            FILL_URL_MAP_FORMAT((*it)->adv_url_wildcard_map, "%d", URL_RTA_CONVS_CONTROL, (*it)->rta_convs_control);
            FILL_URL_MAP_FORMAT((*it)->adv_url_wildcard_map, "%d", MZ_URL_RTA_CONVS_CONTROL, (*it)->rta_convs_control);
            CDEBUG_LOG("fill url map rta_convs_control[%d]", (*it)->rta_convs_control);
        }
        if (g_switches_on(url_wildcard_add_bundle_id)) {
            ThreadData& td = TD(q_ctx);
            if (td.aspreq_data.app_identifier_md5[0] != '\0' && UrlWildcardBundleIdWhiteDict::seek((*it)->entity_id_new) != NULL) {
                FILL_URL_MAP_FORMAT((*it)->adv_url_wildcard_map, "%s", URL_BUNDLE_ID, td.aspreq_data.app_identifier_md5);
                FILL_URL_MAP_FORMAT((*it)->adv_url_wildcard_map, "%s", MZ_URL_BUNDLE_ID, td.aspreq_data.app_identifier_md5);
                CDEBUG_LOG("fill url map bundle_id[%s]", td.aspreq_data.app_identifier_md5);
            }
        }
        if (g_switches_on(url_wildcard_add_rta_cache_qid)) {
            FILL_URL_MAP_FORMAT((*it)->adv_url_wildcard_map, "%llu", URL_RTA_CACHE_SID, (*it)->rta_cache_qid);
            FILL_URL_MAP_FORMAT((*it)->adv_url_wildcard_map, "%llu", MZ_URL_RTA_CACHE_SID, (*it)->rta_cache_qid);
            CDEBUG_LOG("fill url map rta_cache_qid[%llu]", (*it)->rta_cache_qid);
        }
        if (g_switches_on(url_wildcard_add_paid)) {
            ThreadData& td = TD(q_ctx);
            if (!td.paid.empty()) {
                FILL_URL_MAP_FORMAT((*it)->adv_url_wildcard_map, "%s", URL_RTA_PAID, td.paid.c_str());
                FILL_URL_MAP_FORMAT((*it)->adv_url_wildcard_map, "%s", MZ_URL_RTA_PAID, td.paid.c_str());
                CDEBUG_LOG("fill url map rta_paid[%s]", td.paid.c_str());
            }
        }
        if (g_switches_on(enable_custom_exp_id) && (*it)->rta_custom_exp_id != 0) {
            FILL_URL_MAP_FORMAT((*it)->adv_url_wildcard_map, "%lu", URL_RTA_CUSTOM_EXP_ID, (*it)->rta_custom_exp_id);
            FILL_URL_MAP_FORMAT((*it)->adv_url_wildcard_map, "%lu", MZ_RTA_CUSTOM_EXP_ID, (*it)->rta_custom_exp_id);
            CDEBUG_LOG("fill url map rta_custom_exp_id[%lu]", (*it)->rta_custom_exp_id);
        }
        
        if (g_switches_on(bes_add_rta_bid_type)) {
            FILL_URL_MAP_FORMAT((*it)->adv_url_wildcard_map, "%u", URL_RTA_BID_TYPE, (*it)->rta_bid_type);
            FILL_URL_MAP_FORMAT((*it)->adv_url_wildcard_map, "%u", MZ_URL_RTA_BID_TYPE, (*it)->rta_bid_type);
            CDEBUG_LOG("fill url map rta_bid_type[%u]", (*it)->rta_bid_type);
        }
        if (g_switches_on(replace_prodcut_id_in_monitor_url) && (*it)->dxd_product_id != ""){
            FILL_URL_MAP_FORMAT((*it)->adv_url_wildcard_map, "%s", URL_PRODCUT_ID, (*it)->dxd_product_id.c_str());
            FILL_URL_MAP_FORMAT((*it)->adv_url_wildcard_map, "%s", MZ_URL_PRODCUT_ID, (*it)->dxd_product_id.c_str());
            CDEBUG_LOG("fill url map product_id[%s]", (*it)->dxd_product_id.c_str());
        }

        if (g_switches_on(enable_replace_url_outerid) && (*it)->product_outerid != ""){
            FILL_URL_MAP_FORMAT((*it)->adv_url_wildcard_map, "%s", URL_OUTER_ID, (*it)->product_outerid.c_str());
            FILL_URL_MAP_FORMAT((*it)->adv_url_wildcard_map, "%s", MZ_URL_OUTER_ID, (*it)->product_outerid.c_str());
            CDEBUG_LOG("fill url map outerid[%s]", (*it)->product_outerid.c_str());
        }

        FILL_URL_MAP_FORMAT((*it)->adv_url_wildcard_map, "%lu", URL_WILDCARD_IDEA_ID, (*it)->idea_id);
        FILL_URL_MAP_FORMAT((*it)->adv_url_wildcard_map, "%lu", URL_WILDCARD_PLAN_ID, (*it)->plan_id);
        FILL_URL_MAP_FORMAT((*it)->adv_url_wildcard_map, "%lu", URL_WILDCARD_UNIT_ID, (*it)->unit_id);
        FILL_URL_MAP_FORMAT((*it)->adv_url_wildcard_map, "%lu", URL_WILDCARD_USER_ID, (*it)->user_id);
        FILL_URL_MAP_FORMAT((*it)->adv_url_wildcard_map, "%d", URL_WILDCARD_CMATCH_ID, (*it)->cmatch);

        std::string keyword_matchtype = "";
        keyword_matchtype = PD()->global_params_conf->keyword_matchtype();
        if (is_match_type_in_config(keyword_matchtype, (*it)->match_type)) {
                FILL_URL_MAP_FORMAT((*it)->adv_url_wildcard_map, "%s",
                        URL_WILDCARD_KEYWORD, (*it)->word.c_str());
        } else {
                FILL_URL_MAP_FORMAT((*it)->adv_url_wildcard_map, "%s",
                        URL_WILDCARD_KEYWORD, "");
        }
        if (g_switches_on(enable_rta_exp_id) && ((*it)->rta_expid != 0)) {
            FILL_URL_MAP_FORMAT((*it)->adv_url_wildcard_map, "%u", URL_WILDCARD_RTA_EXPID, (*it)->rta_expid);
            FILL_URL_MAP_FORMAT((*it)->adv_url_wildcard_map, "%u", MZ_URL_WILDCARD_RTA_EXPID, (*it)->rta_expid);
            CDEBUG_LOG("fill url map rta_expid[%u]", (*it)->rta_expid);
        }

        if (g_switches_on(enable_bd_vid_v2_update)) {
            std::string bdvid_buf = "";
            generate_bdvid_v2(TD(q_ctx), *(*it), bdvid_buf);
            if (bdvid_buf == "") {
                CDEBUG_LOG("bdvid_buf is generated failed");
            } else {
                // for als clickid
                if (g_switches_on(enable_clickid_rewrite)) {
                    auto* clickid_res = ClickidRewriteDict::seek((*it)->user_id);
                    if (nullptr != clickid_res) {
                        (*it)->bd_vid_for_clickid = bdvid_buf;
                        CDEBUG_LOG("clickid adv[%llu] bdvid[%s]", (*it)->idea_id,
                                ((*it)->bd_vid_for_clickid).c_str());
                    }
                }
                
                FILL_URL_MAP_FORMAT((*it)->adv_url_wildcard_map, "%s", URL_WILDCARD_BD_VID, bdvid_buf.c_str());
                FILL_URL_MAP_FORMAT((*it)->adv_url_wildcard_map, "%s", MZ_URL_WILDCARD_BD_VID, bdvid_buf.c_str());
                CDEBUG_LOG("fill bd_vid[%s] in url map by generate_bdvid_v2", bdvid_buf.c_str());
            }
            FILL_URL_MAP_FORMAT((*it)->adv_url_wildcard_map, "%lu", MZ_URL_WILDCARD_IDEA_ID, (*it)->idea_id);
            FILL_URL_MAP_FORMAT((*it)->adv_url_wildcard_map, "%lu", MZ_URL_WILDCARD_UNIT_ID, (*it)->unit_id);
            FILL_URL_MAP_FORMAT((*it)->adv_url_wildcard_map, "%lu", MZ_URL_WILDCARD_PLAN_ID, (*it)->plan_id);
            FILL_URL_MAP_FORMAT((*it)->adv_url_wildcard_map, "%lu", MZ_URL_WILDCARD_USER_ID, (*it)->user_id);
            FILL_URL_MAP_FORMAT((*it)->adv_url_wildcard_map, "%d", MZ_URL_WILDCARD_CMATCH_ID, (*it)->cmatch);
            if (is_match_type_in_config(keyword_matchtype, (*it)->match_type)) {
                FILL_URL_MAP_FORMAT((*it)->adv_url_wildcard_map, "%s",
                    MZ_URL_WILDCARD_KEYWORD, (*it)->word.c_str());
            } else {
                FILL_URL_MAP_FORMAT((*it)->adv_url_wildcard_map, "%s",
                    MZ_URL_WILDCARD_KEYWORD, "");
            }
        } else {
            bsl::string bdvid_buf;
            bdvid_buf.clear();
            bdvid_buf.appendf("%lu_%d_%d_%s",
                    TD(q_ctx).aspreq_data.qid_64, (*it)->cmatch, (*it)->rank, PRODUCT_FOR_BDVID);
            CDEBUG_LOG("bdvid_buf is [%s]", bdvid_buf.c_str());
            CDEBUG_LOG("fix_base64_enc");
            char enc_buf[bdvid_buf.length() * 4 / 3 + 2];
            uint32_t enc_buf_len = sizeof(enc_buf);
            bool ret = anti::enc::KAreaUtil::encode_base64(
                    (const char*)bdvid_buf.c_str(), bdvid_buf.size(),
                    enc_buf, &enc_buf_len);
            if (ret != true) {
                CDEBUG_LOG("bc_base64_enc failed, ret[%d]", ret);
            } else {
                FILL_URL_MAP_FORMAT((*it)->adv_url_wildcard_map, "%s", URL_WILDCARD_BD_VID, enc_buf);
                CDEBUG_LOG("fill base64_encode bd_vid[%s] in url map", enc_buf);
            }
            if (g_switches_on(compatible_wildcard)) {
                FILL_URL_MAP_FORMAT((*it)->adv_url_wildcard_map, "%lu", MZ_URL_WILDCARD_IDEA_ID, (*it)->idea_id);
                FILL_URL_MAP_FORMAT((*it)->adv_url_wildcard_map, "%lu", MZ_URL_WILDCARD_UNIT_ID, (*it)->unit_id);
                FILL_URL_MAP_FORMAT((*it)->adv_url_wildcard_map, "%lu", MZ_URL_WILDCARD_PLAN_ID, (*it)->plan_id);
                FILL_URL_MAP_FORMAT((*it)->adv_url_wildcard_map, "%lu", MZ_URL_WILDCARD_USER_ID, (*it)->user_id);
                FILL_URL_MAP_FORMAT((*it)->adv_url_wildcard_map, "%d", MZ_URL_WILDCARD_CMATCH_ID, (*it)->cmatch);
                if (is_match_type_in_config(keyword_matchtype, (*it)->match_type)) {
                    FILL_URL_MAP_FORMAT((*it)->adv_url_wildcard_map, "%s",
                        MZ_URL_WILDCARD_KEYWORD, (*it)->word.c_str());
                } else {
                    FILL_URL_MAP_FORMAT((*it)->adv_url_wildcard_map, "%s",
                        MZ_URL_WILDCARD_KEYWORD, "");
                }
                if (ret != true) {
                    CDEBUG_LOG("bc_base64_enc failed, ret[%d]", ret);
                } else {
                    FILL_URL_MAP_FORMAT((*it)->adv_url_wildcard_map, "%s", MZ_URL_WILDCARD_BD_VID, enc_buf);
                    CDEBUG_LOG("fill base64_encode bd_vid[%s] in url map", enc_buf);
                }
                CDEBUG_LOG("add compatible wildcard");
            }
        }
        
        // 程序化创意组合id通配符
            //生成组合id
        if (generate_prog_comb_id(*it) == 0) {
            FILL_URL_MAP_FORMAT((*it)->adv_url_wildcard_map, "%lu", URL_WILDCARD_COMBID, (*it)->prog_comb_id);
            FILL_URL_MAP_FORMAT((*it)->adv_url_wildcard_map, "%lu", MZ_URL_WILDCARD_COMBID, (*it)->prog_comb_id);
            CDEBUG_LOG("adv[%lu] add prog_comb_id into adv_url_wildcard_map[%lu]",
                    (*it)->idea_id,(*it)->prog_comb_id);
        }
        if (g_switches_on(add_prog_comideaid_cardwild)) {
            FILL_URL_MAP_FORMAT((*it)->adv_url_wildcard_map, "%llu", URL_WILDCARD_COMIDEAID, (*it)->com_idea_id);
            FILL_URL_MAP_FORMAT((*it)->adv_url_wildcard_map, "%llu", MZ_URL_WILDCARD_COMIDEAID, (*it)->com_idea_id);
            CDEBUG_LOG("adv[%lu] add prog_comideaid into adv_url_wildcard_map[%llu]",
                    (*it)->idea_id, (*it)->com_idea_id);
        }
        
        // 设置k12广告是否要传递KEID参数和对应的值
        if (g_switches_on(enable_deliver_k12fl_expinfo) && (*it)->is_k12flq_ad) {
            int ret = set_adv_keid(q_ctx, *it);
            if (ret != 0) {
                CDEBUG_LOG("adv[%lu] user_id[%u] set_adv_keid failed",(*it)->idea_id,(*it)->user_id);
            } else {
                if ((*it)->need_deliver_k12fl_expinfo) {
                    FILL_URL_MAP_FORMAT((*it)->adv_url_wildcard_map, "%s", URL_WILDCARD_KEID, (*it)->keid.c_str());
                    FILL_URL_MAP_FORMAT((*it)->adv_url_wildcard_map, "%s", MZ_URL_WILDCARD_KEID, (*it)->keid.c_str());
                    CDEBUG_LOG("adv[%lu] userid[%u] add keid[%s] into adv_url_wildcard_map",
                        (*it)->idea_id, (*it)->user_id, (*it)->keid.c_str());
                }
            }
        }

        // 从词表中获取实验-广告的的keid并设置
        if (g_switches_on(add_keid_from_dict)) {
            int ret = set_adv_keid_from_dict(q_ctx, *it);
            if (ret != 0) {
                CDEBUG_LOG("adv[%lu] user_id[%u] set_adv_keid_from_dict failed",(*it)->idea_id,(*it)->user_id);
            } else {
                if ((*it)->need_deliver_keid) {
                    FILL_URL_MAP_FORMAT((*it)->adv_url_wildcard_map, "%s", URL_WILDCARD_KEID, (*it)->keid.c_str());
                    FILL_URL_MAP_FORMAT((*it)->adv_url_wildcard_map, "%s", MZ_URL_WILDCARD_KEID, (*it)->keid.c_str());
                    CDEBUG_LOG("adv[%lu] userid[%u] add keid[%s] into adv_url_wildcard_map",
                        (*it)->idea_id, (*it)->user_id, (*it)->keid.c_str());
                }
            }
        }

    }
    CDEBUG_LOG("fill adv_url_wildcard_map_new finish");
    return 0;
}

//if is_prog_adv, comb_id is adv->compose_id
int generate_prog_comb_id(advt_data_t* it) {
    // 跳过非程序化广告
    if (it == NULL) {
        return -1;
    }
    advt_data_t& adv_data = *(it);
    if (g_switches_on(prog_super_framework) && adv_data.is_prog_adv) {
        // 二次展开优选程序化创意idea的comb_id复用老的逻辑
        adv_data.prog_comb_id = adv_data.compose_id;
        return 0;
    }
    if (!adv_data.is_program_idea) {
        return -1;
    }
    bsl::string prog_pic_id_str;
    for (uint32_t i = 0; i < adv_data.program_pic_id.size(); ++i) {
        if (i == 0) {
            prog_pic_id_str.appendf("%lu", adv_data.program_pic_id[i]);
        } else {
            prog_pic_id_str.appendf(",%lu", adv_data.program_pic_id[i]);
        }
        CDEBUG_LOG("add program pic id[%lu]", adv_data.program_pic_id[i]);
    }

    char prog_comb_str[MAX_FEA_KEY];
    if (is_video_mtid(adv_data.mt_id)) {
        snprintf(prog_comb_str, MAX_FEA_KEY, "%lu#%lu", adv_data.program_title_id, adv_data.program_video_id);
    } else {
        snprintf(prog_comb_str, MAX_FEA_KEY, "%lu#%s", adv_data.program_title_id, prog_pic_id_str.c_str());
    }

    uint32_t prog_comb_sign_tmp[2];
    creat_sign_fs64(prog_comb_str, strlen(prog_comb_str),
        &prog_comb_sign_tmp[0], &prog_comb_sign_tmp[1]);
    adv_data.prog_comb_id = ((uint64_t)(prog_comb_sign_tmp[0]) << 32) | prog_comb_sign_tmp[1];
    CDEBUG_LOG("adv[%lu] add prog_comb_id[%lu]", adv_data.idea_id, adv_data.prog_comb_id);
    return 0;
}

extern char REGION_MAP[];
int get_region_name_province(
        im::remix::QueryContext *q_ctx,
        std::string& region_name) {
    uint32_t pid = TD(q_ctx).aspreq_data.region_idx[0];
    uint32_t cid = 0; // for province
    const feed::feedas::new_dict::z::RegionMap::V* res_ptr = NULL;
    if ((res_ptr = RegionMap::seek(pid, cid)) != NULL) {
        region_name = res_ptr->region_name().c_str();
        CDEBUG_LOG("seek province_name[%s] for pid[%d] cid[%d] success",
                region_name.c_str(), pid, cid);
    } else {
        region_name = "";
        CDEBUG_LOG("seek province_name for pid[%d] cid [%d] fail", pid, cid);
    }
    return 0;
}

int set_prog_pic_size(
        advt_data_t& adv_data) {

    const MtSizeInfoDesc* mtid_size_info = PD()->get_mtid_size_info(adv_data.mt_id);
    if (mtid_size_info == NULL) {
        CWARNING_LOG("mt_id[%u] can not get mtid_size_info", adv_data.mt_id);
        return -1;
    }

    if (!mtid_size_info->has_width() || !mtid_size_info->has_height()) {
        CWARNING_LOG("mtid_size_info can not get width and height by mt_id[%u]", adv_data.mt_id);
        return -1;
    }

    adv_data.prog_pic_width = mtid_size_info->width();
    adv_data.prog_pic_height = mtid_size_info->height();
    CDEBUG_LOG("get width[%u] and height[%u] by mt_id[%u] for adv[%lu]",
            adv_data.prog_pic_width, adv_data.prog_pic_height, adv_data.mt_id, adv_data.idea_id);

    return 0;
}

int feed_hudong_degrade_big_pic_recover(advt_data_t& adv_data) {
    CDEBUG_LOG("make adv[%lu] back to hudong style", adv_data.idea_id);

    if (adv_data.hudong_degrade_mt_id != get_mt_from_etype(adv_data.is_program_download_mt, ANIMATION_PIC1) &&
            adv_data.hudong_degrade_mt_id != get_mt_from_etype(adv_data.is_program_download_mt, ANIMATION_PIC2) &&
            adv_data.hudong_degrade_mt_id != get_mt_from_etype(adv_data.is_program_download_mt, ANIMATION_PIC3)) {
        CWARNING_LOG("adv[%lu] degrade to big pic, but is not hudong style", adv_data.idea_id);
        return -1;
    }

    adv_data.mt_id = adv_data.hudong_degrade_mt_id;

    if (adv_data.pro_pic.size() != 1 || adv_data.pic_csid.size() != 1 || adv_data.pic_csid64.size() != 1) {
        CWARNING_LOG("adv[%lu] degrade to big pic, but pic vec size not equal 1", adv_data.idea_id);
        return -1;
    }

    adv_data.pro_pic.push_back(adv_data.pro_pic.back());
    adv_data.pic_csid.push_back(adv_data.pic_csid.back());
    adv_data.pic_csid64.push_back(csid_to_uint64(adv_data.pic_csid.back()));

    CDEBUG_LOG("adv[%lu] degrade big pic recover success", adv_data.idea_id);

    return 0;
}

void process_plugin(
        bsl::var::IVar& json_dict,
        advt_data_t& adv_data,
        bsl::ResourcePool* p_rp,
        uint32_t plug_id) {
    if (p_rp == NULL) {
        return;
    }
    switch (plug_id) {
        case VANGOGH:
            CDEBUG_LOG("adv[%lu] mt_id[%u] process VANGOGH plugin[%d]", \
                    adv_data.idea_id, adv_data.mt_id, plug_id);
            if (process_vangogh_style(json_dict, adv_data, p_rp) > 0) {
                CDEBUG_LOG("adv[%lu] process vangogh style plugin succeed, mt_id[%u]", \
                        adv_data.idea_id, adv_data.mt_id);
            }
           break;
        case ANIMATE:
            CDEBUG_LOG("adv[%lu] mt_id[%u] process ANIMATE plugin[%d]", \
                    adv_data.idea_id, adv_data.mt_id, plug_id);
            if (g_switches_on(advanced_style_plugin_by_thompson)) {
                if (process_animate_style_new(json_dict, adv_data, p_rp) > 0) {
                CDEBUG_LOG("adv[%lu] process animate style plugin new succeed, mt_id[%u]", \
                        adv_data.idea_id, adv_data.mt_id);
                } 
            } else {
                if (process_animate_style(json_dict, adv_data, p_rp) > 0) {
                CDEBUG_LOG("adv[%lu] process animate style plugin succeed, mt_id[%u]", \
                        adv_data.idea_id, adv_data.mt_id);
                }
            }
            break;
        case AI_INTERACTIVE:
            CDEBUG_LOG("adv[%lu] mt_id[%u] process ai_interactive plugin[%d]", \
                    adv_data.idea_id, adv_data.mt_id, plug_id);
            if (process_ai_interact_style(json_dict, adv_data, p_rp) > 0) {
                CDEBUG_LOG("adv[%lu] process ai_interactive style plugin succeed, mt_id[%u]", \
                        adv_data.idea_id, adv_data.mt_id);
                CDEBUG_LOG("adv[%lu] process ai_interactive style plugin succeed, mt_id[%u]", \
                        adv_data.idea_id, adv_data.mt_id);
            }
            break;
        default:
            CWARNING_LOG("plug_id[%u] is not supported yet", plug_id);
            break;
    }
}

int process_vangogh_style(
        bsl::var::IVar& json_dict,
        advt_data_t& adv_data,
        bsl::ResourcePool* p_rp) {
    if (p_rp == NULL) {
        return -1;
    }
    advanced_style_info style_info = adv_data.advanced_style;
    try {
        bsl::string advanced_mt_json = style_info.mt_json;
        bsl::var::GBKJsonDeserializer jd(*p_rp);
        bsl::var::IVar& advanced_json_dict = jd.deserialize(advanced_mt_json.c_str());
        if (advanced_json_dict["layout"].is_null() ||
                advanced_json_dict["data"].is_null()) {
            return -1;
        }
        json_dict["data"] = advanced_json_dict["data"];
        json_dict["layout"] = p_rp->create<bsl::var::String>(advanced_json_dict["layout"].c_str());
        if (!g_switches_on(fix_advanced_plus_newstyle)) {
            adv_data.mt_id = adv_data.advanced_mt_id;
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
    return 1;
}

int process_animate_style(
        bsl::var::IVar& json_dict,
        advt_data_t& adv_data,
        bsl::ResourcePool* p_rp) {
    if (p_rp == NULL) {
        return -1;
    }
    advanced_style_info style_info = adv_data.advanced_style;
    try {
        bsl::string advanced_mt_json = style_info.mt_json;
        bsl::var::GBKJsonDeserializer jd(*p_rp);
        bsl::var::IVar& advanced_json_dict = jd.deserialize(advanced_mt_json.c_str());
        if (g_switches_on(advanced_style_animate_new_format)) {
            if (advanced_json_dict["animateInfo"].is_null() ||
                    advanced_json_dict["pictures"].is_null()) {
                CDEBUG_LOG("advanced_mt_json is type wrong");
                return -1;
            }
        } else {
            if (advanced_json_dict["animateInfo"].is_null() ||
                    advanced_json_dict["origin_image"].is_null()) {
                CDEBUG_LOG("advanced_mt_json is type wrong");
                return -1;
            }
        }
        json_dict["animateInfo"] = advanced_json_dict["animateInfo"];
        if (g_switches_on(advanced_style_animate_filter_combine_style)) {
            // 过滤组件样式 
            if (adv_data.adrest_newstyle_list.size() != 0) {
                CDEBUG_LOG("adv[%lu] animate style filter by newstyle", adv_data.idea_id);
                return -1;
            }
        } else {
            CDEBUG_LOG("adv[%lu] animate style not filterd by newstyle or miniprogram in feedas", adv_data.idea_id);
        }
        if (g_switches_on(advanced_style_animate_new_format)) {
            bsl::var::Array& pic_array = p_rp->create<bsl::var::Array>();
            pic_array.clear();
            size_t adv_img_num = advanced_json_dict["pictures"].size();
            for (int pic_idx = 0; pic_idx != adv_img_num; ++pic_idx) {
                bsl::var::Dict& pic_dict = p_rp->create<bsl::var::Dict>();
                pic_dict.clear();
                pic_dict["image"] = p_rp->create<bsl::var::String>(advanced_json_dict["pictures"][pic_idx].c_str());
                CDEBUG_LOG("adv[%lu] advanced style animate picture [%d] add url success", adv_data.idea_id, pic_idx);
                pic_array[pic_idx] = p_rp->create<bsl::var::Dict>(pic_dict);
                CDEBUG_LOG("adv[%lu] advanced style animate picture [%d] add pic_dict success", adv_data.idea_id, pic_idx);
            }
            CDEBUG_LOG("adv[%lu] original first json pictures image[%s]", adv_data.idea_id, json_dict["pictures"][0]["image"].c_str());
            json_dict["pictures"] = p_rp->create<bsl::var::Array>(pic_array);
            CDEBUG_LOG("adv[%lu] advanced plguin process first json pictures image[%s]", adv_data.idea_id, json_dict["pictures"][0]["image"].c_str());
            CDEBUG_LOG("adv[%lu] advanced style animate process pictures success", adv_data.idea_id);
        } else {
            json_dict["origin_image"] = p_rp->create<bsl::var::String>(advanced_json_dict["origin_image"].c_str());
        }
        if (!g_switches_on(fix_advanced_plus_newstyle)) {
            adv_data.mt_id = adv_data.advanced_mt_id;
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
    return 1;
}

int process_ai_interact_style(
        bsl::var::IVar& json_dict,
        advt_data_t& adv_data,
        bsl::ResourcePool* p_rp) {
    if (p_rp == NULL) {
        return -1;
    }
    advanced_style_info style_info = adv_data.advanced_style;
    try {
        bsl::string advanced_mt_json = style_info.mt_json;
        bsl::var::GBKJsonDeserializer jd(*p_rp);
        bsl::var::IVar& advanced_json_dict = jd.deserialize(advanced_mt_json.c_str());
        // here to process json dict
        int judge_json_flag = is_advances_json_legal(advanced_json_dict, adv_data);
        if (judge_json_flag == -1) {
            return -1;
        } else {
            json_dict["video_interaction_url"] = p_rp->create<bsl::var::String>(advanced_json_dict["video_interaction_url"].c_str());
            CDEBUG_LOG("adv[%lu] ai interactive add video_interaction_url success", adv_data.idea_id);

            json_dict["video_interaction_duration"] = p_rp->create<bsl::var::Int32>(advanced_json_dict["video_interaction_duration"].to_int32());
            CDEBUG_LOG("adv[%lu] ai interactive add video_interaction_duration success", adv_data.idea_id);

            json_dict["video_interaction_id"] = p_rp->create<bsl::var::Int64>(advanced_json_dict["video_interaction_id"].to_int64());
            CDEBUG_LOG("adv[%lu] ai interactive add video_interaction_id success", adv_data.idea_id);

            json_dict["type"] = p_rp->create<bsl::var::String>(advanced_json_dict["type"].c_str());
            CDEBUG_LOG("adv[%lu] ai interactive add type success", adv_data.idea_id);

            bsl::var::Dict& policy_info = p_rp->create<bsl::var::Dict>();
            policy_info.clear();
            policy_info["similarity"] = p_rp->create<bsl::var::Double>(advanced_json_dict["policy_info"]["similarity"].to_double());
            policy_info["max_count"] = p_rp->create<bsl::var::Int32>(advanced_json_dict["policy_info"]["max_count"].to_int32());
            policy_info["recognition_type"] = p_rp->create<bsl::var::Int32>(advanced_json_dict["policy_info"]["recognition_type"].to_int32());
            json_dict["policy_info"] = p_rp->create<bsl::var::Dict>(policy_info);
            CDEBUG_LOG("adv[%lu] ai interactive add policy_info object success", adv_data.idea_id);

            bsl::var::Dict& gesture_info = p_rp->create<bsl::var::Dict>();
            gesture_info.clear();
            gesture_info["start_time"] = p_rp->create<bsl::var::Int32>(advanced_json_dict["gesture_info"]["start_time"].to_int32());
            gesture_info["end_time"] = p_rp->create<bsl::var::Int32>(advanced_json_dict["gesture_info"]["end_time"].to_int32());
            gesture_info["color"] = p_rp->create<bsl::var::String>(advanced_json_dict["gesture_info"]["color"].c_str());
            gesture_info["line_width"] = p_rp->create<bsl::var::Int32>(advanced_json_dict["gesture_info"]["line_width"].to_int32());
            gesture_info["points"] = p_rp->create<bsl::var::String>(advanced_json_dict["gesture_info"]["points"].c_str());
            gesture_info["board_color"] = p_rp->create<bsl::var::String>(advanced_json_dict["gesture_info"]["board_color"].c_str());
            gesture_info["board_alpha"] = p_rp->create<bsl::var::Double>(advanced_json_dict["gesture_info"]["board_alpha"].to_double());
            gesture_info["board_operate_color"] = p_rp->create<bsl::var::String>(advanced_json_dict["gesture_info"]["board_operate_color"].c_str());
            gesture_info["board_operate_alpha"] = p_rp->create<bsl::var::Double>(advanced_json_dict["gesture_info"]["board_operate_alpha"].to_double());
            json_dict["gesture_info"] = p_rp->create<bsl::var::Dict>(gesture_info);
            CDEBUG_LOG("adv[%lu] ai interactive add gesture_info object success", adv_data.idea_id);

            if (judge_json_flag == 1) {
                json_dict["videoid"] = p_rp->create<bsl::var::Int64>(advanced_json_dict["videoid"].to_int64());
                CDEBUG_LOG("adv[%lu] ai interactive add videoid success", adv_data.idea_id);

                json_dict["video_url"] = p_rp->create<bsl::var::String>(advanced_json_dict["video_url"].c_str());
                CDEBUG_LOG("adv[%lu] ai interactive add video_url success", adv_data.idea_id);

                json_dict["duration"] = p_rp->create<bsl::var::Int32>(advanced_json_dict["duration"].to_int32());
                CDEBUG_LOG("adv[%lu] ai interactive add duration success", adv_data.idea_id);

                json_dict["poster"] = p_rp->create<bsl::var::String>(advanced_json_dict["poster"].c_str());
                CDEBUG_LOG("adv[%lu] ai interactive add poster success", adv_data.idea_id);

                json_dict["video_target_rcv_url"] = p_rp->create<bsl::var::String>(advanced_json_dict["video_target_rcv_url"].c_str());
                CDEBUG_LOG("adv[%lu] ai interactive add video_target_rcv_url success", adv_data.idea_id);
            }
        }
        if (!g_switches_on(fix_advanced_plus_newstyle)) {
            adv_data.mt_id = adv_data.advanced_mt_id;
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
    return 1;
}

int is_advances_json_legal(
        bsl::var::IVar& advanced_json_dict,
        advt_data_t& adv_data) {
    if (advanced_json_dict["video_interaction_url"].is_null()) {
        CDEBUG_LOG("adv[%lu] advanced style json video_interaction_url missed", adv_data.idea_id);
        return -1;
    }
    if (advanced_json_dict["video_interaction_duration"].is_null()) {
        CDEBUG_LOG("adv[%lu] advanced style json video_interaction_duration missed", adv_data.idea_id);
        return -1;
    }
    if (advanced_json_dict["type"].is_null()) {
        CDEBUG_LOG("adv[%lu] advanced style json type missed", adv_data.idea_id);
        return -1;
    }
    if (advanced_json_dict["policy_info"].is_null()) {
        CDEBUG_LOG("adv[%lu] policy_info missed", adv_data.idea_id);
        return -1;
    }
    if (advanced_json_dict["policy_info"]["similarity"].is_null()) {
        CDEBUG_LOG("adv[%lu] policy_info similarity missed", adv_data.idea_id);
        return -1;
    }
    if (advanced_json_dict["policy_info"]["max_count"].is_null()) {
        CDEBUG_LOG("adv[%lu] policy_info max_count missed", adv_data.idea_id);
        return -1;
    }
    if (advanced_json_dict["policy_info"]["recognition_type"].is_null()) {
        CDEBUG_LOG("adv[%lu] policy_info recognition_type missed", adv_data.idea_id);
        return -1;
    }
    if (advanced_json_dict["gesture_info"].is_null()) {
        CDEBUG_LOG("adv[%lu] advanced style json gesture_info missed", adv_data.idea_id);
        return -1;
    }
    if (advanced_json_dict["gesture_info"]["start_time"].is_null()) {
        CDEBUG_LOG("adv[%lu] advanced style json gesture_info start_time missed", adv_data.idea_id);
        return -1;
    }
    if (advanced_json_dict["gesture_info"]["end_time"].is_null()) {
        CDEBUG_LOG("adv[%lu] advanced style json gesture_info end_time missed", adv_data.idea_id);
        return -1;
    }
    if (advanced_json_dict["gesture_info"]["color"].is_null()) {
        CDEBUG_LOG("adv[%lu] advanced style json gesture_info color missed", adv_data.idea_id);
        return -1;
    }
    if (advanced_json_dict["gesture_info"]["line_width"].is_null()) {
        CDEBUG_LOG("adv[%lu] advanced style json gesture_info line_width missed", adv_data.idea_id);
        return -1;
    }
    if (advanced_json_dict["gesture_info"]["points"].is_null()) {
        CDEBUG_LOG("adv[%lu] advanced style json gesture_info points missed", adv_data.idea_id);
        return -1;
    }
    if (advanced_json_dict["gesture_info"]["board_color"].is_null()) {
        CDEBUG_LOG("adv[%lu] advanced style json gesture_info board_color missed", adv_data.idea_id);
        return -1;
    }
    if (advanced_json_dict["gesture_info"]["board_alpha"].is_null()) {
        CDEBUG_LOG("adv[%lu] advanced style json gesture_info board_alpha missed", adv_data.idea_id);
        return -1;
    }
    if (advanced_json_dict["videoid"].is_null()) {
        CDEBUG_LOG("adv[%lu] advanced style json videoid missed", adv_data.idea_id);
        return -1;
    }
    if (advanced_json_dict["video_url"].is_null()) {
        CDEBUG_LOG("adv[%lu] advanced style json video_url missed", adv_data.idea_id);
        return -1;
    }
    if (advanced_json_dict["duration"].is_null()) {
        CDEBUG_LOG("adv[%lu] advanced style json duration missed", adv_data.idea_id);
        return -1;
    }
    if (advanced_json_dict["poster"].is_null()) {
        CDEBUG_LOG("adv[%lu] advanced style json poster missed", adv_data.idea_id);
        return -1;
    }
    if (advanced_json_dict["video_target_rcv_url"].is_null()) {
        CDEBUG_LOG("adv[%lu] advanced style json video_target_rcv_url missed", adv_data.idea_id);
        return -1;
    }
    CDEBUG_LOG("adv[%lu] advanced style type is [%s]", adv_data.idea_id, advanced_json_dict["type"].c_str());
    string json_type = advanced_json_dict["type"].c_str();
    if (json_type == "image") {
        CDEBUG_LOG("adv[%lu] advanced style is image", adv_data.idea_id);
        return 1;
    } else if (json_type == "video") {
        CDEBUG_LOG("adv[%lu] advanced style is video", adv_data.idea_id);
        return 2;
    } else {
        CDEBUG_LOG("adv[%lu] advanced style is unknow", adv_data.idea_id);
        return -1;
    }
    return -1;
}

// 纯随机动态浮层
int cal_all_random_time(
    int32_t duration,
    std::vector<int32_t>& time_result) {
    if (duration < 3) {
        CDEBUG_LOG("duration time [%d] is illegal", duration);
        return -1;
    }
    time_result.clear();
    // 计算所有可能的动作时机组合数
    int none_num = 1; // 不出任何动作
    int btn_enhan_num = cal_c_m_n(duration, 2); // 只有按钮&延迟增强
    int btn_enhan_pop_num = cal_c_m_n(duration, 3); // 有按钮&增强&浮层
    int pop_num = cal_c_m_n(duration, 1); // 只有浮层
    int total_num = none_num + btn_enhan_num + btn_enhan_pop_num + pop_num;
    if (btn_enhan_num <= 0 || btn_enhan_pop_num <= 0 || pop_num <= 0) {
        CDEBUG_LOG("duration time [%d] gen illegal btn_enhan_num [%d], " 
        "btn_enhan_pop_num [%d], pop_num[%d]", 
        duration, 
        btn_enhan_num, btn_enhan_pop_num, pop_num);
        return -1;
    }
    // 随机选择动作组合类型
    std::vector<int> select_section_idx_vec;
    select_section_idx_vec.clear();
    if (0 != gen_random_num_inrange(1, 0, total_num, select_section_idx_vec) 
    || select_section_idx_vec.size() != 1 || select_section_idx_vec[0] < 0 
    || select_section_idx_vec[0] >= total_num) {
        CDEBUG_LOG("duration time [%d] gen select_section_idx failed in range 0 and total_num [%d]", 
        duration, total_num);
        return -1;
    }
    int select_section_idx = select_section_idx_vec[0];
    CDEBUG_LOG("duration [%d], select_section_idx [%d], btn_enhan_num [%d], "
    "btn_enhan_pop_num [%d], pop_num [%d], total_num [%d]",
    duration, select_section_idx, btn_enhan_num, 
    btn_enhan_pop_num, pop_num, total_num);
    if (FLAGS_bda_test && duration == 15) {
        select_section_idx = total_num - 3; // cts测试用
    }
    if (select_section_idx >= 0 && select_section_idx < none_num) { // 选择 不出任何动作
        time_result.push_back(-1); // 按钮时机
        time_result.push_back(-1); // 延迟增强时机
        time_result.push_back(-1); // 浮层时机
    } else if (select_section_idx < (none_num + btn_enhan_num)) { //选择 只出按钮&延迟增强
        int action_num = 2; 
        std::vector<int32_t> random_time; 
        random_time.clear();
        if (0 == gen_random_num_inrange(action_num, 0, duration, random_time) 
        && random_time.size() == action_num 
        && random_time[0] >= 0 
        && random_time[0] < random_time[1]
        && random_time[1] < duration) {
            time_result.push_back(random_time[0]); // 按钮时机
            time_result.push_back(random_time[1]); // 延迟增强时机
            time_result.push_back(-1); // 浮层时机
            CDEBUG_LOG("duration time [%d] choose btn_enhan section, "
            "random gen btn_time [%d], enhan_time [%d] and pop_time -1", 
            duration, 
            random_time[0], random_time[1]);
        } else {
            CDEBUG_LOG("duration time [%d] choose btn_enhan section, "
            "random gen btn_time and enhan_time failed", 
            duration);
            return -1;
        } 
    } else if (select_section_idx < (none_num + btn_enhan_num + btn_enhan_pop_num)) {
        int action_num = 3;
        std::vector<int32_t> random_time;
        random_time.clear();
        if (0 == gen_random_num_inrange(action_num, 0, duration, random_time) 
        && random_time.size() == action_num
        && random_time[0] >= 0 
        && random_time[0] < random_time[1] 
        && random_time[1] < random_time[2] 
        && random_time[2] < duration) {
            time_result.push_back(random_time[0]); // 按钮时机
            time_result.push_back(random_time[1]); // 延迟增强时机
            time_result.push_back(random_time[2]); // 浮层时机
            CDEBUG_LOG("duration time [%d] choose btn_enhan_pop section, "
            "random gen btn_time [%d], enhan_time [%d] and pop_time [%d]", 
            duration, 
            random_time[0], random_time[1], random_time[2]);
        } else {
            CDEBUG_LOG("duration time [%d] choose btn_enhan_pop section, "
            "random gen btn_time, enhan_time and pop_time failed", duration);
            return -1;
        }
    } else { // 选择只有浮层
        int action_num = 1;
        std::vector<int32_t> random_time;
        random_time.clear();
        if (0 == gen_random_num_inrange(action_num, 0, duration, random_time)
        && random_time.size() == action_num
        && random_time[0] >= 0 
        && random_time[0] < duration) {
            time_result.push_back(-1); // 按钮时机
            time_result.push_back(-1); // 延迟增强时机
            time_result.push_back(random_time[0]); // 浮层时机
            CDEBUG_LOG("duration time [%d] choose pop section, "
            "random gen btn_time -1, enhan_time -1 and pop_time [%d]", 
            duration, 
            random_time[0]);
        } else {
            CDEBUG_LOG("duration time [%d] choose pop section, "
            "random gen pop time failed", duration);
            return -1;
        }
    }
    return 0;
}

int process_imageq_optimal(
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_rp,
        advt_data_t& adv_data) {
    CHECK_STAT(p_rp != NULL, -1, "p_rp is NULL");
    if (adv_data.dynamic_ad == 0) {
        CDEBUG_LOG("adv[%lu] does not need to optimal select image", adv_data.idea_id);
        return 0;
    }
    try {
        size_t image_json_size = json_dict["pictures"].size();
        size_t dynamic_image_size = 0;
        // content idea only have one recommend material and image is stored in url vec
        dynamic_image_size = adv_data.recommend_material_list.size();
        if (image_json_size > dynamic_image_size || dynamic_image_size == 0) {
            CDEBUG_LOG("adv[%lu] image_size[%u] is larger than dynamic image size[%zu]",\
                    adv_data.idea_id, image_json_size, dynamic_image_size);
            return -1;
        }
 
        mt_json_pictures_debug(json_dict["pictures"], "before imageq optimal select");
        bsl::var::Array& pic_array = p_rp->create<bsl::var::Array>();
        pic_array.clear();
        // content idea only have one recommend material with url vec
        const dynamic_material_info& dmi = adv_data.recommend_material_list[0];
        for (size_t pic_idx = 0; pic_idx < image_json_size && pic_idx < dynamic_image_size; pic_idx++) {
            bsl::var::Dict& pic_dict  = p_rp->create<bsl::var::Dict>();
            pic_dict.clear();
            pic_dict["image"] =
            p_rp->create<bsl::var::String>(
                    adv_data.recommend_material_list[pic_idx].url.c_str());
            pic_array[pic_idx] = p_rp->create<bsl::var::Dict>(pic_dict);
        }
        json_dict["pictures"] = p_rp->create<bsl::var::Array>(pic_array);
        mt_json_pictures_debug(json_dict["pictures"], "after imageq optimal select");
    } catch (const bsl::Exception &cre) {
        CWARNING_LOG("process_imageq_optimal bsl except msg:%s", cre.what());
        CWARNING_LOG("process_imageq_optimal bsl except stack:%s", cre.stack());
        return -1;
    } catch (const std::exception &cre) {
        CWARNING_LOG("std except msg:%s", cre.what());
        return -1;
    } catch (...) {
        CWARNING_LOG("other except");
        return -1;
    }
    return 1;
}

bool pic2video(
        advt_data_t* adv_data,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool) {

    CHECK_STAT(p_resource_pool != NULL, false, "p_resource_pool is NULL");
    std::string& video_url = adv_data->bes_mt_transform_candidate[0].urls[0];
    double bit_rate = adv_data->bes_mt_transform_candidate[0].bit_rate;
    uint32_t moov_size = adv_data->bes_mt_transform_candidate[0].moov_size;
    uint32_t duration = adv_data->bes_mt_transform_candidate[0].duration;
    uint64_t video_id = adv_data->bes_mt_transform_candidate[0].video_id;
    uint32_t mt_id = adv_data->bes_mt_transform_candidate[0].mt_id;

    json_dict["video_url"] = p_resource_pool->create<bsl::var::String>(video_url.c_str());
    if (mt_id == SB_WAP_BIG_PIC_VIDEO_STYLENO || mt_id == APP_DOWNLOAD_BIG_PIC_VIDEO_STYLENO) {
        json_dict["video_width"] = p_resource_pool->create<bsl::var::Int32>(1280);
        json_dict["video_height"] = p_resource_pool->create<bsl::var::Int32>(720);
    } else {
        json_dict["video_width"] = p_resource_pool->create<bsl::var::Int32>(720);
        json_dict["video_height"] = p_resource_pool->create<bsl::var::Int32>(1280);
    }

    if (!json_dict["reserved"].is_null()) {
        json_dict["reserved"]["bitRate"] = p_resource_pool->create<bsl::var::Double>(bit_rate);
        json_dict["reserved"]["moovSize"] = p_resource_pool->create<bsl::var::Int32>(moov_size);
        json_dict["reserved"]["videoid"] = p_resource_pool->create<bsl::var::Int64>(video_id);
    }
    json_dict["duration"] = p_resource_pool->create<bsl::var::Int32>(duration);
    json_dict["videoid"] = p_resource_pool->create<bsl::var::Int64>(video_id);

    json_dict["poster"] = p_resource_pool->create<bsl::var::String>(adv_data->url_from_json.c_str());
    json_dict["poster_id"] = p_resource_pool->create<bsl::var::Int64>(video_id);
    json_dict["video_poster_height"] = p_resource_pool->create<bsl::var::Int32>(adv_data->ad_pic_height);
    json_dict["video_poster_width"] = p_resource_pool->create<bsl::var::Int32>(adv_data->ad_pic_width);
    
    return true;
}

bool video_vertical_to_horizontal(
        advt_data_t* adv_data,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool) {

    CHECK_STAT(p_resource_pool != NULL, false, "p_resource_pool is NULL");
    std::string& video_url = adv_data->bes_mt_transform_candidate[0].urls[0];
    std::string& poster_url = adv_data->bes_mt_transform_candidate[0].urls[1];
    double bit_rate = adv_data->bes_mt_transform_candidate[0].bit_rate;
    uint32_t moov_size = adv_data->bes_mt_transform_candidate[0].moov_size;

    json_dict["video_url"] = p_resource_pool->create<bsl::var::String>(video_url.c_str());
    json_dict["poster"] = p_resource_pool->create<bsl::var::String>(poster_url.c_str());
    json_dict["video_width"] = p_resource_pool->create<bsl::var::Int32>(1280);
    json_dict["video_height"] = p_resource_pool->create<bsl::var::Int32>(720);
    json_dict["video_poster_width"] = p_resource_pool->create<bsl::var::Int32>(1140);
    json_dict["video_poster_height"] = p_resource_pool->create<bsl::var::Int32>(640);
    if (!json_dict["reserved"].is_null()) {
        json_dict["reserved"]["bitRate"] = p_resource_pool->create<bsl::var::Double>(bit_rate);
        json_dict["reserved"]["moovSize"] = p_resource_pool->create<bsl::var::Int32>(moov_size);
    }

    if (!json_dict["pictures"].is_null() && json_dict["pictures"].size() > 0 && 
            !json_dict["pictures"][0]["image"].is_null()) {
        CDEBUG_LOG("before image[%s]", json_dict["pictures"][0]["image"].c_str());
        json_dict["pictures"][0]["image"] = p_resource_pool->create<bsl::var::String>(poster_url.c_str());
        adv_data->ad_pic_width = 1140;
        adv_data->ad_pic_height = 640;
        CDEBUG_LOG("after image[%s]", json_dict["pictures"][0]["image"].c_str());
    }
    
    return true;
}

bool pic_v2h(
        advt_data_t* adv_data,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        const std::string& default_title,
        uint32_t pic_width = 1140,
        uint32_t pic_height = 640) {

    CHECK_STAT(p_resource_pool != NULL, false, "p_resource_pool is NULL");
    std::string& url = adv_data->bes_mt_transform_candidate[0].urls[0];

    if (!json_dict["pictures"].is_null() && json_dict["pictures"].size() > 0 && 
            !json_dict["pictures"][0]["image"].is_null()) {
        CDEBUG_LOG("before image[%s]", json_dict["pictures"][0]["image"].c_str());
        json_dict["pictures"][0]["image"] = p_resource_pool->create<bsl::var::String>(url.c_str());
        adv_data->ad_pic_width = pic_width;
        adv_data->ad_pic_height = pic_height;
        CDEBUG_LOG("after image[%s]", json_dict["pictures"][0]["image"].c_str());
    }

    // 开屏物料无title，转置成其他mt需要补默认title
    adv_data->title = default_title;
    json_dict["title"] = p_resource_pool->create<bsl::var::String>(default_title.c_str());
    CDEBUG_LOG("adv[%lu] title[%s]", adv_data->idea_id, json_dict["title"].c_str());

    return true;
}
 
int do_bes_mt_transform(
        im::remix::QueryContext *q_ctx,
        advt_data_t* adv_data,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        const StylePluginParams* params) {
    CHECK_WARNING_RETURN(q_ctx != NULL && p_resource_pool != NULL && adv_data != NULL);
    if (adv_data->bes_mt_transform_candidate.size() == 0) {
        return -1;
    }
    uint32_t target_mt_id = adv_data->bes_mt_transform_candidate[0].mt_id;

    // 修改mt_id为转置后的mt_id，因为物料中本身包含图片，不需要做其他改动
    if (g_switches_on(vertical_video2pic)) {
        if (TD(q_ctx).bes_mt_transform_type & BES_MT_VERTICAL_VIDEO_TO_PIC
                && target_mt_id == BES_OPEN_SCREEN
                && adv_data->mt_id == SB_ERECT_VIDEO_SYTLENO) {
            adv_data->mt_id = target_mt_id;
            adv_data->bes_mt_product_type = MT_PT_BES_VERTICAL_VIDEO_TO_PIC;
            CDEBUG_LOG("adv[%lu] video2pic mt_id[%u] bes_mt_product_type[%u]", adv_data->idea_id, adv_data->mt_id, adv_data->bes_mt_product_type);
            return 0;
        }

        if (TD(q_ctx).bes_mt_transform_type & BES_MT_VERTICAL_DOWNLOAD_VIDEO_TO_PIC
                && target_mt_id == BES_OPEN_SCREEN_DOWNLOAD
                && adv_data->mt_id == SB_ERECT_VIDEO_DOWNLOAD_STYLENO) {
            adv_data->mt_id = target_mt_id;
            adv_data->bes_mt_product_type = MT_PT_BES_VERTICAL_DOWNLOAD_VIDEO_TO_PIC;
            CDEBUG_LOG("adv[%lu] video2pic mt_id[%u] bes_mt_product_type[%u]", adv_data->idea_id, adv_data->mt_id, adv_data->bes_mt_product_type);
            return 0;
        }
    }

    if (g_switches_on(enable_pic2video) && adv_data->bes_mt_transform_candidate[0].urls.size() == 1) {
        if (TD(q_ctx).bes_mt_transform_type & BES_MT_LARGE_PIC_TO_VIDEO
                    && target_mt_id == SB_WAP_BIG_PIC_VIDEO_STYLENO
                    && pic2video(adv_data, json_dict, p_resource_pool)) {
            adv_data->mt_id = target_mt_id;
            adv_data->bes_mt_product_type = MT_PT_BES_LARGE_PIC_TO_VIDEO;
            CDEBUG_LOG("adv[%lu] p2v mt_id[%u] bes_mt_product_type[%u]", adv_data->idea_id, adv_data->mt_id, adv_data->bes_mt_product_type);
            return 0;
        } else if (TD(q_ctx).bes_mt_transform_type & BES_MT_LARGE_PIC_DOWNLOAD_TO_VIDEO
                    && target_mt_id == APP_DOWNLOAD_BIG_PIC_VIDEO_STYLENO
                    && pic2video(adv_data, json_dict, p_resource_pool)) {
            adv_data->mt_id = target_mt_id;
            adv_data->bes_mt_product_type = MT_PT_BES_LARGE_PIC_DOWNLOAD_TO_VIDEO;
            CDEBUG_LOG("adv[%lu] v2h mt_id[%u] bes_mt_product_type[%u]", adv_data->idea_id, adv_data->mt_id, adv_data->bes_mt_product_type);
            return 0;
        } else if (TD(q_ctx).bes_mt_transform_type & BES_MT_VERTICAL_PIC_TO_VIDEO
                    && target_mt_id == SB_ERECT_VIDEO_SYTLENO
                    && pic2video(adv_data, json_dict, p_resource_pool)) {
            adv_data->mt_id = target_mt_id;
            adv_data->bes_mt_product_type = MT_PT_BES_VERTICAL_PIC_TO_VIDEO;
            CDEBUG_LOG("adv[%lu] v2h mt_id[%u] bes_mt_product_type[%u]", adv_data->idea_id, adv_data->mt_id, adv_data->bes_mt_product_type);
            return 0;
        } else if (TD(q_ctx).bes_mt_transform_type & BES_MT_VERTICAL_PIC_DOWNLOAD_TO_VIDEO
                    && target_mt_id == SB_ERECT_VIDEO_DOWNLOAD_STYLENO
                    && pic2video(adv_data, json_dict, p_resource_pool)) {
            adv_data->mt_id = target_mt_id;
            adv_data->bes_mt_product_type = MT_PT_BES_VERTICAL_PIC_DOWNLOAD_TO_VIDEO;
            CDEBUG_LOG("adv[%lu] v2h mt_id[%u] bes_mt_product_type[%u]", adv_data->idea_id, adv_data->mt_id, adv_data->bes_mt_product_type);
            return 0;
        }
    }

    if (g_switches_on(video_vertical_to_horizontal) && adv_data->bes_mt_transform_candidate[0].urls.size() == 2) {
        if (TD(q_ctx).bes_mt_transform_type & BES_MT_VIDEO_VERTICAL_TO_HORIZONTAL 
                    && target_mt_id == SB_WAP_BIG_PIC_VIDEO_STYLENO 
                    && video_vertical_to_horizontal(adv_data, json_dict, p_resource_pool)) {
            adv_data->mt_id = target_mt_id;
            adv_data->bes_mt_product_type = MT_PT_BES_VIDEO_VERTICAL_TO_HORIZONTAL;
            CDEBUG_LOG("adv[%lu] v2h mt_id[%u] bes_mt_product_type[%u]", adv_data->idea_id, adv_data->mt_id, adv_data->bes_mt_product_type);
            return 0;
        } else if (TD(q_ctx).bes_mt_transform_type & BES_MT_VIDEO_DOWNLOAD_VERTICAL_TO_HORIZONTAL 
                    && target_mt_id == APP_DOWNLOAD_BIG_PIC_VIDEO_STYLENO
                    && video_vertical_to_horizontal(adv_data, json_dict, p_resource_pool)) {
            adv_data->mt_id = target_mt_id;
            adv_data->bes_mt_product_type = MT_PT_BES_VIDEO_DOWNLOAD_VERTICAL_TO_HORIZONTAL;
            CDEBUG_LOG("adv[%lu] v2h mt_id[%u] bes_mt_product_type[%u]", adv_data->idea_id, adv_data->mt_id, adv_data->bes_mt_product_type);
            return 0;
        }
    }

    if (g_switches_on(enable_pic_v2h) && adv_data->bes_mt_transform_candidate[0].urls.size() == 1) {
        const std::string& default_title = params->open_screen_default_title();
        if (TD(q_ctx).bes_mt_transform_type & BES_MT_PIC_V2H
                    && adv_data->mt_id == BES_OPEN_SCREEN 
                    && target_mt_id == SB_WAP_BIG_PIC_STYLENO 
                    && pic_v2h(adv_data, json_dict, p_resource_pool, default_title, TD(q_ctx).pic_v2h_width, TD(q_ctx).pic_v2h_height)) {
            adv_data->mt_id = target_mt_id;
            adv_data->bes_mt_product_type = MT_PT_BES_PIC_V2H;
            CDEBUG_LOG("adv[%lu] v2h mt_id[%u] bes_mt_product_type[%u]", adv_data->idea_id, adv_data->mt_id, adv_data->bes_mt_product_type);
            return 0;
        } else if (TD(q_ctx).bes_mt_transform_type & BES_MT_PIC_DOWNLOAD_V2H 
                    && adv_data->mt_id == BES_OPEN_SCREEN_DOWNLOAD
                    && target_mt_id == APP_DOWNLOAD_LARGE_PIC_STYLENO
                    && pic_v2h(adv_data, json_dict, p_resource_pool, default_title, TD(q_ctx).pic_v2h_width, TD(q_ctx).pic_v2h_height)) {
            adv_data->mt_id = target_mt_id;
            adv_data->bes_mt_product_type = MT_PT_BES_PIC_DOWNLOAD_V2H;
            CDEBUG_LOG("adv[%lu] v2h mt_id[%u] bes_mt_product_type[%u]", adv_data->idea_id, adv_data->mt_id, adv_data->bes_mt_product_type);
            return 0;
        }
    }

    if (g_switches_on(enable_bes_splice_open_screen)) {
        if ((TD(q_ctx).bes_mt_transform_type & BES_SPLICE_OPEN_SCREEN)
                || (TD(q_ctx).bes_mt_transform_type & BES_SPLICE_OPEN_SCREEN_DOWNLOAD)) {
            if (bes_replace_single_url(adv_data, json_dict, p_resource_pool)) {
                if (g_switches_on(bes_open_screen_size_adapt_v2) && !TD(q_ctx).skip_splice_open_screen) {
                    if (adv_data->ori_mt_id != 0 && adv_data->ori_mt_id != BES_OPEN_SCREEN && adv_data->ori_mt_id != BES_OPEN_SCREEN_DOWNLOAD) {
                        adv_data->bes_mt_product_type = MT_PT_SPLICE_OPEN_SCREEN;
                    }
                } else {
                    adv_data->bes_mt_product_type = MT_PT_SPLICE_OPEN_SCREEN;
                }
                CDEBUG_LOG("success do_bes_mt_transform from [%u] to [%u] and type[%u]",
                        adv_data->ori_mt_id, adv_data->mt_id, adv_data->bes_mt_product_type);
                if (adv_data->change_pic_size_need && (adv_data->bes_mt_transform_candidate.size() > 0)) {
                    adv_data->ad_pic_width = adv_data->bes_mt_transform_candidate[0].pic_width;
                    adv_data->ad_pic_height = adv_data->bes_mt_transform_candidate[0].pic_height;
                    CDEBUG_LOG("adv[%lu] pic_width[%u], pic_height[%u]",
                        adv_data->idea_id, adv_data->ad_pic_width, adv_data->ad_pic_height);
                    }
                }
                return 0;
            }
    }
    if (g_switches_on(bes_enable_banner_transform)) {
        if ((TD(q_ctx).bes_mt_transform_type & BES_MT_BANNER)
            || (TD(q_ctx).bes_mt_transform_type & BES_MT_BANNER_DOWNLOAD)) {
            if (bes_replace_single_url(adv_data, json_dict, p_resource_pool)) {
                adv_data->bes_mt_product_type = MT_PT_BES_BANNER_TRANSFORM;
                CDEBUG_LOG("feedas: success do_bes_mt_transform from [%u] to [%u] and type[%u]",
                    adv_data->ori_mt_id, adv_data->mt_id, adv_data->bes_mt_product_type);
                if (adv_data->change_pic_size_need && (adv_data->bes_mt_transform_candidate.size() > 0)) {
                    adv_data->ad_pic_width = adv_data->bes_mt_transform_candidate[0].pic_width;
                    adv_data->ad_pic_height = adv_data->bes_mt_transform_candidate[0].pic_height;
                    CDEBUG_LOG("feedas: adv[%lu] pic_width[%u], pic_height[%u]",
                        adv_data->idea_id, adv_data->ad_pic_width, adv_data->ad_pic_height);
                }
                return 0;
            }
        }
    }
    if ((TD(q_ctx).bes_mt_transform_type & (uint64_t)BES_MT_VIDEO_TO_LARGE)
            || (TD(q_ctx).bes_mt_transform_type & (uint64_t)BES_MT_VIDEO_TO_LARGE_DOWNLOAD)) {
        CDEBUG_LOG("do video_to_big adv[%lu] target_mt_id[%u]", adv_data->idea_id, target_mt_id);
        if (target_mt_id == SB_WAP_BIG_PIC_STYLENO && bes_trans_video_to_large(adv_data, json_dict)) {
            adv_data->bes_mt_product_type = MT_PT_TRANS_VIDEO_BIG_PIC;
            CDEBUG_LOG("success do_bes_mt_transform from [%u] to [%u]",
                    SB_WAP_BIG_PIC_VIDEO_STYLENO, SB_WAP_BIG_PIC_STYLENO);
            return 0;
        }
        if (target_mt_id == APP_DOWNLOAD_LARGE_PIC_STYLENO && bes_trans_video_to_large(adv_data, json_dict)) {
            adv_data->bes_mt_product_type = MT_PT_TRANS_VIDEO_BIG_PIC_DOWNLOAD;
            CDEBUG_LOG("success do_bes_mt_transform from [%u] to [%u]",
                    APP_DOWNLOAD_BIG_PIC_VIDEO_STYLENO, APP_DOWNLOAD_LARGE_PIC_STYLENO);
            return 0;
        }
        if (target_mt_id == SB_WAP_SINGLE_PIC_STYLENO && adv_data->mt_id == SB_WAP_MULTI_PIC_STYLENO) {
            if (select_one_pic(adv_data, json_dict, p_resource_pool, 0)) {
                adv_data->bes_mt_product_type = MT_PT_PIC3_TO_PIC1;
                CDEBUG_LOG("success do_bes_mt_transform from [%u] to [%u]",
                        SB_WAP_MULTI_PIC_STYLENO, SB_WAP_SINGLE_PIC_STYLENO);
                return 0;
            }
        }
    }
 
    if (g_switches_on(bes_vivo_mt_support)) {
        if (TD(q_ctx).bes_mt_transform_type == BES_MT_TRANS_FOR_VIVO) {
            CDEBUG_LOG("begin to replace pic url");
            if (bes_select_pic_for_vivo(adv_data, json_dict, p_resource_pool)) {
                adv_data->bes_mt_product_type = MT_PT_BES_TRANS_FOR_VIVO;
                CDEBUG_LOG("success do_bes_mt_transform from [%u] to [%u] and type[%u]",
                        adv_data->ori_mt_id, adv_data->mt_id, adv_data->bes_mt_product_type);
                if (g_switches_on(bes_pic_size_fix)) {
                    if (adv_data->change_pic_size_need && (adv_data->bes_mt_transform_candidate.size() > 0)) {
                        adv_data->ad_pic_width = adv_data->bes_mt_transform_candidate[0].pic_width;
                        adv_data->ad_pic_height = adv_data->bes_mt_transform_candidate[0].pic_height;
                        CDEBUG_LOG("pic_width[%u], pic_height[%u]",
                            adv_data->ad_pic_width, adv_data->ad_pic_height);
                    }
                }
                return 0;
            }
        }
    }
    if (g_switches_on(enable_bes_pc_trans) 
            && (TD(q_ctx).bes_mt_transform_type == BES_MT_TRANS_FOR_PC)) {
            if (adv_data->mt_id != BES_PC_INFORMATION_FLOW_BIG) {
                if (bes_select_pic_for_vivo(adv_data, json_dict, p_resource_pool)) {
                    adv_data->bes_mt_product_type = MT_PT_BES_TRANS_FOR_PC;
                    CDEBUG_LOG("success do_bes_mt_transform from [%u] to [%u] and type[%u]",
                        adv_data->ori_mt_id, adv_data->mt_id, adv_data->bes_mt_product_type);
                }
            } else {
                if (bes_replace_single_url(adv_data, json_dict, p_resource_pool)) {
                    adv_data->bes_mt_product_type = MT_PT_BES_TRANS_FOR_PC;
                    CDEBUG_LOG("success do_bes_mt_transform from [%u] to [%u] and type[%u]",
                        adv_data->ori_mt_id, adv_data->mt_id, adv_data->bes_mt_product_type);
                }
            }
            if (adv_data->change_pic_size_need && (adv_data->bes_mt_transform_candidate.size() > 0)) {
                        adv_data->ad_pic_width = adv_data->bes_mt_transform_candidate[0].pic_width;
                        adv_data->ad_pic_height = adv_data->bes_mt_transform_candidate[0].pic_height;
                        CDEBUG_LOG("pic_width[%u], pic_height[%u]",
                            adv_data->ad_pic_width, adv_data->ad_pic_height);
            }
            return 0;
    }
    if ((TD(q_ctx).bes_mt_transform_type & (uint64_t)BES_MT_TRANS_TO_VERTICAL_BIG)
            ||(TD(q_ctx).bes_mt_transform_type & (uint64_t)BES_MT_TRANS_DOWNLOAD_VERTICAL_BIG)) {
        //多图|小图|大图转竖版大图
        if (bes_trans_to_vertical_big_pic(adv_data, json_dict, p_resource_pool)) {
            adv_data->bes_mt_product_type = MT_PT_TRANS_TO_VERTICAL_BIG_PIC;
            CDEBUG_LOG("success do_bes_mt_transform vertical_big_pic from [%u] to [%u]", adv_data->ori_mt_id, adv_data->mt_id);
            if (adv_data->change_pic_size_need && (adv_data->bes_mt_transform_candidate.size() > 0)) {
                adv_data->ad_pic_width = adv_data->bes_mt_transform_candidate[0].pic_width;
                adv_data->ad_pic_height = adv_data->bes_mt_transform_candidate[0].pic_height;
                CDEBUG_LOG("bes_mt_transform_vertical_big_pic change size pic_width[%u], pic_height[%u]",
                        adv_data->ad_pic_width, adv_data->ad_pic_height);
            }
            return 0;
        }
    }
    if (target_mt_id == SB_WAP_SINGLE_PIC_STYLENO && adv_data->mt_id == SB_WAP_MULTI_PIC_STYLENO) {
        //3图转小图，3176->3177
        if (select_one_pic(adv_data, json_dict, p_resource_pool, 0)) {
            adv_data->bes_mt_product_type = MT_PT_PIC3_TO_PIC1;
            CDEBUG_LOG("success do_bes_mt_transform from [%u] to [%u]", SB_WAP_MULTI_PIC_STYLENO, SB_WAP_SINGLE_PIC_STYLENO);
            return 0;
        }
    }
    if (target_mt_id == SB_WAP_BIG_PIC_STYLENO && adv_data->mt_id == SB_WAP_MULTI_PIC_STYLENO) {
        //3图转大图，3176->16515
        if (bes_pic3_to_big_pic(adv_data, json_dict, p_resource_pool)) {
            adv_data->bes_mt_product_type = MT_PT_PIC3_TO_LARGE;
            CDEBUG_LOG("success do_bes_mt_transform from [%u] to [%u]", SB_WAP_MULTI_PIC_STYLENO, SB_WAP_BIG_PIC_STYLENO);
            return 0;
        }
    }
    if (target_mt_id == BES_BANNER && adv_data->mt_id == SB_WAP_MULTI_PIC_STYLENO) {
        //3图转banner，3176->16541
        if (bes_pic3_to_banner(adv_data, json_dict, p_resource_pool)) {
            adv_data->bes_mt_product_type = MT_PT_BES_PIC_BANNER_TRANSFER;
            CDEBUG_LOG("success do_bes_mt_transform from [%u] to [%u]", SB_WAP_MULTI_PIC_STYLENO, BES_BANNER);
            return 0;
        }
    }
    return 0;
}

bool bes_replace_single_url(
        advt_data_t* adv,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool) {
    try {
        if (adv->bes_mt_transform_candidate.size() == 0) {
            return false;
        }
        size_t urls_size = adv->bes_mt_transform_candidate[0].urls.size();
        if (urls_size == 0) {
            CDEBUG_LOG("adv[%lu] url_size is empty", adv->idea_id);
            return false;
        }
        mt_json_pictures_debug(json_dict["pictures"], "before replace");
        bsl::var::Array& new_pic_array = p_resource_pool->create<bsl::var::Array>();
        new_pic_array.clear();
        bsl::var::Dict& pic_dict = p_resource_pool->create<bsl::var::Dict>();
        pic_dict.clear();
        pic_dict["image"] = p_resource_pool->create<bsl::var::String>(
                adv->bes_mt_transform_candidate[0].urls[0].c_str());
        new_pic_array[0] = pic_dict;
        json_dict["pictures"] = new_pic_array;
        adv->mt_id = adv->bes_mt_transform_candidate[0].mt_id;
        CDEBUG_LOG("ideaid_id[%lu], ori_mt_id[%d], transfered to new mt_id[%d]",
                adv->idea_id, adv->ori_mt_id, adv->mt_id);
        mt_json_pictures_debug(json_dict["pictures"], "after replace");
    } catch (const bsl::Exception &cre) {
        CWARNING_LOG("bsl except msg:%s", cre.what());
        CWARNING_LOG("bsl except stack:%s", cre.stack());
        return false;
    } catch (const std::exception &cre) {
        CWARNING_LOG("std except msg:%s", cre.what());
        return false;
    } catch (...) {
        CWARNING_LOG("other except");
        return false;
    }
    return true;
}

bool bes_trans_video_to_large (
        advt_data_t* adv,
        bsl::var::IVar& json_dict) {
    try {
        del_json_key(json_dict, "duration");
        del_json_key(json_dict, "poster");
        del_json_key(json_dict, "video_url");
        del_json_key(json_dict, "videoid");
        if (adv->bes_mt_transform_candidate.size() == 0) {
            return false;
        }
        if (adv->bes_mt_transform_candidate[0].mt_id == SB_WAP_BIG_PIC_STYLENO) {
            del_json_key(json_dict, "midpage_url");
        }
        adv->mt_id = adv->bes_mt_transform_candidate[0].mt_id;
    } catch (const bsl::Exception &cre) {
        CWARNING_LOG("bsl except msg:%s", cre.what());
        CWARNING_LOG("bsl except stack:%s", cre.stack());
        return false;
    } catch (const std::exception &cre) {
        CWARNING_LOG("std except msg:%s", cre.what());
        return false;
    } catch (...) {
        CWARNING_LOG("other except");
        return false;
    }
    return true;
}

bool select_one_pic (
        advt_data_t* adv,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_rp,
        int pic_index) {
    try {
        CDEBUG_LOG("select pic [%d] for adv[%lu]", pic_index, adv->idea_id);
        bsl::var::Array& new_pic_array = p_rp->create<bsl::var::Array>();
        new_pic_array.clear();
        bsl::var::Dict& pic_dict = p_rp->create<bsl::var::Dict>();
        pic_dict.clear();

        if (json_dict["pictures"][pic_index]["image"].is_null()) {
            CWARNING_LOG("json dict picture is null");
            return false;
        }

        mt_json_pictures_debug(json_dict["pictures"], "before replace pic_3to1");

        adv->replace_image = json_dict["pictures"][pic_index]["image"].c_str();

        pic_dict["image"] = p_rp->create<bsl::var::String>(adv->replace_image.c_str());

        CDEBUG_LOG("replace the picture done!");

        new_pic_array[0] = pic_dict;
        json_dict["pictures"] = new_pic_array;

        mt_json_pictures_debug(json_dict["pictures"], "after replace pic_3to1");

        adv->mt_id = SB_WAP_SINGLE_PIC_STYLENO;
        CDEBUG_LOG("change mt_id done!");
    } catch (const bsl::Exception &cre) {
        CWARNING_LOG("bsl except msg:%s", cre.what());
        CWARNING_LOG("bsl except stack:%s", cre.stack());
        return false;
    } catch (const std::exception &cre) {
        CWARNING_LOG("std except msg:%s", cre.what());
        return false;
    } catch (...) {
        CWARNING_LOG("other except");
        return false;
    }

    return true;
}

bool bes_select_pic_for_vivo(
        advt_data_t* adv,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool) {
    try {
        if (adv->bes_mt_transform_candidate.size() == 0) {
            return false;
        }
        size_t pic_num = json_dict["pictures"].size();
        size_t urls_size = adv->bes_mt_transform_candidate[0].urls.size();
        if (pic_num == 0 || pic_num > urls_size) {
            CDEBUG_LOG("adv[%lu] image_size is larger than replace url_size", adv->idea_id);
            return false;
        }
        mt_json_pictures_debug(json_dict["pictures"], "before replace");
        bsl::var::Array& new_pic_array = p_resource_pool->create<bsl::var::Array>();
        new_pic_array.clear();
        for (size_t index = 0; index < pic_num; ++index) {
            bsl::var::Dict& pic_dict = p_resource_pool->create<bsl::var::Dict>();
            pic_dict.clear();
            pic_dict["image"] = p_resource_pool->create<bsl::var::String>(
                    adv->bes_mt_transform_candidate[0].urls[index].c_str());
            new_pic_array[index] = pic_dict;
        }
        json_dict["pictures"] = new_pic_array;
        adv->mt_id = adv->bes_mt_transform_candidate[0].mt_id;
        CDEBUG_LOG("ideaid_id[%lu], ori_mt_id[%d], transfered to new mt_id[%d]",
                adv->idea_id, adv->ori_mt_id, adv->mt_id);
        mt_json_pictures_debug(json_dict["pictures"], "after replace");
    } catch (const bsl::Exception &cre) {
        CWARNING_LOG("bsl except msg:%s", cre.what());
        CWARNING_LOG("bsl except stack:%s", cre.stack());
        return false;
    } catch (const std::exception &cre) {
        CWARNING_LOG("std except msg:%s", cre.what());
        return false;
    } catch (...) {
        CWARNING_LOG("other except");
        return false;
    }
    return true;
}

bool bes_trans_to_vertical_big_pic(
        advt_data_t* adv,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_rp) {
    try {
        CDEBUG_LOG("bes_trans_to_vertical_big_pic for adv[%lu]", adv->idea_id);
        bsl::var::Array& new_pic_array = p_rp->create<bsl::var::Array>();
        new_pic_array.clear();
        bsl::var::Dict& pic_dict = p_rp->create<bsl::var::Dict>();
        pic_dict.clear();

        mt_json_pictures_debug(json_dict["pictures"], "before replace bes trans to vertical big pic");

        // replace_image 在data_prepare阶段读取xbox词典读取
        if (!adv->bes_mt_transform_candidate[0].urls.empty()
                && !adv->bes_mt_transform_candidate[0].urls[0].empty()) {
            pic_dict["image"] = p_rp->create<bsl::var::String>(adv->bes_mt_transform_candidate[0].urls[0].c_str());
        } else {
            CDEBUG_LOG("material is empty or material_status is 0");
            return false;
        }

        CDEBUG_LOG("replace the picture done!");

        new_pic_array[0] = pic_dict;
        json_dict["pictures"] = new_pic_array;

        mt_json_pictures_debug(json_dict["pictures"], "after replace bes tran to vertical big pic");
        adv->mt_id = adv->bes_mt_transform_candidate[0].mt_id;
        CDEBUG_LOG("change mt_id done!");
    } catch (const bsl::Exception &cre) {
        CWARNING_LOG("bsl except msg:%s", cre.what());
        CWARNING_LOG("bsl except stack:%s", cre.stack());
        return false;
    } catch (const std::exception &cre) {
        CWARNING_LOG("std except msg:%s", cre.what());
        return false;
    } catch (...) {
        CWARNING_LOG("other except");
        return false;
    }
    return true;
}

bool bes_pic3_to_big_pic (
        advt_data_t* adv,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_rp) {
    try {
        CDEBUG_LOG("bes_pic3_to_big_pic for adv[%lu]", adv->idea_id);
        bsl::var::Array& new_pic_array = p_rp->create<bsl::var::Array>();
        new_pic_array.clear();
        bsl::var::Dict& pic_dict = p_rp->create<bsl::var::Dict>();
        pic_dict.clear();

        mt_json_pictures_debug(json_dict["pictures"], "before replace bes pic_3 to big");

        // replace_image 在data_prepare阶段读取xbox词典读取
        if (!adv->bes_mt_transform_candidate[0].urls.empty() &&
                !adv->bes_mt_transform_candidate[0].urls[0].empty()) {
            pic_dict["image"] = p_rp->create<bsl::var::String>(adv->bes_mt_transform_candidate[0].urls[0].c_str());
        } else {
            CDEBUG_LOG("material is empty or material_status is 0");
            return false;
        }

        CDEBUG_LOG("replace the picture done!");

        new_pic_array[0] = pic_dict;
        json_dict["pictures"] = new_pic_array;

        mt_json_pictures_debug(json_dict["pictures"], "after replace bes pic_3to big pic");

        adv->mt_id = SB_WAP_BIG_PIC_STYLENO;
        CDEBUG_LOG("change mt_id done!");
    } catch (const bsl::Exception &cre) {
        CWARNING_LOG("bsl except msg:%s", cre.what());
        CWARNING_LOG("bsl except stack:%s", cre.stack());
        return false;
    } catch (const std::exception &cre) {
        CWARNING_LOG("std except msg:%s", cre.what());
        return false;
    } catch (...) {
        CWARNING_LOG("other except");
        return false;
    }
    return true;
}

bool bes_pic3_to_banner(
        advt_data_t* adv,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool) {

    try {
        bsl::var::Array& new_pic_array = p_resource_pool->create<bsl::var::Array>();
        new_pic_array.clear();
        bsl::var::Dict& pic_dict = p_resource_pool->create<bsl::var::Dict>();
        pic_dict.clear();
        if (!adv->bes_mt_transform_candidate[0].urls.empty() &&
                !adv->bes_mt_transform_candidate[0].urls[0].empty()) {
            pic_dict["image"] = p_resource_pool->create<bsl::var::String>(adv->bes_mt_transform_candidate[0].urls[0].c_str());
        } else {
            CDEBUG_LOG("material is empty or material_status is 0");
            return false;
        }
        new_pic_array[0] = pic_dict;
        json_dict["pictures"] = new_pic_array;
        adv->mt_id = BES_BANNER;
        CDEBUG_LOG("ideaid_id[%lu], ori_mt_id[%d], transfered to new mt_id[%d]", adv->idea_id, adv->ori_mt_id, adv->mt_id);
    } catch (const bsl::Exception &cre) {
        CWARNING_LOG("bsl except msg:%s", cre.what());
        CWARNING_LOG("bsl except stack:%s", cre.stack());
        return false;
    } catch (const std::exception &cre) {
        CWARNING_LOG("std except msg:%s", cre.what());
        return false;
    } catch (...) {
        CWARNING_LOG("other except");
        return false;
    }

    return true;
}

bool do_openscreen_mt_transform(
        im::remix::QueryContext* q_ctx,
        advt_data_t* adv_data,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool) {
    CHECK_WARNING_RETURN(q_ctx != NULL && adv_data != NULL 
            && p_resource_pool != NULL && !json_dict.is_null());
    
    if (openscreen_replace_single_url(adv_data, json_dict, p_resource_pool)) {
        adv_data->ad_pic_width = adv_data->openscreen_mt_transform_candidate.pic_width;
        adv_data->ad_pic_height = adv_data->openscreen_mt_transform_candidate.pic_height;
        uint32_t ori_mt_id = adv_data->mt_id;
        adv_data->mt_id = adv_data->openscreen_mt_transform_candidate.mt_id;
        if (g_switches_on(topview_add_pic_mt) && TD(q_ctx).aspreq_data.is_topview_placeid) {
            adv_data->mt_id = ori_mt_id;
            CDEBUG_LOG("after do_openscreen_mt_transform, topview adv[%lu] keep origin mt_id[%u]",
                    adv_data->idea_id, adv_data->mt_id);
        }
        CDEBUG_LOG("adv[%lu] success do_openscreen_mt_transform from [%u] to [%u],size[%u][%u]",
            adv_data->idea_id, adv_data->ori_mt_id, adv_data->mt_id, 
            adv_data->ad_pic_width, adv_data->ad_pic_height);
    } else {
        adv_data->openscreen_mt_type = 0;
        return false;
    }
    return true;
}

bool openscreen_replace_single_url(
        advt_data_t* adv,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool) {
    try {
        uint32 openscreen_mt_type = adv->openscreen_mt_transform_candidate.openscreen_mt_type;
        if (openscreen_mt_type == OPENSCREEN_PIC_TYPE) {
            mt_json_pictures_debug(json_dict["pictures"], "before replace");
            bsl::var::Array& new_pic_array = p_resource_pool->create<bsl::var::Array>();
            new_pic_array.clear();
            bsl::var::Dict& pic_dict = p_resource_pool->create<bsl::var::Dict>();
            pic_dict.clear();
            pic_dict["image"] = p_resource_pool->create<bsl::var::String>(
                    adv->openscreen_mt_transform_candidate.pic_url.c_str());
            new_pic_array[0] = pic_dict;
            json_dict["pictures"] = new_pic_array;
            mt_json_pictures_debug(json_dict["pictures"], "after replace");
        } else if (openscreen_mt_type == OPENSCREEN_VIDEO_TYPE) {
            json_dict["video_url"] = p_resource_pool->create<bsl::var::String>(
                    adv->openscreen_mt_transform_candidate.video_url.c_str()); 
            json_dict["poster"] = p_resource_pool->create<bsl::var::String>(
                    adv->openscreen_mt_transform_candidate.pic_url.c_str());
            if(!is_mt_in_config(PD()->global_params_conf->all_video_mts(), adv->ori_mt_id)) {
                json_dict["duration"] = p_resource_pool->create<bsl::var::Int32>(OPENSCREEN_CONSTANT_DURATION);
                json_dict["videoid"] = p_resource_pool->create<bsl::var::Int32>(OPENSCREEN_CONSTANT_VIDEOID);
                json_dict.del("pictures");
            }
            CDEBUG_LOG("ideaid_id[%lu], after replace video_url [%s], poster [%s]", adv->idea_id,
                    json_dict["video_url"].c_str(), json_dict["poster"].c_str());
        } else {
            CWARNING_LOG("openscreen ideaid_id[%lu] mt transform failed!", adv->idea_id);
            return false;
        }
        adv->openscreen_mt_type = openscreen_mt_type;
        CDEBUG_LOG("ideaid_id[%lu], ori_mt_id[%d], transfered to new type",
                adv->idea_id, adv->ori_mt_id);
    } catch (const bsl::Exception &cre) {
        CWARNING_LOG("bsl except msg:%s", cre.what());
        CWARNING_LOG("bsl except stack:%s", cre.stack());
        return false;
    } catch (const std::exception &cre) {
        CWARNING_LOG("std except msg:%s", cre.what());
        return false;
    } catch (...) {
        CWARNING_LOG("other except");
        return false;
    }
    return true;
}

void mt_json_pictures_debug(
        bsl::var::IVar& pic_array,
        std::string debug_info) {
    std::string image_url;
    for (size_t pic_idx = 0; pic_idx < pic_array.size(); pic_idx++) {
        image_url += std::string(pic_array[pic_idx]["image"].c_str());
    }
    CDEBUG_LOG("%s: the image url[%s]", debug_info.c_str(), image_url.c_str());
}

void print_tit_t_log(
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_rp,
        advt_data_t& adv_data) {
    uint32_t tit_t = adv_data.tit_t;
    if (json_dict["reserved"].is_null()) {
        bsl::var::Dict& item_dict = p_rp->create<bsl::var::Dict>();
        item_dict["tit_t"] = p_rp->create<bsl::var::Int32>(tit_t);
        json_dict["reserved"] = p_rp->create<bsl::var::Dict>(item_dict);
    } else {
        json_dict["reserved"]["tit_t"] = p_rp->create<bsl::var::Int32>(tit_t);
    }
    CDEBUG_LOG("adv[%lu] json['tit_t']:[%d]", adv_data.idea_id, \
            json_dict["reserved"]["tit_t"].to_int32());
    if (g_switches_on(wuliao_strategy_ver)) {
        adv_data.wuliao_strategy_ver.appendf("#tit=%u", tit_t);
    }
}

void print_tit_id_log(
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_rp,
        advt_data_t& adv_data) {
    uint64_t tit_id = adv_data.tit_id;
    if (0 == tit_id) {
        return;
    }
    if (json_dict["reserved"].is_null()) {
        bsl::var::Dict& item_dict = p_rp->create<bsl::var::Dict>();
        item_dict["tit_id"] = p_rp->create<bsl::var::Int64>(tit_id);
        json_dict["reserved"] = p_rp->create<bsl::var::Dict>(item_dict);
    } else {
        json_dict["reserved"]["tit_id"] = p_rp->create<bsl::var::Int64>(tit_id);
    }
    CDEBUG_LOG("adv[%lu] json['tit_id']:[%d]", adv_data.idea_id, \
            json_dict["reserved"]["tit_id"].to_int64());
}
void print_smart_title_info_log(
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_rp,
        advt_data_t& adv_data) {
    uint64_t tit_id = adv_data.tit_id;
    if (0 == tit_id) {
        return;
    }
    std::string smart_title_info = adv_data.smart_title_info;
    if (smart_title_info.empty()) {
        return;
    }
    if (json_dict["reserved"].is_null()) {
        bsl::var::Dict& item_dict = p_rp->create<bsl::var::Dict>();
        item_dict["tit_info"] = p_rp->create<bsl::var::String>(smart_title_info.c_str());
        json_dict["reserved"] = p_rp->create<bsl::var::Dict>(item_dict);
    } else {
        json_dict["reserved"]["tit_info"] =
            p_rp->create<bsl::var::String>(smart_title_info.c_str());
    }
    CDEBUG_LOG("adv[%lu] json['tit_info']:[%s]", adv_data.idea_id, \
            json_dict["reserved"]["tit_info"].c_str());
}

int tieba_title_individuation(
        im::remix::QueryContext *q_ctx,
        advt_data_t& adv_data,
        std::string& ori_title,
        std::string& show_title) {
    ThreadData& td = TD(q_ctx);
    std::string forum_id = td.aspreq_data.tieba_info.forum_id;
    std::string forum_sec_dir = td.aspreq_data.tieba_info.forum_second_dir;
    std::string title_res = "";
    uint32_t max_length_of_title = 62;
    uint32_t length_of_wildcard = strlen(FEED_TIEBA_TITLE_WILDCARD);
    uint32_t len_of_ori = ori_title.length();

    CDEBUG_LOG("length of ori_title is [%u] and length_of_wildcard[%u]", len_of_ori, length_of_wildcard);

    show_title = ori_title.replace(ori_title.find(FEED_TIEBA_TITLE_WILDCARD), length_of_wildcard, FEED_TIEBA_TITLE_DEFAULT);
    CDEBUG_LOG("seek default title_pre_res[%s]", FEED_TIEBA_TITLE_DEFAULT);
    return 0;
}

extern char TIEBA_LONG_TITLE_REPLACE_DICT[];
int tieba_long_title_replace(
        im::remix::QueryContext *q_ctx,
        advt_data_t& adv_data,
        std::string& ori_title,
        std::string& show_title) {
    ThreadData& td = TD(q_ctx);
    uint64_t unit_id = adv_data.unit_id;
    uint32_t mt_id = adv_data.mt_id;
    uint32_t os_id = td.aspreq_data.os_id;
    std::string app_version = td.aspreq_data.tieba_info.app_version;
    std::string long_title_res = "";

    CDEBUG_LOG("%d,%lu,%d,%s", os_id, unit_id, mt_id, app_version.c_str());

    std::string app_control_version = PD()->global_params_conf->tieba_long_title_replace_version();
    bool is_version_right = false;

    int compare_version_res = 0;
    compare_version_res = compare_app_version_prefex(app_version.c_str(), app_control_version.c_str());
    if (compare_version_res == 1) {
        is_version_right = true;
    } else {
        return 0;
    }

    const feed::feedas::new_dict::z::TiebaLongTitleReplace::V* tieba_long_title_pre_res_ptr = NULL;
    if ((tieba_long_title_pre_res_ptr = TiebaLongTitleReplace::seek(unit_id)) != NULL) {
        CDEBUG_LOG("%d,%d,%d",os_id,mt_id,is_version_right);
        if (os_id == MOB_OS_ID_IPHONE && is_version_right) {
            std::string tieba_long_title_replace_mts = PD()->global_params_conf->tieba_long_title_replace_mts();
            if (is_mt_in_config(tieba_long_title_replace_mts, mt_id)) {
                long_title_res = tieba_long_title_pre_res_ptr->long_title().c_str();
                if (long_title_res != "") {
                    CDEBUG_LOG("%s,%s",adv_data.title.c_str(), long_title_res.c_str());
                    std::string ori_tieba_title = adv_data.title;
                    show_title = long_title_res;
                    CDEBUG_LOG("tieba_long_title_replace adv title from ori[%s] to show[%s]",ori_tieba_title.c_str(), adv_data.title.c_str());
                }
            }
        }
    }
    return 0;
}

extern char LBS_CONTAIN_DICT[];
int cibao_general_wildcard_replace(
        im::remix::QueryContext *q_ctx,
        advt_data_t& adv_data,
        std::string& ori_title,
        std::string& show_title) {
    ThreadData& td = TD(q_ctx);
    std::string raw_title = ori_title;
    std::string proc_title = ori_title;
    std::string wildcard;
    std::map<std::string, cibao_info_t>& cibao_wildcard_map = td.cibao_wildcard_map;

    // 对adv级通配符进行特殊处理:
    // 非实时位置触发的广告， #{行政区}和#{商圈} 使用默认词
    // 在最后本函数最后，再改回去，以便不影响其他广告。
    cibao_info_t business_area_item;
    cibao_info_t district_item;
    bool handle_wildcard_business_area = false;
    bool handle_wildcard_district = false;
    if (g_switches_on(area_wildcard_opt)) {
        // 非实时位置触发 
        if (!adv_data.is_realtime_location) {
            // 替换商圈
            if (WILDCARD_NEED_REPLACE(FEED_TITLE_BUSINESS_AREA_WILDCARD)) {
                business_area_item = cibao_wildcard_map[FEED_TITLE_BUSINESS_AREA_WILDCARD];
                cibao_info_t new_business_area_item = business_area_item;
                new_business_area_item.replace_words = FEED_TITLE_BUSINESS_AREA_DEFAULT;
                new_business_area_item.source = 3; // 用代码默认值，需置为3
                cibao_wildcard_map[FEED_TITLE_BUSINESS_AREA_WILDCARD] = new_business_area_item;
                handle_wildcard_business_area = true;
                CDEBUG_LOG("cibao_wildcard_map[FEED_TITLE_BUSINESS_AREA_WILDCARD] from[%s] change to[%s]",
                        business_area_item.replace_words.c_str(),
                        cibao_wildcard_map[FEED_TITLE_BUSINESS_AREA_WILDCARD].replace_words.c_str());
            }// 替换行政区
            if (WILDCARD_NEED_REPLACE(FEED_TITLE_DISTRICT_WILDCARD)) {
                district_item = cibao_wildcard_map[FEED_TITLE_DISTRICT_WILDCARD];
                cibao_info_t new_district_item = district_item;
                new_district_item.replace_words = FEED_TITLE_DISTRICT_DEFAULT;
                new_district_item.source = 3; // 用代码默认值，需置为3
                cibao_wildcard_map[FEED_TITLE_DISTRICT_WILDCARD] = new_district_item;
                handle_wildcard_district = true;
                CDEBUG_LOG("cibao_wildcard_map[FEED_TITLE_DISTRICT_WILDCARD] from[%s] change to[%s]",
                        district_item.replace_words.c_str(),
                        cibao_wildcard_map[FEED_TITLE_DISTRICT_WILDCARD].replace_words.c_str());
            }
        }
    }

    // 在替换标题之前对map中的LBS通配符进行匹配检测并清洗
    // 有地域
    if (WILDCARD_NEED_REPLACE(FEED_TITLE_REGION_WILDCARD)) {
        cibao_info_t region_cibao_item = cibao_wildcard_map[FEED_TITLE_REGION_WILDCARD];
        std::string region_replace_words = region_cibao_item.replace_words;
        // 有行政区
        if (WILDCARD_NEED_REPLACE(FEED_TITLE_DISTRICT_WILDCARD)) {
            cibao_info_t district_cibao_item = cibao_wildcard_map[FEED_TITLE_DISTRICT_WILDCARD];
            std::string district_replace_words = district_cibao_item.replace_words;
            // 行政区匹配地域
            if (LBSContainDict::seek(region_replace_words.c_str(), district_replace_words.c_str()) != NULL) {
                CDEBUG_LOG("region:%s, district:%s found in dict",
                           region_replace_words.c_str(),
                           district_replace_words.c_str());
                // 有商圈
                if (WILDCARD_NEED_REPLACE(FEED_TITLE_BUSINESS_AREA_WILDCARD)) {
                    cibao_info_t business_area_cibao_item = cibao_wildcard_map[FEED_TITLE_BUSINESS_AREA_WILDCARD];
                    std::string business_area_replace_words = business_area_cibao_item.replace_words;
                    // 商圈匹配行政区
                    if (LBSContainDict::seek(district_replace_words.c_str(), business_area_replace_words.c_str()) != NULL) {
                        CDEBUG_LOG("district:%s, business_area:%s found in dict",
                                   district_replace_words.c_str(),
                                   business_area_replace_words.c_str());
                    } else {
                        // 商圈不匹配行政区，删除商圈
                        CDEBUG_LOG("district:%s, business_area:%s not found in dict, clear business_area:%s",
                                   district_replace_words.c_str(),
                                   business_area_replace_words.c_str(),
                                   business_area_replace_words.c_str());
                        CLEAR_WILDCARD(FEED_TITLE_BUSINESS_AREA_WILDCARD);
                    }
                }
            } else {
                // 行政区不匹配地域，删除行政区
                CDEBUG_LOG("region:%s, district:%s not found in dict, clear district:%s",
                           region_replace_words.c_str(),
                           district_replace_words.c_str(),
                           district_replace_words.c_str());
                CLEAR_WILDCARD(FEED_TITLE_DISTRICT_WILDCARD);
                // 有商圈
                if (WILDCARD_NEED_REPLACE(FEED_TITLE_BUSINESS_AREA_WILDCARD)) {
                    cibao_info_t business_area_cibao_item = cibao_wildcard_map[FEED_TITLE_BUSINESS_AREA_WILDCARD];
                    std::string business_area_replace_words = business_area_cibao_item.replace_words;
                    // 商圈匹配地域
                    if (LBSContainDict::seek(region_replace_words.c_str(), business_area_replace_words.c_str()) != NULL) {
                        CDEBUG_LOG("region:%s, business_area:%s found in dict",
                                   region_replace_words.c_str(),
                                   business_area_replace_words.c_str());
                    }
                    else { // 商圈不匹配地域，删除商圈
                        CDEBUG_LOG("region:%s, business_area:%s not found in dict, clear business_area:%s",
                                   region_replace_words.c_str(),
                                   business_area_replace_words.c_str(),
                                   business_area_replace_words.c_str());
                        CLEAR_WILDCARD(FEED_TITLE_BUSINESS_AREA_WILDCARD);
                    }
                }
            }
        } else { // 没有行政区
            // 有商圈
            if (WILDCARD_NEED_REPLACE(FEED_TITLE_BUSINESS_AREA_WILDCARD)) {
                cibao_info_t business_area_cibao_item = cibao_wildcard_map[FEED_TITLE_BUSINESS_AREA_WILDCARD];
                std::string business_area_replace_words = business_area_cibao_item.replace_words;
                // 商圈匹配地域
                if (LBSContainDict::seek(region_replace_words.c_str(), business_area_replace_words.c_str()) != NULL) {
                    CDEBUG_LOG("region:%s, business_area:%s found in dict",
                               region_replace_words.c_str(),
                               business_area_replace_words.c_str());
                }
                else { // 商圈不匹配地域，删除商圈
                    CDEBUG_LOG("region:%s, business_area:%s not found in dict, clear business_area:%s",
                               region_replace_words.c_str(),
                               business_area_replace_words.c_str(),
                               business_area_replace_words.c_str());
                    CLEAR_WILDCARD(FEED_TITLE_BUSINESS_AREA_WILDCARD);
                }
            }
        }

    } else { // 没有地域
        if (WILDCARD_NEED_REPLACE(FEED_TITLE_DISTRICT_WILDCARD)) {
            cibao_info_t district_cibao_item = cibao_wildcard_map[FEED_TITLE_DISTRICT_WILDCARD];
            std::string district_replace_words = district_cibao_item.replace_words;
            if (WILDCARD_NEED_REPLACE(FEED_TITLE_BUSINESS_AREA_WILDCARD)) {
                cibao_info_t business_area_cibao_item = cibao_wildcard_map[FEED_TITLE_BUSINESS_AREA_WILDCARD];
                std::string business_area_replace_words = business_area_cibao_item.replace_words;
                // 商圈匹配行政区
                if (LBSContainDict::seek(district_replace_words.c_str(), business_area_replace_words.c_str()) != NULL) {
                    CDEBUG_LOG("district:%s, business_area:%s found in dict",
                               district_replace_words.c_str(),
                               business_area_replace_words.c_str());
                } else {
                    // 商圈不匹配行政区，删除商圈
                    CDEBUG_LOG("district:%s, business_area:%s not found in dict, clear business_area:%s",
                               district_replace_words.c_str(),
                               business_area_replace_words.c_str(),
                               business_area_replace_words.c_str());
                    CLEAR_WILDCARD(FEED_TITLE_BUSINESS_AREA_WILDCARD);
                }
            }
        }
    }

    // cibao
    std::vector<std::string> cibao_wildcard_list;
    std::string cibao_wildcard_conf = PD()->cibao_wildcard_conf->cibao_wildcard_list();
    boost::split(cibao_wildcard_list, cibao_wildcard_conf, boost::is_any_of(","));
    for (std::vector<std::string>::iterator it = cibao_wildcard_list.begin(); it != cibao_wildcard_list.end(); it++) {
        wildcard = *it;
        if (proc_title.find(wildcard) != std::string::npos) {
            std::string replace_words = "";
            uint32_t type_id = 0;
            uint32_t source = 0;
            if (cibao_wildcard_map.find(wildcard) != cibao_wildcard_map.end()) {
                cibao_info_t cibao_item = cibao_wildcard_map[wildcard];
                replace_words = cibao_item.replace_words;
                type_id = cibao_item.type_id;
                source = cibao_item.source;
            }
            if (td.is_need_remove_title_wildcard) {
                CDEBUG_LOG("adv[%lu] cibao wildcard[%s] ori_replace_words[%s]",
                        adv_data.idea_id, wildcard.c_str(), replace_words.c_str());
                replace_words = "";
            }
            std::string ori_title = proc_title;
            std::size_t pos = proc_title.find(wildcard);
            std::string out_title;
            while (pos != std::string::npos) {
                out_title += proc_title.substr(0, pos) + replace_words;
                proc_title = proc_title.substr(pos + wildcard.length());
                pos = proc_title.find(wildcard);
            }
            out_title += proc_title;
            proc_title = out_title;
            adv_data.wctrl = "1";
            adv_data.cibao_info.appendf("%u_%u_%s|", type_id, source, replace_words.c_str());
            CDEBUG_LOG("adv[%lu] cibao wildcard[%s] replace_words[%s] type_id[%u] source[%u] : proc_title from [%s] to [%s]",
                    adv_data.idea_id, wildcard.c_str(), replace_words.c_str(), type_id, source, ori_title.c_str(),
                    proc_title.c_str());
        }
    }

    // aod
    std::map<std::string, std::string>& aod_cibao_wildcard_map = td.aod_cibao_wildcard_map;
    std::string aod_wildcard;
    std::vector<std::string> aod_cibao_wildcard_list;
    std::string aod_cibao_wildcard_list_conf = PD()->cibao_wildcard_conf->aod_cibao_wildcard_list();
    boost::split(aod_cibao_wildcard_list, aod_cibao_wildcard_list_conf, boost::is_any_of(","));
    for (std::vector<std::string>::iterator it = aod_cibao_wildcard_list.begin();
            it != aod_cibao_wildcard_list.end(); ++it) {
        aod_wildcard = *it;
        if (proc_title.find(aod_wildcard) != std::string::npos) {
            std::string replace_word = "";
            if (aod_cibao_wildcard_map.find(aod_wildcard) != aod_cibao_wildcard_map.end()) {
                replace_word = aod_cibao_wildcard_map[aod_wildcard];
            }
            if (td.is_need_remove_title_wildcard) {
                CDEBUG_LOG("adv[%lu] aod cibao wildcard[%s] ori_replace_word[%s]",
                        adv_data.idea_id, aod_wildcard.c_str(), replace_word.c_str());
                replace_word = "";
            }
            std::string ori_title = proc_title;
            std::size_t pos = proc_title.find(aod_wildcard);
            std::string out_title;
            while (pos != std::string::npos) {
                out_title += proc_title.substr(0, pos) + replace_word;
                proc_title = proc_title.substr(pos + aod_wildcard.length());
                pos = proc_title.find(aod_wildcard);
            }
            out_title += proc_title;
            proc_title = out_title;
            adv_data.wctrl = "1";
            CDEBUG_LOG("adv[%lu] aod cibao wildcard[%s] replace_word[%s] : proc_title from [%s] to [%s]",
                    adv_data.idea_id, aod_wildcard.c_str(), replace_word.c_str(),
                    ori_title.c_str(), proc_title.c_str());
        }
    }

    show_title = proc_title;

    if (raw_title != show_title) {
        adv_data.wctrl = "1";
        CDEBUG_LOG("wildcard in title is replaced");
    }

    // 替换之后将adv级特殊逻辑复原
    if (g_switches_on(area_wildcard_opt)) {
        // 如果前面执行了替换逻辑
        if (handle_wildcard_business_area) {
            cibao_wildcard_map[FEED_TITLE_BUSINESS_AREA_WILDCARD] = business_area_item;
            CDEBUG_LOG("cibao_wild_map recover, cibao_wildcard_map[FEED_TITLE_BUSINESS_AREA_WILDCARD] = [%s]",
                    cibao_wildcard_map[FEED_TITLE_BUSINESS_AREA_WILDCARD].replace_words.c_str());
        }
        if (handle_wildcard_district) {
            cibao_wildcard_map[FEED_TITLE_DISTRICT_WILDCARD] = district_item;
            CDEBUG_LOG("cibao_wild_map recover, cibao_wildcard_map[FEED_TITLE_DISTRICT_WILDCARD] = [%s]",
                    cibao_wildcard_map[FEED_TITLE_DISTRICT_WILDCARD].replace_words.c_str());
        }
    }

    return 0;
}

int appsid_tu_title_trunc(
        im::remix::QueryContext *q_ctx,
        advt_data_t& adv_data,
        std::string& show_title) {
    CHECK_STAT(q_ctx != NULL, -1, "invalid q_ctx");
    CHECK_STAT(show_title.length() != 0, -1, "invalid show_title");

    ThreadData& td = TD(q_ctx);
    const char* app_sid = td.aspreq_data.chargelog[0].app_sid;
    const char* tu = td.aspreq_data.chargelog[0].tu;
    //判断appsid及tu是否为空或与默认值相等
    if (app_sid == NULL || tu == NULL || app_sid[0] == '\0' || tu[0] == '\0') {
        CDEBUG_LOG("In appsid tu title truncate (PostProcessModule) app_sid invalid or tu invalid");
        return -1;
    }

    uint32_t trunc_bottom_tmp = td.title_trunc_bottom_num;
    uint32_t trunc_top_tmp = td.title_trunc_top_num;
    //上下限异常
    if (trunc_bottom_tmp == 0 && trunc_top_tmp == 0) {
        CDEBUG_LOG("In appsid tu title truncate (PostProcessModule) trunc_top_num and trunc_bottom_num invalid");
        return -1;
    } else {
        //上下限正常
        std::string show_title_trunc;
        show_title_trunc = gbk_str_trunc(show_title, trunc_top_tmp, 3);
        if (show_title_trunc.empty()) {
            CDEBUG_LOG("In appsid tu title truncate (PostProcessModule) show_title_trunc empty!");
            return -1;
        }
        CDEBUG_LOG("FOUND: in appsid tu title truncate (PostProcessModule): "
                         "adv_title is [%s] adv_title_trunc is [%s]",
                         show_title.c_str(), show_title_trunc.c_str());
        show_title = show_title_trunc;
    }
    return 0;
}

extern size_t pic3_select_order_bitmask[];
extern char PIC3_SELECT_ORDER_DICT[];
extern char PIC3_SELECT_ORDER_URL_DICT[];
int build_sb_wap_json(
        im::remix::QueryContext *q_ctx,
        advt_data_t& adv_data,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_rp,
        int mt_id) {
    CHECK_WARNING_RETURN(q_ctx != NULL && p_rp != NULL);

    json_dict["mt"] = p_rp->create<bsl::var::Int32>(mt_id);
    if (!json_dict["brand"].is_null()) {
        json_dict["user_name"] = p_rp->create<bsl::var::String>(json_dict["brand"].c_str());
        json_dict.del("brand");
    }
    json_dict["user_icon"] = p_rp->create<bsl::var::String>("");

    if (g_switches_on(enable_ugc_personality_exp) && !adv_data.brand.empty() && !adv_data.portrait_exp.empty()) {
        CDEBUG_LOG("adv[%lu] get brand[%s] and portrait[%s]", 
                adv_data.idea_id, adv_data.brand.c_str(), adv_data.portrait_exp.c_str());
        if (!adv_data.username_exp.empty()) {
            json_dict["user_name"] = p_rp->create<bsl::var::String>(adv_data.username_exp.c_str());
            CDEBUG_LOG("adv[%lu] set username in json", 
                    adv_data.idea_id);
        } else {
            json_dict["user_name"] = p_rp->create<bsl::var::String>(adv_data.brand.c_str());
            
        }
        json_dict["user_icon"] = p_rp->create<bsl::var::String>(adv_data.portrait_exp.c_str());
        json_dict["user_portrait"] = p_rp->create<bsl::var::String>(adv_data.portrait_exp.c_str());
        CDEBUG_LOG("user[%u] unit[%lu] adv[%lu] replace brand and portrait in json", 
                adv_data.user_id, adv_data.unit_id, adv_data.idea_id);
    } else {
        CDEBUG_LOG("user[%u] unit[%lu] adv[%lu] keep brand and portrait in json", 
                adv_data.user_id, adv_data.unit_id, adv_data.idea_id);
    }

    bool skip_parse_pictures = false;
    if (g_switches_on(enable_reward_browse_mt) && adv_data.mt_id == REWARD_BROWSE_DOWNLOAD) {
        skip_parse_pictures = true;
        CDEBUG_LOG("src_id[%u] adv[%lu] mt_id[%lu] ad_type[%d] skip_parse_pictures[%u] no need pictures",
                        TD(q_ctx).aspreq_data.src_id[0], adv_data.idea_id, adv_data.mt_id, adv_data.ad_type, skip_parse_pictures);
    }

    //物料合法性校验
    if (json_dict.get("pictures").is_null() ||
            json_dict["pictures"].size() == 0) {
        if (!skip_parse_pictures) {
            adv_data.is_json_invalid = true;
            CWARNING_LOG("invalid json, adv[%lu] mt_id[%u] ad_type[%d]",
                    adv_data.idea_id, adv_data.mt_id, adv_data.ad_type);
        }
    }

    //pictures字段处理
    if (!json_dict["pictures"].is_null()) {
        bsl::var::Array& pic_array = p_rp->create<bsl::var::Array>();
        pic_array.clear();
        const feed::feedas::new_dict::z::Pic3SelectOrderDict::V* select_order_dict_ptr = NULL;
        int32_t hit_select_order_dict = 0;
        size_t pic3_pic_order = 0;
        int src_id = TD(q_ctx).aspreq_data.src_id[0];

        if (g_switches_on(pic3_select_best_order_show) ? adv_data.idea_open_flag & PIC3_SELECT_OPEN : 1) {
            CDEBUG_LOG("the ideaid[%lu] execute pic3 select", adv_data.idea_id);
            const MtStrategyDesc* mt_strategy_desc = PD()->get_mt_strategy_desc("pic3_select_best_order");
            if (mt_strategy_desc
                    && is_src_in_config(mt_strategy_desc->src_id_list(), src_id)
                    && is_mt_in_config(mt_strategy_desc->mt_id_list(), mt_id)) {
                if (g_switches_on(pic3_select_best_order_url)) {
                    uint64_t pic1_url_sign = get_url_sign_fs64((char*)json_dict["pictures"][0]["image"].c_str());
                    uint64_t pic2_url_sign = get_url_sign_fs64((char*)json_dict["pictures"][1]["image"].c_str());
                    uint64_t pic3_url_sign = get_url_sign_fs64((char*)json_dict["pictures"][2]["image"].c_str());
                    CDEBUG_LOG("the ideaid[%lu] pic sign is: pic1_url_sign[%lu], pic2_url_sign[%lu], pic3_url_sign[%lu]",
                            adv_data.idea_id, pic1_url_sign, pic2_url_sign, pic3_url_sign);
                    const feed::feedas::new_dict::z::Pic3SelectOrderUrlDict::V* select_order_dict_ptr = NULL;
                    if ((select_order_dict_ptr = Pic3SelectOrderUrlDict::seek(pic1_url_sign, pic2_url_sign, pic3_url_sign)) != NULL) {
                        CDEBUG_LOG("the ideaid[%lu] hit 3PicSelectOrderDict, pic1_url_sign[%lu], pic2_url_sign[%lu], pic3_url_sign[%lu]",
                                adv_data.idea_id, pic1_url_sign, pic2_url_sign, pic3_url_sign);
                        hit_select_order_dict = 1;
                        if (select_order_dict_ptr->convergence()) {
                            pic3_pic_order = select_order_dict_ptr->best_idx_fix_value();
                            CDEBUG_LOG("the ideaid[%lu] 3pic select best order has convergenced and best order is [%#x]",
                                    adv_data.idea_id, pic3_pic_order);
                        } else {
                            pic3_pic_order = pic3_select_order_array[get_random_index(6)];
                            CDEBUG_LOG("the ideaid[%lu] 3pic select best order hasn't convergenced and random order is[%#x]",
                                    adv_data.idea_id, pic3_pic_order);
                        }
                        adv_data.pic3_best_order = pic3_pic_order;
                    }
                } else {
                    if ((select_order_dict_ptr = Pic3SelectOrderDict::seek(adv_data.idea_id)) != NULL) {
                        CDEBUG_LOG("the ideaid[%lu] hit 3PicSelectOrderDict", adv_data.idea_id);
                        hit_select_order_dict = 1;
                        if (select_order_dict_ptr->convergence()) {
                            pic3_pic_order = select_order_dict_ptr->best_idx_fix_value();
                            CDEBUG_LOG("the ideaid[%lu] 3pic select best order has convergenced and best order is [%#x]",
                                    adv_data.idea_id, pic3_pic_order);
                        } else {
                            pic3_pic_order = pic3_select_order_array[get_random_index(6)];
                            CDEBUG_LOG("the ideaid[%lu] 3pic select best order hasn't convergenced and random order is[%#x]",
                                    adv_data.idea_id, pic3_pic_order);
                        }
                        adv_data.pic3_best_order = pic3_pic_order;
                    }
                }
            }
        }
        for (size_t pic_idx = 0; pic_idx < json_dict["pictures"].size(); pic_idx++) {
            if (json_dict["pictures"][pic_idx]["image"].is_null()) {
                CDEBUG_LOG("adv[%lu] pictures index[%d] image is null",
                        adv_data.idea_id, (int)pic_idx);
                return -1;
            }
            bsl::var::Dict& pic_dict  = p_rp->create<bsl::var::Dict>();
            pic_dict.clear();
            pic_dict["url"] = p_rp->create<bsl::var::String>(
                    json_dict["pictures"][pic_idx]["image"].c_str());
            if (g_switches_on(handle_imagemd5) && !json_dict["pictures"][pic_idx]["imageMd5"].is_null()) {
                pic_dict["imageMd5"] = p_rp->create<bsl::var::String>(
                        json_dict["pictures"][pic_idx]["imageMd5"].c_str());
                CDEBUG_LOG("transform imageMd5[%s] to item success",
                        json_dict["pictures"][pic_idx]["imageMd5"].c_str());
            }
            if (g_switches_on(get_pic_size_from_feedbs_res)) {
                if (adv_data.ad_pic_width != 0
                        && adv_data.ad_pic_height != 0) {
                    pic_dict["width"] = p_rp->create<bsl::var::Int32>(adv_data.ad_pic_width);
                    pic_dict["height"] = p_rp->create<bsl::var::Int32>(adv_data.ad_pic_height);
                    CDEBUG_LOG("set width, height by [%u][%u]",
                            adv_data.ad_pic_width, adv_data.ad_pic_height);
                } else {
                    pic_dict["width"] = p_rp->create<bsl::var::Int32>(370);
                    pic_dict["height"] = p_rp->create<bsl::var::Int32>(245);
                    CDEBUG_LOG("no size_info from feedbs_res, width[%u], height[%u], use default value",
                            adv_data.ad_pic_width, adv_data.ad_pic_height);
                }
            } else {
                pic_dict["width"] = p_rp->create<bsl::var::Int32>(370);
                pic_dict["height"] = p_rp->create<bsl::var::Int32>(245);
            }
            //is is_prog_adv, no need do this
            if (adv_data.is_program_idea && g_switches_on(prog_set_pic_size)) {
                pic_dict["width"] = p_rp->create<bsl::var::Int32>(adv_data.prog_pic_width);
                pic_dict["height"] = p_rp->create<bsl::var::Int32>(adv_data.prog_pic_height);
                CDEBUG_LOG("program adv[%lu] add pic size", adv_data.idea_id);
            }
            if (g_switches_on(feed_transform_vertiacl_video) &&
                    adv_data.mt_product_type == MT_PT_TRANS_TO_VERTICAL_VIDEO) {
                pic_dict["width"] = p_rp->create<bsl::var::Int32>(720);
                pic_dict["height"] = p_rp->create<bsl::var::Int32>(1280);
                CDEBUG_LOG("adv[%lu] is rewrite size to vertical video",
                        adv_data.idea_id);
            }
            if (g_switches_on(feed_transform_vertiacl_video_fix) &&
                    adv_data.mt_product_type == MT_PT_TRANS_TO_VERTICAL_VIDEO
                    && !json_dict["poster"].is_null()) {
                pic_dict["url"] = p_rp->create<bsl::var::String>(json_dict["poster"].c_str());
                CDEBUG_LOG("adv[%lu] is rewrite pictures to vertical video fix",
                        adv_data.idea_id);
            }
            if (g_switches_on(trans_to_vertiacl_video_with_mt_no_change) &&
                    adv_data.mt_product_type == MT_PT_TRANS_TO_VERTICAL_VIDEO
                    && !json_dict["poster"].is_null()) {
                pic_dict["width"] = p_rp->create<bsl::var::Int32>(720);
                pic_dict["height"] = p_rp->create<bsl::var::Int32>(1280);
                pic_dict["url"] = p_rp->create<bsl::var::String>(json_dict["poster"].c_str());
                CDEBUG_LOG("adv[%lu] is rewrite pictures, width and height with mt no change",
                        adv_data.idea_id);
            }
            if (hit_select_order_dict) {
                size_t bitmask = pic3_select_order_bitmask[pic_idx];
                size_t idx_fix_shift = (2 - pic_idx) * PIC3_SELECT_ORDER_SHIFT_BASE;
                size_t idx_fix_value = (pic3_pic_order & bitmask) >> idx_fix_shift;
                size_t fixed_pic_idx = (pic_idx + idx_fix_value) % 3;
                CDEBUG_LOG("the ideaid[%lu] pic3 select best order ori idx is [%u], fix idx is [%u]",
                        adv_data.idea_id, pic_idx, fixed_pic_idx);
                pic_array[fixed_pic_idx] = p_rp->create<bsl::var::Dict>(pic_dict);
            } else {
                pic_array[pic_idx] = p_rp->create<bsl::var::Dict>(pic_dict);
                CDEBUG_LOG("adv[%lu] does not change order", adv_data.idea_id);
            }
        }
        json_dict["item"] = p_rp->create<bsl::var::Array>(pic_array);
        json_dict.del("pictures");
    }

    return 0;
}

int sb_comm_proc(
        im::remix::QueryContext *q_ctx,
        advt_data_t& adv_data,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool) {

    CHECK_WARNING_RETURN(q_ctx != NULL && p_resource_pool != NULL);
    CHECK_FUNC(build_sb_wap_json(q_ctx, adv_data, json_dict, p_resource_pool, adv_data.mt_id),
            -1, "adv[%lu] prepare material fail", adv_data.idea_id);
    return 0;
}

int video_proc(
        im::remix::QueryContext *q_ctx,
        advt_data_t& adv_data,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool) {

    CHECK_WARNING_RETURN(q_ctx != NULL && p_resource_pool != NULL);
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;

    if (adv_data.bid_type == CPC_BID_TYPE || adv_data.bid_type == CPM_BID_TYPE ||
            adv_data.bid_type == OCPC_BID_TYPE || adv_data.bid_type == OCPC_CLICK_BID_TYPE) {
        json_dict["video_target_rcv_url"] = p_resource_pool->create<bsl::var::String>(adv_data.target_url);
    }
    bool is_need_replace_url = true;
    if (g_switches_on(video_lp_charge_mts)) {
        std::string video_lp_charge_mts = PD()->global_params_conf->video_lp_charge_mts();
        if (aspreq_data.video_lp_charge_flag &&
                is_mt_in_config(video_lp_charge_mts, adv_data.mt_id)) {
            is_need_replace_url = false;
            json_dict["video_lp_charge_flag"] = p_resource_pool->create<bsl::var::Int32>(1);
            CDEBUG_LOG("video_lp_charge_flag[%d], mt[%u] in video_lp_charge_mts[%s]",
                    aspreq_data.video_lp_charge_flag,
                    adv_data.mt_id, video_lp_charge_mts.c_str());
        }
    }
    // 激励视频流量不做替换
    std::string no_rp_srcids = PD()->global_params_conf->video_lp_no_replace_srcids();
    for (int src_idx = 0; src_idx < aspreq_data.src_num; ++src_idx) {
        int src_id = aspreq_data.src_id[src_idx];
        if (is_src_in_config(no_rp_srcids, src_id)) {
            is_need_replace_url = false;
            CDEBUG_LOG("video_lp_no_replace[%d], in srcid list[%s]",
                    src_id, no_rp_srcids.c_str());
        }
    }
    // 流量替换开关
    if (g_switches_on(enable_ml_no_rp_srcids)) {
        std::string ml_no_rp_srcids = PD()->global_params_conf->midpage_url_no_replace_srcids();
        for (int src_idx = 0; src_idx < aspreq_data.src_num; ++src_idx) {
            int src_id = aspreq_data.src_id[src_idx];
            if (is_src_in_config(ml_no_rp_srcids, src_id)) {
                is_need_replace_url = false;
                CDEBUG_LOG("ml_no_rp_srcids[%d], in srcid list[%s]",
                        src_id, ml_no_rp_srcids.c_str());
            }
        }
    }
    // 全部替换开关
    if (g_switches_on(enable_ml_no_rp)) {
        is_need_replace_url = false;
        CDEBUG_LOG("is_need_replace_url is false");
    }    
    if (!json_dict["midpage_url"].is_null() && is_need_replace_url) {
        replace_target_url(adv_data, json_dict["midpage_url"].c_str());
    }
    return im::remix::REMIX_GO_ON;
}

extern char SUBTITLE_PROCESS_DICT[];
int process_app_download_mt_new(
        im::remix::QueryContext *q_ctx,
        advt_data_t& adv_data,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_rp) {

    CHECK_WARNING_RETURN(q_ctx != NULL && p_rp != NULL);

    ThreadData& td = TD(q_ctx);
    const aspreq_data_t& aspreq = td.aspreq_data;
    std::string jump_url;

    int src_id = td.aspreq_data.src_id[0];

    if (json_dict["url_type"].is_null()) {
        CWARNING_LOG("cmatch[%d] adv[%lu] mt_id[%d] url_type is null",
                adv_data.cmatch, adv_data.idea_id, adv_data.mt_id);
        return -1;
    }

    //app_url:对于ios就是AppStore的下载URL,对于android就是apk的下载url
    //jump_url:最终封装在计费串里的url
    //针对Android流量:
    //百度内部流量(手百,好看等),默认跳转百度手机助手(doc_id拼接的url)
    //外部流量(bes,汇川等),默认直接跳转apk的下载url(用户体验差)
    //针对爱奇艺等部分tu_list只返回doc_id类型的二跳下载样式,apk类型的一跳下载样式不返回,需要删除掉
    if (json_dict["url_type"].to_int32() == APPTYPE_IOS) { //IOS
        if (!json_dict["app_url"].is_null() && strlen(json_dict["app_url"].c_str())) {
            jump_url.append(json_dict["app_url"].c_str());
        } else {
            CWARNING_LOG("cmatch[%d] adv[%lu] mt_id[%d] app_url is null",
                    adv_data.cmatch, adv_data.idea_id, adv_data.mt_id);
            //标记为非法物料,广告会被过滤掉
            adv_data.is_json_invalid = true;
            return -1;//循函数调用层层向上看,发现return -1并不能将非法的广告删除掉,
            //标记is_json_invalid来最后删除
        }
    } else if (json_dict["url_type"].to_int32() == APPTYPE_ANDROID) { //Android
        bool apk_url_first = false; //是否优先返回apk的下载url
        bool docid_first = false; //是否优先返回docid的url
        bool in_tu_list = false;
        bool cover_first = false;//将非爱奇艺的流量的docid转为cover下载方式
        std::string bes_app_url_src_id = "";
        bes_app_url_src_id = PD()->global_params_conf->bes_app_url_src_id(); //优先返回apk_url的src_id白名单
        apk_url_first = is_src_in_config(bes_app_url_src_id, adv_data.src_id);
        std::string docid_first_src_id = PD()->global_params_conf->docid_first_src_id(); //优先返回docid的src_id白名单
        docid_first = is_src_in_config(docid_first_src_id, adv_data.src_id);
        std::string cover_first_src_id = PD()->global_params_conf->bes_app_url_cover_src_id(); //优先返回cover的src_id白名单
        cover_first = is_src_in_config(cover_first_src_id, adv_data.src_id);
        //部分优质的外部流量(比如爱奇艺),期望下载样式能和百度内部流量表现一致,提升用户体验,不直接下载app,
        //而是跳转到百度手机助手,返回doc_id拼接的url
        //不论这些tu所属的cmatch是否处于bes_app_url_src_id的白名单中
        std::string tu_list = PD()->global_params_conf->jump_url_tu_list();
        if (is_string_in_config(tu_list, adv_data.chargelog.tu)) {
            apk_url_first = false; //不再优先出apk_url
            docid_first = false;
            in_tu_list = true;
        }
        //apk_url_first 和 docid_first不应该同时为true,如果同时为true则说明配置有错误
        if (apk_url_first && docid_first) {
            CFATAL_LOG("srcid[%d] both apk_url_first and docid_first", adv_data.src_id);
        }
        if (apk_url_first) {
            if (!json_dict["app_url"].is_null() && strlen(json_dict["app_url"].c_str())) {
                jump_url.append(json_dict["app_url"].c_str());
                json_dict["android_use_app_url"] = p_rp->create<bsl::var::Int32>(1);
                CDEBUG_LOG("android_use_app_url = 1");
            } else if (!json_dict["doc_id"].is_null() && strlen(json_dict["doc_id"].c_str())) {
                if (cover_first) {
                    jump_url.append(FEED_APP_COVER_URL_PREFIX).append(json_dict["doc_id"].c_str());
                    if (g_switches_on(update_cover_link) &&
                        (is_src_in_config(PD()->global_params_conf->update_cover_link_srcids(), adv_data.src_id))) {
                        jump_url.append("&ssl=1");
                        CDEBUG_LOG("update_cover_link: jump_url[%s]", jump_url.c_str());
                    }
                    if (g_switches_on(android_use_app_url_fix)) {
                        json_dict["android_use_app_url"] = p_rp->create<bsl::var::Int32>(1);
                        CDEBUG_LOG("cover_first : android_use_app_url = 1");
                    }
                } else {
                    jump_url.append(FEED_APP_JUMP_URL_PREFIX).append(json_dict["doc_id"].c_str());
                    if (g_switches_on(cover_download_fix)) {
                        json_dict["android_use_app_url"] = p_rp->create<bsl::var::Int32>(0);
                    }
                }
                if (!g_switches_on(cover_download_fix)) {
                    json_dict["android_use_app_url"] = p_rp->create<bsl::var::Int32>(0);
                    CDEBUG_LOG("android_use_app_url = 0");
                }
            } else {
                CWARNING_LOG("cmatch[%d] adv[%lu] mt_id[%d] both doc_id and app_url is null",
                        adv_data.cmatch, adv_data.idea_id, adv_data.mt_id);
                //标记为非法物料,广告会被过滤掉
                adv_data.is_json_invalid = true;
                return -1;
            }
        } else if (docid_first) {
            CDEBUG_LOG("srcid[%d], docid first", adv_data.src_id);
            if (!json_dict["doc_id"].is_null() && strlen(json_dict["doc_id"].c_str())) {
                if (cover_first) {
                    jump_url.append(FEED_APP_COVER_URL_PREFIX).append(json_dict["doc_id"].c_str());
                    if (g_switches_on(update_cover_link) &&
                        (is_src_in_config(PD()->global_params_conf->update_cover_link_srcids(), adv_data.src_id))) {
                        jump_url.append("&ssl=1");
                        CDEBUG_LOG("update_cover_link: jump_url[%s]", jump_url.c_str());
                    }
                    CDEBUG_LOG("srcid[%d], cover first", adv_data.src_id);
                    if (g_switches_on(android_use_app_url_fix)) {
                        json_dict["android_use_app_url"] = p_rp->create<bsl::var::Int32>(1);
                        CDEBUG_LOG("cover_first : android_use_app_url = 1");
                    }
                } else {
                    jump_url.append(FEED_APP_JUMP_URL_PREFIX).append(json_dict["doc_id"].c_str());
                    if (g_switches_on(cover_download_fix)) {
                        json_dict["android_use_app_url"] = p_rp->create<bsl::var::Int32>(0);
                    }
                }
                if (!g_switches_on(cover_download_fix)) {
                    json_dict["android_use_app_url"] = p_rp->create<bsl::var::Int32>(0);
                }
            } else if (!json_dict["app_url"].is_null() && strlen(json_dict["app_url"].c_str())) {
                jump_url.append(json_dict["app_url"].c_str());
                json_dict["android_use_app_url"] = p_rp->create<bsl::var::Int32>(1);
            } else {
                CWARNING_LOG("cmatch[%d] adv[%lu] mt_id[%d] both doc_id and app_url is null, docid_first",
                        adv_data.cmatch, adv_data.idea_id, adv_data.mt_id);
                adv_data.is_json_invalid = true;
                return -1;
            }
        } else {
            //默认必出docid
            if (!json_dict["doc_id"].is_null() && strlen(json_dict["doc_id"].c_str())) {
                if (cover_first && (!in_tu_list)) {//将非爱奇艺的流量的docid转为cover下载方式
                    jump_url.append(FEED_APP_COVER_URL_PREFIX).append(json_dict["doc_id"].c_str());
                    if (g_switches_on(update_cover_link) &&
                        (is_src_in_config(PD()->global_params_conf->update_cover_link_srcids(), adv_data.src_id))) {
                        jump_url.append("&ssl=1");
                        CDEBUG_LOG("update_cover_link: jump_url[%s]", jump_url.c_str());
                    }
                    if (g_switches_on(android_use_app_url_fix)) {
                        json_dict["android_use_app_url"] = p_rp->create<bsl::var::Int32>(1);
                        CDEBUG_LOG("cover_first : android_use_app_url = 1");
                    }
                } else {
                    jump_url.append(FEED_APP_JUMP_URL_PREFIX).append(json_dict["doc_id"].c_str());
                }
            } else {
                CWARNING_LOG("cmatch[%d] adv[%lu] mt_id[%d] doc_id is null",
                        adv_data.cmatch, adv_data.idea_id, adv_data.mt_id);
                //标记为非法物料,广告会被过滤掉
                adv_data.is_json_invalid = true;
                return -1;
            }
        }
    } else {
        CWARNING_LOG("cmatch[%d] adv[%lu] mt_id[%d] error url_type : %d",
                adv_data.cmatch, adv_data.idea_id, adv_data.mt_id,
                json_dict["url_type"].to_int32());
        //标记为非法物料,广告会被过滤掉
        adv_data.is_json_invalid = true;
        return -1;
    }

    if (g_switches_on(add_new_download_url) && td.need_new_download_url) {
        if (!json_dict["new_download_url"].is_null()
                && strlen(json_dict["new_download_url"].c_str())) {
            std::string cur_new_download_url = json_dict["new_download_url"].c_str();
            if (!json_dict["fast_download_id"].is_null() && strlen(json_dict["fast_download_id"].c_str())) {
                if(cur_new_download_url.find("?") != std::string::npos) {
                    cur_new_download_url.append("&channelid=").append(json_dict["fast_download_id"].c_str());
                } else {
                    cur_new_download_url.append("?channelid=").append(json_dict["fast_download_id"].c_str());
                }
            }
            CDEBUG_LOG("adv[%lu]'s old jump_url : %s new jump_url : %s", 
                    adv_data.winfo_id, jump_url.c_str(), cur_new_download_url.c_str());
            jump_url = cur_new_download_url;
            json_dict["use_new_download_url"] = p_rp->create<bsl::var::Int32>(1);;
        }
    }

    json_dict["jump_url"] =  p_rp->create<bsl::var::String>(jump_url.c_str());
    CDEBUG_LOG("adv[%lu]'s jump_url : %s", adv_data.winfo_id, jump_url.c_str());

    json_dict["ios_client_version"] =  p_rp->create<bsl::var::String>(aspreq.app_version);
    CDEBUG_LOG("adv[%lu]'s ios_client_version : %s", adv_data.winfo_id, aspreq.app_version);
    json_dict["android_client_version"] =  p_rp->create<bsl::var::String>(aspreq.android_version);
    CDEBUG_LOG("adv[%lu]'s android_client_version : %s", adv_data.winfo_id, aspreq.android_version);

    //  replace target_url
    // 下载类样式,落地页target_url为jump_url, monitor_url走api回传
    replace_target_url(adv_data, jump_url.c_str());

    return 0;
}

int mt_process(
        im::remix::QueryContext *q_ctx,
        advt_data_t& adv_data,
        bsl::var::IVar& json_dict,
        uint32_t proc_id,
        bsl::ResourcePool* p_resource_pool) {

    CHECK_WARNING_RETURN(q_ctx != NULL && p_resource_pool != NULL);
    CDEBUG_LOG("adv[%lu]'s mt_id[%d] run proc_id[%d]",
            adv_data.idea_id, adv_data.mt_id, proc_id);

    switch (proc_id) {
    case SB_COMM_PROC:
        CHECK_FUNC(sb_comm_proc(q_ctx, adv_data, json_dict, p_resource_pool), -1,
                "adv[%lu] run sb_comm_proc proc_id[%d] fail", adv_data.idea_id, proc_id);
        break;
    case VIDEO_PROC:
        CHECK_FUNC(video_proc(q_ctx, adv_data, json_dict, p_resource_pool), -1,
                "adv[%lu] run video_proc proc_id[%d] fail", adv_data.idea_id, proc_id);
        break;
    case DOWNLOAD_PROC:
        CHECK_FUNC(process_app_download_mt_new(q_ctx, adv_data, json_dict, p_resource_pool), -1,
                "adv[%lu] run download_proc proc_id[%d] fail", adv_data.idea_id, proc_id);
        break;
    case PIC3_TO_PIC1:
        CHECK_FUNC(pic3_to_pic1(q_ctx, p_resource_pool, &adv_data, json_dict), -1,
                "adv[%lu] run pic3_to_pic1 proc_id[%d] fail", adv_data.idea_id,proc_id);
        break;
    case BIG_VIDEO_TRANSFER:
        big_video_transfer_func(q_ctx, p_resource_pool, &adv_data, json_dict);
        break;
    case BIG_VIDEO_DOWNLOAD_TRANSFER:
        big_video_download_transfer_func(q_ctx, p_resource_pool, &adv_data, json_dict);
        break;
    case BIG_PIC_TRANSFER:
        big_pic_transfer_func(q_ctx, p_resource_pool, &adv_data, json_dict);
        break;
    case PIC3_TRANSFER:
        pic3_transfer_func(q_ctx, p_resource_pool, &adv_data, json_dict);
        break;
    default:
       break;
    }
    return 0;
}

bool is_cmatch_in_pic_3to1_cmatch_id(
        int cmatch_id,
        int pic_3to1_cmatch_info_index) {
    std::string pic_3to1_cmatch_id = PD()->pic_3to1_cmatch_info_conf->pic_3to1_cmatch_info(pic_3to1_cmatch_info_index).pic_3to1_cmatch_id();
    if (pic_3to1_cmatch_id.empty()) {
        CDEBUG_LOG("pic 3to1 cmatch_id list is empty");
        return false;
    }
    std::vector<std::string> cmatch_vector;
    boost::split(cmatch_vector, pic_3to1_cmatch_id, boost::is_any_of(","));
    for (size_t i = 0; i < cmatch_vector.size(); ++i) {
        try {
            if (cmatch_id == boost::lexical_cast<uint32_t>(cmatch_vector[i].c_str())) {
                CDEBUG_LOG("cmatch_id[%d] can do pic_3to1 strategy", cmatch_id);
                return true;
            }
        } catch (const boost::bad_lexical_cast &e) {
            CFATAL_LOG("exception:%s", e.what());
            continue;
        }
    }
    return false;
}

bool is_need_mt_process(
        advt_data_t* adv,
        im::remix::QueryContext* q_ctx) {
    if (adv == NULL) {
        CWARNING_LOG("adv is null");
        return false;
    }
    if (q_ctx == NULL) {
        CWARNING_LOG("ctx is null");
        return false;
    }
    if (!is_cmatch_in_pic_3to1_cmatch_id(adv->cmatch, 0)) {
        CDEBUG_LOG("cmatch[%lu] not in pic_3to1_cmatch_id list", adv->cmatch);
        return false;
    }
    if (adv->mt_id != SB_WAP_MULTI_PIC_STYLENO) {
        CDEBUG_LOG("adv[%lu] is not a multi_pic, it's mt_is is [%lu]", adv->idea_id, adv->mt_id);
        return false;
    }
    if (g_switches_on(bes_tu_3pic_no_need_mt_process)) {
        aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
        for (size_t i = 0; i < aspreq_data.mt_whitelist.size(); i++) {
            if (aspreq_data.mt_whitelist[i] == SB_WAP_MULTI_PIC_STYLENO) {
                CDEBUG_LOG("bes has SB_WAP_MULTI_PIC_STYLENO:[%u] no need mt process", aspreq_data.mt_whitelist[i]);
                return false;
            }
        }
    }
    return true;
}

// get best big pic
extern char BIG_PIC_DICT[];
bool pic3_to_big_with_opt (
        advt_data_t* adv,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_rp) {
    try{
        CDEBUG_LOG("pic3_to_big_pic for adv[%lu]", adv->idea_id);
        bsl::var::Array& new_pic_array = p_rp->create<bsl::var::Array>();
        new_pic_array.clear();
        bsl::var::Dict& pic_dict = p_rp->create<bsl::var::Dict>();
        pic_dict.clear();

        int pic_num = json_dict["pictures"].size();
        if (pic_num < 3) {
            CWARNING_LOG("json dict pic number is less than 3 ");
            return false;
        }

        mt_json_pictures_debug(json_dict["pictures"], "before replace pic_3 to big");

        if (adv->material.empty()) {
            CWARNING_LOG("material key [%s] is empty for adv[%lu]",
                         adv->material_key.c_str(), adv->idea_id);
            return false;
        }

        adv->replace_image = adv->material;
        pic_dict["image"] = p_rp->create<bsl::var::String>(adv->replace_image.c_str());
        CDEBUG_LOG("replace the picture done!");

        new_pic_array[0] = pic_dict;
        json_dict["pictures"] = new_pic_array;

        mt_json_pictures_debug(json_dict["pictures"], "after replace pic_3to big pic");

        adv->mt_id = SB_WAP_BIG_PIC_STYLENO;
        CDEBUG_LOG("change mt_id done!");

    } catch (const bsl::Exception &cre) {
        CWARNING_LOG("bsl except msg:%s", cre.what());
        CWARNING_LOG("bsl except stack:%s", cre.stack());
        return false;
    } catch (const std::exception &cre) {
        CWARNING_LOG("std except msg:%s", cre.what());
        return false;
    } catch (...) {
        CWARNING_LOG("other except");
        return false;
    }

    return true;
}

extern char PIC_3TO_BIG_DICT[];
bool pic3_to_big_pic (
        advt_data_t* adv,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_rp) {
    try {
        if (g_switches_on(big_pic_opt_valid)) {
            CDEBUG_LOG("select big pic with thompson algorithm for adv[%lu]", adv->idea_id);
            return pic3_to_big_with_opt(adv, json_dict, p_rp);
        }

        CDEBUG_LOG("pic3_to_big_pic for adv[%lu]", adv->idea_id);
        bsl::var::Array& new_pic_array = p_rp->create<bsl::var::Array>();
        new_pic_array.clear();
        bsl::var::Dict& pic_dict = p_rp->create<bsl::var::Dict>();
        pic_dict.clear();

        // check pic number
        int pic_num = json_dict["pictures"].size();
        if (pic_num < 3) {
            CWARNING_LOG("json dict pic number is less than 3 ");
            return false;
        }

        mt_json_pictures_debug(json_dict["pictures"], "before replace pic_3 to big");

        // check big pic is ready
        const feed::feedas::new_dict::z::Pic3toBigDict::V* pic_ptr = NULL;
        if ((pic_ptr = Pic3toBigDict::seek(adv->idea_id)) == NULL) {
            CDEBUG_LOG("the adv[%lu] is not int he Pic3toBigDict", adv->idea_id);
            return false;
        }

        // check dict format
        if (pic_ptr->pic1().empty() || pic_ptr->pic2().empty() ||
            pic_ptr->pic3().empty() || pic_ptr->big_pic().empty()) {
            CWARNING_LOG("the Pic3toBigDict format is error");
            return false;
        }
        // check 如果物料已经更新，不进行转置，待线下拼图更新后再进行转置
        std::string str_pic1 = json_dict["pictures"][0]["image"].c_str();
        std::string str_pic2 = json_dict["pictures"][1]["image"].c_str();
        std::string str_pic3 = json_dict["pictures"][2]["image"].c_str();
        if (g_switches_on(check_bigpic_is_new) &&
                (pic_ptr->pic1().c_str() != str_pic1 ||
                pic_ptr->pic1().c_str() != str_pic2 ||
                pic_ptr->pic3().c_str() != str_pic3)) {
            CDEBUG_LOG("the material is update, wait for big pic update!");
            return false;
        }

        adv->replace_image = pic_ptr->big_pic().c_str();

        pic_dict["image"] = p_rp->create<bsl::var::String>(adv->replace_image.c_str());

        CDEBUG_LOG("replace the picture done!");

        new_pic_array[0] = pic_dict;
        json_dict["pictures"] = new_pic_array;

        mt_json_pictures_debug(json_dict["pictures"], "after replace pic_3to big pic");

        adv->mt_id = SB_WAP_BIG_PIC_STYLENO;
        CDEBUG_LOG("change mt_id done!");
    } catch (const bsl::Exception &cre) {
        CWARNING_LOG("bsl except msg:%s", cre.what());
        CWARNING_LOG("bsl except stack:%s", cre.stack());
        return false;
    } catch (const std::exception &cre) {
        CWARNING_LOG("std except msg:%s", cre.what());
        return false;
    } catch (...) {
        CWARNING_LOG("other except");
        return false;
    }

    return true;
}

bool pic3_to_big_pic_new (
        advt_data_t* adv,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_rp) {
    try {
        if (g_switches_on(big_pic_opt_valid)) {
            CDEBUG_LOG("select big pic with thompson algorithm for adv[%lu]", adv->idea_id);
            return pic3_to_big_with_opt(adv, json_dict, p_rp);
        }

        CDEBUG_LOG("pic3_to_big_pic_new for adv[%lu]", adv->idea_id);
        bsl::var::Array& new_pic_array = p_rp->create<bsl::var::Array>();
        new_pic_array.clear();
        bsl::var::Dict& pic_dict = p_rp->create<bsl::var::Dict>();
        pic_dict.clear();

        // check pic number
        int pic_num = json_dict["pictures"].size();
        if (pic_num < 3) {
            CWARNING_LOG("json dict pic number is less than 3 ");
            return false;
        }

        mt_json_pictures_debug(json_dict["pictures"], "before replace pic_3 to big new");

        // replace_image 在data_prepare阶段读取词典读取
        if (!g_switches_on(material_select_with_xbox)) {
            if (adv->replace_big_image.empty() || adv->replace_big_image == "") {
                CDEBUG_LOG("the replace_image is empty, return");
                return false;
            }
            pic_dict["image"] = p_rp->create<bsl::var::String>(adv->replace_big_image.c_str());
        } else {
            if (adv->material_status == 1 && !adv->material_vec.empty() && !adv->material_vec[0].empty()) {
                pic_dict["image"] =
                    p_rp->create<bsl::var::String>(adv->material_vec[0].c_str());
            } else {
                CDEBUG_LOG("material is empty or material_status is 0");
                return false;
            }
        }

        CDEBUG_LOG("replace the picture done!");

        new_pic_array[0] = pic_dict;
        json_dict["pictures"] = new_pic_array;

        mt_json_pictures_debug(json_dict["pictures"], "after replace pic_3to big pic new");

        adv->mt_id = SB_WAP_BIG_PIC_STYLENO;
        CDEBUG_LOG("change mt_id done!");
    } catch (const bsl::Exception &cre) {
        CWARNING_LOG("bsl except msg:%s", cre.what());
        CWARNING_LOG("bsl except stack:%s", cre.stack());
        return false;
    } catch (const std::exception &cre) {
        CWARNING_LOG("std except msg:%s", cre.what());
        return false;
    } catch (...) {
        CWARNING_LOG("other except");
        return false;
    }

    return true;
}

// 三转单策略中使用thompson算法选择图片
extern char PIC_3TO1_THOMPSON_SELECT_DICT[];
int select_pic_with_thompson_stra (
        advt_data_t* adv,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_rp) {
    CDEBUG_LOG("select pic with thompson strategy for adv[%lu]", adv->idea_id);
    const feed::feedas::new_dict::z::Pic3to1ThompsonSelectDict::V* eshow_clk_info_ptr = NULL;
    int pic_num = json_dict["pictures"].size();
    int select_idx = 0;
    double min_beta_val = 0;

    double epsilon = EPSILON;
    int confi_eshow = 0;
    int confi_click = 0;

    const StrategyInfoDesc* strategy_info_desc = PD()->get_pic_3to1_strategy_info_desc(adv->cmatch, STRATEGY_NAME);
    if (strategy_info_desc) {
        epsilon = strategy_info_desc->epsilon();
        confi_eshow = strategy_info_desc->confi_eshow();
        confi_click = strategy_info_desc->confi_click();
        CDEBUG_LOG("confi_eshow[%u], confi_click[%u] and epsilon[%.3f]",
                confi_eshow, confi_click, epsilon);
    }

    //用于标记图片是否是冷启动
    bool *cold_boot = new bool[pic_num];
    for (int i = 0; i < pic_num; ++i) {
        cold_boot[i] = false;
    }
    int cold_boot_img_num = 0; //标记冷启动图片个数

    // n张图片中选择beta_val最大的那张图片
    for (int img_idx = 0; img_idx < pic_num; ++img_idx) {

        if ((eshow_clk_info_ptr = Pic3to1ThompsonSelectDict::seek(adv->idea_id, img_idx)) != NULL) {

            uint64_t eshow = eshow_clk_info_ptr->eshow();
            uint64_t click = eshow_clk_info_ptr->click();

            CDEBUG_LOG("the number of eshow[%lu] and click[%lu] for the image[%u] in adv[%lu]",
                    eshow, click, img_idx, adv->idea_id);

            // 标记不置信的图片
            if ((eshow < confi_eshow && click < confi_click) || eshow == 0 || click == 0) {
                cold_boot[img_idx] = true;
                cold_boot_img_num++;
                continue;
            }

            double beta_val = beta(eshow, click);
            if (beta_val > min_beta_val) {
                min_beta_val = beta_val;
                select_idx = img_idx;
            }
        }
    }
    CDEBUG_LOG("the number of cold boot image is [%u]", cold_boot_img_num);

    // 如果三张图片中存在冷启动图片，则以epsilon的概率去选择冷启动图片
    if (cold_boot_img_num != 0) {
        CDEBUG_LOG("has cold boot pictures in the adv[%lu] which the default select_idx is [%u]",
                adv->idea_id, select_idx);
        select_idx = select_pic_with_epsilon_opt(cold_boot, select_idx, pic_num, epsilon);
    } else {
        CDEBUG_LOG("without cold boot pictures in the adv[%lu]", adv->idea_id);
    }

    CDEBUG_LOG("adv[%lu] select picture[%u]", adv->idea_id, select_idx);
    if (select_idx >= pic_num || select_idx < 0) {
        select_idx = 0;
    }
    delete [] cold_boot;

    return select_idx;
}

bool select_random_pic (
        advt_data_t* adv,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_rp) {
    CDEBUG_LOG("select pic with random strategy for adv[%lu]", adv->idea_id);
    adv->select_idx = get_random_index(json_dict["pictures"].size());
    return select_one_pic(adv, json_dict, p_rp, adv->select_idx);
}

int transfer_3pic_to_1pic_retroposition(
        advt_data_t* adv,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_rp,
        im::remix::QueryContext* q_ctx) {
    if (json_dict["pictures"].is_null() || json_dict["pictures"].size() < 3) {
        CDEBUG_LOG("pictures is null or size less than 3, material error");
        return 0;
    }
    const CmatchInfoDesc* cmatch_info_desc = PD()->get_pic_3to1_cmatch_info_desc(adv->cmatch);
    int strategy = 0;
    if (cmatch_info_desc) {
        strategy = cmatch_info_desc->select_strategy();
    }
    bool need_3pic_to_big_process = true;
    if (g_switches_on(bes_3pic_to_big_pic)) {
         need_3pic_to_big_process = false;
         if (cmatch_info_desc) {
            strategy = cmatch_info_desc->bes_3pic_to_1pic_select_strategy();
         }
         aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
         for (size_t i = 0; i < aspreq_data.mt_whitelist.size(); i++) {
             if (aspreq_data.mt_whitelist[i] == SB_WAP_BIG_PIC_STYLENO &&
                     (g_switches_on(unable_bes_2_1_pic_3_to_big) && !is_abnormal_pic_size(adv))) {
                 CDEBUG_LOG("bes has SB_WAP_MULTI_PIC_STYLENO:[%u]", aspreq_data.mt_whitelist[i]);
                 if (adv->pic3_pic_big_status == 1) {
                     need_3pic_to_big_process = true;
                     if (cmatch_info_desc) {
                         strategy = cmatch_info_desc->bes_3pic_to_big_select_strategy();
                     }
                 }
                 break;
             }
        }
        CDEBUG_LOG("bes adv[%u] need_3pic_to_big_process [%u] strategy[%u]", adv->idea_id, need_3pic_to_big_process, strategy);
    }
    CDEBUG_LOG("seek cmatch[%u] strategy[%u] successful!", adv->cmatch, strategy);
    bool flag = false;

    // pic3 to big pic
    if (g_switches_on(pic3_to_big_pic) && strategy == PIC3_TO_BIG_PIC && need_3pic_to_big_process) {
        flag = pic3_to_big_pic(adv, json_dict, p_rp);
        /*三图转大图打标识*/
        if (flag == true) {
            adv->mt_product_type = MT_PT_PIC3_TO_LARGE;
        }
        return flag ? 0 : -1;
    } else if (g_switches_on(pic3_to_big_pic_new) &&
               strategy == PIC3_TO_BIG_PIC && need_3pic_to_big_process) {
        flag = pic3_to_big_pic_new(adv, json_dict, p_rp);
        /*三图转大图打标识*/
        if (flag == true) {
            adv->mt_product_type = MT_PT_PIC3_TO_LARGE;
        }
        return flag ? 0 : -1;
    // 利用优选框架进行三图转大图
    } else if (strategy == PIC3_TO_BIG_PIC_OPT && need_3pic_to_big_process) {
        CDEBUG_LOG("select pic for big opt [%lu]", adv->idea_id);
        adv->select_idx = select_pic_with_thompson_stra(adv, json_dict, p_rp);
        flag = select_one_pic_new(adv, json_dict,
                                  p_rp, adv->select_idx, SB_WAP_BIG_PIC_STYLENO);
        adv->mt_product_type = MT_PT_PIC3_TO_LARGE;
        return flag ? 0 : -1;
    }

    if (strategy == SELECT_FIRST_PIC) {
        adv->select_idx = 0;
        CDEBUG_LOG("strategy: select pic[%u] for adv[%lu]", adv->select_idx, adv->idea_id);
        flag = select_one_pic(adv, json_dict, p_rp, adv->select_idx);
    } else if (strategy == SELECT_SECOND_PIC) {
        adv->select_idx = 1;
        CDEBUG_LOG("strategy: select pic[%u] for adv[%lu]", adv->select_idx, adv->idea_id);
        flag = select_one_pic(adv, json_dict, p_rp, adv->select_idx);
    } else if (strategy == SELECT_THIRD_PIC) {
        adv->select_idx = 2;
        CDEBUG_LOG("strategy: select pic[%u] for adv[%lu]", adv->select_idx, adv->idea_id);
        flag = select_one_pic(adv, json_dict, p_rp, adv->select_idx);
    } else if (strategy == SELECT_RANDOM_PIC) {
        flag = select_random_pic(adv, json_dict, p_rp);
    } else if (strategy == SELECT_OPT_PIC) {
        flag = select_pic_with_opt(adv, json_dict, p_rp);
    } else {
        adv->select_idx = 0;
        flag = select_one_pic(adv, json_dict, p_rp, adv->select_idx);
    }

    /*三图转单图打标识*/
    if (flag == true) {
        adv->mt_product_type = MT_PT_PIC3_TO_PIC1;
    }
    return flag ? 0 : -1;
}

bool select_one_pic_new (
        advt_data_t* adv,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_rp,
        int pic_index,
        uint32_t obj_mt_id) {
    try {
        CDEBUG_LOG("select pic new [%d] for adv[%lu]", pic_index, adv->idea_id);
        bsl::var::Array& new_pic_array = p_rp->create<bsl::var::Array>();
        new_pic_array.clear();
        bsl::var::Dict& pic_dict = p_rp->create<bsl::var::Dict>();
        pic_dict.clear();

        if (json_dict["pictures"][pic_index]["image"].is_null()) {
            CWARNING_LOG("json dict picture is null");
            return false;
        }

        mt_json_pictures_debug(json_dict["pictures"], "before replace pic_3to1");

        adv->replace_image = json_dict["pictures"][pic_index]["image"].c_str();

        pic_dict["image"] = p_rp->create<bsl::var::String>(adv->replace_image.c_str());

        CDEBUG_LOG("replace the picture done!");

        new_pic_array[0] = pic_dict;
        json_dict["pictures"] = new_pic_array;

        mt_json_pictures_debug(json_dict["pictures"], "after replace pic_3to1");

        adv->mt_id = obj_mt_id;
        CDEBUG_LOG("change mt_id done!");
    } catch (const bsl::Exception &cre) {
        CWARNING_LOG("bsl except msg:%s", cre.what());
        CWARNING_LOG("bsl except stack:%s", cre.stack());
        return false;
    } catch (const std::exception &cre) {
        CWARNING_LOG("std except msg:%s", cre.what());
        return false;
    } catch (...) {
        CWARNING_LOG("other except");
        return false;
    }

    return true;
}

extern char PIC_3TO1_OPT_SELECT_DICT[];
bool select_pic_with_opt (
        advt_data_t* adv,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_rp) {
    CDEBUG_LOG("select pic with opt strategy for adv[%lu]", adv->idea_id);
    adv->select_idx = 0;
    int pic_num = json_dict["pictures"].size();

    // 使用thompson框架进行图片优选
    if (g_switches_on(pic_3to1_opt_stretagy)) {
        CDEBUG_LOG("select pic with thompson strategy for adv[%lu]", adv->idea_id);
        adv->select_idx = select_pic_with_thompson_stra(adv, json_dict, p_rp);
        return select_one_pic(adv, json_dict, p_rp, adv->select_idx);
    }
    return select_one_pic(adv, json_dict, p_rp, adv->select_idx);
}

bool select_random_download_pic (
        advt_data_t* adv,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_rp) {
    CDEBUG_LOG("select download pic with random strategy for adv[%lu]", adv->idea_id);
    adv->select_idx = get_random_index(json_dict["pictures"].size());
    return select_one_pic_new(adv, json_dict, p_rp, adv->select_idx, APP_DOWNLOAD_SMALL_PIC_STYLENO);
}

int transfer_download_3pic_to_1pic_retroposition(
        advt_data_t* adv,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_rp,
        im::remix::QueryContext* q_ctx) {
    if (json_dict["pictures"].is_null() || json_dict["pictures"].size() < 3) {
        CDEBUG_LOG("pictures is null or size less than 3, material error");
        return 0;
    }
    const CmatchInfoDesc* cmatch_info_desc = PD()->get_pic_3to1_cmatch_info_desc(adv->cmatch);
    int strategy = 0;
    if (cmatch_info_desc) {
        strategy = cmatch_info_desc->select_download_strategy();
    }
    CDEBUG_LOG("seek cmatch[%u] strategy[%u] successful!", adv->cmatch, strategy);
    bool flag = false;

    if (strategy == SELECT_FIRST_PIC) {
        adv->select_idx = 0;
        CDEBUG_LOG("download_strategy: select pic[%u] for adv[%lu]", adv->select_idx, adv->idea_id);
        flag = select_one_pic_new(adv, json_dict, p_rp, adv->select_idx, APP_DOWNLOAD_SMALL_PIC_STYLENO);
    } else if (strategy == SELECT_SECOND_PIC) {
        adv->select_idx = 1;
        CDEBUG_LOG("download_strategy: select pic[%u] for adv[%lu]", adv->select_idx, adv->idea_id);
        flag = select_one_pic_new(adv, json_dict, p_rp, adv->select_idx, APP_DOWNLOAD_SMALL_PIC_STYLENO);
    } else if (strategy == SELECT_THIRD_PIC) {
        adv->select_idx = 2;
        CDEBUG_LOG("download_strategy: select pic[%u] for adv[%lu]", adv->select_idx, adv->idea_id);
        flag = select_one_pic_new(adv, json_dict, p_rp, adv->select_idx, APP_DOWNLOAD_SMALL_PIC_STYLENO);
    } else if (strategy == SELECT_RANDOM_PIC) {
        flag = select_random_download_pic(adv, json_dict, p_rp);
    } else {
        adv->select_idx = 0;
        flag = select_one_pic_new(adv, json_dict, p_rp, adv->select_idx, APP_DOWNLOAD_SMALL_PIC_STYLENO);
    }

    /*三图转单图打标识*/
    if (flag == true) {
        adv->mt_product_type = MT_PT_DOWNLOAD_PIC3_TO_PIC1;
    }
    return flag ? 0 : -1;
}

int pic3_to_pic1(
        im::remix::QueryContext* q_ctx,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t* adv,
        bsl::var::IVar& json_dict) {
    const int target_cmatch = 534;

    CHECK_STAT((adv != NULL), -1, "advlist is null");
    

    if (is_need_mt_process(adv, q_ctx)) {
        try {
            CDEBUG_LOG("strategy retroposition for adv [%lu]", adv->idea_id);
            transfer_3pic_to_1pic_retroposition(adv, json_dict, p_resource_pool, q_ctx);
            CDEBUG_LOG("adv[%lu] after transfer 3pic to 1pic, mt_id[%d]",adv->idea_id, adv->mt_id);
        }catch (const bsl::Exception &cre) {
            CWARNING_LOG("bsl except msg:%s", cre.what());
            CWARNING_LOG("bsl except stack:%s", cre.stack());
        }catch (const std::exception &cre) {
            CWARNING_LOG("std except msg:%s", cre.what());
        }catch (...) {
            CWARNING_LOG("other except");
        }
    }

    if (g_switches_on(download_3pic_to_1pic) && is_need_download_mt_process(adv, q_ctx)) {
        try {
            CDEBUG_LOG("strategy retroposition for adv [%lu]", adv->idea_id);
            transfer_download_3pic_to_1pic_retroposition(adv, json_dict, p_resource_pool, q_ctx);
            CDEBUG_LOG("adv[%lu] after transfer download 3pic to 1pic, mt_id[%d]",adv->idea_id, adv->mt_id);
        }catch (const bsl::Exception &cre) {
            CWARNING_LOG("bsl except msg:%s", cre.what());
            CWARNING_LOG("bsl except stack:%s", cre.stack());
        }catch (const std::exception &cre) {
            CWARNING_LOG("std except msg:%s", cre.what());
        }catch (...) {
            CWARNING_LOG("other except");
        }
    }
    return 0;
}

int big_video_transfer_func(
        im::remix::QueryContext* q_ctx,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t* adv,
        bsl::var::IVar& json_dict) {

    CHECK_WARNING_RETURN(q_ctx != NULL && p_resource_pool != NULL && adv != NULL);
    CDEBUG_LOG("big_video_transfer ideaid_id:%lu, ori_mt_id:%u",
               adv->idea_id, adv->ori_mt_id);

    if (adv->mt_id != SB_WAP_BIG_PIC_VIDEO_STYLENO) {
        return 0;
    }

    int new_mt_id = get_new_mt_id(adv->mt_id, adv->cmatch);
    if (new_mt_id == -1) {
        return 0;
    }

    try {
        switch (new_mt_id) {
            case SB_WAP_BIG_PIC_STYLENO:
                if (g_switches_on(mt_product_type)) {
                    adv->mt_product_type = MT_PT_BIG_VIDEO_TRANSFER_BIG_PIC;
                }
                //json_dict["ori_landing_url"] = p_resource_pool->create<bsl::var::String>(json_dict["midpage_url"].c_str());
                if (!json_dict["midpage_url"].is_null()) {
                    json_dict["url"] = p_resource_pool->create<bsl::var::String>(json_dict["midpage_url"].c_str());
                }
                del_json_key(json_dict, "duration");
                del_json_key(json_dict, "isSmartUrl");
                del_json_key(json_dict, "poster");
                del_json_key(json_dict, "video_url");
                del_json_key(json_dict, "videoid");
                del_json_key(json_dict, "midpage_url");
                adv->mt_id = new_mt_id;
                CDEBUG_LOG("ideaid_id[%lu], ori_mt_id[%d], transfered to new mt_id[%d]", adv->idea_id, adv->ori_mt_id, adv->mt_id);
                break;
            case SB_WAP_SINGLE_PIC_STYLENO:
                if (g_switches_on(mt_product_type)) {
                    adv->mt_product_type = MT_PT_BIG_VIDEO_TRANSFER_SINGLE_PIC;
                }
                if (!json_dict["midpage_url"].is_null()) {
                    json_dict["url"] = p_resource_pool->create<bsl::var::String>(json_dict["midpage_url"].c_str());
                }
                del_json_key(json_dict, "duration");
                del_json_key(json_dict, "isSmartUrl");
                del_json_key(json_dict, "poster");
                del_json_key(json_dict, "video_url");
                del_json_key(json_dict, "videoid");
                del_json_key(json_dict, "midpage_url");
                adv->mt_id = new_mt_id;
                CDEBUG_LOG("ideaid_id[%lu], ori_mt_id[%d], transfered to new mt_id[%d]", adv->idea_id, adv->ori_mt_id, adv->mt_id);
                break;
            case SB_WAP_SMALL_PIC_VIDEO_STYLENO:
                if (g_switches_on(mt_product_type)) {
                    adv->mt_product_type = MT_PT_BIG_VIDEO_TRANSFER_SMALL_VIDEO;
                }
                adv->mt_id = new_mt_id;
                CDEBUG_LOG("ideaid_id[%lu], ori_mt_id[%d], transfered to new mt_id[%d]", adv->idea_id, adv->ori_mt_id, adv->mt_id);
                break;
            default:
              CWARNING_LOG("adv[%lu] run unrecognized mt_id[%d]", adv->idea_id, adv->mt_id);
              break;
        }
    } catch (const bsl::Exception &cre) {
        CWARNING_LOG("bsl except msg:%s", cre.what());
        CWARNING_LOG("bsl except stack:%s", cre.stack());
    } catch (const std::exception &cre) {
        CWARNING_LOG("std except msg:%s", cre.what());
    } catch (...) {
        CWARNING_LOG("other except");
    }

    return 0;
}

int big_video_download_transfer_func(
        im::remix::QueryContext* q_ctx,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t* adv,
        bsl::var::IVar& json_dict) {
    CHECK_WARNING_RETURN(q_ctx != NULL && p_resource_pool != NULL && adv != NULL);
    CDEBUG_LOG("big_video_download_transfer ideaid_id:%lu, ori_mt_id:%u",
               adv->idea_id, adv->ori_mt_id);

    if (adv->mt_id != APP_DOWNLOAD_BIG_PIC_VIDEO_STYLENO) {
        return 0;
    }

    int new_mt_id = get_new_mt_id(adv->mt_id, adv->cmatch);
    if (new_mt_id == -1) {
        return 0;
    }


    try {
        switch (new_mt_id) {
            case SB_WAP_BIG_PIC_STYLENO:
                if (g_switches_on(mt_product_type)) {
                    adv->mt_product_type = MT_PT_BIG_VIDEO_DOWNLOAD_TRANSFER_BIG_PIC;
                }
                //json_dict["ori_landing_url"] = p_resource_pool->create<bsl::var::String>(json_dict["midpage_url"].c_str());
                if (!json_dict["ori_landing_url"].is_null()) {
                    json_dict["url"] = p_resource_pool->create<bsl::var::String>(json_dict["ori_landing_url"].c_str());
                }
                del_json_key(json_dict, "android_client_version");
                del_json_key(json_dict, "apk_name");
                del_json_key(json_dict, "app_id");
                del_json_key(json_dict, "app_name");
                del_json_key(json_dict, "app_url");
                del_json_key(json_dict, "app_version");
                del_json_key(json_dict, "doc_id");
                del_json_key(json_dict, "duration");
                del_json_key(json_dict, "exposure_url");
                del_json_key(json_dict, "firm_name");
                del_json_key(json_dict, "ios_client_version");
                del_json_key(json_dict, "isSmartUrl");
                del_json_key(json_dict, "poster");
                del_json_key(json_dict, "url_type");
                del_json_key(json_dict, "video_url");
                del_json_key(json_dict, "videoid");
                adv->mt_id = new_mt_id;
                CDEBUG_LOG("ideaid_id[%lu], ori_mt_id[%d], transfered to new mt_id[%d]", adv->idea_id, adv->ori_mt_id, adv->mt_id);
                break;
            case SB_WAP_SINGLE_PIC_STYLENO:
                if (g_switches_on(mt_product_type)) {
                    adv->mt_product_type = MT_PT_BIG_VIDEO_DOWNLOAD_TRANSFER_SMALL_PIC;
                }
                if (!json_dict["ori_landing_url"].is_null()) {
                    json_dict["url"] = p_resource_pool->create<bsl::var::String>(json_dict["ori_landing_url"].c_str());
                }
                del_json_key(json_dict, "android_client_version");
                del_json_key(json_dict, "apk_name");
                del_json_key(json_dict, "app_id");
                del_json_key(json_dict, "app_name");
                del_json_key(json_dict, "app_url");
                del_json_key(json_dict, "app_version");
                del_json_key(json_dict, "doc_id");
                del_json_key(json_dict, "duration");
                del_json_key(json_dict, "exposure_url");
                del_json_key(json_dict, "firm_name");
                del_json_key(json_dict, "ios_client_version");
                del_json_key(json_dict, "isSmartUrl");
                del_json_key(json_dict, "poster");
                del_json_key(json_dict, "url_type");
                del_json_key(json_dict, "video_url");
                del_json_key(json_dict, "videoid");
                adv->mt_id = new_mt_id;
                CDEBUG_LOG("ideaid_id[%lu], ori_mt_id[%d], transfered to new mt_id[%d]", adv->idea_id, adv->ori_mt_id, adv->mt_id);
                break;
            case APP_DOWNLOAD_LARGE_PIC_STYLENO:
                if (g_switches_on(mt_product_type)) {
                    adv->mt_product_type = MT_PT_BIG_VIDEO_DOWNLOAD_TRANSFER_LARGE_PIC_DOWNLOAD;
                }
                del_json_key(json_dict, "duration");
                del_json_key(json_dict, "poster");
                del_json_key(json_dict, "video_url");
                del_json_key(json_dict, "videoid");
                adv->mt_id = new_mt_id;
                CDEBUG_LOG("ideaid_id[%lu], ori_mt_id[%d], transfered to new mt_id[%d]", adv->idea_id, adv->ori_mt_id, adv->mt_id);
                break;
            default:
                CWARNING_LOG("adv[%lu] run unrecognized mt_id[%d]", adv->idea_id, adv->mt_id);
                break;
        }
    } catch (const bsl::Exception &cre) {
        CWARNING_LOG("bsl except msg:%s", cre.what());
        CWARNING_LOG("bsl except stack:%s", cre.stack());
    } catch (const std::exception &cre) {
        CWARNING_LOG("std except msg:%s", cre.what());
    } catch (...) {
        CWARNING_LOG("other except");
    }

    return 0;
}

int big_pic_transfer_func(
        im::remix::QueryContext* q_ctx,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t* adv,
        bsl::var::IVar& json_dict) {
    CHECK_WARNING_RETURN(q_ctx != NULL && p_resource_pool != NULL);

    if (adv->mt_id != SB_WAP_BIG_PIC_STYLENO) {
        return 0;
    }
    int new_mt_id = get_new_mt_id(adv->mt_id, adv->cmatch);
    char trans_mtid[20] = {'\0'};
    if (new_mt_id == -1) {
        return 0;
    }

    try {
        switch (new_mt_id) {
            case SB_WAP_SINGLE_PIC_STYLENO:
                if (g_switches_on(mt_product_type)) {
                    adv->mt_product_type = MT_PT_BIG_PIC_TRANSFER_SINGLE_PIC;
                }
                adv->mt_id = new_mt_id;
                CDEBUG_LOG("ideaid_id[%lu], ori_mt_id[%d], transfered to new mt_id[%d]", adv->idea_id, adv->ori_mt_id, adv->mt_id);
                break;
            case TB_APP_NEW_SUSPENSION_BALL:
                if (!g_switches_on(is_suspension_ball)) {
                    break;
                }
                if (g_switches_on(mt_product_type)) {
                    adv->mt_product_type = MT_PT_BIG_PIC_TRANS_SUSPENSION_BALL;
                }
                if (!json_dict["mt"].is_null()) {
                    snprintf(trans_mtid, sizeof(trans_mtid), "%d", new_mt_id);
                    json_dict["mt"] =  p_resource_pool->create<bsl::var::String>(trans_mtid);
                    CDEBUG_LOG("after replace mt[%s]", json_dict["mt"].c_str());
                }
                adv->mt_id = new_mt_id;
                CDEBUG_LOG("ideaid_id[%lu], ori_mt_id[%d], transfered to new mt_id[%d]", adv->idea_id, adv->ori_mt_id, adv->mt_id);
                break;
            default:
                CWARNING_LOG("adv[%lu] run unrecognized mt_id[%d]", adv->idea_id, adv->mt_id);
                break;
        }
    } catch (const bsl::Exception &cre) {
        CWARNING_LOG("bsl except msg:%s", cre.what());
        CWARNING_LOG("bsl except stack:%s", cre.stack());
    } catch (const std::exception &cre) {
        CWARNING_LOG("std except msg:%s", cre.what());
    } catch (...) {
        CWARNING_LOG("other except");
    }

    return 0;
}

int pic3_transfer_func(
        im::remix::QueryContext* q_ctx,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t* adv,
        bsl::var::IVar& json_dict) {
    CHECK_WARNING_RETURN(q_ctx != NULL && p_resource_pool != NULL);

    if (adv->mt_id != SB_WAP_MULTI_PIC_STYLENO) {
        return 0;
    }
    int new_mt_id = get_new_mt_id(adv->mt_id, adv->cmatch);
    if (new_mt_id == -1) {
        return 0;
    }

    try {
        switch (new_mt_id) {
            case SB_WAP_SINGLE_PIC_STYLENO:
            case BES_BANNER:
                {
                    bsl::var::Array& new_pic_array = p_resource_pool->create<bsl::var::Array>();
                    new_pic_array.clear();
                    bsl::var::Dict& pic_dict = p_resource_pool->create<bsl::var::Dict>();
                    pic_dict.clear();
                    if (adv->material_status == 1 && !adv->material_vec.empty() && !adv->material_vec[0].empty()) {
                        pic_dict["image"] = p_resource_pool->create<bsl::var::String>(adv->material_vec[0].c_str());
                    } else {
                        CDEBUG_LOG("material is empty or material_status is 0");
                        return false;
                    }
                    new_pic_array[0] = pic_dict;
                    json_dict["pictures"] = new_pic_array;
                    adv->mt_id = new_mt_id;
                    CDEBUG_LOG("ideaid_id[%lu], ori_mt_id[%d], transfered to new mt_id[%d]", adv->idea_id, adv->ori_mt_id, adv->mt_id);
                    adv->mt_product_type = MT_PT_BES_PIC_BANNER_TRANSFER;
                    break;
                }
            default:
                CWARNING_LOG("adv[%lu] run unrecognized mt_id[%d]", adv->idea_id, adv->mt_id);
                break;
        }
    } catch (const bsl::Exception &cre) {
        CWARNING_LOG("bsl except msg:%s", cre.what());
        CWARNING_LOG("bsl except stack:%s", cre.stack());
    } catch (const std::exception &cre) {
        CWARNING_LOG("std except msg:%s", cre.what());
    } catch (...) {
        CWARNING_LOG("other except");
    }
    return 0;
}

bool is_abnormal_pic_size(advt_data_t* adv) {
    if (NULL == adv) {
        return false;
    }
    uint32_t width = adv->ad_pic_width;
    uint32_t height = adv->ad_pic_height;
    if (height == 0 || width == 0) {
        CWARNING_LOG("width[%u] or height[%u] is zero");
        return false;
    }
    if (abs(width / height - 2.0) < PIC_SIZE_RATIO_ERR) {
        CDEBUG_LOG("cur_idea[%lu], width[%u], height[%u] is abnormal pic_size",
                adv->idea_id, width, height);
        return true;
    }
    CDEBUG_LOG("cur_idea[%lu], width[%u], height[%u] is not abnormal pic_size",
            adv->idea_id, width, height);
    return false;
}

bool is_need_download_mt_process(
        advt_data_t* adv,
        im::remix::QueryContext* q_ctx) {
    if (adv == NULL){
        CWARNING_LOG("adv is null");
        return false;
    }

    if (q_ctx == NULL) {
        CWARNING_LOG("ctx is null");
        return false;
    }

    if (!is_cmatch_in_download_pic_3to1_cmatch_id(adv->cmatch, 0)) {
        CDEBUG_LOG("cmatch[%lu] not in download_pic_3to1_cmatch_id list", adv->cmatch);
        return false;
    }

    if (adv->mt_id != APP_DOWNLOAD_MULTI_PIC_STYLENO){
        CDEBUG_LOG("adv[%lu] is not a down_multi_pic, it's mt_is is [%lu]", adv->idea_id, adv->mt_id);
        return false;
    }

    return true;
}

bool is_cmatch_in_download_pic_3to1_cmatch_id(
        int cmatch_id,
        int pic_3to1_cmatch_info_index) {
    std::string pic_3to1_cmatch_id = "";
    if (pic_3to1_cmatch_info_index < PD()->pic_3to1_cmatch_info_conf->pic_3to1_cmatch_info_size()) {
        pic_3to1_cmatch_id = PD()->pic_3to1_cmatch_info_conf->pic_3to1_cmatch_info(pic_3to1_cmatch_info_index).download_pic_3to1_cmatch_id();
    }
    if (pic_3to1_cmatch_id.empty()) {
        CDEBUG_LOG("pic 3to1 cmatch_id list is empty");
        return false;
    }
    std::vector<std::string> cmatch_vector;
    str_to_str_array(pic_3to1_cmatch_id, ',', cmatch_vector);
    for (size_t i = 0; i < cmatch_vector.size(); ++i) {
        try {
            if (cmatch_id == boost::lexical_cast<uint32_t>(cmatch_vector[i].c_str())) {
                CDEBUG_LOG("cmatch_id[%d] can do download_pic_3to1 strategy", cmatch_id);
                return true;
            }
        } catch (const boost::bad_lexical_cast &e) {
            CFATAL_LOG("exception:%s", e.what());
            continue;
        }
    }
    return false;
}

int get_adcpm_feas_adcpm_by_rl(
        im::remix::QueryContext* q_ctx,
        advt_data_t* adv_data,
        std::map<std::string, std::string>& fea_key_value,
        std::vector<std::string>& adcpm_fea_vec) {

    if (q_ctx == NULL || adv_data == NULL) {
        CDEBUG_LOG("ctx or adv_data is null");
        return -1;
    }

    char value_buf[NORMAL_BUFFER_LEN] = {'\0'};
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;

    for (int i = 0; i < adcpm_fea_vec.size(); ++i) {
        std::string adcpm_fea = adcpm_fea_vec[i];
        value_buf[0] = '\0';

        if (adcpm_fea == "ideaid") {
            //snprintf(value_buf, NORMAL_BUFFER_LEN, "%d", adv_data->idea_id);
            //fea_key_value[adcpm_fea] = value_buf;
            fea_key_value[adcpm_fea] = predict::get_ideaid(q_ctx, adv_data);
        }
        else if (adcpm_fea == "tu") {
            fea_key_value[adcpm_fea] = predict::get_tu(q_ctx);
        }
        else if (adcpm_fea == "planid") {
            //snprintf(value_buf, NORMAL_BUFFER_LEN, "%d", adv_data->plan_id);
            //fea_key_value[adcpm_fea] = value_buf;
            fea_key_value[adcpm_fea] = predict::get_planid(q_ctx, adv_data);
        }
        else if (adcpm_fea == "userid") {
            //snprintf(value_buf, NORMAL_BUFFER_LEN, "%d", adv_data->user_id);
            //fea_key_value[adcpm_fea] = value_buf;
            fea_key_value[adcpm_fea] = predict::get_userid(q_ctx, adv_data);
        }
        else if (adcpm_fea == "match_type") {
            //snprintf(value_buf, NORMAL_BUFFER_LEN, "%d", adv_data->match_type);
            //fea_key_value[adcpm_fea] = value_buf;
            fea_key_value[adcpm_fea] = predict::get_match_type(q_ctx, adv_data);
        }
        else if (adcpm_fea == "title") {
            //fea_key_value[adcpm_fea] = adv_data->ori_title;
            fea_key_value[adcpm_fea] = predict::get_title(q_ctx, adv_data);
        }
        else if (adcpm_fea == "brand") {
            //fea_key_value[adcpm_fea] = adv_data->brand;
            fea_key_value[adcpm_fea] = predict::get_brand(q_ctx, adv_data);
        } else if (adcpm_fea == "user_gender") {
            //snprintf(value_buf, NORMAL_BUFFER_LEN, "%u", TD(q_ctx).gender_id);
            //fea_key_value[adcpm_fea] = value_buf;
            fea_key_value[adcpm_fea] = predict::get_gender_id(q_ctx);
        } else if (adcpm_fea == "user_age") {
            //snprintf(value_buf, NORMAL_BUFFER_LEN, "%u", TD(q_ctx).age_id);
            //fea_key_value[adcpm_fea] = value_buf;
            fea_key_value[adcpm_fea] = predict::get_age_id(q_ctx);
        } else if (adcpm_fea == "cuid") {
            //fea_key_value[adcpm_fea] = TD(q_ctx).aspreq_data.mob_ecrypted_cuid;
            fea_key_value[adcpm_fea] = predict::get_cuid(q_ctx);
        } else if (adcpm_fea == "deviceid") {
            fea_key_value[adcpm_fea] = predict::get_bes_dev_md5(q_ctx);
        } else if (adcpm_fea == "week") {
            fea_key_value[adcpm_fea] = predict::get_weekday(q_ctx, adv_data);
        } else if (adcpm_fea == "hour") {
            fea_key_value[adcpm_fea] = predict::get_day_hour(q_ctx);
        } else if (adcpm_fea == "wosid") {
            fea_key_value[adcpm_fea] = predict::get_wosid(q_ctx);
        } else if (adcpm_fea == "wnettype") {
            fea_key_value[adcpm_fea] = predict::get_wnettype(q_ctx);
        } else if (adcpm_fea == "bid") {
            // 20
            uint32_t bid_level = adv_data->bid / 20;
            snprintf(value_buf, NORMAL_BUFFER_LEN, "%u", bid_level);
            fea_key_value[adcpm_fea] = value_buf;
        } else if (adcpm_fea == "mt_id") {
            fea_key_value[adcpm_fea] = predict::get_ori_mtid(q_ctx, adv_data);
        } else if (adcpm_fea == "bid_type") {
            fea_key_value[adcpm_fea] = predict::get_bid_type(q_ctx, adv_data);
        }
        else {
            continue;
        }

        if (fea_key_value.find(adcpm_fea) != fea_key_value.end()) {
            CDEBUG_LOG("adcpm_fea[%s] value[%s] push in fea_key_value",
                adcpm_fea.c_str(), fea_key_value[adcpm_fea].c_str());
         }
    }
    return 0;
}

uint64_t get_sign_adcpm_by_rl(const char *val, int slot) {
    char key_buf[MAX_FEA_KEY];
    snprintf(key_buf, MAX_FEA_KEY, "S{%s}:{%d}", val, slot);
    uint32_t signs[2];
    creat_sign_fs64(key_buf, strlen(key_buf), &signs[0], &signs[1]);
    uint64_t result = (uint64_t)signs[0] << 32 | (uint64_t)signs[1];
    return result;
}

std::map<int, uint64_t> get_sign_map_adcpm_by_rl(
        std::map<std::string, 
        std::string>& fea_key_value,
        yacl::YaclConfPtr<AdcpmFeaSignConf>& fea_sign_conf) {
    int feature_list_size = fea_sign_conf->adcpm_fea_sign_desc_size();
    std::map<int, uint64_t> feaname2sign;
    CDEBUG_LOG("get_sign_map feature_list_size[%d]", feature_list_size);
    for (int i = 0; i < feature_list_size; ++i) {
        const AdcpmFeaSignDesc *cur_fea_desc = &fea_sign_conf->adcpm_fea_sign_desc(i);

        std::string fea_name = cur_fea_desc->name();
        int cur_slot = cur_fea_desc->slot();
        CDEBUG_LOG("get adcpm_fea_sign_desc name[%s] slot[%d]", fea_name.c_str(), cur_slot);
        std::string cur_fea_val;
        if (cur_fea_desc->is_latent_fea()) {
            continue;
        }
        bool is_fea_empty = true;
        if (cur_fea_desc->is_combined_fea() == 0) { // single feature
            cur_fea_val = fea_key_value[fea_name];
            CDEBUG_LOG("get single feature value name[%s] value[%s]", fea_name.c_str(), cur_fea_val.c_str());
            if (cur_fea_val != "") {
                is_fea_empty = false;
            }
        } // if single feature

        if (cur_fea_desc->is_combined_fea() == 1) { // combined feature
            std::vector<std::string> fea_name_arr;
            //boost::split(fea_name_arr, fea_name, boost::is_any_of("-"));
            str_to_str_array(fea_name, '-', fea_name_arr);
            for (int j = 0; j < fea_name_arr.size(); ++j) {
                std::string cur_comp_fea_val = fea_key_value[fea_name_arr[j]];
                if (j == 0) {
                    cur_fea_val = cur_comp_fea_val;
                } else {
                    cur_fea_val += "-" + cur_comp_fea_val;
                }
                if (cur_comp_fea_val != "") {
                    is_fea_empty = false;
                }
            }
            CDEBUG_LOG("get combine feature value name[%s] value[%s]", fea_name.c_str(), cur_fea_val.c_str());
        } // if combined feature

        if (!is_fea_empty) {
            uint64_t cur_sign = get_sign_adcpm_by_rl(cur_fea_val.c_str(), cur_slot);
            CDEBUG_LOG("fea_name[%s] fea_val[%s] slot[%u] sign[%lu]",
                    fea_name.c_str(), cur_fea_val.c_str(), cur_slot, cur_sign);
            feaname2sign.insert(std::pair<int, uint64_t>(cur_slot, cur_sign));
        }

    }
    return feaname2sign;
}

// bes adcpm by rl
extern char BES_ADCPM_FEA_DICT_POST[];
int set_adcpm_for_adx_by_rl(im::remix::QueryContext* q_ctx, advt_data_t* adv) {

    CHECK_WARNING_RETURN(NULL != q_ctx);

    CDEBUG_LOG("set_adcpm_for_adx_by_rl start ...");

    // read params conf
    ThreadData& td = TD(q_ctx);
    if (!td.src_info) {
        return -1;
    }
    const SrcParams* src_params_p = &td.src_info->src_params();


    // read feature conf
    int feature_list_size = PD()->adcpm_fea_sign_conf->adcpm_fea_sign_desc_size();
    std::vector<std::string> adcpm_fea_vec;
    for (int i = 0; i < feature_list_size; ++i) {
        const AdcpmFeaSignDesc *cur_fea_desc = &PD()->adcpm_fea_sign_conf->adcpm_fea_sign_desc(i);
        if (cur_fea_desc->is_combined_fea() == 0) {
            std::string fea_name = cur_fea_desc->name();
            adcpm_fea_vec.push_back(fea_name);
            CDEBUG_LOG("adcpm_fea_vec add %s", fea_name.c_str());
        }
    }

    // 0. filter
    if (src_params_p->is_adcpm_by_rl_filter() &&
        (adv->adcpm_type == ESHOW_NOT_OK_AND_SHOW ||
         adv->adcpm_type == ESHOW_NOT_OK_BUT_PASS ||
         adv->adcpm_type == RATIO_SDT_NOT_OK ||
         adv->adcpm_type == CAL_BY_FUNC)) {
        CDEBUG_LOG("new adv[%lu] filter adcpm rl by adcpm_type[%u]", adv->idea_id, adv->adcpm_type);
        return 0;
    }

    std::map<std::string, std::string> fea_key_value;
    std::map<int, uint64_t> fea_key_sign;

    // 1. get ori single feature
    CDEBUG_LOG("set_adcpm_for_adx_by_rl get feature sign ...");

    if (0 == get_adcpm_feas_adcpm_by_rl(q_ctx, adv, fea_key_value, adcpm_fea_vec)) {
        CDEBUG_LOG("adv[%lu] get ad features succeed", adv->idea_id);
    }
    else {
        CDEBUG_LOG("adv[%lu] get ad features failed", adv->idea_id);
        return 0;
    }

    // 2. get feature sign
    fea_key_sign = get_sign_map_adcpm_by_rl(fea_key_value, PD()->adcpm_fea_sign_conf);
    //for (map<int, uint64_t>::iterator iter = fea_key_sign.begin(); iter != fea_key_sign.end(); iter++) {
    //    CDEBUG_LOG("adv[%lu] get ad features slot[%d] feasign[%lu]", adv->idea_id, iter->first, iter->second);
    //}

    // 3. find w in dict
    CDEBUG_LOG("get w in dict");
    const feed::feedas::new_dict::z::BesAdcpmFeaDictPost::V* bes_adcpm_fea_dict_post_ptr = NULL;
    for (map<int, uint64_t>::iterator map_iter = fea_key_sign.begin(); map_iter != fea_key_sign.end(); ++map_iter) {
        CDEBUG_LOG("adv[%lu] get ad features key[%d:%lu] by dict", adv->idea_id, map_iter->first, map_iter->second);
        char fea_key[MAX_FEA_KEY];
        snprintf(fea_key, MAX_FEA_KEY, "%d:%lu", map_iter->first, map_iter->second);
        if ((bes_adcpm_fea_dict_post_ptr = BesAdcpmFeaDictPost::seek(fea_key)) != NULL) {
            CDEBUG_LOG("fea_key[%s] found in dict, fea_ratio is %f", fea_key, bes_adcpm_fea_dict_post_ptr->fea_ratio());
            adv->fea_ratio_sum += bes_adcpm_fea_dict_post_ptr->fea_ratio();
        }
    }

    // 4. min ratio limit
    float ratio_k = src_params_p->adcpm_by_rl_ratio_k();
    float adcpm_ratio = ratio_k * (1 / (1 + exp(-1 * adv->fea_ratio_sum)));

    if (src_params_p->is_adcpm_by_rl_having_min_ratio()) {
        float min_ratio = src_params_p->adcpm_by_rl_min_ratio();;
        CDEBUG_LOG("new judge adcpm_ratio[%f], min_ratio[%f]", adcpm_ratio, min_ratio);
        if (adcpm_ratio < min_ratio) {
            adcpm_ratio = min_ratio;
            CDEBUG_LOG("new do adcpm_ratio[%f], min_ratio[%f]", adcpm_ratio, min_ratio);
        }
    }

    CDEBUG_LOG("before cal adcpm_ratio, origin adcpm_ratio is %f", adv->ad_cpm_ratio());
    // 5. cal adcpm_ratio
    if (src_params_p->is_adcpm_by_rl_cover_ratio()) {
        adv->ad_cpm_ratio = adcpm_ratio;
        CDEBUG_LOG("new is ratio cover ad_cpm_ratio[%f]", adv->ad_cpm_ratio());
    } else {
        adv->ad_cpm_ratio = adv->ad_cpm_ratio * adcpm_ratio;
        CDEBUG_LOG("new is not ratio cover ad_cpm_ratio[%f]", adv->ad_cpm_ratio());
    }
    CDEBUG_LOG("set_adcpm_for_adx_by_rl cal final adcpm_ratio: [%f]", adv->ad_cpm_ratio());
    adv->adcpm_type = CAL_BY_RL;

    return 0;
}

// BES再营销的报价字典
char BES_REMARKET_APPSID_TO_ADCPM_DICT[] = "bes_remarket_appsid_to_adcpm_dict";
char BES_REMARKET_APPSID_TO_ADCPM_NEW_DICT[] = "bes_remarket_appsid_to_adcpm_new_dict";
int pack_advlist_to_src(
        im::remix::QueryContext *q_ctx, src_adv_t& src_info, adv_list_t& show_list) {
    CHECK_WARNING_RETURN(NULL != q_ctx);
    adv_list_t::iterator it = show_list.begin();
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    int rank = 0;
    if (g_switches_on(calc_ad_cpm)) {
        uint64_t first_ad_cpm = 0;
        for (; it != show_list.end(); ++it) {
            if ((*it)->cmatch == src_info.cmatch) {
                src_info.src_advlist.insert_adv(*it);
                {
                    // bes ad_cpm fix
                    (*it)->rank = ++rank;
                    CDEBUG_LOG("ad_cpm_fix_bes src_id[%d] cmatch[%d] pack adv[%lu] rank[%d] price[%lu]",
                            src_info.src_id, src_info.cmatch, (*it)->idea_id, rank, (*it)->price());

                    {
                        CDEBUG_LOG("is bes or real_ad_cpm src_id[%d] pack adv[%lu]", src_info.src_id, (*it)->idea_id);
                        uint64_t final_ad_cpm = 0;
                        if (g_switches_on(bes_third_adx_calc_cpm_by_bid) && !g_switches_on(bes_third_adx_update_fix) &&
                            (is_src_in_config(PD()->global_params_conf->bes_third_adx_srcids(), TD(q_ctx).aspreq_data.src_id[0])) &&
                            (is_string_in_config(PD()->global_params_conf->bes_third_adx_appsids(),
                                        TD(q_ctx).aspreq_data.chargelog[0].app_sid))) {
                            if ((*it)->bid_type == CPM_BID_TYPE
                                    || (*it)->ocpm_level == FROM_OCPC_SECOND_LEVEL) {
                                final_ad_cpm = (uint64_t)((*it)->bid * (Q_FACTOR / 1000));
                                CDEBUG_LOG("label3 adv[%lu] bid_type[%u] ocpm_level[%u]",
                                        (*it)->idea_id, (*it)->bid_type, (*it)->ocpm_level);
                            } else {
                                final_ad_cpm = (uint64_t)((*it)->bid * (*it)->ctrq); 
                                CDEBUG_LOG("not_cpm_bid: adv[%lu] bid[%lu] ctrq[%lu]",
                                    (*it)->idea_id, (*it)->bid(), (*it)->ctrq);
                            }
                            CDEBUG_LOG("calc adv[%lu] final_ad_cpm[%lu] by bid [%lu]", (*it)->idea_id, final_ad_cpm, (*it)->bid());
                        } else {
                            if ((*it)->bid_type == CPM_BID_TYPE
                                    || (*it)->ocpm_level == FROM_OCPC_SECOND_LEVEL) {
                                final_ad_cpm = (uint64_t)((*it)->price * (Q_FACTOR / 1000));
                                if (final_ad_cpm <= 0) {
                                    final_ad_cpm = (uint64_t)((*it)->bid * (Q_FACTOR / 1000));
                                }
                                CDEBUG_LOG("label3 adv[%lu] bid_type[%u] ocpm_level[%u]",
                                        (*it)->idea_id, (*it)->bid_type, (*it)->ocpm_level);
                            } else {
                                final_ad_cpm = (uint64_t)((*it)->price * (*it)->ctrq); 
                                CDEBUG_LOG("not_cpm_bid: adv[%lu] price[%lu] ctrq[%lu]",
                                    (*it)->idea_id, (*it)->price(), (*it)->ctrq);
                            }
                        }
                        (*it)->ad_cpm = final_ad_cpm;
                        CDEBUG_LOG("src_id[%d] pack adv[%lu] rank[%d] ad_cpm[%lu]",
                                src_info.src_id, (*it)->idea_id, rank, (*it)->ad_cpm);
                    }
                }
            }
            
            // 针对OCPM广告不作用ad_cpm_ratio的调整
            if ((!g_switches_on(bes_ocpc_to_ocpm_v5)) &&
                    g_switches_on(bes_ocpc_to_ocpm_v1) && 
                    (*it)->ocpm_level == FROM_OCPC_SECOND_LEVEL && 
                    (*it)->charge_mode == 4) {
                if (g_switches_on(enable_adcpm_flow_type)) {
                    if (td.bes_adcpm_flow_type == BES_ADX_FLOW || 
                            td.bes_adcpm_flow_type == BES_BIDDING_FLOW) {
                        CDEBUG_LOG("adv[%llu], ocpm_level[%u] charge_mode[%u], bidding or adx flow[%u] "
                                "not pass ad_cpm_ratio", (*it)->idea_id, (*it)->ocpm_level, (*it)->charge_mode,
                                td.bes_adcpm_flow_type);
                    } else {
                        continue;
                    }
                } else {
                    CDEBUG_LOG("adv[%llu], ocpm_level[%u] charge_mode[%u], ocpm adv pass ad_cpm_ratio ...",
                        (*it)->idea_id, (*it)->ocpm_level, (*it)->charge_mode);
                    continue;
                }
            } else {
                CDEBUG_LOG("adv[%llu], ocpm_level[%u] charge_mode[%u] flow_type[%u], ocpm all use ratio",
                        (*it)->idea_id, (*it)->ocpm_level, (*it)->charge_mode, td.bes_adcpm_flow_type);
            }        
                                
            if (g_switches_on(is_adcpm_by_rl) && 
                (is_src_in_config(PD()->global_params_conf->adcpm_by_rl_srcids(), TD(q_ctx).aspreq_data.src_id[0])) &&
                (is_string_in_config(PD()->global_params_conf->adcpm_by_rl_tus(), TD(q_ctx).aspreq_data.chargelog[0].tu))) {
                CDEBUG_LOG("do set_adcpm_for_adx_by_rl for adv[%lu]", (*it)->idea_id);
                set_adcpm_for_adx_by_rl(q_ctx, *it); 
            }               
                                
            //adjust ad_cpm for appointed cmatch or user_id or ftype
            if (g_switches_on(adjust_ad_cpm_cmatch_user_id)){
                CDEBUG_LOG("adjust ad_cpm using ratio: [%0.1f]",(*it)->ad_cpm_ratio());
                uint64_t ad_cpm_before = (*it)->ad_cpm;
                (*it)->bes_ori_ad_cpm = (*it)->ad_cpm;
                (*it)->ad_cpm = static_cast<uint64_t>((*it)->ad_cpm * (*it)->ad_cpm_ratio);
                CDEBUG_LOG("ad cpm ratio: ad_cpm[%u], ad_cpm_before[%u], ad_cpm_ratio[%0.1f]",
                (*it)->ad_cpm, ad_cpm_before, (*it)->ad_cpm_ratio());
            }   
            else{
                CDEBUG_LOG("adjust_ad_cpm_cmatch_user_id switches closed");
            }

            // 针对BES流量的再营销广告, 针对特殊的appsid直接赋值报价值
            if (g_switches_on(bes_remark_adcpm_update_v1) &&
                    (is_intvalue_in_config(
                        PD()->global_params_conf->bes_remarket_miningtype_list(), (*it)->mining_type) || 
                     (g_switches_on(auto_media_update_feedas_v6) && is_intvalue_in_config(
                        PD()->global_params_conf->automedia_fixed_adcpm_mining_type_list(), (*it)->mining_type))
                    )
            ) {
                
                CDEBUG_LOG("bes_remark_adcpm_update_v1: adv[%llu] mining_type[%u] ad_cpm[%u]", 
                        (*it)->idea_id, (*it)->mining_type, (*it)->ad_cpm);

                feedas::dict::BesRemarketAppsidToAdcpmDict result_dict;
    
                const uint32_t cmatch = td.aspreq_data.cmatch[0];
                const char* app_sid = td.aspreq_data.chargelog[0].app_sid;
                const char* tu = td.aspreq_data.chargelog[0].tu;
                const feed::feedas::new_dict::z::BesRemarketAppsidToAdcpmNewDict::V* result_dict_ptr = NULL;
                if (g_switches_on(bes_remark_adcpm_update_v2)) {
                    if ((result_dict_ptr = BesRemarketAppsidToAdcpmNewDict::seek(cmatch, tu)) != NULL) {
                        (*it)->ad_cpm = result_dict_ptr->adcpm();
                        CDEBUG_LOG("bes_remark_adcpm_update_v2: cmatch[%lu] tu[%s] find adcpm[%lu]",
                                cmatch, tu, result_dict_ptr->adcpm());

                    } else if ((result_dict_ptr = BesRemarketAppsidToAdcpmNewDict::seek(cmatch, app_sid)) != NULL) {
                        (*it)->ad_cpm = result_dict_ptr->adcpm();
                        CDEBUG_LOG("bes_remark_adcpm_update_v2: cmatch[%lu] app_sid[%s] find adcpm[%lu]",
                                cmatch, app_sid, result_dict_ptr->adcpm());

                    } else if ((result_dict_ptr = BesRemarketAppsidToAdcpmNewDict::seek(cmatch, "0")) != NULL) {
                        (*it)->ad_cpm = result_dict_ptr->adcpm();
                        CDEBUG_LOG("bes_remark_adcpm_update_v2: cmatch[%lu] [0] find adcpm[%lu]",
                                cmatch, result_dict_ptr->adcpm());

                    }
                } else {
                    if (xbuiltin::RESULT_FOUND == MDict::seek<BES_REMARKET_APPSID_TO_ADCPM_DICT, 
                            feedas::dict::BesRemarketAppsidToAdcpmDict>(
                                TD(q_ctx).aspreq_data.chargelog[0].app_sid, &result_dict)) {

                        uint64_t remarket_adcpm = result_dict.adcpm();
                        (*it)->ad_cpm = remarket_adcpm;
                    
                        CDEBUG_LOG("bes_remark_adcpm_update_v1: app_sid[%s] find adcpm[%lu]", 
                            TD(q_ctx).aspreq_data.chargelog[0].app_sid, remarket_adcpm);
                    }
                }
                    
                (*it)->adcpm_type = BES_REMARKET_ADCPM;
                CDEBUG_LOG("bes_remark_adcpm_update_v1: adv[%llu] mining_type[%u] ad_cpm[%lu] adcpm_type[%u]",
                        (*it)->idea_id, (*it)->mining_type, (*it)->ad_cpm, (*it)->adcpm_type);
            }

            // tu * 客户 * roiq分桶 调整报价，仅影响外部报价adcpm
            if (g_switches_on(enable_adjust_tu_user_roiq_adcpm)) {
                adjust_adcpm_by_tu_user_roiq(q_ctx, *it);
            }
        }
    } else {
        for (; it != show_list.end(); ++it) {
            if ((*it)->cmatch == src_info.cmatch) {
                src_info.src_advlist.insert_adv(*it);
                (*it)->rank = ++rank;
                CDEBUG_LOG("src_id[%d] pack adv[%lu] rank[%d]", src_info.src_id, (*it)->idea_id, rank);
            }
        }
    }

    if (g_switches_on(proctect_ad_cpm_by_mincpm) &&
            !g_switches_on(proctect_ad_cpm_by_mincpm_fix)) {
        ProtectAdcpm(q_ctx, show_list);
    }
    return 0;
}

char BES_TU_USER_ROIQ_ADCPM_DICT[] = "bes_tu_user_roiq_adcpm_dict";
int adjust_adcpm_by_tu_user_roiq(im::remix::QueryContext *q_ctx, advt_data_t* adv) {
    CHECK_WARNING_RETURN(NULL != q_ctx);

    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    uint32_t cmatch = aspreq_data.cmatch[0];
    const char* app_sid = td.aspreq_data.chargelog[0].app_sid;
    const char* tu = aspreq_data.chargelog[0].tu;
    uint64_t user_id = (uint64_t)(adv->user_id);
    uint64_t plan_id = adv->plan_id;
    uint64_t unit_id = adv->unit_id;
    uint64_t idea_id = adv->idea_id;
    uint32_t roiq = adv->roiq;
    uint32_t trans_type = adv->trans_type;
    static const std::string ALL_KEY_CL = "*";

    // get adcpm info
    const feed::feedas::new_dict::z::BesTuUserRoiqAdcpmDict::V* bes_tu_user_roiq_adcpm_ptr = NULL;
    if ((bes_tu_user_roiq_adcpm_ptr = BesTuUserRoiqAdcpmDict::seek(
                                        cmatch, app_sid, tu, unit_id, trans_type)) != NULL) {
        CDEBUG_LOG("cmatch[%u] app_sid[%s] tu[%s] unit_id[%lu] trans_type[%u] hit dict",
                            cmatch, app_sid, tu, unit_id, trans_type);
    } else if ((bes_tu_user_roiq_adcpm_ptr = BesTuUserRoiqAdcpmDict::seek(
                                        cmatch, app_sid, tu, plan_id, trans_type)) != NULL) {
        CDEBUG_LOG("cmatch[%u] app_sid[%s] tu[%s] plan_id[%lu] trans_type[%u] hit dict",
                            cmatch, app_sid, tu, plan_id, trans_type);
    } else if ((bes_tu_user_roiq_adcpm_ptr = BesTuUserRoiqAdcpmDict::seek(
                                        cmatch, app_sid, tu, user_id, trans_type)) != NULL) {
        CDEBUG_LOG("cmatch[%u] app_sid[%s] tu[%s] user_id[%lu] trans_type[%u] hit dict",
                            cmatch, app_sid, tu, user_id, trans_type);
    } else if ((bes_tu_user_roiq_adcpm_ptr = BesTuUserRoiqAdcpmDict::seek(
                                        cmatch, app_sid, tu, 0, trans_type)) != NULL) {
        CDEBUG_LOG("cmatch[%u] app_sid[%s] tu[%s] trans_type[%u] hit dict",
                            cmatch, app_sid, tu, trans_type);
    } else if ((bes_tu_user_roiq_adcpm_ptr = BesTuUserRoiqAdcpmDict::seek(
                                        cmatch, app_sid, ALL_KEY_CL.c_str(), unit_id, trans_type)) != NULL) {
        CDEBUG_LOG("cmatch[%u] app_sid[%s] unit_id[%lu] trans_type[%u] hit dict",
                            cmatch, app_sid, unit_id, trans_type);
    } else if ((bes_tu_user_roiq_adcpm_ptr = BesTuUserRoiqAdcpmDict::seek(
                                        cmatch, app_sid, ALL_KEY_CL.c_str(), plan_id, trans_type)) != NULL) {
        CDEBUG_LOG("cmatch[%u] app_sid[%s] plan_id[%lu] trans_type[%u] hit dict",
                            cmatch, app_sid, plan_id, trans_type);
    } else if ((bes_tu_user_roiq_adcpm_ptr = BesTuUserRoiqAdcpmDict::seek(
                                        cmatch, app_sid, ALL_KEY_CL.c_str(), user_id, trans_type)) != NULL) {
        CDEBUG_LOG("cmatch[%u] app_sid[%s] user_id[%lu] trans_type[%u] hit dict",
                            cmatch, app_sid, user_id, trans_type);
    } else if ((bes_tu_user_roiq_adcpm_ptr = BesTuUserRoiqAdcpmDict::seek(
                                        cmatch, app_sid, ALL_KEY_CL.c_str(), 0, trans_type)) != NULL) {
        CDEBUG_LOG("cmatch[%u] app_sid[%s] trans_type[%u] hit dict",
                            cmatch, app_sid, trans_type);
    } else if ((bes_tu_user_roiq_adcpm_ptr = BesTuUserRoiqAdcpmDict::seek(
                                        cmatch, ALL_KEY_CL.c_str(), ALL_KEY_CL.c_str(), unit_id, trans_type)) != NULL) {
        CDEBUG_LOG("cmatch[%u] unit_id[%lu] trans_type[%u] hit dict",
                            cmatch, unit_id, trans_type);
    } else if ((bes_tu_user_roiq_adcpm_ptr = BesTuUserRoiqAdcpmDict::seek(
                                        cmatch, ALL_KEY_CL.c_str(), ALL_KEY_CL.c_str(), plan_id, trans_type)) != NULL) {
        CDEBUG_LOG("cmatch[%u] plan_id[%lu] trans_type[%u] hit dict",
                            cmatch, plan_id, trans_type);
    } else if ((bes_tu_user_roiq_adcpm_ptr = BesTuUserRoiqAdcpmDict::seek(
                                        cmatch, ALL_KEY_CL.c_str(), ALL_KEY_CL.c_str(), user_id, trans_type)) != NULL) {
        CDEBUG_LOG("cmatch[%u] user_id[%lu] trans_type[%u] hit dict",
                            cmatch, user_id, trans_type);
    } else if ((bes_tu_user_roiq_adcpm_ptr = BesTuUserRoiqAdcpmDict::seek(
                                        cmatch, ALL_KEY_CL.c_str(), ALL_KEY_CL.c_str(), 0, trans_type)) != NULL) {
        CDEBUG_LOG("cmatch[%u] trans_type[%u] hit dict",
                            cmatch, trans_type);
    } else {
        CDEBUG_LOG("cmatch[%u] app_sid[%s] tu[%s] "
                            "unit_id[%lu] plan_id[%lu] user_id[%lu] "
                            "trans_type[%u] not hit adcpm_dict",
                            cmatch, app_sid, tu, 
                            unit_id, plan_id, user_id, trans_type);
        return 0;
    }

    for (size_t i = 0; i < bes_tu_user_roiq_adcpm_ptr->roiq_adcpm_info_size(); i++) {
        uint64_t roiq_left = bes_tu_user_roiq_adcpm_ptr->roiq_adcpm_info(i).roiq_left();
        uint64_t roiq_right = bes_tu_user_roiq_adcpm_ptr->roiq_adcpm_info(i).roiq_right();

        if (roiq >= roiq_left && roiq < roiq_right) {
            float adcpm_ratio = bes_tu_user_roiq_adcpm_ptr->roiq_adcpm_info(i).adcpm_ratio();
            uint64_t adcpm_delta = bes_tu_user_roiq_adcpm_ptr->roiq_adcpm_info(i).adcpm_delta();
            uint64_t max_adcpm = bes_tu_user_roiq_adcpm_ptr->roiq_adcpm_info(i).max_adcpm();
            if (max_adcpm == 0) {
                max_adcpm = UINT64_MAX;
            }

            uint64_t ori_adcpm = adv->ad_cpm;
            if (g_switches_on(fix_add_ad_cpm_ratio)) {
                CDEBUG_LOG("before fix adv[%llu] ad_cpm_ratio[%.2f]", adv->idea_id, adv->ad_cpm_ratio());
                adv->ad_cpm_ratio *= adcpm_ratio;
                CDEBUG_LOG("after fix adv[%llu] ad_cpm_ratio[%.2f]", adv->idea_id, adv->ad_cpm_ratio());
            }
            adv->ad_cpm = (uint64_t)(adv->ad_cpm * adcpm_ratio) + adcpm_delta;
            if (adv->ad_cpm > max_adcpm) {
                adv->ad_cpm = max_adcpm;
            }
            CDEBUG_LOG("cmatch[%u] app_sid[%s] tu[%s] trans_type[%u] roiq[%lu] "
                                "adcpm_ratio[%f] adcpm_delta[%u] max_adcpm[%u] "
                                "ori_adcpm[%lu] adcpm[%lu]",
                                cmatch, app_sid, tu, trans_type, roiq,
                                adcpm_ratio, adcpm_delta, max_adcpm,
                                ori_adcpm, adv->ad_cpm);
            break;
        }
    }
    return 0;
}

int convert_miniprogram_format(
        im::remix::QueryContext *q_ctx,
        bsl::var::IVar& newstyle_ivar,
        advt_data_t& adv_data,
        adrest_newstyle_info_t& newstyle_item,
        bsl::ResourcePool* p_resource_pool) {
    CHECK_WARNING_RETURN(q_ctx != NULL && p_resource_pool != NULL);
    if (!newstyle_ivar.get("schema").is_null() && newstyle_ivar.get("schema").is_string()) {
        std::string schema = newstyle_ivar.get("schema").c_str();
        // miniProgramType 1:小程序 2:小游戏
        uint32_t programType;
        std::string url_prefix = "baiduboxapp://";
        if (schema.find("baiduboxapp://swan/") != std::string::npos) {
            programType = 1;
            url_prefix.append("swan/");
        } else if (schema.find("baiduboxapp://swangame/") != std::string::npos) {
            programType = 2;
            url_prefix.append("swangame/");
        } else {
            CWARNING_LOG("adv[%lu], miniprogram head invaild ,dont get miniProgramType", adv_data.idea_id);
            return -1;
        }
        newstyle_ivar["miniProgramType"] = p_resource_pool->create<bsl::var::Int32>(programType);
        CDEBUG_LOG("adv[%lu], miniProgramType create success [%d]",
                adv_data.idea_id, newstyle_ivar["miniProgramType"].to_int32());
        // appKey & pagePath
        uint32_t url_prefix_len = url_prefix.length();
        size_t begin = schema.find(url_prefix);
        uint32_t count;
        std::string appkey;
        std::string pagePath;
        if (begin != std::string::npos) {
            size_t end = schema.find("/", begin + url_prefix_len);
            if (end == std::string::npos) {
                end = schema.find("?", begin + url_prefix_len);
            }
            if (end != std::string::npos) {
                // appKey
                count = end - begin - url_prefix_len;
                if (count > 0) {
                    appkey = schema.substr(begin + url_prefix_len, count);
                }
                // pagePath
                // /or？不在最后
                if (end != (schema.length()-1)) {
                    count = schema.length() - end;
                    // pagePath第一位不能是'/' 
                    if (schema[end] == '/') {
                        pagePath = schema.substr(end + 1);
                    } else {
                        pagePath = schema.substr(end);
                    }
                }

            } else {
                // appkey结尾没有  / or ?
                count = schema.length() - (begin + url_prefix_len);
                appkey = schema.substr(begin + url_prefix_len, count);
            }
        }
        if (!appkey.empty()) {
            newstyle_ivar["appKey"] = p_resource_pool->create<bsl::var::String>(appkey.c_str());
            CDEBUG_LOG("adv[%lu], appKey create success [%s]",
                    adv_data.idea_id, newstyle_ivar["appKey"].c_str());
        } else {
            CWARNING_LOG("adv[%lu], miniprogram appKey invaild ,dont get appKey", adv_data.idea_id);
            return -1;
        }
        if (!pagePath.empty()) {
            newstyle_ivar["pagePath"] = p_resource_pool->create<bsl::var::String>(pagePath.c_str());
            CDEBUG_LOG("pagePath create success [%s]", newstyle_ivar["pagePath"].c_str());
        }
        // 删除schema字段
        newstyle_ivar.del("schema");

        //mt json打包
        bsl::AutoBuffer* p_buf = TD(q_ctx).p_auto_buf;
        p_buf->clear();
        bsl::var::JsonSerializer js;
        js.set_input_encoding(bsl::var::JsonSerializer::GBK); 
        js.serialize(newstyle_ivar, *p_buf);
        newstyle_item.mt_json = p_buf->c_str();
    }
    return 0;
}

int handle_new_format_miniprogram(
        im::remix::QueryContext *q_ctx,
        bsl::var::IVar& newstyle_ivar,
        advt_data_t& adv_data,
        adrest_newstyle_info_t& newstyle_item,
        bsl::ResourcePool* p_resource_pool) {
    CHECK_WARNING_RETURN(q_ctx != NULL && p_resource_pool != NULL);
    // appKey是必传字段，作为新方式的识别标记 
    if (newstyle_ivar["appKey"].is_null() ||
        !newstyle_ivar["appKey"].is_string() ||
        newstyle_ivar["appKey"].c_str_len() == 0  ){
        CDEBUG_LOG("this miniProgram is not new format");
        return 0;
    }
    std::string pagePath = "";
    // pagePath为选填，如果没有就创建
    if (!newstyle_ivar["pagePath"].is_null() && newstyle_ivar["pagePath"].is_string()) {
        pagePath = std::string(newstyle_ivar["pagePath"].c_str());
    }
    CDEBUG_LOG("original pagePath is [%s]", pagePath.c_str());
    // ocpc广告添加bdvid 
    if (adv_data.bid_type == OCPC_BID_TYPE) {
        // 编码bdvid
        std::string bdvid_str;
        if (g_switches_on(enable_bd_vid_v2_update)) {
            bdvid_str = "bd_vid=";
            generate_bdvid_v2(TD(q_ctx), adv_data, bdvid_str);
            CDEBUG_LOG("handle_new_format_miniprogram generate bd_vid_v2[%s] for ocpc", 
                bdvid_str.c_str());
        } else {
            bdvid_str = "bd_vid=" + generate_bdvid_for_clue(q_ctx, adv_data);
        }
        add_params_to_url(pagePath, bdvid_str);
        CDEBUG_LOG("after attach bdvid, pagePath[%s]", pagePath.c_str());
    }
    // bcp:圈广告主追加xst
    if (BcpAuthUserid::seek(adv_data.user_id) != NULL) {
        std::string xst = "xst=" + generate_xst_for_bcp(q_ctx, adv_data);
        add_params_to_url(pagePath, xst);
        CDEBUG_LOG("after attach xst pagePath[%s]", pagePath.c_str());
        if (g_switches_on(enable_bd_vid_v2_update) &&
            pagePath.find("bd_vid") == std::string::npos) {
            add_bd_vid_v2(TD(q_ctx), adv_data, pagePath);
            CDEBUG_LOG("handle_new_format_miniprogram bcp after attach bd_vid_v2 pagePath");
        }
    }
    // 对积木鱼小程序追加spid
    if (g_switches_on(add_spid_to_mprod_url)) {
        // 通过url识别积木鱼小程序  
        // 识别"wjz/" 只有一个斜杠
        if (pagePath.find("wjz/") != std::string::npos) {
            // 生成spid
            std::string spid = "spid=" + generate_spid(q_ctx, adv_data);
            add_params_to_url(pagePath, spid);
            CDEBUG_LOG("after generate_spid, pagePath=[%s]", pagePath.c_str());
            if (g_switches_on(enable_bd_vid_v2_update) &&
                pagePath.find("bd_vid") == std::string::npos) {
                add_bd_vid_v2(TD(q_ctx), adv_data, pagePath);
                CDEBUG_LOG("handle_new_format_miniprogram xcx after generate bd_vid_v2, pagePath");
            }
        }
    }   
    // 通配符替换
    char tmp_url[MAX_ADV_URL_LEN] = {0};
    if (0 < snprintf(tmp_url, MAX_ADV_URL_LEN, "%s", pagePath.c_str())) {
        replace_adv_wildcard_url_with_map(q_ctx, adv_data, tmp_url);
        pagePath = std::string(tmp_url);
        CDEBUG_LOG("after wildcard replace pagePath[%s]", pagePath.c_str());
    }   
    // 用appkey查词表得到appid,后续打到k域中
    // appKey字段之前校验过
    const feed::feedas::new_dict::z::MiniProgAppid::V* appkey_2_appid_ptr = NULL;
    if ((appkey_2_appid_ptr = MiniProgAppid::seek(newstyle_ivar["appKey"].c_str())) != NULL) {
        adv_data.mprogid = appkey_2_appid_ptr->app_id();
    }
    // 将appkey写入广告字段，后续打到k域中
    if(g_switches_on(add_small_app_key_to_adv)) {
        CDEBUG_LOG("adv[%lu] set smallapp_key", adv_data.idea_id);
        adv_data.smallapp_key = newstyle_ivar["appKey"].c_str();
        CDEBUG_LOG("new_format_miniprogram adv[%lu] smallapp_key[%s]", adv_data.idea_id, adv_data.smallapp_key.c_str());
    }
    //pagePath写回json
    newstyle_ivar["pagePath"] = p_resource_pool->create<bsl::var::String>(pagePath.c_str());
    CDEBUG_LOG("new_format_miniprogram adv[%lu] mt_id[%d] newstyle_id[%u] app_key[%s] mprogid[%u] pagePath[%s]",
            adv_data.idea_id, adv_data.mt_id, newstyle_item.newstyle_id,
            newstyle_ivar["appKey"].c_str(), adv_data.mprogid,
            newstyle_ivar["pagePath"].c_str()); 
        
    //mt_json打包
    bsl::AutoBuffer* p_buf = TD(q_ctx).p_auto_buf;
    p_buf->clear();
    bsl::var::JsonSerializer js;
    js.set_input_encoding(bsl::var::JsonSerializer::GBK); 
    js.serialize(newstyle_ivar, *p_buf);
    newstyle_item.mt_json = p_buf->c_str();
        
    return 0;
}   

std::string generate_xst_for_bcp(
        im::remix::QueryContext *q_ctx,
        advt_data_t& adv_data) {
    if (q_ctx == NULL) {
        return "";
    }
    asp_nsp::sshell_t xst_buf(MAX_XST_LEN);
    xst_buf.printf("p=%lu%c", TD(q_ctx).aspreq_data.passport_user_id, ASPLOG_KFIELD_SEPERATOR);
    xst_buf.printf("c=%s%c", TD(q_ctx).aspreq_data.mob_cuid, ASPLOG_KFIELD_SEPERATOR);
    xst_buf.printf("b=%s%c", TD(q_ctx).aspreq_data.baidu_id, ASPLOG_KFIELD_SEPERATOR);
    xst_buf.printf("u=%u%c", adv_data.user_id, ASPLOG_KFIELD_SEPERATOR);
    //http://wiki.baidu.com/pages/viewpage.action?pageId=888406596
    xst_buf.printf("s=%lu_%u_%d%c", TD(q_ctx).aspreq_data.qid_64, adv_data.cmatch, adv_data.rank - 1, ASPLOG_KFIELD_SEPERATOR);
    xst_buf.printf("ch=%s%c", "feed", ASPLOG_KFIELD_SEPERATOR);
    //添加crc32校验
    xst_buf.printf("%lu", rcv_url_crc32(xst_buf.start(), xst_buf.get_length()));
    if (xst_buf.get_length() == 0 || xst_buf.get_length() >= MAX_XST_LEN) {
        CWARNING_LOG("xst is invalid, skip adding append_url");
        return "";
    }
    //base64编码
    char base64_buf[MAX_XST_LEN];
    uint32_t base64_buf_len = sizeof(base64_buf);
    bool ret = anti::enc::KAreaUtil::encode_base64(xst_buf.start(),
            xst_buf.get_length(), base64_buf, &base64_buf_len);
    if (!ret) {
        CWARNING_LOG("fail to encode xst by base64");
        base64_buf[0] = '\0';
        return "";
    }
    base64_buf[base64_buf_len] = '\0';
    std::string xst = base64_buf;
    return xst;
}

extern char TABLE_FRONT_WHITELIST[];
int table_front_check_dict(
    im::remix::QueryContext *q_ctx,
    advt_data_t& adv_data,
    adrest_newstyle_info_t& newstyle_item) {

    CHECK_WARNING_RETURN(q_ctx != NULL);

    uint32_t baidulite = TD(q_ctx).aspreq_data.baidulite;
    if (baidulite == 1) {
        CDEBUG_LOG("baidulite[%u] disuse table front exp", baidulite);
        return -1;
    }

    const feed::feedas::new_dict::z::TableFrontWhiteListDict::V* table_whitelist_ptr = NULL;
    if ((table_whitelist_ptr = TableFrontWhiteListDict::seek(adv_data.idea_id)) == NULL) {
        CDEBUG_LOG("adv[%lu] not hit TableFrontWhiteList", adv_data.idea_id);
    } else {
        int solution_id = table_whitelist_ptr->solution_id();
        if (0 == table_front_merge_json(q_ctx, adv_data, newstyle_item, solution_id)) {
            CDEBUG_LOG("adv[%lu] merge table_front mt success", adv_data.idea_id);
        } else {
            CWARNING_LOG("adv[%lu] merge table_front mt failed", adv_data.idea_id);
            CDEBUG_LOG("adv[%lu] merge table_front mt failed", adv_data.idea_id);
        }
    }

    return 0;
}

int table_front_add_solutionid(
    im::remix::QueryContext *q_ctx,
    advt_data_t& adv_data,
    adrest_newstyle_info_t& newstyle_item) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    uint32_t baidulite = TD(q_ctx).aspreq_data.baidulite;
    // 极速版已支持表单前置，这里可以去掉
    if (!g_switches_on(mingtou_form_front_lite)){
        if (baidulite == 1) {
            CDEBUG_LOG("baidulite[%u] disuse table_front_add_solutionid", baidulite);
            return -1;
        }
    }

    if (!g_switches_on(add_front_fid_post)){
        // 表单前置暗投逻辑迁移到adrest中，需要在此处设置fid，上面开关打开则不再return
        if (g_switches_on(move_form_front_exp_to_adrest)) {
            if (adv_data.is_form_front_in_adrest){
                CDEBUG_LOG("adv[%lu] has done table_front process in adrest.",
                    adv_data.idea_id);
                return 0;
            }
        }
    }
    

    try {
        bsl::ResourcePool* p_resource_pool = REQ_RP(q_ctx);
        bsl::var::GBKJsonDeserializer jd(*p_resource_pool);
        bsl::var::IVar& newstyle_ivar = jd.deserialize(newstyle_item.mt_json.c_str());
        CDEBUG_LOG("before table_front_add_solutionid json str is: %s", newstyle_item.mt_json.c_str());
        if (!newstyle_ivar["solutionId"].is_null()) {
            std::string fid_params = generate_fid(q_ctx, adv_data);
            newstyle_ivar["fid"] = p_resource_pool->create<bsl::var::String>(fid_params.c_str());
            if (g_switches_on(enable_bd_vid_v2_update)) {
                std::string bdvid_str = "bd_vid=";
                generate_bdvid_v2(TD(q_ctx), adv_data, bdvid_str);
                newstyle_ivar["bd_vid"] = p_resource_pool->create<bsl::var::String>(bdvid_str.c_str());
                CDEBUG_LOG("table_front_add_solutionid json set bd_vid v2 is: %s", bdvid_str.c_str());
            }

            //mt json打包
            bsl::AutoBuffer* p_buf = TD(q_ctx).p_auto_buf;
            p_buf->clear();
            bsl::var::JsonSerializer js;
            js.set_input_encoding(bsl::var::JsonSerializer::GBK); 
            js.serialize(newstyle_ivar, *p_buf);
            newstyle_item.mt_json = p_buf->c_str();
            CDEBUG_LOG("after table_front_add_solutionid json str is: %s", newstyle_item.mt_json.c_str());

            if (g_switches_on(add_front_fid_post)){
                if (g_switches_on(enable_use_sidsign)){
                    if (adv_data.is_form_front_in_adrest){
                        // 添加表单前置标识字段form_2(暗投词表实验))，落als asp日志
                        CDEBUG_LOG("adv[%lu] add table_front 16545 newstyle_item fid[%s] success for antou.",
                                adv_data.idea_id, newstyle_ivar["fid"].c_str());
                        adv_data.front_general_sign += "f_2#";
                        CDEBUG_LOG("adv[%lu] add table_front solutionid sign[%s] success.",
                                adv_data.idea_id, adv_data.front_general_sign.c_str());
                    } else {
                        //添加表单前置标识字段form_1(业务端自提)，落als asp日志
                        adv_data.front_general_sign += "f_1#";
                        CDEBUG_LOG("adv[%lu] add table_front solutionid sign[%s] success.",
                                adv_data.idea_id, adv_data.front_general_sign.c_str());
                    }
                }
            } else {
                //添加表单前置标识字段form_1(业务端自提)，落als asp日志
                if (g_switches_on(enable_use_sidsign)) {
                    adv_data.front_general_sign += "f_1#";
                    CDEBUG_LOG("adv[%lu] add table_front solutionid sign[%s] success.",
                            adv_data.idea_id, adv_data.front_general_sign.c_str());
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

int phone_counseling_add_solutionid(
    im::remix::QueryContext *q_ctx,
    advt_data_t& adv_data,
    adrest_newstyle_info_t& newstyle_item) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    uint32_t baidulite = TD(q_ctx).aspreq_data.baidulite;
    if (baidulite == 1) {
        CDEBUG_LOG("baidulite[%u] disuse phone_counseling_add_solutionid", baidulite);
        return -1;
    }
    try {
        bsl::ResourcePool* p_resource_pool = REQ_RP(q_ctx);
        bsl::var::GBKJsonDeserializer jd(*p_resource_pool);
        bsl::var::IVar& newstyle_ivar = jd.deserialize(newstyle_item.mt_json.c_str());
        CDEBUG_LOG("before phone_counseling_add_solutionid json str is: %s", newstyle_item.mt_json.c_str());
        if (!newstyle_ivar["solutionId"].is_null()) {
            std::string channel = "";
            std::string sourceType = "";
            std::string tag = "";
            std::string baidu_id = TD(q_ctx).aspreq_data.baidu_id;
            std::string mob_cuid = TD(q_ctx).aspreq_data.mob_cuid;
            std::string numberUrl = "https://ada.baidu.com/phone-tracker/getNumber?";
            std::string logUrl = "https://ada.baidu.com/phone-tracker/clicklog?";
            if (TD(q_ctx).aspreq_data.src_id[0] == 1092) {
                channel = "2";
                sourceType = "21001";
                tag = "ecom_virtual_phone";
            } else if (TD(q_ctx).aspreq_data.src_id[0] == 1306) {
                channel = "3";
                sourceType = "21003";
                tag = "ec_bcp_virtualNum";
            } else {
                CDEBUG_LOG("src_id[%d] not match phone_counseling_add_solutionid", 
                        TD(q_ctx).aspreq_data.src_id[0]);
                return 0;
            }
            bsl::string bdvid_buf;
            bdvid_buf.clear();
            bdvid_buf.appendf("%u", adv_data.user_id);
            CDEBUG_LOG("pack bdvid_buf [%s]", bdvid_buf.c_str());
            CDEBUG_LOG("fix_base64_enc");
            char enc_buf[bdvid_buf.length() * 4 / 3 + 2];
            uint32_t enc_buf_len = sizeof(enc_buf);
            bool ret = anti::enc::KAreaUtil::encode_base64((const char*)bdvid_buf.c_str(), bdvid_buf.size(),
                    enc_buf, &enc_buf_len);
            if (ret != true) {
                CDEBUG_LOG("pack useridInBase64 failed, ret[%d]", ret);
                return 0;
            }
            numberUrl.append("useridInBase64=").append(std::string(enc_buf));
            logUrl.append("uid=").append(std::string(enc_buf));
            numberUrl.append("&channel=").append(channel.c_str());
            numberUrl.append("&sourceType=").append(sourceType.c_str());
            logUrl.append("&channel=").append(channel.c_str());
            logUrl.append("&sourceType=").append(sourceType.c_str());
            logUrl.append("&tag=").append(tag.c_str());
            if (!baidu_id.empty()) {
                numberUrl.append("&baiduid=").append(baidu_id);
                logUrl.append("&baiduid=").append(baidu_id);
            } else if (!mob_cuid.empty()) {
                numberUrl.append("&cuid=").append(mob_cuid);
                logUrl.append("&cuid=").append(mob_cuid);
            } else {
                CDEBUG_LOG("no baidu_id or mob_cuid for phone_counseling_add_solutionid");
                return 0;
            }
            
            std::string fid_params = generate_fid(q_ctx, adv_data);
            numberUrl.append("&").append(fid_params.c_str());
            logUrl.append("&").append(fid_params.c_str());
            if (g_switches_on(enable_bd_vid_v2_update)) {
                std::string bdvid_str = "bd_vid=";
                generate_bdvid_v2(TD(q_ctx), adv_data, bdvid_str);
                numberUrl.append("&").append(bdvid_str.c_str());
                logUrl.append("&").append(bdvid_str.c_str());
                CDEBUG_LOG("numberUrl and logUrl add bd_vid_v2[%s]", bdvid_str.c_str());
            }
            numberUrl.append("&client=na");
            numberUrl.append("&mode=show");
            numberUrl.append("&solutionIds=").append(newstyle_ivar["solutionId"].to_string().c_str());
            numberUrl.append("&pageid=").append("__TIMESTAMP__");
            
            logUrl.append("&client=na");
            logUrl.append("&mode=show");
            logUrl.append("&realPhone=").append(newstyle_ivar["phone"].c_str());
            logUrl.append("&virtualPhone=").append("__VIRTUALPHONE__");
            logUrl.append("&solutionIds=").append("__SOLUTIONID__");
            logUrl.append("&pageid=").append("__TIMESTAMP__");

            if (g_switches_on(newstyle_url_encode)) {
                char number_url_encode[NORMAL_BUFFER_LEN] = {0};
                std::string number_url_encode_string;
                if (!im_url_encode(number_url_encode, sizeof(number_url_encode), numberUrl.c_str())) {
                    number_url_encode_string = "";
                } else {
                    number_url_encode_string = number_url_encode;
                }

                char log_url_encode[NORMAL_BUFFER_LEN] = {0};
                std::string log_url_encode_string;
                if (!im_url_encode(log_url_encode, sizeof(log_url_encode), logUrl.c_str())) {
                    log_url_encode_string = "";
                } else {
                    log_url_encode_string = log_url_encode;
                }

                newstyle_ivar["numberUrl"] = p_resource_pool->create<bsl::var::String>(
                        number_url_encode_string.c_str());
                newstyle_ivar["logUrl"] = p_resource_pool->create<bsl::var::String>(
                        log_url_encode_string.c_str());
                CDEBUG_LOG("after encode numberUrl is: %s", newstyle_ivar["numberUrl"].c_str());
                CDEBUG_LOG("after encode logUrl is: %s", newstyle_ivar["logUrl"].c_str());

            } else {
                newstyle_ivar["numberUrl"] = p_resource_pool->create<bsl::var::String>(numberUrl.c_str());
                newstyle_ivar["logUrl"] = p_resource_pool->create<bsl::var::String>(logUrl.c_str());
            }
            
            //mt json打包
            bsl::AutoBuffer* p_buf = TD(q_ctx).p_auto_buf;
            p_buf->clear();
            bsl::var::JsonSerializer js;
            js.set_input_encoding(bsl::var::JsonSerializer::GBK); 
            js.serialize(newstyle_ivar, *p_buf);
            newstyle_item.mt_json = p_buf->c_str();
            CDEBUG_LOG("after phone_counseling_add_solutionid json str is: %s", newstyle_item.mt_json.c_str());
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

int table_front_merge_json(
    im::remix::QueryContext *q_ctx,
    advt_data_t& adv_data,
    adrest_newstyle_info_t& newstyle_item,
    int solution_id) {

    CHECK_WARNING_RETURN(q_ctx != NULL);
    try {
        bsl::ResourcePool* p_resource_pool = REQ_RP(q_ctx);
        bsl::var::GBKJsonDeserializer jd(*p_resource_pool);
        bsl::var::IVar& newstyle_ivar = jd.deserialize(newstyle_item.mt_json.c_str());
        CDEBUG_LOG("before table_front_merge_json json str is: %s", newstyle_item.mt_json.c_str());

        newstyle_ivar["solutionId"] = p_resource_pool->create<bsl::var::Int32>(solution_id);

        std::string fid_params = generate_fid(q_ctx, adv_data);
        newstyle_ivar["fid"] = p_resource_pool->create<bsl::var::String>(fid_params.c_str());
        if (g_switches_on(enable_bd_vid_v2_update)) {
            std::string bdvid_str = "bd_vid=";
            generate_bdvid_v2(TD(q_ctx), adv_data, bdvid_str);
            newstyle_ivar["bd_vid"] = p_resource_pool->create<bsl::var::String>(bdvid_str.c_str());
            CDEBUG_LOG("merge_json json set bd_vid_v2 is: %s", bdvid_str.c_str());
        }

        //mt json打包
        bsl::AutoBuffer* p_buf = TD(q_ctx).p_auto_buf;
        p_buf->clear();
        bsl::var::JsonSerializer js;
        js.set_input_encoding(bsl::var::JsonSerializer::GBK); 
        js.serialize(newstyle_ivar, *p_buf);
        newstyle_item.mt_json = p_buf->c_str();
        CDEBUG_LOG("after table_front_merge_json json str is: %s", newstyle_item.mt_json.c_str());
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

int form_front_process_newstyle(
    im::remix::QueryContext *q_ctx,
    advt_data_t& adv_data,
    adrest_newstyle_info_t& newstyle_item,
    const feed::feedas::new_dict::z::FormFrontWhiteListDict::V* table_whitelist_ptr,
    bool is_origin_form_comp) {

    CHECK_WARNING_RETURN(q_ctx != NULL && table_whitelist_ptr != NULL);
    try {
        bsl::ResourcePool* p_resource_pool = REQ_RP(q_ctx);
        bsl::var::GBKJsonDeserializer jd(*p_resource_pool);
        bsl::var::IVar& newstyle_ivar = jd.deserialize(newstyle_item.mt_json.c_str());
        
        CDEBUG_LOG("before form front add info, json str is: %s", newstyle_item.mt_json.c_str());
        // 写入文案信息
        newstyle_ivar["solutionId"] = p_resource_pool->create<bsl::var::Int32>(table_whitelist_ptr->solution_id());
        // 非新增的16545，则不需要从字典中取formTitle和buttonName
        if (!is_origin_form_comp){
            newstyle_ivar["formTitle"] = p_resource_pool->create<bsl::var::String>(table_whitelist_ptr->form_title().c_str());
            newstyle_ivar["buttonName"] = p_resource_pool->create<bsl::var::String>(table_whitelist_ptr->button_name().c_str());
            // 添加anchorUrl，保证post阶段加上buttonRcvUrl
            std::string anchor_url = std::string(adv_data.target_url);
            newstyle_ivar["anchorUrl"] = p_resource_pool->create<bsl::var::String>(anchor_url.c_str());
        }
        // 浮层文案
        if (g_switches_on(enable_get_floating_info)) {
            newstyle_ivar["popFormTitle"] = p_resource_pool->create<bsl::var::String>(table_whitelist_ptr->pop_form_title().c_str());
            newstyle_ivar["popButtonName"] = p_resource_pool->create<bsl::var::String>(table_whitelist_ptr->pop_button_name().c_str());
        }

        std::string fid_params = generate_fid(q_ctx, adv_data);
        newstyle_ivar["fid"] = p_resource_pool->create<bsl::var::String>(fid_params.c_str());
        if (g_switches_on(enable_bd_vid_v2_update)) {
            std::string bdvid_str = "bd_vid=";
            generate_bdvid_v2(TD(q_ctx), adv_data, bdvid_str);
            newstyle_ivar["bd_vid"] = p_resource_pool->create<bsl::var::String>(bdvid_str.c_str());
            CDEBUG_LOG("form_front_process_newstyle json set bd_vid_v2 is: %s", bdvid_str.c_str());
        }

        //mt json打包
        bsl::AutoBuffer* p_buf = TD(q_ctx).p_auto_buf;
        p_buf->clear();
        bsl::var::JsonSerializer js;
        js.set_input_encoding(bsl::var::JsonSerializer::GBK); 
        js.serialize(newstyle_ivar, *p_buf);
        newstyle_item.mt_json = p_buf->c_str();
        CDEBUG_LOG("after form front add info, json str is: %s", newstyle_item.mt_json.c_str());

        //添加表单前置标识字段form_2，落als asp日志
        if (g_switches_on(enable_use_sidsign)) {
            adv_data.front_general_sign += "f_2#";
            CDEBUG_LOG("adv[%lu] add table_front solutionid sign[%s] success.",
                    adv_data.idea_id, adv_data.front_general_sign.c_str());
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

int newstyle_material_process(
        im::remix::QueryContext *q_ctx,
        advt_data_t& adv_data) {
    CHECK_WARNING_RETURN(q_ctx != NULL);

    CDEBUG_LOG("adv[%lu] success enter newstyle_material_process", adv_data.idea_id);

    try {
        std::vector<adrest_newstyle_info_t>& adrest_newstyle_list =
            adv_data.adrest_newstyle_list;
        if (adrest_newstyle_list.size() < 1) {
            return 0;
        }

        if (!g_switches_on(update_newstyle_mt_filter)) {
            const MtDesc* mt_desc = PD()->get_mt_desc_conf(adv_data.mt_id);
            if (!mt_desc) {
                for (uint32_t i = 0; i < adrest_newstyle_list.size(); i++) {
                    adrest_newstyle_list[i].is_filtered = true;
                }
                CDEBUG_LOG("mt_id[%d] not in mt_desc_conf, set filtered", adv_data.mt_id);
                return 0;
            }

            // 1. 准备
            std::string newstyle_prioriy_conf = mt_desc->newstyle_prioriy();
            std::vector<std::string> newstyle_vector;
            std::map<uint32_t, uint32_t> newstyle_prioriy_map;
            boost::split(newstyle_vector, newstyle_prioriy_conf, boost::is_any_of(","));
            for (uint32_t i = 0; i < newstyle_vector.size(); ++i) {
                CDEBUG_LOG("index[%d], element[%s]", (int)i, newstyle_vector[i].c_str());
                try {
                    uint32_t newstyle_id = boost::lexical_cast<uint32_t>(newstyle_vector[i].c_str());
                    newstyle_prioriy_map[newstyle_id] = i+1;
                } catch (const boost::bad_lexical_cast &e) {
                    CFATAL_LOG("exception:%s", e.what());
                    continue;
                }
            }

            // 2. 选择和排序
            std::vector<adrest_newstyle_info_t>::iterator newstyle_item =
                adrest_newstyle_list.begin();
            for (; newstyle_item != adrest_newstyle_list.end(); newstyle_item++) {
                if (newstyle_prioriy_map.find(newstyle_item->newstyle_id) != newstyle_prioriy_map.end()
                        && newstyle_item->is_filtered == false) {
                    newstyle_item->rank = newstyle_prioriy_map[newstyle_item->newstyle_id];
                    CDEBUG_LOG("newstyle[%u] json_id[%lu] rank[%u]",
                            newstyle_item->newstyle_id, newstyle_item->json_id, newstyle_item->rank);
                } else {
                    newstyle_item->rank = MAX_NEWSTYLE_PRIORIY;
                    newstyle_item->is_filtered = true;
                    CDEBUG_LOG("newstyle[%u] json_id[%lu] is filtered by newstyle_prioriy",
                            newstyle_item->newstyle_id, newstyle_item->json_id);
                }
                CDEBUG_LOG("adv[%lu] newstyle[%u] json_id[%lu] is_filtered[%u] rank[%u]",
                        adv_data.idea_id, newstyle_item->newstyle_id, newstyle_item->json_id,
                        newstyle_item->is_filtered, newstyle_item->rank);
            }

            sort(adrest_newstyle_list.begin(), adrest_newstyle_list.end(),
                    std::less<adrest_newstyle_info_t>());

            // 3. 优选和组合
            uint32_t newstyle_truncate_num = mt_desc->newstyle_truncate_num();
            uint32_t newstyle_num = 0;
            for (uint32_t i = 0; i < adrest_newstyle_list.size(); i++) {
                adrest_newstyle_info_t& newstyle_item = adrest_newstyle_list[i];
                if (newstyle_item.is_filtered) {
                    continue;
                }
                if (newstyle_truncate_num < 1) {
                    newstyle_item.is_filtered = true;
                    CDEBUG_LOG("adv[%lu] mtid[%u] newstyle[%u] is_filtered[%u] by newstyle_truncate_num[%d]",
                            adv_data.idea_id, adv_data.mt_id, newstyle_item.newstyle_id,
                            newstyle_item.is_filtered, newstyle_truncate_num);
                    continue;
                }
                const NewStyleDesc* newstyle_desc = PD()->get_newstyle_desc_conf(mt_desc,
                        newstyle_item.newstyle_id);
                if (newstyle_desc) {
                    if (newstyle_desc->has_multi_rule()) {
                        std::string multi_rule_conf = newstyle_desc->multi_rule();
                        for (uint32_t j = i+1; j < adrest_newstyle_list.size(); j++) {
                            adrest_newstyle_info_t& next_newstyle_item = adrest_newstyle_list[j];
                            if (!is_mt_in_config(multi_rule_conf, next_newstyle_item.newstyle_id)) {
                                next_newstyle_item.is_filtered = true;
                                CDEBUG_LOG("adv[%lu] mt_id[%d] next_newstyle[%u] is filted by "
                                        "newstyle_id[%u] multi_rule[%s]",
                                        adv_data.idea_id, adv_data.mt_id, next_newstyle_item.newstyle_id,
                                        newstyle_item.newstyle_id, multi_rule_conf.c_str());
                            }
                        }
                    }
                }
                CDEBUG_LOG("adv[%lu] mt_id[%d] add show newstyle[%u] json_id[%lu]",
                        adv_data.idea_id, adv_data.mt_id, newstyle_item.newstyle_id,
                        newstyle_item.json_id);
                std::string parallel_charge_mt_list = PD()->global_params_conf->parallel_charge_mt_list();
                if (is_mt_in_config(parallel_charge_mt_list, newstyle_item.newstyle_id)) {
                    adv_data.is_parallel_charge = true;
                    CDEBUG_LOG("adv[%lu] mt_id[%d] newstyle[%u] json_id[%lu] hit "
                            "parallel_charge_mt_list[%s] is_parallel_charge[%u]", adv_data.idea_id,
                            adv_data.mt_id, newstyle_item.newstyle_id, newstyle_item.json_id,
                            parallel_charge_mt_list.c_str(), adv_data.is_parallel_charge);
                }
                newstyle_num++;
                if (newstyle_num >= newstyle_truncate_num) {
                    for (uint32_t j = i+1; j < adrest_newstyle_list.size(); j++) {
                        adrest_newstyle_info_t& next_newstyle_item = adrest_newstyle_list[j];
                        next_newstyle_item.is_filtered = true;
                        CDEBUG_LOG("adv[%lu] mt_id[%d] newstyle[%u] json_id[%lu] is filted by "
                                "newstyle_truncate_num[%u]",
                                adv_data.idea_id, adv_data.mt_id, next_newstyle_item.newstyle_id,
                                next_newstyle_item.json_id, newstyle_truncate_num);
                    }
                    break;
                }
            }
        }
        // 解析小程序叠加mt,并设置mprogid(mprogid会落到点击串K域供百度统计使用)
        for (uint32_t i = 0; i < adrest_newstyle_list.size(); i++) {
            std::string extended_mts = PD()->global_params_conf->extended_mts();
            adrest_newstyle_info_t& newstyle_item = adrest_newstyle_list[i];

            CDEBUG_LOG("adv[%lu] success enter newstyle loop, this newstyle mtid is [%u]", adv_data.idea_id, newstyle_item.newstyle_id);

            if (is_src_in_config(extended_mts, newstyle_item.newstyle_id)) {
                ReqProcessQueryCtx* req_process_q_ctx =
                    dynamic_cast<ReqProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, ReqProcessModule));
                CHECK_STAT((req_process_q_ctx != NULL), -1, "req_process_q_ctx is null");

                bsl::ResourcePool* p_resource_pool = req_process_q_ctx->get_p_resource_pool();
                bsl::var::GBKJsonDeserializer jd(*p_resource_pool);
                bsl::var::IVar& newstyle_ivar =
                    jd.deserialize(newstyle_item.mt_json.c_str());
                // 旧格式转化为新格式^H
                if (g_switches_on(trans_miniprogram_format) && 
                        !(g_switches_on(early_trans_miniprogram_format) && TD(q_ctx).is_early_trans_miniprogram_format)) {
                    if (0 != convert_miniprogram_format(q_ctx, newstyle_ivar, adv_data, newstyle_item, p_resource_pool)) {
                        CFATAL_LOG("adv[%lu] miniprogram old convert new format faild", adv_data.idea_id);
                        continue;
                    }
                }
                // 旧的shcema处理逻辑
                // TODO：开关推全后可以下掉
                uint32_t prefix_len = strlen("baiduboxapp://swan/");
                if (!g_switches_on(trans_miniprogram_format) &&
                    !newstyle_ivar.get("schema").is_null() &&
                        newstyle_ivar.get("schema").is_string()) {
                    if (adv_data.bid_type == OCPC_BID_TYPE) {
                        bsl::string attach_str;
                        attach_str.clear();
                        attach_str.appendf("%lu_%d_%d_%s",
                                TD(q_ctx).aspreq_data.qid_64, adv_data.cmatch, adv_data.rank, PRODUCT_FOR_BDVID);
                        CDEBUG_LOG("attach_field_to_schema attach_str[%s]", attach_str.c_str());
                        uint32_t attach_str_len = attach_str.length();
                        CDEBUG_LOG("fix_base64_enc");
                        char enc_buf[attach_str_len * 4 / 3 + 2];
                        uint32_t enc_buf_len = sizeof(enc_buf);
                        bool ret = anti::enc::KAreaUtil::encode_base64(
                                (const char*)(attach_str.c_str()), attach_str_len,
                                enc_buf, &enc_buf_len);
                        if (ret == true) {
                            CDEBUG_LOG("attach_field_to_schema base64_encode bd_vid[%s]", enc_buf);
                            bsl::string attach_field_str = bsl::string(newstyle_ivar.get("schema").c_str());
                            CDEBUG_LOG("before attach_field_to_schema: [%s]", attach_field_str.c_str());
                            size_t pos = attach_field_str.find('?');
                            if (pos == bsl::string::npos) {
                                attach_field_str.appendf("?bd_vid=%s", enc_buf);
                            } else {
                                if (pos != attach_field_str.length() - 1) {
                                    attach_field_str.appendf("&");
                                }
                                attach_field_str.appendf("bd_vid=%s", enc_buf);
                            }
                            newstyle_ivar["schema"] = p_resource_pool->create<bsl::var::String>(attach_field_str.c_str());
                            CDEBUG_LOG("after attach_field_to_schema: [%s]", newstyle_ivar.get("schema").c_str());
                        } else {
                            CDEBUG_LOG("attach_field_to_schema bc_base64_enc fail, ret[%d]", ret);
                        }
                    }
                    //给小程序url末尾添加xst参数
                    if (BcpAuthUserid::seek(adv_data.user_id) != NULL) {
                        std::string xst = "xst=" + generate_xst_for_bcp(q_ctx, adv_data);
                        std::string schema = std::string(newstyle_ivar.get("schema").c_str());
                        add_params_to_url(schema, xst);
                        newstyle_ivar["schema"] = p_resource_pool->create<bsl::var::String>(schema.c_str());
                        CDEBUG_LOG("after add xst to small app, schema=[%s]", newstyle_ivar.get("schema").c_str());
                    }
                    // 对积木鱼小程序追加spid
                    if (g_switches_on(add_spid_to_mprod_url)) {
                        std::string schema_str(newstyle_ivar["schema"].c_str());
                        // 通过url识别积木鱼小程序
                        if (schema_str.find("/wjz/") != std::string::npos) {
                            // 生成spid
                            std::string spid = "spid=" + generate_spid(q_ctx, adv_data);
                            std::string schema = std::string(newstyle_ivar.get("schema").c_str());
                            add_params_to_url(schema, spid);
                            newstyle_ivar["schema"] = p_resource_pool->create<bsl::var::String>(schema.c_str());
                            CDEBUG_LOG("after generate_spid, schema=[%s]", newstyle_ivar.get("schema").c_str());
                        }
                    }

                    std::string schema = newstyle_ivar.get("schema").c_str();
                    size_t begin = schema.find("baiduboxapp://swan/");
                    // 小程序的appkey对应唯一的appid
                    std::string appkey;
                    uint32_t appid = 0;
                    if (begin != std::string::npos) {
                        size_t end = schema.find("/", begin + prefix_len);
                        if (end != std::string::npos) {
                            uint32_t count = end - begin - prefix_len;
                            if (count > 0) {
                                appkey = schema.substr(begin + prefix_len, count);
                            }
                        }
                    }
                    if (!appkey.empty()) {
                        const feed::feedas::new_dict::z::MiniProgAppid::V* appkey_2_appid_ptr = NULL;
                        if ((appkey_2_appid_ptr = MiniProgAppid::seek(appkey.c_str())) != NULL) {
                            appid = appkey_2_appid_ptr->app_id();
                        }
                    }
                    CDEBUG_LOG("adv[%lu] mt_id[%d] newstyle[%u] map "
                            "app_key[%s] to app_id[%u]", adv_data.idea_id,
                            adv_data.mt_id, newstyle_item.newstyle_id,
                            appkey.c_str(), appid);
                    adv_data.mprogid = appid;

                    char tmp_url[MAX_ADV_URL_LEN] = {0};
                    if (0 < snprintf(tmp_url, MAX_ADV_URL_LEN, "%s",
                                newstyle_ivar.get("schema").c_str())) {
                        replace_adv_wildcard_url_with_map(q_ctx, adv_data, tmp_url);
                        newstyle_ivar["schema"] = p_resource_pool->create<bsl::var::String>(tmp_url);
                        CDEBUG_LOG("replaced wildcard, schema[%s]",
                                newstyle_ivar["schema"].c_str());
                    }
                    //mt json打包
                    bsl::AutoBuffer* p_buf = TD(q_ctx).p_auto_buf;
                    p_buf->clear();
                    bsl::var::JsonSerializer js;
                    js.set_input_encoding(bsl::var::JsonSerializer::GBK); 
                    js.serialize(newstyle_ivar, *p_buf);
                    newstyle_item.mt_json = p_buf->c_str();
                }

                if (g_switches_on(support_haokan_miniprogram)) {
                    /*  以上逻辑只支持手百小程序，
                        为了支持好看等多端唤起小程序，业务端将原有的["schema"]分为多个字段下发，
                        存量数据仍走旧逻辑,新数据走以下逻辑
                    */
                    handle_new_format_miniprogram(q_ctx, newstyle_ivar, adv_data, newstyle_item, p_resource_pool);
                }

            }

            // 微信小程序叠加样式 id 为 16596
            if (g_switches_on(support_wechat_miniapp) && MINIPROG_GAME_FRONT_CARD == newstyle_item.newstyle_id) {
                newstyle_item.is_filtered = true;
                TD(q_ctx).aspreq_data.media_support_ability |= WECHAT_PARSE;
                // 解析成功后返回附加样式
                if (replace_wildcard_for_wechat_miniapp(q_ctx, &newstyle_item, adv_data) < 0) {
                    CWARNING_LOG("replace wexin miniapp url wildcard failed");
                }
            }

            bool is_newstyle_solutionid_srcid = true;
            if (!is_src_in_config(PD()->global_params_conf->newstyle_solutionid_srcids(), 
                    TD(q_ctx).aspreq_data.src_id[0])) {
                is_newstyle_solutionid_srcid = false;
                CDEBUG_LOG("src_id[%d] not match is_newstyle_solutionid_srcid", TD(q_ctx).aspreq_data.src_id[0]);
            } else {
                CDEBUG_LOG("src_id[%d] match is_newstyle_solutionid_srcid", TD(q_ctx).aspreq_data.src_id[0]);
            }
            if (is_newstyle_solutionid_srcid) {
                if (newstyle_item.newstyle_id == 16545) {
                    CDEBUG_LOG("adv[%lu] success enter table_front_add_solutionid", adv_data.idea_id);
                    table_front_add_solutionid(q_ctx, adv_data, newstyle_item);
                }
                if (newstyle_item.newstyle_id == 16524) {
                    CDEBUG_LOG("adv[%lu] success enter phone_counseling_add_solutionid", adv_data.idea_id);
                    phone_counseling_add_solutionid(q_ctx, adv_data, newstyle_item);
                }
            }
        }

    } AS_EXCEPT_CATCH(-1)

    return 0;
}

int add_bdvid_to_target_url(
    advt_data_t& adv_data,
    im::remix::QueryContext *q_ctx) {

    CHECK_WARNING_RETURN(q_ctx != NULL);

    bsl::string bdvid_buf;
    bdvid_buf.clear();
    bdvid_buf.appendf("%lu_%d_%d",
        TD(q_ctx).aspreq_data.qid_64, adv_data.cmatch, adv_data.rank);
    CDEBUG_LOG("pack bdvid_buf [%s]", bdvid_buf.c_str());
    CDEBUG_LOG("fix_base64_enc");
    char enc_buf[bdvid_buf.length() * 4 / 3 + 2];
    uint32_t enc_buf_len = sizeof(enc_buf);
    bool ret = anti::enc::KAreaUtil::encode_base64((const char*)bdvid_buf.c_str(), bdvid_buf.size(),
                            enc_buf, &enc_buf_len);
    if (ret != true) {
        CWARNING_LOG("pack bdvid_buf bc_base64_enc failed, ret[%d]", ret);
        return -1;
    } else {
        bsl::string target_url = bsl::string(adv_data.target_url);
        size_t pos = target_url.find('?');
        if (pos == bsl::string::npos) {
            target_url.appendf("?fid=%s", enc_buf);
        } else {
            if (pos != target_url.length() - 1) {
                target_url.appendf("&");
            }
            target_url.appendf("fid=%s", enc_buf);
        }
        target_url.appendf("&ch=3");
        CDEBUG_LOG("cip url add ch=3");
        snprintf(adv_data.target_url, MAX_ADV_URL_LEN, "%s", target_url.c_str());
        CDEBUG_LOG("success add bdvid, target_url is [%s]",
            adv_data.target_url);
    }

    return 0;
}

std::string generate_fid(
        im::remix::QueryContext *q_ctx,
        advt_data_t& adv_data) {
    if (q_ctx == NULL) {
        return "";
    }

    bsl::string bdvid_buf;
    bdvid_buf.clear();
    bdvid_buf.appendf("%lu_%d_%d",
        TD(q_ctx).aspreq_data.qid_64, adv_data.cmatch, adv_data.rank);
    CDEBUG_LOG("pack bdvid_buf [%s]", bdvid_buf.c_str());
    CDEBUG_LOG("fix_base64_enc");
    char enc_buf[bdvid_buf.length() * 4 / 3 + 2];
    uint32_t enc_buf_len = sizeof(enc_buf);
    bool ret = anti::enc::KAreaUtil::encode_base64((const char*)bdvid_buf.c_str(), bdvid_buf.size(),
                            enc_buf, &enc_buf_len);
    if (ret != true) {
        CWARNING_LOG("pack bdvid_buf bc_base64_enc failed, ret[%d]", ret);
        return "";
    }
    bsl::string res_fid = "";
    if (adv_data.ad_lib_src == F_TYPE_BES && g_switches_on(update_jimuyu_baiqingteng_ch)) {
        res_fid.appendf("fid=%s&ch=47", enc_buf);
    } else {
        if (g_switches_on(enable_reward_browse_mt) && (adv_data.mt_id == REWARD_BROWSE_DOWNLOAD 
                || (g_switches_on(quick_app_enable_reward) && adv_data.reward_browse_hack_flag))) {
            // 百青藤激励浏览广告基木鱼url参数后缀
            res_fid.appendf("fid=%s&bd_vid=%s&ch=3&reward_type=1", enc_buf, bdvid_buf.c_str());
        } else {
            res_fid.appendf("fid=%s&ch=3", enc_buf);
        }
    }
    CDEBUG_LOG("success generate fid is [%s]", res_fid.c_str());
    return std::string(res_fid.c_str());
}

std::string generate_bfid(
    im::remix::QueryContext *q_ctx,
        advt_data_t& adv_data) {
    if (q_ctx == NULL) {
        return "";
    }
    ThreadData& td = TD(q_ctx);
    const int32_t channel_id = 3;
    feed::feedas::BFidData bfid_data;
    bfid_data.set_search_id(td.aspreq_data.qid_64);
    bfid_data.set_cmatch(adv_data.cmatch);
    bfid_data.set_rank(adv_data.rank);  
    bfid_data.set_channel_id(channel_id);//feed固定值3
    bfid_data.set_user_id(adv_data.user_id); 
    bfid_data.set_idea_id(adv_data.idea_id);
    bfid_data.set_winfo_id(adv_data.winfo_id);
    bfid_data.set_pid(td.aspreq_data.region_idx[0]);
    bfid_data.set_cid(td.aspreq_data.region_idx[1]);
    bfid_data.set_match_type(adv_data.match_type);
    bfid_data.set_version(3);  
    bfid_data.set_bidword(adv_data.word);
    constexpr const int UTF8 = 0;
    constexpr const int GBK = 1;
    bfid_data.set_flags(GBK);
    bfid_data.set_query(""); //feed为空
    bfid_data.set_title(adv_data.title); 
    std::string bfid;
    if (feed::feedas::RcvUrlHandler::serialize_bfid(bfid_data, &bfid) != 0){
        CWARNING_LOG("Generate bfid failed!");
        return "";
    }
    CDEBUG_LOG("Generate bfid success, bfid is %s", bfid.c_str());
    return bfid;
}

std::string generate_bxst(
        im::remix::QueryContext *q_ctx,
        advt_data_t& adv_data){
    if (q_ctx == NULL) {
        return "";
    }
    ThreadData& td = TD(q_ctx);
    const int32_t channel_id = 3;
    feed::feedas::BXstData bxst_data;
    bxst_data.set_search_id(td.aspreq_data.qid_64);
    bxst_data.set_cmatch(adv_data.cmatch);
    bxst_data.set_rank(adv_data.rank);
    bxst_data.set_channel_id(channel_id);//feed固定值3
    bxst_data.set_user_id(adv_data.user_id);
    bxst_data.set_word_id(adv_data.word_id);
    bxst_data.set_version(1);
    constexpr const int UTF8 = 0;
    constexpr const int GBK = 1;
    bxst_data.set_flags(GBK);
    bxst_data.set_query(""); //feed为空
    bxst_data.set_passport(td.aspreq_data.passport_user_id);
    bxst_data.set_cuid(td.aspreq_data.mob_cuid);
    bxst_data.set_baiduid(td.aspreq_data.baidu_id);
    std::string bxst;
    if(feed::feedas::RcvUrlHandler::serialize_bxst(bxst_data, &bxst) != 0){
        CWARNING_LOG("Generate bxst failed!");
        return "";
    } 
    CDEBUG_LOG("Generate bxst sucess, bxst is %s", bxst.c_str());
    return bxst;
}

int delete_adv_wildcard_url(
        im::remix::QueryContext *q_ctx, char* input_url) {
    CHECK_WARNING_RETURN(NULL != q_ctx);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    CHECK_STAT(strlen(input_url) < (int)MAX_RCV_URL_LEN, -1, "delete_url.len >= MAX_RCV_URL_LEN");

    std::string replace_in_url(input_url);
    std::string value = "";
    std::string replace_out_url;
    std::vector<std::string> adv_wildcard_delete_list;
    const std::string& adv_wildcards_delete = PD()->global_params_conf->adv_wildcards_delete();
    string_split(adv_wildcard_delete_list, adv_wildcards_delete.c_str(), ',', 1);

    for (std::vector<std::string>::iterator it = adv_wildcard_delete_list.begin(); it != adv_wildcard_delete_list.end(); it++) {
        if (replace_in_url.find(*it) != std::string::npos) {
            replace_out_url.clear();
            const char* tmp = it->c_str(); 
            replace_title_wildcard(replace_in_url, replace_out_url, value, tmp);
            replace_in_url = replace_out_url;
            CDEBUG_LOG("delete url, get string[%s] in adv_url_wildcard, url has been changed to [%s]", it->c_str(), replace_in_url.c_str());
  
        }
    }

    if (replace_out_url.length() < MAX_ADV_URL_LEN) {
        CDEBUG_LOG("replace input_url[%s] with replace_out_url[%s]", input_url, replace_in_url.c_str());
        snprintf(input_url, MAX_ADV_URL_LEN, "%s", replace_in_url.c_str());
    }

    return 0;

}

char MONITOR_URL_BLACK_LIST[] = "monitor_url_black_list";
char UT_BT_WHITE_USER_DICT[] = "ut_bt_white_user_dict";
extern char BES_RTA_ANTOU_USERID_WHITE_DICT[];
extern char BES_RTA_ANTOU_WILDCARDS_BLACK_DICT[];
extern char BES_RTA_ANTOU_APPSID_WHITE_DICT[];
char BES_ENTITYID_REPLACE_UA_DICT[] = "bes_entityid_replace_ua_dict";
char NULL_STR[] = "NULL";
extern char BES_ENTITYID_TU_REGENERATE_UA_DICT[];
//利用aspreq|adv_url_wildcard_hashmap中的值替换url中通配符信息
int replace_adv_wildcard_url_with_map(
        im::remix::QueryContext *q_ctx, advt_data_t& adv_data, char* input_url, bool url_field_filter) {
    CHECK_WARNING_RETURN(NULL != q_ctx);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    CHECK_STAT(strlen(input_url) < (int)MAX_RCV_URL_LEN, -1, "replace_url.len >= MAX_RCV_URL_LEN");
    std::string replace_in_url(input_url);
    string value, replace_out_url;
    std::vector<std::string> adv_wildcard_list, aspreq_wildcard_list;
    std::string adv_wildcards, aspreq_wildcards;
    std::string DEFAULT_MEDIA_ID = "0";
    adv_wildcards = PD()->global_params_conf->adv_wildcards();
    aspreq_wildcards = PD()->global_params_conf->aspreq_wildcards();
    boost::split(adv_wildcard_list, adv_wildcards, boost::is_any_of(","));
    boost::split(aspreq_wildcard_list, aspreq_wildcards, boost::is_any_of(","));

    if (g_switches_on(media_id_mapping_by_userid) && !adv_data.check_media_id) {
        set_media_id_by_userid(adv_data,
                               TD(q_ctx).aspreq_data.media_id,
                               TD(q_ctx).aspreq_data.os_id,
                               TD(q_ctx).media_id_mapping_prob);
    }
    
    for (std::vector<std::string>::iterator it = adv_wildcard_list.begin(); it != adv_wildcard_list.end(); it++) {
        if (replace_in_url.find(*it) != std::string::npos
                && bsl::HASH_EXIST == adv_data.adv_url_wildcard_map.get(*it, &value)) {
            replace_out_url.clear();
            if (g_switches_on(enable_monitor_url_blacklist) && url_field_filter 
                    && adv_data.is_monitor_url_blacklist 
                    && TD(q_ctx).monitor_exposure_url_black_wildcards.find(it->substr(2, it->size() - 4))  //去除通配符前后的__ {{ }}
                        != TD(q_ctx).monitor_exposure_url_black_wildcards.end()) {
                CDEBUG_LOG("enable_monitor_url_blacklist [%lu:%s]", adv_data.idea_id, it->c_str());
                value = NULL_STR;
            }
            const char* tmp = it->c_str();
            replace_title_wildcard(replace_in_url, replace_out_url, value, tmp);
            replace_in_url = replace_out_url;
            CDEBUG_LOG("get string[%s] in adv_url_wildcard_map, url has been changed to [%s]", it->c_str(), replace_in_url.c_str());
            if (0 == strcmp(URL_WILDCARD_BD_VID, it->c_str()) || 0 == strcmp(MZ_URL_WILDCARD_BD_VID, it->c_str())) {
                adv_data.is_bdvid_replaced = true;
                CDEBUG_LOG("bdvid replaced success, is_bdvid_replaced is[%d]", adv_data.is_bdvid_replaced);
            }

        }
    }
    for (std::vector<std::string>::iterator it = aspreq_wildcard_list.begin(); it != aspreq_wildcard_list.end(); it++) {
        if (replace_in_url.find(*it) != std::string::npos
                && bsl::HASH_EXIST == aspreq_data.aspreq_url_wildcard_map.get(*it, &value)) {
        
            if (g_switches_on(enable_monitor_url_blacklist) && url_field_filter 
                    && adv_data.is_monitor_url_blacklist 
                    && TD(q_ctx).monitor_exposure_url_black_wildcards.find(it->substr(2, it->size() - 4))  //去除通配符前后的__ {{ }}
                        != TD(q_ctx).monitor_exposure_url_black_wildcards.end()) {
                CDEBUG_LOG("enable_monitor_url_blacklist [%lu:%s]", adv_data.idea_id, it->c_str());
                value = NULL_STR;
            }

            if (g_switches_on(fill_option_media_id)) {
                if (0 == strcmp("{{MEDIA_ID}}", it->c_str())
                        && adv_data.ad_lib_src != F_TYPE_BES) {
                    CDEBUG_LOG("use feault media_id 0 for f_type[%u]", adv_data.ad_lib_src);
                    replace_out_url.clear();
                    const char* tmp = it->c_str();
                    replace_title_wildcard(replace_in_url, replace_out_url, DEFAULT_MEDIA_ID, tmp);
                    replace_in_url = replace_out_url;
                    continue;
                }
            }
            if (g_switches_on(replace_media_id_in_monitor_url)) {
                if (0 == strcmp("{{MEDIA_ID}}", it->c_str())
                        && adv_data.ad_lib_src == F_TYPE_BES
                        && adv_data.replaced_media_id != 0) {
                    replace_out_url.clear();
                    const char* tmp = it->c_str();
                    std::string s_value;
                    anytype_to_string(adv_data.replaced_media_id, s_value);
                    replace_title_wildcard(replace_in_url, replace_out_url, s_value, tmp);
                    replace_in_url = replace_out_url;
                    CDEBUG_LOG("replace_media_id, get string[%s] in asp_url_wildcard_map, url has been changed to [%s] for userid [%lu] ftype [%u]", 
                                                                                        it->c_str(), replace_in_url.c_str(), adv_data.user_id, adv_data.ad_lib_src);
                    continue;
                }
            }

            //主体*媒体*系统版本*机型维度 替换ua
            if (g_switches_on(bes_entityid_replace_ua)) {
                uint64_t entity_id = adv_data.entity_id_new;
                const char* app_sid = TD(q_ctx).aspreq_data.chargelog[0].app_sid;
                const char* tu = TD(q_ctx).aspreq_data.chargelog[0].tu;
                const char* mobile_model = TD(q_ctx).aspreq_data.mobile_model;
                const char* android_version = TD(q_ctx).aspreq_data.android_version;
                const char* os_version = TD(q_ctx).aspreq_data.os_version;
                std::string ua_new;

                std::tuple<uint64_t, const char*, const char*, const char*, const char*> keys[] = {
                    {entity_id, app_sid, tu, mobile_model, android_version},
                    {entity_id, app_sid, "*", mobile_model, android_version},
                    {entity_id, app_sid, tu, mobile_model, os_version},
                    {entity_id, app_sid, "*", mobile_model, os_version},

                };

                if (0 == strcmp("{{UA}}", it->c_str())) { 
                    CDEBUG_LOG("adv[%llu], entity_id[%llu], app_sid[%s], tu[%s], mobile_model[%s], "
                            "android_version[%s], os_version[%s] seek bes_entityid_replace_ua_dict", 
                            adv_data.user_id,entity_id, app_sid, tu, mobile_model, android_version, os_version);
                    if (BesEntityidUpdateUaDict::seek_any(keys, [&](const auto* item) {
                                ua_new = item->ua().c_str();
                                return true;
                                })
                    ) {
                        replace_out_url.clear();
                        const char* tmp = it->c_str();
                        replace_title_wildcard(replace_in_url, replace_out_url, ua_new, tmp);
                        replace_in_url = replace_out_url;
                        CDEBUG_LOG("replace_ua get string[%s] in asp_url_wildcard_map, url has been changed to [%s] "
                                "for userid [%lu]", it->c_str(), replace_in_url.c_str(), adv_data.user_id);
                        continue;
                    }
                }
            }

            if (g_switches_on(enable_bes_userid_regenerate_ua) && 0 == strcmp("{{UA}}", it->c_str())) {
                uint64_t entity_id = adv_data.entity_id_new;
                uint32_t user_id = adv_data.user_id;
                const char* app_sid = TD(q_ctx).aspreq_data.chargelog[0].app_sid;
                const char* tu = TD(q_ctx).aspreq_data.chargelog[0].tu;
                // Although the variable android_version contains android, the actual os version of ios
                // is also this variable, which can be verified by mobile_info in nativeads_feed_asp_view
                const char* tmp_os_version = TD(q_ctx).aspreq_data.android_version;
                const char* os_version = tmp_os_version ? tmp_os_version : "";
                std::string ua_new;

                std::tuple<uint64_t, uint32_t, const char*, const char*> keys[] = {
                    {entity_id, user_id, "-", tu},
                    {entity_id, 0, "-", tu},
                    {entity_id, user_id, app_sid, "*"},
                    {entity_id, 0, app_sid, "*"},
                    {entity_id, 0, "*", "*"},
                };

                std::string os_version_str(os_version);
                std::replace(os_version_str.begin(), os_version_str.end(), '.', '_');
                //url_encode
                std::string tmp_ua_new = "Mozilla/5.0 (iPhone; CPU iPhone OS " + os_version_str 
                    + " like Mac OS X) AppleWebKit/605.1.15 (KHTML, like Gecko) Mobile/15E148";
                char url_encoded_res[MAX_STR_BUFF_LEN*2] = {0};
                size_t tmp_ua_new_len = tmp_ua_new.length();
                if (url_encode(tmp_ua_new.c_str(), tmp_ua_new_len, url_encoded_res, MAX_STR_BUFF_LEN*2) <= 0) {
                    CDEBUG_LOG("ios_ua_regenerate get url_encode str failed");
                } else {
                    CDEBUG_LOG("ios_ua_regenerate gen url_encode res:[%s]", url_encoded_res);
                }

                CDEBUG_LOG("ios_ua_regenerate userid[%llu], entity_id[%llu], app_sid[%s], tu[%s], "
                        "os_version[%s] seek bes_userid_regenerate_ua", 
                        adv_data.user_id, entity_id, app_sid, tu, os_version);
                if (EntityidTuRegenerateUaDict::seek_any(keys, [&](const auto* item) {
                            ua_new = item->ua().c_str();
                            return true;
                    }))
                {
                    if (ua_new == "default" && TD(q_ctx).aspreq_data.os_id == MOB_OS_ID_IPHONE) {
                        ua_new = url_encoded_res;
                        CDEBUG_LOG("ios_ua_regenerate gen url_encode res:[%s]", ua_new.c_str());
                    }
                }

                if (g_switches_on(enable_ios_all_take_effect_new_ua) && TD(q_ctx).aspreq_data.os_id == MOB_OS_ID_IPHONE
                    && ua_new.empty()) {
                    ua_new = url_encoded_res;
                    CDEBUG_LOG("ios_ua_regenerate ios_all_take_effect_new_ua[%s]", ua_new.c_str());
                }

                if (!ua_new.empty() && ua_new != "default") {
                    replace_out_url.clear();
                    const char* tmp = it->c_str();
                    replace_title_wildcard(replace_in_url, replace_out_url, ua_new, tmp);
                    replace_in_url = replace_out_url;
                    CDEBUG_LOG("ios_ua_regenerate replace_ua get string[%s] in asp_url_wildcard_map, url has been changed to [%s] "
                            "for userid [%lu]", it->c_str(), replace_in_url.c_str(), adv_data.user_id);
                    continue;
                }
            }

            if (g_switches_on(bes_rta_antou_open)
                && (BesRtaAntouAppsidWhiteDict::seek(aspreq_data.chargelog[0].app_sid) != NULL)
                && (BesRtaAntouUseridWhiteDict::seek(adv_data.user_id) != NULL)
                && (BesRtaAntouWildcardsBlackDict::seek(it->c_str()) != NULL)) {
                CDEBUG_LOG("bes rta antou userid[%lu] appsid[%s] wildcards[%s]",
                            adv_data.user_id, aspreq_data.chargelog[0].app_sid, it->c_str());
                continue;
            }
            if (g_switches_on(wildcard_ut_bt_restrict_user)) {
                const std::string& cur = *it;
                if ((cur == "__UT__" || cur == "__BT__") &&
                        UtBtWhiteUserDict::seek(adv_data.user_id) == NULL) {
                    CDEBUG_LOG("skip replace ut bt for userid[%lu] is not in dict", adv_data.user_id);
                    continue;
                }
            }

            if (0 == strcmp("{{CLIENT_IDFA}}", it->c_str())) {
                CDEBUG_LOG("skip replace client_idfa for user_id is not in dict");
                continue;
            } else {
                replace_out_url.clear();
                const char* tmp = it->c_str();
                CDEBUG_LOG("replace url with [%s]", tmp);
                replace_title_wildcard(replace_in_url, replace_out_url, value, tmp);
            }
            replace_in_url = replace_out_url;
            CDEBUG_LOG("get string[%s] in asp_url_wildcard_map, url has been changed to [%s]", it->c_str(), replace_in_url.c_str());
        }
    }
    // 测试使用，替换点击串里的bookid
    if (g_switches_on(enable_repalce_monitor_url_bookid)) {
        size_t bookid_pos = replace_in_url.find("bookid=");
        if (bookid_pos != std::string::npos) {
            CDEBUG_LOG("find bookid in orig_url: %s", replace_in_url.c_str());
            for (size_t strpos = bookid_pos + 7; strpos < replace_in_url.length(); ++strpos) {
                if (replace_in_url[strpos]>='0' && replace_in_url[strpos]<='9') {
                    replace_in_url[strpos] = '0';
                } else {
                    break;
                }
            } 
            CDEBUG_LOG("repalce bookid get url: %s", replace_in_url.c_str());
        }
    }
    if (g_switches_on(enable_repalce_monitor_url_pt)) {
        size_t pt_pos = replace_in_url.find("pass_through=");
        if (pt_pos != std::string::npos) {
            CDEBUG_LOG("find pass_through in orig_url: %s", replace_in_url.c_str());
            for (size_t strpos = pt_pos + 13; strpos < replace_in_url.length(); ++strpos) {
                if (replace_in_url[strpos]>='0' && replace_in_url[strpos]<='9') {
                    replace_in_url[strpos] = '0';
                } else if (replace_in_url[strpos]=='-') {
                    continue;
                }
                else {
                    break;
                }
            }
            CDEBUG_LOG("repalce pass_through get url: %s", replace_in_url.c_str());
        }
    }

    if (replace_out_url.length() < MAX_ADV_URL_LEN) {
        CDEBUG_LOG("replace input_url[%s] with replace_out_url[%s]", input_url, replace_in_url.c_str());
        snprintf(input_url, MAX_ADV_URL_LEN, "%s", replace_in_url.c_str());
    }
    CDEBUG_LOG("input_url has been changed to %s after replace", input_url);
    return 0;
}

std::string generate_bdvid_for_clue(
        im::remix::QueryContext *q_ctx,
        advt_data_t& adv_data) {
    if (q_ctx == NULL) {
        return "";
    }
    
    bsl::string attach_str;
    attach_str.clear();
    attach_str.appendf("%lu_%d_%d_%s",
            TD(q_ctx).aspreq_data.qid_64, adv_data.cmatch, adv_data.rank, PRODUCT_FOR_BDVID);
    CDEBUG_LOG("generate_bdvid_for_clue attach_str[%s]", attach_str.c_str());
    uint32_t attach_str_len = attach_str.length();
    CDEBUG_LOG("fix_base64_enc");
    char enc_buf[attach_str_len * 4 / 3 + 2];
    uint32_t enc_buf_len = sizeof(enc_buf);
    bool ret = anti::enc::KAreaUtil::encode_base64(
            (const char*)(attach_str.c_str()), attach_str_len,
            enc_buf, &enc_buf_len);
    if (ret) {
        CDEBUG_LOG("bdvid base64 success bdvid[%s]", enc_buf);
        return std::string(enc_buf);
    }
    //faild
    return "";
}

std::string generate_spid(
        im::remix::QueryContext *q_ctx,
        advt_data_t& adv_data) {
    if (q_ctx == NULL) {
        return "";
    }
    // spid=bc_base64_dec(searchid_cmatch_rank_query_winfoid_ideaid_scene) 
    bsl::string attach_str;
    attach_str.clear();
    attach_str.appendf("%lu_%d_%d_%s_%lu_%lu_%s",
            TD(q_ctx).aspreq_data.qid_64, adv_data.cmatch,
            adv_data.rank, QUERY_FOR_SPID, adv_data.winfo_id,
            adv_data.idea_id, SCENE_FOR_SPID);
    CDEBUG_LOG("generate_spid attach_str[%s]", attach_str.c_str());
    uint32_t attach_str_len = attach_str.length();
    CDEBUG_LOG("fix_base64_enc");
    char enc_buf[attach_str_len * 4 / 3 + 2];
    uint32_t enc_buf_len = sizeof(enc_buf);
    bool ret = anti::enc::KAreaUtil::encode_base64(
            (const char*)(attach_str.c_str()), attach_str_len,
            enc_buf, &enc_buf_len);
    if (ret) {
        CDEBUG_LOG("spid base64 success spid[%s]", enc_buf);
        return std::string(enc_buf);
    }
    //faild
    return "";
}

std::string select_floating_button(std::string floating_button) {
    std::string button = "";
    if (!floating_button.empty()) {
        base::StringSplitter button_text_iter(floating_button.c_str(), '##');
        std::vector<std::string> temp_tag_vector;
        while (button_text_iter) {
            std::string tag(button_text_iter.field(), button_text_iter.length());
            temp_tag_vector.push_back(tag);
            ++button_text_iter;
        }
        int count = temp_tag_vector.size();
        if (count > 0) {
            int index = rand() % count;
            button = temp_tag_vector[index];
        }
    }  
    return button;
}

// Cold Booting Of Floating Items
int select_floating_item_with_epsilon_opt(
		bool *cold_boot, int idx, int item_num, double epsilon) {
    if (cold_boot == NULL) {
        CDEBUG_LOG("cold_boot is null");
        return idx;
    }
    uint32_t cold_boot_num = 0;
    for (uint32_t i = 0; i < item_num; ++i) {
        if (cold_boot[i]) {
            cold_boot_num++;
        }
    }
    double var = uniform();
    CDEBUG_LOG("the random variable[%.3f] is generated with uniform method", var);
    if (epsilon < 0.001) {
        //In Case Of 0 Division
        epsilon = 1;
    }
    int sec = int(cold_boot_num / epsilon * var) + 1; //Random Var
    CDEBUG_LOG("the section[%u] is selected", sec);
    int count = 1;
    int select_idx = idx;
    for (int i = 0; i < item_num; ++i) {
        if (cold_boot[i]) {
            // ith item cold booting & random var hit
            if (count == sec) {
                select_idx = i;
                break;
            }
            ++count;
        }
    }
    CDEBUG_LOG("the picture[%u] is selected", sec);
    return select_idx;
}

// v2h auto pic generator
// base_domain + v.md5_query + query
char AUTO_V2H_PIC_ENC_SUFFIX[] = "&enc=gbk";
std::string genetrate_v2h_auto_pic(
        std::string pic_base,
        std::string pic_title,
        std::string pic_brand,
        std::string pic_button,
        std::string pic_model,
        std::string pic_url,
        int trunc_length) {
    std::string res = "https:";
    std::string req_param = "?tpl=sbb/huitu/";
    std::string link_str_0 = "&image1=";
    std::string link_str_1 = "&first=";
    std::string link_str_2 = "&second=";
    std::string link_str_3 = "&third=";
    res += pic_base;
    req_param += pic_model;
    req_param += link_str_0;
    char url_encode[NORMAL_BUFFER_LEN] = {0};
    std::string url_encode_string;
    if (!im_url_encode(url_encode, sizeof(url_encode), pic_url.c_str())) {
        url_encode_string = "";
    } else {
        url_encode_string = url_encode;
    }
    req_param += url_encode_string;
    req_param += link_str_1;
    char brand_encode[NORMAL_BUFFER_LEN] ={0};
    std::string brand_encode_string;
    if (!im_url_encode(brand_encode, sizeof(brand_encode), pic_brand.c_str())) {
        brand_encode_string = "";
    } else {
        brand_encode_string = brand_encode;
    }
    req_param += brand_encode_string;
    req_param += link_str_2;
    char title_encode[NORMAL_BUFFER_LEN] = {0};
    std::string title_encode_string;
    std::string title_trunced = gbk_str_trunc(pic_title, trunc_length, 3);
    if (!im_url_encode(title_encode, sizeof(title_encode), title_trunced.c_str())) {
        title_encode_string = "";
    } else {
        title_encode_string = title_encode;
    }
    req_param += title_encode_string;
    req_param += link_str_3;
    req_param += pic_button;
    std::string enc_gbk = AUTO_V2H_PIC_ENC_SUFFIX;
    req_param += enc_gbk;
    std::string req_param_prep = req_param + "&salt=paimg";
    char req_param_md5[NORMAL_BUFFER_LEN] = {0};
    MDString(req_param_md5, const_cast<char*>(req_param_prep.c_str()));
    std::string req_param_md5_string = req_param_md5;
    boost::algorithm::to_upper(req_param_md5_string);
    res += req_param_md5_string;
    res += req_param;
    return res;
}

//deal common template floating card
char COMMON_TEMPLATE_FLAOTING_CARD_DICT[] = "common_template_floating_card";
char NEW_COMMON_TEMPLATE_FLAOTING_CARD_DICT[] = "new_common_template_floating_card";
int deal_common_template_floating_card(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        std::string key) {
    if (g_switches_on(enable_use_new_common_template_floating_card)) {
        const feed::feedas::new_dict::z::NewCommonTemplateFloatingCard::V* common_template_floating_card_res_ptr = NULL;
        if ((common_template_floating_card_res_ptr = NewCommonTemplateFloatingCard::seek(key.c_str())) != NULL) {
            CDEBUG_LOG("the new common template floating card execute");
            try {
                uint32_t content_type = common_template_floating_card_res_ptr->content_type();
                const std::string floating_title = common_template_floating_card_res_ptr->floating_title().c_str();
                std::string floating_icon = common_template_floating_card_res_ptr->floating_icon().c_str();
                std::string floating_subtitle = common_template_floating_card_res_ptr->floating_subtitle().c_str();
                if (!floating_title.empty()) {
                    json_dict["floating_title"] = p_resource_pool->create<bsl::var::String>(floating_title.c_str());
                    if (content_type == CONTENT_RECOMMAND_REASON)  {//如果是推荐理由，记录一个打点
                        adv_data.rec_reason_sign = get_creat_sign64(floating_title.c_str());
                        CDEBUG_LOG("hit the reason [%s] and sign [%lu]", floating_title.c_str(),adv_data.rec_reason_sign);
                    }
                    CDEBUG_LOG("the idea_id[%lu] display common template "
                        "and title=[%s],is_progarm_idea=[%d]", 
                        adv_data.idea_id,floating_title.c_str(),adv_data.is_program_idea);
                    }
                    if (!floating_icon.empty()) {
                        json_dict["floating_icon"] = p_resource_pool->create<bsl::var::String>(floating_icon.c_str());
                        CDEBUG_LOG("the idea_id[%lu] display common template "
                            "and title=[%s],icon=[%s],is_progarm_idea=[%d]", 
                            adv_data.idea_id,floating_title.c_str(),floating_icon.c_str(),adv_data.is_program_idea);
                    }
                    if (!floating_subtitle.empty()) {
                        json_dict["floating_subtitle"] = p_resource_pool->create<bsl::var::String>(floating_subtitle.c_str());
                        CDEBUG_LOG("the idea_id[%lu] display common template "
                            "and subtitle=[%s],is_progarm_idea=[%d]", 
                            adv_data.idea_id,floating_subtitle.c_str(),adv_data.is_program_idea);
                    }

            } catch (...) {
                CWARNING_LOG("change json dict add common template info failed idea_id[%lu]", adv_data.idea_id);
            }
        } else {
            CDEBUG_LOG("idea_id[%lu] not hit common template", adv_data.idea_id);
        }
    } else {
        const feed::feedas::new_dict::z::CommonTemplateFloatingCard::V* common_template_floating_card_res_ptr = NULL;
        if ((common_template_floating_card_res_ptr = CommonTemplateFloatingCard::seek(key.c_str())) != NULL) {
            try {
                CDEBUG_LOG("common template floating card execute");
                uint32_t content_type = common_template_floating_card_res_ptr->content_type();
                const std::string floating_title = common_template_floating_card_res_ptr->floating_title().c_str();
                std::string floating_icon = common_template_floating_card_res_ptr->floating_icon().c_str();
                //std::string floating_subtitle = common_template_floating_card_res.floating_subtitle().c_str();
                if (!floating_title.empty()) {
                    json_dict["floating_title"] = p_resource_pool->create<bsl::var::String>(floating_title.c_str());
                    if (content_type == CONTENT_RECOMMAND_REASON)  {//如果是推荐理由，记录一个打点
                        adv_data.rec_reason_sign = get_creat_sign64(floating_title.c_str());
                        CDEBUG_LOG("hit the reason [%s] and sign [%lu]", floating_title.c_str(),adv_data.rec_reason_sign);
                    }
                    CDEBUG_LOG("the idea_id[%lu] display common template "
                        "and title=[%s],is_progarm_idea=[%d]", 
                        adv_data.idea_id,floating_title.c_str(),adv_data.is_program_idea);
                    }
                    if (!floating_icon.empty()) {
                        json_dict["floating_icon"] = p_resource_pool->create<bsl::var::String>(floating_icon.c_str());
                        CDEBUG_LOG("the idea_id[%lu] display common template "
                            "and title=[%s],icon=[%s],is_progarm_idea=[%d]", 
                            adv_data.idea_id,floating_title.c_str(),floating_icon.c_str(),adv_data.is_program_idea);
                    }

            } catch (...) {
                CWARNING_LOG("change json dict add common template info failed idea_id[%lu]", adv_data.idea_id);
            }
        } else {
            CDEBUG_LOG("idea_id[%lu] not hit common template", adv_data.idea_id);
        }
    }
    return 0;
}

int process_animate_style_new(
        bsl::var::IVar& json_dict,
        advt_data_t& adv_data,
        bsl::ResourcePool* p_rp) {
    if (p_rp == NULL) {
        return -1;
    }
    int newstyle_available_for_advanced_style = 0;
    if (!g_switches_on(advanced_style_animate_filter_combine_style)) {
        newstyle_available_for_advanced_style = 1;
    }
    advanced_style_info style_info = adv_data.advanced_style;
    try {
        bsl::string advanced_mt_json = style_info.mt_json;
        bsl::var::GBKJsonDeserializer jd(*p_rp);
        bsl::var::IVar& advanced_json_dict = jd.deserialize(advanced_mt_json.c_str());
         if (advanced_json_dict["animateInfo"].is_null() ||
                    advanced_json_dict["pictures"].is_null()) {
            CDEBUG_LOG("advanced_mt_json is type wrong");
            return -1;
        }
        if (!g_switches_on(advanced_style_movedown)) {
            json_dict["animateInfo"] = advanced_json_dict["animateInfo"];
            if (adv_data.adrest_newstyle_list.size() != 0 && newstyle_available_for_advanced_style == 0) {
                CDEBUG_LOG("adv[%lu] animate style filter by newstyle", adv_data.idea_id);
                return -1;
            }
        } else {
            if (adv_data.adrest_newstyle_list.size() != 0 && newstyle_available_for_advanced_style == 0) {
                CDEBUG_LOG("adv[%lu] animate style filter by newstyle", adv_data.idea_id);
                if (g_switches_on(fix_advanced_style_mt_id)) {
                    adv_data.mt_id = adv_data.ori_mt_id;
                    CWARNING_LOG("adv[%lu] change advanced style mtid to [%u]", 
                    adv_data.idea_id, adv_data.mt_id);                  
                }
                return -1;
            }
            json_dict["animateInfo"] = advanced_json_dict["animateInfo"];
        }
        bsl::var::Array& pic_array = p_rp->create<bsl::var::Array>();
        pic_array.clear();
        size_t adv_img_num = advanced_json_dict["pictures"].size();
        for (int pic_idx = 0; pic_idx != adv_img_num; ++pic_idx) {
            bsl::var::Dict& pic_dict = p_rp->create<bsl::var::Dict>();
            pic_dict.clear();
            pic_dict["image"] = p_rp->create<bsl::var::String>(advanced_json_dict["pictures"][pic_idx].c_str());
            CDEBUG_LOG("adv[%lu] advanced style animate picture [%d] add url success", adv_data.idea_id, pic_idx);
            pic_array[pic_idx] = p_rp->create<bsl::var::Dict>(pic_dict);
            CDEBUG_LOG("adv[%lu] advanced style animate picture [%d] add pic_dict success", adv_data.idea_id, pic_idx);
        }
        //CDEBUG_LOG("adv[%lu] original first json pictures image[%s]", adv_data.idea_id, json_dict["pictures"][0]["image"].c_str());
        json_dict["pictures"] = p_rp->create<bsl::var::Array>(pic_array);
        CDEBUG_LOG("adv[%lu] advanced plguin process first json pictures image[%s]", 
            adv_data.idea_id, json_dict["pictures"][0]["image"].c_str());
        CDEBUG_LOG("adv[%lu] advanced style animate process pictures success", adv_data.idea_id);
        if (!g_switches_on(fix_advanced_style_mt_id)) {
            CDEBUG_LOG("the current mt id =[%lu]", adv_data.mt_id);
            adv_data.mt_id = adv_data.advanced_mt_id;
            CDEBUG_LOG("adv[%lu] change mtid[%u] to advanced style[%u] in style process", 
                adv_data.idea_id, adv_data.ori_mt_id, adv_data.mt_id);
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
    return 1;
}

char AUTO_H2V_PIC_ENC_SUFFIX[] = "&enc=gbk";
std::string genetrate_h2v_auto_pic(
        std::string pic_base,
        std::string pic_title,
        std::string pic_subtitle,
        std::string pic_model,
        std::string pic_url,
        int trunc_length) {
    //std::string res = "https:";
    std::string res = "";
    std::string req_param = "?tpl=sbb/huitu/";
    std::string link_str_0 = "&image=";
    std::string link_str_1 = "&first=";
    std::string link_str_2 = "&second=";
    res += pic_base;
    req_param += pic_model;
    req_param += link_str_0;
    char url_encode[NORMAL_BUFFER_LEN] = {0};
    std::string url_encode_string;
    if (!im_url_encode(url_encode, sizeof(url_encode), pic_url.c_str())) {
        url_encode_string = "";
    } else {
        url_encode_string = url_encode;
    }
    req_param += url_encode_string;
    req_param += link_str_1;
    char brand_encode[NORMAL_BUFFER_LEN] ={0};
    std::string brand_encode_string;
    if (!im_url_encode(brand_encode, sizeof(brand_encode), pic_title.c_str())) {
        brand_encode_string = "";
    } else {
        brand_encode_string = brand_encode;
    }
    req_param += brand_encode_string;
    req_param += link_str_2;
    char title_encode[NORMAL_BUFFER_LEN] = {0};
    std::string title_encode_string;
    std::string title_trunced = gbk_str_trunc(pic_subtitle, trunc_length, 3);
    if (!im_url_encode(title_encode, sizeof(title_encode), title_trunced.c_str())) {
        title_encode_string = "";
    } else {
        title_encode_string = title_encode;
    }
    req_param += title_encode_string;
    std::string enc_gbk = AUTO_H2V_PIC_ENC_SUFFIX;
    req_param += enc_gbk;
    std::string req_param_prep = req_param + "&salt=paimg";
    char req_param_md5[NORMAL_BUFFER_LEN] = {0};
    MDString(req_param_md5, const_cast<char*>(req_param_prep.c_str()));
    std::string req_param_md5_string = req_param_md5;
    boost::algorithm::to_upper(req_param_md5_string);
    res += req_param_md5_string;
    res += req_param;
    return res;
}
// 竖转横合成图片前精简图片元素title
std::string extract_title(std::string pic_title, int trunc_length) {
    std::vector<std::string> punc_str {"。",".","！","!","？","?","，",","};
    std::set<std::size_t> positions;
    std::string extract_title = pic_title;
    std::size_t pos = 0;
    int max_length = 0;
    int subtitle_length = 0;
    std::string subtitle;
    int punc_size = 0;
    // 新增判断中文字符位置功能，推全后else逻辑可删除
    std::set<std::size_t> gbk_positions;
    for (std::size_t str_idx = 0; str_idx < extract_title.length();) {
        //判断是否gbk中文字符（两字节，低位0x81~0xFE，高位0x40~0xFE）
        if ((unsigned char)extract_title[str_idx] >= 0x81
                && (unsigned char)extract_title[str_idx] <= 0xFE
                && str_idx + 1 < extract_title.length()
                && (unsigned char)extract_title[str_idx + 1] >= 0x40
                && (unsigned char)extract_title[str_idx + 1] <= 0xFE) {
            gbk_positions.insert(str_idx);
            str_idx += 2;
        } else {
            ++str_idx;
        }
    }
    for (int i = 0; i < punc_str.size(); ++i) {
        pos = 0;
        while((pos = pic_title.find(punc_str[i], pos + 1)) != std::string::npos) {
            // 排除小数点数字截断
            if (punc_str[i] == "." && pic_title[pos + 1] >= '0' && pic_title[pos+1] <= '9') {
                continue;
            }
            if (gbk_positions.find(pos) != gbk_positions.end()){
                positions.insert(pos);
            }
        }
    }
    pos = 0;
    for (std::set<std::size_t>::iterator it = positions.begin(); it != positions.end(); ++it) {
        if (pic_title[*it] <= 127 && pic_title[*it] >= 0) {
            punc_size = 1;
        } else {
            punc_size = 2;
        }
        subtitle = pic_title.substr(pos, (*it+punc_size)-pos);
        subtitle_length = gbk_str_length(subtitle);
        if (subtitle_length <= trunc_length && subtitle_length > 5 && subtitle_length > max_length) {
            extract_title = subtitle;
            max_length = subtitle_length;
        }
        pos = *it + punc_size; 
    }
    // 最后一句
    subtitle = pic_title.substr(pos, pic_title.length()-pos);
    subtitle_length = gbk_str_length(subtitle);
    if (subtitle_length <= trunc_length && subtitle_length > 5 && subtitle_length > max_length) {
        extract_title = subtitle;
        max_length = subtitle_length;
    }
    // 结尾去除逗号
    if (extract_title.find(punc_str[6]) == extract_title.length() - punc_str[6].length()){
        extract_title = extract_title.substr(0, extract_title.length() - punc_str[6].length());
    } else if (extract_title.find(punc_str[7]) == extract_title.length() - punc_str[7].length()) {
        extract_title = extract_title.substr(0, extract_title.length() - punc_str[7].length());
    }
    return extract_title;  
}

//stage_name : adv_mt_json_process
//strategy_name : url_process
int add_smallapp_url_from(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    if (q_ctx == NULL || p_resource_pool == NULL) {
        return 0;
    }
    if (!g_switches_on(add_small_app_url_from_to_json)) {
        CDEBUG_LOG("DYNC_add_small_app_url_from_to_json is closed");
        return 0;
    }
    CDEBUG_LOG("adv[%lu] begin add smallapp_url_from to mt_json", adv_data.idea_id);
    try {
        ReqProcessQueryCtx* req_process_q_ctx =
            dynamic_cast<ReqProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, ReqProcessModule));
        CHECK_STAT((req_process_q_ctx != NULL), -1, "req_process_q_ctx is null");
        std::string small_app_url = "";
        std::string small_app_from = "";
        std::vector<adrest_newstyle_info_t>& adrest_newstyle_list =
            adv_data.adrest_newstyle_list;
        if (adrest_newstyle_list.size() < 1) {
            return 0;
        }
        for (uint32_t i = 0; i < adrest_newstyle_list.size(); i++) {
            adrest_newstyle_info_t& newstyle_item = adrest_newstyle_list[i];
            if (newstyle_item.is_filtered) {
                continue;
            }
            bsl::ResourcePool* p_resource_pool = req_process_q_ctx->get_p_resource_pool();
            bsl::var::GBKJsonDeserializer jd(*p_resource_pool);
            bsl::var::IVar& newstyle_ivar =
                jd.deserialize(newstyle_item.mt_json.c_str());
            if (!newstyle_ivar["appKey"].is_null() &&
                    newstyle_ivar["appKey"].is_string() &&
                    newstyle_ivar["appKey"].c_str_len() != 0) {
                CDEBUG_LOG("this miniProgram is new format, need join url");
                small_app_url = "baiduboxapp://swan/" + 
                        std::string(newstyle_ivar["appKey"].c_str()) + "/" +
                        std::string(newstyle_ivar["pagePath"].c_str());
            } else if (!newstyle_ivar["schema"].is_null() &&
                        newstyle_ivar["schema"].is_string() &&
                        newstyle_ivar["schema"].c_str_len() != 0) {
                CDEBUG_LOG("this miniProgram is not new format, get url from schema");
                small_app_url = std::string(newstyle_ivar["schema"].c_str());
            }
            if (!newstyle_ivar["from"].is_null() &&
                    newstyle_ivar["from"].is_string() &&
                    newstyle_ivar["from"].c_str_len() != 0) {
                small_app_from = std::string(newstyle_ivar["from"].c_str());
            }
        }
        json_dict["smallapp_url"] = p_resource_pool->create<bsl::var::String>(small_app_url.c_str());
        CDEBUG_LOG("add smallapp_url[%s] to json", json_dict["smallapp_url"].c_str());
        json_dict["smallapp_from"] = p_resource_pool->create<bsl::var::String>(small_app_from.c_str());
        CDEBUG_LOG("add smallapp_from[%s] to json", json_dict["smallapp_from"].c_str());
        CDEBUG_LOG("adv[%lu] add smallapp_url_from to json succ", adv_data.idea_id);
    } catch (...) {
        CWARNING_LOG("add smallapp url from to json exception");
        return -1;
    }
    return 0;
}

//stage_name : adv_mt_json_process
//strategy_name : url_process
char NAD_RENDER_FROM_PA_USERID_DICT[] = "nad_render_from_pa_userid_dict";
int nad_render_pa_wildcard(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params) {
    if (q_ctx == NULL || p_resource_pool == NULL) {
        return 0;
    }
    ThreadData& td = TD(q_ctx);

    if (adv_data.ad_type == pa::dsp::interface::PRODUCT_CREATIVE
        || adv_data.ad_type == pa::dsp::interface::CAMPAIGN_CREATIVE
        || NadRenderFromPaUseridDict::seek(adv_data.user_id) == nullptr) {
       CDEBUG_LOG("nad userid[%lu] no need pa render.", adv_data.user_id);
       return 0; 
    }
    CDEBUG_LOG("nad userid[%lu] need pa render.", adv_data.user_id);

    // calc value for URL_WILDCARD_CLICK_ID
    STRING_POOL_RETURN(q_ctx, value, SMALL_STR_LEN, "%s%03x_%lu",
            td.aspreq_data.search_id,
            adv_data.cmatch ^ OCPC_REAL_XOR,
            adv_data.idea_id);
    
    // 替换na_url/target_url/ulkurl中的CLICK_ID
    if (!json_dict["na_url"].is_null() && strlen(json_dict["na_url"].c_str()) > 0) {
        std::string replace_in_url(json_dict["na_url"].c_str());
        if (replace_in_url.find(URL_WILDCARD_CLICK_ID) != std::string::npos) {
            replace_title_wildcard(replace_in_url, value, URL_WILDCARD_CLICK_ID);
            if (p_resource_pool != NULL){
                json_dict["na_url"] = p_resource_pool->create<bsl::var::String>(replace_in_url.c_str());
            }
            CDEBUG_LOG("after replacing wildcard, na_url[%s]", json_dict["na_url"].c_str());
        }
    }
    

    if (!json_dict["ulkUrl"].is_null() && strlen(json_dict["ulkUrl"].c_str()) > 0) {
        std::string replace_in_url(json_dict["ulkUrl"].c_str());
        if (replace_in_url.find(URL_WILDCARD_CLICK_ID) != std::string::npos) {
            replace_title_wildcard(replace_in_url, value, URL_WILDCARD_CLICK_ID);
            if (p_resource_pool != NULL){
                json_dict["ulkUrl"] = p_resource_pool->create<bsl::var::String>(replace_in_url.c_str());
            }
            CDEBUG_LOG("after replacing wildcard, ulkUrl[%s]", json_dict["ulkUrl"].c_str());
        }
    }
    if (strlen(adv_data.target_url) > 0) {
        std::string replace_in_url(adv_data.target_url);
        if (replace_in_url.find(URL_WILDCARD_CLICK_ID) != std::string::npos) {
            replace_title_wildcard(replace_in_url, value, URL_WILDCARD_CLICK_ID);
            snprintf(adv_data.target_url, MAX_ADV_URL_LEN, "%s", replace_in_url.c_str());
            CDEBUG_LOG("after replacing wildcard, target_url[%s]", adv_data.target_url);
        }
    }
    
    if (g_switches_on(jd_url_clickid_replace)) {
        if(!json_dict.get("url").is_null() && strlen(json_dict["url"].c_str())) {
            std::string replace_in_url(json_dict["url"].c_str());
            if (replace_in_url.find(URL_WILDCARD_CLICK_ID) != std::string::npos) {
                replace_title_wildcard(replace_in_url, value, URL_WILDCARD_CLICK_ID);
                if (p_resource_pool != NULL){
                    json_dict["url"] = p_resource_pool->create<bsl::var::String>(replace_in_url.c_str());
                }
                CDEBUG_LOG("after replacing wildcard, url[%s]", json_dict["url"].c_str());
            }
        }
        if (!json_dict.get("video_target_rcv_url").is_null() && strlen(json_dict["video_target_rcv_url"].c_str())) {
            std::string replace_in_url(json_dict["video_target_rcv_url"].c_str());
            if (replace_in_url.find(URL_WILDCARD_CLICK_ID) != std::string::npos) {
                replace_title_wildcard(replace_in_url, value, URL_WILDCARD_CLICK_ID);
                if (p_resource_pool != NULL){
                    json_dict["video_target_rcv_url"] 
                        = p_resource_pool->create<bsl::var::String>(replace_in_url.c_str());
                }
                CDEBUG_LOG("after replacing wildcard, video_target_rcv_url[%s]", 
                    json_dict["video_target_rcv_url"].c_str());
            }
        }
        if (!json_dict.get("ori_landing_url").is_null() && strlen(json_dict["ori_landing_url"].c_str())) {
            std::string replace_in_url(json_dict["ori_landing_url"].c_str());
            if (replace_in_url.find(URL_WILDCARD_CLICK_ID) != std::string::npos) {
                replace_title_wildcard(replace_in_url, value, URL_WILDCARD_CLICK_ID);
                if (p_resource_pool != NULL){
                    json_dict["ori_landing_url"] 
                        = p_resource_pool->create<bsl::var::String>(replace_in_url.c_str());
                }
                CDEBUG_LOG("after replacing wildcard, ori_landing_url[%s]", 
                    json_dict["ori_landing_url"].c_str());
            }
        }
    }

    return 0;
}

void add_bd_vid_v2(ThreadData& td, advt_data_t& adv_data, std::string& url) {
    std::string bdvid_str = "bd_vid=";
    generate_bdvid_v2(td, adv_data, bdvid_str);
    add_params_to_url(url, bdvid_str);
    CDEBUG_LOG("[add_bd_vid_v2]: generate bd_vid_v2[%s] add to url[%s]",
                    bdvid_str.c_str(), url.c_str());
}

void add_bd_bxst_v2(ThreadData& td, advt_data_t& adv_data, std::string& url) {
    std::string bdbxst_str = "bd_bxst=";
    generate_bdbxst_v2(td, adv_data, bdbxst_str);
    add_params_to_url(url, bdbxst_str);
    CDEBUG_LOG("[add_bd_bxst_v2]: generate bd_bxst_v2[%s] add to url[%s]",
                    bdbxst_str.c_str(), url.c_str());
}

int replace_wildcard_for_wechat_miniapp(
    im::remix::QueryContext* q_ctx, 
    adrest_newstyle_info_t* newstyle_item,
    advt_data_t& adv_data) {
    if (q_ctx == nullptr) {
        CFATAL_LOG("q_ctx is null");
        return -1;
    }

    if (newstyle_item == nullptr) {
        CFATAL_LOG("newstyle_item is null");
        return -1;
    }

    ReqProcessQueryCtx* req_process_q_ctx =
        dynamic_cast<ReqProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, ReqProcessModule));
    if (req_process_q_ctx == nullptr) {
        CFATAL_LOG("req_process_q_ctx is null");
        return -1;
    }

    bsl::ResourcePool* p_resource_pool = req_process_q_ctx->get_p_resource_pool();
    if (p_resource_pool == nullptr) {
        CFATAL_LOG("p_resource_pool is null");
        return -1;
    }

    bsl::var::GBKJsonDeserializer jd(*p_resource_pool);
    bsl::var::IVar& newstyle_ivar = jd.deserialize(newstyle_item->mt_json.c_str());

    if (!newstyle_ivar.get("wechatPagePath").is_null() 
        && !newstyle_ivar.get("wechatMiniprogramId").is_null() 
        && !newstyle_ivar.get("wechatVersionType").is_null() 
        && newstyle_ivar.get("wechatPagePath").is_string()) {
        char tmp_url[MAX_ADV_URL_LEN] = {0};
        if (0 < snprintf(tmp_url, sizeof(tmp_url), "%s", newstyle_ivar.get("wechatPagePath").c_str())) {
            replace_adv_wildcard_url_with_map(q_ctx, adv_data, tmp_url);
            newstyle_ivar["wechatPagePath"] = p_resource_pool->create<bsl::var::String>(tmp_url);
            CDEBUG_LOG("replaced wildcard, wechatPagePath[%s]", newstyle_ivar["wechatPagePath"].c_str());

            if (g_switches_on(enable_wechat_dp_type)) {
                newstyle_ivar["dp_type"] = p_resource_pool->create<bsl::var::Int32>(DP_TYPE_WECHAT_MINI_APP);
                CDEBUG_LOG("wechat mini app: adv[%lu] dp_type[%u]", adv_data.idea_id, DP_TYPE_WECHAT_MINI_APP);
            }

            bsl::AutoBuffer* p_buf = TD(q_ctx).p_auto_buf;
            if (p_buf == nullptr) {
                CFATAL_LOG("p_buf is null");
                return -1;
            }

            p_buf->clear();
            bsl::var::JsonSerializer js;
            js.set_input_encoding(bsl::var::JsonSerializer::GBK); 
            js.serialize(newstyle_ivar, *p_buf);
            newstyle_item->mt_json = p_buf->c_str();    
            newstyle_item->is_filtered = false;
            TD(q_ctx).aspreq_data.media_support_ability |= WECHAT_PARSE_SUCCESS;
        }
    }
    else {
        bsl::string warning_message = "";
        warning_message.appendf("%s%s%s",
            (newstyle_ivar.get("wechatPagePath").is_null() ? "wechatPagePath " : ""),
            (newstyle_ivar.get("wechatMiniprogramId").is_null() ? "wechatMiniprogramId " : ""),
            (newstyle_ivar.get("wechatVersionType").is_null() ? "wechatVersionType" : "")
        );
        CWARNING_LOG("mt_json doesn't has key: [%s]", warning_message.c_str());
        return -1;
    }
    return 0;
}

//尽量按照执行顺序排列
//pv_prepare
//truncate
REGISTER_STYLE_PLUGIN_FUNCTION(multiadvlist_pv_truncate)
REGISTER_STYLE_PLUGIN_FUNCTION(pack_src_adv)
REGISTER_STYLE_PLUGIN_FUNCTION(replace_old_adv)
REGISTER_STYLE_PLUGIN_FUNCTION(cali_adcpm_by_rank)
REGISTER_STYLE_PLUGIN_FUNCTION(novel_bid_layer)
REGISTER_STYLE_PLUGIN_FUNCTION(bes_protect_adcpm_func)
REGISTER_STYLE_PLUGIN_FUNCTION(apk_name_dedup_func)
REGISTER_STYLE_PLUGIN_FUNCTION(ChapterPriceFilter)
//init_data
REGISTER_STYLE_PLUGIN_FUNCTION(fill_general_wildcard_map)
REGISTER_STYLE_PLUGIN_FUNCTION(req_material_xbox)
REGISTER_STYLE_PLUGIN_FUNCTION(req_pc_window_xbox)
REGISTER_STYLE_PLUGIN_FUNCTION(newstyle_material_select)
REGISTER_STYLE_PLUGIN_FUNCTION(req_webp_material_xbox)
REGISTER_STYLE_PLUGIN_FUNCTION(req_style_optimization_xbox)

//adv_mt_json_process
//set_adv_status
REGISTER_STYLE_PLUGIN_FUNCTION(download_filter)
REGISTER_STYLE_PLUGIN_FUNCTION(program_idea_set_status)
REGISTER_STYLE_PLUGIN_FUNCTION(general_status_set)
REGISTER_STYLE_PLUGIN_FUNCTION(bes_set_video_info)
REGISTER_STYLE_PLUGIN_FUNCTION(bes_set_desc_content)
REGISTER_STYLE_PLUGIN_FUNCTION(reset_global_bid_adjustment_for_log)
//program_idea_process
REGISTER_STYLE_PLUGIN_FUNCTION(program_idea_assemble)
REGISTER_STYLE_PLUGIN_FUNCTION(ord_adv_program_assemble)
//picture_strategy
REGISTER_STYLE_PLUGIN_FUNCTION(old_interact_pic_exchange_order)
REGISTER_STYLE_PLUGIN_FUNCTION(rotation_mt_adv_change_pic)
REGISTER_STYLE_PLUGIN_FUNCTION(andersen_selfimg_url_replace)
REGISTER_STYLE_PLUGIN_FUNCTION(process_imageq_optimal_func)
REGISTER_STYLE_PLUGIN_FUNCTION(process_pc_bes_get_gif_func)
REGISTER_STYLE_PLUGIN_FUNCTION(process_pc_window_trans_func)
//video_strategy
REGISTER_STYLE_PLUGIN_FUNCTION(encourage_video_assemble)
REGISTER_STYLE_PLUGIN_FUNCTION(topview_add_horizontal_poster)
REGISTER_STYLE_PLUGIN_FUNCTION(video_download_prepose)
REGISTER_STYLE_PLUGIN_FUNCTION(video_add_multiple_template_floating_card)
REGISTER_STYLE_PLUGIN_FUNCTION(dynamic_video_url_change)
REGISTER_STYLE_PLUGIN_FUNCTION(video_adv_poster_replace)
REGISTER_STYLE_PLUGIN_FUNCTION(jude_retailers_template)
REGISTER_STYLE_PLUGIN_FUNCTION(horizontal_video_add_background_image)
//mt_transfer
REGISTER_STYLE_PLUGIN_FUNCTION(advanced_style_mt_degrade)
REGISTER_STYLE_PLUGIN_FUNCTION(process_advanced_style)
REGISTER_STYLE_PLUGIN_FUNCTION(bes_open_screen_cut)
REGISTER_STYLE_PLUGIN_FUNCTION(bes_open_screen_cut_realtime)
REGISTER_STYLE_PLUGIN_FUNCTION(do_bes_mt_transform_func)
REGISTER_STYLE_PLUGIN_FUNCTION(do_openscreen_mt_transform_func)
REGISTER_STYLE_PLUGIN_FUNCTION(do_openscreen_gesture_lottie_type)
REGISTER_STYLE_PLUGIN_FUNCTION(pic_color_only_bw)
REGISTER_STYLE_PLUGIN_FUNCTION(shoubai_mt_transfer)
REGISTER_STYLE_PLUGIN_FUNCTION(likes_add_user_name)
REGISTER_STYLE_PLUGIN_FUNCTION(process_advanced_style_new)
//title_process
REGISTER_STYLE_PLUGIN_FUNCTION(print_title_log)
REGISTER_STYLE_PLUGIN_FUNCTION(idea_title_replace)
REGISTER_STYLE_PLUGIN_FUNCTION(feed_notification_bar_title)
REGISTER_STYLE_PLUGIN_FUNCTION(title_replace_process)
REGISTER_STYLE_PLUGIN_FUNCTION(title_normalize)
REGISTER_STYLE_PLUGIN_FUNCTION(tieba_title_process)
REGISTER_STYLE_PLUGIN_FUNCTION(feed_title_wildcard)
REGISTER_STYLE_PLUGIN_FUNCTION(appsid_tu_title_trunc_func)
REGISTER_STYLE_PLUGIN_FUNCTION(full_width_title_func)
REGISTER_STYLE_PLUGIN_FUNCTION(open_screen_default_title)
REGISTER_STYLE_PLUGIN_FUNCTION(aigc_title_replace)
REGISTER_STYLE_PLUGIN_FUNCTION(aigc_product_title_replace)
//labels
REGISTER_STYLE_PLUGIN_FUNCTION(live_haokan_mt);
REGISTER_STYLE_PLUGIN_FUNCTION(live_mt_dark_exp_replace)
REGISTER_STYLE_PLUGIN_FUNCTION(add_animation_info_to_json)
REGISTER_STYLE_PLUGIN_FUNCTION(add_comment)
REGISTER_STYLE_PLUGIN_FUNCTION(add_style_to_json)
REGISTER_STYLE_PLUGIN_FUNCTION(add_after_reding_word_to_json)
REGISTER_STYLE_PLUGIN_FUNCTION(add_as_render_flag_to_json)
REGISTER_STYLE_PLUGIN_FUNCTION(add_bes_trade_id)
REGISTER_STYLE_PLUGIN_FUNCTION(add_trans_tpl)
REGISTER_STYLE_PLUGIN_FUNCTION(get_video_id)
REGISTER_STYLE_PLUGIN_FUNCTION(add_sub_tag)
REGISTER_STYLE_PLUGIN_FUNCTION(set_whitelist_zhitou_url)
REGISTER_STYLE_PLUGIN_FUNCTION(add_zhitou_url)
REGISTER_STYLE_PLUGIN_FUNCTION(xiaomi_zhitou_url_process)
REGISTER_STYLE_PLUGIN_FUNCTION(cal_pop_view_time)
REGISTER_STYLE_PLUGIN_FUNCTION(cal_button_color)
REGISTER_STYLE_PLUGIN_FUNCTION(video_max_image)
REGISTER_STYLE_PLUGIN_FUNCTION(video_max_black_and_white)
REGISTER_STYLE_PLUGIN_FUNCTION(video_max_front)
REGISTER_STYLE_PLUGIN_FUNCTION(process_common_style_exp)
REGISTER_STYLE_PLUGIN_FUNCTION(add_recommend_tag)
REGISTER_STYLE_PLUGIN_FUNCTION(add_floating_button)
REGISTER_STYLE_PLUGIN_FUNCTION(dynamic_floating_layer)
REGISTER_STYLE_PLUGIN_FUNCTION(new_interact_module_plugin)
REGISTER_STYLE_PLUGIN_FUNCTION(rec_reason_style_upgrade)
REGISTER_STYLE_PLUGIN_FUNCTION(rebate_style)
REGISTER_STYLE_PLUGIN_FUNCTION(form_front_process)
REGISTER_STYLE_PLUGIN_FUNCTION(add_special_style_to_json)
//url_process
REGISTER_STYLE_PLUGIN_FUNCTION(append_k12_keid_wildcard)
REGISTER_STYLE_PLUGIN_FUNCTION(landing_anchor_process)
REGISTER_STYLE_PLUGIN_FUNCTION(handle_monitor_url_field_blacklist)
REGISTER_STYLE_PLUGIN_FUNCTION(bes_call_to_action_process)
REGISTER_STYLE_PLUGIN_FUNCTION(call_to_action_anchor_process)
REGISTER_STYLE_PLUGIN_FUNCTION(monitor_url_process)
REGISTER_STYLE_PLUGIN_FUNCTION(target_url_wildcard_replace)
REGISTER_STYLE_PLUGIN_FUNCTION(ori_landing_url_process)
REGISTER_STYLE_PLUGIN_FUNCTION(url_wildcard_replace)
REGISTER_STYLE_PLUGIN_FUNCTION(exposure_url_process)
REGISTER_STYLE_PLUGIN_FUNCTION(na_url_process)
REGISTER_STYLE_PLUGIN_FUNCTION(ulk_url_process)
REGISTER_STYLE_PLUGIN_FUNCTION(video_rcv_url_process)
REGISTER_STYLE_PLUGIN_FUNCTION(add_fid_to_jimuyu)
REGISTER_STYLE_PLUGIN_FUNCTION(jimuyu_url_general_replace)
REGISTER_STYLE_PLUGIN_FUNCTION(jimuyu_dynamic_host_replace)
REGISTER_STYLE_PLUGIN_FUNCTION(jimuyu_reward_url_replace)
REGISTER_STYLE_PLUGIN_FUNCTION(video_cdn_bd265)
REGISTER_STYLE_PLUGIN_FUNCTION(video_cdn_bd264_plus)
REGISTER_STYLE_PLUGIN_FUNCTION(video_cdn_restrict)
REGISTER_STYLE_PLUGIN_FUNCTION(add_video_cdn_params)
REGISTER_STYLE_PLUGIN_FUNCTION(add_bdvid_process)
REGISTER_STYLE_PLUGIN_FUNCTION(integrate_ad_na_url_process)
REGISTER_STYLE_PLUGIN_FUNCTION(last_pic_color_only_bw)
REGISTER_STYLE_PLUGIN_FUNCTION(set_c2s_status)
REGISTER_STYLE_PLUGIN_FUNCTION(add_smallapp_url_from)
REGISTER_STYLE_PLUGIN_FUNCTION(duxiaodian_order_optimize_process)
REGISTER_STYLE_PLUGIN_FUNCTION(get_excite_video_task_time)
REGISTER_STYLE_PLUGIN_FUNCTION(get_form_anchor_process)
REGISTER_STYLE_PLUGIN_FUNCTION(change_bes_duxiaodian_naurl)
REGISTER_STYLE_PLUGIN_FUNCTION(novel_interval_strategy)
REGISTER_STYLE_PLUGIN_FUNCTION(multi_form_anchor_process)
REGISTER_STYLE_PLUGIN_FUNCTION(v2h_resolution_mt_after_predictor_process)
REGISTER_STYLE_PLUGIN_FUNCTION(nad_render_pa_wildcard)
REGISTER_STYLE_PLUGIN_FUNCTION(hudongye_url_process)

// get adv json information
// 任何修改json信息的函数必须放在此之前
REGISTER_STYLE_PLUGIN_FUNCTION(general_status_get)
} // namespace feedas
} // namespace feed
