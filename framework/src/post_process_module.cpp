/***************************************************************************
 *
 * Copyright (c) 2016 Baidu.com, Inc. All Rights Reserved
 *
 **************************************************************************/




/**
 * @file src/post_process_module.cpp
 * @author fangyanwu(com@baidu.com)
 * @date 2016/12/03 09:19:56
 * @brief
 *
 **/

#include "post_process_module.h"
#include "adrest_process_module.h"
#include "feedas_defines.h"
#include "feedas_utils.h"
#include "feedas_adv_data.h"
#include "common_data_struct.h"
#include "feedas_thread_data.h"
#include "req_process_module.h"
#include "data_manager_module.h"
#include "upin_process_module.h"
#include "upin_data.h"
#include "feedas_dict.h"
#include "usercenter_process_module.h"
#include "feedas_rcv_url.h"
#include "feedas_lib_md5.h"
#include "libsfenc.h"
#include "enc_util/karea_util.h"
#include "el_string.h"
#include "feedas_ubmonitor.h"
#include "feedas_gflags.h"
#include "feedas_debugpf_api.h"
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
#include "novel_label_user_dict.pb.h"
#include "bsl/var/GbkJsonDeserializer.h"
#include "bes_adcpm_fea_dict_post.pb.h"
#include "zhitou_device_url.pb.h"
#include "intentservice_process_module.h"
#include "zhitou_url_whitelist_dict.pb.h"
#include <float.h>
#include <math.h>
#include "price.h"
#include "feedas_mri_trace.h"
#include "litesearch_redis_process_module.h"

using google::protobuf::Descriptor;
using google::protobuf::FieldDescriptor;
using google::protobuf::Reflection;

namespace feed {
namespace feedas {
MODULE_REGISTER(PostProcessModule);

using::uap::utility::ei_transformer::mizong::UserLocations;

static int CONDITION_NUMS = 6;
const uint32_t LIVEROOM_MAX_LEN = 4096;
enum RecReasonConditionIndex {
    RECREASON_AGE = 0,
    RECREASON_GENDER,
    RECREASON_STAGE,
    RECREASON_EDU,
    RECREASON_QUERY,
    RECREASON_INTEREST
};
// 添加Notice日志
void PostProcessQueryCtx::record_notice_log(im::remix::QueryContext *q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    ThreadData& td = TD(q_ctx);
    bsl::string& notice_log = td.notice_log_buffer;
    if (g_switches_on(bes_zhitou_url)) {
        notice_log.appendf("is_zhitou=%d ", td.is_bes_zhitou_url);
    }
    if (g_switches_on(allow_newstyle_degrade_notice)) {
        notice_log.appendf("f_new_mt_deg=%u ", td.newstyle_mt_adv_degrade_by_position_new_length_notice);
    }

    return;
}
// 添加监控项
void PostProcessQueryCtx::record_monitor_items(im::remix::QueryContext* qctx) {
    CHECK_NULL_VOID(qctx);
    FEEDAS_ADD_MONITOR(ubmonitor::POST_PROCESS_TIME, _mod_query_time.usec_elapsed());
    return;
}

int PostProcessProcData::initialize(const im::remix::RemixConfUnit *module_conf_unit) {
    CHECK_WARNING_RETURN(module_conf_unit);
    CDEBUG_LOG("post proc_data init");

    char conf_path[MAX_FILE_NAME_LEN];
    char conf_file[MAX_FILE_NAME_LEN];
    if (module_conf_unit->get_conf_cstr("ENC_CONF_PATH",
                conf_path, sizeof(conf_path)) != 0) {
        CFATAL_LOG("failed to load ENC_CONF_PATH");
        return -1;
    }
    if (module_conf_unit->get_conf_cstr("ENC_CONF_FILE",
                conf_file, sizeof(conf_file)) != 0) {
        CFATAL_LOG("failed to load ENC_CONF_FILE");
        return -1;
    }

    if (!FLAGS_enc_fix) {
        if (enc_init(conf_path, conf_file, &logstat, NULL) != 0) {
            CFATAL_LOG("enc_init fail");
            return -1;
        }
    }

    return 0;
}

im::remix::remix_ret_t PostProcessModule::register_conf() {
    StylePluginManager* plugin_manager = StylePluginManager::instance();
    FEEDAS_REG_CONF(plugin_manager->style_plugin_conf(),
            "./conf", "style_plugin.conf");
    return im::remix::REMIX_GO_ON;
}

im::remix::remix_ret_t PostProcessModule::run_style_process_plugins(
        im::remix::QueryContext *q_ctx) {
    CHECK_WARNING_RETURN_REMIX(NULL != q_ctx);
    MriLatencyTracer mri_tracer(&MRI_RUN_STYLE_PROCESS_PLUGINS);
    StylePluginManager* plugin_manager = StylePluginManager::instance();
    CDEBUG_LOG("start run_style_process_plugins");
    if (plugin_manager->run_all_plugins(q_ctx) != 0) {
        CWARNING_LOG("run all plugins failed");
    }
    return im::remix::REMIX_GO_ON;
}

im::remix::remix_ret_t PostProcessModule::handle_data(
        im::remix::Environment *env, im::remix::QueryContext *q_ctx) {
    MriLatencyTracer mri_tracer(&POST);

    CHECK_WARNING_RETURN_REMIX(NULL != env && NULL != q_ctx);
    //在这里加一个样式策略插件manager
    //style_process_plugins
    //以后的样式处理策略要实现插件化
    //后续的策略逐步迁移进来
    BEGIN_FUNC_TIME_TRACKER(q_ctx, "run_style_process_plugins");
    CHECK_FUNC(run_style_process_plugins(q_ctx), im::remix::REMIX_ERROR,
            "failed to run_style_process_plugins");
    END_FUNC_TIME_TRACKER(q_ctx, "run_style_process_plugins");

    //这个函数里只剩下推荐理由和final_mt_filter有用了，其他的都迁移到了run_style_process_plugins
    // 2. 处理样式相关
    BEGIN_FUNC_TIME_TRACKER(q_ctx, "post_pack_newstyle");
    CHECK_FUNC(pack_newstyle(env, q_ctx), im::remix::REMIX_ERROR,
            "failed to pack_newstyle");
    END_FUNC_TIME_TRACKER(q_ctx, "post_pack_newstyle");


    if(g_switches_on(buy_sell_redis_v1) && g_switches_on(buy_sell_interact_with_redis)) {
        // 出于bvar计数的考虑，会在写时回调，将请求逻辑前移来保证足够的latency
        CHECK_FUNC(buy_sell_logic(env, q_ctx), im::remix::REMIX_ERROR, 
                "failed to buy_sell_logic");
    }

    // 3. 包装点击串:主计费串
    BEGIN_FUNC_TIME_TRACKER(q_ctx, "post_pack_rcv_url");
    CHECK_FUNC(pack_rcv_url(env, q_ctx), im::remix::REMIX_ERROR,
            "failed to pack_rcv_url");
    END_FUNC_TIME_TRACKER(q_ctx, "post_pack_rcv_url");

    // 处理newstyle_mt计费串
    CHECK_FUNC(handle_newstyle_rcv_url(env, q_ctx),im::remix::REMIX_ERROR, 
            "failed to handle_newstyle_rcv_url"); 
    
    // 大图选项卡样式做物料处理
    if (g_switches_on(big_pic_option_cards_mt)) {
        CHECK_FUNC(handle_options_card_mt(env, q_ctx), im::remix::REMIX_ERROR,
                "failed to pack_big_pic_option_cards_mt");
    }

    // 封装mt_json和newstyle到mt_newstyle
    // 对json的改动尽量请在此之前
    CHECK_FUNC(pack_newstyle_json(env, q_ctx), im::remix::REMIX_ERROR, 
            "failed to pack_newstyle_json");

    //6. newstyle添加cpm/cpv计费串
    CHECK_FUNC(pack_newstyle_rcv_url(env, q_ctx), im::remix::REMIX_ERROR,
            "failed to pack_newstyle_rcv_url");

    CHECK_FUNC(pack_form_rcv_url(env, q_ctx), im::remix::REMIX_ERROR,
            "failed to pack_form_rcv_url");
    
    CHECK_FUNC(pack_video_target_rcv_url(env, q_ctx), im::remix::REMIX_ERROR,
            "failed to pack_video_target_rcv_url");

    // 6. GD 和 cpc 广告逻辑处理
    if (FLAGS_enable_geed && g_switches_on(enable_geed)) {
        //bes流量直接在as进行gd广告的截断，非bes流量截断策略由AFD处理
        ThreadData& td = TD(q_ctx);
        const aspreq_data_t& aspreq = td.aspreq_data;
        if (g_switches_on(geed_bes)) {
            CHECK_FUNC(geed_force_occupy_cpc_advertise(env, q_ctx), im::remix::REMIX_ERROR,
                "failed to gd_force_occupy_cpc_advertise");
        } else {
            CHECK_FUNC(merge_geed_cpc_advertise(env, q_ctx), im::remix::REMIX_ERROR, 
                "failed to merge_geed_cpc_advertise");
        }
    }

    if(g_switches_on(enable_generate_accurate_ovlexp_id)){
        CHECK_FUNC(generate_accurate_ovlexp_id(env, q_ctx), im::remix::REMIX_ERROR,
                "failed to generate_accurate_ovlexp_id");
    }

    // iaa 广告后处理
    if (!g_switches_on(buy_sell_redis_v1) && g_switches_on(buy_sell_interact_with_redis)) {
        CHECK_FUNC(buy_sell_logic(env, q_ctx), im::remix::REMIX_ERROR, 
                "failed to buy_sell_logic");
    }

    return im::remix::REMIX_GO_ON;
}

char BES_MULTI_ADCPM_DICT[] = "bes_multi_adcpm_dict";
int CaliAdcpmByRank(im::remix::QueryContext *q_ctx) {
    CHECK_WARNING_RETURN(NULL != q_ctx);
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    adv_list_t& src_show_list = td.src_show_advlist;
    const char* app_sid = aspreq_data.chargelog[0].app_sid;
    const char* tu = aspreq_data.chargelog[0].tu;
    uint32_t req_num = aspreq_data.req_num[0];
    uint32_t ratio_vec_size = 0;
    float default_multi_adcpm_ratio = PD()->global_params_conf->default_multi_adcpm_ratio();
    const feed::feedas::new_dict::z::BesMultiAdcpmDict::V* multi_adcpm_dict_ptr = NULL;
    CDEBUG_LOG("flow result app_sid[%s] tu[%s] req_num[%u]", app_sid, tu, req_num);
    if ((multi_adcpm_dict_ptr = BesMultiAdcpmDict::seek(app_sid, tu)) != NULL) {
        if (multi_adcpm_dict_ptr->req_ad_num() == req_num) {
            td._is_multi_adcpm_tu = true;
            ratio_vec_size = multi_adcpm_dict_ptr->multi_adcpm_ratio_vec_size();
            CDEBUG_LOG("hit multi_adcpm_dict app_sid[%s] tu[%s] req_num[%u] is_multi_adcpm_tu[%d] "
                    "ratio_vec_size[%u]", app_sid, tu, req_num, td._is_multi_adcpm_tu, ratio_vec_size);
            
            if (ratio_vec_size >= req_num) {
                // set dict adcpm_ratio into multi_adcpm_ratio_vector
                for (int idx = 0; idx < req_num && idx < MULTI_ADCPM_RATIO_MAX; ++idx) {
                    const auto ratio_list = multi_adcpm_dict_ptr->multi_adcpm_ratio_vec(idx);
                    td.multi_adcpm_ratio_vector[idx] = ratio_list.ad_cpm_ratio();
                    CDEBUG_LOG("add path1 ad_cpm_ratio[%.2f] into multi_adcpm_ratio_vector[%.2f]",
                            ratio_list.ad_cpm_ratio(), td.multi_adcpm_ratio_vector[idx]);
                }
            } else {
                if (ratio_vec_size == 0) {
                    // 词表为空,第一位系数1.0, 其它赋值默认值
                    float first_adcpm_ratio = 1.0;
                    td.multi_adcpm_ratio_vector[0] = first_adcpm_ratio;
                } else {
                    // 词表不为空,第一位赋值词表报价系数
                    td.multi_adcpm_ratio_vector[0] = multi_adcpm_dict_ptr->multi_adcpm_ratio_vec(0).ad_cpm_ratio();
                }
                CDEBUG_LOG("add first_adcpm_ratio into multi_adcpm_ratio_vector[%.2f]",
                            td.multi_adcpm_ratio_vector[0]);
                
                // set dict_size adcpm_ratio into multi_adcpm_ratio_vector
                for (int idx = 1; idx < (ratio_vec_size + 1) && idx < MULTI_ADCPM_RATIO_MAX; ++idx) {
                    const auto ratio_list = multi_adcpm_dict_ptr->multi_adcpm_ratio_vec(idx);
                    td.multi_adcpm_ratio_vector[idx] = ratio_list.ad_cpm_ratio();
                    CDEBUG_LOG("add path3 ad_cpm_ratio[%.2f] into multi_adcpm_ratio_vector[%.2f]",
                            ratio_list.ad_cpm_ratio(), td.multi_adcpm_ratio_vector[idx]);
                }
                // set other part adcpm_ratio into multi_adcpm_ratio_vector
                for (int idx = (ratio_vec_size + 1); idx < req_num && idx < MULTI_ADCPM_RATIO_MAX; ++idx) {
                    td.multi_adcpm_ratio_vector[idx] = default_multi_adcpm_ratio;
                    CDEBUG_LOG("add path3 default_multi_adcpm_ratio into multi_adcpm_ratio_vector[%.2f]",
                            td.multi_adcpm_ratio_vector[idx]);
                }
            }
        }
    }

    if (td._is_multi_adcpm_tu) {
        adv_list_t::iterator it = src_show_list.begin();
        uint32_t idx = 0;
        for (; it != src_show_list.end() && idx < req_num 
                    && idx < MULTI_ADCPM_RATIO_MAX; ++it, ++idx) {
            advt_data_t* adv = *it;
            if (adv == NULL) {
                CFATAL_LOG("cali_adcpm adv is null");
                return -1;
            }
            adv->ad_cpm = static_cast<uint64_t>(adv->ad_cpm * td.multi_adcpm_ratio_vector[idx]);
            adv->ad_cpm_ratio = adv->ad_cpm_ratio * td.multi_adcpm_ratio_vector[idx];
            CDEBUG_LOG("after adcpm_cali cali_adcpm_ratio[%.2f] cali_ad_cpm[%llu] "
                    "adv->ad_cpm_ratio[%.2f]", td.multi_adcpm_ratio_vector[idx], 
                    adv->ad_cpm, adv->ad_cpm_ratio());
        }
    }

    return 0;
}


char BES_MEDIA_MAX_CPM_DICT[] = "bes_media_max_cpm_dict"; 
int ProtectAdcpmNew(im::remix::QueryContext *q_ctx) {
    CHECK_WARNING_RETURN(NULL != q_ctx);
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    adv_list_t& src_show_list = td.src_show_advlist;

    uint64_t adcpm_sum = 0;
    uint64_t ad_min_cpm = aspreq_data.min_cpm * 1000;
    const char* app_sid = td.aspreq_data.chargelog[0].app_sid;
    const char* tu = td.aspreq_data.chargelog[0].tu;
    const feed::feedas::new_dict::z::BesMediaMaxCpmDict::V* max_cpm_dict_ptr = NULL;
    adv_list_t::iterator it = src_show_list.begin();
    for (; it != src_show_list.end(); ++it) {
        if (g_switches_on(protect_ad_cpm_by_maxcpm)) {
            CDEBUG_LOG("protect_ad_cpm_by_maxcpm open");
            if ((max_cpm_dict_ptr = BesMediaMaxCpmDict::seek(app_sid, tu)) != NULL){
                CDEBUG_LOG("app_sid[%s] tu[%s] hit bes_media_max_cpm_dict", app_sid, tu);
                if ((*it)->ad_cpm > max_cpm_dict_ptr->max_adcpm()) {
                    CDEBUG_LOG("before adjust ad_cpm[%u]", (*it)->ad_cpm);
                    (*it)->ad_cpm = max_cpm_dict_ptr->max_adcpm();
                    CDEBUG_LOG("after adjust ad_cpm[%u]", (*it)->ad_cpm);
                    (*it)->adcpm_type = MAX_ADCPM;
                    CDEBUG_LOG("set adcpm_type is [%u]", (*it)->adcpm_type);
                }
            }
            else if ((max_cpm_dict_ptr = BesMediaMaxCpmDict::seek(app_sid, "0")) != NULL){
                CDEBUG_LOG("app_sid[%s] tu[%s] hit bes_media_max_cpm_dict", app_sid, "0");
                if ((*it)->ad_cpm > max_cpm_dict_ptr->max_adcpm()) {
                    CDEBUG_LOG("before adjust ad_cpm[%u]", (*it)->ad_cpm);
                    (*it)->ad_cpm = max_cpm_dict_ptr->max_adcpm();
                    CDEBUG_LOG("after adjust ad_cpm[%u]", (*it)->ad_cpm);
                    (*it)->adcpm_type = MAX_ADCPM;
                    CDEBUG_LOG("set adcpm_type is [%u]", (*it)->adcpm_type);
                }
            }
        }
        if (!g_switches_on(single_ad_min_adcpm)) {
            if (g_switches_on(bes_bidding_ee_v3)) {
                if (((*it)->ee_fc_label > 0) && ((*it)->ee_ratio > 1e-6)) {
                   adcpm_sum += (uint64_t) ((float) (*it)->ad_cpm / (*it)->ee_ratio);
                }
            } else {
                adcpm_sum += (*it)->ad_cpm;
            }
        } else {
            CDEBUG_LOG("single_ad_min_adcpm: switch on");
            if ((*it)->ad_cpm < ad_min_cpm) {
                CDEBUG_LOG("single_ad_min_adcpm: filtered, ad_cpm[%u] is less than ad_min_cpm[%lu]",
                                  (*it)->ad_cpm, ad_min_cpm);
                RECORD_ADV_MONITOR(q_ctx, *it, AD_CPM_FLT_NUM, -1);
                DEBUG_RECORD_DELETED_ADV(*it, "ad_cpm filter");
                it = src_show_list.delete_adv(it, AD_CPM_FLT_NUM);
            } else {
                CDEBUG_LOG("single_ad_min_adcpm: not filtered, ad_cpm[%u] is greater than ad_min_cpm[%lu]",
                                  (*it)->ad_cpm, ad_min_cpm);
            }
        }
    }

    if (!g_switches_on(single_ad_min_adcpm)) {
        if (adcpm_sum >= ad_min_cpm) {
            CDEBUG_LOG("ProtectAdcpmNew ad_cpm_sum[%lu] is greater than min_cpm[%lu]", adcpm_sum, ad_min_cpm);
        } else {
            CDEBUG_LOG("ProtectAdcpmNew ad_cpm_sum[%lu] is less than min_cpm[%lu]", adcpm_sum, ad_min_cpm);
            src_res_t& src_res = td.src_adv_res;
            for (int src_idx = 0; src_idx < src_res.src_res_num; ++src_idx) {
                src_adv_t& src_info = src_res.src_info[src_idx];
                adv_list_t& show_advlist = src_info.src_advlist;
                adv_list_t::iterator it = show_advlist.begin();
                for (; it != show_advlist.end();) {
                    RECORD_ADV_MONITOR(q_ctx, *it, AD_CPM_FLT_NUM, -1);
                    DEBUG_RECORD_DELETED_ADV(*it, "ad_cpm filter");
                    EXPAND_ASN_DELETE(it, (&show_advlist), AD_CPM_FLT_NUM);
                }
            }
        }
    }

    return 0;
}

char BID_LAYER_CPM_THR_DICT[] = "bid_layer_cpm_thr_dict";
int AdcpmToLayerTag(im::remix::QueryContext *q_ctx) {
    CHECK_STAT((q_ctx != NULL), -1, "q_ctx is null");
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    const char* tu = aspreq_data.chargelog[0].tu;
    const float EPSILON = 1e-6;
    if (tu == NULL || tu[0] == '\0') {
        return 0;
    }
    if (aspreq_data.bid_layer_info.empty() || aspreq_data.divide_ratio < EPSILON) {
        CDEBUG_LOG("bid_layer_info or ratio is empty");
        return 0;
    }
    std::sort(aspreq_data.bid_layer_info.begin(), aspreq_data.bid_layer_info.end());
    const feed::feedas::new_dict::z::BidLayerCpmThrDict::V* res_ptr = NULL;
    std::vector<std::pair<uint64_t, uint64_t> > ad_cpm_thr_list;
    bool filter_lowest_layer = true;
    bool found_cpm_thr_flag = false;
    uint64_t ad_cpm_buff = 2000;
    uint64_t ad_cpm_add_constant = 5000;
    for (size_t index = 0; index < aspreq_data.bid_layer_info.size(); ++index) {
        uint64_t bid_layer = aspreq_data.bid_layer_info[index];
        if (bid_layer == 0) {
            filter_lowest_layer = false;
        }
        if (g_switches_on(novel_bid_layer_new)) {
            uint64_t ad_cpm_thr_dict = 0;
            if ((res_ptr = BidLayerCpmThrDict::seek(tu, bid_layer)) != NULL) {
                if (!found_cpm_thr_flag) {
                    found_cpm_thr_flag= true;
                }
                ad_cpm_thr_dict = res_ptr->ad_cpm_thr();
            }
            ad_cpm_thr_list.push_back(std::pair<uint64_t, uint64_t>(bid_layer, ad_cpm_thr_dict));
        } else {
            if ((res_ptr = BidLayerCpmThrDict::seek(tu, bid_layer)) != NULL) {
                ad_cpm_thr_list.push_back(std::pair<uint64_t, uint64_t>(bid_layer, res_ptr->ad_cpm_thr()));
            }
        }
    }
    if (g_switches_on(novel_bid_layer_new) && !found_cpm_thr_flag) {
        CDEBUG_LOG("found cpm_thr empty");
        return 0;
    } else {
        if (ad_cpm_thr_list.empty()) {
            CDEBUG_LOG("found cpm_thr empty");
            return 0;
        }
    }
    src_res_t& src_res = td.src_adv_res;
    for (size_t src_idx = 0; src_idx < src_res.src_res_num; ++src_idx) {
        src_adv_t& src_info = src_res.src_info[src_idx];
        adv_list_t& show_advlist = src_info.src_advlist;
        adv_list_t::iterator it = show_advlist.begin();
        for (; it != show_advlist.end();) {
            (*it)->ad_bid_layer = 0;
            size_t bid_layer_index = 0;
            uint64_t divide_cpm = static_cast<uint64_t>((*it)->ad_cpm * aspreq_data.divide_ratio);
            for (size_t index = 0; index < ad_cpm_thr_list.size(); ++index) {
                if (g_switches_on(novel_bid_layer_new)) {
                    if (ad_cpm_thr_list[index].second == 0) { // 未配置跳过
                        continue;
                    }
                    uint64_t ad_cpm_thr = static_cast<uint64_t>(ad_cpm_thr_list[index].second * (Q_FACTOR / 1000));
                    if (divide_cpm < ad_cpm_thr) {
                        break;
                    } else {
                        bid_layer_index = index;
                        (*it)->ad_bid_layer = ad_cpm_thr_list[index].first;
                    }
                } else {
                    uint64_t ad_cpm_thr = static_cast<uint64_t>(ad_cpm_thr_list[index].second * (Q_FACTOR / 1000));
                    if (divide_cpm < ad_cpm_thr) {
                        break;
                    } else {
                        (*it)->ad_bid_layer = ad_cpm_thr_list[index].first;
                    }
                }
            }
            if (filter_lowest_layer && (*it)->ad_bid_layer == 0) {
                CDEBUG_LOG("ad_cpm_layer_filter ad_cpm[%lu] and bid_layer[%lu]",
                    (*it)->ad_cpm, (*it)->ad_bid_layer);
                RECORD_ADV_MONITOR(q_ctx, *it, LOWEST_LAYER_FLT_NUM, -1);
                DEBUG_RECORD_DELETED_ADV(*it, "ad_cpm filter");
                it = show_advlist.delete_adv(it, LOWEST_LAYER_FLT_NUM);
                continue;
            }
            if (g_switches_on(novel_bid_layer_new)) {
                uint64_t m_ratio = static_cast<uint64_t>((Q_FACTOR / 1000) / aspreq_data.divide_ratio);
                uint64_t bid_layer_cpm = (*it)->ad_bid_layer * m_ratio;
                if (bid_layer_index < (ad_cpm_thr_list.size() - 1)) { // 非顶层的广告
                    uint64_t next_ad_cpm_thr = ad_cpm_thr_list[bid_layer_index + 1].first;
                    if (divide_cpm >= (next_ad_cpm_thr*(Q_FACTOR / 1000))) {
                        uint64_t next_ad_cpm = next_ad_cpm_thr * m_ratio;
                        (*it)->bid_layer_to_cpm = next_ad_cpm - ad_cpm_buff;
                    } else {
                        bid_layer_cpm += ad_cpm_add_constant;
                        (*it)->bid_layer_to_cpm = std::max((*it)->ad_cpm, bid_layer_cpm);
                    }
                } else { // 针对顶层的广告
                    bid_layer_cpm += ad_cpm_add_constant;
                    (*it)->bid_layer_to_cpm = std::max((*it)->ad_cpm, bid_layer_cpm);
                }
                CDEBUG_LOG("ori_ad_cpm[%lu], bid_layer[%lu], new_ad_cpm[%lu]", (*it)->ad_cpm,
                    (*it)->ad_bid_layer, (*it)->bid_layer_to_cpm);
            } else {
                if ((*it)->ad_bid_layer > 0 &&  aspreq_data.divide_ratio > EPSILON) {
                    (*it)->bid_layer_to_cpm = static_cast<uint64_t>((*it)->ad_bid_layer *
                        (Q_FACTOR / 1000) / aspreq_data.divide_ratio);
                    (*it)->bid_layer_to_cpm += ad_cpm_buff;
                    CDEBUG_LOG("ad_cpm[%lu], bid_layer[%lu], new_ad_cpm[%lu]", (*it)->ad_cpm,
                        (*it)->ad_bid_layer, (*it)->bid_layer_to_cpm);
                }
            }
            ++it;
        }
    }
    return 0;
}

//小说按章节价格过滤
char Chapter_Price_Cpm_Ratio_Dict[] = "chapter_price_cpm_ratio_dict";
// 分媒体maxcpm新字典
char BES_MEDIA_MAX_CPM_NEW_DICT[] = "bes_media_max_cpm_new_dict";
int bes_protect_adcpm(im::remix::QueryContext *q_ctx) {
    CHECK_WARNING_RETURN(NULL != q_ctx);
 
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
 
    //广告队列
    src_res_t& src_res = td.src_adv_res;
 
    //mincpm过滤
    uint64_t ad_min_cpm = aspreq_data.min_cpm * 1000;
 
    //maxcpm调整
    const uint32_t cmatch = td.aspreq_data.cmatch[0];
    const char* app_sid = td.aspreq_data.chargelog[0].app_sid;
    const char* tu = td.aspreq_data.chargelog[0].tu;
    const feed::feedas::new_dict::z::BesMediaMaxCpmDict::V* max_cpm_dict_ptr = NULL;
    const feed::feedas::new_dict::z::BesMediaMaxCpmNewDict::V* max_cpm_new_dict_ptr = NULL;
 
    //遍历srcid
    for (int src_idx = 0; src_idx < src_res.src_res_num; ++src_idx) {
        src_adv_t& src_info = src_res.src_info[src_idx];
        adv_list_t& show_advlist = src_info.src_advlist;
        adv_list_t::iterator it = show_advlist.begin();
        //遍历广告队列
        for (; it != show_advlist.end();) {
            // maxcpm调整
            // 新的字典支持 cmatch + appsid/tu维度设置
            if (g_switches_on(protect_ad_cpm_by_maxcpm_new)) {
                // 针对BES再营销广告, 跳过maxcpm的限制
                if ((*it)->adcpm_type != BES_REMARKET_ADCPM) {
                    CDEBUG_LOG("before adjust ad_cpm[%u]", (*it)->ad_cpm);
                    if ((max_cpm_new_dict_ptr = BesMediaMaxCpmNewDict::seek(cmatch, tu)) != NULL) {
                       CDEBUG_LOG("cmatch[%lu] tu[%s] hit bes_media_max_cpm_new_dict", cmatch, tu);
                       if ((*it)->ad_cpm > max_cpm_new_dict_ptr->max_adcpm()) {
                           (*it)->ad_cpm = max_cpm_new_dict_ptr->max_adcpm();
                           (*it)->adcpm_type = MAX_ADCPM;
                           CDEBUG_LOG("set adcpm_type is [%u]", (*it)->adcpm_type);
                       } 
                    } else if ((max_cpm_new_dict_ptr = BesMediaMaxCpmNewDict::seek(cmatch, app_sid)) != NULL) {
                        CDEBUG_LOG("cmatch[%lu] appsid[%s] hit bes_media_max_cpm_new_dict", cmatch, app_sid);
                        if ((*it)->ad_cpm > max_cpm_new_dict_ptr->max_adcpm()) {
                            (*it)->ad_cpm = max_cpm_new_dict_ptr->max_adcpm();
                            (*it)->adcpm_type = MAX_ADCPM;
                            CDEBUG_LOG("set adcpm_type is [%u]", (*it)->adcpm_type);
                        }
                    } else if ((max_cpm_new_dict_ptr = BesMediaMaxCpmNewDict::seek(cmatch, "0")) != NULL) {
                        CDEBUG_LOG("cmatch[%lu] [0] hit bes_media_max_cpm_new_dict", cmatch);
                        if ((*it)->ad_cpm > max_cpm_new_dict_ptr->max_adcpm()) {
                            (*it)->ad_cpm = max_cpm_new_dict_ptr->max_adcpm();
                            (*it)->adcpm_type = MAX_ADCPM;
                            CDEBUG_LOG("set adcpm_type is [%u]", (*it)->adcpm_type);
                        }
                    }
                    CDEBUG_LOG("after adjust ad_cpm[%u]", (*it)->ad_cpm);
                }
            } else {
                // 针对BES再营销广告, 跳过maxcpm的限制
                if (g_switches_on(protect_ad_cpm_by_maxcpm) && ((*it)->adcpm_type != BES_REMARKET_ADCPM)) {
                    CDEBUG_LOG("protect_ad_cpm_by_maxcpm open");
                    if ((max_cpm_dict_ptr = BesMediaMaxCpmDict::seek(app_sid, tu)) != NULL) {
                        CDEBUG_LOG("app_sid[%s] tu[%s] hit bes_media_max_cpm_dict", app_sid, tu);
                        if ((*it)->ad_cpm > max_cpm_dict_ptr->max_adcpm()) {
                            CDEBUG_LOG("before adjust ad_cpm[%u]", (*it)->ad_cpm);
                            (*it)->ad_cpm = max_cpm_dict_ptr->max_adcpm();
                            CDEBUG_LOG("after adjust ad_cpm[%u]", (*it)->ad_cpm);
                            (*it)->adcpm_type = MAX_ADCPM;
                            CDEBUG_LOG("set adcpm_type is [%u]", (*it)->adcpm_type);
                        }
                    } else if ((max_cpm_dict_ptr = BesMediaMaxCpmDict::seek(app_sid, "0")) != NULL) {
                        CDEBUG_LOG("app_sid[%s] tu[%s] hit bes_media_max_cpm_dict", app_sid, "0");
                        if ((*it)->ad_cpm > max_cpm_dict_ptr->max_adcpm()) {
                            CDEBUG_LOG("before adjust ad_cpm[%u]", (*it)->ad_cpm);
                            (*it)->ad_cpm = max_cpm_dict_ptr->max_adcpm();
                            CDEBUG_LOG("after adjust ad_cpm[%u]", (*it)->ad_cpm);
                            (*it)->adcpm_type = MAX_ADCPM;
                            CDEBUG_LOG("set adcpm_type is [%u]", (*it)->adcpm_type);
                        }
                    }
                }
            }

            if (g_switches_on(bes_baidu_media_access) && TD(q_ctx).is_baidu_inter_media) {
                (*it)->ad_cpm = (uint64_t)(*it)->price;
                CDEBUG_LOG("besas: baidu_inter_media set userid[%u] adcpm=price[%u]",
                    (*it)->user_id, (*it)->ad_cpm);
            }

            //mincpm过滤
            CDEBUG_LOG("bes_proctect_ad_cpm: adv ad_cpm[%u]", (*it)->ad_cpm);
            if (g_switches_on(bes_bidding_ee_v3)) {
                if (((*it)->ee_fc_label > 0) && (ad_min_cpm > (uint64_t) ((float) (*it)->ad_cpm * (*it)->ee_ratio))) {
                    CDEBUG_LOG("bes_proctect_ad_cpm: filtered, ee_fc_ad_cpm is less than ad_min_cpm[%lu]", 
                                      ad_min_cpm);
                    RECORD_ADV_MONITOR(q_ctx, *it, AD_CPM_FLT_NUM, -1);
                    DEBUG_RECORD_DELETED_ADV(*it, "ad_cpm filter");
                    it = show_advlist.delete_adv(it, AD_CPM_FLT_NUM);
                } else if (ad_min_cpm > (*it)->ad_cpm) {
                    CDEBUG_LOG("bes_proctect_ad_cpm: filtered, ad_cpm[%u] is less than ad_min_cpm[%lu]",
                                      (*it)->ad_cpm, ad_min_cpm);
                    RECORD_ADV_MONITOR(q_ctx, *it, AD_CPM_FLT_NUM, -1);
                    DEBUG_RECORD_DELETED_ADV(*it, "ad_cpm filter");
                    it = show_advlist.delete_adv(it, AD_CPM_FLT_NUM);
                } else {
                    CDEBUG_LOG("bes_proctect_ad_cpm: not filtered, ad_cpm[%u] is greater than ad_min_cpm[%lu]",
                                      (*it)->ad_cpm, ad_min_cpm);
                    it++;
                }
            } else {
                if (ad_min_cpm > (*it)->ad_cpm) {
                    CDEBUG_LOG("bes_proctect_ad_cpm: filtered, ad_cpm[%u] is less than ad_min_cpm[%lu]",
                                      (*it)->ad_cpm, ad_min_cpm);
                    RECORD_ADV_MONITOR(q_ctx, *it, AD_CPM_FLT_NUM, -1);
                    DEBUG_RECORD_DELETED_ADV(*it, "ad_cpm filter");
                    EXPAND_ASN_DELETE(it, (&show_advlist), AD_CPM_FLT_NUM);
                } else {
                    CDEBUG_LOG("bes_proctect_ad_cpm: not filtered, ad_cpm[%u] is greater than ad_min_cpm[%lu]",
                                      (*it)->ad_cpm, ad_min_cpm);
                    it++;
                }
            }
        }
    }
 
    return 0;
}

// bes adcpm by rl
char BES_ADCPM_FEA_DICT_POST[] = "bes_adcpm_fea_dict_post";

int ProtectAdcpm(im::remix::QueryContext *q_ctx, adv_list_t& show_list) {
    CHECK_WARNING_RETURN(NULL != q_ctx);
    adv_list_t::iterator it = show_list.begin();
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    uint64_t adcpm_sum = 0;
    uint64_t ad_min_cpm = aspreq_data.min_cpm * 1000;
    for (; it != show_list.end(); ++it) {
        adcpm_sum += (*it)->ad_cpm;
    }

    if (adcpm_sum >= ad_min_cpm) {
        CDEBUG_LOG("ad_cpm_sum[%lu] is greater than min_cpm[%lu]", adcpm_sum, ad_min_cpm);
    } else {
        CDEBUG_LOG("ad_cpm_sum[%lu] is less than min_cpm[%lu]", adcpm_sum, ad_min_cpm);
        for (it = show_list.begin(); it != show_list.end();) {
            RECORD_ADV_MONITOR(q_ctx, *it, AD_CPM_FLT_NUM, -1);
            DEBUG_RECORD_DELETED_ADV(*it, "ad_cpm filter");
            it = show_list.delete_adv(it, AD_CPM_FLT_NUM);
        }
    }
    return 0;
}

im::remix::remix_ret_t PostProcessModule::pack_newstyle(
        im::remix::Environment *env, im::remix::QueryContext *q_ctx) {
    CHECK_WARNING_RETURN_REMIX(NULL != env && NULL != q_ctx);
    //各种样式物料查找、优选、json打包逻辑均在此完成

    MriLatencyTracer mri_tracer(&MRI_PACK_NEWSTYLE);

    CDEBUG_LOG("success enter pack_newstyle");
    // 1. 先准备样式物料，也可能在Plugin阶段已经完成
    CHECK_FUNC(prepare_material_new(env, q_ctx), im::remix::REMIX_ERROR,
            "failed to prepare_material_new");
    
    // 此处涉及 敏感、低俗、低质等高风险广告的 rank&position 控制兜底调整和广告降级策略后移，风险极高！！
    // 注意：
    // （1）漏斗所有过滤广告逻辑均需在如下逻辑之前进行（保证此处是最后的过滤逻辑）
    // （2）任何变更广告位置（rank&position）及 改变广告物料内容（标题、图片、视频、落地页以及对应的title_sign|csid|video_sign等）的操作均需在此处之前进行
    // （3）任何对此处逻辑的跳过、变更及修改操作均需联系混排owner确定风险
    if (g_switches_on(final_control_filter)) {
        final_control_degrade(env, q_ctx);
        CDEBUG_LOG("success finish final rank_position control and degrade");
    }

    return im::remix::REMIX_GO_ON;
}

im::remix::remix_ret_t PostProcessModule::final_control_degrade(im::remix::Environment *env,
        im::remix::QueryContext *q_ctx) {

    CHECK_WARNING_RETURN_REMIX(NULL != env && NULL != q_ctx);

    src_res_t& src_res = TD(q_ctx).src_adv_res;
    std::string rank_position_control_srcid_list = PD()->global_params_conf->final_rank_position_control_srcid_list();    
    std::string newstyle_degrade_srcid_list = PD()->global_params_conf->newstyle_mt_adv_degrade_by_position_srcid_list();

    for (size_t src_idx = 0; src_idx < src_res.src_res_num; ++src_idx) {
        src_adv_t& src_info = src_res.src_info[src_idx];
        adv_list_t& show_advlist = src_info.src_advlist;
        uint32_t src_id = src_info.src_id;
        CDEBUG_LOG("src_id[%d] advlist length[%d]",src_id, show_advlist.size());

        // rank_position 控制和过滤
        if (g_switches_on(enable_final_rank_position_control) 
                && is_src_in_config(rank_position_control_srcid_list, src_id)) {
            final_rank_position_control(q_ctx, &show_advlist, src_id);
            CDEBUG_LOG("after rank_position_filter src_id[%d] advlist length[%d]",src_id, show_advlist.size());
            ubmonitor::monitor_record_general_value(q_ctx, TD(q_ctx).final_position_reset_count, "final_pos_reset_num", "process_7to5");
        }

        // 根据配置进行样式降级，支持的维度有：刷新状态、楼层、mtid、newstyle_id
        if (g_switches_on(enable_newstyle_mt_adv_degrade_by_position)  
                && is_src_in_config(newstyle_degrade_srcid_list, src_id)) {
            newstyle_mt_adv_degrade_by_position_new(q_ctx, &show_advlist, src_id);
        }
    }
    return im::remix::REMIX_GO_ON;
}


int PostProcessModule::final_rank_position_control(
        im::remix::QueryContext *q_ctx,
        adv_list_t* advlist,
        uint32_t src_id) {
    CHECK_STAT((q_ctx != NULL && advlist != NULL), -1, "advlist is null");
    
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    uint32_t rank = 1;
    const PluginParams* params = NULL;

    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        advt_data_t* adv = *iter;
        if (adv == NULL) {
            CFATAL_LOG("adv is NULL in final rank position control");
            return im::remix::REMIX_ERROR;
        }
        
        // rank 控制，即过滤不符合rank条件的广告
        if (g_switches_on(use_rank_control_in_final_rank_position_control) 
                && rank_control(q_ctx, params, adv, src_id, aspreq_data, rank)) {
            CDEBUG_LOG("final adv[%lu] hit rank_control list in badcase filter strategy for src_id[%u], "
                    "refresh_state[%s], session_refresh_num[%s], trade2[%u], entity_id[%u], user_id[%u], rank[%u]", 
                    adv->idea_id, src_id, aspreq_data.refresh_state, aspreq_data.session_refresh_num, adv->trade2, 
                    adv->entity_id, adv->user_id, rank);
            DEBUG_RECORD_DELETED_ADV(adv, "final rank_control blacklist");
            RECORD_ADV_MONITOR(q_ctx, adv, FINAL_REFRESH_STATE_COUNT_BLK_FLT_NUM, -1);
            iter = advlist->delete_adv(iter, FINAL_REFRESH_STATE_COUNT_BLK_FLT_NUM);
            continue;
        }
        
        if (g_switches_on(final_pos_control_fix)) {
            // 更新广告position & 位置兜底控制新逻辑
            final_change_adv_position_new(q_ctx, adv, rank, src_id);
            if (!g_switches_on(enable_not_change_rank)) {
                adv->rank = rank;
                CDEBUG_LOG("adv[%lu] rank[%u]", adv->idea_id, adv->rank);
            }
        } else if (rank != adv->rank || (adv->boost_info.is_boost_adv && adv->replace_old_adv)) {
            // 针对改变位置或物料的广告（冷启老带新广告）进行position控制，即更新position
            //  冷启老带新逻辑为：冷启广告直接替换同维度的老广告。
            final_change_adv_position(q_ctx, adv, rank, src_id);
            if (!g_switches_on(enable_not_change_rank)) {
                adv->rank = rank;
            }
        }
        ++iter;
        ++rank;
    }
    return 0;
}

int PostProcessModule::final_change_adv_position(
        im::remix::QueryContext *q_ctx,
        advt_data_t* adv, 
        int rank,
        uint32_t src_id) {
    CHECK_STAT((q_ctx != NULL && adv != NULL), -1, "adv is null");
    std::string src_rank_key = "";
    try {
        src_rank_key = boost::lexical_cast<std::string>(src_id) + "-" + boost::lexical_cast<std::string>(rank);
    } catch (...) {
        CFATAL_LOG("src_id or rank error!");
        return -1;
    }
    if (TD(q_ctx).rank_pos_params_map.find(src_rank_key) == TD(q_ctx).rank_pos_params_map.end()) {
        CDEBUG_LOG("cannot find rank[%s] in params map size[%d]", 
                src_rank_key.c_str(), TD(q_ctx).rank_pos_params_map.size());
        return 0;  
    } 
    std::vector<const PositionParams*> pos_params_vec = TD(q_ctx).rank_pos_params_map[src_rank_key];
    CDEBUG_LOG("adv[%lu] rank[%d] position[%u] pos_params_size[%d]", 
            adv->idea_id, rank, adv->position, pos_params_vec.size());

    for (int i = 0; i < pos_params_vec.size(); i++) {
        int position_step = pos_params_vec[i]->orig_position() - pos_params_vec[i]->position();
        if (position_step > adv->position_step) {
            CDEBUG_LOG("position_step[%d] greater than adv_pos_step[%u]", position_step, adv->position_step);
            continue;
        }

        // 性能限制，开关控制是否使用position control
        if (g_switches_on(use_pos_control_in_final_rank_position_control) 
                && hit_position_control_blk(q_ctx, adv, pos_params_vec[i], rank)) {
            CDEBUG_LOG("hit position black adv[%lu] rank[%d] position[%u]", 
                    adv->idea_id, rank, adv->position);
            continue;
        }

        TD(q_ctx).final_position_reset_count += 1;
        adv->position_step = position_step;
        adv->position = pos_params_vec[i]->position();
        adv->position_change_reason = POSITION_CHANGE_BY_FINAL_RANK_POS_CONTROL;
        adv->positionq = 9; // 位置改变的广告，统一设置特殊默认值9
        CDEBUG_LOG("adv[%lu] rank[%d] position[%u] position_change_condition[%u]", 
                adv->idea_id, rank, adv->position, adv->position_change_reason);
        break;
    }
    return 0;
}

// 更新广告position & 位置兜底控制新逻辑
int PostProcessModule::final_change_adv_position_new(
        im::remix::QueryContext *q_ctx,
        advt_data_t* adv, 
        int rank,
        uint32_t src_id) {
    CHECK_STAT((q_ctx != NULL && adv != NULL), -1, "adv is null");
    std::string src_rank_key = std::to_string(src_id) + "-" + std::to_string(rank);
    if (TD(q_ctx).rank_pos_params_map.find(src_rank_key) == TD(q_ctx).rank_pos_params_map.end()) {
        CDEBUG_LOG("cannot find rank[%s] in params map size[%d]", 
                src_rank_key.c_str(), TD(q_ctx).rank_pos_params_map.size());
        return 0;  
    } 
    std::vector<const PositionParams*> &pos_params_vec = TD(q_ctx).rank_pos_params_map[src_rank_key];
    CDEBUG_LOG("adv[%lu] rank[%d] position[%u] pos_params_size[%d]", 
            adv->idea_id, rank, adv->position, pos_params_vec.size());

    for (int idx = 0; idx < pos_params_vec.size(); ++idx) {
        int position_step = pos_params_vec[idx]->orig_position() - pos_params_vec[idx]->position();
        if (position_step > adv->position_step) {
            // 节省性能&降低不合规进楼风险，仅遍历adv->position_step ~ 0之间的楼层
            CDEBUG_LOG("position_step[%d] greater than adv_pos_step[%u]", position_step, adv->position_step);
            continue;
        }

        bool excute_position_control = false;
        if (g_switches_on(final_pos_control_use_extra_condition)) {
            // 性能优化，触发如下某一个条件时，才执行 位置兜底控制
            if (rank != adv->rank) {
                // 广告rank发生变化
                excute_position_control = true;
            } else if (adv->boost_info.is_boost_adv && adv->replace_old_adv) {
                // 冷启老带新广告（物料在后处理阶段发生变化，需要重新判断广告-位置是否合法）
                excute_position_control = true;
            }
        } else {
            excute_position_control = true;
        }

        // 性能优化，开关控制是否使用position control
        if (g_switches_on(use_pos_control_in_final_rank_position_control)
                && excute_position_control
                && hit_position_control_blk(q_ctx, adv, pos_params_vec[idx], rank)) {
            CDEBUG_LOG("new hit position black adv[%u] rank[%u] position[%u]", 
                    adv->idea_id, rank, adv->position);
            continue;
        }
        
        CDEBUG_LOG("final_pos_change cur_rank[%d] adv[%lu] rank[%u] pos[%u] pos_step[%u]", 
                rank, adv->idea_id, adv->rank, adv->position, adv->position_step);
        if (adv->position_step != position_step
                || adv->position != pos_params_vec[idx]->position()) {
            // 在位置发生不符合预期偏移时（例如rank=2的广告pos是rank=3的位置空间的值），再进行位置重置
            TD(q_ctx).final_position_reset_count += 1;
            adv->position_step = position_step;
            adv->position = pos_params_vec[idx]->position();
            adv->position_change_reason = POSITION_CHANGE_BY_FINAL_RANK_POS_CONTROL;
            adv->positionq = 9; // 位置改变的广告，统一设置特殊默认值9
            CDEBUG_LOG("new adv[%lu] pos[%u] pos_step[%u] position_change_condition[%u]", 
                    adv->idea_id, adv->position, adv->position_step, adv->position_change_reason);
        }
        break;
    }
    return 0;
}

int PostProcessModule::newstyle_mt_adv_degrade_by_position_new(
        im::remix::QueryContext* q_ctx,
        adv_list_t* advlist,
        uint32_t src_id) {
    CHECK_STAT((q_ctx != NULL && advlist != NULL), -1, "advlist is null");

    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;

    std::string degrade_refresh_state_list_str = PD()->global_params_conf->newstyle_mt_adv_degrade_refresh_state_list();
    std::string degrade_position_list_str = PD()->global_params_conf->newstyle_mt_adv_degrade_position_list();
    std::string degrade_mt_list_str = PD()->global_params_conf->newstyle_mt_adv_degrade_mt_list();
    std::string degrade_newstyle_mt_list_str = PD()->global_params_conf->newstyle_mt_adv_degrade_newstyle_mt_list();
    CDEBUG_LOG("src_id[%u] refresh_state_list[%s] position_list[%s] mt_list[%s] newstyle_mt_list[%s]",
            src_id, degrade_refresh_state_list_str.c_str(), degrade_position_list_str.c_str(), 
            degrade_mt_list_str.c_str(), degrade_newstyle_mt_list_str.c_str());
    
    std::set<uint32_t> degrade_pos_set;
    std::set<uint32_t> degrade_mt_set;
    std::set<uint32_t> degrade_newstyle_mt_set;
    parse_string_into_uint_set(degrade_position_list_str, degrade_pos_set);
    parse_string_into_uint_set(degrade_mt_list_str, degrade_mt_set);
    parse_string_into_uint_set(degrade_newstyle_mt_list_str, degrade_newstyle_mt_set);

    // 命中降级的刷新状态，才走之后的降级逻辑
    if (!is_string_in_config(degrade_refresh_state_list_str, aspreq_data.refresh_state)) {
        CDEBUG_LOG("refresh_state[%s] not in degrade_refresh_state_list[%s]", 
                aspreq_data.refresh_state, degrade_refresh_state_list_str.c_str());
        return 0;
    }

    int final_degrade_adv_num = 0;
    for (iterator adv_iter = advlist->begin(); adv_iter != advlist->end(); ++adv_iter) {
        advt_data_t* adv = *adv_iter;
        
        // 命中降级的位置，才走之后的降级逻辑
        if (degrade_pos_set.find(adv->position) == degrade_pos_set.end()) {
            CDEBUG_LOG("final adv[%lu] position[%u] not in degrade_position_list[%s]", 
                    adv->idea_id, adv->position, degrade_position_list_str.c_str());
            continue;
        }

        // 命中降级的mtid，才走之后的降级逻辑
        if (degrade_mt_set.find(adv->mt_id) == degrade_mt_set.end()) {
            CDEBUG_LOG("final adv[%lu] mt_id[%u] not in degrade_mt_list[%s]",
                    adv->idea_id, adv->mt_id, degrade_mt_list_str.c_str());
            continue;
        }

        std::vector<adrest_newstyle_info_t>::iterator mt_iter = adv->adrest_newstyle_list.begin();
        for (; mt_iter != adv->adrest_newstyle_list.end(); ++mt_iter) {
            CDEBUG_LOG("final adv[%lu] pos[%u] mt[%u] newstyle_id[%u]", 
                    adv->idea_id, adv->position, adv->mt_id, mt_iter->newstyle_id);
            
            // 命中降级newstyle_id，才走之后的降级逻辑
            if (degrade_newstyle_mt_set.find(mt_iter->newstyle_id) != degrade_newstyle_mt_set.end()) {
                mt_iter->is_filtered = true;
                final_degrade_adv_num += 1;
                CDEBUG_LOG("final adv[%lu] newstyle_id[%u] in degrade_newstyle_mt_list[%s]",
                        adv->idea_id, mt_iter->newstyle_id, degrade_newstyle_mt_list_str.c_str());
            }
        }
    }
    td.newstyle_mt_adv_degrade_by_position_new_length_notice = final_degrade_adv_num;
    ubmonitor::monitor_record_general_value(q_ctx, final_degrade_adv_num, "degrade_adv_num", "final_control");
    CDEBUG_LOG("advlist size[%d] newstyle filter length[%u]", advlist->size(), final_degrade_adv_num);
    return 0;
}
   

char CIBAO_BASE_INFO_DICT[] = "cibao_base_info_dict";
char COLLEGE_ABBR_WILDCARD_LIST[] = "college_abbr_wildcard_list";
char CIBAO_GENERAL_DICT[] = "cibao_general_dict";

int PcWindowTransParallelRequest::set_data(im::remix::QueryContext* ctx) {
    if (ctx == NULL) {
        CWARNING_LOG("ctx is null");
        return -1;
    }
    _q_ctx = ctx;
    return 0;
}

int PcWindowTransParallelRequest::fill_request(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("key_list handler is null");
        return -1;
    }
    CHECK_FATAL_RETURN(_q_ctx != NULL);
    ThreadData& td = TD(_q_ctx);
    src_res_t& src_res = td.src_adv_res;
    for (size_t src_idx = 0; src_idx < src_res.src_res_num; ++src_idx) {
        src_adv_t& src_info = src_res.src_info[src_idx];
        adv_list_t& show_advlist = src_info.src_advlist;
        adv_list_t::iterator it = show_advlist.begin();
        for (; it != show_advlist.end(); ++it) {
            if (g_switches_on(fix_pointer_problem)) {
                if ((*it) == NULL) {
                    CFATAL_LOG("PcWindowTransParallelRequest adv is null");
                    return -1;
                }
            }
            if (handler->add_key("%lu_%d_%d", (*it)->idea_id, td.window_max_cpm_width[src_idx], td.window_max_cpm_height[src_idx]) >= 0) {
                CDEBUG_LOG("pc window key is : %lu_%d_%d", (*it)->idea_id, td.window_max_cpm_width[src_idx], td.window_max_cpm_height[src_idx]);
                _key_size++;
                (*it)->pc_window_xbox_trans_success = 1;
            } else {
                CWARNING_LOG("add key error");
                if (_key_size < 1) {
                    return -1;
                } else {
                    return handler->key_count();
                }
            }
        }
    }
    return handler->key_count();
}

int PcWindowTransParallelRequest::parse_response(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("pc_window_trans_parallel_request parse_response handler is null");
        return -1;
    }
    xbox::RawResultSet result;
    CHECK_STAT((handler->get_result(&result) >= 0), -1, "xbox seek failed");
    uint32_t result_num = 0;
    ThreadData& td = TD(_q_ctx);
    src_res_t& src_res = td.src_adv_res;
    for (size_t src_idx = 0;
         src_idx < src_res.src_res_num && result_num < _key_size; ++src_idx) {
        src_adv_t& src_info = src_res.src_info[src_idx];
        adv_list_t& show_advlist = src_info.src_advlist;
        adv_list_t::iterator it = show_advlist.begin();
        for (; it != show_advlist.end(); ++it) {
            if (g_switches_on(fix_pointer_problem)) {
                if ((*it) == NULL) {
                    CFATAL_LOG("PcWindowTransParallelRequest adv is null");
                    return -1;
                }
            }
            if ((*it)->pc_window_xbox_trans_success != 1) {
                CDEBUG_LOG("adv[%lu] pc window xbox failed!", (*it)->idea_id);
                continue;
            }
            pc_window_trans::PcWindowTrans ideaid_image;
            xbox::xbox_result_status_t status = pc_window_trans::PcWindowTrans::extract(result, result_num, &ideaid_image);
            ++result_num;
            if (status != xbox::XBOX_RESULT_OK) {
                CDEBUG_LOG("ideaid[%lu] num[%u] pc window trans extract xbox result failed!", (*it)->idea_id, result_num);
                continue;
            }
            //橱窗流量专用，实际不考虑多src的情况
            td.ideaid_image_url.set((*it)->idea_id, ideaid_image.url());
            td.ideaid_image_mt.set((*it)->idea_id, ideaid_image.mtid());
            CDEBUG_LOG("adv[%lu] url is [%s]; mtid is [%d]", (*it)->idea_id, ideaid_image.url().c_str(), ideaid_image.mtid());
        }
    }
    return 0;
}

int MaterialParllelRequest::set_data(im::remix::QueryContext *q_ctx) {
    if (q_ctx == NULL) {
        CWARNING_LOG("q_ctx is null");
        return -1;
    }
    _q_ctx = q_ctx;
    return 0;
}

int MaterialParllelRequest::fill_request(xbox::XboxHandle* handler) {
    if (!handler) {
        CFATAL_LOG("handler is null");
        return -1;
    }

    ThreadData& td = TD(_q_ctx);
    src_res_t& src_res = td.src_adv_res;
    for (size_t src_idx = 0; src_idx < src_res.src_res_num; ++src_idx) {
        src_adv_t& src_info = src_res.src_info[src_idx];
        adv_list_t& show_advlist = src_info.src_advlist;
        adv_list_t::iterator it = show_advlist.begin();
        for (; it != show_advlist.end(); ++it) {
            if (g_switches_on(fix_pointer_problem)) {
                if ((*it) == NULL) {
                    CFATAL_LOG("MaterialParllelRequest adv is null");
                    return -1;
                }
            }
            
            // no need req xbox
            if ((*it)->need_req_mt_xbox == false) {
                CDEBUG_LOG("adv[%lu] no need request material_xbox", (*it)->idea_id);
                
                // if the meterial is the real meterial, save material
                if ((*it)->material_status == 1) {
                    if (!(*it)->material_vec.empty() &&
                            !(*it)->material_vec[0].empty()) {
                        (*it)->material = (*it)->material_vec[0];
                        CDEBUG_LOG("adv[%lu] material is [%s]", 
                                   (*it)->idea_id, (*it)->material.c_str());
                    }  
                }
                continue;
            }                     
            
            if ((*it)->material_key.c_str() == "") {
                CDEBUG_LOG("the ideaid[%lu] has no material key", (*it)->idea_id);
                continue;
            }
            // if the material is the sign, requset to xbox
            if (handler->add_key("%s", (*it)->material_key.c_str()) >= 0) {
                _key_size++;
                (*it)->material_xbox2_req_success = 1;
            } else {
                CWARNING_LOG("add key error");
                if (_key_size < 1) {
                    return -1;
                } else {
                    return handler->key_count();
                }
            }
            CDEBUG_LOG("xbox add_key[%s]", (*it)->material_key.c_str());
        }
    }
    return handler->key_count();
}

int MaterialParllelRequest::parse_response(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("material_parallel_request handler is null");
        return -1;
    }
    xbox::RawResultSet result;
    CHECK_STAT((handler->get_result(&result) >= 0), -1, "xbox seek failed");
    uint32_t result_num = 0;
    ThreadData& td = TD(_q_ctx);
    src_res_t& src_res = td.src_adv_res;
    for (size_t src_idx = 0;
         src_idx < src_res.src_res_num && result_num < _key_size; ++src_idx) {

        src_adv_t& src_info = src_res.src_info[src_idx];
        adv_list_t& show_advlist = src_info.src_advlist;
        adv_list_t::iterator it = show_advlist.begin();

        for (; it != show_advlist.end(); ++it) {
            if (g_switches_on(fix_pointer_problem)) {
                if ((*it) == NULL) {
                    CFATAL_LOG("MaterialParllelRequest adv is null");
                    return -1;
                }
            }
            // if the adv not request, no need parse result
            if ((*it)->material_xbox2_req_success != 1) {
                CDEBUG_LOG("adv[%lu] request xbox2 failed!", (*it)->idea_id);
                continue;
            }
            xbox_material_content::MaterialContent ideaid_material;
            xbox::xbox_result_status_t status =
                    xbox_material_content::MaterialContent::extract(result,
                                                                    result_num, &ideaid_material);
            ++result_num;
            if (status != xbox::XBOX_RESULT_OK) {
                CDEBUG_LOG("ideaid[%lu] num[%u] ads_material extract xbox result failed!",
                           (*it)->idea_id, result_num);
                continue;
            }
            (*it)->material = ideaid_material.material();
            CDEBUG_LOG("adv[%lu] material is [%s]", (*it)->idea_id, (*it)->material.c_str());
        }
    }
    return 0;
}

int StyleOptimizationCtrqParllelRequest::set_data(im::remix::QueryContext *q_ctx) {
    if (q_ctx == NULL) {
        CWARNING_LOG("q_ctx is null");
        return -1;
    }
    _q_ctx = q_ctx;
    return 0;
}

int StyleOptimizationCtrqParllelRequest::fill_request(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("handler is null");
        return -1;
    }

    ThreadData& td = TD(_q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    std::string tu = aspreq_data.chargelog[0].tu;
    CDEBUG_LOG("tu_id is [%s]", tu.c_str());
    src_res_t& src_res = td.src_adv_res;
    for (size_t src_idx = 0; src_idx < src_res.src_res_num; ++src_idx) {
        src_adv_t& src_info = src_res.src_info[src_idx];
        adv_list_t& show_advlist = src_info.src_advlist;
        adv_list_t::iterator it = show_advlist.begin();
        for (; it != show_advlist.end(); ++it) {
            if ((*it) == NULL) {
                CFATAL_LOG("StyleOptimizationCtrqParllelRequest adv is null");
                return -1;
            }
            std::vector<std::string> * template_vec = &aspreq_data.style_optimizaiton_template_pic_vec;
            if(is_video_mtid((*it)->mt_id)){
                template_vec = &aspreq_data.style_optimizaiton_template_video_vec;
            }
            for (auto iter = (*template_vec).begin(); iter != (*template_vec).end(); ++iter) {
                std::string xbox_key = tu + "-" + std::to_string((*it)->idea_id) + "-" + *iter;
                if (handler->add_key("%s", xbox_key.c_str()) >= 0) {
                    _key_size++;
                    (*it)->add_style_opti_ctrq_xbox_key_success = true;
                } else{
                    CWARNING_LOG("add style_opti_ctrq_xbox_key error");
                    if (_key_size < 1) {
                        return -1;
                    } else {
                        return handler->key_count();
                    }          
                }
                CDEBUG_LOG("ad[%lu] add style_opti_ctrq_xbox_key success[%s]", (*it)->idea_id, xbox_key.c_str());
            }
        }
    }
    return handler->key_count();
}

int StyleOptimizationCtrqParllelRequest::parse_response(xbox::XboxHandle* handler) {
    if (handler == NULL) { 
        CFATAL_LOG("style_optimization_ctrq_parallel_request handler is null");
        return -1;
    }
    xbox::RawResultSet result;
    CHECK_STAT((handler->get_result(&result) >= 0), -1, "style_optimization_ctrq_xbox seek failed");
    uint32_t result_num = 0;
    ThreadData& td = TD(_q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    src_res_t& src_res = td.src_adv_res;
    for (size_t src_idx = 0;
            src_idx < src_res.src_res_num && result_num < _key_size; ++src_idx){
        src_adv_t& src_info = src_res.src_info[src_idx];
        adv_list_t& show_advlist = src_info.src_advlist;
        adv_list_t::iterator it = show_advlist.begin();
        for (; it != show_advlist.end(); ++it) {
            if ((*it) == NULL) {
                CFATAL_LOG("StyleOptimizationCtrqParllelRequest adv is null");
                return -1;
            }
            if ((*it)->add_style_opti_ctrq_xbox_key_success == false) {
                CDEBUG_LOG("adv[%lu] style optimization ctrq xbox failed", (*it)->idea_id);
                continue;
            }
            std::vector<std::string> * template_vec = &aspreq_data.style_optimizaiton_template_pic_vec;
            if(is_video_mtid((*it)->mt_id)){
                template_vec = &aspreq_data.style_optimizaiton_template_video_vec;
            }
            style_optimization_ctrq::StyleOptimizationCtrq style_opti_ctrq;
            float cur_ctrq = 0.0;
            for (auto iter = (*template_vec).begin(); iter != (*template_vec).end(); ++iter) {
                xbox::xbox_result_status_t status =
                    style_optimization_ctrq::StyleOptimizationCtrq::extract(result, result_num, &style_opti_ctrq);
                ++result_num;
                if (status != xbox::XBOX_RESULT_OK) {
                    CDEBUG_LOG("ideaid[%lu] result_num[%u] style_opti_ctrq extract xbox result failed!", (*it)->idea_id, result_num);
                    continue;
                }
                if(style_opti_ctrq.ctrq() > cur_ctrq){
                    (*it)->style_optimization_template_res = *iter;
                    (*it)->style_optizization_from_xbox = true;
                    cur_ctrq = style_opti_ctrq.ctrq();
                }
            }
            if((*it)->style_optizization_from_xbox){
                CDEBUG_LOG("ideaid[%lu] xbox get style_optimization_template_res is [%s]", (*it)->idea_id, (*it)->style_optimization_template_res.c_str());
            }
        }            
    }
    return 0;
}

int NovelWebpMaterialParllelRequest::set_data(im::remix::QueryContext *q_ctx) {
    if (q_ctx == NULL) {
        CWARNING_LOG("q_ctx is null");
        return -1;
    }
    _q_ctx = q_ctx;
    return 0;
}

int NovelWebpMaterialParllelRequest::fill_request(xbox::XboxHandle* handler) {
    if (!handler) {
        CFATAL_LOG("handler is null");
        return -1;
    }

    ThreadData& td = TD(_q_ctx);
    src_res_t& src_res = td.src_adv_res;
    for (size_t src_idx = 0; src_idx < src_res.src_res_num; ++src_idx) {
        src_adv_t& src_info = src_res.src_info[src_idx];
        adv_list_t& show_advlist = src_info.src_advlist;
        adv_list_t::iterator it = show_advlist.begin();
        for (; it != show_advlist.end(); ++it) {
            if (g_switches_on(fix_pointer_problem)) {
                if ((*it) == NULL) {
                    CFATAL_LOG("NovelWebpMaterialParllelRequest adv is null");
                    return -1;
                }
            }
            if ((*it)->req_webp_xbox_key == ""){
                CDEBUG_LOG("ad[%lu] has no req_webp_xbox_key", (*it)->idea_id);
                continue;
            }

            if (handler->add_key("%s", (*it)->req_webp_xbox_key.c_str()) >= 0) {
                _key_size++;
                (*it)->add_webp_xbox_key_success = true;
            } else {
                CWARNING_LOG("add webp_xbox_key error");
                if (_key_size < 1) {
                    return -1;
                } else {
                    return handler->key_count();
                }
            }
            CDEBUG_LOG("ad[%lu] add webp_xbox_key success[%s]", (*it)->idea_id, (*it)->req_webp_xbox_key.c_str());
        }
    }
    return handler->key_count();
}

int NovelWebpMaterialParllelRequest::parse_response(xbox::XboxHandle* handler) {
    if (handler == NULL) { 
        CFATAL_LOG("novel_webp_material_parallel_request handler is null");
        return -1;
    }
    xbox::RawResultSet result;
    CHECK_STAT((handler->get_result(&result) >= 0), -1, "novel_webp_xbox seek failed");
    uint32_t result_num = 0;
    ThreadData& td = TD(_q_ctx);
    src_res_t& src_res = td.src_adv_res;
    for (size_t src_idx = 0;
            src_idx < src_res.src_res_num && result_num < _key_size; ++src_idx){
        src_adv_t& src_info = src_res.src_info[src_idx];
        adv_list_t& show_advlist = src_info.src_advlist;
        adv_list_t::iterator it = show_advlist.begin();
        for (; it != show_advlist.end(); ++it) {
            if (g_switches_on(fix_pointer_problem)) {
                if ((*it) == NULL) {
                    CFATAL_LOG("NovelWebpMaterialParllelRequest adv is null");
                    return -1;
                }
            }

            if ((*it)->add_webp_xbox_key_success == false) {
                CDEBUG_LOG("adv[%lu] no need parse novel_webp_video", (*it)->idea_id);
                continue;
            }
            novel_webp_video::NovelWebpVideo webp_material;
            xbox::xbox_result_status_t status =
                    novel_webp_video::NovelWebpVideo::extract(result, result_num, &webp_material);
            ++result_num;
            if (status != xbox::XBOX_RESULT_OK) {
                CDEBUG_LOG("ideaid[%lu] result_num[%u] webp_material extract xbox result failed!", (*it)->idea_id, result_num);
                continue;
            }
            (*it)->player_webp_url = webp_material.high_light_4s_webp();
            (*it)->poster_webp_url = webp_material.key_frames();
            (*it)->is_novel_webp_ad = true;
            CDEBUG_LOG("ad[%lu] player_webp_url is [%s], poster_webp_url is [%s].", (*it)->idea_id, (*it)->player_webp_url.c_str(), (*it)->poster_webp_url.c_str());
        }
    }
    return 0;
}

int PostProcessModule::final_mt_filter(
        im::remix::QueryContext* q_ctx,
        adv_list_t* advlist) {
    CHECK_STAT((q_ctx != NULL && advlist != NULL), -1, "advlist is null");
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    
    std::string final_filter_fatal_cmatch = "";
    final_filter_fatal_cmatch = PD()->global_params_conf->final_filter_fatal_cmatch();
        
    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        advt_data_t* adv = *iter;
        if (g_switches_on(fix_pointer_problem)) {
            if ((*iter) == NULL) {
                CFATAL_LOG("adv is null");
                return -1;
            }
        }
        const ShowSrcExpDesc* show_src_exp_conf = PD()->get_show_control_src_exp_desc(adv->src_id);
        if (!show_src_exp_conf) {
            return 0;
        }

        bool has_filter = false;
        if (g_switches_on(final_filter_fatal_cmatch)) {
            if (is_src_in_config(final_filter_fatal_cmatch, adv->cmatch)){
                has_filter = true;
                CDEBUG_LOG("cmatch[%u] has final_filter", adv->cmatch);
            }
        }
        
        if (is_filter_id_in_config(show_src_exp_conf->pic_transfer_unsupport_mt(), adv->mt_id)) {
                CDEBUG_LOG("src_id[%u] filter adv[%lu] for mt[%d]",
                        adv->src_id, adv->idea_id, adv->mt_id);
            if (g_switches_on(final_filter_fatal_cmatch)) {
                if (has_filter) {
                    CWARNING_LOG("cmatch[%d] filter adv[%lu], mts[%u] ad_type[%d]",
                        adv->cmatch, adv->idea_id, adv->mt_id, adv->ad_type);
                } else {
                    CWARNING_LOG("cmatch[%d] filter adv[%lu], mts[%u] ad_type[%d]",
                        adv->cmatch, adv->idea_id, adv->mt_id, adv->ad_type);
                }
            }

            RECORD_ADV_MONITOR(q_ctx, adv, FINAL_MT_FIL_NUM, -1);
            DEBUG_RECORD_DELETED_ADV(adv, "mt filter");
            iter = advlist->delete_adv(iter, FINAL_MT_FIL_NUM);
            continue;
        }

        //拼接样式过滤项，基础样式,组件样式从小到大排序，逗号分隔
        bsl::string adv_mts = "";
        adv_mts.appendf("%u", adv->mt_id);

        std::vector<uint32_t> newstyle_id_vec;
        std::vector<adrest_newstyle_info_t>::iterator newstyle_item =
            adv->adrest_newstyle_list.begin();
        for (; newstyle_item != adv->adrest_newstyle_list.end(); newstyle_item++) {
            if (newstyle_item->is_filtered) {
                continue;
            }
            newstyle_id_vec.push_back(newstyle_item->newstyle_id);
        }
        if (!newstyle_id_vec.empty()) {
            std::sort(newstyle_id_vec.begin(), newstyle_id_vec.end());
            for (size_t idx = 0; idx < newstyle_id_vec.size(); ++idx) {
                adv_mts.appendf(",%u", newstyle_id_vec[idx]);
            }
        }

        //bes流量用白名单过滤进行兜底,非bes流量用黑名单过滤进行兜底
        bool is_filtered = false;
        {
            // 开关打开后只对基础样式做白名单过滤
            if (g_switches_on(enable_bes_base_mt_whitelist)) {
                bsl::string adv_base_mt = "";
                adv_base_mt.appendf("%u", adv->mt_id);
                if (!hit_whitelist_mt(q_ctx, adv_base_mt)) {
                    is_filtered = true;
                    CWARNING_LOG("adv[%lu] is filtered, not hit bes white list", adv->idea_id);
                }
            } else {
                if (!hit_whitelist_mt(q_ctx, adv_mts)) {
                    //bes流量未命中白名单，则过滤
                    is_filtered = true;
                    CWARNING_LOG("adv[%lu] is filtered, not hit bes white list", adv->idea_id);
                }
            }
        }

        if (is_filtered) {
            CWARNING_LOG("cmatch[%d] filter adv[%lu], mts[%s] ad_type[%d]",
                    adv->cmatch, adv->idea_id, adv_mts.c_str(), adv->ad_type);
            if (g_switches_on(final_filter_fatal_cmatch)) {
                if (has_filter) {
                    CWARNING_LOG("cmatch[%d] filter adv[%lu], mts[%s] ad_type[%d]",
                        adv->cmatch, adv->idea_id, adv_mts.c_str(), adv->ad_type);
                } else {
                    CWARNING_LOG("cmatch[%d] filter adv[%lu], mts[%s] ad_type[%d]",
                        adv->cmatch, adv->idea_id, adv_mts.c_str(), adv->ad_type);
                }
            }

            RECORD_ADV_MONITOR(q_ctx, adv, FINAL_MT_BWL_FLT_NUM, -1);
            DEBUG_RECORD_DELETED_ADV(adv, "mt filter black_white list");
            iter = advlist->delete_adv(iter, FINAL_MT_BWL_FLT_NUM);
            continue;
        }

        if (adv->is_json_invalid) {
            CWARNING_LOG("cmatch[%d] filter adv[%lu] ad_type[%d], invalid json",
                    adv->cmatch, adv->idea_id, adv->ad_type);
            if (g_switches_on(final_filter_fatal_cmatch)) {
                if (has_filter) {
                    CWARNING_LOG("cmatch[%d] filter adv[%lu], mts[%s] ad_type[%d]",
                        adv->cmatch, adv->idea_id, adv_mts.c_str(), adv->ad_type);
                } else {
                    CWARNING_LOG("cmatch[%d] filter adv[%lu], mts[%s] ad_type[%d]",
                        adv->cmatch, adv->idea_id, adv_mts.c_str(), adv->ad_type);
                }
            }

            RECORD_ADV_MONITOR(q_ctx, adv, FINAL_MT_JSON_FLT_NUM, -1);
            DEBUG_RECORD_DELETED_ADV(adv, "mt filter invalid json");
            iter = advlist->delete_adv(iter, FINAL_MT_JSON_FLT_NUM);
            continue;
        }

        ++iter;
    }

    return 0;
}

bool PostProcessModule::hit_blacklist_mt(im::remix::QueryContext* q_ctx,
        bsl::string& adv_mts,
        int src_id) {
    CHECK_STAT(q_ctx != NULL && !adv_mts.empty(), false,
            "invalid q_ctx or adv_mts");
    ThreadData& td = TD(q_ctx);
    for (size_t i = 0; i < td.aspreq_data.mt_filter_list_new.size(); i++) {
        std::string& mt_blacklist_item = td.aspreq_data.mt_filter_list_new[i];

        //长度相同，防止误匹配
        if (adv_mts.length() != mt_blacklist_item.length()) {
            CDEBUG_LOG("adv_mts[%s] not hit blacklist_mt[%s]",
                    adv_mts.c_str(), mt_blacklist_item.c_str());
            continue;
        }

        if (strncmp(adv_mts.c_str(), mt_blacklist_item.c_str(), adv_mts.length()) == 0) {
            CDEBUG_LOG("adv_mts[%s] hit blacklist_mt[%s]",
                    adv_mts.c_str(), mt_blacklist_item.c_str());
            return true;
        }
    }

    CDEBUG_LOG("adv_mts[%s] not hit blacklist_mt", adv_mts.c_str());
    return false;
}

bool PostProcessModule::hit_whitelist_mt(im::remix::QueryContext* q_ctx,
        bsl::string& adv_mts) {
    CHECK_STAT(q_ctx != NULL && !adv_mts.empty(), false,
            "invalid q_ctx or adv_mts");
    ThreadData& td = TD(q_ctx);
    for (size_t i = 0; i < td.aspreq_data.mt_whitelist_new.size(); i++) {
        std::string& mt_whitelist_item = td.aspreq_data.mt_whitelist_new[i];

        //长度相同，防止误匹配
        if (adv_mts.length() != mt_whitelist_item.length()) {
            CDEBUG_LOG("adv_mts[%s] not hit whitelist_mt[%s]",
                    adv_mts.c_str(), mt_whitelist_item.c_str());
            continue;
        }

        if (strncmp(adv_mts.c_str(), mt_whitelist_item.c_str(), adv_mts.length()) == 0)  {
            CDEBUG_LOG("adv_mts[%s] hit whitelist_mt[%s]",
                    adv_mts.c_str(), mt_whitelist_item.c_str());
            return true;
        }
    }

    CDEBUG_LOG("adv_mts[%s] not hit whitelist_mt", adv_mts.c_str());
    return false;
}

int PostProcessModule::prepare_material_new(
        im::remix::Environment *env, im::remix::QueryContext *q_ctx) {

    CHECK_WARNING_RETURN(env != NULL && q_ctx != NULL);

    ThreadData& td = TD(q_ctx);

    src_res_t& src_res = td.src_adv_res;
    for (size_t src_idx = 0; src_idx < src_res.src_res_num; ++src_idx) {
        src_adv_t& src_info = src_res.src_info[src_idx];
        adv_list_t& show_advlist = src_info.src_advlist;
        adv_list_t::iterator it = show_advlist.begin();
        bool rec_reason_lastad_has_recreason = false;
        uint32_t rec_reason_show_ad_idx = 0;
        //泡泡推荐理由src级别信息获取前置
        bool is_use_suffix = false;
        bool is_pawpaw_reason_src = false;
        bool is_pawpaw_show_control_src = false;
        if (g_switches_on(enable_paw_rec_reason)) {
            if (is_src_in_config(PD()->global_params_conf->pawpaw_reason_srcids(), src_info.src_id))
                is_pawpaw_reason_src = true;
            if (is_src_in_config(PD()->global_params_conf->pawpaw_suffix_srcids(), src_info.src_id))
                is_use_suffix = true;
            if (is_src_in_config(PD()->global_params_conf->pawpaw_show_control_srcids(), src_info.src_id))
                is_pawpaw_show_control_src = true;
        }
        for (; it != show_advlist.end(); ++it) {
            //2. 准备mt级样式物料
            CDEBUG_LOG("srcid [%d] cmatch [%d] has show ad list [%u] now is [%u]", src_info.src_id, src_info.cmatch, show_advlist.size(), rec_reason_show_ad_idx);
            CHECK_FUNC_CONTINUE(prepare_mt_material(q_ctx, *(*it), rec_reason_lastad_has_recreason, rec_reason_show_ad_idx,
                    is_use_suffix, is_pawpaw_reason_src, is_pawpaw_show_control_src), "failed to prepare_mt_material");

            ++rec_reason_show_ad_idx;
        }
        final_mt_filter(q_ctx, &show_advlist);
    }

    return im::remix::REMIX_GO_ON;
}

extern char FEED_INTENT_TITLE_MAP[];

char FEED_TRADE_NAME_DICT[] = "feed_trade_name_dict";
int PostProcessModule::prepare_mt_material(
        im::remix::QueryContext *q_ctx,
        advt_data_t& adv_data,
        bool& rec_reason_lastad_has_recreason,
        uint32_t rec_reason_show_ad_idx, 
        bool is_use_suffix, 
        bool is_pawpaw_reason_src,
        bool is_pawpaw_show_control_src) {

    CHECK_WARNING_RETURN(q_ctx != NULL);

    try {
        //mt json解包
        bsl::ResourcePool* p_resource_pool = REQ_RP(q_ctx);
        bsl::var::GBKJsonDeserializer jd(*p_resource_pool);
        bsl::var::IVar& json_dict = jd.deserialize(adv_data.mt_json);

        // 推荐理由
        if (g_switches_on(dynamic_rec_reason)) {
            if (dynamic_rec_reason(q_ctx, json_dict, p_resource_pool, adv_data,\
                    rec_reason_lastad_has_recreason, rec_reason_show_ad_idx) < 0) {
            CWARNING_LOG("adv[%lu] add dynamic rec reason fail", adv_data.idea_id); 
            }
        }

        //泡泡推荐理由
        if (g_switches_on(enable_paw_rec_reason) && is_pawpaw_reason_src) {
            if (dynamic_paw_reason(q_ctx, json_dict, p_resource_pool, adv_data,
                    is_use_suffix, is_pawpaw_show_control_src) < 0) {
            CWARNING_LOG("adv[%lu] add paw rec reason fail", adv_data.idea_id);
            }
        }


        // 广告标签
        if (g_switches_on(enable_hot_tag)) {
            if (add_hot_tag(q_ctx, json_dict, p_resource_pool, adv_data) < 0) {
               CWARNING_LOG("adv[%lu] add dynamic hot tag fail", adv_data.idea_id); 
            }
        }

        //mt json打包
        bsl::AutoBuffer* p_buf = TD(q_ctx).p_auto_buf;
        p_buf->clear();
        bsl::var::JsonSerializer js;
        if (g_switches_on(json_serialize_fix)) {
            js.set_input_encoding(bsl::var::JsonSerializer::GBK);
            CDEBUG_LOG("set json serializer gbk encoding");
        }
        js.serialize(json_dict, *p_buf);
        snprintf(adv_data.mt_json, sizeof(adv_data.mt_json), "%s", p_buf->c_str());
        CDEBUG_LOG("adv[%lu] mt_id[%d] prepare material[%s]",
                adv_data.idea_id, adv_data.mt_id, adv_data.mt_json);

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

    return im::remix::REMIX_GO_ON;
}

void del_json_key(bsl::var::IVar& json_dict, char *key)
{
    if (!json_dict[key].is_null()) {
        json_dict.del(key);
    }
} 

int get_new_mt_id(int mt_id, int cmatch) {
    const MtProcessInfo* mt_info = PD()->get_mt_info_conf(mt_id);
    if (!mt_info) {
        CDEBUG_LOG("mt_id[%d] not in mt_info_conf", mt_id);
        return -1; 
    }

    const MtTranferInfo *mt_transfer_info = PD()->get_mt_transfer_info(mt_info, cmatch);
    if (mt_transfer_info == NULL) {
        //needn't transfer
        CDEBUG_LOG("mt_id[%d], cmatch[%d] needn't transfer", mt_id, cmatch);
        return -1;
    }
    return mt_transfer_info->mt_id();
}

char TRADE_USER_PORTRAIT_DICT[] = "trade_user_portrait_dict";

// get best big pic
char BIG_PIC_DICT[] = "big_pic_dict";

// search the best material key with thompson
char PROGRAMMATIC_CREATIVE_SELECT_MT_DICT[] = "programmatic_creative_select_mt_dict";
std::string PostProcessModule::find_best_material_key(advt_data_t& adv_data) {
    CDEBUG_LOG("find best material key for adv[%lu] with thompson", adv_data.idea_id);
    std::string best_key = "";
    int best_key_idx = 0;
    double max_beta_val = 0;

    const feed::feedas::new_dict::z::ProgrammaticCreativeSelectMtDict::V* material_info_ptr = NULL;
    double epsilon = EPSILON;
    int confi_eshow = 0;
    int confi_click = 0;

    const PCStrategyInfoDesc* strategy_info_desc =
	PD()->get_programmatic_creative_strategy_info_desc(adv_data.cmatch, adv_data.mt_id, STRATEGY_NAME);
    if (strategy_info_desc == NULL) {
	    CDEBUG_LOG("strategy_info_desc is NULL for adv[%lu]", adv_data.idea_id);
   	    return "";
    }

    epsilon = strategy_info_desc->epsilon();
    confi_eshow = strategy_info_desc->confi_eshow();
    confi_click = strategy_info_desc->confi_click();
    CDEBUG_LOG("confi_eshow[%u], confi_click[%u] and epsilon[%.3f]",
	    confi_eshow, confi_click, epsilon);

    if ((material_info_ptr = ProgrammaticCreativeSelectMtDict::seek(adv_data.idea_id, adv_data.unit_id)) == NULL) {
	    CDEBUG_LOG("not found adv[%lu] unitid[%lu] in programmatic_creative_select_mt_dict",
                adv_data.idea_id, adv_data.unit_id);
	    return "";
    }
    int material_info_size = material_info_ptr->pic_title_size();

    // mark material is cold boot material
    bool *cold_boot = new bool[material_info_size];
    for (int i = 0; i < material_info_size; ++i) {
	    cold_boot[i] = false;
    }
    int cold_boot_num = 0;

    for (int material_idx = 0; material_idx != material_info_size; ++material_idx) {
        std::string tmp = material_info_ptr->pic_title(material_idx).c_str();
        std::vector<std::string> pic_title_info;
        boost::split(pic_title_info, tmp, boost::is_any_of("$"));

	    if (pic_title_info.size() != 3) {
            CDEBUG_LOG("pic_title_info size[%u] error!", pic_title_info.size());
    	    delete [] cold_boot;
	        return "";
	    }

        uint64_t eshow = 0;
	    uint64_t click = 0;
	    std::string key = pic_title_info[0];
        try{
	        eshow = boost::lexical_cast<uint64_t>(pic_title_info[1].c_str());
	        click = boost::lexical_cast<uint64_t>(pic_title_info[2].c_str());
        } catch(...) {
            CWARNING_LOG("trans eshow|click from string to uint64_t failed!");
	        cold_boot[material_idx] = true;
	        cold_boot_num++;
            continue; 
        }

	    CDEBUG_LOG("eshow[%lu] and click[%lu] for adv[%lu] and key[%s]",eshow, click, adv_data.idea_id, key.c_str());

	    if ((eshow < confi_eshow && click < confi_click) || eshow == 0 || click == 0) {
	        cold_boot[material_idx] = true;
	        cold_boot_num++;
	        CDEBUG_LOG("eshow[%lu] or click[%lu] unbelievable and need cold boot for adv[%lu]!", eshow, click, adv_data.idea_id);
	        continue;
	    }

	    double beta_val = 0;
	    beta_val = beta(eshow, click);
	    if (beta_val > max_beta_val) {
	        max_beta_val = beta_val;
	        best_key = key;
	        best_key_idx = material_idx;
	    }
    }

    int cold_boot_select_idx = best_key_idx;

    // has unbelievable material
    if (cold_boot_num != 0) {
	    CDEBUG_LOG("the number of cold boot image is [%u] and the default key is [%s]",cold_boot_num, best_key.c_str());
	    cold_boot_select_idx = select_pic_with_epsilon_opt(cold_boot, best_key_idx, material_info_size, epsilon);
	    if (cold_boot_select_idx >= material_info_size || cold_boot_select_idx < 0) {
	        CDEBUG_LOG("cold_boot_select_idx[%u] is error!", cold_boot_select_idx);
	        cold_boot_select_idx = best_key_idx;
	    }
	    if (cold_boot_select_idx == best_key_idx) {
    	    delete [] cold_boot;
	        return best_key;
	    }
	    best_key_idx = cold_boot_select_idx;
    }
    std::string best_material_info = material_info_ptr->pic_title(best_key_idx).c_str();
    std::vector<std::string> best_material_vec;
    boost::split(best_material_vec, best_material_info, boost::is_any_of("$"));
    best_key = best_material_vec[0];
    delete [] cold_boot;
    CDEBUG_LOG("the best key is:%s", best_key.c_str());
    return best_key;
}

std::string PostProcessModule::generate_fid(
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
        res_fid.appendf("fid=%s&ch=3", enc_buf);
    }
    CDEBUG_LOG("success generate fid is [%s]", res_fid.c_str());
    return std::string(res_fid.c_str());
}


char COMMENT_MINGSHI_DICT[] = "comment_mingshi_dict";
int add_comment_mingshi_to_json(
        im::remix::QueryContext *q_ctx,
        advt_data_t& adv_data,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_rp,
    	uint32_t comment_flag) {
    
    CHECK_WARNING_RETURN(q_ctx != NULL);

    const feed::feedas::new_dict::z::CommentMingshiDict::V* comment_ptr = NULL;
    if ((comment_ptr = CommentMingshiDict::seek(adv_data.idea_id, comment_flag)) == NULL) {
        CDEBUG_LOG("the ideaid[%lu] flag[%u] doesn't hit mingshi CommentDict", adv_data.idea_id, comment_flag);
        return 0;
    }
    json_dict["comment"] = p_rp->create<bsl::var::String>(comment_ptr->additional_info().c_str());
    CDEBUG_LOG("the ideaid[%lu]'s  add comment[%s]",
            adv_data.idea_id, json_dict["comment"].c_str());
    return 1;
}

int add_comment_to_json_for_form_prepose(
        im::remix::QueryContext *q_ctx,
        advt_data_t& adv_data,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_rp) {

    if (adv_data.auto_add_newstyle & HIT_FORM_PREPOSE_INFO) {
        json_dict["comment"] = p_rp->create<bsl::var::String>(adv_data.comment_num.c_str());
        CDEBUG_LOG("the ideaid[%lu]'s  add form prepose comment[%s]",
                adv_data.idea_id, json_dict["comment"].c_str());
        return 1;
    }
    return 0;
}

char TRANSFER_STYLE[] = "transfer_style";
int add_style_to_json(
        im::remix::QueryContext *q_ctx,
        advt_data_t& adv_data,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_rp) {
    const feed::feedas::new_dict::z::TransferStyle::V* transfer_style_ptr = NULL;
    
    if (q_ctx == NULL || p_rp == NULL) {
        return 0;
    }
    
    try {
        uint32_t baidulite = TD(q_ctx).aspreq_data.baidulite;
        uint32_t os_type = TD(q_ctx).aspreq_data.os_id;
        uint32_t cmatch = adv_data.cmatch;
        uint32_t mt_id = adv_data.mt_id;
        
        if ((transfer_style_ptr = TransferStyle::seek(baidulite, os_type, TD(q_ctx).aspreq_data.app_version, 
                        cmatch, mt_id)) == NULL) {
            CDEBUG_LOG("the ideaid[%lu] style[0] doesn't hit transfer_style dict", adv_data.idea_id);
            return 0;
        }
        adv_data.transfer_style = transfer_style_ptr->style();
        json_dict["style"] = p_rp->create<bsl::var::Int32>(adv_data.transfer_style);
        CDEBUG_LOG("the ideaid[%lu]'s  add style[%u], os_type[%u], \
baidulite[%u], cmatch[%u], mt_id[%u], app_version[%s]",
                adv_data.idea_id, adv_data.transfer_style, 
                os_type, baidulite, cmatch, mt_id, TD(q_ctx).aspreq_data.app_version);
    } catch (bsl::Exception& cre) {
        CWARNING_LOG("add style json error:%s", cre.what());
    } catch (...) {
        CWARNING_LOG("add style json error");
    }

    return 1;
}

char QUERY_RELATE_DICT[] = "query_relate_dict";
int add_after_reding_word_to_json(
        im::remix::QueryContext *q_ctx,
        advt_data_t& adv_data,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_rp) {
    const feed::feedas::new_dict::z::QueryRelateDict::V* query_relate_dict_ptr = NULL;
    
    if (q_ctx == NULL || p_rp == NULL) {
        return 0;
    }
    
    uint32_t max_after_reding_word_number = PD()->global_params_conf->max_after_reding_word_number();
    CDEBUG_LOG("get max_after_reding_word_number[%u] from global_params_conf", 
            max_after_reding_word_number);
    try {
        uint32_t trade = adv_data.trade3[0];
        if (trade == 0) {
            CDEBUG_LOG("adv[%lu] trade is not available, no need add after_reding_word",
                adv_data.idea_id);
            return 0;
        }
        bsl::var::Array& word_array = p_rp->create<bsl::var::Array>();
        word_array.clear();
        if ((query_relate_dict_ptr = QueryRelateDict::seek(trade)) == NULL) {
            CDEBUG_LOG("ideaid[%lu] trade[%lu] doesn't hit query_relate dict", adv_data.idea_id, trade);
            return 0;
        }
        if (max_after_reding_word_number > query_relate_dict_ptr->word_size()) {
            max_after_reding_word_number = query_relate_dict_ptr->word_size();
        }
        for (uint32_t index = 0; index < max_after_reding_word_number; index++ ) {
            bsl::var::Dict& word_dict  = p_rp->create<bsl::var::Dict>();
            word_dict.clear();
            word_dict["word"] = p_rp->create<bsl::var::String>(query_relate_dict_ptr->word(index).c_str());
            word_array[index] = p_rp->create<bsl::var::Dict>(word_dict);
            CDEBUG_LOG("ideaid[%lu] add after_reding_word[%s]", adv_data.idea_id, query_relate_dict_ptr->word(index).c_str());
        }
        json_dict["query_relate"] = p_rp->create<bsl::var::Array>(word_array);
        CDEBUG_LOG("ideaid[%lu] succeed add after_reding_word", adv_data.idea_id);

    } catch (bsl::Exception& cre) {
        CWARNING_LOG("add after reding word json error:%s", cre.what());
    } catch (...) {
        CWARNING_LOG("add after reding word json error");
    }
    return 1;
}

// 生成一个服从均匀分布的随机值
double PostProcessModule::uniform () {
    int precision = 1000; // 精度

    struct timeval cur_time;
    gettimeofday(&cur_time, NULL);
    uint32_t seed = static_cast<uint32_t>(cur_time.tv_usec);
    uint32_t random_num = rand_r(&seed);
    double uniform_val = random_num % precision / (double)precision;
    CDEBUG_LOG("the random variable[%.3f] is generated which obey uniform distribution", uniform_val);
    if (FLAGS_bda_test) {
        return 0;
    }
    return uniform_val;
}

// 生成一个服从期望为0，方差为1的标准高斯分布的随机值
double PostProcessModule::gauss () {
    double normal_var = 0;
    int count = 0;
    int max_circle_times = MAX_CIRCLE_TIMES;
    if (FLAGS_bda_test) {
        return 0;
    }
    while(count <= max_circle_times) {
        double uniform_var1 = uniform();
        double uniform_var2 = uniform();
        double tmp_v1 = 2 * uniform_var1 - 1;
        double tmp_v2 = 2 * uniform_var2 - 1;
        double tmp_s = tmp_v1 * tmp_v1 + tmp_v2 * tmp_v2;
        if (tmp_s <= 1 && fabs(tmp_s) > FLT_EPSILON) {
            normal_var = sqrt(-2. * log(tmp_s) / tmp_s) * tmp_v1;
            CDEBUG_LOG("the random variable[%.3f] is generated which obey gauss distribution", normal_var);
            return normal_var;
        }
        ++count;
    }

    CDEBUG_LOG("no suitable variable value was found in gauss generator");
    return normal_var;
}

// 生成一个服从gamma分布的随机值
double PostProcessModule::gamma(uint64_t alpha) {
    double tmp_d = alpha - 1. / 3.;
    if (fabs(tmp_d) < 1e-6) {
        CFATAL_LOG("tmp_d is zero");
        return 0;
    }
    double tmp_c = 1. / sqrt(9. * tmp_d);
    double gamma_val = 0;
    int count = 0;
    int max_circle_times = MAX_CIRCLE_TIMES;
    while (count < max_circle_times) {
        double tmp_x = 0;
        double tmp_v = 0;
        int v_cnt = 0;
        do {
            tmp_x = gauss();
            tmp_v = 1. + tmp_c * tmp_x;
            v_cnt++;
        } while(tmp_v <= 0. && v_cnt < max_circle_times);

        if (tmp_v <= 0) {
            return 0;
        }

        tmp_v = tmp_v * tmp_v * tmp_v;

        double tmp_u = 0;
        tmp_u = uniform();
        if (tmp_u < 1. - 0.0331 * (tmp_x * tmp_x) * (tmp_x * tmp_x) ||
                ( tmp_u > D_MIN  &&
                log(tmp_u) < 0.5 * tmp_x * tmp_x + tmp_d * (1. - tmp_v + log(tmp_v)))) {
            gamma_val = tmp_d * tmp_v;
            CDEBUG_LOG("the random variable[%.3f] is generated which obey gamma distribution", gamma_val);
            return gamma_val;
        }
        ++count;
    }
    CDEBUG_LOG("no suitable variable value was found in gamma generator");
    CDEBUG_LOG("the random variable[%.3f] is generated which obey gamma distribution", gamma_val);
    return gamma_val;
}

// 生成一个服从beta分布的随机值
double PostProcessModule::beta(uint64_t eshow, uint64_t click) {
    uint64_t win = click;
    uint64_t lose = eshow - click;
    if (lose <= 0) {
        return 1.0;
    }
    double win_gamma_val = gamma(win);
    double lose_gamma_val = gamma(lose);
    if (fabs(win_gamma_val + lose_gamma_val) < FLT_EPSILON) {
        return 0;
    }
    double beta_val = win_gamma_val / (win_gamma_val + lose_gamma_val);
    CDEBUG_LOG("the random variable[%.3f] is generated which obey beta distribution", beta_val);
    return beta_val;
}

// 冷启动图片选择
int PostProcessModule::select_pic_with_epsilon_opt(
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
    if (fabs(epsilon) <= 1e-9) {
        CFATAL_LOG("epsilon:%ld approximate zero", epsilon);
        return idx;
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

// 三转单策略中使用thompson算法选择图片
char PIC_3TO1_THOMPSON_SELECT_DICT[] = "pic_3to1_thompson_select_dict";
char PIC_3TO1_OPT_SELECT_DICT[] = "pic_3to1_opt_select_dict";
char PIC_3TO_BIG_DICT[] = "pic_3to_big_dict";

char TABLE_FRONT_WHITELIST[] = "table_front_whitelist";
char BCP_AUTH_USERID[] = "bcp_auth_userid";
char MINI_PROG_APPID[] = "mini_prog_appid";

int PostProcessModule::handle_newstyle_rcv_url(
        im::remix::Environment *env, im::remix::QueryContext *q_ctx) {
    CHECK_WARNING_RETURN(env != NULL && q_ctx != NULL);
    MriLatencyTracer mri_tracer(&MRI_HANDLE_NEWSTYLE_RCV_URL);
    ThreadData& td = TD(q_ctx);
    src_res_t& src_res = td.src_adv_res;
    for (size_t src_idx = 0; src_idx < src_res.src_res_num; ++src_idx) {
        src_adv_t& src_info = src_res.src_info[src_idx];
        adv_list_t& show_advlist = src_info.src_advlist;
        adv_list_t::iterator it = show_advlist.begin();
        for (; it != show_advlist.end(); ++it) {
            // 处理组件样式计费串
            CHECK_FUNC(build_newstyle_rcv_url(q_ctx, *(*it)), -1, "failed to build_newstyle_rcv_url");
        }
    }
    return 0;
}

int PostProcessModule::build_newstyle_rcv_url(
        im::remix::QueryContext *q_ctx,
        advt_data_t& adv_data) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    ThreadData& td = TD(q_ctx);
    try {
        std::vector<adrest_newstyle_info_t>& adrest_newstyle_list =
            adv_data.adrest_newstyle_list;
        for (uint32_t i = 0; i < adrest_newstyle_list.size(); i++) {
            adrest_newstyle_info_t& newstyle_item = adrest_newstyle_list[i];
            if (newstyle_item.is_filtered) {
                continue;
            }
            const NewstyleMtInfoDesc* newstyle_mt_info_desc = PD()->get_newstyle_mt_info_desc(newstyle_item.newstyle_id);
            if (NULL == newstyle_mt_info_desc) {
                continue;
            }
            //如果在newstyle_mt_info.conf配置里，需要进行一些处理
            //0.反解json
            ReqProcessQueryCtx* req_process_q_ctx =
                dynamic_cast<ReqProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, ReqProcessModule));
            CHECK_STAT((req_process_q_ctx != NULL), -1, "req_process_q_ctx is null");
            bsl::ResourcePool* p_resource_pool = req_process_q_ctx->get_p_resource_pool();
            bsl::var::GBKJsonDeserializer jd(*p_resource_pool);
            bsl::var::IVar& newstyle_dict = jd.deserialize(newstyle_item.mt_json.c_str());

            //1.落地页url封装成计费串
            if (newstyle_mt_info_desc->need_rcv_url()) {
                //1.1获取落地页url
                std::string input_url_name = (std::string)(newstyle_mt_info_desc->input_url_name().c_str()); 
                if (newstyle_dict[input_url_name.c_str()].is_null()) {
                    continue;
                }
                std::string input_url = (std::string)(newstyle_dict[input_url_name.c_str()].c_str());
                
                //1.2 TODO 给落地页添加通配符 TODO
                //暂时还没有此类需求
                
                //1.3如果有需要在k域添加字段写在这
                bsl::string ext_k_field;
                ext_k_field.clear();

                //1.4计算计费串头部，默认cpa
                //TODO:后续计费串收敛到只用wise_url_head一处配置
                std::string url_head = (std::string)(PD()->global_params_conf->cpv_rcv_url_head().c_str());
                if (adv_data.bid_type == CPM_BID_TYPE) {//如果有需要改成cpm的
                    url_head = (std::string)(PD()->global_params_conf->cpm_rcv_url_head().c_str());
                }
                
                //1.5生成计费串，存储在general_rcv_url里
                rcv_url_buf_t general_url_buf;
                std::string general_rcv_url;
                
                //1.5.1获取目标rcv_url名称
                const std::string& output_url_name = newstyle_mt_info_desc->output_url_name();
                int build_rcv_ret = 0;
                if (g_switches_on(enable_rcv_pass_through)) {
                    rcv_url_name_t url_name(output_url_name.c_str(), newstyle_item.newstyle_id);
                    build_rcv_ret = build_general_rcv_url(
                    q_ctx, adv_data, general_url_buf, url_head, input_url, ext_k_field, adv_data.bid_type, general_rcv_url, url_name);
                } else {
                    build_rcv_ret = build_general_rcv_url_internal(
                    q_ctx, adv_data, general_url_buf, url_head, input_url, ext_k_field, adv_data.bid_type, general_rcv_url);
                }
               
                if (0 != build_rcv_ret) {
                    CWARNING_LOG("mt_id[%u] build_general_rcv_url fail", newstyle_item.newstyle_id);
                    continue;
                }

                CDEBUG_LOG("for mt_id[%u], build_general_rcv_url[%s]", newstyle_item.newstyle_id, general_rcv_url.c_str());
                
                //在计费串后还需要添加一些参数
                //1.6给计费串添加xst参数
                if (newstyle_mt_info_desc->need_xst()) {
                    std::string xst = generate_xst_for_bcp(q_ctx, adv_data);
                    if (xst == "") {
                        continue;
                    }
                    general_rcv_url += "&xst=" + xst;
                    CDEBUG_LOG("newstyle xst[%s]", xst.c_str());
                }

                //1.7添加word=1参数，以支持302转200
                //bes流量跳过
                {
                    CDEBUG_LOG("bes srcid[%d] skip add word=1 to rcv url for mt_id[%u]", 
                            adv_data.src_id, newstyle_item.newstyle_id);
                }

                CDEBUG_LOG("final general_rcv_url for mt_id[%u], url[%s]", newstyle_item.newstyle_id, general_rcv_url.c_str());

                //1.8最后把url改成需要的名字放入json
                if (output_url_name.length() < 1) {
                    continue;
                }
                newstyle_dict[output_url_name.c_str()] = p_resource_pool->create<bsl::var::String>(general_rcv_url.c_str());
            }//封装计费串结束

            //2.json序列化
            bsl::AutoBuffer* p_buf = TD(q_ctx).p_auto_buf;
            p_buf->clear();
            bsl::var::JsonSerializer js;
            js.set_input_encoding(bsl::var::JsonSerializer::GBK); 
            js.serialize(newstyle_dict, *p_buf);
            newstyle_item.mt_json = p_buf->c_str();
            CDEBUG_LOG("general_newstyle_mt_info for mt_id[%u], mt_json[%s]", newstyle_item.newstyle_id, newstyle_item.mt_json.c_str());
        }
    } AS_EXCEPT_CATCH(-1)
    
    return 0;
}

std::string PostProcessModule::generate_xst_for_bcp(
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

//GD合并到返回广告队列
im::remix::remix_ret_t PostProcessModule::merge_geed_cpc_advertise(
        im::remix::Environment *env, im::remix::QueryContext *q_ctx) {
    CHECK_WARNING_RETURN_REMIX(NULL != env && NULL != q_ctx);
    MriLatencyTracer mri_tracer(&MRI_MERGE_GEED_CPC_ADVERTISE);
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    // 没有 GD 返回物料，不处理
    if (td.original_gd_advlist.size() <= 0) {
        return im::remix::REMIX_GO_ON;
    }
    src_res_t& src_res = td.src_adv_res;
    for (size_t src_idx = 0; src_idx < src_res.src_res_num; ++src_idx) {
        src_adv_t& src_info = src_res.src_info[src_idx];
        adv_list_t& show_advlist = src_info.src_advlist;
        adv_list_t& gd_advlist = td.original_gd_advlist;
        int src_id = src_info.src_id;
        CDEBUG_LOG("before merge geed, src_id=[%d] show_advlist size=[%d]", src_id, show_advlist.size());
        //直接把 GD 广告合并到队列中，不考虑截断和 req_num 的问题
        for (adv_list_t::iterator gd_it = gd_advlist.begin(); gd_it != gd_advlist.end(); ++gd_it) {
            if (g_switches_on(fix_pointer_problem)) {
                if ((*gd_it) == NULL) {
                    CFATAL_LOG("adv is null");
                    return im::remix::REMIX_ERROR;
                }
            }
            if (src_id == (*gd_it)->src_id) {
                CDEBUG_LOG("geed merge adv to src_id[%d] adv[%lu]", src_id, (*gd_it)->idea_id);
                show_advlist.insert_adv(*gd_it);
            }
        }
        CDEBUG_LOG("after merge geed, src_id=[%d] show_advlist size=[%d]", src_id, show_advlist.size());
    }
    return im::remix::REMIX_GO_ON;
}

//针对bes流量，GD强制挤占cpc逻辑
im::remix::remix_ret_t PostProcessModule::geed_force_occupy_cpc_advertise(
        im::remix::Environment *env, im::remix::QueryContext *q_ctx) {
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    // 没有 GD 返回物料，不处理
    if (td.original_gd_advlist.size() <= 0) {
        return im::remix::REMIX_GO_ON;
    }
    src_res_t& src_res = td.src_adv_res;
    for (size_t src_idx = 0; src_idx < src_res.src_res_num; ++src_idx) {
        src_adv_t& src_info = src_res.src_info[src_idx];
        adv_list_t& show_advlist = src_info.src_advlist;
        adv_list_t& gd_advlist = td.original_gd_advlist;
        int src_id = src_info.src_id;
        int req_num = 0;
        for (int index = 0; index < aspreq_data.src_num && index < MAX_SRC_NUM; ++index) {
            if (src_id == aspreq_data.src_id[index]) {
                req_num = aspreq_data.req_num[index];
                break;
            }
        }
        if (req_num <= 0) {
            break;
        }
        int show_adv_size = show_advlist.size();
        adv_list_t::iterator gd_it = gd_advlist.begin();
        for (; gd_it != gd_advlist.end(); ++gd_it) {
            if (g_switches_on(fix_pointer_problem)) {
                if ((*gd_it) == NULL) {
                    CFATAL_LOG("adv is null");
                    return im::remix::REMIX_ERROR;
                }
            }
            if (src_id == (*gd_it)->src_id) {
                CDEBUG_LOG("geed ad adv to src_id[%d] adv[%lu]", src_id, (*gd_it)->idea_id);
                show_advlist.insert_adv(*gd_it);
            }
        }
        int delete_num = (req_num >= show_advlist.size()) ? 0 : (show_advlist.size() - req_num);
        CDEBUG_LOG("geed occupy adv to src_id[%d] delete_num[%lu]", src_id, delete_num);
        if (delete_num > 0) {
            int cpc_num = show_adv_size - delete_num;
            adv_list_t::iterator it = show_advlist.begin();
            while (cpc_num > 0) {
                it++;
                cpc_num--;
            }
            while (delete_num > 0) {
                if (g_switches_on(fix_pointer_problem)) {
                    if ((*it) == NULL) {
                        CFATAL_LOG("adv is null");
                        return im::remix::REMIX_ERROR;
                    }
                }
                CDEBUG_LOG("geed occupy adv to src_id[%d] cpc_adv[%lu]", src_id, (*it)->idea_id);
                advt_data_t* adv = *it;
                RECORD_ADV_MONITOR(q_ctx, adv, GD_OCCUPY_FLT_NUM, -1);
                DEBUG_RECORD_DELETED_ADV(adv, "gd occupy flt");
                it = show_advlist.delete_adv(it, GD_OCCUPY_FLT_NUM);
                delete_num--;
            }
        }
    }
    return im::remix::REMIX_GO_ON;
}

char ASSISTQ_OVLEXPID_ADTYPE_RULEID_DICT[] = "assistq_ovlexpid_adtype_ruleid_dict";
im::remix::remix_ret_t PostProcessModule::generate_accurate_ovlexp_id(
        im::remix::Environment *env, im::remix::QueryContext *q_ctx){
    CHECK_WARNING_RETURN_REMIX(env != NULL && q_ctx != NULL);
    MriLatencyTracer mri_tracer(&MRI_GENERATE_ACCURATE_OVLEXP_ID);
    ThreadData& td = TD(q_ctx);
    src_res_t& src_res = td.src_adv_res;
    // 拿到所有实验号
    std::vector<std::string> ovlexp_vector;
    string_split(ovlexp_vector, td.ovlexp_id_list, '_', 1);
    // 去除不是爱迪生实验的 ovlexpid
    std::vector<std::string> vaild_ovlexp_vector;
    vaild_ovlexp_vector.reserve(ovlexp_vector.size());
    for (size_t i = 0; i < ovlexp_vector.size(); i++) {
        std::vector<std::string> exp_param_tuple;
        string_split(exp_param_tuple, ovlexp_vector[i].c_str(), '-', 1);
        // 分割实验id-参数组id，如果没有参数组则不是爱迪生实验跳过
        if(exp_param_tuple.size() != 2) {
            CDEBUG_LOG("drop ovlexpid:%s ,it's not ovlexpid of edison", ovlexp_vector[i].c_str());
            continue;
        };
        vaild_ovlexp_vector.emplace_back(ovlexp_vector[i]);
    }


    for (size_t src_idx = 0; src_idx < src_res.src_res_num; ++src_idx) {
        src_adv_t& src_info = src_res.src_info[src_idx];
        adv_list_t& show_advlist = src_info.src_advlist;
        adv_list_t::iterator it = show_advlist.begin();
        for (; it != show_advlist.end(); ++it) {
            // 依次处理所有实验号
            advt_data_t* adv = *it;
            if (adv == NULL) continue;
            bool is_adv_can_find_ruleid = false;

            for (size_t i = 0; i < vaild_ovlexp_vector.size(); i++) {
                // 根据 Ad_Type 的先后顺序(优先级)，查找词表，找到 rule_id
                std::string rule_id = "";
                const feed::feedas::new_dict::z::AssistqOvlexpidAdTypeRuleidDict::V* result_ptr = NULL;
                if ((result_ptr = AssistqOvlexpidAdTypeRuleidDict::seek(vaild_ovlexp_vector[i].c_str(), EXP_UNIT_ID, adv->unit_id)) != NULL){
                    rule_id = result_ptr->rule_id().c_str();
                    CDEBUG_LOG("ovlexp_id:%s adv_type:%u adv_type_level:%s ad_tid:%lu found assistq ovlexp ruleid:%s", 
                            vaild_ovlexp_vector[i].c_str(), EXP_UNIT_ID, "unit_id", adv->unit_id, rule_id.c_str());
                }else if((result_ptr = AssistqOvlexpidAdTypeRuleidDict::seek(vaild_ovlexp_vector[i].c_str(), EXP_PLAN_ID, adv->plan_id)) != NULL){
                    rule_id = result_ptr->rule_id().c_str();
                    CDEBUG_LOG("ovlexp_id:%s adv_type:%u adv_type_level:%s ad_tid:%lu found assistq ovlexp ruleid:%s", 
                            vaild_ovlexp_vector[i].c_str(), EXP_PLAN_ID, "plan_id", adv->plan_id, rule_id.c_str());
                }else if ((result_ptr = AssistqOvlexpidAdTypeRuleidDict::seek(vaild_ovlexp_vector[i].c_str(), EXP_USER_ID, adv->user_id)) != NULL){
                    rule_id = result_ptr->rule_id().c_str();
                    CDEBUG_LOG("ovlexp_id:%s adv_type:%u adv_type_level:%s ad_tid:%lu found assistq ovlexp ruleid:%s", 
                            vaild_ovlexp_vector[i].c_str(), EXP_USER_ID, "user_id", adv->user_id, rule_id.c_str());
                }else if ((result_ptr = AssistqOvlexpidAdTypeRuleidDict::seek(vaild_ovlexp_vector[i].c_str(), EXP_ENTITY_ID, adv->entity_id_new)) != NULL){
                    rule_id = result_ptr->rule_id().c_str();
                    CDEBUG_LOG("ovlexp_id:%s adv_type:%u adv_type_level:%s ad_tid:%lu found assistq ovlexp ruleid:%s", 
                            vaild_ovlexp_vector[i].c_str(), EXP_ENTITY_ID, "entity_id", adv->entity_id_new, rule_id.c_str());
                }else if((result_ptr = AssistqOvlexpidAdTypeRuleidDict::seek(vaild_ovlexp_vector[i].c_str(), EXP_TRADE_ID, adv->trade2_meg)) != NULL){
                    rule_id = result_ptr->rule_id().c_str();
                    CDEBUG_LOG("ovlexp_id:%s adv_type:%u adv_type_level:%s ad_tid:%lu found assistq ovlexp ruleid:%s", 
                            vaild_ovlexp_vector[i].c_str(), EXP_TRADE_ID, "trade_id", adv->trade2_meg, rule_id.c_str());
                }
                // 如果没有查到对应的 rule_id 则直接跳过。
                if(rule_id.empty()) {
                    CDEBUG_LOG("ovlexpid:%s unit_id:%lu plan_id:%lu user_id:%lu entity_id:%lu trade_id:%lu can not found any rulid", 
                                ovlexp_vector[i].c_str(), adv->unit_id, adv->plan_id, adv->user_id, adv->entity_id_new, adv->trade2_meg);
                    continue;
                }
                // 新的 ovlexp_id 即 rule_id
                adv->ad_ovlexp_id_list.emplace_back(rule_id);
                is_adv_can_find_ruleid = true;
            }

            // 如果这条广告一个 rule_id 都没有找到，打印 debug 日志
            if(!is_adv_can_find_ruleid){
                CDEBUG_LOG("the adv which unit_id:%lu plan_id:%lu user_id:%lu entity_id:%lu trade_id:%lu can not found any rulid", 
                            adv->unit_id, adv->plan_id, adv->user_id, adv->entity_id_new, adv->trade2_meg);
            }
            
        }
    }
    return im::remix::REMIX_GO_ON;
}

//iaa特殊逻辑
im::remix::remix_ret_t PostProcessModule::buy_sell_logic(
        im::remix::Environment *env, im::remix::QueryContext *q_ctx) {
    CHECK_WARNING_RETURN_REMIX(NULL != env && NULL != q_ctx);
    MriLatencyTracer mri_tracer(&MRI_MERGE_GEED_CPC_ADVERTISE);
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    uint32_t src_id = aspreq_data.src_id[0];
    uint32_t cmatch = aspreq_data.cmatch[0];
    const char* app_sid = aspreq_data.chargelog[0].app_sid;
    const char* tu = aspreq_data.chargelog[0].tu;

    std::vector<const char*> device_ids{
        td.aspreq_data.device_id, 
        td.aspreq_data.imei, 
        td.aspreq_data.oaid, 
        td.aspreq_data.idfa
    };
    
    if (td.is_dirty_device) {
        return im::remix::REMIX_GO_ON;
    }

    if (g_switches_on(buy_sell_redis_fix_v2)) {
        // 对于非iaa流量，iaa_buy_redis在req阶段不会置true，导致redis无法记录
        td.iaa_buy_redis.set_status(g_switches_on(iaa_buy_redis) && is_src_in_config(PD()-> \
                global_params_conf->iaa_buy_redis_srcids(), src_id));
        CDEBUG_LOG("set redis true");
    }

    if (g_switches_on(buy_sell_redis_join)) {
        td.iaa_buy_redis.join();
    }

    src_res_t& src_res = td.src_adv_res;
    CDEBUG_LOG("src_res_num[%u]", src_res.src_res_num);
    td.iaa_buy_redis.deep_clear();
    if (g_switches_on(antou_freq_control)) {
        td.antou_freq_redis.deep_clear();
    }

    for (size_t src_idx = 0; src_idx < src_res.src_res_num; ++src_idx) {
        src_adv_t& src_info = src_res.src_info[src_idx];
        for(auto adv: src_info.src_advlist) {
            if (adv == nullptr) {
                continue;
            }
            if (adv->iaa_appsid.size() > 0) {
                const char* iaa_appsid = adv->iaa_appsid.c_str();
                iaa_fill_redis_key(td, &td.iaa_buy_redis, nullptr, iaa_appsid, iaa_appsid, 
                    "buy", iaa_buy_redis_index);
            }
            if (g_switches_on(antou_freq_control)) {
                if (adv->antou_freq_ttl > 0) {
                    bsl::string temp;
                    temp.appendf("%u_%u", cmatch, adv->user_id);
                    td.antou_freq_redis.load_redis_key(temp, adv->antou_freq_ttl);
                    CDEBUG_LOG("antou_freq_redis write keys[%s] ttl[%u]", temp.c_str(), adv->antou_freq_ttl);
                }
            }
        }
    }
    td.iaa_freq_redis.shallow_clear();
    td.iaa_install_redis.deep_clear();
    iaa_fill_redis_key(td, &td.iaa_install_redis, nullptr, app_sid, app_sid, 
                    "install", iaa_install_redis_index);

    if (g_switches_on(buy_sell_redis_v1)) {
        td.iaa_buy_redis.write_and_read_redis();
        td.iaa_install_redis.write_and_read_redis();
    } else {
        td.iaa_buy_redis.write_redis();
        td.iaa_freq_redis.write_redis();
        td.iaa_install_redis.write_redis();
    }

    if (g_switches_on(antou_freq_control)) {
        // 写后读可能存在性能问题，暂不迁移
        td.antou_freq_redis.write_redis();
    }

    if (g_switches_on(buy_sell_asp_log_v8) && td.iaa_buy_redis.get_status()) {
        base::string_appendf(&td.iaa_buy_redis_write_info, "%u|%u|%u|", 
                td.iaa_buy_redis.get_status(),
                td.iaa_buy_redis.redis_keys.size(), // redis理论请求key数量
                td.iaa_buy_redis.get_request()->command_size()// redis实际请求command数量
            );
    }
    return im::remix::REMIX_GO_ON;
}

im::remix::remix_ret_t PostProcessModule::pack_newstyle_rcv_url(
        im::remix::Environment *env, im::remix::QueryContext *q_ctx) {
    CHECK_WARNING_RETURN_REMIX(NULL != env && NULL != q_ctx);
    MriLatencyTracer mri_tracer(&MRI_PACK_NEWSTYLE_RCV_URL);
    ThreadData& td = TD(q_ctx);
    src_res_t& src_res = td.src_adv_res;
    for (size_t src_idx = 0; src_idx < src_res.src_res_num; ++src_idx) {
        src_adv_t& src_info = src_res.src_info[src_idx];
        adv_list_t& show_advlist = src_info.src_advlist;
        adv_list_t::iterator it = show_advlist.begin();
        for (; it != show_advlist.end(); ++it) {
            // 跳过非cpm广告
            if ((*it)->bid_type != CPM_BID_TYPE && 
                    ((*it)->bid_type != CPV_BID_TYPE)) {
                if ((*it)->ocpm_level != FROM_OCPC_SECOND_LEVEL) {
                    continue;
                } else {
                    CDEBUG_LOG("label6 adv[%lu], bid_type[%u], ocpm_level[%u]",
                            (*it)->idea_id, (*it)->bid_type, (*it)->ocpm_level);
                }
            }
            try {
                ReqProcessQueryCtx* req_process_q_ctx =
                    dynamic_cast<ReqProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, ReqProcessModule));
                CHECK_STAT((req_process_q_ctx != NULL), im::remix::REMIX_ERROR, "req_process_q_ctx is null");

                bsl::ResourcePool* p_resource_pool = req_process_q_ctx->get_p_resource_pool();
                bsl::var::GBKJsonDeserializer jd(*p_resource_pool);
                bsl::var::IVar& json_dict = jd.deserialize((*it)->mt_newstyle);
                //add cpv rcv url
                if ((*it)->bid_type == CPV_BID_TYPE) {
                    json_dict["cpv_rcv_url"] =
                        p_resource_pool->create<bsl::var::String>((*it)->cpv_rcv_url.c_str());
                    CDEBUG_LOG("adv[%lu] mt_id[%d] pack newstyle cpv_rcv_url[%s]",
                            (*it)->idea_id, (*it)->mt_id, (*it)->cpv_rcv_url.c_str());
                } else {
                    // add cpm rcv url
                    json_dict["cpm_rcv_url"] =
                        p_resource_pool->create<bsl::var::String>((*it)->cpm_rcv_url.c_str());
                    CDEBUG_LOG("adv[%lu] mt_id[%d] pack newstyle cpm_rcv_url[%s]",
                            (*it)->idea_id, (*it)->mt_id, (*it)->cpm_rcv_url.c_str());
                }
                bsl::AutoBuffer* p_buf = TD(q_ctx).p_auto_buf;
                p_buf->clear();
                bsl::var::JsonSerializer js;
                js.set_input_encoding(bsl::var::JsonSerializer::GBK); 
                js.serialize(json_dict, *p_buf);
                snprintf((*it)->mt_newstyle, sizeof((*it)->mt_newstyle), "%s", p_buf->c_str());
                CDEBUG_LOG("adv[%lu] mt_id[%d] pack newstyle[%s]",
                        (*it)->idea_id, (*it)->mt_id, (*it)->mt_newstyle);
            } AS_EXCEPT_CATCH(im::remix::REMIX_ERROR)
        }
    }
    return im::remix::REMIX_GO_ON;
}

extern int cibao_general_wildcard_replace(
        im::remix::QueryContext *q_ctx,
        advt_data_t& adv_data,
        std::string& ori_title,
        std::string& show_title);

// 选项卡样式物料处理
int PostProcessModule::handle_options_card_mt(
        im::remix::Environment *env, im::remix::QueryContext *q_ctx) {
    CHECK_WARNING_RETURN(env != NULL && q_ctx != NULL);
    MriLatencyTracer mri_tracer(&MRI_HANDLE_OPTIONS_CARD_MT);
    ThreadData& td = TD(q_ctx);
    src_res_t& src_res = td.src_adv_res;
    try {
        for (size_t src_idx = 0; src_idx < src_res.src_res_num; ++src_idx) {
            src_adv_t& src_info = src_res.src_info[src_idx];
            adv_list_t& show_advlist = src_info.src_advlist;
            adv_list_t::iterator it = show_advlist.begin();
            for (; it != show_advlist.end(); ++it) {
                advt_data_t& adv_data = *(*it); 
                //解json
                bsl::ResourcePool* p_resource_pool = REQ_RP(q_ctx);
                bsl::var::GBKJsonDeserializer jd(*p_resource_pool);
                bsl::var::IVar& json_dict = jd.deserialize(adv_data.mt_json);
                // 如果options字段不存在 说明没有命中样式
                if (json_dict["options"].is_null()) {
                    continue;
                }
                //遍历options
                for (size_t opt_idx = 0; opt_idx < json_dict["options"].size(); opt_idx++) {
                    //1 title
                    if (!json_dict["options"][opt_idx]["title"].is_null() 
                            && json_dict["options"][opt_idx]["title"].c_str_len()) {
                        std::string ori_title = json_dict["options"][opt_idx]["title"].c_str();
                        std::string show_title;
                        cibao_general_wildcard_replace(q_ctx, adv_data, ori_title, show_title);
                        json_dict["options"][opt_idx]["title"] =  p_resource_pool->create<bsl::var::String>(show_title.c_str());
                        CDEBUG_LOG("options card mt adv[%lu] from ori_title[%s] to show_title[%s]",
                                adv_data.idea_id, ori_title.c_str(), json_dict["options"][opt_idx]["title"].c_str()); 
                    }
                    //2 na_url 
                    if (!json_dict["options"][opt_idx]["na_url"].is_null()
                            && json_dict["options"][opt_idx]["na_url"].c_str_len()) {
                        std::string ori_na_url = json_dict["options"][opt_idx]["na_url"].c_str();
                        char show_na_url[MAX_ADV_URL_LEN] = {0};
                        snprintf(show_na_url, MAX_ADV_URL_LEN, "%s", ori_na_url.c_str());
                        replace_adv_wildcard_url_with_map(q_ctx, adv_data, show_na_url);
                        json_dict["options"][opt_idx]["na_url"] =  p_resource_pool->create<bsl::var::String>(show_na_url);
                        CDEBUG_LOG("options card mt adv[%lu] from ori_na_url[%s] to show_na_url[%s]",
                                adv_data.idea_id, ori_na_url.c_str(), json_dict["options"][opt_idx]["na_url"].c_str()); 
                    }

                    //3 url wildcards  replace
                    if (!json_dict["options"][opt_idx]["url"].is_null()
                            && json_dict["options"][opt_idx]["url"].c_str_len()) { 
                        std::string ori_url = json_dict["options"][opt_idx]["url"].c_str();
                        char show_url[MAX_ADV_URL_LEN] = {0};
                        snprintf(show_url, MAX_ADV_URL_LEN, "%s", ori_url.c_str());
                        replace_adv_wildcard_url_with_map(q_ctx, adv_data, show_url);
                        json_dict["options"][opt_idx]["url"] =  p_resource_pool->create<bsl::var::String>(show_url);
                        CDEBUG_LOG("options card mt adv[%lu] from ori_url[%s] to show_url[%s]",
                                adv_data.idea_id, ori_url.c_str(), json_dict["options"][opt_idx]["url"].c_str());         
                    }
                    //4 rcv_url
                    rcv_url_buf_t general_url_buf;
                    std::string general_rcv_url;
                    // url_head
                    //TODO:后续计费串收敛到只用wise_url_head一处配置
                    std::string url_head = (std::string)(PD()->global_params_conf->cpv_rcv_url_head().c_str());
                    if (adv_data.bid_type == CPM_BID_TYPE) {//如果有需要改成cpm的
                        url_head = (std::string)(PD()->global_params_conf->cpm_rcv_url_head().c_str());
                    }
                    // k域增加选项卡的位序 第一位总数 第二位顺序
                    bsl::string ext_k_field;
                    ext_k_field.appendf("opc=%d%d%c", json_dict["options"].size(), opt_idx + 1, ASPLOG_KFIELD_SEPERATOR);
                    // build rcv_url
                    if (g_switches_on(enable_rcv_pass_through)) {
                        rcv_url_name_t url_name("rcv_url", adv_data.mt_id, opt_idx);
                        build_general_rcv_url(q_ctx, adv_data, general_url_buf, url_head, 
                        json_dict["options"][opt_idx]["url"].c_str(), ext_k_field, adv_data.bid_type, general_rcv_url, url_name);
                    } else {
                        build_general_rcv_url_internal(q_ctx, adv_data, general_url_buf, url_head, 
                        json_dict["options"][opt_idx]["url"].c_str(), ext_k_field, adv_data.bid_type, general_rcv_url);
                    }
                    
                    //写回到json
                    json_dict["options"][opt_idx]["rcv_url"] =  p_resource_pool->create<bsl::var::String>(general_rcv_url.c_str());
                    CDEBUG_LOG("options card mt adv[%lu] rcv_url[%s]", adv_data.idea_id, json_dict["options"][opt_idx]["rcv_url"].c_str());         
                    
                }
                //4 打包json
                bsl::AutoBuffer* p_buf = TD(q_ctx).p_auto_buf;
                p_buf->clear();
                bsl::var::JsonSerializer js;
                js.set_input_encoding(bsl::var::JsonSerializer::GBK); 
                js.serialize(json_dict, *p_buf);
                snprintf(adv_data.mt_json, sizeof(adv_data.mt_json), "%s", p_buf->c_str());
                
            }
        }
    } AS_EXCEPT_CATCH(im::remix::REMIX_ERROR)
    return 0;
}
im::remix::remix_ret_t PostProcessModule::pack_form_rcv_url(
        im::remix::Environment *env, im::remix::QueryContext *q_ctx) {
    CHECK_WARNING_RETURN_REMIX(NULL != env && NULL != q_ctx);
    MriLatencyTracer mri_tracer(&MRI_PACK_FORM_RCV_URL);
    ThreadData& td = TD(q_ctx);
    src_res_t& src_res = td.src_adv_res;
    for (size_t src_idx = 0; src_idx < src_res.src_res_num; ++src_idx) {
        src_adv_t& src_info = src_res.src_info[src_idx];
        adv_list_t& show_advlist = src_info.src_advlist;
        adv_list_t::iterator it = show_advlist.begin();
        for (; it != show_advlist.end(); ++it) {
            create_form_prepose_rcv_url_show(q_ctx, *it);
        }
    }
    return im::remix::REMIX_GO_ON;
}

im::remix::remix_ret_t PostProcessModule::pack_video_target_rcv_url(
        im::remix::Environment *env, im::remix::QueryContext *q_ctx) {
    CHECK_WARNING_RETURN_REMIX(NULL != env && NULL != q_ctx);
    MriLatencyTracer mri_tracer(&MRI_PACK_VIDEO_TARGET_RCV_URL);
    ThreadData& td = TD(q_ctx);
    src_res_t& src_res = td.src_adv_res;
    try {
        ReqProcessQueryCtx* req_process_q_ctx =
            dynamic_cast<ReqProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, ReqProcessModule));
        CHECK_STAT((req_process_q_ctx != NULL), im::remix::REMIX_ERROR, "req_process_q_ctx is null");
        bsl::ResourcePool* p_resource_pool = req_process_q_ctx->get_p_resource_pool();
        bsl::var::GBKJsonDeserializer jd(*p_resource_pool);
        bsl::var::GBKJsonDeserializer new_jd(*p_resource_pool);
        for (size_t src_idx = 0; src_idx < src_res.src_res_num; ++src_idx) {
            src_adv_t& src_info = src_res.src_info[src_idx];
            adv_list_t& show_advlist = src_info.src_advlist;
            adv_list_t::iterator it = show_advlist.begin();
            for (; it != show_advlist.end(); ++it) {
                advt_data_t* adv_data = *it;
                bsl::var::IVar& json_dict = jd.deserialize(adv_data->mt_json);
                if (json_dict["video_target_rcv_url"].is_null()) {
                    continue;
                }
                bsl::var::IVar& new_json_dict = new_jd.deserialize(adv_data->mt_newstyle);
                bsl::string idea_name("");
                idea_name.appendf("idea%u", adv_data->mt_id);
                if (new_json_dict[idea_name.c_str()].is_null()) {
                    continue;
                }
                rcv_url_buf_t general_url_buf;
                //TODO:后续计费串收敛到只用wise_url_head一处配置
                std::string video_target_rcv_url_head = PD()->global_params_conf->video_target_rcv_url_head();
                std::string general_rcv_url;
                char tmp_url[MAX_ADV_URL_LEN] = {0};
                if (0 < snprintf(tmp_url, MAX_ADV_URL_LEN, "%s", json_dict["video_target_rcv_url"].c_str())) {
                    // 和主计费串保持逻辑一致，进行通配符替换 添加移动营销页参数等
                    // 通配符替换 添加移动营销页参数移到style_process中
                    if (!adv_data->is_video_rcv_url_replaced) {
                        replace_adv_wildcard_url_with_map(q_ctx, *adv_data, tmp_url);
                        add_params_to_landingpage_url(q_ctx, adv_data, tmp_url);
                        CDEBUG_LOG("video_target_rcv_url[%s] after wildcard and add_params[%s]",
                                json_dict["video_target_rcv_url"].c_str(), tmp_url);
                    }

                    if(g_switches_on(enable_rcv_pass_through)) {
                        rcv_url_name_t url_name("video_target_rcv_url", adv_data->mt_id);
                        build_general_rcv_url(q_ctx, *adv_data, general_url_buf, video_target_rcv_url_head,
                            tmp_url, "", RCV_CPM_CLICK, general_rcv_url, url_name);
                    } else {
                        build_general_rcv_url_internal(q_ctx, *adv_data, general_url_buf, video_target_rcv_url_head,
                            tmp_url, "", RCV_CPM_CLICK, general_rcv_url);
                    }  
                }
                CDEBUG_LOG("add video_target_rcv_url[%s] for idea_id[%lu], mt[%u], target_url[%s]",
                        general_rcv_url.c_str(), adv_data->idea_id, adv_data->mt_id, json_dict["video_target_rcv_url"].c_str());
                new_json_dict[idea_name.c_str()]["video_target_rcv_url"] = p_resource_pool->create<bsl::var::String>(general_rcv_url.c_str());
                bsl::AutoBuffer* p_buf = TD(q_ctx).p_auto_buf;
                p_buf->clear();
                bsl::var::JsonSerializer new_js;
                new_js.set_input_encoding(bsl::var::JsonSerializer::GBK); 
                new_js.serialize(new_json_dict, *p_buf);
                snprintf(adv_data->mt_newstyle, sizeof(adv_data->mt_newstyle), "%s", p_buf->c_str());
            }
        }
    } AS_EXCEPT_CATCH(im::remix::REMIX_ERROR)
    return im::remix::REMIX_GO_ON;
}

char CALL_TO_ACTION_BUTTON_NAME_FIX_DICT[] = "call_to_action_button_name_fix_dict";
char BES_USER_MT_URL_DICT[] = "bes_user_mt_url_dict";
char BES_QUICK_APP_USER_DICT[] = "bes_quick_app_user_dict";
char BES_TU_MT_SHOW_PROB_DICT[] = "bes_tu_mt_show_prob_dict";
int PostProcessModule::pack_newstyle_json(
        im::remix::Environment *env, im::remix::QueryContext *q_ctx) {
    CHECK_WARNING_RETURN(NULL != env && NULL != q_ctx);

    MriLatencyTracer mri_tracer(&MRI_PACK_NEWSTYLE_JSON);
    ThreadData& td = TD(q_ctx);
    src_res_t& src_res = td.src_adv_res;
    aspreq_data_t& aspreq_data = td.aspreq_data;
    const char* tu = aspreq_data.chargelog[0].tu;

    bool mt_need_show = true;
    if (g_switches_on(enable_mt_show_proba)) {
        uint32_t rand_num = (std::rand()) % 100; 
        if (FLAGS_bda_test) {
            rand_num = 50;
        }
        CDEBUG_LOG("tu[%s] use rand_num[%d] check enable_mt_show_proba", tu, rand_num);
    
        const feed::feedas::new_dict::z::BesTuMtShowProbDict::V* show_ptr = NULL;
        if ((show_ptr = BesTuMtShowProbDict::seek(tu)) != NULL) {
            uint32_t show_prob = show_ptr->prob();
            if (show_prob <= rand_num) {
                mt_need_show = false;
            }
            CDEBUG_LOG("tu[%s] show_prob[%d] rand_num[%d] set mt_need_show[%d]", 
                    tu, show_prob, rand_num, mt_need_show);
        }
    }

    for (size_t src_idx = 0; src_idx < src_res.src_res_num; ++src_idx) {
        src_adv_t& src_info = src_res.src_info[src_idx];
        adv_list_t& show_advlist = src_info.src_advlist;
        adv_list_t::iterator it = show_advlist.begin();
        bool is_live_advtag = false;
        const std::string& live_advtag_whitelist_srcids = PD()->global_params_conf->live_advtag_whitelist_srcids();
        if (is_src_in_config(live_advtag_whitelist_srcids, src_info.src_id)){
            is_live_advtag = true;
        }
        for (; it != show_advlist.end(); ++it) {
            try {
                ReqProcessQueryCtx* req_process_q_ctx =
                    dynamic_cast<ReqProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, ReqProcessModule));
                CHECK_STAT((req_process_q_ctx != NULL), -1, "req_process_q_ctx is null");

                bsl::ResourcePool* p_resource_pool = req_process_q_ctx->get_p_resource_pool();
                bsl::var::Dict& pack_dict = p_resource_pool->create<bsl::var::Dict>();

                // mts
                bsl::var::Array& mts_array = p_resource_pool->create<bsl::var::Array>();
                mts_array.clear();
                mts_array[mts_array.size()] = p_resource_pool->create<bsl::var::Int32>((*it)->mt_id);

                // version
                pack_dict["version"] = p_resource_pool->create<bsl::var::Int32>(FEEDAS_JSON_PACK_VERSION);
                
                // rule
                char name_buf[PATH_SIZE];
                snprintf(name_buf, PATH_SIZE, "rule%u", (*it)->mt_id);
                char value_buf[PATH_SIZE];
                snprintf(value_buf, PATH_SIZE, "%s", "{\"links\":[]}");
                bsl::var::GBKJsonDeserializer value_rule(*p_resource_pool);
                bsl::var::IVar& rule_ivar = value_rule.deserialize(value_buf);
                pack_dict[name_buf] = rule_ivar;

                // idea
                snprintf(name_buf, PATH_SIZE, "idea%u", (*it)->mt_id);
                bsl::var::GBKJsonDeserializer value_idea(*p_resource_pool);
                bsl::var::IVar& idea_ivar = value_idea.deserialize((*it)->mt_json);
               
                // novel_force_ad 
                const std::string& novel_ue_independent_srcids = PD()->global_params_conf->novel_ue_independent_srcids();
                if (g_switches_on(enable_novel_force_ad) && is_src_in_config(novel_ue_independent_srcids, src_info.src_id)) {
                    const uint32_t force_skip_time = PD()->global_params_conf->force_skip_time();
                    idea_ivar["force_skip_time"] = 
                            p_resource_pool->create<bsl::var::Int32>(force_skip_time);
                    CDEBUG_LOG("set novel force_skip_time[%u]", force_skip_time);
                    const uint32_t max_force_num = PD()->global_params_conf->max_force_num();
                    uint32_t force_time_interval = PD()->global_params_conf->force_time_interval();
                    if (g_switches_on(enable_force_ad_dynamic_interval)) {
                        force_time_interval = (*it)->novel_adv_page_interval;
                        CDEBUG_LOG("set dynamic novel force_time_interval[%u]", force_time_interval);
                    } else {
                        CDEBUG_LOG("set global novel force_time_interval[%u]", force_time_interval);
                    }
                    if (g_switches_on(enable_add_novel_interval_to_asp)) {
                        (*it)->novel_force_time_interval = force_time_interval;
                        CDEBUG_LOG("set novel_force_time_interval[%u]", (*it)->novel_force_time_interval);
                    }
                    idea_ivar["max_force_num"] = 
                            p_resource_pool->create<bsl::var::Int32>(max_force_num);
                    idea_ivar["force_time_interval"] = 
                            p_resource_pool->create<bsl::var::Int32>(force_time_interval);
                    CDEBUG_LOG("set novel max_force_num[%u] force_time_interval[%u]", max_force_num, force_time_interval);
                }
    
                //贴吧
                if (g_switches_on(process_idea_exp) && (*it)->is_cpv_mode) {
                    idea_ivar["charge_style"] = p_resource_pool->create<bsl::var::String>("cpv");
                    CDEBUG_LOG("charge style cpv for idea [%lu]", (*it)->idea_id);
                }
                //手百cpv实验
                if ((*it)->bid_type == CPV_BID_TYPE) {
                    idea_ivar["charge_style"] = p_resource_pool->create<bsl::var::String>("cpv");
                    CDEBUG_LOG("charge style cpv 2 for idea [%lu]", (*it)->idea_id);
                }
                if (g_switches_on(enable_liveroom_to_new_style) && 
                        (*it)->is_liveroom_to_new_style){
                    if (is_live_advtag){
                        if (g_switches_on(enable_advtag_whitelist)){
                            if (live_adtag_white(q_ctx, idea_ivar, p_resource_pool, *(*it)) < 0){
                                idea_ivar["advtag"] = p_resource_pool->create<bsl::var::Int32>(0);
                            }
                        } else {
                            idea_ivar["advtag"] = p_resource_pool->create<bsl::var::Int32>(0);
                        }
                    }
                }
                if (g_switches_on(enable_liveroom_style) && !(g_switches_on(enable_liveroom_to_new_style) && 
                        (*it)->is_liveroom_to_new_style)) {
                    char trans_buf[LIVEROOM_MAX_LEN] = {0};
                    char trans_value[LIVEROOM_MAX_LEN] = {0};
                    auto utf2gbk = [&trans_buf, &trans_value](const std::string& str) {
                        trans_buf[0] = 0;
                        trans_value[0] = 0;
                        int ret = snprintf(trans_value, sizeof(trans_value), "%s", 
                                str.data());
                        if (ret <= 0 || ret >= sizeof(trans_value)) {
                            CDEBUG_LOG("liveroom. utf2gbk. invalid title[%s]. ",
                                    str.data());
                        } else {
                            TRANS_STR_TO_GBK(trans_buf, trans_value);
                        }
                        CDEBUG_LOG("liveroom. utf2gbk. title[%s][%s]. ", 
                                trans_value, str.data());
                    };
                    if ((*it)->is_live_room_ad) {
                        LiveRoom& room = (*it)->live_room.room_pb;
                        std::string roomid = std::to_string(room.live_room_id());
                        idea_ivar["vid"] = 
                                    p_resource_pool->create<bsl::var::String>(room.live_nid_id().c_str());
                        idea_ivar["mix_live_type"] = 
                                    p_resource_pool->create<bsl::var::Int32>(room.live_type());
                        idea_ivar["room_id"] = 
                                    p_resource_pool->create<bsl::var::String>(roomid.data());
                        idea_ivar["live_status"] = 
                                    p_resource_pool->create<bsl::var::Int32>(room.live_status());
                        idea_ivar["cover_src"] = 
                                    p_resource_pool->create<bsl::var::String>(room.live_cover_high().c_str());
                        idea_ivar["cover_high"] = 
                                    p_resource_pool->create<bsl::var::String>(room.live_cover_high().c_str());
                        idea_ivar["live_cover_169"] = 
                                    p_resource_pool->create<bsl::var::String>(room.live_cover_high().c_str());
                        idea_ivar["appid"] = 
                                    p_resource_pool->create<bsl::var::String>(room.author_third_id().c_str());
                        utf2gbk(room.author_display_name());
                        idea_ivar["author"] = 
                                    p_resource_pool->create<bsl::var::String>(trans_value);
                        idea_ivar["author_icon"] = 
                                    p_resource_pool->create<bsl::var::String>(room.author_icon().c_str());
                        utf2gbk(room.author_sign());
                        idea_ivar["author_desc"] = 
                                    p_resource_pool->create<bsl::var::String>(trans_value);
                        idea_ivar["online_num"] = 
                                    p_resource_pool->create<bsl::var::Int32>(room.live_room_watch_num());
                        if (is_live_advtag){
                            idea_ivar["poster"] = p_resource_pool->create<bsl::var::String>(room.live_cover_high().c_str());
                            idea_ivar["duration"] = p_resource_pool->create<bsl::var::Int32>(0);
                            if (g_switches_on(enable_advtag_whitelist)){
                                if (live_adtag_white(q_ctx, idea_ivar, p_resource_pool, *(*it)) < 0){
                                    idea_ivar["advtag"] = p_resource_pool->create<bsl::var::Int32>(0);
                                }
                            } else {
                                idea_ivar["advtag"] = p_resource_pool->create<bsl::var::Int32>(0);
                            }
                        }
                        char value_buf[PATH_SIZE];
                        snprintf(value_buf, PATH_SIZE, "%s", "{}");
                        bsl::var::GBKJsonDeserializer value_rule(*p_resource_pool);
                        bsl::var::IVar& rule_ivar = value_rule.deserialize(value_buf);
                        if (room.has_live_rtmp() && room.live_rtmp().size() >= 5) {
                            rule_ivar["rtmpUrl"] = p_resource_pool->create<bsl::var::String>(room.live_rtmp().c_str());
                        }
                        if (room.has_live_flv() && room.live_flv().size() >= 5) {
                            rule_ivar["flvUrl"] = p_resource_pool->create<bsl::var::String>(room.live_flv().c_str());
                        }

                        if (room.has_live_hls() && room.live_hls().size() >= 5) {
                            rule_ivar["hlsUrl"] = p_resource_pool->create<bsl::var::String>(room.live_hls().c_str());;
                        }
                        idea_ivar["session_info"] = rule_ivar;

                        idea_ivar["fansCnt"] = 
                                    p_resource_pool->create<bsl::var::Int32>(0);
                        idea_ivar["is_subscribe"] =
                                    p_resource_pool->create<bsl::var::Int32>(0);
                        idea_ivar["screen_direction"] = 
                                    p_resource_pool->create<bsl::var::Int32>(room.live_screen());
                        idea_ivar["video_display_type_ziduan"] = 
                                    p_resource_pool->create<bsl::var::String>("");
                        idea_ivar["video_display_type_colour"] = 
                                    p_resource_pool->create<bsl::var::String>("");
                        idea_ivar["playcntText"] = 
                                    p_resource_pool->create<bsl::var::Int32>(room.live_room_watch_num());
                        idea_ivar["live_location"] = 
                                    p_resource_pool->create<bsl::var::String>(room.live_location().c_str());
                        utf2gbk(room.live_tag());
                        idea_ivar["live_category"] = 
                                    p_resource_pool->create<bsl::var::String>(trans_value);
                        idea_ivar["live_tag_icon"] = p_resource_pool->create<bsl::var::String>("");
                        CDEBUG_LOG("set_liveroom_style. room[%s]. ", room.ShortDebugString().data());
                    }
                }
                
                if (g_switches_on(set_webp_video_material) && (*it)->is_novel_webp_ad) {
                    idea_ivar["player_webp_url"] = p_resource_pool->create<bsl::var::String>((*it)->player_webp_url.c_str());
                    idea_ivar["poster_webp_url"] = p_resource_pool->create<bsl::var::String>((*it)->poster_webp_url.c_str());
                    CDEBUG_LOG("ad[%lu] add webp_url to mt_newstyle success.", (*it)->idea_id);
                }

                // 电商双十一依据 user_id, 广告样式拉取物料 url
                if (g_switches_on(enable_user_mt_url)) {
                    const char* RVIDEO = "rvideo_flig_card";
                    const char* INSERT= "insert_screen_atmosphere_image";
                    const char* SPLASH = "splash_atmosphere";
                    const feed::feedas::new_dict::z::BesUserMtUrlDict::V* url_list_ptr = NULL;

                    if ((url_list_ptr = BesUserMtUrlDict::seek((*it)->user_id, RVIDEO)) != NULL) {
                        int url_size = url_list_ptr->url_list_size();
                        CDEBUG_LOG("user_id[%lu] rvideo_flig_card_url_list size[%d]", (*it)->user_id, url_size);
                        bsl::var::Array& url_array = p_resource_pool->create<bsl::var::Array>();
                        url_array.clear();
                        for (int i = 0; i < url_size; ++i) {
                            CDEBUG_LOG("user_id[%lu] rvideo_flig_card_url:[%s]", (*it)->user_id, url_list_ptr->url_list(i).c_str());
                            url_array[url_array.size()] = p_resource_pool->create<bsl::var::String>(url_list_ptr->url_list(i).c_str());
                            idea_ivar[RVIDEO] = url_array;
                        }
                    } else if ((url_list_ptr = BesUserMtUrlDict::seek((*it)->user_id, INSERT)) != NULL) {
                        int url_size = url_list_ptr->url_list_size();
                        CDEBUG_LOG("user_id[%lu] insert_screen_atmosphere_image_url_list size[%d]", (*it)->user_id, url_size);
                        bsl::var::Array& url_array = p_resource_pool->create<bsl::var::Array>();
                        url_array.clear();
                        for (int i = 0; i < url_size; ++i) {
                            CDEBUG_LOG("user_id[%lu] insert_screen_atmosphere_image_url:[%s]", (*it)->user_id, url_list_ptr->url_list(i).c_str());
                            url_array[url_array.size()] = p_resource_pool->create<bsl::var::String>(url_list_ptr->url_list(i).c_str());
                            idea_ivar[INSERT] = url_array;
                        }
                    } else if ((url_list_ptr = BesUserMtUrlDict::seek((*it)->user_id, SPLASH)) != NULL) {
                        int url_size = url_list_ptr->url_list_size();
                        CDEBUG_LOG("user_id[%lu] splash_atmosphere_url_list size[%d]", (*it)->user_id, url_size);
                        bsl::var::Array& url_array = p_resource_pool->create<bsl::var::Array>();
                        url_array.clear();

                        if (g_switches_on(enable_user_mt_url_1)) {
                            if (url_size == 0) {
                                CDEBUG_LOG("user_id[%lu] splash_atmosphere_url_list size[%d]", (*it)->user_id, url_size);
                                idea_ivar[SPLASH] = url_array;
                                CDEBUG_LOG("user_id[%lu] splash_atmosphere_url:[]", (*it)->user_id);
                            }
                        }

                        for (int i = 0; i < url_size; ++i) {
                            CDEBUG_LOG("user_id[%lu] splash_atmosphere_url:[%s]", (*it)->user_id, url_list_ptr->url_list(i).c_str());
                            url_array[url_array.size()] = p_resource_pool->create<bsl::var::String>(url_list_ptr->url_list(i).c_str());
                            idea_ivar[SPLASH] = url_array;
                        }
                    } 
                }

                if (g_switches_on(enable_mt_xiu) && mt_need_show) {
                    const char* RVIDEO = "rvideo_flig_card";
                    const char* INSERT= "insert_screen_atmosphere_image";
                    const char* SPLASH = "splash_atmosphere";
                    const feed::feedas::new_dict::z::BesUserMtUrlDict::V* url_list_ptr = NULL;

                    if ((url_list_ptr = BesUserMtUrlDict::seek((*it)->user_id, RVIDEO)) != NULL) {
                        int url_size = url_list_ptr->url_list_size();
                        CDEBUG_LOG("user_id[%lu] rvideo_flig_card_url_list size[%d]", (*it)->user_id, url_size);
                        bsl::var::Array& url_array = p_resource_pool->create<bsl::var::Array>();
                        url_array.clear();

                        if (url_size == 0) {
                            CDEBUG_LOG("user_id[%lu] rvideo_flig_card_url_list size[%d]", (*it)->user_id, url_size);
                            idea_ivar[RVIDEO] = url_array;
                            CDEBUG_LOG("user_id[%lu] rvideo_flig_card_url_list:[]", (*it)->user_id);
                        }

                        for (int i = 0; i < url_size; ++i) {
                            CDEBUG_LOG("user_id[%lu] rvideo_flig_card_url:[%s]", (*it)->user_id, url_list_ptr->url_list(i).c_str());
                            url_array[url_array.size()] = p_resource_pool->create<bsl::var::String>(url_list_ptr->url_list(i).c_str());
                            idea_ivar[RVIDEO] = url_array;
                        }
                    } 

                    if ((url_list_ptr = BesUserMtUrlDict::seek((*it)->user_id, INSERT)) != NULL) {
                        int url_size = url_list_ptr->url_list_size();
                        CDEBUG_LOG("user_id[%lu] insert_screen_atmosphere_image_url_list size[%d]", (*it)->user_id, url_size);
                        bsl::var::Array& url_array = p_resource_pool->create<bsl::var::Array>();
                        url_array.clear();

                        if (url_size == 0) {
                            CDEBUG_LOG("user_id[%lu] insert_screen_atmosphere_image_url_list size[%d]", (*it)->user_id, url_size);
                            idea_ivar[INSERT] = url_array;
                            CDEBUG_LOG("user_id[%lu] insert_screen_atmosphere_image_url_list:[]", (*it)->user_id);
                        }

                        for (int i = 0; i < url_size; ++i) {
                            CDEBUG_LOG("user_id[%lu] insert_screen_atmosphere_image_url:[%s]", (*it)->user_id, url_list_ptr->url_list(i).c_str());
                            url_array[url_array.size()] = p_resource_pool->create<bsl::var::String>(url_list_ptr->url_list(i).c_str());
                            idea_ivar[INSERT] = url_array;
                        }
                    } 

                    if ((url_list_ptr = BesUserMtUrlDict::seek((*it)->user_id, SPLASH)) != NULL) {
                        int url_size = url_list_ptr->url_list_size();
                        CDEBUG_LOG("user_id[%lu] splash_atmosphere_url_list size[%d]", (*it)->user_id, url_size);
                        bsl::var::Array& url_array = p_resource_pool->create<bsl::var::Array>();
                        url_array.clear();

                        if (url_size == 0) {
                            CDEBUG_LOG("user_id[%lu] splash_atmosphere_url_list size[%d]", (*it)->user_id, url_size);
                            idea_ivar[SPLASH] = url_array;
                            CDEBUG_LOG("user_id[%lu] splash_atmosphere_url:[]", (*it)->user_id);
                        }

                        for (int i = 0; i < url_size; ++i) {
                            CDEBUG_LOG("user_id[%lu] splash_atmosphere_url:[%s]", (*it)->user_id, url_list_ptr->url_list(i).c_str());
                            url_array[url_array.size()] = p_resource_pool->create<bsl::var::String>(url_list_ptr->url_list(i).c_str());
                            idea_ivar[SPLASH] = url_array;
                        }
                    } 
                } 

                // 快应用回传dp_type
                if (g_switches_on(enable_quick_app_dp_type)) {
                    std::tuple<uint32_t, uint32_t> keys[] = {
                        {USER_DIM, (*it)->user_id},
                        {PLAN_DIM, (*it)->plan_id},
                        {UNIT_DIM, (*it)->unit_id},
                    };

                    if (BesQuickAppUserDict::seek_any(keys, [&](const auto* item) {
                            return true;
                        })
                    ) {
                        idea_ivar["dp_type"] = p_resource_pool->create<bsl::var::Int32>(DP_TYPE_QUICK_APP);
                        CDEBUG_LOG("quick app: userid[%u] planid[%u] unitid[%u] dp_type[%u]",
                                        (*it)->user_id, (*it)->plan_id, (*it)->unit_id, DP_TYPE_QUICK_APP);
                    }
                }

                pack_dict[name_buf] = idea_ivar;

                // bes cta 字段
                if (g_switches_on(enable_cta_button_name_to_asp_fix)) {
                    pack_dict[name_buf]["ctaButtonName"] = p_resource_pool->create<bsl::var::String>((*it)->dynamic_stepback_features.c_str());
                    CDEBUG_LOG("adv[%lu] fix cta button name[%s].", (*it)->idea_id, pack_dict[name_buf]["ctaButtonName"].c_str());
                }

                // add adrest newstyle
                bool add_wechat_field = false;
                std::vector<adrest_newstyle_info_t>::iterator newstyle_item =
                    (*it)->adrest_newstyle_list.begin();
                for (; newstyle_item != (*it)->adrest_newstyle_list.end(); newstyle_item++) {
                    if (newstyle_item->is_filtered) {
                        CDEBUG_LOG("adv[%lu] newstyle_item[%u] is deleted", (*it)->idea_id, newstyle_item->newstyle_id);
                        continue;
                    }

                    // bes应下游需求将newstyle_json包装进基础样式mt_json
                    snprintf(name_buf, PATH_SIZE, "idea%u", (*it)->mt_id);
                    bsl::var::IVar& newstyle_idea_ivar = value_idea.deserialize(newstyle_item->mt_json.c_str());
                    if (g_switches_on(enable_bes_call_to_action) && newstyle_item->newstyle_id == CALL_TO_ACTION_STYLENO) {
                        pack_dict[name_buf]["ctaAnchorUrl"] = p_resource_pool->create<bsl::var::String>(newstyle_idea_ivar["anchorUrl"].c_str());
                        pack_dict[name_buf]["ctaButtonName"] = p_resource_pool->create<bsl::var::String>(newstyle_idea_ivar["buttonName"].c_str());
                        pack_dict[name_buf]["ctaButtonRcvUrl"] = p_resource_pool->create<bsl::var::String>(newstyle_idea_ivar["buttonRcvUrl"].c_str());
                        pack_dict[name_buf]["ctaDesc"] = p_resource_pool->create<bsl::var::String>(newstyle_idea_ivar["desc"].c_str());
                        CDEBUG_LOG("adv[%lu] newstyle[%u] add newstyle_mt_json to mt_json", (*it)->idea_id, newstyle_item->newstyle_id);
                    }

                    if (g_switches_on(enable_fix_call_to_action_button)) {
                        uint32_t cmatch = td.aspreq_data.cmatch[0];
                        const feed::feedas::new_dict::z::CallToActionButtonNameFixDict::V* res_ptr = NULL;
                        if ((res_ptr = CallToActionButtonNameFixDict::seek((*it)->entity_id_new, (*it)->user_id, cmatch)) != NULL) {
                            CDEBUG_LOG("entity[%llu] user_id[%lu] cmatch[%lu] need fix button name", 
                                                                        (*it)->entity_id_new, (*it)->user_id, cmatch);
                        } else if ((res_ptr = CallToActionButtonNameFixDict::seek((*it)->entity_id_new, (*it)->user_id, 0)) != NULL) {
                            CDEBUG_LOG("entity[%llu] user_id[%lu] need fix button name", (*it)->entity_id_new, (*it)->user_id);
                        } else if ((res_ptr = CallToActionButtonNameFixDict::seek((*it)->entity_id_new, 0, cmatch)) != NULL) {
                            CDEBUG_LOG("entity[%llu] cmatch[%lu] need fix button name", (*it)->entity_id_new, cmatch);
                        } else if ((res_ptr = CallToActionButtonNameFixDict::seek((*it)->entity_id_new, 0, 0)) != NULL) {
                            CDEBUG_LOG("entity[%llu] need fix button name", (*it)->entity_id_new);
                        }
                        if (res_ptr) {
                            pack_dict[name_buf]["ctaButtonName"] = p_resource_pool->create<bsl::var::String>(res_ptr->content().c_str());
                            if(g_switches_on(enable_cta_button_name_to_asp)) {
                                (*it)->dynamic_stepback_features = pack_dict[name_buf]["ctaButtonName"].c_str();
                                CDEBUG_LOG("adv[%lu] set asplog cta_button_name=dynamic_stepback_features[%s].", (*it)->idea_id, (*it)->dynamic_stepback_features.c_str());
                            }
                            CDEBUG_LOG("adv[%lu] entity[%llu] user_id[%lu] cmatch[%lu] fix buttonname[%s]", 
                                (*it)->idea_id, (*it)->entity_id_new, (*it)->user_id, cmatch, pack_dict[name_buf]["ctaButtonName"].c_str());
                        } else {
                            CDEBUG_LOG("adv[%lu] miss call_to_action_button_name dict, use adrest cta style.", (*it)->idea_id);
                        }
                    }
                    
                    // call wechat miniprogram
                    if (g_switches_on(support_wechat_miniapp) 
                        && MINIPROG_GAME_FRONT_CARD == newstyle_item->newstyle_id 
                        && (WECHAT_PARSE_SUCCESS & td.aspreq_data.media_support_ability) > 0) {
                        pack_dict[name_buf]["wechatMiniprogramId"] = 
                            p_resource_pool->create<bsl::var::String>(newstyle_idea_ivar["wechatMiniprogramId"].c_str());
                        pack_dict[name_buf]["wechatPagePath"] = 
                            p_resource_pool->create<bsl::var::String>(newstyle_idea_ivar["wechatPagePath"].c_str());
                        pack_dict[name_buf]["wechatVersionType"] = 
                            p_resource_pool->create<bsl::var::Int32>(newstyle_idea_ivar["wechatVersionType"].to_int32());
                        
                        CDEBUG_LOG("adv[%lu] newstyle[%u] add wechatid, wechatpagepath, wechatversion to mt_json", 
                                            (*it)->idea_id, newstyle_item->newstyle_id);
                        
                        if (g_switches_on(general_wechat_miniapp)) {
                            add_wechat_field = true;
                            CDEBUG_LOG("userid[%u] already add wechat field", (*it)->user_id);
                        }

                        if (g_switches_on(enable_wechat_dp_type)) {
                            pack_dict[name_buf]["dp_type"] = 
                                p_resource_pool->create<bsl::var::Int32>(newstyle_idea_ivar["dp_type"].to_int32());
                            CDEBUG_LOG("wechat mini app: adv[%lu] newstyle[%u] add dp_type[%u] to mt_json",
                                            (*it)->idea_id, newstyle_item->newstyle_id,
                                            newstyle_idea_ivar["dp_type"].to_int32());
                        }
                    } 

                    // mts
                    if (g_switches_on(enable_bes_single_mt)) {
                        CDEBUG_LOG("bes skip nst mt json");
                    } else {
                        mts_array[mts_array.size()] =
                            p_resource_pool->create<bsl::var::Int32>(newstyle_item->newstyle_id);
                    }

                    // rule
                    char name_buf[PATH_SIZE];
                    snprintf(name_buf, PATH_SIZE, "rule%u", newstyle_item->newstyle_id);
                    char value_buf[PATH_SIZE];
                    snprintf(value_buf, PATH_SIZE, "%s", "{\"links\":[]}");
                    bsl::var::GBKJsonDeserializer value_rule(*p_resource_pool);
                    bsl::var::IVar& rule_ivar = value_rule.deserialize(value_buf);
                    pack_dict[name_buf] = rule_ivar;

                    // idea
                    snprintf(name_buf, PATH_SIZE, "idea%u", newstyle_item->newstyle_id);
                    bsl::var::GBKJsonDeserializer value_idea(*p_resource_pool);
                    bsl::var::IVar& idea_ivar = value_idea.deserialize(newstyle_item->mt_json.c_str());
                    // 小程序mt在mt_json里append ext供百度统计使用
                    std::string extended_mts = PD()->global_params_conf->extended_mts();
                    if (is_src_in_config(extended_mts, newstyle_item->newstyle_id)) {
                        bsl::var::Dict & ext_dict =
                            p_resource_pool->create<bsl::var::Dict>();
                        char ext_buf[PATH_SIZE];
                        // 跟百度统计约定2:原生 1:搜索
                        snprintf(ext_buf, PATH_SIZE, "2_%s_%ld",
                                td.aspreq_data.search_id, (*it)->idea_id);
                        ext_dict["clkid"] =
                            p_resource_pool->create<bsl::var::String>(ext_buf);
                        idea_ivar["ext"] = ext_dict;
                    }
                    pack_dict[name_buf] = idea_ivar;
                    CDEBUG_LOG("adv[%lu] mt_id[%d] pack newstyle[%u] json_id[%lu]",
                            (*it)->idea_id, (*it)->mt_id, newstyle_item->newstyle_id,
                            newstyle_item->json_id);
                }

                if (g_switches_on(general_wechat_miniapp)) {
                    snprintf(name_buf, PATH_SIZE, "idea%u", (*it)->mt_id);
                    auto ptr = (*it)->wechat_field_append_ptr;
                    if (!add_wechat_field && ptr != nullptr) {
                        pack_dict[name_buf]["wechatMiniprogramId"] = 
                            p_resource_pool->create<bsl::var::String>(ptr->hostid().c_str());
                        if (g_switches_on(replace_wechat_path)) {
                            char tmp_url[MAX_ADV_URL_LEN] = {0};
                            if (0 < snprintf(tmp_url, sizeof(tmp_url), "%s", ptr->pagepath().c_str())) {
                                replace_adv_wildcard_url_with_map(q_ctx, **it, tmp_url);
                                pack_dict[name_buf]["wechatPagePath"] = 
                                    p_resource_pool->create<bsl::var::String>(tmp_url);
                                CDEBUG_LOG("replace wechat pagepath");
                            }
                        } else {
                            pack_dict[name_buf]["wechatPagePath"] = 
                                p_resource_pool->create<bsl::var::String>(ptr->pagepath().c_str());
                        }
                        pack_dict[name_buf]["wechatVersionType"] = 
                            p_resource_pool->create<bsl::var::Int32>(ptr->version());

                        if (g_switches_on(wechat_add_dp_type)) {
                            pack_dict[name_buf]["dp_type"] = 
                                p_resource_pool->create<bsl::var::Int32>(DP_TYPE_WECHAT_MINI_APP);
                            CDEBUG_LOG("wechat add dp_type");
                        }
                        // 增加wechat name字段
                        if (g_switches_on(add_wechat_name)){
                            pack_dict[name_buf]["wechatMiniprogramName"] = 
                                p_resource_pool->create<bsl::var::String>(ptr->name().c_str());;
                            CDEBUG_LOG("wechat add wechat_name");
                        }  
                        CDEBUG_LOG("userid[%u] add wechat field new", (*it)->user_id);
                    }
                }

                pack_dict["mts"] = mts_array;

                bsl::AutoBuffer* p_buf = TD(q_ctx).p_auto_buf;
                p_buf->clear();
                bsl::var::JsonSerializer js;
                if (g_switches_on(json_serialize_fix)) {
                    js.set_input_encoding(bsl::var::JsonSerializer::GBK);
                    CDEBUG_LOG("set json serializer gbk encoding");
                }
                js.serialize(pack_dict, *p_buf);
                snprintf((*it)->mt_newstyle, sizeof((*it)->mt_newstyle), "%s", p_buf->c_str());
                CDEBUG_LOG("adv[%lu] mt_id[%d] pack newstyle[%s]",
                        (*it)->idea_id, (*it)->mt_id, (*it)->mt_newstyle);
            
            } catch (const bsl::Exception &cre) {
                CWARNING_LOG("bsl except msg:%s", cre.what());
                CWARNING_LOG("bsl except stack:%s", cre.stack());
                snprintf((*it)->mt_newstyle, sizeof((*it)->mt_newstyle), "%s", "");
                return -1;
            } catch (const std::exception &cre) {
                CWARNING_LOG("std except msg:%s", cre.what());
                snprintf((*it)->mt_newstyle, sizeof((*it)->mt_newstyle), "%s", "");
                return -1;
            } catch (...) {
                CWARNING_LOG("other except");
                snprintf((*it)->mt_newstyle, sizeof((*it)->mt_newstyle), "%s", "");
                return -1;
            }

        }
    }
    return 0;
}

im::remix::remix_ret_t PostProcessModule::pack_rcv_url(
        im::remix::Environment *env, im::remix::QueryContext *q_ctx) {
    CHECK_WARNING_RETURN_REMIX(NULL != env && NULL != q_ctx);

    MriLatencyTracer mri_tracer(&MRI_PACK_RCV_URL);
    ThreadData& td = TD(q_ctx);
    src_res_t& src_res = td.src_adv_res;

    for (size_t src_idx = 0; src_idx < src_res.src_res_num; ++src_idx) {

        src_adv_t& src_info = src_res.src_info[src_idx];
        adv_list_t& show_advlist = src_info.src_advlist;
        adv_list_t::iterator it = show_advlist.begin();

        for (; it != show_advlist.end(); ++it) {
            rcv_url_buf_t url_buf;

            // 1. 优先计算k域,后面很多依赖k域
            if (build_rcv_url_k(q_ctx, *(*it)) < 0) {
                CWARNING_LOG("failed to build k-field for adv[%lu]", (*it)->winfo_id);
                continue;
            }
            // 2. 使用通用计费串构造函数
            std::string url_head("");
            std::string tmp_rcv_url;
            bsl::string ext_k_field(""); //置为空
            url_head = (std::string)(PD()->wise_rcv_url_head());

            int build_rcv_ret = 0;
            if (g_switches_on(enable_rcv_pass_through)) {
                rcv_url_name_t url_name("rcv_url");
                build_rcv_ret = build_general_rcv_url(q_ctx, *(*it), url_buf, url_head, 
                        (*it)->target_url, ext_k_field/*主计费串不需要额外的k域*/,
                        RCV_CPM_CLICK, tmp_rcv_url, url_name);
            } else {
                build_rcv_ret = build_general_rcv_url_internal(q_ctx, *(*it), url_buf, url_head, 
                        (*it)->target_url, ext_k_field/*主计费串不需要额外的k域*/,
                        RCV_CPM_CLICK, tmp_rcv_url);
            }

            if (0 != build_rcv_ret) {
                //主计费串十分重要,FATAL
                CFATAL_LOG("failed to build main rcv url,for winfoid:%lu", 
                        (*it)->winfo_id);
                continue;
            }
            // 3. 写回
            (*it)->rcv_url = tmp_rcv_url;
            CDEBUG_LOG("main rcv_url:%s", ((*it)->rcv_url).c_str());
            // 3.1 打点长度监控
            if (g_switches_on(url_len_monitor)) {
                ubmonitor::monitor_record_general_value(q_ctx, (*it)->rcv_url.length() * 1.0, "rcv_url_len", "url_len");
                ubmonitor::monitor_record_general_value(q_ctx, strlen((*it)->target_url) * 1.0, "target_url_len", "url_len");
            }
            // 4. 计算cpm计费串
            /*清空数据,继续生成其他计费串使用*/
            url_buf.clear(); 
            url_head = ""; 
            tmp_rcv_url.clear();
            ext_k_field = "";
            build_rcv_ret = 0; //重置build_rev_ret的结果

            if (g_switches_on(cpm_rcv_url) && ((*it)->bid_type == CPM_BID_TYPE ||
                        (*it)->ocpm_level == FROM_OCPC_SECOND_LEVEL)) {
                CDEBUG_LOG("label7 adv[%lu], bid_type[%u], ocpm_level[%u]",
                        (*it)->idea_id, (*it)->bid_type, (*it)->ocpm_level);
                url_head = (std::string)(PD()->cpm_rcv_url_head());
                if (g_switches_on(enable_rcv_pass_through)) {
                    rcv_url_name_t cpm_url_name("cpm_rcv_url");
                    build_rcv_ret = build_general_rcv_url(q_ctx, *(*it), url_buf, url_head, 
                            (*it)->target_url, ext_k_field/*不需要额外的k域*/,
                            RCV_CPM_ESHOW, tmp_rcv_url, cpm_url_name);
                } else {
                    build_rcv_ret = build_general_rcv_url_internal(q_ctx, *(*it), url_buf, url_head, 
                            (*it)->target_url, ext_k_field/*不需要额外的k域*/,
                            RCV_CPM_ESHOW, tmp_rcv_url);
                }
                if (0 != build_rcv_ret) {
                    CWARNING_LOG("failed to build cpm_rcv_url for adv[%lu]", (*it)->winfo_id);
                    continue;
                }
                //写回到cpm_rcv_url中,后续newstyle使用此字段添加到json中
                (*it)->cpm_rcv_url = tmp_rcv_url;
                continue;
            }

            // 5. 计算cpv计费串
            // NOTICE: pass_through方式暂不支持cpv类型计费串
            if ((*it)->bid_type == CPV_BID_TYPE) {
                //cpv计费串头部与wise-cpc计费串头部一致
                url_head = (std::string)(PD()->wise_rcv_url_head());
                if (0 != build_general_rcv_url_internal(q_ctx, *(*it), url_buf, url_head, 
                            (*it)->target_url, ext_k_field/*不需要额外的k域*/,
                            RCV_CPV_EPLAY, tmp_rcv_url)) {
                    CWARNING_LOG("failed to build cpv_rcv_url for adv[%lu]", (*it)->winfo_id);
                    continue;
                }
                //写回到cpv_rcv_url中,后续newstyle使用此字段添加到json中
                (*it)->cpv_rcv_url = tmp_rcv_url;
                continue;
            }
        }
    }
    return im::remix::REMIX_GO_ON;
}

// 计算i域
int PostProcessModule::build_rcv_url_i(
        im::remix::QueryContext *q_ctx, advt_data_t& adv_data,
        rcv_url_buf_t& rcv_url_buf, uint32_t rcv_type) {
    CHECK_WARNING_RETURN(NULL != q_ctx);
    MriLatencyTracer mri_tracer(&MRI_BUILD_RCV_URL_I);
    CHECK_FUNC(set_url_i_v6_field(q_ctx, adv_data, rcv_url_buf, rcv_type), -1, 
            "failed to set_url_i_v6_field for cmatch[%d]", adv_data.cmatch);
    // 2. 加密
    CHECK_FUNC(encode_url_i_field(rcv_url_buf, q_ctx), -1,
            "failed to set_url_i_field for cmatch[%d]", adv_data.cmatch);

    return 0;
}

// 设置i域字段 unit_id 32bit to 64bit version=6
int PostProcessModule::set_url_i_v6_field(im::remix::QueryContext *q_ctx,
        advt_data_t& adv_data, rcv_url_buf_t& rcv_url_buf, uint32_t rcv_type) {
    CHECK_FATAL_RETURN(q_ctx);
    rcv_fc_url_v6_i_t& rcv_url_i = rcv_url_buf.rcv_url_i_v6;
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    rcv_url_i.version = 6; //重要
    rcv_url_i.accessid = 30;
    if (g_switches_on(process_idea_exp) && 1 == adv_data.is_cpv_mode) {
            rcv_url_i.accessid = 38;//cpv 计费
            CDEBUG_LOG("adv[%lu] set cpv accessid:%u", adv_data.idea_id, rcv_url_i.accessid);
    }
    if (adv_data.bid_type == CPV_BID_TYPE) {
        if  (rcv_type == RCV_CPV_EPLAY) {
            rcv_url_i.accessid = 43; 
            CDEBUG_LOG("adv[%lu] set cpv accessid:%u", adv_data.idea_id, rcv_url_i.accessid);
        } else {
            rcv_url_i.accessid = 1012;
            CDEBUG_LOG("adv[%lu] set cpv accessid:%u", adv_data.idea_id, rcv_url_i.accessid);
        }
    }
    if (g_switches_on(cpm_rcv_url) && (adv_data.bid_type == CPM_BID_TYPE ||
                 adv_data.ocpm_level == FROM_OCPC_SECOND_LEVEL)) {
        CDEBUG_LOG("label8 adv[%lu], bid_type[%u], ocpm_level[%u]",
                adv_data.idea_id, adv_data.bid_type, adv_data.ocpm_level);
        if (rcv_type == RCV_CPM_ESHOW) {
            rcv_url_i.accessid = 30;
        } else if (rcv_type == RCV_CPM_CLICK) {
            rcv_url_i.accessid = 1011;
        }
    }
    memset(rcv_url_i.buffer, 0, sizeof(rcv_url_i.buffer));
    // 默认值为0，i域set结束后会修改
    rcv_url_i.check_sum = 0;
    if (g_switches_on(set_bda_nodiff_dtime)) {
        rcv_url_i.dtime = 1482818085;
    } else {
        rcv_url_i.dtime = TD(q_ctx).time_stamp;
    }
    rcv_url_i.wordid = adv_data.word_id;
    rcv_url_i.winfoid = adv_data.winfo_id;
    rcv_url_i.descid = adv_data.idea_id;
    rcv_url_i.unitid = adv_data.unit_id;
    rcv_url_i.price = adv_data.price;

    if (g_switches_on(process_idea_exp) && adv_data.is_video_idea_exp) {
        rcv_url_i.price = (u_int32)(rcv_url_i.price * adv_data.video_price_ratio);
        CDEBUG_LOG("idea_id:%lu price discount ratio [%lf], \
                ori price is [%u], discounted price is [%u]",
                adv_data.idea_id, adv_data.video_price_ratio,
                adv_data.price(), rcv_url_i.price);
    }
    CDEBUG_LOG("rcv_url_i record ori_bid[%u]", adv_data.ori_bid);
    rcv_url_i.bid = adv_data.ori_bid;
    if (g_switches_on(ocpc_mod_i_ori_bid) &&
        adv_data.bid_type == OCPC_BID_TYPE && adv_data.ocpc_level == OCPC_SECOND_LEVEL) {
        rcv_url_i.bid = adv_data.bid;
        CDEBUG_LOG("rcv_url_i record ocpc bid[%u]", rcv_url_i.bid);
    }
    rcv_url_i.planid = adv_data.plan_id;
    rcv_url_i.userid = adv_data.user_id;
    rcv_url_i.cmatch = adv_data.cmatch;
    rcv_url_i.svalue.s1 = aspreq_data.qid[0];
    rcv_url_i.svalue.s2 = aspreq_data.qid[1];
    rcv_url_i.drate = (aspreq_data.qid[0] % 2 == 0) << 16;
    CDEBUG_LOG("rcv_url_i unit_id[%lu], plan_id[%lu]", rcv_url_i.unitid, rcv_url_i.planid);
    if (adv_data.bid_type == CPM_BID_TYPE ||
                 adv_data.ocpm_level == FROM_OCPC_SECOND_LEVEL) {
        CDEBUG_LOG("label9 adv[%lu], bid_type[%u], ocpm_level[%u]",
                adv_data.idea_id, adv_data.bid_type, adv_data.ocpm_level);
        rcv_url_i.drate = 11;
    }
    if (g_switches_on(cpm_rcv_url) && (adv_data.bid_type == CPM_BID_TYPE ||
                 adv_data.ocpm_level == FROM_OCPC_SECOND_LEVEL)) {
        CDEBUG_LOG("label10 adv[%lu], bid_type[%u], ocpm_level[%u]",
                adv_data.idea_id, adv_data.bid_type, adv_data.ocpm_level);
        rcv_url_i.drate = 11;
    }
    rcv_url_i.rank = adv_data.rank;
    rcv_url_i.dipaddr = aspreq_data.user_ip; //ipv4 点分十进制
    if (aspreq_data.user_ip == 0) {
        //参考:http://wiki.baidu.com/pages/viewpage.action?pageId=576448541
        for (uint32_t idx = 0; idx < IPV6_BYTE_NUM; idx++) {
            rcv_url_i.dispip6[idx] = aspreq_data.user_ipv6[idx];
        }
        rcv_url_i.dipaddr = 0; //anti要求dispip6和dipaddr互斥
        CDEBUG_LOG("ipv4 is [%u]", rcv_url_i.dipaddr);
    }
    CHECK_FUNC(rcv_url_make_mac(rcv_url_i.mac, adv_data.winfo_id,
            adv_data.rank), -1, "rcv_url_make_mac fail");
    CHECK_FUNC(rcv_url_make_i_v6_checksum(rcv_url_i), -1, "rcv_url_make_i_v6_checksum fail");
    return 0;
}

//计算md5
int PostProcessModule::rcv_url_make_mac(rcv_mac_t& rcv_mac, uint64_t winfo_id, uint32_t cur_idx) {

    timeval ts;
    gettimeofday(&ts, NULL);
    srand(ts.tv_usec);
    uint32_t key = rand() % 100000000;

    if (FLAGS_bda_test){
        key = 0;
    }
    char text_key[16];
    text_key[0] = '\0';
    snprintf(text_key, sizeof(text_key), "%08d", key);
    text_key[8] = '\0';

    char text[64];
    text[0] = '\0';
    snprintf(text, sizeof(text) - 1, "baidu_%lu_shifen", winfo_id);
    text[sizeof(text) - 1] = '\0';

    hmac_md5((unsigned char*)(&(rcv_mac.mac)), text, text_key);
    rcv_mac.key = key;

    return 0;
}

// 计算crc校验值
int PostProcessModule::rcv_url_make_i_v6_checksum(rcv_fc_url_v6_i_t& rcv_url_i) {
    uint32_t s = rcv_url_crc32((char*)&rcv_url_i, sizeof(rcv_url_i));
    rcv_url_i.check_sum = (u_int16)((s >> 16) ^ s);
    return 0;
}
// 加密i域
int PostProcessModule::encode_url_i_field(rcv_url_buf_t& url_buf, im::remix::QueryContext *q_ctx) {
    CHECK_WARNING_RETURN(NULL != q_ctx);
    // 加密i域，写到tmp_buf
    int i_len = sizeof(url_buf.tmp_buf);
    int ret = 0;
    ret = enc_encode((unsigned char*)(url_buf.tmp_buf), &i_len, 
            (unsigned char*)(&(url_buf.rcv_url_i_v6)), 
            sizeof(url_buf.rcv_url_i_v6), NULL);
    CHECK_STAT(ret == 0, -1, "enc_encode error%d", ret);
    CHECK_STAT(i_len <= (int)sizeof(url_buf.tmp_buf), -1, "i_len too long");

    // 对tmp_buf进行base64编码，写到result.buf
    CDEBUG_LOG("fix_base64_enc");
    uint32_t i_len2 = sizeof(url_buf.result.buf) - 2;
    bool base64_ret = anti::enc::KAreaUtil::encode_base64(
        (const char*)(url_buf.tmp_buf), i_len,
        (char*)(url_buf.result.buf), &i_len2);
    CHECK_STAT(base64_ret == true, -1, "bc_base64_enc failed");
    CHECK_STAT(i_len2 < (int)sizeof(url_buf.result.buf) - 2, -1, "i_len2 is too long");

    // 设置URL的连接符及缓冲区长度
    url_buf.result.len = i_len2;
    url_buf.result.buf[url_buf.result.len++] = '.';
    url_buf.result.buf[url_buf.result.len] = '\0';
    CDEBUG_LOG("i string:%s", url_buf.result.buf);

    return 0;
}

int PostProcessModule::build_general_rcv_url_j( 
        im::remix::QueryContext *q_ctx, advt_data_t& adv_data, rcv_url_buf_t& rcv_url_buf,
        std::string general_target_url) {
    CHECK_WARNING_RETURN(NULL != q_ctx);
    
    MriLatencyTracer mri_tracer(&MRI_BUILD_GENERAL_RCV_URL_J);
    CHECK_FUNC(set_general_url_j_field(q_ctx, adv_data, rcv_url_buf, general_target_url), -1,
            "failed to set_general_url_j_field for cmatch[%d]", adv_data.cmatch);
    CHECK_FUNC(encode_url_j_field(rcv_url_buf), -1,
            "failed to encode_general_url_j_field for cmatch[%d]", adv_data.cmatch);
    return 0;
}

int PostProcessModule::set_general_url_j_field(
        im::remix::QueryContext *q_ctx, advt_data_t& adv_data, rcv_url_buf_t& rcv_buf,
        std::string general_target_url) {
    CHECK_WARNING_RETURN(NULL != q_ctx);

    CHECK_FUNC(set_param_j_field(rcv_buf.rcv_url_j, "e", general_target_url.c_str()), -1,
            "add_param_j for e failed");
    const char* charge_name = TD(q_ctx).aspreq_data.charge_name;
    CHECK_FUNC(set_param_j_field(rcv_buf.rcv_url_j, "n", charge_name), -1,
            "add_param_j for n failed");
    uint32_t s = rcv_url_crc32(rcv_buf.rcv_url_j.buf, rcv_buf.rcv_url_j.len);
    uint16_t crc = (u_int16)((s >> 16) ^ s);
    char crc_str[PATH_SIZE] = "";
    snprintf(crc_str, PATH_SIZE, "%d", crc);
    CHECK_FUNC(set_param_j_field(rcv_buf.rcv_url_j, "crc", crc_str), -1,
            "add_param_j for crc failed");
    return 0;
}

//  j域添加字段
int PostProcessModule::set_param_j_field(rcv_buf_t& rcv_buf,
        const char* param_name, const char* param_value) {
    if (param_name == NULL || param_value == NULL) {
        CWARNING_LOG("input null, param[%p], value[%p]",
                param_name, param_value);
        return -1;
    }

    CHECK_STAT(rcv_buf.len < (int)MAX_RCV_URL_LEN, -1, "rcv_buf.len >= MAX_RCV_URL_LEN");

    int ret = snprintf(rcv_buf.buf + rcv_buf.len,
                MAX_RCV_URL_LEN - rcv_buf.len - 1, "%s=%s", param_name,
                param_value);
    if (ret > 0 && rcv_buf.len + ret < (int)MAX_RCV_URL_LEN) {
        rcv_buf.buf[rcv_buf.len + ret] = '\0';
        rcv_buf.len += (ret + 1);
    } else {
        rcv_buf.buf[rcv_buf.len] = '\0';
        return -1;
    }
    return 0;
}

// base64编码
int PostProcessModule::encode_url_j_field(rcv_url_buf_t& url_buf) {
    // 加密j域，写到tmp_buf
    int j_len1 = sizeof(url_buf.tmp_buf);
    int ret = enc_compress((unsigned char*)(url_buf.tmp_buf), &j_len1,
            (unsigned char*)(url_buf.rcv_url_j.buf),
            url_buf.rcv_url_j.len, NULL);
    CHECK_STAT(ret == 0, -1, "enc_encode error");
    CHECK_STAT(j_len1 <= (int)sizeof(url_buf.tmp_buf), -1, "j_len1 error");

    // 对tmp_buf进行base64编码，写到result.buf
    CDEBUG_LOG("fix_base64_enc");
    uint32_t max_j_len2 = sizeof(url_buf.result.buf) - url_buf.result.len - 2;
    if (max_j_len2 <= 0) {
        CWARNING_LOG("max_j_len2 error");
        return -1;
    }
    uint32_t j_len2 = max_j_len2;
    bool base64_ret = anti::enc::KAreaUtil::encode_base64(
            (const char*)(url_buf.tmp_buf), j_len1,
            (char *)(url_buf.result.buf + url_buf.result.len), &j_len2);
    CHECK_STAT(base64_ret == true, -1, "enc_encode error");
    CHECK_STAT(j_len2 <= max_j_len2, -1, "j_len2 error");

    // 设置URL的连接符及缓冲区长度
    url_buf.result.len += j_len2;
    url_buf.result.buf[url_buf.result.len++] = '.';
    url_buf.result.buf[url_buf.result.len] = '\0';

    return 0;
}

// 计算k域
char OVL_ID_KFIELD_WHITE_LIST[] = "ovl_id_kfield_white_list";
int PostProcessModule::build_rcv_url_k(
        im::remix::QueryContext *q_ctx, advt_data_t& adv_data) {
    CHECK_WARNING_RETURN(NULL != q_ctx);
    MriLatencyTracer mri_tracer(&MRI_BUILD_RCV_URL_K);
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;


    bsl::string kstr_list;
    kstr_list.reserve(MAX_K_FIELD_LEN);
    char encode_buf[MAX_K_FIELD_LEN];

    
    kstr_list.appendf("t=%s%c",
            ctrstat_encode(encode_buf, MAX_K_FIELD_LEN, adv_data.word.c_str()),
            ASPLOG_KFIELD_SEPERATOR);
    kstr_list.appendf("im=%d%c", adv_data.cmatch, ASPLOG_KFIELD_SEPERATOR);
    kstr_list.appendf("g=%s%c", aspreq_data.router_tag, ASPLOG_KFIELD_SEPERATOR);
    kstr_list.appendf("ui=%s%c", aspreq_data.template_name, ASPLOG_KFIELD_SEPERATOR);
    kstr_list.appendf("pid=%d%ccid=%d%c", aspreq_data.region_idx[0],
            ASPLOG_KFIELD_SEPERATOR, aspreq_data.region_idx[1], ASPLOG_KFIELD_SEPERATOR);
    if (g_switches_on(add_did)) {
        kstr_list.appendf("did=%d%c", td.intent_did, ASPLOG_KFIELD_SEPERATOR);
        CDEBUG_LOG("k intent_did:%d", td.intent_did);
    }
    kstr_list.appendf("mt=%d%c", adv_data.mt_id, ASPLOG_KFIELD_SEPERATOR);
    kstr_list.appendf("bc=%d%c", adv_data.ad_flag, ASPLOG_KFIELD_SEPERATOR);
    
    if (aspreq_data.rstag != 0) {
        kstr_list.appendf("rt=%d%c", aspreq_data.rstag, ASPLOG_KFIELD_SEPERATOR);
    }
    //对于实验id白名单里的实验id，准许打入k域
    std::string ovlexp_id_list_str = td.ovlexp_id_list;
    std::string new_ovlexp_id_list = "";
    ovlexp_id_list_str = "_" + ovlexp_id_list_str + "_";
    CDEBUG_LOG("ovlexp_id_list_str is [%s]", ovlexp_id_list_str.c_str());
    //feedas::dict::OvlIdKfieldWhiteList ovl_id_kfield_white_list;
    int first_flag = 0;
    xbuiltin::TSVDict<dict::OvlIdKfieldWhiteList>::iterator 
        iter = InnerDict<dict::OvlIdKfieldWhiteList, OVL_ID_KFIELD_WHITE_LIST>::instance().begin();
    int cnt = 0;
    for (; iter != InnerDict<dict::OvlIdKfieldWhiteList, OVL_ID_KFIELD_WHITE_LIST>::instance().end(); ++iter) {
        CDEBUG_LOG("cnt[%d] ovlid[%s]", cnt++, iter->ovlid().c_str()); 
        if (iter->has_ovlid()) {
            std::string ovlid = iter->ovlid().c_str();
            CDEBUG_LOG("OvlIdKfieldWhiteList get one ovlid[%s]", ovlid.c_str());
            if (ovlexp_id_list_str.find("_" + ovlid + "_") != std::string::npos) {
                if (first_flag == 0) {
                    new_ovlexp_id_list += ovlid;
                    first_flag = 1;
                } else {
                    new_ovlexp_id_list += "_" + ovlid;
                }
            }
        }
    }
    kstr_list.appendf("ovl=%s%c", new_ovlexp_id_list.c_str(), ASPLOG_KFIELD_SEPERATOR);
    CDEBUG_LOG("new_ovlexp_id_list is[%s]", new_ovlexp_id_list.c_str());

    kstr_list.appendf("pp=%lu%c", aspreq_data.passport_user_id, ASPLOG_KFIELD_SEPERATOR);
    
    //挪到别处去
    kstr_list.appendf("tus=%lu%c", adv_data.target_url_sign, ASPLOG_KFIELD_SEPERATOR);
    kstr_list.appendf("reqt=%lu%c", aspreq_data.request_time, ASPLOG_KFIELD_SEPERATOR);
    kstr_list.appendf("sid=%s%c", aspreq_data.search_id, ASPLOG_KFIELD_SEPERATOR);
    kstr_list.appendf("pn=%u%c", aspreq_data.page_no, ASPLOG_KFIELD_SEPERATOR);
    kstr_list.appendf("os=%d%c", aspreq_data.os_id, ASPLOG_KFIELD_SEPERATOR);

    // crc在asp添加

    // 保存k域
    // chargelog_field
    kstr_list.appendf("wi=%s%c", adv_data.chargelog.wi, ASPLOG_KFIELD_SEPERATOR);
    kstr_list.appendf("fn=%s%c", adv_data.chargelog.fn, ASPLOG_KFIELD_SEPERATOR);
    kstr_list.appendf("ctk=%s%c", adv_data.chargelog.ctk, ASPLOG_KFIELD_SEPERATOR);
    kstr_list.appendf("tu=%s%c", adv_data.chargelog.tu, ASPLOG_KFIELD_SEPERATOR);
    kstr_list.appendf("adclass=%s%c",
            adv_data.chargelog.adclass, ASPLOG_KFIELD_SEPERATOR);
    kstr_list.appendf("tm=%s%c", adv_data.chargelog.tm, ASPLOG_KFIELD_SEPERATOR);
    kstr_list.appendf("acid=%s%c", adv_data.chargelog.acid, ASPLOG_KFIELD_SEPERATOR);
    kstr_list.appendf("sdk_v=%s%c", adv_data.chargelog.sdk_v, ASPLOG_KFIELD_SEPERATOR);
    kstr_list.appendf("ssp=%s%c", adv_data.chargelog.ssp, ASPLOG_KFIELD_SEPERATOR);
    kstr_list.appendf("td=%s%c", adv_data.chargelog.td, ASPLOG_KFIELD_SEPERATOR);
    kstr_list.appendf("ch=%s%c", adv_data.chargelog.ch, ASPLOG_KFIELD_SEPERATOR);
    kstr_list.appendf("nttp=%s%c", adv_data.chargelog.nttp, ASPLOG_KFIELD_SEPERATOR);
    kstr_list.appendf("app_sid=%s%c", adv_data.chargelog.app_sid, ASPLOG_KFIELD_SEPERATOR);
    if (g_switches_on(use_itm_from_req)) {
        kstr_list.appendf("itm=%s%c", adv_data.chargelog.itm, ASPLOG_KFIELD_SEPERATOR);
    }
    kstr_list.appendf("mtype=%u%c", adv_data.match_type, ASPLOG_KFIELD_SEPERATOR);
    kstr_list.appendf("adtype=%d%c", adv_data.ad_type, ASPLOG_KFIELD_SEPERATOR);
    kstr_list.appendf("atpid=%lu%c", adv_data.atp_id, ASPLOG_KFIELD_SEPERATOR);
    kstr_list.appendf("cpid=%s%c", aspreq_data.cp_id, ASPLOG_KFIELD_SEPERATOR);
    if (g_switches_on(parse_place_id) && 
            aspreq_data.src_to_placeid.find(adv_data.src_id) != aspreq_data.src_to_placeid.end()) {
        kstr_list.appendf("plid=%s%c", 
                aspreq_data.src_to_placeid[adv_data.src_id].c_str(), ASPLOG_KFIELD_SEPERATOR);
    } else {
        kstr_list.appendf("plid=%s%c", aspreq_data.place_id, ASPLOG_KFIELD_SEPERATOR);
    }
    kstr_list.appendf("chid=%s%c", aspreq_data.channel_id, ASPLOG_KFIELD_SEPERATOR);
    kstr_list.appendf("appvn=%s%c", aspreq_data.app_version, ASPLOG_KFIELD_SEPERATOR);

    kstr_list.appendf("tax=%s%c", adv_data.tax_kfield_info, ASPLOG_KFIELD_SEPERATOR);

    if (g_switches_on(adrest_log)) {
        bsl::string mts_info;
        mts_info.appendf("%u", adv_data.mt_id);
        std::vector<adrest_newstyle_info_t>::iterator it =
            adv_data.adrest_newstyle_list.begin();
        for (; it != adv_data.adrest_newstyle_list.end(); it++) {
            if (it->is_filtered == true) {
                continue;
            }
            mts_info.appendf(",%u", it->newstyle_id);
        }
        kstr_list.appendf("mts=%s%c", mts_info.c_str(), ASPLOG_KFIELD_SEPERATOR);
    }

    if (adv_data.mprogid > 0) {
        kstr_list.appendf("mprogid=%u%c", adv_data.mprogid, ASPLOG_KFIELD_SEPERATOR);
    }

    if (g_switches_on(ocpc_into_k_log)) {
        UpinProcessQueryCtx* upin_ctx = dynamic_cast<UpinProcessQueryCtx*>(
                                    GET_MODULE_CONTEXT(q_ctx,
                                    UpinProcessModule));
        CHECK_STAT((upin_ctx != NULL), -1, "upin_ctx is null");

        const wise_dt_attr_info_t& wise_dt_attr_info = upin_ctx->get_wise_dt_attr_info();
        bsl::string ocpc_info;
        //在这里面删除掉一些无用的k域字段,注意删除时需要保留#号,防止日志拼接失误
        //delete info:age_id,gender_id,price_adjust_coe
        if (adv_data.bid_type == CPM_BID_TYPE 
                && adv_data.ocpm_level == FROM_OCPC_SECOND_LEVEL) {
            ocpc_info.appendf("%u#%u#%u#%u#%u#%u#%u###%0.3f#%0.3f#",
                    OCPC_BID_TYPE, adv_data.ocpc_level,
                    adv_data.trans_type, adv_data.ocpc_bid, adv_data.orig_roiq, adv_data.roiq,
                    adv_data.bid(), 
                    adv_data.ocpc_bid_ratio, adv_data.reach_adjust_coe);
        } else {
            ocpc_info.appendf("%u#%u#%u#%u#%u#%u#%u###%0.3f#%0.3f#",
                    adv_data.bid_type, adv_data.ocpc_level,
                    adv_data.trans_type, adv_data.ocpc_bid, adv_data.orig_roiq, adv_data.roiq,
                    adv_data.bid(), 
                    adv_data.ocpc_bid_ratio, adv_data.reach_adjust_coe);
        }

        //delete:roiq_bagging_mode
        if (g_switches_on(ocpc_deep_bagging_param_to_kinfo)) {
            uint32_t deep_bid_weight = (uint32_t)(adv_data.ocpc_deep_bid_weight * 1000);
            CDEBUG_LOG("origin ocpc_deep_bid_weight is [%f], convert deep_bid_weight is [%u]",
                    adv_data.ocpc_deep_bid_weight, deep_bid_weight);
            ocpc_info.appendf("##%u#%u", deep_bid_weight, adv_data.trans_form);
        } else {
            ocpc_info.appendf("##%u#%u", adv_data.ocpc_ori_price, adv_data.trans_form);
        }

        if (g_switches_on(ocpc_feedback_price_ratio_into_k_log)) {
            ocpc_info.appendf("#%.2f", adv_data.ocpc_feedback_price_ratio);
            CDEBUG_LOG("ocpc_k_log exchange fields adv[%lu]'s ocpc_feedback_price_ratio: [%.2f]",
                             adv_data.idea_id, adv_data.ocpc_feedback_price_ratio);
        } else {
            ocpc_info.appendf("#%f", adv_data.user_ad_relevance);
            if (g_switches_on(ocpc_plus_7day_search_word)) {
                ocpc_info.appendf("_%u", td.user_profile_index);
            }
        }
        CDEBUG_LOG("ocpc_k_log_append_rel adv[%lu]'s k_field: %s", adv_data.winfo_id, ocpc_info.c_str());

        //delete:gbdt_roiq,ori_gbdt_roiq
        if (g_switches_on(enable_feedback_online)) {
            ocpc_info.appendf("#%u#%u#%u", adv_data.is_feedback_online, adv_data.feedback_strategy_tag, adv_data.bsroiq);
        } else {
            ocpc_info.appendf("###%u", adv_data.bsroiq);
        }

        if (g_switches_on(k_log_ocpc_plus_strategy_fix_ver3)) {
            ocpc_info.appendf("#%u#%x#%u_%u",
                    adv_data.is_ocpc_plus, adv_data.ocpc_plus_strategy_type, 
                    adv_data.new_adv_flag, adv_data.bsdeeproiq_value);
            CDEBUG_LOG("ocpc_k_log_append new_adv_flag[%u], bsdeeproiq_value[%u]", 
                    adv_data.new_adv_flag, adv_data.bsdeeproiq_value);
        } else if (g_switches_on(k_log_ocpc_plus_strategy_fix_ver2)) {
            ocpc_info.appendf("#%u#%x#%u",
                    adv_data.is_ocpc_plus, adv_data.ocpc_plus_strategy_type,
                    adv_data.match_type_before_ocpc_plus);
        } else if (g_switches_on(k_log_ocpc_plus_strategy_fix)) {
            ocpc_info.appendf("#%x#%u", adv_data.ocpc_plus_strategy_type, adv_data.match_type_before_ocpc_plus);
        } else if (g_switches_on(k_log_ocpc_plus_strategy)) {
            ocpc_info.appendf("%u#%u", adv_data.ocpc_plus_strategy_type, adv_data.match_type_before_ocpc_plus);
        }

        if (g_switches_on(is_ocpc_cancel_1stage_from_bs)) {
            ocpc_info.appendf("#%d", adv_data.is_ocpc_cancel_1stage);
        }

        if (g_switches_on(k_log_ocpc_plus_mining_type)) {
            ocpc_info.appendf("#%u", adv_data.mining_type);
        }

        ocpc_info.appendf("#%u", adv_data.ocpm_level);

        ocpc_info.appendf("#%u#%u", adv_data.ori_bid, adv_data.ocpc_click_bid);

        if (g_switches_on(ctcvrq_into_k)) {
            ocpc_info.appendf("#%u", adv_data.ctcvrq_value);
        }

        ocpc_info.appendf("#%u", adv_data.pay_type);

        if (g_switches_on(scvr_into_k)) {
            ocpc_info.appendf("#%lu#%lu", adv_data.scvr, adv_data.ori_scvr);
        }
        if (g_switches_on(enable_ocpc_manual_bidratio)) {
            ocpc_info.appendf("#%.2f", adv_data.ocpc_manual_bidratio);
        }
        if (g_switches_on(en_ocpc_level_bid_ratio)) {
            ocpc_info.appendf("#%0.3f#%0.3f#%0.3f#%0.3f#%0.3f", adv_data.ocpc_manual_bidratio, 
                    adv_data.ocpc_level_bid_ratio, adv_data.bs_ocpc_rf_bid_ratio, 
                    adv_data.bs_ocpc_manual_bid_ratio, adv_data.bs_ocpc_level_bid_ratio);
        }
        ocpc_info.appendf("#%.2f", adv_data.ocpclab_stage_level_bid_ratio);
        CDEBUG_LOG("adv[%lu] add ocpclab_stage_level_bid_ratio[%f] into k log",
                    adv_data.idea_id, adv_data.ocpclab_stage_level_bid_ratio);

        if (g_switches_on(ocpc_deep_from)) {
            if (g_switches_on(ocpc_deep_ad_bid_coef_new_log)) {
                ocpc_info.appendf("#%u#%u#%u#%u#%.3f_%u_%.3f_%.3f", adv_data.ocpc_deep_from, adv_data.shallow_bid,
                        adv_data.deep_trans_type, adv_data.deeproiq, adv_data.ocpc_deep_bid_ratio,
                        adv_data.is_ocpc_deep_adjust, adv_data.ocpc_deep_cmatch_coef, adv_data.ocpc_deep_ad_coef);
                CDEBUG_LOG("ocpc_deep_bagging_param of shallow_bid is [%u]", adv_data.shallow_bid);
            } else if (g_switches_on(ocpc_deep_bagging_param_to_kinfo)) {
                ocpc_info.appendf("#%u#%u#%u#%u#%.3f", adv_data.ocpc_deep_from, adv_data.shallow_bid,
                        adv_data.deep_trans_type, adv_data.deeproiq, adv_data.ocpc_deep_bid_ratio);
                CDEBUG_LOG("ocpc_deep_bagging_param of shallow_bid is [%u]", adv_data.shallow_bid);
            } else {
                ocpc_info.appendf("#%u#%u#%u#%u#%.3f", adv_data.ocpc_deep_from, adv_data.ocpc_target_deep_cvr,
                        adv_data.deep_trans_type, adv_data.deeproiq, adv_data.ocpc_deep_bid_ratio);
                CDEBUG_LOG("adv[%lu] ocpc_deep_info ocpc_deep_from[%u] ocpc_target_deep_cvr[%u] "
                            "deeproiq[%u] deep_trans_type[%u] ocpc_deep_bid_ratio[%f]",
                            adv_data.idea_id, adv_data.ocpc_deep_from, adv_data.ocpc_target_deep_cvr,
                            adv_data.deeproiq, adv_data.deep_trans_type, adv_data.ocpc_deep_bid_ratio);
            }
        } else if (g_switches_on(ocpc_deep_print_log)) {
            ocpc_info.appendf("#%u#%u#%u#%u#%.3f", adv_data.is_ocpc_deep, adv_data.ocpc_target_deep_cvr,
                     adv_data.deep_trans_type, adv_data.deeproiq, adv_data.ocpc_deep_bid_ratio);
            CDEBUG_LOG("adv[%lu] ocpc_deep_info is_ocpc_deep[%u] ocpc_target_deep_cvr[%u] "
                        "deeproiq[%u] deep_trans_type[%u] ocpc_deep_bid_ratio[%f]",
                        adv_data.idea_id, adv_data.is_ocpc_deep, adv_data.ocpc_target_deep_cvr,
                        adv_data.deeproiq, adv_data.deep_trans_type, adv_data.ocpc_deep_bid_ratio);
        }
        if (g_switches_on(ocpc_common_tag_into_k)) {
            ocpc_info.appendf("#%u", adv_data.ocpc_common_tag);
            CDEBUG_LOG("adv[%lu] add ocpc_common_tag[%u] into k log",
                       adv_data.idea_id, adv_data.ocpc_common_tag);
        }

        if (g_switches_on(deep_ocpc_bid_into_k)) {
            ocpc_info.appendf("#%u#%u", adv_data.is_ocpc_deep_mt, adv_data.deep_ocpc_bid);
            CDEBUG_LOG("adv[%lu] add is_ocpc_deep_mt[%u] deep_ocpc_bid[%u] into k log",
                       adv_data.idea_id, adv_data.is_ocpc_deep_mt, adv_data.deep_ocpc_bid);
        }

        //delete ocpc_trans_id
        //deep ocpc reach adjust
        if (g_switches_on(ocpc_deep_ad_bid_coef_new_log_merge)) {
            float deep_reach_coe = 1.0;
            if (adv_data.bid_type == OCPC_BID_TYPE &&
                adv_data.ocpc_level == OCPC_SECOND_LEVEL &&
                adv_data.is_ocpc_deep == true) {
                if (adv_data.is_ocpc_deep_adjust == 1) {
                    deep_reach_coe = adv_data.ocpc_deep_ad_coef;
                } else {
                    deep_reach_coe = adv_data.reach_adjust_coe * adv_data.ocpc_deep_ad_coef;
                }
            }
            ocpc_info.appendf("#%.3f", deep_reach_coe);
            CDEBUG_LOG("adv[%lu] deep_reach_coe[%.3f]", adv_data.idea_id, deep_reach_coe);
        } else {
            ocpc_info.appendf("#");
        }

        ocpc_info.appendf("#%u", adv_data.roi_sortq);
        CDEBUG_LOG("adv[%lu] add roisortq[%u] into k log",
                       adv_data.idea_id, adv_data.roi_sortq);
        if (g_switches_on(enable_ocpc_deep_obid_pk) || g_switches_on(ocpc_deep_log_print)) {
            if (g_switches_on(enable_bes_feedpayq_bucket)) {
                ocpc_info.appendf("#%u_%.3f_%u_%.3f_%.3f_%u_%u_%d_%.2f#%u", adv_data.preconvq, adv_data.preconvq_bid_ratio,
                        adv_data.feedpayq, adv_data.feedpayq_bid_ratio, adv_data.cpc_hour_bid_ratio,
                        adv_data.is_deep_bid, adv_data.feedpayroiq, 0, adv_data.bes_feedpayq_k_val, adv_data.deep_bid);
                CDEBUG_LOG("adv[%lu] preconvq[%u] preconvq_bid_ratio[%.3f] feedpayq[%u] feedpayq_bid_ratio[%.3f] "
                           "cpc_hour_bid_ratio[%.3f] is_deep_bid[%u] feedpayroiq[%u] bes_feedpayq_k_val[%.2f] deep_bid[%u]",
                        adv_data.idea_id, adv_data.preconvq, adv_data.preconvq_bid_ratio,
                        adv_data.feedpayq, adv_data.feedpayq_bid_ratio, adv_data.cpc_hour_bid_ratio,
                        adv_data.is_deep_bid, adv_data.feedpayroiq, adv_data.bes_feedpayq_k_val, adv_data.deep_bid);
            } else if (g_switches_on(enable_feedpayroiq)) {
                ocpc_info.appendf("#%u_%.3f_%u_%.3f_%.3f_%u_%u_%d#%u", adv_data.preconvq, adv_data.preconvq_bid_ratio,
                        adv_data.feedpayq, adv_data.feedpayq_bid_ratio, adv_data.cpc_hour_bid_ratio,
                        adv_data.is_deep_bid, adv_data.feedpayroiq, 0, adv_data.deep_bid);
                CDEBUG_LOG("adv[%lu] preconvq[%u] preconvq_bid_ratio[%.3f] feedpayq[%u] feedpayq_bid_ratio[%.3f] "
                           "cpc_hour_bid_ratio[%.3f] is_deep_bid[%u] feedpayroiq[%u] deep_bid[%u]",
                        adv_data.idea_id, adv_data.preconvq, adv_data.preconvq_bid_ratio,
                        adv_data.feedpayq, adv_data.feedpayq_bid_ratio, adv_data.cpc_hour_bid_ratio,
                        adv_data.is_deep_bid, adv_data.feedpayroiq, adv_data.deep_bid);
            } else if (g_switches_on(bes_deeptrans_update_kfield)) {
                ocpc_info.appendf("#%u_%.3f_%u_%.3f_%.3f_%u#%u", adv_data.preconvq, adv_data.preconvq_bid_ratio,
                        adv_data.feedpayq, adv_data.feedpayq_bid_ratio, adv_data.cpc_hour_bid_ratio,
                        adv_data.is_deep_bid, adv_data.deep_bid);
                CDEBUG_LOG("adv[%lu] preconvq[%u] preconvq_bid_ratio[%.3f] feedpayq[%u] feedpayq_bid_ratio[%.3f] "
                           "cpc_hour_bid_ratio[%.3f] is_deep_bid[%u] deep_bid[%u]",
                        adv_data.idea_id, adv_data.preconvq, adv_data.preconvq_bid_ratio,
                        adv_data.feedpayq, adv_data.feedpayq_bid_ratio, adv_data.cpc_hour_bid_ratio,
                        adv_data.is_deep_bid, adv_data.deep_bid);
            } else if (g_switches_on(enable_cpc_hour_bid_ratio)) {
                ocpc_info.appendf("#%u_%.3f_%u_%.3f_%.3f#%u", adv_data.preconvq, adv_data.preconvq_bid_ratio,
                        adv_data.feedpayq, adv_data.feedpayq_bid_ratio, adv_data.cpc_hour_bid_ratio, adv_data.deep_bid);
                CDEBUG_LOG("adv[%lu] preconvq[%u] preconvq_bid_ratio[%.3f] feedpayq[%u] feedpayq_bid_ratio[%.3f] "
                           "cpc_hour_bid_ratio[%.3f] deep_bid[%u]",
                        adv_data.idea_id, adv_data.preconvq, adv_data.preconvq_bid_ratio,
                        adv_data.feedpayq, adv_data.feedpayq_bid_ratio, adv_data.cpc_hour_bid_ratio, adv_data.deep_bid);
            } else if (g_switches_on(feedpayq_to_kinfo)) {
                ocpc_info.appendf("#%u_%.3f_%u_%.3f#%u", adv_data.preconvq, adv_data.preconvq_bid_ratio,
                        adv_data.feedpayq, adv_data.feedpayq_bid_ratio, adv_data.deep_bid);
                CDEBUG_LOG("adv[%lu] preconvq[%u] preconvq_bid_ratio[%.3f] feedpayq[%u] feedpayq_bid_ratio[%.3f] deep_bid[%u]",
                        adv_data.idea_id, adv_data.preconvq, adv_data.preconvq_bid_ratio,
                        adv_data.feedpayq, adv_data.feedpayq_bid_ratio, adv_data.deep_bid);
            } else if (g_switches_on(preconvq_bid_ratio_to_kinfo)) {
                ocpc_info.appendf("#%u_%.3f#%u", adv_data.preconvq, adv_data.preconvq_bid_ratio, adv_data.deep_bid);
                CDEBUG_LOG("adv[%lu] preconvq[%u] preconvq_bid_ratio[%.3f] deep_bid[%u]",
                        adv_data.idea_id, adv_data.preconvq, adv_data.preconvq_bid_ratio, adv_data.deep_bid);
            } else if (g_switches_on(ocpc_deep_bagging_param_to_kinfo)) {
                ocpc_info.appendf("#%u#%u", adv_data.is_deep_bid, adv_data.deep_bid);
                CDEBUG_LOG("ocpc_deep_bagging_param of deep_bid is [%u]", adv_data.deep_bid);
            } else {
                ocpc_info.appendf("#%u#%u", adv_data.is_deep_bid, adv_data.loser_bid);
                CDEBUG_LOG("adv[%lu] is_deep_bid[%u] loser_bid[%u]",
                        adv_data.idea_id, adv_data.is_deep_bid, adv_data.loser_bid);
            }
        }
        if (g_switches_on(ad_user_model_attention_into_k)) {
            ocpc_info.appendf("#%s", adv_data.ad_user_model_attention.c_str());
            CDEBUG_LOG("adv[%lu] add ad_user_model_attention[%s] into k log",
                       adv_data.idea_id, adv_data.ad_user_model_attention.c_str());
        }
        if (g_switches_on(static_attention_word_into_k)) {
            ocpc_info.appendf("#%s", adv_data.static_attention_word.c_str());
            CDEBUG_LOG("adv[%lu] add static_attention_word[%s] into k log",
                             adv_data.idea_id, adv_data.static_attention_word.c_str());
        }
        if (g_switches_on(parse_deep_ocpc_status)) {
            ocpc_info.appendf("#%u", adv_data.deep_ocpc_status);
            CDEBUG_LOG("adv[%lu] add deep_ocpc_status[%u] into k log", adv_data.idea_id, adv_data.deep_ocpc_status);
        }

        if (g_switches_on(enable_ltvq_multi_class_reach_adjust)) {
            ocpc_info.appendf("#%u_%u_%u_%u_%u_%u_%f_%u_%f_%u_%f_%u_%u_%f_%u_%u_%f_%f_%u_%u_%u_%u_%u_%u_%f_%u_%f",
                    adv_data.roi_ratio, adv_data.use_roi,
                    adv_data.roi_ocpc_bid, adv_data.post_sum_pay, adv_data.post_trans_num,
                    0, 0.0, 0, adv_data.optimize_deepcvr_bid_ratio, adv_data.bes_assistq, adv_data.bes_assistq_k_val,
                    adv_data.ltvq, 0, 0.0, 0, 0, 0.0, 0.0, 0, 0, 0,
                    adv_data.ltvq_multi_class, adv_data.ltvq_multi_class_his, adv_data.ltvq_multi_class_flag,
                    adv_data.ltvq_multi_class_bid_ratio, adv_data.ltvq_multi_class_his_reach_adjust,
                    adv_data.ltvq_multi_class_his_ave_bid_ratio);
            CDEBUG_LOG("roi_ratio[%u] use_roi[%u] roi_ocpc_bid[%u] post_sum_pay[%u] post_trans_num[%u] "
                        "optimize_deepcvr_bid_ratio[%.3f] bes_assistq[%u] bes_assistq_k_val[%.2f] ltvq[%u] "
                        "ltvq_multi_class[%u] ltvq_multi_class_his[%u] ltvq_multi_class_flag[%u] ltvq_multi_class_bid_ratio[%.2f] "
                        "ltvq_multi_class_his_reach_adjust[%u] ltvq_multi_class_his_ave_bid_ratio[%.3f]",
                    adv_data.roi_ratio, adv_data.use_roi,
                    adv_data.roi_ocpc_bid, adv_data.post_sum_pay, adv_data.post_trans_num,
                    adv_data.optimize_deepcvr_bid_ratio, adv_data.bes_assistq, adv_data.bes_assistq_k_val,
                    adv_data.ltvq,
                    adv_data.ltvq_multi_class, adv_data.ltvq_multi_class_his, adv_data.ltvq_multi_class_flag,
                    adv_data.ltvq_multi_class_bid_ratio, adv_data.ltvq_multi_class_his_reach_adjust,
                    adv_data.ltvq_multi_class_his_ave_bid_ratio);
        } else if (g_switches_on(enable_ltvq_multi_class)) {
            ocpc_info.appendf("#%u_%u_%u_%u_%u_%u_%f_%u_%f_%u_%f_%u_%u_%f_%u_%u_%f_%f_%u_%u_%u_%u_%u_%u_%f",
                    adv_data.roi_ratio, adv_data.use_roi,
                    adv_data.roi_ocpc_bid, adv_data.post_sum_pay, adv_data.post_trans_num,
                    0, 0.0, 0, adv_data.optimize_deepcvr_bid_ratio, adv_data.bes_assistq, adv_data.bes_assistq_k_val,
                    adv_data.ltvq, 0, 0.0, 0, 0, 0.0, 0.0, 0, 0, 0,
                    adv_data.ltvq_multi_class, adv_data.ltvq_multi_class_his, adv_data.ltvq_multi_class_flag,
                    adv_data.ltvq_multi_class_bid_ratio);
            CDEBUG_LOG("roi_ratio[%u] use_roi[%u] roi_ocpc_bid[%u] post_sum_pay[%u] post_trans_num[%u] "
                        "optimize_deepcvr_bid_ratio[%.3f] bes_assistq[%u] bes_assistq_k_val[%.2f] ltvq[%u] "
                        "ltvq_multi_class[%u] ltvq_multi_class_his[%u] ltvq_multi_class_flag[%u] ltvq_multi_class_bid_ratio[%.2f]",
                    adv_data.roi_ratio, adv_data.use_roi,
                    adv_data.roi_ocpc_bid, adv_data.post_sum_pay, adv_data.post_trans_num,
                    adv_data.optimize_deepcvr_bid_ratio, adv_data.bes_assistq, adv_data.bes_assistq_k_val,
                    adv_data.ltvq,
                    adv_data.ltvq_multi_class, adv_data.ltvq_multi_class_his, adv_data.ltvq_multi_class_flag,
                    adv_data.ltvq_multi_class_bid_ratio);
        } else if (g_switches_on(enable_bes_assistq)) {
            ocpc_info.appendf("#%u_%u_%u_%u_%u_%u_%f_%u_%f_%u_%f", adv_data.roi_ratio, adv_data.use_roi,
                    adv_data.roi_ocpc_bid, adv_data.post_sum_pay, adv_data.post_trans_num,
                    0, 0.0, 0, adv_data.optimize_deepcvr_bid_ratio, adv_data.bes_assistq, adv_data.bes_assistq_k_val);
            CDEBUG_LOG("roi_ratio[%u] use_roi[%u] roi_ocpc_bid[%u] post_sum_pay[%u] post_trans_num[%u] "
                        "optimize_deepcvr_bid_ratio[%.3f] bes_assistq[%u] bes_assistq_k_val[%.2f]",
                    adv_data.roi_ratio, adv_data.use_roi,
                    adv_data.roi_ocpc_bid, adv_data.post_sum_pay, adv_data.post_trans_num,
                    adv_data.optimize_deepcvr_bid_ratio, adv_data.bes_assistq, adv_data.bes_assistq_k_val);
            CDEBUG_LOG("add optimize_deepcvr_bid_ratio to k log");
        } else if (g_switches_on(enable_optimize_deepcvr)) {
            ocpc_info.appendf("#%u_%u_%u_%u_%u_%u_%f_%u_%f", adv_data.roi_ratio, adv_data.use_roi,
                    adv_data.roi_ocpc_bid, adv_data.post_sum_pay, adv_data.post_trans_num,
                    0, 0.0, 0, adv_data.optimize_deepcvr_bid_ratio);
            CDEBUG_LOG("add optimize_deepcvr_bid_ratio to k log");
        } else if (g_switches_on(parse_roi_info)) {
            ocpc_info.appendf("#%u_%u_%u_%u_%u", adv_data.roi_ratio, adv_data.use_roi, adv_data.roi_ocpc_bid, 
                    adv_data.post_sum_pay, adv_data.post_trans_num);
            CDEBUG_LOG("adv[%lu] roi_ratio[%u] use_roi[%u] into k log",
                adv_data.idea_id, adv_data.roi_ratio, adv_data.use_roi);
        }

        if (g_switches_on(pay_roi_optimize_mingtou) || g_switches_on(pay_roi_optimize_antou)) {
            ocpc_info.appendf("#%u_%u_%f_%u_%u_%u", adv_data.feedpayq_bid, adv_data.feedpayq_antou_roi_ratio,
                    adv_data.feedpayq_roi_bid_weight, adv_data.feedpayq_roi_optimize_mingtou_flag,
                    adv_data.feedpayq_roi_optimize_antou_flag, adv_data.feedpayq_roi_bid_flag);
            CDEBUG_LOG("adv[%lu] feedpayq_bid[%u] feedpayq_antou_roi_ratio[%u] feedpayq_roi_bid_weight[%f] "
                    "feedpayq_roi_optimize_mingtou_flag[%u] feedpayq_roi_optimize_antou_flag[%u] "
                    "feedpayq_roi_bid_flag[%u] into k log",
                 adv_data.idea_id, adv_data.feedpayq_bid, adv_data.feedpayq_antou_roi_ratio, 
                    adv_data.feedpayq_roi_bid_weight, adv_data.feedpayq_roi_optimize_mingtou_flag, 
                    adv_data.feedpayq_roi_optimize_antou_flag, adv_data.feedpayq_roi_bid_flag);
        }

        kstr_list.appendf("ocpc=%s%c", ocpc_info.c_str(), ASPLOG_KFIELD_SEPERATOR);
    }

    if (g_switches_on(enable_ocpx_feedback_coe_k_log)) {
        bsl::string ocpx_feedback_coe_tag_info;
        bsl::string ocpx_reach_adjust_coe_info;
        bsl::string shallow_reach_adjust_coe_info;
        bsl::string ocpc_deep_ad_coef_info;
        ocpx_feedback_coe_tag_info.appendf("%u", adv_data.reach_adjust_coe_tag);
        ocpx_reach_adjust_coe_info.appendf("%0.3f", adv_data.reach_adjust_coe);
        shallow_reach_adjust_coe_info.appendf("%0.3f", adv_data.shallow_reach_adjust_coe);
        ocpc_deep_ad_coef_info.appendf("%0.3f", adv_data.ocpc_deep_ad_coef);

        general_add_k_field(q_ctx, kstr_list, "zjx", ocpx_feedback_coe_tag_info);
        general_add_k_field(q_ctx, kstr_list, "zjy", ocpx_reach_adjust_coe_info);
        general_add_k_field(q_ctx, kstr_list, "zjz", shallow_reach_adjust_coe_info);
        general_add_k_field(q_ctx, kstr_list, "zjt", ocpc_deep_ad_coef_info);
        CDEBUG_LOG("general add k_filed[zjx]=[%u] [zjy]=[%0.3f] [zjz]=[%0.3f] [zjt]=[%0.3f]", 
                adv_data.reach_adjust_coe_tag, adv_data.reach_adjust_coe, adv_data.shallow_reach_adjust_coe,
                adv_data.ocpc_deep_ad_coef);
    }

    if (g_switches_on(add_new_ocpc_into_k)) {
        bsl::string ideaid_created_time_str;
        bsl::string final_ocpx_bid_ratio_str;
        ideaid_created_time_str.appendf("%u", adv_data.ideaid_created_time);
        final_ocpx_bid_ratio_str.appendf("%0.3f", adv_data.final_ocpx_bid_ratio);
        general_add_k_field(q_ctx, kstr_list, "ict", ideaid_created_time_str);
        general_add_k_field(q_ctx, kstr_list, "fbr", final_ocpx_bid_ratio_str);
    }

    if (g_switches_on(add_trade2_into_k)) {
        bsl::string adv_trade2_str;
        adv_trade2_str.appendf("%u", adv_data.trade2);
        general_add_k_field(q_ctx, kstr_list, "tr2", adv_trade2_str);
        CDEBUG_LOG("general add k_field[tr2]=[%u]", adv_data.trade2);
    }
    
    bsl::string k12flq_str;
    k12flq_str.appendf("%u", adv_data.k12flq);
    general_add_k_field(q_ctx, kstr_list, "flq", k12flq_str);
    CDEBUG_LOG("general add k_field[flq]=[%u]", adv_data.k12flq);

    if (g_switches_on(add_assistq_into_k)) {
        bsl::string assistq_str;
        assistq_str.appendf("%u", adv_data.assistq);
        general_add_k_field(q_ctx, kstr_list, "zgq", assistq_str);
        CDEBUG_LOG("general add k_field[zgq]=[%u]", adv_data.assistq);

        bsl::string assistq_bidratio_str;
        assistq_bidratio_str.appendf("%0.3f", adv_data.assistq_bid_ratio);
        general_add_k_field(q_ctx, kstr_list, "zgr", assistq_bidratio_str);
        CDEBUG_LOG("general add k_field[zgr]=[%.3f]", adv_data.assistq_bid_ratio);

    }

    if (g_switches_on(add_assist_info_to_k)) {
        bsl::string logstr;
        // 只保留第一个
        if (adv_data.assistq_value[0].valid == true) {
            logstr.appendf("1_%d_%u_%u_%.2f",
                adv_data.assistq_value[0].model_id,
                adv_data.assistq_value[0].qvalue,
                adv_data.assistq_value[0].params.his_val,
                adv_data.assistq_value[0].params.bid_ratio);
        } else {
            logstr.appendf("0");
        }
        general_add_k_field(q_ctx, kstr_list, "asi", logstr);
        CDEBUG_LOG("general add k_field[asi]=[%s]", logstr.c_str());
    }

    if (g_switches_on(cold_boot_pv_tag_into_k)) {
        bsl::string cold_boot_tag;
        cold_boot_tag.appendf("%u", td._cold_boot_info.cold_boot_tag());
        general_add_k_field(q_ctx, kstr_list, "cbt", cold_boot_tag);
    }

    if (g_switches_on(boost_info_into_k)) {
        bsl::string boost_info_str;
        {
            boost_info_str.appendf("%u_%u_%lu_%lu_%u_%d_%u_%.2f_%.2f", 
                adv_data.boost_info.boost_id, 
                adv_data.boost_info.boost_type, 
                adv_data.boost_info.boost_target_budget, 
                adv_data.boost_info.boost_budget_cost, 
                adv_data.boost_info.is_boost_budget, 
                adv_data.new_boost_spend_budget, 
                adv_data.is_boost,
                adv_data.boost_cpm_base,
                adv_data.boost_cpm_delta);
        }
        general_add_k_field(q_ctx, kstr_list, "bst", boost_info_str);
    }
    
    if (g_switches_on(boost_info_into_k_new)) {
        bsl::string cold_boost_info_str;
        cold_boost_info_str.appendf("%u_%u_%d_%ld_%lu",
            adv_data.unitid_created_time,
            adv_data.boost_exit_status,
            adv_data.boost_info.is_boost_adv,
            adv_data.boost_target_effect,
            adv_data.entity_id_new);
        general_add_k_field(q_ctx, kstr_list, "cbs", cold_boost_info_str);
    }

    if (g_switches_on(new_boost_spend_budget_into_k)) {
        bsl::string boost_info_str;
        boost_info_str.appendf("%d", adv_data.new_boost_spend_budget);
        general_add_k_field(q_ctx, kstr_list, "bsb", boost_info_str);
    }

    if (g_switches_on(os_version_into_k)) {
        std::string ov_key = "ov";
        std::string os_version = td._os_version;
        if (td.kfield_keys_info_map.find(ov_key) != td.kfield_keys_info_map.end()) {
            int ov_key_max_len = td.kfield_keys_info_map[ov_key].max_value_length;
            if (os_version.size() > ov_key_max_len) {
                os_version = os_version.substr(0, ov_key_max_len);
                CDEBUG_LOG("os_version sub str fnl res[%s]", os_version.c_str());
            }
        }
        bsl::string ov_str;
        ov_str.appendf("%s", os_version.c_str());
        general_add_k_field(q_ctx, kstr_list, ov_key, ov_str);
    }

    kstr_list.appendf("pt=%u%c", adv_data.product_type, ASPLOG_KFIELD_SEPERATOR);

    kstr_list.appendf("position=%u%c", adv_data.position, ASPLOG_KFIELD_SEPERATOR);

    kstr_list.appendf("position_change_reason=%u%c", adv_data.position_change_reason, ASPLOG_KFIELD_SEPERATOR);

    kstr_list.appendf("ori_mt=%u%c", adv_data.ori_mt_id, ASPLOG_KFIELD_SEPERATOR);

    if (g_switches_on(enable_one_click_lift)) {
        kstr_list.appendf("mt_pt=%u%c", (uint32_t)adv_data.mt_pt, ASPLOG_KFIELD_SEPERATOR);
    } else {
        /*样式转置标识进计费日志，用于消费统计*/
        kstr_list.appendf("mt_pt=%u%c", (uint32_t)adv_data.mt_product_type, ASPLOG_KFIELD_SEPERATOR);
    }

    kstr_list.appendf("acct=%s%c", aspreq_data.acct, ASPLOG_KFIELD_SEPERATOR);
    if (g_switches_on(cuid_to_dccd_on)){
        kstr_list.appendf("dccd=%s%c", aspreq_data.mob_cuid, ASPLOG_KFIELD_SEPERATOR);
    } else {
        kstr_list.appendf("dccd=%s%c", aspreq_data.dc_cuid, ASPLOG_KFIELD_SEPERATOR);
    }
    kstr_list.appendf("dcrp=%s%c", aspreq_data.dc_req_pkg, ASPLOG_KFIELD_SEPERATOR);
    kstr_list.appendf("devtp=%s%c", aspreq_data.dev_tp, ASPLOG_KFIELD_SEPERATOR);
    kstr_list.appendf("sn=%s%c", aspreq_data.sn, ASPLOG_KFIELD_SEPERATOR);
    kstr_list.appendf("prod=%s%c", aspreq_data.prod, ASPLOG_KFIELD_SEPERATOR);

    if (g_switches_on(ocpc_lab_status_into_log)) {
        kstr_list.appendf("ocpc_lab_status=%u%c", adv_data.ocpc_lab_status, ASPLOG_KFIELD_SEPERATOR);
    }
    if (g_switches_on(add_ctrq_into_k)) {
        bsl::string ctrq_str;
        ctrq_str.appendf("%u", adv_data.orig_ctrq);
        general_add_k_field(q_ctx, kstr_list, "ctr", ctrq_str);
        
        bsl::string ubmq_str;
        ubmq_str.appendf("%u", adv_data.ubmq);
        general_add_k_field(q_ctx, kstr_list, "ubm", ubmq_str);
    }
    
    if (g_switches_on(bes_add_remain_deeproiq_log)) {
        bsl::string bes_remainq_str;
        bes_remainq_str.appendf("%u", adv_data.remain_deeproiq);
        general_add_k_field(q_ctx, kstr_list, "bdr", bes_remainq_str);
    }
    
    if(g_switches_on(add_ocpc_feedback_ovl)) {
        if (g_switches_on(feedback_distinguish_low_epvq) && 
                g_switches_on(predictor_degraded_by_epvq) && td.elastic_manager.flow_degraded_desc() == NULL) {
            CDEBUG_LOG("predictor_degraded_by_epvq high epvq flow do not need ocpc_feedback_ovl");
        } else {
            bsl::string ocpc_ovl_str;
            ocpc_ovl_str.appendf("%u", PD()->global_params_conf->bes_ocpc_feedback_ovl());
            general_add_k_field(q_ctx, kstr_list, "bes", ocpc_ovl_str);
        }
    }

    if(g_switches_on(add_adx_feedback_ovl)) {
        bsl::string adx_ovl_str;
        adx_ovl_str.appendf("%u", PD()->global_params_conf->bes_adx_feedback_ovl());
        general_add_k_field(q_ctx, kstr_list, "adx", adx_ovl_str);
        CDEBUG_LOG("adv idea_id[%lu] add bes_adx_feedback_ovl[%u]", adv_data.idea_id,
               PD()->global_params_conf->bes_adx_feedback_ovl());
    }

    if(g_switches_on(add_adx_ctrqcali_ovl)) {
        bsl::string adx_ctrqcali_ovl_str;
        adx_ctrqcali_ovl_str.appendf("%u", PD()->global_params_conf->bes_adx_ctrqcali_ovl());
        general_add_k_field(q_ctx, kstr_list, "adq", adx_ctrqcali_ovl_str);
        CDEBUG_LOG("adv idea_id[%lu] add bes_adx_ctrqcali_ovl[%u]", adv_data.idea_id,
               PD()->global_params_conf->bes_adx_ctrqcali_ovl());
    }
    

    // bes_mvp_str 迁移下字段
    if (g_switches_on(bes_mvp_update_v8)) {
        bsl::string bes_mvp_str;
        if (g_switches_on(mvp_add_boost_type_k_field)) {
            bes_mvp_str.appendf("%u", adv_data.bes_boost_info.bes_boost_type);
            CDEBUG_LOG("adv idea_id[%lu] add bes_boost_type[%u]",
                    adv_data.idea_id, adv_data.bes_boost_info.bes_boost_type);
        } else {
            bes_mvp_str.appendf("%d", adv_data.bes_mvp_cost_flag);
        }
        general_add_k_field(q_ctx, kstr_list, "mvp", bes_mvp_str);
        CDEBUG_LOG("adv idea_id[%lu] add is_bes_mvp[%u]",
                adv_data.idea_id, adv_data.bes_mvp_cost_flag);
    }

    if(g_switches_on(bes_mvp_update_v6)) {
        bsl::string user_bank_str;
        user_bank_str.appendf("%d", adv_data.user_bank);
        general_add_k_field(q_ctx, kstr_list, "buk", user_bank_str);
        CDEBUG_LOG("adv idea_id[%lu] add user_bank[%d]",
                adv_data.idea_id, adv_data.user_bank);
    }

    if(g_switches_on(add_mt_comp_level_kfield)) {
        bsl::string mt_comp_level_str;
        mt_comp_level_str.appendf("%u", adv_data.mt_comp_level);
        general_add_k_field(q_ctx, kstr_list, "omp", mt_comp_level_str);
        CDEBUG_LOG("adv idea_id[%lu] add mt_comp_level[%u]",
                adv_data.idea_id, adv_data.mt_comp_level);
    }

    if(g_switches_on(enable_realtime_control_label)) {
        bsl::string realtime_control_label;
        realtime_control_label.appendf("%u", aspreq_data.realtime_control_label);
        general_add_k_field(q_ctx, kstr_list, "rcl", realtime_control_label);
        CDEBUG_LOG("add rcl[%u] to k filed", aspreq_data.realtime_control_label);
    }

    if(g_switches_on(enable_add_adjust_feedback)) {
        bsl::string adjust_feedback_str;
        adjust_feedback_str.appendf("%.2f", adv_data.reach_adjust);
        general_add_k_field(q_ctx, kstr_list, "raj", adjust_feedback_str);
        CDEBUG_LOG("adv idea_id[%lu] add reach_adjust[%.2f]",
                adv_data.idea_id, adv_data.reach_adjust);
    }

    // bidding专项-探量标识
    if(g_switches_on(bes_bidding_ee_v1)) {
        bsl::string ee_fc_label_str;
        ee_fc_label_str.appendf("%u", adv_data.ee_fc_label);
        general_add_k_field(q_ctx, kstr_list, "efl", ee_fc_label_str);
        CDEBUG_LOG("adv idea_id[%lu] add ee_fc_label[%u]", 
                adv_data.idea_id, adv_data.ee_fc_label);
    }
    
    if(g_switches_on(add_bes_cache_log)) {
        bsl::string cache_str;
        cache_str.appendf("%u", adv_data.is_bes_cache_adv);
        general_add_k_field(q_ctx, kstr_list, "bca", cache_str);
    }
    
    bsl::string ocpc_click_info;
    ocpc_click_info.appendf("%u#%u#%u#%u#%u#%u",
    adv_data.is_ocpc_click_bid, adv_data.is_hit_avg_convq_dict, adv_data.is_isite_flag,
    adv_data.wconvq, adv_data.avg_wconvq, adv_data.ocpc_click_mode);
    
    ocpc_click_info.appendf("#%0.3f", adv_data.convq_bid_ratio);
    ocpc_click_info.appendf("#%0.3f", adv_data.ecpc_bid_ratio);

    kstr_list.appendf("ocpc_click=%s%c", ocpc_click_info.c_str(), ASPLOG_KFIELD_SEPERATOR);

    //ftype
    kstr_list.appendf("ftype=%u%c", adv_data.ad_lib_src, ASPLOG_KFIELD_SEPERATOR);
    // raw_sid
    if (aspreq_data.raw_sid[0] != '\0') {
        kstr_list.appendf("rsr=%s_%d%c", aspreq_data.raw_sid, adv_data.rank-1, ASPLOG_KFIELD_SEPERATOR);
        CDEBUG_LOG("adv[%lu]'s k_field->rsr:[rsr=%s_%d]", adv_data.winfo_id, aspreq_data.raw_sid, adv_data.rank - 1);
    }
    else {
        CDEBUG_LOG("aspreq_data.raw_sid is NULL");
    }
    
    // bes req pic size
    if (g_switches_on(bes_req_pic_size)) {
        if (aspreq_data.bes_pic_height[0] != '\0' && aspreq_data.bes_pic_width[0] != '\0') {
            kstr_list.appendf("bpw=%s%c", aspreq_data.bes_pic_width, ASPLOG_KFIELD_SEPERATOR);
            kstr_list.appendf("bph=%s%c", aspreq_data.bes_pic_height, ASPLOG_KFIELD_SEPERATOR);
            CDEBUG_LOG("adv %lu k_field->bes_pic_height=%s", adv_data.winfo_id, aspreq_data.bes_pic_height);
            CDEBUG_LOG("adv %lu k_field->bes_pic_width=%s", adv_data.winfo_id, aspreq_data.bes_pic_width);
        }
    }

    if (g_switches_on(andersen_k_log)) {
        kstr_list.appendf("adsn_s=%u%c", adv_data.andersen_status, ASPLOG_KFIELD_SEPERATOR);
        kstr_list.appendf("adsn_is=%s%c",
                adv_data.andersen_image_source.c_str(), ASPLOG_KFIELD_SEPERATOR);
        CDEBUG_LOG("adv[%lu] add k_field ansn_s[%u], adsn_is[%s]",
                adv_data.idea_id, adv_data.andersen_status,
                adv_data.andersen_image_source.c_str());
    }

    if (g_switches_on(bes_media_level)) {
        kstr_list.appendf("bml=%u%c", aspreq_data.bes_media_level, ASPLOG_KFIELD_SEPERATOR);
        CDEBUG_LOG("adv[%lu] add bes_media_level[%u]",
                adv_data.idea_id, aspreq_data.bes_media_level);
    }

    if (g_switches_on(bes_media_package)) {
        kstr_list.appendf("mpt=%lu%c", adv_data.media_package_tag, ASPLOG_KFIELD_SEPERATOR);
        kstr_list.appendf("mptv=%u%c", adv_data.media_package_tag_version, ASPLOG_KFIELD_SEPERATOR);
        CDEBUG_LOG("mpt=[%lu] mptv=[%u]", adv_data.media_package_tag, adv_data.media_package_tag_version);
    }

    //add mac    
    if (g_switches_on(enable_parse_user_device_mac)) {
        kstr_list.appendf("mac5=%s%c", aspreq_data.mac_md5, ASPLOG_KFIELD_SEPERATOR);                
        CDEBUG_LOG("add mac_md5[%s] to k-filed", aspreq_data.mac_md5);
    }
    
    if (g_switches_on(url_wildcard_oaid)) {
        kstr_list.appendf("oa=%s%c", aspreq_data.oaid, ASPLOG_KFIELD_SEPERATOR);                
        CDEBUG_LOG("add oaid[%s] to k-filed", aspreq_data.oaid);
    }

    //根据afd下发标记 k域中增加ck标识
    if (g_switches_on(ck_anti_cheat)) {
        if (aspreq_data.is_add_anti_ck[0] == 0) {
            kstr_list.appendf("adck=0%c", ASPLOG_KFIELD_SEPERATOR);
            CDEBUG_LOG("dont get ck flag ,add 0 to k-filed");
        } else {
            kstr_list.appendf("adck=%s%c", aspreq_data.is_add_anti_ck, ASPLOG_KFIELD_SEPERATOR);
            CDEBUG_LOG("add anti_ck[%s] to k-filed", aspreq_data.is_add_anti_ck);
        }
    }

    kstr_list.appendf("lt=%u%c", aspreq_data.baidulite, ASPLOG_KFIELD_SEPERATOR);
    CDEBUG_LOG("adv[%lu] add baidulite[%u]",
            adv_data.idea_id, aspreq_data.baidulite);
    
    kstr_list.appendf("sc=%lu%c", aspreq_data.scene, ASPLOG_KFIELD_SEPERATOR);
    CDEBUG_LOG("adv[%lu] add scene[%lu]",
            adv_data.idea_id, aspreq_data.scene);
    
    uint32_t quality_level = aspreq_data.bes_stra.quality_level;
    if (aspreq_data.bes_stra.is_bes_level_req && quality_level != 0) {
        // bsl字段取值范围：[1, 2, 3] ，统计BES高中低质整体预算控制
        kstr_list.appendf("bsl=%u%c", quality_level, ASPLOG_KFIELD_SEPERATOR);
        CDEBUG_LOG("adv[%lu] add bsl[%u]", adv_data.idea_id, quality_level);
    }

    if ((aspreq_data.bes_stra.is_bes_level_req ||
                (aspreq_data.bes_stra.is_flow_level_req && g_switches_on(encourage_video_budget_control_level)))
            && quality_level != 0) {
        // bcn字段取值范围：[1, 2, 3 ...]，[1, 2, 3]分别代表的含义是统计cmatch_list1中的cmatch[低, 中, 高]质流量预算控制，
        // [4, 5, 6]...（需要申请新的budget_id）
        uint32_t cmatch = aspreq_data.cmatch[0];
        const std::string& bcn_cmatch_list1 = PD()->bes_level_strategy_conf->quality_level_budget_control().bcn_cmatch_list1();
        const std::string& bcn_cmatch_list2 = PD()->bes_level_strategy_conf->quality_level_budget_control().bcn_cmatch_list2();
        std::vector<uint32_t> bcn_list;
        if (is_src_in_config(bcn_cmatch_list1, cmatch)) {
            bcn_list.clear();
            bcn_list.push_back(BCN_CMATCH_LIST1_LOW_QUALITY);
            bcn_list.push_back(BCN_CMATCH_LIST1_MEDIUM_QUALITY);
            bcn_list.push_back(BCN_CMATCH_LIST1_HIGH_QUALITY);
        }
        else if (g_switches_on(encourage_video_budget_control_level) && is_src_in_config(bcn_cmatch_list2, cmatch)) {
            // 激励视频分level消费控制，bcn [4 5 6]
            bcn_list.clear();
            bcn_list.push_back(BCN_CMATCH_LIST2_LOW_QUALITY);
            bcn_list.push_back(BCN_CMATCH_LIST2_MEDIUM_QUALITY);
            bcn_list.push_back(BCN_CMATCH_LIST2_HIGH_QUALITY);
            CDEBUG_LOG("adv[%lu] quality_level[%u] before add bcn", adv_data.idea_id, quality_level);
        }
        // 新增cmatch_list在此处新增push_back即可,请保证bes_level_strategy和budget_control对应的cmatlist一致

        if (bcn_list.size() == 3) {
            switch (quality_level) {
                case LOW_QUALITY_LEVEL:
                    kstr_list.appendf("bcn=%u%c", bcn_list[0], ASPLOG_KFIELD_SEPERATOR);
                    CDEBUG_LOG("adv[%lu] add bcn[%u]", adv_data.idea_id, bcn_list[0]);
                    break;
                case MEDIUM_QUALITY_LEVEL:
                    kstr_list.appendf("bcn=%u%c", bcn_list[1], ASPLOG_KFIELD_SEPERATOR);
                    CDEBUG_LOG("adv[%lu] add bcn[%u]", adv_data.idea_id, bcn_list[1]);
                    break;
                case HIGH_QUALITY_LEVEL:
                    kstr_list.appendf("bcn=%u%c", bcn_list[2], ASPLOG_KFIELD_SEPERATOR);
                    CDEBUG_LOG("adv[%lu] add bcn[%u]", adv_data.idea_id, bcn_list[2]);
                    break;
                default:
                    break;
            }
        }
    }

    std::string target_url_str = adv_data.target_url;
    if (target_url_str.find("bd_vid") != std::string::npos) {
        adv_data.is_target_url_has_bdvid = true;
    }
    CDEBUG_LOG("is_target_url_has_bdvid is[%d]", adv_data.is_target_url_has_bdvid);

    bool need_add_oc = true; 
    if ((!adv_data.is_bdvid_replaced
                || !adv_data.is_target_url_has_bdvid)) {
        if (adv_data.trans_form == OCPC_XS_API) {
            kstr_list.appendf("oc=%d%c", 1, ASPLOG_KFIELD_SEPERATOR);
            CDEBUG_LOG("adv[%lu] add oc=1 for ocpc_xs_api[%u]",
                    adv_data.idea_id, adv_data.trans_form);            
            if (g_switches_on(add_oc_1_for_anti)) {
                need_add_oc = false;
            }
        }
    }
    // 为bcp广告主加 oc=1
    if (g_switches_on(add_oc_1_for_anti)) {
        if (need_add_oc && !adv_data.is_target_url_has_bdvid) { 
            if (BcpAuthUserid::seek(adv_data.user_id) != NULL) {
                kstr_list.appendf("oc=%d%c", 1, ASPLOG_KFIELD_SEPERATOR);
                CDEBUG_LOG("adv[%lu] add oc=1 for anti_bcp", adv_data.idea_id);       
            }
        }
    }
    
    kstr_list.appendf("videoid=%s%c", adv_data.videoid.c_str(), ASPLOG_KFIELD_SEPERATOR);
    CDEBUG_LOG("adv[%lu] add videoid[%s]",
            adv_data.idea_id, adv_data.videoid.c_str());

    kstr_list.appendf("besl=%u%c", td.aspreq_data.bes_stra.bes_level, ASPLOG_KFIELD_SEPERATOR);
    CDEBUG_LOG("adv[%lu] add bes_level=[%u]",
            adv_data.idea_id, td.aspreq_data.bes_stra.bes_level);

    kstr_list.appendf("isdl=%u%c", adv_data.is_deeplink, ASPLOG_KFIELD_SEPERATOR);
    kstr_list.appendf("oldl=%u%c", adv_data.only_deeplink, ASPLOG_KFIELD_SEPERATOR);
    CDEBUG_LOG("adv[%lu] add is_deeplink=[%u] only_deeplink=[%u]",
            adv_data.idea_id, adv_data.is_deeplink, adv_data.only_deeplink);
    
    if (g_switches_on(idea_open_flag_record)) {
        kstr_list.appendf("ideaof=%lu%c", adv_data.idea_open_flag, ASPLOG_KFIELD_SEPERATOR);
        CDEBUG_LOG("adv[%lu] add idea_open_flag[%lu]",
                adv_data.idea_id, adv_data.idea_open_flag);
    }

    if (g_switches_on(program_idea)) {
        if (g_switches_on(prog_super_framework)) {
            kstr_list.appendf("progadv=%d%c", adv_data.is_program_idea | adv_data.is_prog_adv, ASPLOG_KFIELD_SEPERATOR);
            CDEBUG_LOG("adv[%lu] add program_adv_flag[%d] is_program_idea[%d] is_prog_adv[%d]",
                    adv_data.idea_id, adv_data.is_program_idea | adv_data.is_prog_adv, 
                    adv_data.is_program_idea, adv_data.is_prog_adv);
        } else {
            kstr_list.appendf("progadv=%d%c", adv_data.is_program_idea, ASPLOG_KFIELD_SEPERATOR);
            CDEBUG_LOG("adv[%lu] add program_adv_flag[%d]",
                    adv_data.idea_id, adv_data.is_program_idea);
        }
    }
    
    if (g_switches_on(is_feed_async_ad)) {
        kstr_list.appendf("asy=%u%c", aspreq_data.is_feed_async_ad, ASPLOG_KFIELD_SEPERATOR);
        CDEBUG_LOG("adv[%lu] is feed_async_ad[%u]",
             adv_data.idea_id, aspreq_data.is_feed_async_ad);
    }
    if (g_switches_on(beid_on) && aspreq_data.beid[0] != '\0') {
        kstr_list.appendf("beid=%s%c", aspreq_data.beid, ASPLOG_KFIELD_SEPERATOR);
        CDEBUG_LOG("adv[%lu] add beid[%s]",adv_data.idea_id, aspreq_data.beid);	
    }
    if (g_switches_on(adx_jifang_on) && aspreq_data.adx_jifang[0] != '\0') {
        kstr_list.appendf("mr=%s%c", aspreq_data.adx_jifang, ASPLOG_KFIELD_SEPERATOR);
        CDEBUG_LOG("adv[%lu] add adx_jifang[%s]",adv_data.idea_id, aspreq_data.adx_jifang);	
    }
    kstr_list.appendf("adpw=%u%c", adv_data.ad_pic_width, ASPLOG_KFIELD_SEPERATOR);
    kstr_list.appendf("adph=%u%c", adv_data.ad_pic_height, ASPLOG_KFIELD_SEPERATOR);
    CDEBUG_LOG("adv[%lu] add ad_pic_width[%u], ad_pic_height[%u]",
            adv_data.idea_id, adv_data.ad_pic_width, adv_data.ad_pic_height);

    if (g_switches_on(add_isp_to_kfield)) {
        kstr_list.appendf("isp=%s%c",  PD()->self_isp(), ASPLOG_KFIELD_SEPERATOR);
        CDEBUG_LOG("adv[%lu] add module isp[%s]",
                adv_data.idea_id, PD()->self_isp());
    }
    kstr_list.appendf("hslg=%u%c",  adv_data.has_league, ASPLOG_KFIELD_SEPERATOR);
    CDEBUG_LOG("adv[%lu] add has_league[%u] to k_field",
            adv_data.idea_id, adv_data.has_league);
    // app_info from bs
    kstr_list.appendf("1=%s%c",  adv_data.app_pkg.c_str(), ASPLOG_KFIELD_SEPERATOR);
    // android_id and device_id from afd
    kstr_list.appendf("2=%s%c",  aspreq_data.android_id, ASPLOG_KFIELD_SEPERATOR);
    kstr_list.appendf("3=%s%c",  aspreq_data.device_id, ASPLOG_KFIELD_SEPERATOR);
    CDEBUG_LOG("add app_pkg[%s] android_id[%s] device_id[%s] to k_field",
            adv_data.app_pkg.c_str(), aspreq_data.android_id, aspreq_data.device_id);
    //mobile_model
    if (strlen(aspreq_data.mobile_model) <= 20) {//长度20以内才打，太长的不打点
        kstr_list.appendf("4=%s%c",  aspreq_data.mobile_model, ASPLOG_KFIELD_SEPERATOR);
        CDEBUG_LOG("adv[%lu] add mobile_model[%s] to k_field",
                adv_data.idea_id, aspreq_data.mobile_model);
    } 

    if (g_switches_on(media_id_update_in_kfield) && adv_data.replaced_media_id != 0) {
        kstr_list.appendf("5=%lu%c", adv_data.replaced_media_id, ASPLOG_KFIELD_SEPERATOR);
        CDEBUG_LOG("add media_id_by_user[%lu] into k_fields",adv_data.replaced_media_id);
    } else {
        kstr_list.appendf("5=%lu%c", aspreq_data.media_id, ASPLOG_KFIELD_SEPERATOR);
        CDEBUG_LOG("add media_id[%lu] into k_fields",aspreq_data.media_id);
    }
    
    if (g_switches_on(program_idea_ele_print_control)) { 
        // 保证视频样式仅打印视频元素，图文样式仅打印图片元素
        if (is_video_mtid(adv_data.mt_id)) {
            CDEBUG_LOG("prog idea ele print pic ori csid64_size[%u], pic_id_size[%u]",
                    adv_data.pic_csid64.size(), adv_data.program_pic_id.size());
            adv_data.program_pic_id.clear();
            if (g_switches_on(prog_super_framework) && adv_data.is_prog_adv) {
                adv_data.program_video_id = adv_data.media_element_id;
                adv_data.program_video_sign = adv_data.video_sign;
            }
        } else {
            CDEBUG_LOG("prog idea ele print video ori video_sign[%lu], video_id[%lu]",
                    adv_data.program_video_sign, adv_data.program_video_id);
            adv_data.program_video_id = 0;
            if (g_switches_on(prog_super_framework) && adv_data.is_prog_adv) {
                adv_data.program_pic_id.clear();
                adv_data.program_pic_id.push_back(adv_data.media_element_id);
            }
        }
    }

    if (g_switches_on(prog_super_framework) && adv_data.is_prog_adv) {
        adv_data.program_title_id  = adv_data.title_element_id;
        adv_data.program_video_sign = adv_data.video_sign;
        kstr_list.appendf("6=%lu%c", adv_data.program_video_sign, ASPLOG_KFIELD_SEPERATOR);
        kstr_list.appendf("7=%u%c", adv_data.program_strategy, ASPLOG_KFIELD_SEPERATOR);
        kstr_list.appendf("8=%lu%c", adv_data.program_video_id, ASPLOG_KFIELD_SEPERATOR);
        CDEBUG_LOG("prog_super_framework kfield add program_video_sign[%lu], program_strategy[%u], program_video_id[%lu]",
                adv_data.program_video_sign, adv_data.program_strategy, adv_data.program_video_id);
    } else {
        if (g_switches_on(program_idea_k_filed)) {
            kstr_list.appendf("6=%lu%c", adv_data.program_video_sign, ASPLOG_KFIELD_SEPERATOR);
            uint32_t prog_strategy = adv_data.program_strategy;
            if (g_switches_on(program_architecture_master_base)
             && g_switches_on(arch_master_reset_prog_strategy_print_log)) {
                // 二进制1~10为用于存储原program_strategy值，11~20位存储建筑大师策略archi_tag值
                prog_strategy += adv_data.archi_tag << 10;
                CDEBUG_LOG("kstr adv[%lu] archi_tag[%u] prog_strategy ori_val[%u], reset_val[%u]",
                        adv_data.idea_id, adv_data.archi_tag, adv_data.program_strategy, prog_strategy);
            }
            kstr_list.appendf("7=%u%c", prog_strategy, ASPLOG_KFIELD_SEPERATOR);
            kstr_list.appendf("8=%lu%c", adv_data.program_video_id, ASPLOG_KFIELD_SEPERATOR);
        }
    }

	kstr_list.appendf("9=%s%c", td.user_source, ASPLOG_KFIELD_SEPERATOR);
	CDEBUG_LOG("add user_source[%s] into k_fields", td.user_source);
    
    //nsk这个k已经被组件样式计费串占用，请不要在后续k域增加这个key
    //这里的打点，prog_super_framework自动兼容，不用修改
    if (g_switches_on(kf_add_prog_ele_id)) {
        bsl::string prog_pic_id_str;
        bsl::string prog_csid_str;
        for (uint32_t i = 0; i < adv_data.program_pic_id.size(); ++i) {
            if (i == 0) {
                prog_pic_id_str.appendf("%lu", adv_data.program_pic_id[i]);
            } else {
                prog_pic_id_str.appendf(",%lu", adv_data.program_pic_id[i]);
            }
            CDEBUG_LOG("add program pic id[%lu]", adv_data.program_pic_id[i]);
        }
        for (uint32_t i = 0; i < adv_data.pic_csid64.size(); ++i) {
            if (i == 0) {
                prog_csid_str.appendf("%lu", adv_data.pic_csid64[i]);
            } else {
                prog_csid_str.appendf(",%lu", adv_data.pic_csid64[i]);
            }
            CDEBUG_LOG("add program pic id[%lu]", adv_data.pic_csid64[i]);
        }

        if (!g_switches_on(unable_add_prog_sign)) {
            kstr_list.appendf("prog_ts=%lu%c", adv_data.title_sign, ASPLOG_KFIELD_SEPERATOR);
            kstr_list.appendf("prog_ps=%s%c", prog_csid_str.c_str(), ASPLOG_KFIELD_SEPERATOR);
        }
        
        kstr_list.appendf("prog_ti=%lu%c", adv_data.program_title_id, ASPLOG_KFIELD_SEPERATOR);
        kstr_list.appendf("prog_pi=%s%c", prog_pic_id_str.c_str(), ASPLOG_KFIELD_SEPERATOR);
        // prog_comb_id 生成逻辑前移
        if (!g_switches_on(add_prog_combid_cardwild)) {
            char prog_comb_str[MAX_FEA_KEY];
            if (!g_switches_on(fix_video_comb)) {
                snprintf(prog_comb_str, MAX_FEA_KEY, "%lu#%s", adv_data.program_title_id, prog_pic_id_str.c_str());
            } else {
                if (is_video_mtid(adv_data.mt_id)) {
                    snprintf(prog_comb_str, MAX_FEA_KEY, "%lu#%lu", adv_data.program_title_id, adv_data.program_video_id);
                } else {
                    snprintf(prog_comb_str, MAX_FEA_KEY, "%lu#%s", adv_data.program_title_id, prog_pic_id_str.c_str());
                }
            }

            uint32_t prog_comb_sign_tmp[2];

            creat_sign_fs64(prog_comb_str, strlen(prog_comb_str),
                &prog_comb_sign_tmp[0], &prog_comb_sign_tmp[1]);
            adv_data.prog_comb_id = ((uint64_t)(prog_comb_sign_tmp[0]) << 32) | prog_comb_sign_tmp[1];
        }
        kstr_list.appendf("pci=%lu%c", adv_data.prog_comb_id, ASPLOG_KFIELD_SEPERATOR);
        CDEBUG_LOG("kfield add prog_comb_id[%lu]", adv_data.prog_comb_id);
    }

    if (g_switches_on(prog_super_framework)) {
        bsl::string com_idea_id_str;
        com_idea_id_str.appendf("%lu", adv_data.com_idea_id);
        general_add_k_field(q_ctx, kstr_list, "cii", com_idea_id_str);
    }
    
    bsl::string sjh_appid_str;
    sjh_appid_str.appendf("%d", adv_data.sjh_appid);
    //是否要在bes或非bes上打点，可以在配置中写
    //传入的最后一个参数是bsl::string
    general_add_k_field(q_ctx, kstr_list, "sjh", sjh_appid_str);

    if (g_switches_on(enable_bes_scene)) {
        bsl::string sce_bes_str;
        sce_bes_str.appendf("%d", aspreq_data.bes_scene);
        general_add_k_field(q_ctx, kstr_list, "sce", sce_bes_str);
    }

    if (g_switches_on(enable_rec_reason_k_field)) {
        bsl::string rec_reason_k_field_value;
        rec_reason_k_field_value.appendf("%lu", adv_data.rec_reason_sign);
        general_add_k_field(q_ctx, kstr_list, "rrs", rec_reason_k_field_value);
    }
    
    if (g_switches_on(enable_bes_sg_into_k_field)
            && !td.aspreq_data.bes_scene_group_list.empty()) {
        general_add_k_field(q_ctx, kstr_list, "sg", 
                bsl::string().appendf("%d", aspreq_data.bes_scene_group_list[0]));
    }

    if (g_switches_on(enable_bid_source_into_log)) {
        bsl::string bid_source_str;
        bid_source_str.appendf("%u", adv_data.bid_source);
        general_add_k_field(q_ctx, kstr_list, "bs", bid_source_str);
        CDEBUG_LOG("adv[%lu] add bid_source[%u]",
                adv_data.unit_id, adv_data.bid_source);
    }

    if (g_switches_on(add_attribute_list)) {
        bsl::string attribute_list_str;
        attribute_list_str.appendf("%u", adv_data.attribute_list);
        general_add_k_field(q_ctx, kstr_list, "att", attribute_list_str);
        CDEBUG_LOG("adv[%lu] add attribute_list[%u]",
                adv_data.idea_id, adv_data.attribute_list);
    }
    if (g_switches_on(eshow_attribution_add_log)) {
        bsl::string eshow_convq_list_str;
        eshow_convq_list_str.appendf("%lu", adv_data.eshow_convq);
        general_add_k_field(q_ctx, kstr_list, "ecq", eshow_convq_list_str);
        CDEBUG_LOG("adv[%lu] add eshow_convq[%lu]",
                adv_data.idea_id, adv_data.eshow_convq);
    }

    if (g_switches_on(add_autobid_obid_to_logfix)) {

        bsl::string autobid_obidinfo_str;
        if (adv_data.is_auto_bid) {
            autobid_obidinfo_str.appendf("%lu_%lu",
            adv_data.orig_auto_bid_upper_bound, adv_data.orig_auto_bid_deep_upper_bound);
        } else {
            autobid_obidinfo_str = "0_0";
        }
        general_add_k_field(q_ctx, kstr_list, "aut", autobid_obidinfo_str);
        CDEBUG_LOG("adv[%lu] add orig_auto_bid_upper_bound[%lu] and orig_auto_bid_deep_upper_bound[%lu] autobid_obidinfo_str[%s]",
                adv_data.unit_id, adv_data.orig_auto_bid_upper_bound, adv_data.orig_auto_bid_deep_upper_bound, 
                autobid_obidinfo_str.c_str());
    } else if (g_switches_on(add_autobid_obid_to_log)) {
 
        bsl::string autobid_obidinfo_str;
        autobid_obidinfo_str = "0_0";
        if (adv_data.is_auto_bid) {
            autobid_obidinfo_str.appendf("%lu_%lu",
            adv_data.orig_auto_bid_upper_bound, adv_data.orig_auto_bid_deep_upper_bound);
        } 
        general_add_k_field(q_ctx, kstr_list, "aut", autobid_obidinfo_str);
        CDEBUG_LOG("adv[%lu] add orig_auto_bid_upper_bound[%lu] and orig_auto_bid_deep_upper_bound[%lu]",
                adv_data.unit_id, adv_data.orig_auto_bid_upper_bound, adv_data.orig_auto_bid_deep_upper_bound);
    }

    if (g_switches_on(xiaoyouxi_mini_app_hostid)) {
        std::string mini_app_hostid_srcids = PD()->global_params_conf->mini_app_hostid_srcids();
        int src_id = adv_data.src_id;
        if (is_src_in_config(mini_app_hostid_srcids, src_id)) {
            kstr_list.appendf("hid=%d%c", aspreq_data.mini_app_hostid, ASPLOG_KFIELD_SEPERATOR);
            CDEBUG_LOG("cm[%d] hid[%lu] add in k_field", adv_data.cmatch, aspreq_data.mini_app_hostid);
        }
    }

    if (g_switches_on(xiaoyouxi_mininame)) {
        std::string mini_app_hostid_srcids = PD()->global_params_conf->mini_app_hostid_srcids();
        int src_id = adv_data.src_id;
        if (is_src_in_config(mini_app_hostid_srcids, src_id)) {
            kstr_list.appendf("hn=%s%c", aspreq_data.mini_name.c_str(), ASPLOG_KFIELD_SEPERATOR);
            CDEBUG_LOG("cm[%d] mininame[%s] add in k_field", adv_data.cmatch, aspreq_data.mini_name.c_str());
        }
    }

    if (g_switches_on(kfield_add_supid)) {
        kstr_list.appendf("supid=%s%c", aspreq_data.supid, ASPLOG_KFIELD_SEPERATOR);
        CDEBUG_LOG("kfield add supid[%s]", aspreq_data.supid);
    }
    
    if (g_switches_on(enable_risk_trade) && adv_data.risk_control_trade_id != 0) {
        kstr_list.appendf("rtid=%u%c", adv_data.risk_control_trade_id, ASPLOG_KFIELD_SEPERATOR);
        CDEBUG_LOG("kfield add risk_control_trade_id[%u]", adv_data.risk_control_trade_id);
    }

    if (g_switches_on(budget_exp)) {
        kstr_list.appendf("butag=%u%c", aspreq_data.budget_bucket_id, ASPLOG_KFIELD_SEPERATOR);
        CDEBUG_LOG("butag=%u", aspreq_data.budget_bucket_id);
    }
    bsl::string is_bcp = "0";
    if (BcpAuthUserid::seek(adv_data.user_id) != NULL) {
        is_bcp = "1";
    } 
    general_add_k_field(q_ctx, kstr_list, "bcp", is_bcp);
    CDEBUG_LOG("kfield add bcp=%s", is_bcp.c_str());

    kstr_list.appendf("net=%u%c", aspreq_data.nettype, ASPLOG_KFIELD_SEPERATOR);
    CDEBUG_LOG("kfield add net=%u", aspreq_data.nettype);
    
    bsl::string is_rta;
    is_rta.appendf("%lu", adv_data.is_rta);
    general_add_k_field(q_ctx, kstr_list, "rta", is_rta); 
    CDEBUG_LOG("kfield add rta[%u]", adv_data.is_rta);
    
    if (g_switches_on(add_rta_status_k_field)) {
        bsl::string rta_status;
        rta_status.appendf("%lu", adv_data.rta_status);
        general_add_k_field(q_ctx, kstr_list, "rts", rta_status); 
        CDEBUG_LOG("kfield add rts[%u]", adv_data.rta_status);
    }

    if (g_switches_on(add_paid_k_field)) {
        bsl::string paid;
        paid.appendf("%s", td.paid.c_str());
        general_add_k_field(q_ctx, kstr_list, "pad", paid); 
        CDEBUG_LOG("kfield add pad[%s]", td.paid.c_str());
    }

    if (g_switches_on(enable_rta_obid_value)) {
        bsl::string ori_ocpc_bid;
        ori_ocpc_bid.appendf("%lu", adv_data.ori_ocpc_bid);
        general_add_k_field(q_ctx, kstr_list, "oob", ori_ocpc_bid); 
        CDEBUG_LOG("kfield add oob[%u]", adv_data.ori_ocpc_bid);
        bsl::string rta_bid_type;
        rta_bid_type.appendf("%lu", adv_data.rta_bid_type);
        general_add_k_field(q_ctx, kstr_list, "rbt", rta_bid_type); 
        CDEBUG_LOG("kfield add rbt[%u]", adv_data.rta_bid_type);
        if (g_switches_on(enable_feed_rta_bid_type) || g_switches_on(support_rta_cpc_bid)) {
            bsl::string rta_origin_bid;
            rta_origin_bid.appendf("%lu", adv_data.rta_origin_bid);
            general_add_k_field(q_ctx, kstr_list, "rob", rta_origin_bid); 
            CDEBUG_LOG("kfield add rob[%lu]", adv_data.rta_origin_bid);
        }
    }
    if (g_switches_on(bes_update_rta_bid_rise)) {
        bsl::string rta_bid_rise;
        rta_bid_rise.appendf("%.3f", adv_data.rta_bid_rise);
        general_add_k_field(q_ctx, kstr_list, "rbr", rta_bid_rise); 
        CDEBUG_LOG("kfield add rbr[%.3f]", adv_data.rta_bid_rise);
    }
    if (g_switches_on(enable_rta_exp_id)) {
        bsl::string rta_expid;
        rta_expid.appendf("%u", adv_data.rta_expid);
        general_add_k_field(q_ctx, kstr_list, "rex", rta_expid); 
        CDEBUG_LOG("kfield add rex[%u]", adv_data.rta_expid);
    }

    if (g_switches_on(url_wildcard_rta_convs_control)) {
        bsl::string rta_convs_control;
        rta_convs_control.appendf("%d", adv_data.rta_convs_control);
        general_add_k_field(q_ctx, kstr_list, "rcc", rta_convs_control); 
        CDEBUG_LOG("kfield add rcc[%d]", adv_data.rta_convs_control);
    }
    
    if (g_switches_on(add_bes_app_install_to_kfield)) {
        bsl::string bes_app_install;
        bes_app_install.appendf("%u", adv_data.bes_app_install);
        general_add_k_field(q_ctx, kstr_list, "bai", bes_app_install);
 
        bsl::string bes_app_install_bid_ratio;
        bes_app_install_bid_ratio.appendf("%.3f", adv_data.bes_app_install_bid_ratio);
        general_add_k_field(q_ctx, kstr_list, "bar", bes_app_install_bid_ratio);
        CDEBUG_LOG("kfield add adv[%lu] bes_app_install[%u] bes_app_install_bid_ratio[%.3f]",
                adv_data.user_id, adv_data.bes_app_install, adv_data.bes_app_install_bid_ratio);
    }
    
    //设备内存大小、设备扩展内存大小
    if (g_switches_on(add_device_memory_to_kfield)) {
        const cm::Mobile& mobile = aspreq_data.adx_trans_req.mobile();
        bsl::string device_memory_size;
        device_memory_size.appendf("%u", mobile.device_memory_size());
        general_add_k_field(q_ctx, kstr_list, "dms", device_memory_size);
        
        bsl::string device_extended_memory_size;
        device_extended_memory_size.appendf("%u", mobile.device_extended_memory_size());
        general_add_k_field(q_ctx, kstr_list, "dem", device_extended_memory_size);
        CDEBUG_LOG("kfield add adv[%lu] device_memory_size[%u] device_extended_memory_size[%u]", 
                adv_data.user_id, mobile.device_memory_size(), mobile.device_extended_memory_size());
    }

    //pv的cpc直接出价、ocpc广告调价ratio
    if (g_switches_on(bes_rta_bid_adv_adjust)) {
        bsl::string pv_cpc_rta_bid;
        pv_cpc_rta_bid.appendf("%u", td.pv_cpc_rta_bid);
        general_add_k_field(q_ctx, kstr_list, "crb", pv_cpc_rta_bid);
        
        bsl::string rta_bid_ratio;
        rta_bid_ratio.appendf("%.3f", adv_data.rta_bid_ratio);
        general_add_k_field(q_ctx, kstr_list, "rbo", rta_bid_ratio);
        CDEBUG_LOG("kfield add adv[%lu] pv_cpc_rta_bid[%u] rta_bid_ratio[%.3f]", 
                adv_data.user_id, td.pv_cpc_rta_bid, adv_data.rta_bid_ratio);
    }
    //rta分档溢价系数
    if (g_switches_on(enable_bes_rta_adjust_ratio)) {
        bsl::string rta_adjust_ratio;
        rta_adjust_ratio.appendf("%.3f", adv_data.bes_rta_adjust_ratio);
        general_add_k_field(q_ctx, kstr_list, "rar", rta_adjust_ratio);
        CDEBUG_LOG("kfield add adv[%lu] rta_adjust_ratio[%.3f]", adv_data.user_id, adv_data.bes_rta_adjust_ratio);
    }
    
    bsl::string is_bes_coldboot;
    is_bes_coldboot.appendf("%d", adv_data.is_bes_cold_boot);
    general_add_k_field(q_ctx, kstr_list, "bec", is_bes_coldboot);
    CDEBUG_LOG("kfield add bes coldboot[%d]", adv_data.is_bes_cold_boot);

    bsl::string bes_deviceid_pv;
    bes_deviceid_pv.appendf("%d", td.bes_deviceid_pv);
    general_add_k_field(q_ctx, kstr_list, "bdp", bes_deviceid_pv);
    CDEBUG_LOG("kfield add bes_deviceid_pv[%d]", td.bes_deviceid_pv); 
    
    bsl::string is_need_cpm_support;
    is_need_cpm_support.appendf("%d", adv_data.is_need_cpm_support);
    general_add_k_field(q_ctx, kstr_list, "bnc", is_need_cpm_support);
    bsl::string bes_support_type;
    bes_support_type.appendf("%d", adv_data.bes_support_type);
    general_add_k_field(q_ctx, kstr_list, "bse", bes_support_type);
    bsl::string bes_cpm_delta;
    bes_cpm_delta.appendf("%llu", adv_data.bes_cpm_delta);
    general_add_k_field(q_ctx, kstr_list, "bcd", bes_cpm_delta);
    CDEBUG_LOG("kfield add is_need_cpm_supportt[%d], "
            "bes_support_type[%d], bes_cpm_delta[%llu]", 
            adv_data.is_need_cpm_support, adv_data.bes_support_type,
            adv_data.bes_cpm_delta);

    if (td.aspreq_data.xiaochengxu_ad_fst_clk_t[0] != 0) {
        general_add_k_field(q_ctx, kstr_list, "cxt", td.aspreq_data.xiaochengxu_ad_fst_clk_t);
        CDEBUG_LOG("kfield add xcx_ad_fst_clk_time[%s]", td.aspreq_data.xiaochengxu_ad_fst_clk_t);
    } else {
        CDEBUG_LOG("xiaochengxu_ad_fst_clk_t is empty");
    }
    
    if (g_switches_on(bank_accont)) {
        bsl::string price_before_bank_accont_str;
        price_before_bank_accont_str.appendf("%u", adv_data.price_before_bank_accont);
        general_add_k_field(q_ctx, kstr_list, "bat", price_before_bank_accont_str);
    }
    
    if (g_switches_on(price_adjust_mode_to_k)) {
        bsl::string price_adjust_mode_str;
        price_adjust_mode_str.appendf("%u", adv_data.price_adjust_mode);
        general_add_k_field(q_ctx, kstr_list, "pam", price_adjust_mode_str);
    }

    if (g_switches_on(add_huichuan_fenlei_to_k_field)) {
        std::string hc_dasou_fenlei_srcids = PD()->global_params_conf->hc_dasou_fenlei_srcids();
        int src_id = adv_data.src_id;
        if (is_src_in_config(hc_dasou_fenlei_srcids, src_id)) {
            kstr_list.appendf("ssp2=%s%c", td.aspreq_data.fenlei_ssp2.c_str(), ASPLOG_KFIELD_SEPERATOR);
            kstr_list.appendf("ttp=%s%c", td.aspreq_data.fenlei_ttp.c_str(), ASPLOG_KFIELD_SEPERATOR);
            kstr_list.appendf("luranker_s=%s%c", td.aspreq_data.luranker_s.c_str(), ASPLOG_KFIELD_SEPERATOR);
            kstr_list.appendf("lus=%s%c", td.aspreq_data.fenlei_lus.c_str(), ASPLOG_KFIELD_SEPERATOR);
            kstr_list.appendf("lust=%s%c", td.aspreq_data.fenlei_lust.c_str(), ASPLOG_KFIELD_SEPERATOR);
            kstr_list.appendf("luct=%s%c", td.aspreq_data.fenlei_luct.c_str(), ASPLOG_KFIELD_SEPERATOR);
            kstr_list.appendf("tdid=%s%c", td.aspreq_data.fenlei_tdid.c_str(), ASPLOG_KFIELD_SEPERATOR);
            kstr_list.appendf("appsid=%s%c", td.aspreq_data.fenlei_appsid.c_str(), ASPLOG_KFIELD_SEPERATOR);
            kstr_list.appendf("sce=%s%c", td.aspreq_data.fenlei_sce.c_str(), ASPLOG_KFIELD_SEPERATOR);
            CDEBUG_LOG("kfield add huichuan_fenlei ssp2[%s] ttp[%s] luranker[%s] lus[%s] lust[%s] luct[%s] tdid[%s] appsid[%s] sce[%s]",
                td.aspreq_data.fenlei_ssp2.c_str(), td.aspreq_data.fenlei_ttp.c_str(), td.aspreq_data.luranker_s.c_str(), 
                td.aspreq_data.fenlei_lus.c_str(), td.aspreq_data.fenlei_lust.c_str(), td.aspreq_data.fenlei_luct.c_str(),
                td.aspreq_data.fenlei_tdid.c_str(), td.aspreq_data.fenlei_appsid.c_str(), td.aspreq_data.fenlei_sce.c_str());
        }
    }

    if (g_switches_on(add_fenlei_sg_to_k_field)) {
        const std::string& hc_fenlei_srcids = PD()->global_params_conf->hc_fenlei_srcids();
        int src_id = adv_data.src_id;
        if (is_src_in_config(hc_fenlei_srcids, src_id) && !td.aspreq_data.fenlei_sg.empty()) {
            kstr_list.appendf("sg=%s%c", td.aspreq_data.fenlei_sg.c_str(), ASPLOG_KFIELD_SEPERATOR);
            CDEBUG_LOG("kfield add huichuan_fenlei sg[%s]", td.aspreq_data.fenlei_sg.c_str());
        }
    }

    if (g_switches_on(eshop_tongtou_log_print) && adv_data.etrade == ESHOP_AD_SOURCE) {
        // 电商通投标记
        bsl::string tmp_str;
        tmp_str.appendf("%u", adv_data.etrade);
        general_add_k_field(q_ctx, kstr_list, "asr", tmp_str);

        // 通投流量标记(区分凤巢、原生)
        general_add_k_field(q_ctx, kstr_list, "esr", ESHOP_AD_FLOWTAG);
        CDEBUG_LOG("kfield add asr[%u] esr[2]", adv_data.etrade);

        // 度小店商品id
        if (!adv_data.dxd_product_id.empty()) {
            tmp_str.clear();
            tmp_str.appendf("%s", adv_data.dxd_product_id.c_str());
            general_add_k_field(q_ctx, kstr_list, "esp", tmp_str);
            CDEBUG_LOG("kfield add esp[%s]", adv_data.dxd_product_id.c_str());
        }

        // 主播id
         if (adv_data.is_live_room_ad) {
            tmp_str.clear();
            tmp_str.appendf("%lu", adv_data.passid);
            general_add_k_field(q_ctx, kstr_list, "aid", tmp_str);
            CDEBUG_LOG("kfield add aid[%lu]", adv_data.passid);
        }
    }

    if (g_switches_on(add_ecom_store_type_to_k_field) &&
        (g_switches_on(nad_enable_eshoptype) || adv_data.ad_type == PA_ECOMMENCE_STORE_CREATIVE_AD_TYPE
            || adv_data.ad_type == PA_ECOMMENCE_STORE_PRODUCT_AD_TYPE)) {
        bsl::string eshop_type;
        eshop_type.appendf("%s", adv_data.eshop_type.c_str());
        general_add_k_field(q_ctx, kstr_list, "est", eshop_type);
        CDEBUG_LOG("kfield add eshop_type[%s]", adv_data.eshop_type.c_str());
    }

    if (g_switches_on(add_small_app_key_to_k_field)) {
        CDEBUG_LOG("adv[%lu] add small_app_key to k_field", adv_data.idea_id);
        bsl::string small_app_key;
        small_app_key.appendf("%s", adv_data.smallapp_key.c_str());
        general_add_k_field(q_ctx, kstr_list, "smk", small_app_key);
        CDEBUG_LOG("kfield add small_app_key[%s]", adv_data.smallapp_key.c_str());
    }

    if (g_switches_on(enable_inherit_info_to_kfield) || g_switches_on(enable_one_click_inherit) 
        || g_switches_on(enable_one_click_inherit_only_q)) {
        bsl::string temp_str;
        temp_str.appendf("%u", adv_data.inherit_status);
        general_add_k_field(q_ctx, kstr_list, "hss", temp_str);
        CDEBUG_LOG("adv:%lu kfield add inherit_status:%u.", adv_data.idea_id, adv_data.inherit_status);
        CDEBUG_LOG("one_click_inherit adv:%lu kfield add inherit_status:%u.", adv_data.idea_id, adv_data.inherit_status);

        temp_str.clear();
        temp_str.appendf("%u", adv_data.inheritor_state);
        general_add_k_field(q_ctx, kstr_list, "hse", temp_str);
        CDEBUG_LOG("adv:%lu kfield add inheritor_state:%u.", adv_data.idea_id, adv_data.inheritor_state);
        CDEBUG_LOG("one_click_inherit adv:%lu kfield add inheritor_state:%u.", adv_data.idea_id, adv_data.inheritor_state);
    }
    
    if (g_switches_on(bes_add_feedback_agg_log)) {
        bsl::string feedback_agg_tag;
        feedback_agg_tag.appendf("%u", adv_data.feedback_agg_tag);
        
        bsl::string feedback_agg_id;
        feedback_agg_id.appendf("%lu", adv_data.feedback_agg_id);
        
        general_add_k_field(q_ctx, kstr_list, "fat", feedback_agg_tag);
        CDEBUG_LOG("adv[%lu] kfield add feedback_agg_tag[%u]", adv_data.unit_id, adv_data.feedback_agg_tag);

        general_add_k_field(q_ctx, kstr_list, "fai", feedback_agg_id);
        CDEBUG_LOG("adv[%lu] kfield add feedback_agg_id[%lu]", adv_data.unit_id, adv_data.feedback_agg_id);
    }
    
    if (g_switches_on(bes_projectid_kfield)) {
        bsl::string project_id;
        project_id.appendf("%lu", adv_data.project_id);
        
        general_add_k_field(q_ctx, kstr_list, "pro", project_id);
        CDEBUG_LOG("adv[%lu] kfield add projectid[%lu]", adv_data.unit_id, adv_data.project_id);
    }
    
    if (g_switches_on(enable_project_id_k_log) && (adv_data.project_id > 100)
            && (adv_data.plan_open_flag & 8) > 0) {
        bsl::string project_id_str;
        project_id_str.appendf("%d", adv_data.project_id);
        general_add_k_field(q_ctx, kstr_list, "pri", project_id_str);
        CDEBUG_LOG("kfield add pri[%d] adv_data.plan_open_flag[%lu]",
            adv_data.project_id, adv_data.plan_open_flag);
    }
    
    if (g_switches_on(bes_openflag_info_print)) {
        bsl::string open_flag_str;
        open_flag_str.appendf("%lu", adv_data.open_flag);
        general_add_k_field(q_ctx, kstr_list, "opf", open_flag_str);
        CDEBUG_LOG("kfield add opf[%s] adv_data.open_flag[%lu]",
                open_flag_str.c_str(), adv_data.open_flag);
    }

    if (g_switches_on(k_field_aix_pitcher)) {
        // 轻舸 ai 投手标记
        bsl::string aix_pitcher;
        aix_pitcher.appendf("%u", (adv_data.plan_open_flag & 16) > 0);
        general_add_k_field(q_ctx, kstr_list, "apr", aix_pitcher);
        CDEBUG_LOG("kfield add apr[%s]", aix_pitcher.c_str());
    }
    if (g_switches_on(k_field_project_id) && adv_data.project_id) {
        bsl::string project_id_str;
        project_id_str.appendf("%llu", adv_data.project_id);
        general_add_k_field(q_ctx, kstr_list, "prd", project_id_str);
        CDEBUG_LOG("kfield add prd[%s]", project_id_str.c_str());
    }

    if (g_switches_on(enable_product_id_bstype_k_log)) {
        if (adv_data.bstype >0 && adv_data.bstype < 9999) {
            bsl::string bstype_str;
            bstype_str.appendf("%lu", adv_data.bstype);
            general_add_k_field(q_ctx, kstr_list, "btp", bstype_str); // bstype
            CDEBUG_LOG("kfield add bstype: btp[%s]", bstype_str.c_str());
        }

        if ((adv_data.bstype == YUANSHENG_BS_TYPE || adv_data.bstype == RTA_BS_TYPE) 
                && !adv_data.dxd_product_id.empty()) {
            bsl::string product_id_str;
            product_id_str.appendf("%s", adv_data.dxd_product_id.c_str());
            general_add_k_field(q_ctx, kstr_list, "sdp", product_id_str); // sdpa product id
            CDEBUG_LOG("kfield add sdpa product id: sdp[%s]", adv_data.dxd_product_id.c_str());
        }
    }

    if (g_switches_on(enable_bes_adcpm_divid_v4)) {
        bsl::string ori_ad_cpm;
        if (adv_data.before_ee_adcpm == 0) {
            ori_ad_cpm.appendf("0_%lu", adv_data.ad_cpm);
        }
        else {
            ori_ad_cpm.appendf("1_%lu", adv_data.before_ee_adcpm);
        }
        general_add_k_field(q_ctx, kstr_list, "oac", ori_ad_cpm);
        CDEBUG_LOG("kfield add ori_ad_cpm: [%s]", ori_ad_cpm.c_str());

        bsl::string bes_tu_type;
        bes_tu_type.appendf("%u", td.bes_adcpm_flow_type);
        general_add_k_field(q_ctx, kstr_list, "btt", bes_tu_type);
        CDEBUG_LOG("kfield add bes_tu_type: [%s]", bes_tu_type.c_str());
    }

    if (g_switches_on(add_platform_info_to_kfield)) {
        general_add_k_field(q_ctx, kstr_list, "plt", PD()->self_platform());
        CDEBUG_LOG("adv kfield add plt=%s", PD()->self_platform());
    }

    if (g_switches_on(enable_one_click_lift)) {
        bsl::string lift_budget_str;
        lift_budget_str.appendf("%u_%llu", adv_data.is_one_click_lift_consume, adv_data.lift_budget_id);
        general_add_k_field(q_ctx, kstr_list, "lb", lift_budget_str);
        CDEBUG_LOG("one click lift adv:%lu kfield add lb:%s.", adv_data.plan_id, lift_budget_str.c_str());

        bsl::string lift_info;
        if (adv_data.is_enter_one_click_lift) {
            lift_info.appendf("%u_%.4f_%.4f_%.4f_%.4f_%lu", 
                adv_data.is_enter_one_click_lift,
                adv_data.one_click_lift_pid_ratio,
                adv_data.one_click_lift_personalized_ratio,
                adv_data.one_click_lift_reference_ratio,
                adv_data.one_click_lift_consume_ratio,
                adv_data.lift_budget);
        } else {
            lift_info.appendf("%u", adv_data.is_enter_one_click_lift);
        }
        general_add_k_field(q_ctx, kstr_list, "ocl", lift_info);
        CDEBUG_LOG("one click lift adv:%lu kfield add ocl:%s.", adv_data.plan_id, lift_info.c_str());
    }

    adv_data.k_field = std::string(kstr_list.c_str());
    if (g_switches_on(url_len_monitor)) {
        ubmonitor::monitor_record_general_value(q_ctx, adv_data.k_field.length() * 1.0, "k_field_len", "url_len");
    }
    CDEBUG_LOG("adv[%lu]'s k_field: %s", adv_data.winfo_id, adv_data.k_field.c_str());

    return 0;
}

int PostProcessModule::general_add_k_field(
        im::remix::QueryContext *q_ctx, 
        bsl::string& kstr_list, 
        std::string key, 
        bsl::string value_str) {
    CHECK_WARNING_RETURN(NULL != q_ctx);
    if (key.length() > K_FIELD_KEY_MAX_LEN) {
        //key的长度超长，不能大于K_FIELD_KEY_MAX_LEN = 3
        CFATAL_LOG("kfield key[%s] is too long!", key.c_str());
        return -1;
    }
    ThreadData& td = TD(q_ctx);
    if (td.kfield_keys_info_map.find(key) == td.kfield_keys_info_map.end()) {
        //配置里没有
        CFATAL_LOG("kfield key[%s] is not in conf!", key.c_str());
        return -1;
    }
    if (td.kfield_keys_info_map[key].max_value_length < value_str.length()) {
        //value超过配置的最大长度
        CFATAL_LOG("kfield key[%s] value[%s] is longer than maxlen in conf", key.c_str(), value_str.c_str());
        return -1;
    }
    //位运算初始一下，打点要区分bes还是非bes, 以后还可以加
    int tmp_kfield_flow_type = 0;
    tmp_kfield_flow_type |= 1 << KFIELD_FLOW_TYPE_BES;
    CDEBUG_LOG("tmp_kfield_flow_type = [%d]", tmp_kfield_flow_type);
    if ((td.kfield_keys_info_map[key].kfield_flow_type & tmp_kfield_flow_type) == 0) {
        return -1;
    }
    kstr_list.appendf("%s=%s%c", key.c_str(), value_str.c_str(), ASPLOG_KFIELD_SEPERATOR);
    CDEBUG_LOG("general add k_field[%s]=[%s]", key.c_str(), value_str.c_str());
    return 0;
}

int PostProcessModule::pack_general_rcv_url(
        im::remix::QueryContext *q_ctx, 
        advt_data_t& adv_data, 
        rcv_url_buf_t& general_url_buf,
        std::string general_url_head, 
        bsl::string ext_k_field,
        std::string& general_rcv_url) {
    CHECK_WARNING_RETURN(NULL != q_ctx);
    MriLatencyTracer mri_tracer(&MRI_PACK_GENERAL_RCV_URL);
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;

    std::string i_j_rcv_url = std::string(general_url_buf.result.buf);
    CDEBUG_LOG("general adv[%lu]'s i_j_rcv_url: %s", adv_data.winfo_id, adv_data.rcv_url.c_str());
    const char* rw_query = aspreq_data.original_query;

    // 计费串格式: 计费服务域名+i域+"."+j域+"."+k域
    // render 视情况追加ck域
    asp_nsp::sshell_t rcv_buffer(MAX_RCV_BUF_LEN);
    rcv_buffer.clear();
    const char* url_head = general_url_head.c_str();
    CDEBUG_LOG("general rcv_url_head:%s", url_head);

    // 填充计费头部
    if (rcv_buffer.printf("%s", url_head) < 0) {
        CWARNING_LOG("failed to fill in general rcv header ,winfoid[%lu]", adv_data.winfo_id);
        return -1;
    }

    // 拷贝i,j 域
    if (rcv_buffer.printf("%s", i_j_rcv_url.c_str()) < 0) {
        CWARNING_LOG("failed to fill general i and j field, winfoid[%lu]",
                adv_data.winfo_id);
        return -1;
    }

    // 填充k域字段----------------------------------
    asp_nsp::sshell_t im_k_buf(K_FIELD_BUF_LEN);

    // position,直接复用rank
    if (im_k_buf.printf("o=%d", adv_data.rank) < 0 ||
            im_k_buf.put_char('\0') < 0) {
        CWARNING_LOG("failed to put position for general k_filed,winfoid[%lu]",
                adv_data.winfo_id);
        return -1;
    }

    // query
    if (im_k_buf.printf("%s", "q=") < 0 ||
            im_k_buf.print_ctr_encode(rw_query) < 0 ||
            im_k_buf.put_char('\0') < 0) {
        CWARNING_LOG("failed to put query for general k_field, winfoid[%lu]",
                adv_data.winfo_id);
        return -1;
    }

    //开始添加feedas自定义k域
    char* p_ascii1 = NULL;
    // 因为涉及到改写分隔符,这里拷贝一份出来
    // 优化性能
    bsl::string bsl_k_field_copy = bsl::string(adv_data.k_field.c_str());
    if (ext_k_field != "") {
        bsl_k_field_copy.appendf("%s", ext_k_field.c_str());
    }
    std::string k_field_copy = std::string(bsl_k_field_copy.c_str());
    CDEBUG_LOG("k_field_copy:%s", k_field_copy.c_str());
    char* p_im_k = const_cast< char* >(k_field_copy.c_str());
    {
        while (p_im_k != NULL && *p_im_k != '\0') {
            p_ascii1 = strchr(p_im_k, '\1');
            if (p_ascii1 == NULL) {
                break;
            }
            *p_ascii1 = '\0';
            if (im_k_buf.printf("%s", p_im_k) < 0 ||
                    im_k_buf.put_char('\0') < 0) {
                CWARNING_LOG("failed to build general k_field from feedas, winfoid[%lu]",
                        adv_data.winfo_id);
                return -1;
            }
            p_im_k = p_ascii1 + 1;
        }

        if (p_im_k != NULL && *p_im_k != '\0') {
            if (im_k_buf.printf("%s", p_im_k) < 0 ||
                    im_k_buf.put_char('\0') < 0) {
                CWARNING_LOG("failed to build general k_field from feedas, winfoid[%lu]",
                        adv_data.winfo_id);
            }
        }
    }
    // k 域填充结束-------------------------------

    if (im_k_buf.printf("crc=%d", url_crc32(im_k_buf.start(), im_k_buf.get_length())) < 0) {
        CWARNING_LOG("faield to compute general k_field_crc, winfoid[%lu]",
                adv_data.winfo_id);
        return -1;
    }

    if (rcv_buffer.print_bc_base64_encode(im_k_buf.start(), im_k_buf.get_length()) < 0 ||
            rcv_buffer.put_char('\0') < 0) {
        CWARNING_LOG("failed to base64 encode general rcv buffer, winfoid[%lu]",
                adv_data.winfo_id);
        return -1;
    }
    // 广告general_rcv_url字段
    general_rcv_url = rcv_buffer.start();
    
    //根据afd下发标记，向计费串后追加ck
    if (g_switches_on(ck_anti_cheat)) {
        if (strcmp(aspreq_data.is_add_anti_ck, "1") == 0) {
            general_rcv_url += anti_ck_wildcard;
            CDEBUG_LOG("add ck [%s] to rcv_url", anti_ck_wildcard);
        }
    }
    CDEBUG_LOG("bes srcid[%d] skip add wd to rcv url", adv_data.src_id);

    //不要随便在线上打印warning日志,这里降级为DEBUG
    CDEBUG_LOG("adv[%ld] general_rcv_url[%s] ck", adv_data.idea_id, general_rcv_url.c_str());
    return 0;
}

int PostProcessModule::build_general_rcv_url_internal(
    im::remix::QueryContext *q_ctx,
    advt_data_t& adv_data,
    rcv_url_buf_t& general_url_buf,
    std::string general_url_head,
    std::string general_target_url,
    bsl::string ext_k_field,
    uint32_t rcv_type,
    std::string& general_rcv_url) {
    CHECK_WARNING_RETURN(NULL != q_ctx);
    
    CDEBUG_LOG("adv_idea[%lu] build_general_rcv_url_internal start", adv_data.idea_id);
    if (build_rcv_url_i(q_ctx, adv_data, general_url_buf, rcv_type) < 0) {
        CWARNING_LOG("failed to build general i-field for adv[%lu]", adv_data.winfo_id);
        return -1;
    }

    if (build_general_rcv_url_j(q_ctx, adv_data, general_url_buf, general_target_url) < 0) {
        CWARNING_LOG("failed to build general j-field for adv[%lu]", adv_data.winfo_id);
        return -1;
    }

    if (pack_general_rcv_url(q_ctx, adv_data, general_url_buf, 
                general_url_head, ext_k_field, general_rcv_url) < 0) {
        CWARNING_LOG("failed to pack general rcv_url for adv[%lu]", adv_data.winfo_id);
        return -1;
    }
    return 0;
}

int PostProcessModule::build_general_rcv_url(
    im::remix::QueryContext *q_ctx,
    advt_data_t& adv_data,
    rcv_url_buf_t& general_url_buf,
    std::string general_url_head,
    std::string general_target_url,
    bsl::string ext_k_field,
    uint32_t rcv_type,
    std::string& general_rcv_url,
    const rcv_url_name_t& rcv_url_name) {
        int ret = build_general_rcv_url_internal(
            q_ctx, adv_data, general_url_buf, general_url_head, general_target_url, ext_k_field, rcv_type, general_rcv_url);

        if (ret != 0) {
            CWARNING_LOG("failed to build general rcv_url for adv[%lu]", adv_data.winfo_id);
            return ret;
        }

        ret = try_set_rcv_pass_through(q_ctx, adv_data, general_url_buf, rcv_url_name);
        if (ret < 0) {
            CWARNING_LOG("failed to set_rcv_pass_through for adv[%lu]_[%lu]",
                    adv_data.winfo_id, adv_data.idea_id);
        }

        return ret;
}

int PostProcessModule::try_set_rcv_pass_through(
        im::remix::QueryContext* q_ctx,
        advt_data_t& adv_data,
        rcv_url_buf_t& general_url_buf,
        const rcv_url_name_t& rcv_url_name) {
    CDEBUG_LOG("adv_idea[%lu] try_set_rcv_pass_through start", adv_data.idea_id);
    if (!g_switches_on(enable_rcv_pass_through)) {
        CDEBUG_LOG("adv_idea[%lu] try_set_rcv_pass_through flight off", adv_data.idea_id);
        return 0;
        }

    uint32_t is_nar_switch = TD(q_ctx).aspreq_data.is_nar_switch;
    if (0 == is_nar_switch) {
        CDEBUG_LOG("try_set_rcv_pass_through off, adv_idea[%lu] nar_switch[%u]",
                adv_data.idea_id, is_nar_switch);
        return 0;
    }

    const bsl::string& url_name = rcv_url_name.url_name;
    if (url_name.empty()) {
        CWARNING_LOG("try_set_rcv_pass_through failed, adv_idea[%lu] url_name empty",
                adv_data.idea_id);

        return -1;
    }

    CDEBUG_LOG("try_set_rcv_pass_through adv_idea[%lu] url_name[%s]", adv_data.idea_id, url_name.c_str());
    rcv_pass_through_t& rcv_pass_through = adv_data.rcv_name_to_pass_through[url_name];
    rcv_pass_through.copy_from_rcv_obj(general_url_buf.rcv_url_i_v6);
 
    CDEBUG_LOG("try_set_rcv_pass_through adv_idea[%lu] rcv_name [%s] set_i_fields done [%s]",
            adv_data.idea_id, url_name.c_str(), rcv_pass_through.debug_string().c_str());
 
    return 0;
}

int PostProcessModule::create_form_prepose_rcv_url_show(
        im::remix::QueryContext *q_ctx,
        advt_data_t* adv_data) {
    
    if (!q_ctx || !adv_data) {
        return -1;
    }

    std::vector<adrest_newstyle_info_t>::iterator newstyle_item =
        adv_data->adrest_newstyle_list.begin();
    for (; newstyle_item != adv_data->adrest_newstyle_list.end(); newstyle_item++) {

        if (newstyle_item->is_filtered) {
            continue;
        }

        if (newstyle_item->newstyle_id == 16545) {
            bsl::ResourcePool* p_resource_pool = REQ_RP(q_ctx);
            bsl::var::GBKJsonDeserializer new_jd(*p_resource_pool);
            bsl::var::IVar& newstyle_json_dict = new_jd.deserialize(newstyle_item->mt_json.c_str());
           
            std::string new_url;
            if (!newstyle_json_dict["anchorUrl"].is_null()) { 
                std::string tmp_new_url(newstyle_json_dict["anchorUrl"].c_str());
                new_url = tmp_new_url;
            } else {
                return -1;
            }

            adv_data->form_prepose_plug_type = newstyle_item->plug_type; 

            rcv_url_buf_t general_url_buf;
            //TODO:后续计费串收敛到只用wise_url_head一处配置
            std::string form_rcv_url_head = PD()->global_params_conf->form_rcv_url_head();
            std::string general_rcv_url;
            bsl::string ext_k_field;
            ext_k_field.appendf("kj=%d%c", FORM_BUTTION_CLICK, ASPLOG_KFIELD_SEPERATOR);
            if (g_switches_on(enable_rcv_pass_through)) {
                rcv_url_name_t url_name("buttonRcvUrl", newstyle_item->newstyle_id);
                build_general_rcv_url(q_ctx, *adv_data, general_url_buf,
                    form_rcv_url_head, new_url, ext_k_field,
                    RCV_CPM_CLICK, general_rcv_url, url_name);
            } else {
                build_general_rcv_url_internal(q_ctx, *adv_data, general_url_buf,
                    form_rcv_url_head, new_url, ext_k_field,
                    RCV_CPM_CLICK, general_rcv_url);
            }

            CDEBUG_LOG("adv[%lu] append paramter for target url[%s]", adv_data->idea_id, general_rcv_url.c_str());
            try {
                ReqProcessQueryCtx* req_process_q_ctx =
                    dynamic_cast<ReqProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, ReqProcessModule));
                CHECK_STAT((req_process_q_ctx != NULL), im::remix::REMIX_ERROR, "req_process_q_ctx is null");

                bsl::ResourcePool* p_resource_pool = req_process_q_ctx->get_p_resource_pool();
                bsl::var::GBKJsonDeserializer jd(*p_resource_pool);
                bsl::var::IVar& json_dict = jd.deserialize(adv_data->mt_newstyle);
                // add cpm rcv url
                if (!json_dict["idea16545"].is_null()) {
                    json_dict["idea16545"]["buttonRcvUrl"] =
                        p_resource_pool->create<bsl::var::String>(general_rcv_url.c_str());
                    CDEBUG_LOG("adv[%lu] mt_id[%d] pack newstyle cpm_rcv_url[%s]",
                            adv_data->idea_id, adv_data->mt_id, general_rcv_url.c_str());
                    bsl::AutoBuffer* p_buf = TD(q_ctx).p_auto_buf;
                    p_buf->clear();
                    bsl::var::JsonSerializer js;
                    js.set_input_encoding(bsl::var::JsonSerializer::GBK); 
                    js.serialize(json_dict, *p_buf);
                    snprintf(adv_data->mt_newstyle, sizeof(adv_data->mt_newstyle), "%s", p_buf->c_str());
                    CDEBUG_LOG("adv[%lu] mt_id[%d] pack newstyle[%s]",
                            adv_data->idea_id, adv_data->mt_id, adv_data->mt_newstyle);
                }
            } AS_EXCEPT_CATCH(im::remix::REMIX_ERROR)
            
            break;
        }
    }

    return 0;
}

void PostProcessModule::mt_json_pictures_debug(
        bsl::var::IVar& pic_array,
        std::string debug_info) {
    std::string image_url;
    for (size_t pic_idx = 0; pic_idx < pic_array.size(); pic_idx++) {
        image_url += std::string(pic_array[pic_idx]["image"].c_str());
    }
    CDEBUG_LOG("%s: the image url[%s]", debug_info.c_str(), image_url.c_str());
}


int PostProcessModule::add_animation_info_to_json(
        QueryContext* q_ctx,
        advt_data_t& adv_data,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_rp) {
    CHECK_WARNING_RETURN(q_ctx != NULL && p_rp != NULL);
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
    	},
  	}
	*/
    bsl::var::Dict& animation_dict = p_rp->create<bsl::var::Dict>();
    animation_dict.clear(); 
    animation_dict["alphaEnd"] = p_rp->create<bsl::var::Double>(animation_mt_info->alpha_end());
    animation_dict["alphaStart"] = p_rp->create<bsl::var::Double>(animation_mt_info->alpha_start());
    animation_dict["endX"] = p_rp->create<bsl::var::Double>(animation_mt_info->end_x());
    animation_dict["endY"] = p_rp->create<bsl::var::Double>(animation_mt_info->end_y());
    animation_dict["startX"] = p_rp->create<bsl::var::Double>(animation_mt_info->start_x());
    animation_dict["startY"] = p_rp->create<bsl::var::Double>(animation_mt_info->start_y());
    bsl::var::Dict& cell_move_dict = p_rp->create<bsl::var::Dict>();
    cell_move_dict.clear();
    cell_move_dict["endY"] = p_rp->create<bsl::var::Double>(animation_mt_info->cell_move_end_y());
    cell_move_dict["startY"] = p_rp->create<bsl::var::Double>(animation_mt_info->cell_move_start_y());
    bsl::var::Array& animation_array = p_rp->create<bsl::var::Array>();
    animation_array.clear();
    animation_array[0] = p_rp->create<bsl::var::Dict>(animation_dict);
    bsl::var::Dict& animation_info_dict = p_rp->create<bsl::var::Dict>();
    animation_info_dict["animation"] = p_rp->create<bsl::var::Array>(animation_array);
    animation_info_dict["cell_move"] = p_rp->create<bsl::var::Dict>(cell_move_dict);
    json_dict["animateInfo"] = p_rp->create<bsl::var::Dict>(animation_info_dict);
    CDEBUG_LOG("mt_id[%u] add animateinfo done", adv_data.mt_id);
    return 0;
}


char POP_VIEW_BLACKLIST_DICT[] = "pop_view_blacklist_dict";

char ZHITOU_URL_WHITELIST_DICT[] = "zhitou_url_whitelist_dict";

char ZHITOU_DEVICE_URL_DICT[] = "zhitou_device_url_dict";

char ZHITOU_DEVICE_STORE_TAG_DICT[] = "zhitou_device_store_tag_dict";

// 添加广告主标签
bool PostProcessModule::is_skip_hot_tag(advt_data_t& adv_data, 
            const bool& pv_has_hot_tag, 
            std::map<uint64_t, uint32_t>& freq_map, 
            const uint32_t max_eshows) {

    // check if this pv has one ad with hot tag
    if (pv_has_hot_tag) {
        CDEBUG_LOG("pv_has_hot_tag for adv[%lu] is [%u], skip this adv", adv_data.idea_id, pv_has_hot_tag);
        return true;
    }

    // check if this ad has rec reason
    if (adv_data.rec_reason_sign != 0) {
        CDEBUG_LOG("adv[%lu] has rec_reason, so skip hot tag", adv_data.idea_id);
        return true;
    }

    // check if srcid match
    bool is_hot_tag_src = false;
    if (PD()->global_params_conf->has_hot_tag_srcids()) {
        std::string hot_tag_srcids = PD()->global_params_conf->hot_tag_srcids();
        int src_id = adv_data.src_id;
        if (is_src_in_config(hot_tag_srcids, src_id)) {
            CDEBUG_LOG("src_id[%d] match hot_tag_srcids[%s]", src_id, 
                    hot_tag_srcids.c_str());
            is_hot_tag_src = true;
        }
    }
    if (!is_hot_tag_src) {
        CDEBUG_LOG("skip hot tag for adv[%lu], because srcid not match", adv_data.idea_id);
        return true;
    }

    // check if mtid match
    std::string mt_list = PD()->image_replace_conf->hot_tag_support_mtids();
    int mtid = adv_data.mt_id;
    if (!is_src_in_config(mt_list, mtid)) {
        CDEBUG_LOG("hot tag not support mtid[%d] yet", mtid);
        return true;
    }

    // check if this cuid has watched ads with hot tag a given times
    std::map<uint64_t, uint32_t>::iterator freq_map_iter = freq_map.begin();
    uint32_t total_tag_num = 0;
    for (; freq_map_iter != freq_map.end(); ++freq_map_iter) {
        if (freq_map_iter->first != 0) {
            total_tag_num += freq_map_iter->second;
        }
    }
    if (total_tag_num >= max_eshows) {
        CDEBUG_LOG("this cuid has watched too many ads with hot tag");
        return true;
    }

    // do not skip hot tag
    return false;
}

char HOT_TAG_DICT[] = "hot_tag_dict";
int PostProcessModule::add_hot_tag(
        im::remix::QueryContext *q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_rp,
        advt_data_t& adv_data) {
    CHECK_WARNING_RETURN(q_ctx != NULL && p_rp != NULL);
    UserCenterProcessQueryCtx* uc_ctx = dynamic_cast<UserCenterProcessQueryCtx*>(
            GET_MODULE_CONTEXT(q_ctx, UserCenterProcessModule));
    CHECK_STAT(uc_ctx != NULL, -1, "uc_ctx is NULL");
    ThreadData& td = TD(q_ctx);
    CDEBUG_LOG("pv has hot tag for adv[%lu] is [%u]", adv_data.idea_id, td.pv_has_hot_tag);
    std::map<uint64_t, uint32_t>& hot_tag_freq_control_map = uc_ctx->get_us_hot_tag_freq_control_map();
    uint32_t hot_tag_freq_max_eshows = uc_ctx->get_hot_tag_max_eshows();
    uint32_t hot_tag_freq_control_threshold = uc_ctx->get_hot_tag_freq_control_threshold();
    
    // check if skip hot tag
    if (is_skip_hot_tag(adv_data, td.pv_has_hot_tag, hot_tag_freq_control_map, hot_tag_freq_max_eshows)) {
        CDEBUG_LOG("skip hot for adv[%lu]", adv_data.idea_id);
        return 0;
    }

    // 读取物料
    uint64_t idea_id = adv_data.idea_id;
    const feed::feedas::new_dict::z::HotTagDict::V* hot_tag_res_ptr = NULL;
    if ((hot_tag_res_ptr = HotTagDict::seek(idea_id)) == NULL) {
        CDEBUG_LOG("adv[%lu] not hit HotTagDict", idea_id);
        return 0;
    }

    // for loop check each hot_tag
    int tags_size = hot_tag_res_ptr->tags_size();
    for (int i = 0; i < tags_size; ++i) {
        const std::string tag = hot_tag_res_ptr->tags(i).c_str();
        // freq control check
        uint64_t hot_tag_sign = get_creat_sign64(tag.c_str());
        if (hot_tag_freq_control_map.find(hot_tag_sign) != hot_tag_freq_control_map.end() 
                    && hot_tag_freq_control_map[hot_tag_sign] >= hot_tag_freq_control_threshold) {
            // tag hit freq control check
            CDEBUG_LOG("adv[%lu] hot_tag_sign[%lu] hit freq control", adv_data.idea_id, hot_tag_sign);
            continue;
        }
        json_dict["hotTag"] = p_rp->create<bsl::var::String>(tag.c_str());
        adv_data.hot_tag_sign = hot_tag_sign;
        td.pv_has_hot_tag = true;
        CDEBUG_LOG("adv[%lu] add hot tag[%s], hot tag sign[%lu] success", idea_id, tag.c_str(), adv_data.hot_tag_sign);
        CDEBUG_LOG("adv[%lu] add hot tag[%s], hot tag sign[%lu] success", idea_id, tag.c_str(), adv_data.hot_tag_sign);
        break;
    }
    
    if (adv_data.hot_tag_sign == 0) {
        CWARNING_LOG("not find available hot tag for adv[%lu]", idea_id);
    }
    return 0;
}

char LIVE_ADTAG_WHITELIST_DICT[] = "live_adtag_whitelist";
int PostProcessModule::live_adtag_white(
        im::remix::QueryContext *q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_rp,
        advt_data_t& adv_data){
    CHECK_WARNING_RETURN(q_ctx != NULL && p_rp != NULL);
    ThreadData& td = TD(q_ctx);
    uint32_t is_hit_whitelist = 0;
    uint32_t user_id = adv_data.user_id;
    uint32_t room_id = adv_data.live_room.live_room_id;
    const feed::feedas::new_dict::z::LiveAdtagWhitelistDict::V* live_adtag_whitelist_ptr = NULL;
    if ((live_adtag_whitelist_ptr = LiveAdtagWhitelistDict::seek(user_id)) == NULL) {
            CDEBUG_LOG("user[%lu] not hit LiveAdtagWhitelist", user_id);
            json_dict["advtag"] = p_rp->create<bsl::var::Int32>(is_hit_whitelist);       
            return 0;
            }
    uint32_t tag = live_adtag_whitelist_ptr->is_white();
    if (tag == 1 && room_id != 0){
        is_hit_whitelist = 1;
    }
    json_dict["advtag"] = p_rp->create<bsl::var::Int32>(is_hit_whitelist);
    CDEBUG_LOG("user[%lu] hit LiveAdtagWhitelist", user_id);
    return 0;
}

uint32_t PostProcessModule::recreason_thompson_opt(
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_rp, 
        std::vector<thompson_opt_info_t>& thompson_opt_info_list,
        int confi_eshow,
        int confi_click,
        double epsilon,
        int material_info_size) {
    double max_beta_val = 0;
    uint32_t best_idx = 0;
    int cold_boot_num = 0;

    int thompson_opt_info_list_size = thompson_opt_info_list.size();
    if (thompson_opt_info_list_size != material_info_size) {
        CDEBUG_LOG("thompson_opt_info_list_size not equal material_info_size");
        return 0;
    }
    if (confi_eshow < 0) {
        confi_eshow = 0;
    }
    if (confi_click < 0) {
        confi_click = 0;
    }
    if (epsilon < 1e-9 || epsilon > 1) {
        epsilon = EPSILON;
    }

     std::vector<bool> cold_boot(material_info_size, false);
    for (int idx = 0; idx != material_info_size; ++idx) {
        uint64_t eshow = thompson_opt_info_list[idx].get_eshow();
        uint64_t click = thompson_opt_info_list[idx].get_click();
        float cvr = thompson_opt_info_list[idx].get_cvr();
        
        if ((eshow < confi_eshow && click < confi_click) || eshow == 0 || click == 0 ) {
            cold_boot[idx] = true;
            cold_boot_num++;
            CDEBUG_LOG("recreason[%d] eshow[%lu] or click[%lu] unbelievable and need cold boot", idx, eshow, click);
            continue;
        }
        double beta_val = 0;
        double beta_val_cali = 0;
        beta_val = beta(eshow, click);
        beta_val_cali = beta_val * cvr;
        if (beta_val_cali > max_beta_val) {
            max_beta_val = beta_val_cali;
            best_idx = idx;
        }
    }
    if (FLAGS_bda_test) {
        best_idx = 0;
    }

    int cold_boot_select_idx = best_idx;
    if (cold_boot_num != 0) {
        CDEBUG_LOG("the number of cold boot recreason is [%u] and the default key index is [%d]", cold_boot_num, best_idx);
        cold_boot_select_idx = recreason_epsilon_opt(cold_boot, best_idx, material_info_size, epsilon);
        if (cold_boot_select_idx >= material_info_size || cold_boot_select_idx < 0) {
            CDEBUG_LOG("recreason cold_boot_select_idx[%u] is error!", cold_boot_select_idx);
            cold_boot_select_idx = best_idx;
        }

        if (cold_boot_select_idx != best_idx) {
            json_dict["recreasonOptType"] = p_rp->create<bsl::var::Int32>(0);
            CDEBUG_LOG("recreason choose by cold boot");
        } else {
            json_dict["recreasonOptType"] = p_rp->create<bsl::var::Int32>(1);
            CDEBUG_LOG("recreason choose by thompson opt");
        }

        best_idx = cold_boot_select_idx;
    } else {
        json_dict["recreasonOptType"] = p_rp->create<bsl::var::Int32>(1);
        CDEBUG_LOG("recreason choose by thompson opt");
    }
    return best_idx;
}

char REC_REASON_THOMPSON_DATA_DICT[] = "rec_reason_thompson_data_dict";
std::string PostProcessModule::select_recreason_thompson_opt_stra(
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_rp,
        advt_data_t& adv_data,
        std::vector<std::string>& candidate_recreason_list,
        std::vector<thompson_opt_info_t>& recreason_thompson_opt_info_list) {
    uint64_t idea_id = adv_data.idea_id;
    dict::RecReasonThompsonDataDict rec_reason_thompson_data_res;
    int candidate_recreason_list_size = candidate_recreason_list.size();
    if (candidate_recreason_list_size == 0) {
        CDEBUG_LOG("adv[%lu] candidate_recreason_list is empty", idea_id);
        return "";
    }
    // set eshow|click|cvr
    if (MDict::seek<REC_REASON_THOMPSON_DATA_DICT,
            dict::RecReasonThompsonDataDict>(idea_id, &rec_reason_thompson_data_res) 
            != xbuiltin::RESULT_FOUND) {
        CDEBUG_LOG("adv[%lu] not hit RecReasonThompsonDataDict", idea_id);
        // set eshow|click|cvr by default value
        for (int reason_idx = 0; reason_idx < candidate_recreason_list_size; ++reason_idx) {
            std::string reason = candidate_recreason_list[reason_idx];
            uint64_t eshow = 0;
            uint64_t click = 0;
            float cvr = 1.0;
            thompson_opt_info_t thompson_opt_info;
            thompson_opt_info.clear();
            thompson_opt_info.set(eshow, click, cvr, reason);
            recreason_thompson_opt_info_list.push_back(thompson_opt_info);
        }
    } else {
        // set eshow|click|cvr by dict 
        CDEBUG_LOG("adv[%lu] hit RecReasonThompsonDataDict", idea_id);
        get_recreason_eshow_clk_conv(adv_data, candidate_recreason_list, rec_reason_thompson_data_res, 
                recreason_thompson_opt_info_list);
    }
    int best_reason_idx = 0;
    int confi_eshow = 0;
    int confi_click = 0;
    double epsilon = EPSILON;
    confi_eshow = PD()->image_replace_conf->confi_eshow();
    confi_click = PD()->image_replace_conf->confi_click();
    epsilon = PD()->image_replace_conf->epsilon();
    if (epsilon < 1e-9) {
        epsilon = EPSILON;
    }
    // reason thompson opt 
    best_reason_idx = recreason_thompson_opt(json_dict, p_rp, recreason_thompson_opt_info_list, confi_eshow, 
            confi_click, epsilon, candidate_recreason_list_size);
    
    if (best_reason_idx >= 0 && best_reason_idx <= candidate_recreason_list_size - 1) {
        std::string reason = candidate_recreason_list[best_reason_idx];
        uint64_t eshow = recreason_thompson_opt_info_list[best_reason_idx].get_eshow();
        uint64_t click = recreason_thompson_opt_info_list[best_reason_idx].get_click();
        float cvr = recreason_thompson_opt_info_list[best_reason_idx].get_cvr();
        CDEBUG_LOG("adv[%lu] choose recreason[%s] by thompson_opt with eshow[%lu] click[%lu] cvr[%f]",
                idea_id, reason.c_str(), eshow, click, cvr);
        CDEBUG_LOG("adv[%lu] choose recreason[%s] by thompson_opt with eshow[%lu] click[%lu] cvr[%f]",
                idea_id, reason.c_str(), eshow, click, cvr);
        return reason;
    } else {
        CDEBUG_LOG("adv[%lu] thompson opt best_reason_idx[%u] is illegal", 
                idea_id, best_reason_idx);
    }
    return "";
}

bool PostProcessModule::is_need_rec_reason(
        im::remix::QueryContext *q_ctx,
        const std::string& conditions,
        advt_data_t& adv_data,
        std::set<uint64_t>& freq_control_set,
        const std::string& reason) {
    return analyzing_condition(q_ctx, conditions, adv_data) && rec_reason_freq_control(q_ctx, adv_data, freq_control_set, reason);
}

bool PostProcessModule::analyzing_condition(
        im::remix::QueryContext *q_ctx, 
        const std::string& conditions, 
        advt_data_t& adv_data) {
    if (q_ctx == NULL) {
        CWARNING_LOG("q_ctx is null");
        return false;
    }

    // 推荐理由词表缩减
    const std::string CONDITION_FOR_ALL = "-";
    if (conditions == "-") {
        CDEBUG_LOG("recommend reason for adv[%lu] having no condition info", adv_data.idea_id);
        return true;
    } else {
        CDEBUG_LOG("recommend reason for adv[%lu] having condition info", adv_data.idea_id);
    }

    // 推荐条件
    std::vector<std::string> reason_conditions;
    reason_conditions.reserve(CONDITION_NUMS);
    for (base::StringSplitter s(conditions.c_str(), '|'); s; ++s) {
        std::string tmpstr(s.field(), s.length());
        reason_conditions.emplace_back(tmpstr);
    }
    // 用户特性
    ThreadData& td = TD(q_ctx);
    std::vector<std::string> user_infos;
    UpinProcessQueryCtx* upin_ctx =
        dynamic_cast<UpinProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, UpinProcessModule));
    KaiwuProcessQueryCtx* kaiwu_ctx =
        dynamic_cast<KaiwuProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, KaiwuProcessModule));
    IntentServiceProcessQueryCtx* intent_ctx = dynamic_cast<IntentServiceProcessQueryCtx*>
        (GET_MODULE_CONTEXT(q_ctx, IntentServiceProcessModule));
    if (upin_ctx == NULL || kaiwu_ctx == NULL || intent_ctx == NULL) {
        CWARNING_LOG("upin_ctx, kaiwu_ctx or intent_ctx is null");
        return false;
    }
    const wise_dt_attr_info_t& wise_dt_attr_info = upin_ctx->get_wise_dt_attr_info();
    try {
        // 1.age
        char age_info[NORMAL_BUFFER_LEN] = {'\0'};
        CDEBUG_LOG("rec reason age_id[%d]", wise_dt_attr_info.age_id);
        snprintf(age_info, NORMAL_BUFFER_LEN, "%u", wise_dt_attr_info.age_id);
        if (!compare_condition(adv_data, reason_conditions, RECREASON_AGE, age_info)) {
            return false;
        }
        // 2.gender
        char gender_info[NORMAL_BUFFER_LEN] = {'\0'};
        CDEBUG_LOG("rec reason gender_id[%d]", wise_dt_attr_info.gender_id);
        snprintf(gender_info, NORMAL_BUFFER_LEN, "%u", wise_dt_attr_info.gender_id);
        if (!compare_condition(adv_data, reason_conditions, RECREASON_GENDER, gender_info)) {
            return false;
        }
        // 3.stage
        char stage_info[NORMAL_BUFFER_LEN] = {'\0'};
        CDEBUG_LOG("rec reason stage_id[%d]", adv_data.life_stage);
        snprintf(stage_info, NORMAL_BUFFER_LEN, "%u", adv_data.life_stage);
        if (!compare_condition(adv_data, reason_conditions, RECREASON_STAGE, stage_info)) {
            return false;
        }
        // 4.edu
        char edu_info[NORMAL_BUFFER_LEN] = {'\0'};
        if (g_switches_on(add_new_intent) && td._is_req_intent) {
            CDEBUG_LOG("rec reason _kaiwu_education[%d]", intent_ctx->_kaiwu_education);
            snprintf(edu_info, NORMAL_BUFFER_LEN, "%u", intent_ctx->_kaiwu_education);
        } else {
            CDEBUG_LOG("rec reason _kaiwu_education[%d]", kaiwu_ctx->_kaiwu_education);
            snprintf(edu_info, NORMAL_BUFFER_LEN, "%u", kaiwu_ctx->_kaiwu_education);
        }
        if (!compare_condition(adv_data, reason_conditions, RECREASON_EDU, edu_info)) {
            return false;
        }
        // 5.query
        uint64_t query_sign = gen_str_sign(adv_data.word.c_str());
        CDEBUG_LOG("rec reason query[%s]", adv_data.word.c_str());
        CDEBUG_LOG("rec reason query_sign[%lu]", query_sign);
        char query_info[NORMAL_BUFFER_LEN] = {'\0'};
        snprintf(query_info, NORMAL_BUFFER_LEN, "%lu", query_sign);
        if (!compare_condition(adv_data, reason_conditions, RECREASON_QUERY, query_info)) {
            return false;
        }
        // 6.interest
        char interest_info[NORMAL_BUFFER_LEN] = {'\0'};
        CDEBUG_LOG("rec reason interest_id[%d]", adv_data.fourth_class_interest_id);
        snprintf(interest_info, NORMAL_BUFFER_LEN, "%u", adv_data.fourth_class_interest_id);
        if (!compare_condition(adv_data, reason_conditions, RECREASON_INTEREST, interest_info)) {
            return false;
        }
    } catch (...) {
        CWARNING_LOG("rec reason convert to string failed");
    }
    return true;
}

char REC_REASON_DICT[] = "rec_reason_dict";
char TIEBA_REC_REASON_DICT[] = "tieba_rec_reason_dict";
char REC_REASON_USER_DICT[] = "rec_reason_user_dict";
char REC_REASON_LP_URL_DICT[] = "rec_reason_lp_url_dict";
// 小说推荐理由
char NOVAL_REC_REASON_DICT[] = "noval_rec_reason_dict";
int PostProcessModule::dynamic_rec_reason(
        im::remix::QueryContext *q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_rp,
        advt_data_t& adv_data,
        bool& rec_reason_lastad_has_recreason,
        uint32_t rec_reason_show_ad_idx) {
    CHECK_WARNING_RETURN(q_ctx != NULL && p_rp != NULL);
    UserCenterProcessQueryCtx* uc_ctx = dynamic_cast<UserCenterProcessQueryCtx*>(
            GET_MODULE_CONTEXT(q_ctx, UserCenterProcessModule));
    CHECK_STAT(uc_ctx != NULL, -1, "uc_ctx is NULL");
    CDEBUG_LOG("rec reason show ad idx in dynamic_rec reason is [%u]", rec_reason_show_ad_idx);
    bool us_lastad_has_rec_reason = uc_ctx->get_us_lastad_has_rec_reason();
    std::set<uint64_t>& rec_reason_freq_control_set = uc_ctx->get_us_rec_reason_freq_control_set();

    if (adv_data.rec_reason_discard_flag) {
        CDEBUG_LOG("adv userid[%u] ideaid[%lu] discard rec_reason because of rec_reason_discard_flag is [%u]",
                adv_data.user_id, adv_data.idea_id, adv_data.rec_reason_discard_flag);
        return 0;
    }

    bool is_rec_reason_src = false;
    if (PD()->global_params_conf->has_rec_reason_srcids()) {
        std::string rec_reason_srcids =
            PD()->global_params_conf->rec_reason_srcids();
        int src_id = adv_data.src_id;
        if (is_src_in_config(rec_reason_srcids, src_id)) {
            CDEBUG_LOG("src_id[%d] match rec_reason_srcids[%s]", src_id, 
                    rec_reason_srcids.c_str());
            is_rec_reason_src = true;
        }
    }
    if (!is_rec_reason_src) {
        CDEBUG_LOG("no need for rec reason");
        return 0;
    }


    if (!json_dict["tag_list"].is_null() && json_dict["tag_list"].size() > 0) {
        CDEBUG_LOG("adv[%lu] rec reason filter for having tag_list", adv_data.idea_id);
        return 0;
    } else {
        CDEBUG_LOG("adv[%lu] rec reason not filterd for having tag_list in feedas", adv_data.idea_id);
    }

    std::string mt_list = PD()->image_replace_conf->rec_reason_support_mtids();
    int mtid = adv_data.mt_id;
    if (!is_src_in_config(mt_list, mtid)) {
        CDEBUG_LOG("rec reason not support mtid[%d] yet", mtid);
        return 0;
    }

    uint64_t idea_id = adv_data.idea_id;
    uint32_t user_id = adv_data.user_id;
    std::string target_url(adv_data.target_url);

    int materials_size = 0;
    bool idea_reason_not_indict_flag = false;
    bool is_not_in_user_dict = false;
    bool is_tieba_flow = false;
    // 小说src
    bool is_noval_flow = false;
    const feed::feedas::new_dict::z::RecReasonDict::V* rec_dict_result_ptr = NULL;
    const feed::feedas::new_dict::z::RecReasonUserDict::V* user_dict_result_ptr = NULL;
    const feed::feedas::new_dict::z::RecReasonLpUrlDict::V* lp_dict_result_ptr = NULL;
    // 小说推荐理由词典
    const feed::feedas::new_dict::z::RecReasonDict::V* noval_rec_dict_result_ptr = NULL;
    if (g_switches_on(enable_noval_rec_reason) &&
            is_src_in_config(PD()->global_params_conf->noval_profile_srcids(), adv_data.src_id)) {
        if ((noval_rec_dict_result_ptr = NovalRecReasonDict::seek(idea_id)) != NULL) {
            materials_size = noval_rec_dict_result_ptr->materials_size();
            is_noval_flow = true;
            CDEBUG_LOG("adv[%lu] get noval_rec_reason from NovalRecReasonDict", idea_id);
        }
    } else if (g_switches_on(enable_tieba_rec_reason) && 
            is_src_in_config(PD()->global_params_conf->tieba_profile_srcids(), adv_data.src_id)) {
        if ((rec_dict_result_ptr = TiebaRecReasonDict::seek(idea_id)) != NULL) {
            materials_size = rec_dict_result_ptr->materials_size();
            is_tieba_flow = true;
            CDEBUG_LOG("adv[%lu] get tieba_rec_reason from TiebaRecReasonDict", idea_id);
        }
    } else {
        if ((rec_dict_result_ptr = RecReasonDict::seek(idea_id)) == NULL) {
            CDEBUG_LOG("adv[%lu] not hit RecReasonDict", idea_id);
            idea_reason_not_indict_flag = true;
        } else {
            materials_size = rec_dict_result_ptr->materials_size();
            if (g_switches_on(fix_bug) && materials_size > 0) { 
                CDEBUG_LOG("adv[%lu] get rec_reason [%s] from RecReasonDict", 
                        idea_id, rec_dict_result_ptr->materials(0).reason().c_str());
            }
        }
        if (idea_reason_not_indict_flag) {
            if ((user_dict_result_ptr = RecReasonUserDict::seek(user_id)) == NULL) {
                CDEBUG_LOG("adv[%lu] of user[%lu] not hit RecReasonUserDict", idea_id, user_id);
                is_not_in_user_dict = true;
            } else {
                materials_size = user_dict_result_ptr->materials_size();
                CDEBUG_LOG("adv[%lu] of user[%lu] hit RecReasonUserDict", idea_id, user_id);
                if (g_switches_on(fix_bug) && materials_size > 0) { 
                    CDEBUG_LOG("adv[%lu] get rec_reason [%s] from RecReasonUserDict", 
                            idea_id, user_dict_result_ptr->materials(0).reason().c_str());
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
                CDEBUG_LOG("adv[%lu], lp_url[%s] not hit RecReasonLpUrlDict", idea_id, target_url.c_str());
                return 0;
            } else {
                materials_size = lp_dict_result_ptr->materials_size();
                if (g_switches_on(fix_bug)) {
                    if (materials_size > 0) { 
                        json_dict["rec_reason_lp_url"] = p_rp->create<bsl::var::String>(\
                                lp_dict_result_ptr->materials(0).reason().c_str());
                        CDEBUG_LOG("adv[%lu], lp_url[%s] hit RecReasonLpUrlDict", idea_id, target_url.c_str());
                    }
                } else {
                    json_dict["rec_reason_lp_url"] = p_rp->create<bsl::var::String>(\
                            lp_dict_result_ptr->materials(0).reason().c_str());
                }
            }
        }
    }
    
    uint32_t meg_trade2 = adv_data.meg_trade2;
    std::string trade_blklist = PD()->image_replace_conf->rec_reason_thompson_opt_blacklist();
    bool trade_thompson_available = false;

    uint32_t meg_trade2_new = adv_data.trade2_meg;
    std::string trade_blklist_new = PD()->image_replace_conf->rec_reason_thompson_opt_blacklist_new();

    CDEBUG_LOG("rec_reason_opt trade from ssg to meg");
    if (!is_src_in_config(trade_blklist_new, meg_trade2_new)) {
        CDEBUG_LOG("rec_reason_opt not in trade_blklist in meg trade");
        trade_thompson_available = true;
    }

    //是否需要进行行业优选
    bool is_need_trade_thompson = true;
    if (is_noval_flow) {
        is_need_trade_thompson = false;
        CDEBUG_LOG("there is no need to activate trade_thompson_available");
    }

    std::vector<std::string> candidate_recreason_list;
    std::vector<thompson_opt_info_t> recreason_thompson_opt_info_list;
    recreason_thompson_opt_info_list.clear();
    // 存储小说推荐理由
    uint32_t noval_reason_idx = 0;
    bsl::string all_reasons;

    for (int i = 0; i < materials_size; ++i) {
        feed::feedas::new_dict::z::RecReasonMaterial material;
        if (g_switches_on(enable_noval_rec_reason) && is_noval_flow) {
            material = noval_rec_dict_result_ptr->materials(i);
        } else if (g_switches_on(enable_tieba_rec_reason) && is_tieba_flow) {
            material = rec_dict_result_ptr->materials(i);  
        } else {
            if (is_not_in_user_dict) {
                    material = lp_dict_result_ptr->materials(i);
            } else {
                if (idea_reason_not_indict_flag) {
                    material = user_dict_result_ptr->materials(i);
                    CDEBUG_LOG("adv[%lu] get ultimate rec_reason [%s] from RecReasonUserDict", idea_id, material.reason().c_str());
                } else {
                    material = rec_dict_result_ptr->materials(i);
                    CDEBUG_LOG("adv[%lu] get ultimate rec_reason [%s] from RecReasonDict", idea_id, material.reason().c_str());
                }
            }
        }
        const std::string condition = material.condition().c_str();
        const std::string reason = material.reason().c_str();
        bool rec_reason_available = false;
        if (condition.empty() || reason.empty()) {
            CWARNING_LOG("adv[%lu], material[%d] rec reason miss field",
                    adv_data.idea_id, i);
            continue;
        }

        if (g_switches_on(rec_reason_freq_filter)) {
            rec_reason_available = is_need_rec_reason(q_ctx, condition, adv_data, rec_reason_freq_control_set, reason);
        } else {
            rec_reason_available = analyzing_condition(q_ctx, condition, adv_data);
        }
        if (rec_reason_available) {
            if (g_switches_on(enable_noval_rec_reason) && is_noval_flow) {
                if (noval_reason_idx == 0) {
                    json_dict["recommendReasonList"] = p_rp->create<bsl::var::Array>();
                }
                json_dict["recommendReasonList"][noval_reason_idx] = p_rp->create<bsl::var::String>(reason.c_str());
                all_reasons.appendf("%s", reason.c_str());
                CDEBUG_LOG("adv[%lu] recreason[%s] enter noval_reason_array index[%u]", 
                        idea_id, reason.c_str(), noval_reason_idx);
                ++noval_reason_idx;
            } else if (trade_thompson_available && is_need_trade_thompson) {
                candidate_recreason_list.push_back(reason);
            } else {
                json_dict["recommendReason"] = p_rp->create<bsl::var::String>(reason.c_str());
                CDEBUG_LOG("adv[%lu] add recreason[%s] success", 
                        idea_id, reason.c_str());
                if (g_switches_on(rec_reason_freq_filter)) {
                    adv_data.rec_reason_sign = get_creat_sign64(reason.c_str());
                    CDEBUG_LOG("adv ideaid[%lu] set rec reason[%s] with reason_sign[%lu]", adv_data.idea_id, reason.c_str(), adv_data.rec_reason_sign);
                }
                return 0;
            }
        } else {
            CDEBUG_LOG("adv[%lu] recreason[%s] condition[%s] match fail", 
                       idea_id, reason.c_str(), condition.c_str());
        }
    }

    //封装
    if (g_switches_on(enable_noval_rec_reason) && is_noval_flow && (noval_reason_idx > 0)) {
        CDEBUG_LOG("adv[%lu] recommendReasonList success", idea_id);
        if (g_switches_on(rec_reason_freq_filter)) {
            adv_data.rec_reason_sign = get_creat_sign64(all_reasons.c_str());
            CDEBUG_LOG("adv ideaid[%lu] set all_reasons[%s] with reason_sign[%lu]", adv_data.idea_id, all_reasons.c_str(), adv_data.rec_reason_sign);
        }
        return 0;	
    }

    if (trade_thompson_available && is_need_trade_thompson) {
        std::string select_reason = "";
        if (candidate_recreason_list.size() != 0) {
            candidate_recreason_list.push_back("noreason");
            select_reason = select_recreason_thompson_opt_stra(json_dict, p_rp, adv_data, candidate_recreason_list,
                    recreason_thompson_opt_info_list);
            if (select_reason != "noreason") {
                json_dict["recommendReason"] = p_rp->create<bsl::var::String>(select_reason.c_str());
                CDEBUG_LOG("adv[%lu] add recreason[%s] success by thompson opt",
                        idea_id, select_reason.c_str());
                adv_data.rec_reason_sign = get_creat_sign64(select_reason.c_str());
                CDEBUG_LOG("adv with recreason signend success");
            } else {
                CDEBUG_LOG("adv[%lu] noreason is selected by thompson opt",
                        idea_id);
            }
        } else {
            CDEBUG_LOG("adv[%lu] candidate_recreason_list is empty and do not add reason", 
                    adv_data.idea_id);
        }
    }

    return 0;
}

char PAW_REC_REASON_DICT[] = "paw_rec_reason_dict";
int PostProcessModule::dynamic_paw_reason(
        im::remix::QueryContext *q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_rp,
        advt_data_t& adv_data,
        bool is_use_suffix,
        bool is_pawpaw_show_control_src) {
    CHECK_WARNING_RETURN(q_ctx != NULL && p_rp != NULL); 
    CDEBUG_LOG("src_id[%d] match pawpaw_reason_srcids", adv_data.src_id);	
    uint64_t idea_id = adv_data.idea_id;
	// 存储泡泡推荐理由
    const ShowSrcExpDesc* show_src_exp_conf = PD()->get_show_control_src_exp_desc(adv_data.src_id);
    if (g_switches_on(enable_paw_reason_show_control) && is_pawpaw_show_control_src && show_src_exp_conf) {
        CDEBUG_LOG("adv[%lu] ocpc_level is[%u]", idea_id, adv_data.trans_type);
        // cpc control
        uint32_t rand_num = std::rand();
        if (FLAGS_bda_test) {
            rand_num = 0;
        }
        if (adv_data.ocpc_level == NO_OCPC_LEVEL && (rand_num % 100) < show_src_exp_conf->paw_reason_cpc_filt_ratio()) {
            CDEBUG_LOG("adv[%lu] is filt by enable_cpc_filt_reason", idea_id);
            return 0;
        }
		// trans_type control
        if ((adv_data.ocpc_level == OCPC_FIRST_LEVEL || adv_data.ocpc_level == OCPC_SECOND_LEVEL) && !is_src_in_config(show_src_exp_conf->paw_reason_trans_type_white(), adv_data.trans_type)) {
            CDEBUG_LOG("adv[%lu] is filt by enable_transtype_filt_reason", idea_id);
            return 0;
        }
    }

	//检索方式	
    size_t materials_size = 0;
    const feed::feedas::new_dict::z::MultiSrcRecReasonDict::V* multi_rec_dict_result_ptr = NULL;
    if (is_use_suffix) {
        if ((multi_rec_dict_result_ptr = PawRecReasonDict::seek(idea_id, adv_data.src_id)) != NULL) {
            materials_size = multi_rec_dict_result_ptr->materials_size();
            CDEBUG_LOG("adv[%lu] get individual paw_rec_reason from MultiRecReasonDict", idea_id);
        }
    } else {
        if ((multi_rec_dict_result_ptr = PawRecReasonDict::seek(idea_id, 0)) != NULL) {
            materials_size = multi_rec_dict_result_ptr->materials_size();
            CDEBUG_LOG("adv[%lu] get common paw_rec_reason from MultiRecReasonDict", idea_id);
        }
    }

	// 存储泡泡推荐理由
    uint32_t paw_reason_idx = 0;
    bsl::string all_reasons;
    for (size_t i = 0; i < materials_size; ++i) {
        feed::feedas::new_dict::z::RecReasonMaterial material;
        material = multi_rec_dict_result_ptr->materials(i);
        const char *condition = material.condition().c_str();
        const char *reason = material.reason().c_str();
        if (condition == NULL || condition[0] == '\0' || reason == NULL || reason[0] == '\0') {
            CWARNING_LOG("adv[%lu], material[%d] rec reason miss field",
                    adv_data.idea_id, (int)i);
            continue;
        }
        if (paw_reason_idx == 0) {
            json_dict["recommendReasonList"] = p_rp->create<bsl::var::Array>();
        }
            json_dict["recommendReasonList"][paw_reason_idx] = p_rp->create<bsl::var::String>(reason);
            all_reasons.appendf("%s", reason);
            CDEBUG_LOG("adv[%lu] recreason[%s] enter paw_reason_array index[%u]",
                    idea_id, reason, paw_reason_idx);
            ++paw_reason_idx; 
    }

    return 0;
}


// 推荐理由前置，在此处打点
int PostProcessModule::add_json_tag_for_recreason(
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_rp,
        advt_data_t& adv_data) {
    CHECK_WARNING_RETURN(p_rp != NULL);
    if (!adv_data.candidate_recreason.empty()) {
        json_dict["recommendReason"] = p_rp->create<bsl::var::String>(adv_data.candidate_recreason.c_str());
    }
    json_dict["recreasonOptType"] = p_rp->create<bsl::var::Int32>(adv_data.recreasonOptType);
    CDEBUG_LOG("adv[%lu] add reason[%s] opt_type[%u] json for recreason success",\
            adv_data.idea_id, adv_data.candidate_recreason.c_str(), adv_data.recreasonOptType);
    return 0;
}

//weizichao
char TIEBA_LONG_TITLE_REPLACE_DICT[] = "tieba_long_title_replace";

char LBS_CONTAIN_DICT[] = "lbs_contain_dict";

void PostProcessModule::replace_title_wildcard(
        std::string in_title,
        std::string& out_title,
        std::string& desc,
        const char*& wildcard) {
    std::size_t pos = in_title.find(wildcard);
    while (pos != std::string::npos) {
        out_title += in_title.substr(0, pos) + desc;
        in_title = in_title.substr(pos + strlen(wildcard));
        pos = in_title.find(wildcard);
    }
    out_title += in_title;
}

char REGION_MAP[] = "region_map";

void PostProcessModule::replace_target_url(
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

char SUBTITLE_PROCESS_DICT[] = "subtitle_process_dict";

uint64_t get_url_sign_fs64(char* url) {
    uint32_t target_url_sign_tmp[2];
    creat_sign_fs64(url, strlen(url),
            &target_url_sign_tmp[0], &target_url_sign_tmp[1]);
    uint64_t url_sign = ((uint64_t)(target_url_sign_tmp[0]) << 32) | target_url_sign_tmp[1];
    
    return url_sign;
}

size_t pic3_select_order_bitmask[] = {0xF00, 0x0F0, 0x00F};
char PIC3_SELECT_ORDER_DICT[] = "pic3_select_order_dict";
char PIC3_SELECT_ORDER_URL_DICT[] = "pic3_select_order_url_dict";

char BES_RTA_ANTOU_USERID_WHITE_DICT[] = "bes_rta_antou_userid_white_dict";
char BES_RTA_ANTOU_WILDCARDS_BLACK_DICT[] = "bes_rta_antou_wildcards_black_dict";
char BES_ENTITYID_TU_REGENERATE_UA_DICT[] = "bes_entityid_tu_regenerate_ua_dict";
extern char BES_RTA_ANTOU_APPSID_WHITE_DICT[];
//利用aspreq|adv_url_wildcard_hashmap中的值替换url中通配符信息
int PostProcessModule::replace_adv_wildcard_url_with_map(
        im::remix::QueryContext *q_ctx, advt_data_t& adv_data, char* input_url) {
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

    for (std::vector<std::string>::iterator it = adv_wildcard_list.begin(); it != adv_wildcard_list.end(); it++) {
        if (replace_in_url.find(*it) != std::string::npos
                && bsl::HASH_EXIST == adv_data.adv_url_wildcard_map.get(*it, &value)) {
            replace_out_url.clear();
            const char* tmp = it->c_str();
            replace_title_wildcard(replace_in_url, replace_out_url, value, tmp);
            replace_in_url = replace_out_url;
            CDEBUG_LOG("get string[%s] in adv_url_wildcard_map, url has been changed to [%s]", it->c_str(), replace_in_url.c_str());
            
            if (0 == strcmp(URL_WILDCARD_BD_VID, it->c_str())) {
                adv_data.is_bdvid_replaced = true;
                CDEBUG_LOG("bdvid replaced success, is_bdvid_replaced is[%d]", adv_data.is_bdvid_replaced);
            }

        }
    }
    for (std::vector<std::string>::iterator it = aspreq_wildcard_list.begin(); it != aspreq_wildcard_list.end(); it++) {
        if (replace_in_url.find(*it) != std::string::npos
                && bsl::HASH_EXIST == aspreq_data.aspreq_url_wildcard_map.get(*it, &value)) {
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
                    CDEBUG_LOG("replace_media_id, get string[%s] in asp_url_wildcard_map, url has been changed to [%s]", 
                                                                                        it->c_str(), replace_in_url.c_str());
                    continue;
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
    if (replace_out_url.length() < MAX_ADV_URL_LEN) {
        CDEBUG_LOG("replace input_url[%s] with replace_out_url[%s]", input_url, replace_in_url.c_str());
        snprintf(input_url, MAX_ADV_URL_LEN, "%s", replace_in_url.c_str());
    }
    CDEBUG_LOG("input_url has been changed to %s after replace", input_url);
    return 0;
}

im::remix::remix_ret_t PostProcessModule::init_monitor_item() {
    CHECK_FUNC(ubmonitor::post_process_register_monitor(),
            im::remix::REMIX_ERROR,
            "failed to regieter monitor for post_process");

    return im::remix::REMIX_GO_ON;
}

im::remix::remix_ret_t PostProcessModule::register_dict() {
    return im::remix::REMIX_GO_ON;
}

im::remix::remix_ret_t PostProcessModule::record_debugpf_info(
        im::remix::Environment* env, im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN_REMIX(NULL != env && NULL != q_ctx);
    UNUSED(env);

    //simulation_advlist为经过所有策略处理之后的全部广告队列，而且已经包含了过滤信息 
    debug_dump_advlist(DEBUG_DUMP_ADVLIST_LEVEL_FULL, TD(q_ctx).simulation_advlist, 
            "/full_advlist"); 
    const src_res_t &src_res = TD(q_ctx).src_adv_res;

    bsl::string tmpstr;

    for (size_t src_res_idx = 0; src_res_idx < src_res.src_res_num; ++src_res_idx) {
        const src_adv_t &src_info = src_res.src_info[src_res_idx];

        D_BRIEF("/src_adv_res/src_info/__order", "%lu", src_res_idx);

        tmpstr.setf("/src_adv_res/src_info/%lu/src_id", src_res_idx);
        D_BRIEF(tmpstr.c_str(), "%d", src_info.src_id);

        tmpstr.setf("/src_adv_res/src_info/%lu/cmatch", src_res_idx);
        D_BRIEF(tmpstr.c_str(), "%d", src_info.cmatch);
        
        tmpstr.setf("/src_adv_res/src_info/%lu/res_num", src_res_idx);
        D_BRIEF(tmpstr.c_str(), "%d", src_info.src_advlist.size());

        debug_dump_advlist(DEBUG_DUMP_ADVLIST_LEVEL_FULL, src_info.src_advlist,
                "/src_adv_res/src_info/%lu/src_advlist", src_res_idx);
    }

    return im::remix::REMIX_GO_ON;
}

bool PostProcessModule::should_ignore(im::remix::Environment* env,
        im::remix::QueryContext* q_ctx) {
    if (NULL == q_ctx || NULL == env) {
        return false;
    }
    if (g_switches_on(tu_ignore_feedas_module)) {
        if (TD(q_ctx).aspreq_data.bes_stra.ignore_feedas_module & TU_IGNORE_POST) {
            CDEBUG_LOG("ignore_feedas_module is [%u], ignore post module",
                    TD(q_ctx).aspreq_data.bes_stra.ignore_feedas_module);
            return true;
        }
    }
    return false;
}

}
}

