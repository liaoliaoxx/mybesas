/***************************************************************************
 *
 * Copyright (c) 2016 Baidu.com, Inc. All Rights Reserved
 *
 **************************************************************************/



/**
 * @file /home/fangyanwu/work_dir/feedas_bcloud/app/ecom/feed/feedas/include/feedas_ubmonitor.c
 * @author fangyanwu(com@baidu.com)
 * @date 2016/12/08 11:16:25
 * @brief
 *
 **/

#include <stdarg.h>
#include "feedas_ubmonitor.h"
#include "feedas_user_xbox_center_module.h"
#include "feedas_process_data.h"
#include "feedas_defines.h"
#include "sonar_upload.pb.h"
#include "besas_upload.pb.h"

namespace feed {
namespace feedas {
namespace ubmonitor {

static const char* FEEDROIQ_DNN_PAYTYPE_NAME = "feedroiq_dnn_paytype";
static const char* UNIFIED_FEEDROIQ_DXD_NAME = "unified_feedroiq_dxd";
static const char* UNIFIED_FEEDROIQ_FORM_NAME = "unified_feedroiq_form";
static const char* FEED_E2E_CVRQ_NAME = "e2e_cvrq";

static const char* FEED_ASQ_NAME = "feedasq";
static const char* FEED_XQ_NAME = "feedxq";
static const char* VIDEOFEEDASQ_NAME = "videofeedasq";

int req_process_register_monitor() {
    REGISTER_TIME_AVG_MONITOR_ITEM(FLOW_AVG);
    REGISTER_COUNT_AVG_MONITOR_ITEM(REQ_PROCESS_TIME);
    register_monitor_item("ReqProcessModule");
    return 0;
}

int uas_process_register_monitor() {
    REGISTER_COUNT_AVG_MONITOR_ITEM(UAS_PROCESS_TIME);
    REGISTER_COUNT_AVG_MONITOR_ITEM(UAS_IT_TIME);
    register_monitor_item("UasProcessModule");
    return 0;
}

int upin_process_register_monitor() {
    REGISTER_COUNT_AVG_MONITOR_ITEM(UPIN_USERID_DEDUP_NUM);
    REGISTER_COUNT_AVG_MONITOR_ITEM(UPIN_IDEAID_DEDUP_NUM);
    REGISTER_COUNT_AVG_MONITOR_ITEM(UPIN_PLANID_DEDUP_NUM);

    REGISTER_COUNT_AVG_MONITOR_ITEM(UPIN_PROCESS_TIME);

    register_monitor_item("UpinProcessModule");
    return 0;
}

int kaiwu_process_register_monitor() {
    REGISTER_COUNT_AVG_MONITOR_ITEM(KAIWU_PROCESS_TIME);
    register_monitor_item("KaiwuProcessModule");
    return 0;
}

int lite_kaiwu_process_register_monitor() {
    REGISTER_COUNT_AVG_MONITOR_ITEM(LITE_KAIWU_PROCESS_TIME);
    register_monitor_item("LiteKaiwuProcessModule");
    return 0;
}

int adrest_process_register_monitor() {
    REGISTER_COUNT_AVG_MONITOR_ITEM(ADREST_PROCESS_TIME);
    REGISTER_COUNT_AVG_MONITOR_ITEM(ADREST_IT_TIME);
    register_monitor_item("AdrestProcessModule");
    return 0;
}

int ann_search_register_monitor() {
    REGISTER_COUNT_AVG_MONITOR_ITEM(ANN_SEARCH_TIME);
    return 0;
}

int user_embedding_process_register_monitor() {
    REGISTER_COUNT_AVG_MONITOR_ITEM(USER_EMBEDDING_PROCESS_TIME);
    return 0;
}

int audience_retarget_process_register_monitor() {
    REGISTER_COUNT_AVG_MONITOR_ITEM(AUDIENCE_RETARGET_PROCESS_TIME);
    return 0;
}

int feedbes_xbox_register_monitor() {
    REGISTER_COUNT_AVG_MONITOR_ITEM(FEEDBES_XBOX_PROCESS_TIME);
    return 0;
}

int feedbes_user_xbox_center_register_monitor() {
    REGISTER_COUNT_AVG_MONITOR_ITEM(FEEDAS_USER_XBOX_CENTER_PROCESS_TIME);
    return 0;
}

int adrest_xbox_register_monitor() {
    REGISTER_COUNT_AVG_MONITOR_ITEM(ADREST_XBOX_PROCESS_TIME);
    register_monitor_item("AdrestXboxProcessModule");
    return 0;
}

int feedproxy_process_register_monitor() {
    REGISTER_COUNT_AVG_MONITOR_ITEM(FEEDPROXY_ADV_NUM);
    REGISTER_COUNT_AVG_MONITOR_ITEM(FEEDPROXY_PROCESS_TIME);

    return 0;
}

int rta_process_register_monitor() {
    REGISTER_COUNT_AVG_MONITOR_ITEM(RTA_ADV_NUM);
    REGISTER_COUNT_AVG_MONITOR_ITEM(RTA_PROCESS_TIME);

    return 0;
}

int usercenter_process_register_monitor() {
    REGISTER_COUNT_AVG_MONITOR_ITEM(USERCENTER_PROCESS_TIME);

    return 0;
}

int pat_process_register_monitor() {
    REGISTER_COUNT_AVG_MONITOR_ITEM(PAT_PROCESS_TIME);
    register_monitor_item("PatProcessModule");
    return 0;
}

int intentservice_process_register_monitor() {
    REGISTER_COUNT_AVG_MONITOR_ITEM(INTENTSERVICE_PROCESS_TIME);
    register_monitor_item("IntentServiceProcessModule");
    return 0;
}

int strategy_process_register_monitor() {
    REGISTER_COUNT_AVG_MONITOR_ITEM(STRATEGY_PROCESS_TIME);
    register_monitor_item("StrategyProcessModule");
    register_roiq_monitor_item("roiq");
    if (g_switches_on(wconvq_monitor)) {
        register_wconvq_monitor_item("wconvq");
    }
    return 0;
}

int redis_process_register_monitor() {
    REGISTER_COUNT_AVG_MONITOR_ITEM(REDIS_PROCESS_TIME);
    register_monitor_item("RedisProcessModule");
    return 0;
}

int redis_cluster_process_register_monitor() {
    REGISTER_COUNT_AVG_MONITOR_ITEM(REDIS_CLUSTER_PROCESS_TIME);
    register_monitor_item("RedisClusterProcessModule");
    return 0;
}

int unionid_process_register_monitor() {
    REGISTER_COUNT_AVG_MONITOR_ITEM(UNIONID_PROCESS_TIME);
    register_monitor_item("UnionidProcessModule");
    return 0;
}

int litesearch_redis_process_register_monitor() {
    REGISTER_COUNT_AVG_MONITOR_ITEM(LITESEARCH_REDIS_PROCESS_TIME);
    register_monitor_item("LiteSearchRedisProcessModule");
    return 0;
}

int xboxcenter_process_register_monitor() {
    REGISTER_COUNT_AVG_MONITOR_ITEM(XBOXCENTER_PROCESS_TIME);
    register_monitor_item("XboxCenterProcessModule");
    return 0;
}

int post_process_register_monitor() {
    REGISTER_COUNT_AVG_MONITOR_ITEM(POST_PROCESS_TIME);
    return 0;
}

int response_process_register_monitor() {
    REGISTER_COUNT_AVG_MONITOR_ITEM(RESPONSE_PROCESS_TIME);
    REGISTER_COUNT_AVG_MONITOR_ITEM(TOTAL_PROCESS_TIME);
    return 0;
}

int pa_pre_process_register_monitor() {
    REGISTER_COUNT_AVG_MONITOR_ITEM(PA_PRE_PROCESS_TIME);
    
    return 0;
}

int pa_bdrp_process_register_monitor() {
    REGISTER_COUNT_AVG_MONITOR_ITEM(PA_BDRP_PROCESS_TIME);
    return 0;
}
    
int pa_post_process_register_monitor() {
    REGISTER_COUNT_AVG_MONITOR_ITEM(PA_POST_PROCESS_TIME);
    
    return 0;
}

int redis_cluster_post_process_register_monitor() {
    REGISTER_COUNT_AVG_MONITOR_ITEM(REDIS_CLUSTER_POST_PROCESS_TIME);

    return 0;
}

int pa_adrest_process_register_monitor() {
    REGISTER_COUNT_AVG_MONITOR_ITEM(PA_ADREST_PROCESS_TIME);
    REGISTER_COUNT_AVG_MONITOR_ITEM(PA_ADREST_IT_TIME);
    
    return 0;
}

// register monitor
int register_monitor_item(const char* name) {
    std::vector<bsl::string> src_vector;
    int dimension = PD()->get_monitor_dimension(name);
    PD()->get_monitor_src(name, src_vector);

    for (size_t i = 0; i < src_vector.size(); ++i) {
        const char* src_id = src_vector[i].c_str();
        std::vector<bsl::string> cover_vector;
        std::vector<bsl::string> avg_vector;
        std::vector<bsl::string> branch_vector;
        std::vector<bsl::string> match_type_vector;
        GET_MONITOR_ITEM(name, src_id, cover_vector, cover);
        GET_MONITOR_ITEM(name, src_id, avg_vector, avg);

        switch (dimension) {
            case SRC:
                register_monitor_item(src_id, name, cover_vector, COVER);
                register_monitor_item(src_id, name, avg_vector, AVG);
                break;
            case SRC_BRANCH:
                GET_MONITOR_ITEM(name, src_id, branch_vector, branch);
                register_monitor_item(src_id, name, branch_vector, cover_vector, COVER);
                register_monitor_item(src_id, name, branch_vector, avg_vector, AVG);
                break;
            case SRC_MATYPE:
                GET_MONITOR_ITEM(name, src_id, match_type_vector, match_type);
                register_monitor_item(src_id, name, match_type_vector, cover_vector, COVER);
                register_monitor_item(src_id, name, match_type_vector, avg_vector, AVG);
                break;
            default :
                register_monitor_item(src_id, name, cover_vector, COVER);
                register_monitor_item(src_id, name, avg_vector, AVG);
        }
    }
    return 0;
}
int register_monitor_item_format(char* format, ...) {
    bsl::string path = "FEEDAS.";
    va_list argp;
    va_start(argp, format);
    path.vappendf(format, argp);
    if (path.find(PV_MONITOR) != std::string::npos) {
        CDEBUG_LOG("item[%s] REGISTER_TIME_AVG_MONITOR_ITEM", path.c_str());
        REGISTER_TIME_AVG_MONITOR_ITEM(path.c_str());
    } else {
        REGISTER_COUNT_AVG_MONITOR_ITEM(path.c_str());
    }
    PD()->monitor_item_set.insert(path);
    CDEBUG_LOG("insert item[%s]", path.c_str());

    if (g_switches_on(fix_va_end)) {
        va_end(argp);
        CDEBUG_LOG("va_end argp");
    }

    return 0;
}

int register_monitor_item(
        const char* src_id,
        const char* name,
        std::vector<bsl::string>& item_vector,
        const char* tag) {

        for (size_t i = 0; i < item_vector.size(); ++i) {
            register_monitor_item_format("%s.%s.HHTAGSsrcid.%sHHTAGSquotatype.%s",
                   name, item_vector[i].c_str(), src_id, tag);
        }
        return 0;
}
int register_monitor_item(
        const char* src_id,
        const char* name,
        std::vector<bsl::string>& type_vector,
        std::vector<bsl::string>& item_vector,
        const char* tag) {

        for (size_t i = 0; i < type_vector.size(); ++i) {
            for (size_t k = 0; k < item_vector.size(); ++k) {
                register_monitor_item_format("%s.%s.HHTAGSsrcid.%sHHTAGSsubtype.%sHHTAGSquotatype.%s",
                        name, item_vector[k].c_str(), src_id, type_vector[i].c_str(), tag);
            }
        }
        return 0;
}

int register_roiq_monitor_item(
        const char* name) {
        if (g_switches_on(as_roiq_cmatch_monitor)) {
            CDEBUG_LOG("switch as_roiq_cmatch_monitor is on");
            std::string as_roiq_monitor_cmatchs = PD()->global_params_conf->as_roiq_monitor_cmatchs();
            std::vector<std::string> cmatchs_vector;
            boost::split(cmatchs_vector, as_roiq_monitor_cmatchs, boost::is_any_of(","));
            for (size_t i = 0; i < cmatchs_vector.size(); ++i) {
                for (size_t j = 0; j < OCPC_LEVEL_SIZE; ++j) {
                    for (size_t k = 0; k < TRANS_TYPE_SIZE; ++k){
                        register_monitor_item_format(
                            "%s.HHTAGScmatch.%sHHTAGSocpc_level.%dHHTAGStrans_type.%dHHTAGSquotatype.avg",
                            name, cmatchs_vector[i].c_str(), j, k);
                        register_monitor_item_format(
                            "%s.adv_num.HHTAGScmatch.%sHHTAGSocpc_level.%dHHTAGStrans_type.%dHHTAGSquotatype.avg",
                            name, cmatchs_vector[i].c_str(), j, k);
                    }
                }
            }
        } else {
            for (size_t i = 0; i < OCPC_LEVEL_SIZE; ++i) {
                for (size_t k = 0; k < TRANS_TYPE_SIZE; ++k) {
                    register_monitor_item_format(
                        "%s.HHTAGSocpc_level.%dHHTAGStrans_type.%dHHTAGSquotatype.avg",
                        name, i, k);
                    register_monitor_item_format(
                        "%s.adv_num.HHTAGSocpc_level.%dHHTAGStrans_type.%dHHTAGSquotatype.avg",
                        name, i, k);
                }
            }
        }
        return 0;
}

int register_wconvq_monitor_item(
        const char* name) {
        if (g_switches_on(wconvq_monitor)) {
            std::string wconvq_monitor_cmatchs = PD()->global_params_conf->wconvq_monitor_cmatchs();
            std::vector<std::string> cmatchs_vector;
            boost::split(cmatchs_vector, wconvq_monitor_cmatchs, boost::is_any_of(","));
            for (size_t i = 0; i < cmatchs_vector.size(); ++i) {
                //ocpc_click_mode
                for (size_t j = 0; j < OCPC_CLICK_MODE_SIZE; ++j) {
                    register_monitor_item_format(
                        "%s.HHTAGScmatch.%sHHTAGSocpc_click_mode.%dHHTAGSquotatype.avg",
                        name, cmatchs_vector[i].c_str(), j);
                    register_monitor_item_format(
                        "%s.adv_num.HHTAGScmatch.%sHHTAGSocpc_click_mode.%dHHTAGSquotatype.avg",
                        name, cmatchs_vector[i].c_str(), j);
                }
            }
        }
        return 0;
}

int add_monitor_item(int value, char* format, ...) {
    bsl::string path = "FEEDAS.";
    bsl::string path_cover;
    bsl::string path_avg;
    va_list argp;
    va_start(argp, format);
    path.vappendf(format, argp);
    path_cover.appendf("%sHHTAGSquotatype.cover", path.c_str());
    path_avg.appendf("%sHHTAGSquotatype.avg", path.c_str());
    if (value > 0) {
        FEEDAS_ADD_MONITOR_CHECK(path_cover.c_str(), 1);
        FEEDAS_ADD_MONITOR_CHECK(path_avg.c_str(), value);
    } else {
        FEEDAS_ADD_MONITOR_CHECK(path_cover.c_str(), 0);
    }

    if (g_switches_on(fix_va_end)) {
        va_end(argp);
        CDEBUG_LOG("va_end argp");
    }

    return 0;
}

int record_adv_monitor(
        im::remix::QueryContext* q_ctx,
        advt_data_t* adv,
        int reason,
        int num) {

    CHECK_STAT((adv != NULL), -1, "adv is null");
    CHECK_STAT((reason < ADV_FILTER_COUNT), -1, "reason is invalid");
    ThreadData& td = TD(q_ctx);

    if (g_switches_on(report_filter_info_to_sonar)) {
        CDEBUG_LOG("report filter info to sonar");
        sonar::interface::SonarAdvInfo* sonarAdvInfo = td.sonar_filter_info->add_filter_info_list();
        sonarAdvInfo->set_idea_id(adv->idea_id);
        sonarAdvInfo->set_unit_id(adv->unit_id);
        sonarAdvInfo->set_plan_id(adv->plan_id);
        sonarAdvInfo->set_userid(adv->user_id);
        sonarAdvInfo->set_status(1);
        sonarAdvInfo->set_filter_id(reason);
        sonarAdvInfo->set_mining_type(adv->mining_type);
        sonarAdvInfo->set_bid_type(adv->bid_type);
        sonarAdvInfo->set_match_type(adv->match_type);
        sonarAdvInfo->set_q_value(adv->roiq);
        sonarAdvInfo->set_mt(adv->mt_id);
        sonarAdvInfo->set_cmatch(adv->cmatch);
        sonarAdvInfo->set_cpm(adv->ad_cpm);
        sonarAdvInfo->set_bid(adv->bid());
        sonarAdvInfo->set_ocpc_bid(adv->ocpc_bid);
        sonarAdvInfo->set_ocpc_level(adv->ocpc_level);
    }

    uint32_t match_type = check_match_type(adv);
    if (TD(q_ctx).aspreq_data.need_funnel_info) {
        //gid_finish = 0（默认值）时，增减都是对全部src生效,否则对单个数据源生效
        if (TD(q_ctx).gid_finish) {//gid策略完成后，对单个数据源生效
            for (int idx = 0; idx < TD(q_ctx).aspreq_data.src_num; ++idx) {
                if (adv->src_id == TD(q_ctx).aspreq_data.src_id[idx]) {
                    record_src_adv_funnel_info(q_ctx, adv, idx, reason, num);
                    break;
                }
            }
        } else {//对所有数据源生效
            for (int idx = 0; idx < TD(q_ctx).aspreq_data.src_num; ++idx) {
                record_src_adv_funnel_info(q_ctx, adv, idx, reason, num);
            }
        }
    }

    if (g_switches_on(add_store_product)) {
        if (adv->ad_type == STORE_PRODUCT_AD_TYPE) {
            // 参数值num可能为1/-1，此处无视num，当reason为ORI_NUM时，参数为1，我们把这个广告的
            // filter reason记为ORI_NUM，即0，表示该广告未被过滤
            // 当参数为-1(reason此时非ORI_NUM)，我们记下该广告真实被过滤的原因
        }
    }
    if (adv->is_authentic_q) {
        TD(q_ctx).authentic_adv_filter_monitor[match_type][reason] += abs(num);
        TD(q_ctx).authentic_adv_filter_monitor[match_type][ADV_REAMIN_NUM] += num;
    } else {
        TD(q_ctx).unauthentic_adv_filter_monitor[match_type][reason] += abs(num);
        TD(q_ctx).unauthentic_adv_filter_monitor[match_type][ADV_REAMIN_NUM] += num;
    }
    
    TD(q_ctx).adv_filter_monitor[match_type][reason] += abs(num);
    TD(q_ctx).adv_filter_monitor[match_type][ADV_REAMIN_NUM] += num;
    TD(q_ctx).all_adv_filter_monitor[reason] += abs(num);
    TD(q_ctx).all_adv_filter_monitor[ADV_REAMIN_NUM] += num;
    CDEBUG_LOG("all_adv_filter_monitor reason=[%u] num=[%u]", reason, abs(num));

    if (g_switches_on(nl_add_notice_log) && adv->mining_type == PD()->global_params_conf->nl_mining_type()) {
        TD(q_ctx).nl_all_adv_filter_monitor[reason] += abs(num);
        TD(q_ctx).nl_all_adv_filter_monitor[ADV_REAMIN_NUM] += num;
        CDEBUG_LOG("nl_idea[%lu] filter_reason[%d]", adv->idea_id, reason);
    }

    if (g_switches_on(enable_ecom_monitor)) {
        int ecom_monitor_type = mapping_ecom_monitor_idx(adv->trans_type);
        if (ecom_monitor_type >= 0) {
            td.ecom_adv_filter_monitor[ecom_monitor_type][reason] += abs(num);
            td.ecom_adv_filter_monitor[ecom_monitor_type][ADV_REAMIN_NUM] += num;
            CDEBUG_LOG("ecom_adv_filter_monitor ecom_monitor_type[%d] reason=[%u] num=[%u]", 
                ecom_monitor_type, reason, abs(num));
        }
    }
    return 0;
}

int check_adv_type(advt_data_t* adv) {
    if (adv->ad_type == BAICHUAN_AD_TYPE1 ||
        adv->ad_type == BAICHUAN_AD_TYPE2 ||
        adv->ad_type == BAICHUAN_FC_AD_TYPE ||
        adv->ad_type == BAICHUAN_FC_PROXY_AD_TYPE) {
        return 1;
    }
    return 0;
}
uint32_t check_match_type(advt_data_t* adv) {
    if (check_adv_type(adv)) {
        if (adv->match_type > 0 &&
            adv->match_type < BS_ADV_COUNT) {
            return adv->match_type;
        }
    }
    return 0;
}
int record_adv_info_monitor(
        im::remix::QueryContext* q_ctx,
        adv_list_t* advlist) {
    CHECK_STAT((q_ctx != NULL && advlist != NULL), -1, "advlist is null");
    if (advlist->size() == 0) {
        CDEBUG_LOG("advlist is empty");
        return 0;
    }
    int count = 0;
    for (iterator iter = advlist->begin();
            iter != advlist->end() && count < MAX_ADV_MONITOR_NUM; ++iter) {
        int match_type = check_match_type(*iter);
        TD(q_ctx).adv_monitor[count][IS_VALID] = 1;
        TD(q_ctx).adv_monitor[count][MATCH_TYPE] = match_type;
        TD(q_ctx).adv_monitor[count][BID] = (*iter)->bid;
        TD(q_ctx).adv_monitor[count][PRICE] = (*iter)->price;
        TD(q_ctx).adv_monitor[count][CHARGE_RATE] = (*iter)->price / (*iter)->bid;
        TD(q_ctx).adv_monitor[count][CTRQ] = (*iter)->orig_ctrq;
        count++;
    }

    return 0;
}

void merge_monitor_list(std::vector<uint32_t>& dst, const std::vector<uint32_t>& src) {
    if (src.size() < 2) {
        return;
    }
    dst.insert(dst.end(), src.begin() + 1, src.end());
}

int monitor_record_q(
        im::remix::QueryContext* q_ctx,
        advt_data_t* adv,
        const char* q_name,
        uint32_t q_value,
        uint32_t advlist_size) {
    CHECK_STAT((q_ctx != NULL && adv != NULL), -1, "adv or q_ctx is null");
    if (g_switches_on(trace_q_with_mri) && !(im::mri::is_trace(im::mri::FieldGroup::BUSINESS)
            && TD(q_ctx).mri_need_trace != 0)) {
        return 0;
    }
    if (TD(q_ctx).q_value_monitor.find(q_name) == TD(q_ctx).q_value_monitor.end()) {
        CDEBUG_LOG("init %s advlist in monitor_record_q", q_name);
        std::vector<uint32_t> q_value_list;
        q_value_list.emplace_back(advlist_size);
        q_value_list.emplace_back(q_value);
        TD(q_ctx).q_value_monitor[q_name] = q_value_list;
    } else {
        TD(q_ctx).q_value_monitor[q_name].push_back(q_value);
    }
    if (g_switches_on(funnel_bid_type_update)) {
        if (adv->bid_type >= ADV_BID_TYPE_COUNT) {
            CWARNING_LOG("bid_type %u is bigger than ADV_BID_TYPE_COUNT %d", adv->bid_type, ADV_BID_TYPE_COUNT);
            return -1;
        }
        if (TD(q_ctx).q_value_bidtype_monitor.find(q_name) == TD(q_ctx).q_value_bidtype_monitor.end()) {
            std::vector<std::vector<uint32_t> > q_value_bidtype_list;
            for (int bidtype_idx = 0; bidtype_idx < ADV_BID_TYPE_COUNT; bidtype_idx++) {
                std::vector<uint32_t> tmp_vec;
                tmp_vec.push_back(TD(q_ctx).ori_adv_list_bidtype_size[bidtype_idx]);
                q_value_bidtype_list.push_back(tmp_vec);
            }
            q_value_bidtype_list[adv->bid_type].push_back(q_value); 
            TD(q_ctx).q_value_bidtype_monitor[q_name] = q_value_bidtype_list;
        } else {
            TD(q_ctx).q_value_bidtype_monitor[q_name][adv->bid_type].push_back(q_value);
        }
        CDEBUG_LOG("monitor_record_q name[%s] value[%u] bid_type[%u]", q_name, q_value, adv->bid_type);
    } else {
        CDEBUG_LOG("monitor_record_q name[%s] value[%u]", q_name, q_value);
    }
    return 0;
}

int monitor_record_ecom_q(
        im::remix::QueryContext* q_ctx,
        advt_data_t* adv,
        const char* q_name,
        uint32_t q_value,
        const std::vector<uint32_t>& ecom_advlist) {
    CHECK_STAT((q_ctx != NULL && adv != NULL), -1, "adv or q_ctx is null");
    ThreadData& td = TD(q_ctx);
    if (adv->trans_type != TRANS_TYPE_ECOMMENCE_STORE_ORDER && adv->trans_type != TRANS_TYPE_DXD_ONLINEPAY) {
        CDEBUG_LOG("monitor_record_ecom_q adv trans_type[%u] not match, pass", adv->trans_type);
        return -1;
    }

    if (strcmp(q_name, FEEDROIQ_DNN_PAYTYPE_NAME) == 0 || strcmp(q_name, UNIFIED_FEEDROIQ_DXD_NAME) == 0 ||
        strcmp(q_name, UNIFIED_FEEDROIQ_FORM_NAME) == 0 || strcmp(q_name, FEED_E2E_CVRQ_NAME) == 0 ||
        strcmp(q_name, FEED_ASQ_NAME) == 0 || strcmp(q_name, FEED_XQ_NAME) == 0 ||
        strcmp(q_name, VIDEOFEEDASQ_NAME) == 0) {

        int ecom_monitor_type = mapping_ecom_monitor_idx(adv->trans_type);
        if (ecom_monitor_type < 0) {
            return -1;
        }
        std::map<std::string, std::vector<uint32_t>>& sub_ecom_q_monitor = td.ecom_q_value_monitor[ecom_monitor_type];
        if (sub_ecom_q_monitor.find(q_name) == sub_ecom_q_monitor.end()) {
            std::vector<uint32_t> q_value_list;
            q_value_list.emplace_back(ecom_advlist[ecom_monitor_type]);
            q_value_list.emplace_back(q_value);
            sub_ecom_q_monitor[q_name] = q_value_list;
        } else {
            sub_ecom_q_monitor[q_name].emplace_back(q_value);
        }
        CDEBUG_LOG("monitor_record_ecom_q ecom_type[%d] name[%s] value[%u]", ecom_monitor_type, q_name, q_value);
    } else {
        CDEBUG_LOG("monitor_record_ecom_q name[%s] is not match ecom_monitor q, pass", q_name);
        return -1;
    }
    return 0;
}

int monitor_record_q_advlist(
        im::remix::QueryContext* q_ctx,
        const std::vector<std::string>& q_names,
        uint32_t advlist_size) {
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    if (g_switches_on(trace_q_with_mri) && !(im::mri::is_trace(im::mri::FieldGroup::BUSINESS)
            && TD(q_ctx).mri_need_trace != 0)) {
        return 0;
    }
    for (auto q_name : q_names) {
        if (TD(q_ctx).q_value_monitor.find(q_name) == TD(q_ctx).q_value_monitor.end()) {
            CDEBUG_LOG("init %s advlist in monitor_record_q_advlist", q_name.c_str());
            std::vector<uint32_t> q_value_list;
            q_value_list.emplace_back(advlist_size);
            TD(q_ctx).q_value_monitor[q_name] = q_value_list;
        }
    }
    return 0;
}

int monitor_record_q_value(
        im::remix::QueryContext* q_ctx,
        const char* q_name,
        uint32_t q_value) {
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    if (g_switches_on(trace_q_with_mri) && !(im::mri::is_trace(im::mri::FieldGroup::BUSINESS)
            && TD(q_ctx).mri_need_trace != 0)) {
        return 0;
    }
    if (g_switches_on(record_q_value)
            && TD(q_ctx).q_value_monitor.find(q_name) != TD(q_ctx).q_value_monitor.end()) {
        TD(q_ctx).q_value_monitor[q_name].push_back(q_value);
    }
    return 0;
}

int mapping_ecom_monitor_idx(uint32_t trans_type) {
    int ecom_monitor_type = -1;
    if (trans_type == TRANS_TYPE_ECOMMENCE_STORE_ORDER) {
        ecom_monitor_type = ECOM_ORDER;
    } else if (trans_type == TRANS_TYPE_DXD_ONLINEPAY) {
        ecom_monitor_type = ECOM_PAY;
    }
    CDEBUG_LOG("mapping_ecom_monitor_idx adv trans_type is [%u], ecom_monitor_type is [%d]", 
        trans_type, ecom_monitor_type);
    return ecom_monitor_type;
}

int monitor_record_general_value(
        im::remix::QueryContext* q_ctx,
        const float general_value,
        const char* general_small_name,
        const char* general_big_name = "general") {
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    if (TD(q_ctx).general_value_monitor.find(general_small_name) == TD(q_ctx).general_value_monitor.end()) {
        std::vector<float> general_value_list;
        general_value_list.push_back(general_value);
        TD(q_ctx).general_value_monitor[general_small_name] = general_value_list;
    } else {
        TD(q_ctx).general_value_monitor[general_small_name].push_back(general_value);
    }
    TD(q_ctx).general_value_monitor_name_map[general_small_name] = general_big_name;
    CDEBUG_LOG("monitor_record_general_value big_name[%s] small_name[%s] value[%f]", 
            general_big_name, general_small_name, general_value);
    return 0;
}

int record_src_adv_funnel_info(
        im::remix::QueryContext* q_ctx,
        advt_data_t* adv,
        int src_id_idx,
        int reason,
        int num) {
    CHECK_STAT((q_ctx != NULL && adv != NULL), -1, "adv or q_ctx is null");
    if (src_id_idx >= TD(q_ctx).aspreq_data.src_num) {
        return -1;
    }

    uint32_t bid_type = adv->bid_type;
    if (g_switches_on(funnel_bid_type_update)) {
        if (reason >= ADV_FILTER_COUNT || bid_type >= ADV_BID_TYPE_COUNT) {
            CWARNING_LOG("reason %d is bigger than ADV_FILTER_COUNT %d or bid_type %u is bigger than ADV_BID_TYPE_COUNT %d",
                    reason, ADV_FILTER_COUNT, bid_type, ADV_BID_TYPE_COUNT);
            return -1;
        }
    }

    uint32_t match_type = adv->match_type;
    if (adv->ad_type < PA_CAMPAIGN_AD_TYPE) {//from feed, ad type = 4,187,188,189
        if (g_switches_on(funnel_bid_type_update)) {
            if (TD(q_ctx).src_feed_filter_bidtype_info_vector[src_id_idx][reason].find(match_type) == 
                    TD(q_ctx).src_feed_filter_bidtype_info_vector[src_id_idx][reason].end()) {
                std::vector<uint32_t> bidtype_vec(ADV_BID_TYPE_COUNT, 0);
                TD(q_ctx).src_feed_filter_bidtype_info_vector[src_id_idx][reason][match_type] = bidtype_vec;
                TD(q_ctx).src_feed_filter_bidtype_info_vector[src_id_idx][reason][match_type][bid_type] = abs(num);   
            } else {
                TD(q_ctx).src_feed_filter_bidtype_info_vector[src_id_idx][reason][match_type][bid_type] += abs(num);   
            }

            if (TD(q_ctx).src_feed_filter_bidtype_info_vector[src_id_idx][ADV_REAMIN_NUM].find(match_type) ==
                    TD(q_ctx).src_feed_filter_bidtype_info_vector[src_id_idx][ADV_REAMIN_NUM].end()) {
                std::vector<uint32_t> bidtype_vec(ADV_BID_TYPE_COUNT, 0);
                TD(q_ctx).src_feed_filter_bidtype_info_vector[src_id_idx][ADV_REAMIN_NUM][match_type] = bidtype_vec;
                TD(q_ctx).src_feed_filter_bidtype_info_vector[src_id_idx][ADV_REAMIN_NUM][match_type][bid_type] = num;
            } else {
                TD(q_ctx).src_feed_filter_bidtype_info_vector[src_id_idx][ADV_REAMIN_NUM][match_type][bid_type] += num;
            }
        }

        if (TD(q_ctx).src_feed_filter_info_vector[src_id_idx][reason].find(match_type) == 
                TD(q_ctx).src_feed_filter_info_vector[src_id_idx][reason].end()) {
            TD(q_ctx).src_feed_filter_info_vector[src_id_idx][reason][match_type] = abs(num);   
        } else {
            TD(q_ctx).src_feed_filter_info_vector[src_id_idx][reason][match_type] += abs(num);
        }

        if (TD(q_ctx).src_feed_filter_info_vector[src_id_idx][ADV_REAMIN_NUM].find(match_type) ==
                TD(q_ctx).src_feed_filter_info_vector[src_id_idx][ADV_REAMIN_NUM].end()) {
            TD(q_ctx).src_feed_filter_info_vector[src_id_idx][ADV_REAMIN_NUM][match_type] = num; 
        } else {
            TD(q_ctx).src_feed_filter_info_vector[src_id_idx][ADV_REAMIN_NUM][match_type] += num;
        }

        if (g_switches_on(funnel_mri_update_sum)) {
            //use match_type = 0 to record the sum of these match_type
            if (TD(q_ctx).src_feed_filter_info_vector[src_id_idx][reason].find(0) == 
                    TD(q_ctx).src_feed_filter_info_vector[src_id_idx][reason].end()) {
                TD(q_ctx).src_feed_filter_info_vector[src_id_idx][reason][0] = abs(num);   
            } else {
                TD(q_ctx).src_feed_filter_info_vector[src_id_idx][reason][0] += abs(num);
            }
    
            if (TD(q_ctx).src_feed_filter_info_vector[src_id_idx][ADV_REAMIN_NUM].find(0) ==
                    TD(q_ctx).src_feed_filter_info_vector[src_id_idx][ADV_REAMIN_NUM].end()) {
                TD(q_ctx).src_feed_filter_info_vector[src_id_idx][ADV_REAMIN_NUM][0] = num; 
            } else {
                TD(q_ctx).src_feed_filter_info_vector[src_id_idx][ADV_REAMIN_NUM][0] += num;
            }
        }
    }

    if (adv->ad_type == PA_CAMPAIGN_AD_TYPE || adv->ad_type == PA_PRODUCT_AD_TYPE) {
        if (g_switches_on(funnel_bid_type_update)) {
            if (TD(q_ctx).src_pa_filter_bidtype_info_vector[src_id_idx][reason].find(match_type) == 
                    TD(q_ctx).src_pa_filter_bidtype_info_vector[src_id_idx][reason].end()) {
                std::vector<uint32_t> bidtype_vec(ADV_BID_TYPE_COUNT, 0);
                TD(q_ctx).src_pa_filter_bidtype_info_vector[src_id_idx][reason][match_type] = bidtype_vec;   
                TD(q_ctx).src_pa_filter_bidtype_info_vector[src_id_idx][reason][match_type][bid_type] = abs(num);   
            } else {
                TD(q_ctx).src_pa_filter_bidtype_info_vector[src_id_idx][reason][match_type][bid_type] += abs(num);
            }

            if (TD(q_ctx).src_pa_filter_bidtype_info_vector[src_id_idx][ADV_REAMIN_NUM].find(match_type) ==
                    TD(q_ctx).src_pa_filter_bidtype_info_vector[src_id_idx][ADV_REAMIN_NUM].end()) {
                std::vector<uint32_t> bidtype_vec(ADV_BID_TYPE_COUNT, 0);
                TD(q_ctx).src_pa_filter_bidtype_info_vector[src_id_idx][ADV_REAMIN_NUM][match_type] = bidtype_vec;
                TD(q_ctx).src_pa_filter_bidtype_info_vector[src_id_idx][ADV_REAMIN_NUM][match_type][bid_type] = num; 
            } else {
                TD(q_ctx).src_pa_filter_bidtype_info_vector[src_id_idx][ADV_REAMIN_NUM][match_type][bid_type] += num;
            }
        }
        if (TD(q_ctx).src_pa_filter_info_vector[src_id_idx][reason].find(match_type) == 
                TD(q_ctx).src_pa_filter_info_vector[src_id_idx][reason].end()) {
            TD(q_ctx).src_pa_filter_info_vector[src_id_idx][reason][match_type] = abs(num);   
        } else {
            TD(q_ctx).src_pa_filter_info_vector[src_id_idx][reason][match_type] += abs(num);
        }

        if (TD(q_ctx).src_pa_filter_info_vector[src_id_idx][ADV_REAMIN_NUM].find(match_type) ==
                TD(q_ctx).src_pa_filter_info_vector[src_id_idx][ADV_REAMIN_NUM].end()) {
            TD(q_ctx).src_pa_filter_info_vector[src_id_idx][ADV_REAMIN_NUM][match_type] = num; 
        } else {
            TD(q_ctx).src_pa_filter_info_vector[src_id_idx][ADV_REAMIN_NUM][match_type] += num;
        }

        if (g_switches_on(funnel_mri_update_sum)) {
            if (TD(q_ctx).src_pa_filter_info_vector[src_id_idx][reason].find(0) == 
                    TD(q_ctx).src_pa_filter_info_vector[src_id_idx][reason].end()) {
                TD(q_ctx).src_pa_filter_info_vector[src_id_idx][reason][0] = abs(num);   
            } else {
                TD(q_ctx).src_pa_filter_info_vector[src_id_idx][reason][0] += abs(num);
            }
    
            if (TD(q_ctx).src_pa_filter_info_vector[src_id_idx][ADV_REAMIN_NUM].find(0) ==
                    TD(q_ctx).src_pa_filter_info_vector[src_id_idx][ADV_REAMIN_NUM].end()) {
                TD(q_ctx).src_pa_filter_info_vector[src_id_idx][ADV_REAMIN_NUM][0] = num; 
            } else {
                TD(q_ctx).src_pa_filter_info_vector[src_id_idx][ADV_REAMIN_NUM][0] += num;
            }
        }
    }

    if (g_switches_on(funnel_store)) {
        if (adv->ad_type == STORE_PRODUCT_AD_TYPE) {
            if (TD(q_ctx).src_store_filter_bidtype_info_vector[src_id_idx][reason].find(match_type) == 
                    TD(q_ctx).src_store_filter_bidtype_info_vector[src_id_idx][reason].end()) {
                std::vector<uint32_t> bidtype_vec(ADV_BID_TYPE_COUNT, 0);
                TD(q_ctx).src_store_filter_bidtype_info_vector[src_id_idx][reason][match_type] = bidtype_vec;
                TD(q_ctx).src_store_filter_bidtype_info_vector[src_id_idx][reason][match_type][bid_type] = abs(num);
            } else {
                TD(q_ctx).src_store_filter_bidtype_info_vector[src_id_idx][reason][match_type][bid_type] += abs(num);
            }

            if (TD(q_ctx).src_store_filter_bidtype_info_vector[src_id_idx][ADV_REAMIN_NUM].find(match_type) ==
                    TD(q_ctx).src_store_filter_bidtype_info_vector[src_id_idx][ADV_REAMIN_NUM].end()) {
                std::vector<uint32_t> bidtype_vec(ADV_BID_TYPE_COUNT, 0);
                TD(q_ctx).src_store_filter_bidtype_info_vector[src_id_idx][ADV_REAMIN_NUM][match_type] = bidtype_vec;
                TD(q_ctx).src_store_filter_bidtype_info_vector[src_id_idx][ADV_REAMIN_NUM][match_type][bid_type] = num;
            } else {
                TD(q_ctx).src_store_filter_bidtype_info_vector[src_id_idx][ADV_REAMIN_NUM][match_type][bid_type] += num;
            }
        }

        if (adv->ad_type == PA_ECOMMENCE_STORE_CREATIVE_AD_TYPE || adv->ad_type == PA_ECOMMENCE_STORE_PRODUCT_AD_TYPE) {
            if (TD(q_ctx).src_onlinestore_filter_bidtype_info_vector[src_id_idx][reason].find(match_type) == 
                    TD(q_ctx).src_onlinestore_filter_bidtype_info_vector[src_id_idx][reason].end()) {
                std::vector<uint32_t> bidtype_vec(ADV_BID_TYPE_COUNT, 0);
                TD(q_ctx).src_onlinestore_filter_bidtype_info_vector[src_id_idx][reason][match_type] = bidtype_vec;
                TD(q_ctx).src_onlinestore_filter_bidtype_info_vector[src_id_idx][reason][match_type][bid_type] = abs(num);
            } else {
                TD(q_ctx).src_onlinestore_filter_bidtype_info_vector[src_id_idx][reason][match_type][bid_type] += abs(num);
            }

            if (TD(q_ctx).src_onlinestore_filter_bidtype_info_vector[src_id_idx][ADV_REAMIN_NUM].find(match_type) ==
                    TD(q_ctx).src_onlinestore_filter_bidtype_info_vector[src_id_idx][ADV_REAMIN_NUM].end()) {
                std::vector<uint32_t> bidtype_vec(ADV_BID_TYPE_COUNT, 0);
                TD(q_ctx).src_onlinestore_filter_bidtype_info_vector[src_id_idx][ADV_REAMIN_NUM][match_type] = bidtype_vec;
                TD(q_ctx).src_onlinestore_filter_bidtype_info_vector[src_id_idx][ADV_REAMIN_NUM][match_type][bid_type] = num;
            } else {
                TD(q_ctx).src_onlinestore_filter_bidtype_info_vector[src_id_idx][ADV_REAMIN_NUM][match_type][bid_type] += num;
            }
        }
    }

    if (adv->ad_type == GD_PRODUCT_AD_TYPE) {
        TD(q_ctx).src_gd_filter_info[src_id_idx][reason] += abs(num);
        TD(q_ctx).src_gd_filter_info[src_id_idx][ADV_REAMIN_NUM] += num;
    }

    CDEBUG_LOG("feedas_funnel_info record src_id=[%d] ad_type=[%u] reason=[%u] num=[%u]", TD(q_ctx).aspreq_data.src_id[src_id_idx], adv->ad_type, reason, abs(num));
    return 0;
}

}
}
}

/* vim: set expandtab ts=4 sw=4 sts=4 tw=100: */
