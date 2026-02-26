/***************************************************************************
 *
 * Copyright (c) 2016 Baidu.com, Inc. All Rights Reserved
 *
 **************************************************************************/



/**
 * @file src/feedas_thread_data.cpp
 * @author fangyanwu(com@baidu.com)
 * @date 2016/11/29 20:09:13
 * @brief
 *
 **/
#include "predictor_api.pb.h"
#include <bsl/containers/hash/bsl_hashmap.h>
#include "bcsvr_lib.h"
#include "feedas_thread_data.h"
#include "feedas_defines.h"
#include "dyn_switches.yacl.h"
#include "feedas_process_data.h"
#include "feedas_gflags.h"
#include "predictor_gst.h"
#include "predictor_model.h"
#include <mempool.h>
#include <bthread_unstable.h>
#include "parallel_strategy_plugin_manager.h"
#include <bes_proxy_nanoservice.h>
#include "flow_header/flow_header.h"
#include "sonar.h"
#include "besas_smart_flow.h"
#include "antiService_client.h"
#include "feedas_dict.h"

namespace for_ep {
    __thread char thread_for_ep_sid[256];
    bthread_key_t bthread_for_ep_sid;
}

namespace im::aserver {
    extern __thread const char* __aserver_search_id;
}

namespace feed {
namespace feedas {
static const int IDX_PROCESS_QUERY_LIST_SIZE = 256;
void start_fn() {
    if (!im::g_mempool) {
        im::g_mempool = new im::Mempool;
    }

    if (FLAGS_besas_enable_main_sf) {
        if (xbox::xbox_client::instance().thread_initialize() < 0) {
            CFATAL_LOG("failed to tls initialize xbox instance");
        }
        im::RegionBasedMempool<xbox::QueryContext>::instance()->tls_initialize();
        CWARNING_LOG("initialize xbox instance suc");
    }

    if (FLAGS_enable_besproxy_nanoservice && !FLAGS_besas_enable_main_sf) {
        if (xbox::xbox_client::instance().thread_initialize() < 0) {
            CFATAL_LOG("failed to tls initialize xbox instance");
        }
    }

    // if (FLAGS_besas_smart_flow_add_node) {
    //     if (!(im::RegionBasedMempool<xbox::QueryContext>::_s_mempool)) {
    //         im::RegionBasedMempool<xbox::QueryContext>::instance()->tls_initialize();
    //         CWARNING_LOG("initialize xbox instance suc in start_fn");
    //     }
    // }
}
 
// before main()
__attribute__((constructor)) static void bthread_init() {
    //bthread_set_worker_startfn(start_fn);
}

extern __thread im::remix::QueryContext* g_thrd_data;

void push_string(im::fugue::lockfree::PushOnlyStack<StringWithNext>* push_only_str, 
        char* content_str) {
    StringWithNext* string_with_next = (StringWithNext*)im::GlobalMempool::instance()->
        malloc(sizeof(StringWithNext));
    new (string_with_next) StringWithNext();
    if (string_with_next != nullptr) {
        string_with_next->_string = content_str;
    }
    if (push_only_str != nullptr) {
        push_only_str->push(string_with_next);
    }
}

static char adv_list_name[128];

ThreadData::ThreadData() : original_advlist("original_advlist"),
    original_gd_advlist("original_gd_advlist"),
    ctr_revise_advlist("ctr_revise_advlist"),
    reserved_advlist("reserved_advlist"),
    merged_advlist("merged_advlist"),
    lbs_gaoyou_advlist("lbs_gaoyou_advlist"),
    before_lbs_advlist("before_lbs_advlist"),
    after_lbs_advlist("after_lbs_advlist"),
    simulation_advlist("simulation_advlist"),
    bid_advlist("bid_advlist"),
    multi_simulation_advlist("multi_simulation_advlist"),
    auto_diagnose_advlist("auto_diagnose_advlist"),
    ocpc_advlist("ocpc_advlist"),
    explore_advlist("explore_advlist"),
    exploit_advlist("exploit_advlist"),
    bs_asq_advlist("bs_asq_advlist"),
    boost_adv_list("boost_adv_list"),
    explore_detail_page_advlist("explore_detail_page_advlist"),
    ord_adv_copy_advlist("ord_adv_copy_advlist"),
    src_show_advlist("src_show_advlist"),
    show_advlist("show_advlist"),
    program_copy_advlist("program_copy_advlist"),
    skip_cache_advlist("skip_cache_advlist"),
    dedup_delete_record_advlist("dedup_delete_record_advlist"),
    _scw_inner(NULL),
    _scw_item(NULL),
    _func_time_tracker(true),
    new_strategy_framework_stats(NULL),
    lite_intent_service_client("LiteIntentServiceClient"),
    iaa_buy_redis("iaa_buy_redis"),
    iaa_freq_redis("iaa_freq_redis"),
    iaa_install_redis("iaa_install_redis"),
    antou_freq_redis("antou_freq_redis"),
    mt_comp_redis("mt_comp_redis"),
    besproxy_completion(NULL),
    _zcopy_region(NULL),
    sonar_mgr(NULL),
    proxy_sonar_handler(NULL),
    default_eyeserver_resp(NULL) {

    simulation_pblog = NULL;
    bes_req_dump = NULL;
    sonar_filter_info = NULL;
    auto_diagnose_pblog = NULL;
    bes_near_line_pblog = NULL;
    as_sort_advlist_pblog = NULL;
    feedas_funnel_info = NULL;
    ad_filter = NULL;
    ubmq_revise_advlist = NULL;
    predictor_advlist = NULL;
    need_redis_cluster_update = true;
    need_redis_update = true;
    filter_q_cache_need_update = false;
    cache_info.clear();
    src_info = NULL;
    eureka_cache_unit_size = 0;
    eureka_cache_idea_size = 0;
    eureka_cache_cur_pv_idea_size = 0;
    eureka_cache_cur_pv_unit_size = 0;
    program_idea_filter.clear();
    skip_cache_advlist.clear();
    user_preference_ctrl_ad_map.clear();
    xbox_records.clear();
    predictor_records.clear();
    uid_embed.clear();
    uid_embed_vec.clear();
    
    is_dirty_device = false;
    buy_sell_device_meta = nullptr;
    virtual_pcid = 0;
    buy_sell_device_level = 0;
    iaa_buy_value = 0;
    iaa_freq_value = 0;
    cvt_crowd.clear();

    buy_sell_hack_mining_type = 0;
    active_blacklist_userids.clear();
    iaa_buy_redis_read_info.clear();
    iaa_buy_redis_write_info.clear();
    iaa_userids.clear();
    iaa_buy_redis.initialize();
    mt_comp_redis.initialize();
    mt_comp_redis.set_status(false);
    iaa_freq_redis.initialize();
    iaa_install_redis.initialize();
    _appsid_property.clear();
    _valid_mt_comp_list.clear();
    _valid_mt_comp_list_str.clear();
    redis_install_response_new.clear();
    antou_freq_redis.initialize();
    redis_antou_freq_response_new.clear();

    iap_media_info_ptr = nullptr;
    expand_asn_params_ptr = nullptr;

    bid_traces.clear();
    price_traces.clear();
    adcpm_ratio_traces.clear();
    bes_static_params.clear();

    trade_tags.clear();
    trigger_signal_mining_type = 0;

    _bes_realtime_query_list.Clear();
    _bes_realtime_query_list_write.Clear();
    _bes_realtime_query_redis_keys.clear();

    filter_cache_write.clear();
    cache_type = 0;
    cur_idea_set.clear();
    cur_unit_set.clear();
    cur_qcache_idea_set.clear();
    q_cache_map.clear();
    real_roiq_total = 0;
    real_deeproiq_total = 0;
    real_ctrq_total = 0;
    real_eplayq_total = 0;
    cache_roiq_total = 0;
    cache_deeproiq_total = 0;
    cache_ctrq_total = 0;
    cache_eplayq_total = 0;
    hit_qcache_cnt = 0;
    deep_hit_cnt = 0;
    deep_cache_cnt = 0;
    filter_cache_read.clear();
    hit_filter_cache = 0;
    filter_ori_len = 0;
    valid_filter_len = 0;
    invalid_filter_len = 0;
    filter_write_len = 0;
    filter_dedup_len = 0;
    filter_merge_len = 0;
    filnal_filter_write_len = 0;
    qcache_write.clear();
    qcache_dedup_len = 0;
    qcache_read.clear();
    hit_qcache = 0;
    qcache_ori_len = 0;
    valid_qcache_len = 0;
    invalid_qcache_len = 0;
    qcache_write_len = 0;
    qcache_merge_len = 0;
    filnal_qcache_write_len = 0;

    filter_cache_unit_monitor_set.clear();
    filter_cache_idea_monitor_set.clear();
    proxy_resp_cache_unit_num = 0;
    proxy_resp_cache_idea_num = 0;
    filt_cache_write_unit_num = 0;
    filt_cache_write_idea_num = 0;
    show_control_cache_unit_num = 0;
    show_control_cache_idea_num = 0;
    bes_banner_transform_identify_ziti.clear();
    
    _is_send_autobid_cache_req = false;
    _is_recv_autobid_cache_req = false;

    media_id_mapping_prob = FLAGS_bda_test ? 0.0f : (double)std::rand() / RAND_MAX;

    _is_send_one_click_lift_cache_req = false;
    _is_recv_one_click_lift_cache_req = false;
    _one_click_lift_cache_rev_status = false;

    is_satisfy_q_inheritance_condition = false;

    pcache_info.clear();
    eyeserver_resp_ques.clear();

    memset(enable_asn_expand, 0, sizeof(bool) * ADV_FILTER_COUNT);
    realtime_mt_comp_strategy_id = 0;
    realtime_mt_comp_bid = 0;
    realtime_mt_comp_ectr = 0;
    memset(realtime_mt_comp_meta, 0, sizeof(RealtimeMtCompMeta) * MT_COMP_INDEX_CNT);

    CDEBUG_LOG("construct ThreadData");
}

ThreadData::~ThreadData() {
    if (simulation_pblog) {
        delete simulation_pblog;
        simulation_pblog = NULL;
    }

    if (bes_req_dump) {
        delete bes_req_dump;
        bes_req_dump = NULL;
    }

    if (sonar_filter_info) {
        delete sonar_filter_info;
        sonar_filter_info = NULL;
    }

    if (bes_near_line_pblog) {
        delete bes_near_line_pblog;
        bes_near_line_pblog = NULL;
    }

    if (as_sort_advlist_pblog) {
        delete as_sort_advlist_pblog;
        as_sort_advlist_pblog = NULL;
    }

    if (auto_diagnose_pblog) {
        delete auto_diagnose_pblog;
        auto_diagnose_pblog = NULL;
    }
    if (feedas_funnel_info) {
        delete feedas_funnel_info;
        feedas_funnel_info = NULL;
    }
    if (ad_filter) { 
        delete ad_filter;
        ad_filter = NULL;
    }

    if (new_strategy_framework_stats) {
        delete new_strategy_framework_stats;
        new_strategy_framework_stats = NULL;
    }

    if (_write_handler) {
        delete _write_handler;
        _write_handler = NULL;
    }
    
    if (FLAGS_eyeserver_req) {
        if (default_eyeserver_resp) {
            delete default_eyeserver_resp;
            default_eyeserver_resp = NULL;
        }
        for (auto iter : eyeserver_resp_ques) {
            if (iter.second) {
                delete iter.second;
                iter.second = NULL;
            }
        }
    }

    CDEBUG_LOG("destruct ThreadData");
}

int ThreadData::initialize() {
    CTRACE_LOG("thread data initialize");

    //初始化内存池
    mempool = new (std::nothrow) im::remix::RemixComMempool(
            PD()->process_data_conf->mempool_block_size(),
            PD()->process_data_conf->mempool_align_size());
    CHECK_STAT_FATAL((mempool != NULL), -1, "failed to new mempool");
    mempool->create(PD()->process_data_conf->mempool_init_block());

    stringpool.initialize(mempool);
    
    if (adv_pool.initialize(PD()->process_data_conf->init_advpool_size()) < 0) {
        CFATAL_LOG("ThreadData::adv_pool initialize failed");
        return -1;
    }

    p_auto_buf = new (std::nothrow) bsl::AutoBuffer(64 * 1024);
    if (p_auto_buf == NULL) {
        CFATAL_LOG("ThreadData::p_auto_buf initialize failed");
        return -1;
    }

    for (uint32_t i = 0; i < MAX_ADVLIST_NUM; i++) {
        snprintf(adv_list_name, sizeof(adv_list_name), "src_priority_advlist_%u", i);
        src_priority_advlist[i] = new(std::nothrow) adv_list_t(adv_list_name);
        if (src_priority_advlist[i] == NULL) {
            CFATAL_LOG("src_priority_advlist[%u] initialize failed", i);
            return -1;
        }
    }

    simulation_pblog = new(std::nothrow) baidu::feedas::SimulationPblog;
    if (simulation_pblog == NULL) {
        CFATAL_LOG("simulation_pblog initialize failed");
        return -1;
    }

    bes_req_dump = new(std::nothrow) baidu::feedas::bes_req_dump_pblog::BesReqDump;
    if (bes_req_dump == NULL) {
        CFATAL_LOG("bes_req_dump initialize failed");
        return -1;
    }

    sonar_filter_info = new(std::nothrow) sonar::interface::SonarFilterInfo;
    if (sonar_filter_info == NULL) {
        CFATAL_LOG("sonar_filter_info initialize failed");
        return -1;
    }
    
    bes_near_line_pblog = new(std::nothrow) baidu::feedas::bes_near_line_pblog::BesNearLinePblog;
    if (bes_near_line_pblog == NULL) {
        CFATAL_LOG("bes_near_line_pblog initialize failed");
        return -1;
    }

    as_sort_advlist_pblog = new(std::nothrow) baidu::feedas::bes_near_line_pblog::BesNearLinePblog;
    if (as_sort_advlist_pblog == NULL) {
        CFATAL_LOG("as_sort_advlist_pblog initialize failed");
        return -1;
    }

    auto_diagnose_pblog = new(std::nothrow) baidu::feedas::auto_diagnose_log::AutoDiagnosePblog;
    if (auto_diagnose_pblog == NULL) {
        CFATAL_LOG("auto_diagnose_pblog initialize failed");
        return -1;
    }

    feedas_funnel_info = new(std::nothrow) baidu::feedasfunnel::FeedasFunnelInfo;
    if (feedas_funnel_info == NULL) {
        CFATAL_LOG("feedas_funnel_info initialize failed");
        return -1;
    }

    // 鹰眼监控 填充需要的option选项
    im::mri::QueryContextManager::Options options;
    options.query_context = this;
    options.key_handler = pv_key_handler;  // PV级维度的设置
    options.sample_handler = sample_handler; // 自定义抽样规则函数,最上游模块才需要
    if (FLAGS_bda_test && FLAGS_open_gst_trace && FLAGS_copy_gst_data) {
        options.gst_data_handler = gst_data_handler;
    }
    if (mri_qcm.set_options(options) < 0) {
        CFATAL_LOG("[MRI] Fail to set-option for QueryContextManager.");
        return -1;
    }
    CDEBUG_LOG("[MRI] Success to init QueryContextManager.");
    
    ad_filter = new(std::nothrow) pa::dsp::interface::AdFilter;
    if (ad_filter == NULL) {
        CFATAL_LOG("ad_filter initalize failed");
        return -1;
    }

    if (ideaid_image_url.create(MAX_PA_ADV_PER_REQUEST) != 0) {
        CFATAL_LOG("create ideaid_image_url failed");
        return -1;
    }
    if (ideaid_image_mt.create(MAX_PA_ADV_PER_REQUEST) != 0) {
        CFATAL_LOG("create ideaid_image_mt failed");
        return -1;
    }

    if (FLAGS_wordseg_lib) {
        if (SEG_BASIC == PD()->get_worddict_segmode()) {
            if (NULL == (_scw_inner = scw_create_inner(PD()->get_worddict_maxterm(), SCW_OUT_BASIC))) {
                CFATAL_LOG("Failed to create inner basic");
                return -1;
            }
        } else if (SEG_WPCOMP == PD()->get_worddict_segmode()) {
            if (NULL == (_scw_inner = scw_create_inner(PD()->get_worddict_maxterm(), SCW_OUT_WPCOMP))) {
                CFATAL_LOG("Failed to create inner wpcomp");
                return -1;
            }
        } else {
            if (NULL == (_scw_inner = scw_create_inner(PD()->get_worddict_maxterm(), SCW_OUT_BASIC))) {
                CFATAL_LOG("Failed to create inner other");
                return -1;
            }
        }
        if (NULL == (_scw_item = scw_create_item(PD()->get_worddict_maxterm()))) {
            CFATAL_LOG("Failed to create item");
            scw_destroy_inner(_scw_inner);
            _scw_inner = NULL;
            return -1;
        }
        CDEBUG_LOG("worddict thread initialize success");
    }

    strategy_predictor = new(std::nothrow) PredictorGst;
    userq_predictor = new(std::nothrow) PredictorGst;
    usq_predictor = new(std::nothrow) PredictorGst;
    labelmodel_predictor = new(std::nothrow) PredictorGst;
    if (!FLAGS_predictor_schema_parallel) {
        if (FLAGS_enable_predictor_gst) {
            CHECK_FUNC(strategy_predictor->init(mempool, UNIFIED_PREDICT_PHASE), -1, "failed to new strategy_predictor");
            CHECK_FUNC(userq_predictor->init(mempool, USER_EMBEDDING_PHASE), -1, "failed to new userq_predictor");
            CHECK_FUNC(usq_predictor->init(mempool, USQ_PHASE), -1, "failed to new usq_predictor");
            CHECK_FUNC(labelmodel_predictor->init(mempool, LABELMODEL_PHASE), -1, "failed to new labelmodel_predictor");
        }
    } else {
        auto gmempool = im::GlobalMempool::instance();
        if (FLAGS_enable_predictor_gst) {
            CHECK_FUNC(strategy_predictor->init(gmempool, UNIFIED_PREDICT_PHASE), -1, "failed to new strategy_predictor");
            CHECK_FUNC(userq_predictor->init(gmempool, USER_EMBEDDING_PHASE), -1, "failed to new userq_predictor");
            CHECK_FUNC(usq_predictor->init(gmempool, USQ_PHASE), -1, "failed to new usq_predictor");
            CHECK_FUNC(labelmodel_predictor->init(gmempool, LABELMODEL_PHASE), -1, "failed to new labelmodel_predictor");
        }
    }
    predictor_status.clear();
    predictor_advlists["feedroiq_general"] = new(std::nothrow) adv_list_t("feedroiq_general_advlist");
    predictor_advlists["feedroiq_form"] = new(std::nothrow) adv_list_t("feedroiq_form_advlist");
    predictor_advlists["feedroiq_activate"] = new(std::nothrow) adv_list_t("feedroiq_activate_advlist");
    predictor_advlists["feedwconvq"] = new(std::nothrow) adv_list_t("feedwconvq_advlist");
    predictor_advlists["feedbesroiq"] = new(std::nothrow) adv_list_t("feedbesroiq_advlist");
    predictor_advlists["feedbesroihq"] = new(std::nothrow) adv_list_t("feedbesroihq_advlist");
    predictor_advlists["feedbesroihq0"] = new(std::nothrow) adv_list_t("feedbesroihq0_advlist");
    predictor_advlists["feedbesroihq1"] = new(std::nothrow) adv_list_t("feedbesroihq1_advlist");
    predictor_advlists["feedbesroihq2"] = new(std::nothrow) adv_list_t("feedbesroihq2_advlist");
    predictor_advlists["feedbesroihq3"] = new(std::nothrow) adv_list_t("feedbesroihq3_advlist");
    predictor_advlists["feedbesroihq_coldboost"] = new(std::nothrow) adv_list_t("feedbesroihq_coldboost");
    predictor_advlists["feedasq_proq"] = new(std::nothrow) adv_list_t("feedasq_proq_advlist");
    predictor_advlists["feedstoreroiq"] = new(std::nothrow) adv_list_t("feedstoreroiq_advlist");
    predictor_advlists["feedroiq_ocpm"] = new(std::nothrow) adv_list_t("feedroiq_ocpm");
    predictor_advlists["videoq"] = new(std::nothrow) adv_list_t("videoq_advlist");
    predictor_advlists["videofeedasq_feedeplayq"] = new(std::nothrow) adv_list_t("videofeedasq_feedeplayq_advlist");
    predictor_advlists["only_videofeedasq"] = new(std::nothrow) adv_list_t("only_videofeedasq_advlist");
    predictor_advlists["smallvideoasq_eplayq"] = new(std::nothrow) adv_list_t("smallvideoasq_eplayq_advlist");
    predictor_advlists["only_smallvideoasq"] = new(std::nothrow) adv_list_t("only_smallvideoasq_advlist");
    predictor_advlists["feedeplayq"] = new(std::nothrow) adv_list_t("feedeplayq_advlist");
    predictor_advlists["feedroisortq"] = new(std::nothrow) adv_list_t("feedroisortq_advlist");
    predictor_advlists["feedroiq_dnn_form"] = new(std::nothrow) adv_list_t("feedroiq_dnn_form_advlist");
    predictor_advlists["feedroiq_dnn_activate"] = new(std::nothrow) adv_list_t("feedroiq_dnn_activate_advlist");
    predictor_advlists["feedroiq_dnn_ecommerce"] = new(std::nothrow) adv_list_t("feedroiq_dnn_ecommerce_advlist");
    predictor_advlists["feedroiq_dnn_paytype"] = new(std::nothrow) adv_list_t("feedroiq_dnn_paytype_advlist");
    predictor_advlists["feedroiq_mod_unitid_exp"] = new(std::nothrow) adv_list_t("feedroiq_mod_unitid_exp_advlist");
    predictor_advlists["feedscvrq"] = new(std::nothrow) adv_list_t("feedscvrq_advlist");
    predictor_advlists["unified_feedroiq_activate"] = new(std::nothrow) adv_list_t("unified_feedroiq_activate_advlist");
    predictor_advlists["unified_feedroiq_form"] = new(std::nothrow) adv_list_t("unified_feedroiq_form_advlist");
    predictor_advlists["unified_feedroiq_activate_split"] = new(std::nothrow) adv_list_t("unified_feedroiq_activate_split_advlist");
    predictor_advlists["unified_feedroiq_form_split"] = new(std::nothrow) adv_list_t("unified_feedroiq_form_split_advlist");
    predictor_advlists["unified_feedroiq_credit"] = new(std::nothrow) adv_list_t("unified_feedroiq_credit_advlist");
    predictor_advlists["unified_feedroiq_livevideo"] = new(std::nothrow) adv_list_t("unified_feedroiq_livevideo_advlist");
    predictor_advlists["unified_feedroiq_livevideo_deep"] = new(std::nothrow) adv_list_t("unified_feedroiq_livevideo_advlist_deep");
    predictor_advlists["unified_feedroiq_livevideo_prod"] = new(std::nothrow) adv_list_t("unified_feedroiq_livevideo_advlist_prod");
    predictor_advlists["unified_feedroiq_dxd"] = new(std::nothrow) adv_list_t("unified_feedroiq_dxd_advlist");
    predictor_advlists["unified_feedroiq_assist"] = new(std::nothrow) adv_list_t("unified_feedroiq_assist_advlist");
    predictor_advlists["unified_feedroiq_grade"] = new(std::nothrow) adv_list_t("unified_feedroiq_grade_advlist");
    predictor_advlists["unified_feedroiq_ltv"] = new(std::nothrow) adv_list_t("unified_feedroiq_ltv_advlist");
    predictor_advlists["unified_feedroiq_turnup"] = new(std::nothrow) adv_list_t("unified_feedroiq_turnup_advlist");
    predictor_advlists["unified_feedroiq_store_link"] = new(std::nothrow) adv_list_t("unified_feedroiq_store_link_advlist");
    predictor_advlists["unified_feedroiq_novel"] = new(std::nothrow) adv_list_t("unified_feedroiq_novel_advlist");
    predictor_advlists["feedpayroiq_wx_game"] = new(std::nothrow) adv_list_t("feedpayroiq_wx_game_advlist");
    predictor_advlists["feed_e2eq"] = new(std::nothrow) adv_list_t("feed_e2eq_advlist");
    predictor_advlists["mixcmd_asq_and_roiq_form"] = new(std::nothrow) adv_list_t("mixcmd_asq_and_roiq_form_advlist");
    predictor_advlists["mixcmd_asq"] = new(std::nothrow) adv_list_t("mixcmd_asq_advlist");
    predictor_advlists["mixcmd_roiq_form"] = new(std::nothrow) adv_list_t("mixcmd_roiq_form_advlist");
    predictor_advlists["feedroiq_deep"] = new(std::nothrow) adv_list_t("feedroiq_deep");
    predictor_advlists["feedroiq_deep_general"] = new(std::nothrow) adv_list_t("feedroiq_deep_general");
    predictor_advlists["feedroiq_game"] = new(std::nothrow) adv_list_t("feedroiq_game");
    predictor_advlists["videoroiq"] = new(std::nothrow) adv_list_t("videoroiq_advlist");
    predictor_advlists["preconvq"] = new(std::nothrow) adv_list_t("preconvq_advlist");
    predictor_advlists["reachq"] = new(std::nothrow) adv_list_t("reachq_advlist");
    predictor_advlists["feedpayq"] = new(std::nothrow) adv_list_t("feedpayq_advlist");
    predictor_advlists["bes_assistq"] = new(std::nothrow) adv_list_t("bes_assistq_advlist");
    predictor_advlists["feedpayroiq"] = new(std::nothrow) adv_list_t("feedpayroiq_advlist");
    predictor_advlists["feedasq_ad_img"] = new(std::nothrow) adv_list_t("feedasq_ad_img_advlist");
    predictor_advlists["feedasq_ad_video"] = new(std::nothrow) adv_list_t("feedasq_ad_video_advlist");
    predictor_advlists["feedasq_ad_ori"] = new(std::nothrow) adv_list_t("feedasq_ad_ori_advlist");
    predictor_advlists["feedasq_ad_new"] = new(std::nothrow) adv_list_t("feedasq_ad_new_advlist");
    predictor_advlists["feedeplayq_auto"] = new(std::nothrow) adv_list_t("feedeplayq_auto_advlist");
    predictor_advlists["feedeplayq_nonauto"] = new(std::nothrow) adv_list_t("feedeplayq_nonauto_advlist");
    predictor_advlists["feedpositionq"] = new(std::nothrow) adv_list_t("positionq_advlist");
    predictor_advlists["bes_deeproiq_advlist"] = new(std::nothrow) adv_list_t("bes_deeproiq_advlist");
    predictor_advlists["feeddislikeasnnq"] = new(std::nothrow) adv_list_t("dislikeasnnq_advlist");
    predictor_advlists["eplay_convq"] = new(std::nothrow) adv_list_t("eplay_convq_advlist");
    predictor_advlists["vertical_eplay_convq"] = new(std::nothrow) adv_list_t("vertical_eplay_convq_advlist");
    predictor_advlists["k12flq"] = new(std::nothrow) adv_list_t("k12flq_advlist");
    predictor_advlists["bes_paydeeproiq_advlist"] = new(std::nothrow) adv_list_t("bes_paydeeproiq_advlist");
    predictor_advlists["bes_rawdeeproiq_advlist"] = new(std::nothrow) adv_list_t("bes_rawdeeproiq_advlist");
    predictor_advlists["bes_remaindeeproiq_advlist"] = new(std::nothrow) adv_list_t("bes_remaindeeproiq_advlist");
    predictor_advlists["bes_remainq_advlist"] = new(std::nothrow) adv_list_t("bes_remainq_advlist");
    predictor_advlists["bes_winq_advlist"] = new(std::nothrow) adv_list_t("bes_winq_advlist");
    predictor_advlists["bes_remarketq_advlist"] = new(std::nothrow) adv_list_t("bes_remarketq_advlist");
    predictor_advlists["examq"] = new(std::nothrow) adv_list_t("examq");
    predictor_advlists["slideq"] = new(std::nothrow) adv_list_t("slideq_advlist");
    predictor_advlists["ltvq"] = new(std::nothrow) adv_list_t("ltvq");
    predictor_advlists["ltvq_multi_class"] = new(std::nothrow) adv_list_t("ltvq_multi_class");
    predictor_advlists["eshow_convq"] = new(std::nothrow) adv_list_t("eshow_convq_advlist");
    predictor_advlists["vc_novelcvrq"] = new(std::nothrow) adv_list_t("vc_novelcvrq_advlist");
    predictor_advlists["vc_rewardcvrq"] = new(std::nothrow) adv_list_t("vc_rewardcvrq_advlist");
    predictor_advlists["vc_tbcvrq"] = new(std::nothrow) adv_list_t("vc_tbcvrq_advlist");
    predictor_advlists["pv_assistq"] = new(std::nothrow) adv_list_t("pv_assistq_advlist");
    

    for (std::map<std::string, adv_list_t*>::iterator it = predictor_advlists.begin();
            it != predictor_advlists.end(); it++) {
        if ((*it).second == NULL) {
            CFATAL_LOG("predictor_advlists initialize failed");
            return -1;
        }
    }
    customercenter = new(std::nothrow) CustomerCenterClient;
    if (FLAGS_enable_customercenter) {
        CHECK_FUNC(customercenter->init(mempool), -1, "new customercenter fail");
    }

    anti_service = new(std::nothrow) AntiServiceClient;
    if (FLAGS_enable_antiService) {
        CHECK_FUNC(anti_service->init(mempool), -1, "new anti_service fail");
    }

    smallapp_judge = new(std::nothrow) SmallappJudgeClient;
    if (FLAGS_enable_smallapp_judge) {
        CHECK_FUNC(smallapp_judge->init(mempool), -1, "new smallapp_judge fail");
    }

    if (FLAGS_enable_request_pat) {
        pat_client = new(std::nothrow) PatClient;
        if (pat_client == NULL) {
            CFATAL_LOG("pat_client initalize failed");
            return -1;
        }
    }

    if (FLAGS_enable_pdsuserq_client) {
        pdsuserq_client = new(std::nothrow) PdsUserqClient;
        if (pdsuserq_client == NULL) {
            CFATAL_LOG("pdsuserq_client initalize failed");
            return -1;
        }
    }
    
    is_request_rtaserver = true;
    skip_lite_intent = false;

    record_crowd_index_set.clear();
    
    // 对内存池进行线程级的初始化
    {
        _region.init();
    }
    _safe_stringpool = new StringPool(im::GlobalMempool::instance());
    _idx_process_query_list.create(IDX_PROCESS_QUERY_LIST_SIZE);

    //init rta client
    rta_client.init("./conf/rtaserver_gstransport.conf", "Rtaserver");

    if (!new_strategy_framework_stats) {
        new_strategy_framework_stats = new ParallelStrategyPluginStats;
        if (!new_strategy_framework_stats) {
            CFATAL_LOG("new ParallelStrategyPluginStats failed");
            return -1;
        }
    }

    // 支持插桩
    if (FLAGS_qa_full_cov) {
        if (bthread_key_create(&for_ep::bthread_for_ep_sid, nullptr) != 0) {
            CWARNING_LOG("create bthread_for_ep_sid failed");
        }
    }
    
    if (FLAGS_enable_besproxy_nanoservice && !besproxy_nanosvr_qctx.initialize()) {
        CFATAL_LOG("besproxy_nanosvr_qctx initialize failed");
        return 0;
    }   

    if (FLAGS_enable_rta_idea_bid) {
        rtaserver_bid_client.init();
    }

    if (FLAGS_enable_sonar_trace) {
        sonar_mgr = new (std::nothrow)SonarManager;
        proxy_sonar_handler = new (std::nothrow)bes::proxy::ProxySonarHandler;
    }

    if (FLAGS_besas_enable_smart_flow) {
        if (data_prepare_stra_sf_init() < 0) {
            CFATAL_LOG("data_prepare_stra_sf_init failed");
            return -1;
        }
        CDEBUG_LOG("data_prepare_stra_sf_init succ");
    }

    if (FLAGS_besas_enable_main_sf) {
        if (besas_main_sf_init() < 0) {
            CFATAL_LOG("besas_main_sf_init failed");
            return -1;
        }
        CDEBUG_LOG("besas_main_sf_init succ");
    }

    if (FLAGS_enable_besas_flow_control) {
        flow_control_manager.initialize();
    }

    if (FLAGS_new_nl_platform || FLAGS_nl_post_processing) {
        _write_handler = new nearline_redis_handler_t;
    }
    if (FLAGS_eyeserver_req) {
        default_eyeserver_resp = new bes::eyeserver::EyeServerResponse;
        auto& nl_conf = bes::nearline::StraManager<bes::nearline::NLHandler<NearlineRedisWriter>>::instance().get_nl_stra_conf();
        auto stra_conf_size = nl_conf->stra_confs_size();
        CHECK_STAT((stra_conf_size != 0), -1, "init eyeserver resp nl_conf stra_confs_size is 0");
        for(auto stra_idx = 0; stra_idx < stra_conf_size; ++stra_idx) {
            auto& stra_conf = nl_conf->stra_confs(stra_idx);
            uint32_t stra_type = stra_conf.stra_type();
            std::string stra_name = stra_conf.stra_name();
            eyeserver_resp_ques[stra_name] = new bes::eyeserver::EyeServerResponse;
        }    
    }

    // _xbox_query_context.create();
    // 由于clear是在每次检索完成时调用，所以初始化时需要先clear
    clear();

    return 0;
}

int ThreadData::finalize() {
    for (uint32_t i = 0; i < MAX_ADVLIST_NUM; i++) {
        delete src_priority_advlist[i];
        src_priority_advlist[i] = NULL;
    }

    if (FLAGS_wordseg_lib) {
        if (NULL != _scw_inner) {
            scw_destroy_inner(_scw_inner);
            _scw_inner = NULL;
        }
        if (NULL != _scw_item) {
            scw_destroy_item(_scw_item);
            _scw_item = NULL;
        }
    }
    if (strategy_predictor != NULL) {
        strategy_predictor->finalize();
        delete strategy_predictor;
        strategy_predictor = NULL;
    }
    if (userq_predictor != NULL) {
        userq_predictor->finalize();
        delete userq_predictor;
        userq_predictor = NULL;
    }
    if (usq_predictor != NULL) {
        usq_predictor->finalize();
        delete usq_predictor;
        usq_predictor = NULL;
    }
    if (labelmodel_predictor != NULL) {
        labelmodel_predictor->finalize();
        delete labelmodel_predictor;
        labelmodel_predictor = NULL;
    }
    for (std::map<std::string, adv_list_t*>::iterator it = predictor_advlists.begin();
            it != predictor_advlists.end(); it++) {
        if ((*it).second != NULL) {
            delete (*it).second;
            (*it).second = NULL;
        }
    }
    if (customercenter != NULL) {
        customercenter->finalize();
        delete customercenter;
        customercenter = NULL;
    }

    if (anti_service != NULL) {
        anti_service->finalize();
        delete anti_service;
        anti_service = NULL;
    }
    
    if (smallapp_judge != NULL) {
        smallapp_judge->finalize();
        delete smallapp_judge;
        smallapp_judge = NULL;
    }

    if (FLAGS_enable_request_pat) {
        if (pat_client != NULL) {
            delete pat_client;
        }
    }
    if (FLAGS_enable_pdsuserq_client) {
        if (pdsuserq_client != NULL) {
            delete pdsuserq_client;
        }
    }

    if (FLAGS_enable_rta_idea_bid) {
        rtaserver_bid_client.finalize();
    }

    if (FLAGS_qa_full_cov) {
        if (bthread_key_delete(for_ep::bthread_for_ep_sid) != 0) {
            CWARNING_LOG("delete bthread_for_ep_sid failed");
        }
    }

    if (FLAGS_enable_sonar_trace) {
        if (sonar_mgr != NULL) {
            delete sonar_mgr;
        }
        if (proxy_sonar_handler != NULL) {
            delete proxy_sonar_handler;
        } 
    }
    

    return 0;
}

int ThreadData::clear() {
    if (FLAGS_enable_flow_header) {
        versioned_flow_header.clear();
        enable_flow_header = false;
    }
    if (mempool != NULL) {
        mempool->clear();
    }
    if (NULL != strategy_predictor) {
        strategy_predictor->clear();
    }
    if (NULL != userq_predictor) {
        userq_predictor->clear();
    }
    if (NULL != usq_predictor) {
        usq_predictor->clear();
    }
    if (NULL != labelmodel_predictor) {
        labelmodel_predictor->clear();
    }
    adv_pool.recycle();
    original_advlist.clear();
    boost_adv_list.clear();
    original_gd_advlist.clear();
    //user pref 
    user_preference_not_trade_set.clear();
    _user_tag_of_trade2_set.clear();
    ubmq_revise_advlist = NULL;
    predictor_advlist = NULL;
    for (std::map<std::string, adv_list_t*>::iterator it = predictor_advlists.begin();
            it != predictor_advlists.end(); it++) {
        if ((*it).second != NULL) {
            (*it).second->clear();
        }
    }

    reserved_advlist.clear();
    merged_advlist.clear();
    lbs_gaoyou_advlist.clear();
    before_lbs_advlist.clear();
    after_lbs_advlist.clear();

    simulation_advlist.clear();
    bid_advlist.clear();
    multi_simulation_advlist.clear();
    auto_diagnose_advlist.clear();

    ocpc_advlist.clear();
    
    explore_advlist.clear();
    
    exploit_advlist.clear();
    
    bs_asq_advlist.clear();

    explore_detail_page_advlist.clear();
    
    ctr_revise_advlist.clear();

    video_mt_id_set.clear();

    // src multiadvlist strategy
    for (uint32_t i = 0; i < MAX_ADVLIST_NUM; i++) {
        if (src_priority_advlist[i] != NULL){
            src_priority_advlist[i]->clear();
        }
    }
    src_id_priority.clear();
    src_show_adv_set.clear();
    ord_adv_copy_advlist.clear();
    src_show_advlist.clear();

    show_advlist.clear();
    src_adv_res.clear();
    asp_req_idl = feedas_feed::asp_req_t::create(mempool);
    asp_res_idl = feedas_feed::asp_res_t::create(mempool);

    lvlexp_info = control_header::lvlexp_t::create(mempool);
    ovlexp_info = control_header::ovlexp_t::create(mempool);
    ovlexp_id_list[0] = '\0';
    lite_intent_service_client.clear();
    aspreq_data.clear();
    _idx_process_query_list.clear();

    query_package_list.clear();
    _strategy_phase_times.clear();
    _strategy_plugin_time.clear();
    _strategy_plugin_adv_num.clear();
    intent_list.clear();
    intent_info_list.clear();
    _history_click_planid_set.clear();
    _showninfo_click_planid_map.clear();
    _showninfo_last_cpm_map.clear();

    if (g_switches_on(new_branch_info)) {
        query_list.clear();
        package_list.clear();
        search_keyword_list.clear();
        intent_keyword_list.clear();
        queryprofile_list.clear();
        cpm_query_list.clear();
    }

    syn_buff[0] = '\0';
    bs_res_adv_num = 0;
    pabs_res_adv_num = 0;
    proxy_res_adv_num = 0;
    gd_res_adv_num = 0;
    bs_res_prog_adv_num = 0;
    prog_adv_req_mtq_quota = 0;
    remove_xbox_and_ee = 0;
    batch_explore_quota = 10;
    insert_adv_to_queue_quota = 0;
    go_mtq_thr_t = 1.0;
    select_fir_stage_prob_min = 0.0;
    select_fir_stage_prob_max = 1.0;
    newstyle_mt_adv_degrade_by_position_new_length_notice = 0;
    qianka_res_adv_num = 0;
    _ls_cache_info.clear();
    _ls_nl_cache_info.clear();
    has_add_nar_feature_info = false;
    _trans_to_rotation_mt_set.clear();
    _can_trans_to_rotation_mt_adv_num = 0;
    _hit_trans_to_rotation_dict_adv_num = 0;
    _trans_to_rotation_adv_num = 0;
    _fail_trans_to_rotation_adv_num = 0;

    pamixer_res_adv_num = 0;
    cuid_freq_resident = NULL;
    adv_num = 0;
    new_adv_num = 0;
    ideaid_mapping_adv_num = 0;
    brand_title_mapping_adv_num = 0;
    title_mapping_adv_num = 0;

    time_stamp = time(NULL);
    bes_assistq_hit_interest = false;
    bes_bs_assistq_vector.clear();
    max_price_cpm_without_assistq = 0.0;
    is_use_query_package = false;
    enable_feed_cpm_server = false;
    is_feeduserq_valid = false;
    is_feedannq_valid = false;
    _is_feedusq_valid = false;
    is_ocpcuserq_valid = false;
    _is_roiuserq_valid = false;
    _is_ctcvruserq_valid = false;
    _is_dislikeuserq_valid = false;
    _is_infortitleq_valid = false;
    _is_dssm_query_valid = false;
    _is_req_intent = false;
    is_deepcfq_valid = false;
    PROTOBUF_CLEAR(feed::tianlu::AdditionalLimit, _tianlu_additional_limit);
    PROTOBUF_CLEAR(feed::tianlu::CommonFilterTransData, _common_filter_trans_data);
    PROTOBUF_CLEAR(feed::com::ColdBootInfo, _cold_boot_info);
    _boost_time_pv_ratio = 0.0;
    _boost_success_boost_id = 0;
    _is_videoannq_valid = false;
    _is_videofeedannq_valid = false;
    _is_novelannq_valid = false;
    _is_besannq_valid = false;
    _is_besscvrannq_valid = false;
    _is_besctcvruserq_valid = false;
    _is_bescvruserq_valid = false;
    _is_besdeepcvruserq_valid = false;
    _is_imageuserq_valid = false;
    _is_credit_imageuserq_valid = false;
    _is_feedunifysortq_valid = false;
    _is_bs_deeproiuserq_valid = false;
    _is_mtq_eplay_valid = false;
    _is_elementuserq_valid = false;
    _is_reshow_exp_cuid = false;
    is_feedasq_user_model_valid = false;
    is_feedasq_user_model_valid_pbz = false;
    is_feedasq_user_model_requested = false;
    _is_relq_valid = false;
    _is_user_related_adv_res_valid = false;
    _is_bes_graph_user_res_valid = false;
    _is_clique_graph_user_res_valid = false;
    _is_sortq_clique_graph_user_res_valid = false;
    _is_feed_graph_user_vec_valid = false;
    _is_feed_graph_material_user_vec_valid = false;
    _is_e_commerce_deepcfq_valid = false;

    is_video_explore_pv = false;

    is_support_hd_chaping = false;

    _enable_relq = false;
    _is_skip_cache = false;
    need_request_besroiq = false;
    need_request_besroihq = false;
    need_request_videoroiq = false;
    customer_center_status = false;
    need_request_beswinq = false;
    _is_feedsimq_valid = false;
    _is_feedrichq_rl_valid = false;
    position_prob_map.clear();
    user_eshow_map.clear();
    user_click_map.clear();

    notice_log_buffer.reserve(MAX_NOTICE_LOG_BUFFER);
    notice_log_buffer.clear();

    first_price_ratio = 1.0;
    enforce_tmo_plan = 0;
    index_log_buffer.clear();
    func_time_log_buffer.clear();
    entity_sign_eshow_times.clear();

    new_age_id = 0;
    age_id = 0;
    new_age_v2_id = 0;
    age_v2_id = 0;
    gender_id = 0;
    gid = 0;
    bs_product_id = 0;
    pa_product_id = 0;
    truncate_num = 0;
    adv_real_return_num = 0;
    before_ocpc_preselect_adv_num = 0;
    before_ocpc_preselect_ocpc_adv_num = 0;
    hour_refresh_num_pred = 0;
    cuid_rank_control_value = 0;
    for (int i = 0; i < MAX_SRC_NUM; ++i) {
        multi_truncate_num[i] = 0;
        window_max_cpm_height[i] = 0;
        window_max_cpm_width[i] = 0;
    }

    bc_directional_info[0] = '\0';
    interest_ids[0] = '\0';
    if (p_auto_buf != NULL) {
        p_auto_buf->clear();
    }
    is_use_uas = false;
    is_uas_valid = 0;
    is_kaiwu_valid = 0;
    uas_type = 0;
    uas_user_id = "";
    _os_version = "";

    ideaid_image_url.clear();
    ideaid_image_mt.clear();
    
    for (int i = 0; i < BHQ_INFO_NUM; ++i) {
        bes_high_quality_advs_info[i] = 0;
    }

    for (int i = 0; i < ADV_FILTER_COUNT; ++i) {
        pa_adv_filter_record[i] = 0;
    }

    is_cmatch_enable_pa_prod_vv2h = false;

    for (int i = 0; i < BS_ADV_COUNT; ++i) {
        for (int k = 0; k < ADV_FILTER_COUNT; ++k) {
            authentic_adv_filter_monitor[i][k] = 0;
            unauthentic_adv_filter_monitor[i][k] = 0;
            ocpc_adv_filter_monitor[i][k] = 0;
            adv_filter_monitor[i][k] = 0;
        }
    }
    
    for (int i = 0; i < ADV_FILTER_COUNT; ++i) {
        all_adv_filter_monitor[i] = 0;
        nl_all_adv_filter_monitor[i] = 0;
    }

    feed_filter_info_vector.clear();
    for (int i=0; i< ADV_FILTER_COUNT; ++i) {
        std::map<uint32_t, uint32_t> tmp;
        feed_filter_info_vector.push_back(tmp);
    }

    pa_filter_info_vector.clear();
    for (int i=0; i< ADV_FILTER_COUNT; ++i) {
        std::map<uint32_t, uint32_t> tmp;
        pa_filter_info_vector.push_back(tmp);
    }

    for (int i = 0; i < ADV_FILTER_COUNT; ++i) {
        gd_filter_info[i] = 0;
    }
    ecom_adv_filter_monitor.clear();
    ecom_q_value_monitor.clear();
    for (int i = 0; i < ECOM_MONITOR_TYPE_COUNT; ++i) {
        vector<uint32_t> ecom_adv_filter(ADV_FILTER_COUNT);
        ecom_adv_filter_monitor.emplace_back(ecom_adv_filter);
        std::map<std::string, std::vector<uint32_t>> tmp;
        ecom_q_value_monitor.emplace_back(tmp);
    }

    // init multi_adcpm_ratio_vector
    for (int i = 0; i < MULTI_ADCPM_RATIO_MAX; ++i) {
        multi_adcpm_ratio_vector[i] = 1.00;
    }
    _is_multi_adcpm_tu = false;

    src_feed_filter_info_vector.clear();
    src_pa_filter_info_vector.clear();
    src_feed_filter_bidtype_info_vector.clear();
    src_pa_filter_bidtype_info_vector.clear();
    src_store_filter_bidtype_info_vector.clear();
    src_onlinestore_filter_bidtype_info_vector.clear();
    src_gd_filter_info.clear();
    q_value_monitor.clear();
    general_value_monitor.clear();
    modelid2advlist.clear();
    modelid_subkey2advlist.clear();
    subject_boost_advlist.clear();
    general_value_monitor_name_map.clear();
    smallapp_judge_status_map.clear();
    refresh_trade2_not_clk_map.clear();
    refresh_trade2_clk_map.clear();
    antiservice_uid_qval.clear();
    is_early_trans_miniprogram_format = 0;
    ori_adv_list_size = 0;
    gid_finish = 0;

    for (int i = 0; i < ADV_FLT_REMAIN_REASON_CNT; ++i) {
        for (int k = 0; k < ADV_FLT_REMAIN_TYPE_CNT; ++k) {
            ocpc_adv_remain_statistics[i][k] = 0;
        }
    }

    realtime_mt_comp_strategy_id = 0;
    realtime_mt_comp_bid = 0;
    realtime_mt_comp_ectr = 0;
    memset(realtime_mt_comp_meta, 0, sizeof(RealtimeMtCompMeta) * MT_COMP_INDEX_CNT);

    for (int i = 0; i < MAX_ADV_MONITOR_NUM; ++i) {
        for (int k = 0; k < ADV_MONITOR_COUNT; ++k) {
            adv_monitor[i][k] = 0;
        }
    }

    ori_adv_list_bidtype_size.clear();
    for (int i = 0; i < ADV_BID_TYPE_COUNT; i++) {
        ori_adv_list_bidtype_size.push_back(0);
    }

    memset(enable_asn_expand, 0, sizeof(bool) * ADV_FILTER_COUNT);

    q_value_bidtype_monitor.clear();

    // attention statistics
    _response_len = 0;
 
    attention_info_size = 0;
    has_media_info = 0; 
    roiuserq_res_size = 0; 
    ctcvruserq_res_size = 0;
    dislikeuserq_res_size = 0;
    dssm_query_res_size = 0;
    upin_random_time_range = 0;
    showninfo_random_time_range = 0;
    refresh_cpm_fix_adv_num = 0;
    refresh_cpm_fix_neg_adv_num = 0;
    next_pv_prob = 1.0;
    cache_write_flag = 0;
    feedannq_res_size = 0; 
    feeduserq_size  = 0;
    use_article_category_id = 0; 
    use_user_locations = 0;
    ori_interest_num = 0;
    ori_querys_size = 0;
    ori_titles_size = 0;
    ad_titles_size = 0;
    news_titles_size = 0;
    key_list_size = 0;
    ann_search_query_size = 0;
    valid_emb_num = 0;
    app_infos_size = 0;
    adrest_ovlexp_buff[0] = '\0';
    feedproxy_ovlexp_buff[0] = '\0';
    predictor_itp_header_buff[0] = '\0';
    usercenter_ovlexp_buff[0] = '\0';
    customercenter_ovlexp_buff[0] = '\0';
    intentservice_ovlexp_buff[0] = '\0';
    rtaserver_ovlexp_buff[0] = '\0';
    predictor_buffer[0] = '\0';

    PROTOBUF_CLEAR_PTR(baidu::feedas::SimulationPblog, simulation_pblog);
    PROTOBUF_CLEAR_PTR(baidu::feedas::bes_req_dump_pblog::BesReqDump, bes_req_dump);
    PROTOBUF_CLEAR_PTR(sonar::interface::SonarFilterInfo, sonar_filter_info);
    PROTOBUF_CLEAR_PTR(baidu::feedas::auto_diagnose_log::AutoDiagnosePblog, auto_diagnose_pblog);
    PROTOBUF_CLEAR_PTR(baidu::feedas::bes_near_line_pblog::BesNearLinePblog, bes_near_line_pblog);
    PROTOBUF_CLEAR_PTR(baidu::feedas::bes_near_line_pblog::BesNearLinePblog, as_sort_advlist_pblog);
    PROTOBUF_CLEAR_PTR(baidu::feedasfunnel::FeedasFunnelInfo, feedas_funnel_info);
    PROTOBUF_CLEAR_PTR(pa::dsp::interface::AdFilter, ad_filter);

    is_user_dislike_info_empty = 0;

    cuid_churn_ratio = 0.0;

    cuid_richq_ratio = 1.0;

    cuid_time_online = 0;
    time_online_based_mincpm = 0.0;

    _autobid_redis_key_vec.clear();
    // 避免向autobid-cache redis发送了异步请求而没有接收引起core
    // 发送与接收逻辑位于两个插件里，此处防止配置出错
    if (_is_send_autobid_cache_req
            && !_is_recv_autobid_cache_req) {
        CFATAL_LOG("send autobid cache req but not recv!!!");
        {
            ::im::gst::QueryEnvCaptureGuard query_env;
            baidu::rpc::Join(_autobid_cache_controller.call_id());
        }
    }

    _autobid_cache_controller.Reset();
    //PROTOBUF_CLEAR(baidu::rpc::RedisRequest, _autobid_redis_req);
    _autobid_redis_req.Clear();
    PROTOBUF_CLEAR(baidu::rpc::RedisResponse, _autobid_redis_response);
    _is_send_autobid_cache_req = false;
    _is_recv_autobid_cache_req = false;
    _autobid_cache_rev_status = false;
    _autobid_cache_mget_time = 0;
    _autobid_unit_map.clear();
    _set_autobid_cache_status = false;
    _autobid_cache_mset_time = 0;
    _autobid_mset_map.clear();

    media_id_mapping_prob = FLAGS_bda_test ? 0.0f : (double)std::rand() / RAND_MAX;

    // one click lift
    _one_click_lift_redis_key_vec.clear();
    if (_is_send_one_click_lift_cache_req
            && !_is_recv_one_click_lift_cache_req) {
        CFATAL_LOG("redis send one click lift req but not recv!!!");
        {
            ::im::gst::QueryEnvCaptureGuard query_env;
            baidu::rpc::Join(_one_click_lift_cache_controller.call_id());
        }
    }
    _one_click_lift_cache_controller.Reset();
    //PROTOBUF_CLEAR(baidu::rpc::RedisRequest, _one_click_lift_redis_req);
    _one_click_lift_redis_req.Clear();
    PROTOBUF_CLEAR(baidu::rpc::RedisResponse, _one_click_lift_redis_response);
    _is_send_one_click_lift_cache_req = false;
    _is_recv_one_click_lift_cache_req = false;
    _one_click_lift_cache_rev_status = false;
    _one_click_lift_cache_mget_time = 0;
    _one_click_lift_plan_map.clear();
    _one_click_lift_save_map.clear();
    _one_click_lift_redis_key_planid_map.clear();

    boost_succeed_flag = false;
    not_need_to_boost_flag = false;
    boost_src_idx = -1;
    boost_des_idx = -1;
    boost_multarget_pricesort_score = 0.0;
    boost_is_use_cupt = false;
    boost_spend_budget_adjust_ratio = 1.0;
    boost_pv_type = feed::BOOST_PV_TYPE_NONE_SUPPORT;


    union_set_ave_cpm.clear();
    union_set_cpm_var.clear();
    union_set_size.clear();
    union_set_trade1.clear();
    random_action_idx.clear();
    advlist_ave_cpm = 0;
    advlist_cpm_var = 0;
    advlist_size = 0;

    _dislike_trade1_vector.clear();
    _user_level = 0;
    _last_ori_richq = 0;

    xbox_ideaid_dedup_set.clear();
    xbox_brand_sign_dedup_set.clear();

    attention_rank_info_vec.clear();
    attention_result_term_vec.clear();

    _enable_assist_attention = 0;
    _assist_attention_weight_coe = 1.0;
    _assist_attention_score_coe = 1.0;
    _assist_attention_term_limit = 0;
    assist_attention_rank_info_vec.clear();

    _trade2_time = 0;
    _winfo_time = 0;
    _user_time = 0;
    _brand_time = 0;
    _idea_time = 0;
    _plan_time = 0;
    _fdmc_time = 0;
    _title_time = 0;
    _parse_upin_time = 0;

    agile_card_response_flag = false;
    agile_card_num_limit = 0;

    _text_hashsign_table.clear();
    showninfo_freq_data.clear();

    _history_ideaid_table.clear();
    _history_userid_table.clear();

    _history_ideaid_vector.clear();
    _history_tradeid_vector.clear();
    _history_brand_vector.clear();
    _history_userid_vector.clear();
    _history_subject_vector.clear();
    _title_signs_vector.clear();

    _histroy_adv_data_list2.clear();
    _adv_vector_map.clear();
    _adv_title_vec_map.clear();
    _adv_query_branch.clear();
    _trade2_is_click.clear();
    _query_is_click.clear();
    _ideaid_query_map.clear();
    _ideaid_trade2_map.clear();

    _high_quality_advs.clear();
    _trade_freq_control_advs.clear();
    _redis_quality_advs.clear();
    _cache_quality_advs.clear();
    _ideaid_srcid_map.clear();

    _zhuida_state_map.clear();

    cibao_wildcard_map.clear();
    aod_cibao_wildcard_map.clear();
    is_use_default_region_wildcard = false;

    if (FLAGS_besas_enable_smart_flow) {
        if (data_prepare_stra_sf_instance.get() != nullptr) {
            data_prepare_stra_sf_instance->clear();
        }
        CDEBUG_LOG("data_prepare_stra_sf_instance clear succ");
    }

    if (FLAGS_besas_enable_main_sf) {
        if (besas_main_sf_instance.get() != nullptr) {
            besas_main_sf_instance->clear();
        }
        CDEBUG_LOG("besas_main_sf_instance clear succ");
    }

    // gst api roiq
    roisortq_only = 0;
    mod_set.clear();
    fastsupport_transtype_set.clear();
    transtype_model_dict.clear();
    is_request_redis_status = 0;

    interact_assistq_industry.clear();
    bes_full_assistq.clear();
    model_id_info.clear();
    
    _qa_is_xbox_talk_fail = false;
    _qa_asp_res_writer = NULL;

    feedbs_query_list.clear();
    feedbs_package_list.clear();
    
    _interest_list.clear();

    _relq_res_list.clear();
    _term_list.clear();
    _user_vec.clear();
    user_profile_index = 0;
    actionq_by_scroll_info = 1000000;
    get_actionq_suc = true;
    _tag_vec_list.clear();
    _video_tag_vec.clear();
    _video_title_vec.clear();
    _brands_from_video_title = ""; // brand_signs extracted from video title, eg. "11111,2222234"

    _req_feedproxy_fail = 0;
    _need_adapt_pic_size = 0;

    _process_xq_list.clear();
    PROTOBUF_CLEAR(feeduserq_if::FeedUserqRes, _feeduserq_res);
    PROTOBUF_CLEAR(feeduserq_if::FeedUserqRes, _feedrichq_rl_res);
    PROTOBUF_CLEAR(feeduserq_if::FeedUserqRes, feedannq_res);
    PROTOBUF_CLEAR(feeduserq_if::FeedUserqRes, deepcfq_res);
    PROTOBUF_CLEAR(feeduserq_if::FeedUserqRes, _videoannq_res);
    PROTOBUF_CLEAR(feeduserq_if::FeedUserqRes, _videofeedannq_res);
    PROTOBUF_CLEAR(feeduserq_if::FeedUserqRes, _novelannq_res);
    PROTOBUF_CLEAR(feeduserq_if::FeedUserqRes, _besannq_res);
    PROTOBUF_CLEAR(feeduserq_if::FeedUserqRes, _besscvrannq_res);
    PROTOBUF_CLEAR(feeduserq_if::FeedUserqRes, _besctcvruserq_res);
    PROTOBUF_CLEAR(feeduserq_if::FeedUserqRes, _bescvruserq_res);
    PROTOBUF_CLEAR(feeduserq_if::FeedUserqRes, _besdeepcvruserq_res);
    PROTOBUF_CLEAR(feeduserq_if::FeedUserqRes, _imageuserq_res);
    PROTOBUF_CLEAR(feeduserq_if::FeedUserqRes, _credit_imageuserq_res);
    PROTOBUF_CLEAR(feeduserq_if::FeedUserqRes, _feedunifysortq_res);
    PROTOBUF_CLEAR(feeduserq_if::FeedUserqRes, _bs_deeproiuserq_res);
    PROTOBUF_CLEAR(feeduserq_if::FeedUserqRes, _mtq_eplay_res);
    PROTOBUF_CLEAR(feeduserq_if::FeedUserqRes, ocpcuserq_res);
    PROTOBUF_CLEAR(feeduserq_if::FeedUserqRes, _roiuserq_res);
    PROTOBUF_CLEAR(feeduserq_if::FeedUserqRes, _ctcvruserq_res);
    PROTOBUF_CLEAR(feeduserq_if::FeedUserqRes, _dislikeuserq_res);
    PROTOBUF_CLEAR(feed::predictor::api::ResQuality, _infortitleq_res);
    PROTOBUF_CLEAR(feed::predictor::api::ResQuality, _dssm_query_res);
    PROTOBUF_CLEAR(feeduserq_if::FeedUserqRes, _elementuserq_res);
    _bes_recall_trade_model_scenes.clear();
    _bes_recall_trade_model_uservecs.clear();
    _bes_recall_u2i_mega_model_uservecs.clear();
    _user_related_adv_res_list.clear();
    _bes_graph_user_vectors.clear();
    _clique_graph_user_vectors.clear();
    PROTOBUF_CLEAR(feeduserq_if::FeedUserqRes, _clique_graph_scene_vector);
    PROTOBUF_CLEAR(feeduserq_if::FeedUserqRes, _clique_graph_scene_vector_clk);
    PROTOBUF_CLEAR(feeduserq_if::FeedUserqRes, _clique_graph_scene_vector_conv);
    PROTOBUF_CLEAR(feeduserq_if::FeedUserqRes, _clique_graph_scene_vector_deepconv);
    PROTOBUF_CLEAR(feeduserq_if::FeedUserqRes, _clique_graph_scene_vector_cpt);
    PROTOBUF_CLEAR(feeduserq_if::FeedUserqRes, _clique_graph_scenek_vector_cpt);
    PROTOBUF_CLEAR(feeduserq_if::FeedUserqRes, _clique_graph_queryq);
    PROTOBUF_CLEAR(feeduserq_if::FeedUserqRes, _bes_recall_u2i_mega_model_scenevecs);
    _clique_graph_scene_vec_vaild_cnt = 0;
    
    _sortq_clique_graph_user_vectors.clear();
    
    _mega_scenevec_cnt = 0;
    _mega_proxy_userscene_cnt0 = 0;
    _mega_proxy_userscene_cnt1 = 0;
    _mega_proxy_userscene_cnt2 = 0;
    PROTOBUF_CLEAR(feed::CliqueGraphUserInfo, _clique_graph_user_info);
    _device_first_pv_date = 0;
    _device_first_pv_interval_days = -1;
    _device_last_pv_date = 0;
    _device_last_pv_interval_days = -1;
    PROTOBUF_CLEAR(bes_user::WangzhuanStatistics, _wangzhuan_statistics_data);
    _hierarchy_trigger_signals.clear();
    // _hierarchy_trigger_signals_xbox_center.clear();
    // _hierarchy_trigger_signals_intent_service.clear();
    PROTOBUF_CLEAR(feed::UserVec, _feed_graph_user_vec);
    PROTOBUF_CLEAR(feed::UserVec, _feed_graph_material_user_vec);
    PROTOBUF_CLEAR(feed::UserVec, _e_commerce_deepcfq_res);
    andersen_feedimage_xbox.clear();
    index_ideadid_map.clear(); //用来存储ideaid在xbox返回中的下标
    request_imageq_num = 0;
    imageq_rec_num.clear();
    imageq_rec.clear();
    imageq_self_num.clear();
    imageq_self.clear();
    imageq_idea_json_map.clear();
    _func_time_tracker.reset();

    ue_title_state = 0;
    ue_trade1_state = 0;
    rl_wctr = 0.0;
    rl_wclkq = 0.0;
    _history_rl_adv_data_list.clear();

    richq_trade1_state = 0;

    pkg_after_prod_num = 0;
    it_after_prod_num = 0;

    elastic_manager.clear();
    trochi_index_conf = nullptr;
    pic3_order_set.clear();
    pic3_order_set_size = 6;
    ord_prog_valid_mt.clear();
    ord_prog_mt_whtlist.clear();
    program_copy_advlist.clear();
    skip_cache_advlist.clear();
    dedup_delete_record_advlist.clear();
    is_next_pv_cpm_revise = 0; 
    cached_src_id = 0; 
    have_cache_boost_adv_list = 0;
    as_entry_have_boost_adv_subject_num = 0;
    as_end_have_boost_adv_subject_num = 0;
    final_replace_old_num = 0;
    boost_adv_num = 0; 
    bes_level = 0;
    bes_pic_image_type_list.clear();
    bes_mt_transform_black_type.clear();
    bes_mt_transform_need = 0;
    bes_mt_transform_type = 0;
    pic_v2h_width = 1140;
    pic_v2h_height = 640;
    bes_request_program_idea = false;
    bes_cpm_thr_list.clear();
    tl_pid = 0;
    tl_cid = 0;
    afd_pid = 0;
    afd_cid = 0;
    intent_pid = 0;
    intent_cid = 0;
    intent_did = 0;
    intent_placeid = 0;
    intent_place_type = 0;
    afd_location_type = 0;
    location_select_type = 0;
    cca_pid = 0;
    cca_cid = 0;
    cca_hit_givt = false;
    cca_other_pid = 0;
    cca_other_cid = 0;

    ns_gid = 0;
    ns_penname.clear();
    ns_site.clear();
    ns_description.clear();
    ns_chaptercount = 0;
    ns_category.clear();
    ns_tagname.clear();
    ns_bookstatus = 0;
    ns_word_sum = 0;
    ns_price_status = 0;
    ns_book_type = 0;
    ns_bookemb.clear();
    ns_pretrain_emb1.clear();
    ns_pretrain_emb2.clear();
    ns_placeholder1 = 0;
    ns_placeholder2 = 0;

    bes_refresh_state.clear();
    bes_refresh_count.clear();
    bes_category_profile.clear();
    bes_site_profile.clear();
    bes_feed_attention_video.clear();
    bes_feed_attention_short_attentions.clear();
    bes_realtime_total_status.clear();
    bes_realtime_ideaid_status.clear();
    bes_realtime_mtid_status.clear();

    history_shows_7day.clear();
    history_fplays_7day.clear();
    history_clks_7day.clear();
    seqs_time_bucket_clk_7day.clear();
    history_splays_7day.clear();
    profile_hour_show_splay_7day.clear();
    profile_time_bucket_show_clk_3day.clear();
    profile_video_url_sign_show_clk_7day.clear();
    profile_trade2_kuaihua_clk_7day.clear();
    profile_mt_id_kuaihua_clk_7day.clear();
    profile_brand_kuaihua_clk_7day.clear();
    profile_hour_show_clk_7day.clear();
    haokan_emb_vec.clear();

    bes_clk_conv_profile_day30_results.clear();
    bes_clk_conv_profile_day7_results.clear();

    need_redis_cluster_update = true;
    need_redis_update = true;
    filter_q_cache_need_update = false;
    xbox_records.clear();
    predictor_records.clear();
    uid_embed.clear();
    uid_embed_vec.clear();
    cache_info.clear();

    is_dirty_device = false;
    buy_sell_device_meta = nullptr;
    virtual_pcid = 0;
    buy_sell_device_level = 0;
    iaa_buy_value = 0;
    iaa_freq_value = 0;
    cvt_crowd.clear();
    buy_sell_hack_mining_type = 0;
    active_blacklist_userids.clear();
    iaa_buy_redis_read_info.clear();
    iaa_buy_redis_write_info.clear();
    iaa_userids.clear();
    iaa_buy_redis.initialize();
    iaa_freq_redis.initialize();
    iaa_install_redis.initialize();
    _appsid_property.clear();
    _valid_mt_comp_list.clear();
    _valid_mt_comp_list_str.clear();
    redis_install_response_new.clear();
    antou_freq_redis.initialize();
    redis_antou_freq_response_new.clear();
    mt_comp_redis.initialize();
    mt_comp_redis.set_status(false);

    bid_traces.clear();
    price_traces.clear();
    adcpm_ratio_traces.clear();
    bes_static_params.clear();

    _bes_realtime_query_list.Clear();
    _bes_realtime_query_list_write.Clear();
    _bes_realtime_query_redis_keys.clear();

    iap_media_info_ptr = nullptr;
    expand_asn_params_ptr = nullptr;

    trade_tags.clear();
    trigger_signal_mining_type = 0;

    filter_cache_write.clear();
    cache_type = 0;
    filter_cache_read.clear();
    cur_idea_set.clear();
    cur_unit_set.clear();
    cur_qcache_idea_set.clear();
    q_cache_map.clear();
    real_roiq_total = 0;
    real_deeproiq_total = 0;
    real_ctrq_total = 0;
    real_eplayq_total = 0;
    cache_roiq_total = 0;
    cache_deeproiq_total = 0;
    cache_ctrq_total = 0;
    cache_eplayq_total = 0;
    hit_qcache_cnt = 0;
    deep_hit_cnt = 0;
    deep_cache_cnt = 0;
    hit_filter_cache = 0;
    filter_ori_len = 0;
    valid_filter_len = 0;
    invalid_filter_len = 0;
    filter_write_len = 0;
    filter_dedup_len = 0;
    filter_merge_len = 0;
    filnal_filter_write_len = 0;
    qcache_write.clear();
    qcache_dedup_len = 0;
    qcache_read.clear();
    hit_qcache = 0;
    qcache_ori_len = 0;
    valid_qcache_len = 0;
    invalid_qcache_len = 0;
    qcache_write_len = 0;
    qcache_merge_len = 0;
    filnal_qcache_write_len = 0;

    filter_cache_unit_monitor_set.clear();
    filter_cache_idea_monitor_set.clear();
    proxy_resp_cache_unit_num = 0;
    proxy_resp_cache_idea_num = 0;
    filt_cache_write_unit_num = 0;
    filt_cache_write_idea_num = 0;
    show_control_cache_unit_num = 0;
    show_control_cache_idea_num = 0;

    pcache_info.clear();

    src_info = NULL;
    eureka_cache_unit_size = 0;
    eureka_cache_idea_size = 0;
    eureka_cache_cur_pv_idea_size = 0;
    eureka_cache_cur_pv_unit_size = 0;
    program_idea_filter.clear();
    invalid_mtq_mtid.clear();
    _sdk_applist_flag = 0;
    _mtj_applist_flag = 0;
    _getui_applist_flag = 0;
    _sdk_applist_num = 0;
    _mtj_applist_num = 0;
    _getui_applist_num = 0;
    _invest_will = 0;
    _latest_freq_control_idea = DislikeAdvItem();

    is_eq_affected_flow = false;
    PROTOBUF_CLEAR(feed::predictor::api::UserEmbeddingData, asq_embd_data);
    _asq_embd_data_pbz = NULL;
    _trueview_exposure_time_set.clear();

    is_usercenter_succ = false;
    is_uc_freq_succ = false;
    predictor_status.clear();

    examq_cur_rank = 1;
    examq_rank_map.clear();

    program_idea_filter.clear();
    pg_freq.clear();
    best_title_num = 0;
    sec_req_roiq_ctrq_trunc_num = 0;
    is_prog_super_framework = 0;
    is_prog_lightweight_framework = 0;
    prog_flow_level = 0;

    req_asq_roiq_sec_suc = 0;
    title_num_select_based_on_titleq = 0;
    best_pic_num = 0;
    pic_num_select_based_on_imageq = 0;
    best_adv_num = 0;
    best_adv_num_select_based_on_ee = 0;
    sigpic_to_multipic_max_num = 0;
    mt_set.clear();
    max_program_idea_quota = 0;
    program_xbox_version = 0;
    program_poster_replace_type = 0;

    is_need_video_length_filter = 0;
    max_ad_duration = 10000;
    min_user_video_length = 0;
    news_video_time_length = 0;


    //是否包含bes冷启扶持广告
    has_bes_coldboot_support_adv = false;

    //用户第几次刷广告
    bes_deviceid_pv = -1;
    bes_deviceid_pv_group10 = -1;
    bes_deviceid_pv_group100 = -1;
    bes_deviceid_pv_acquired = false;
    bes_shuaci_level = 0;

    besctrq_cache_stat = 0;

    confi_eshow = 0;
    confi_click = 0;
    confi_ocpc_eshow = 0;
    confi_ocpc_conv = 0;
    program_strategy = 0;
    title_num_mtq = 0;
    pic_num_mtq = 0;
    comb_num_mtq = 0;
    title_num_fir_stage = 0;
    pic_num_fir_stage = 0;
    comb_num_fir_stage = 0;
    select_set_prob = 0.0;
    select_big_prob = 0.0;
    select_multi_prob = 0.0;
    select_video_prob = 0.0;
    select_fir_stage_prob = 0.0;
    epsilon = 0.0;
    support_architecture_strategies.clear();
    mtq_xbox_name.clear();
    deep_mtq_xbox_name.clear();
    deep_mtq_uservec_loc.clear();
    bs_deeproiq_xbox_name.clear();
    mtq_eplay_xbox_name.clear();
    mtq_cmd_name.clear();
    mtq_comb_feasign.clear();
    primary_mtq_uservec_len = 64;
    is_program_select_material_srcid = false;
    is_program_idea_srcid = false;
    is_smart_title_srcid = false;
    is_program_req_new_xbox = false;//req old xbox default
    program_xbox_name.clear();
    req_xbox_quota_limit = 0;
    generate_first_stage_all = 0;
    enable_elementq_srcid = false;
    program_idea_mt_revise_valid_srcid_set.clear();

    need_full_width_title = false;

    titleq_softmax_w0 = 1.0;
    titleq_softmax_w1 = 1.0;
    titleq_softmax_b0 = 0.0;
    titleq_softmax_b1 = 0.0;

    device_id_is_valid = true;
    ios_device_id_all_null = false;

    feed_eshow_level = 0;
    feed_charge_level = 0;
    feed_charge_level_adjust_by_active_level = 0;
    arpu_level_posq_thr_coe = 1.0;
    city_level_posq_thr_coe = 1.0;
    user_clk_ratio = 1.0;
    pos_show_ratio_thr = 1.0;
    is_position_promotion_special_refresh_state = false;
    positionq_rank_pos_map.clear();
    positionq_list_str.clear();
    positionq_ue_list_str.clear();
    positionq_eshow_list_str.clear();
    cross_pv_adv_str.clear();
    is_pull_down_refresh_state = false;
    is_first_session_refresh_num = false;
    pos_arpu_level_posq_thr_coe_map.clear();
    pos_city_level_posq_thr_coe_map.clear();
    project_shidian_revert_flag = false;

    cpm_thr_adjust_coe_by_arpu = 1.0;

    posq_style_req_num = 0;
    posq_ue_style_req_num = 0;
    posq_eshow_style_req_num = 0;
    usq_style_req_num = 0;
    roiq_area_style_req_num = 0;

    cur_candidate_rank_postep_list_map.clear();
    cur_posq_ue_candidate_rank_postep_list_map.clear();
    cur_posq_eshow_candidate_rank_postep_list_map.clear();
    position_promotion_not_allowed_set.clear();

    trade1_clk_seq.clear();
    trade2_clk_seq.clear();
    brand_clk_seq.clear();
    word_clk_seq.clear();
    clk_unitid_set.clear();
    user_history_click_unitid_set.clear();
    union_id.clear();
    
    bes_media_package_tag_version.clear();
    applist_from_sdklog_vec.clear();
    yifang_crowdid_list.clear();
    bes_target_tag_vec.clear();
    cuid_tag = 0;
    cuid_tag_new = 0;
    user_source[0] = '\0';
    
    bes_efi_shows_white_entity_set.clear();

    user_preference_ctrl_ad_map.clear();
    preference_exit_total_num_mincpm = 0;
    preference_exit_total_num_minbid = 0;

    _ums_advanced_user = 0;

    trun_video_replace_fail_num = 0;
    trun_video_replace_succ_num = 0;
    trun_video_replace_fail_vids.clear();

    video_coldboot_max_cpm = 0;
    video_coldboot_base_cpm = 0;
    video_coldboot_cpm_w = 0.0;
    need_video_coldboot = false;

    user_trade_tag_based_ctr_thr_ratio_map.clear();
    user_trade_tag_based_cpm_thr_ratio_map.clear();

    strategy_cpm_thr_map.clear();
    strategy_ctr_thr_map.clear();

    ue_related_filt_info_table.clear();

    cuid_eshow_control_tags.clear();
    if (FLAGS_enable_customercenter && customercenter != NULL) {
        customercenter->clear();
    }
    if (FLAGS_enable_smallapp_judge && smallapp_judge != NULL) {
        smallapp_judge->clear();
    }

    if (FLAGS_enable_antiService && anti_service != NULL) {
        anti_service->clear();
    }

    title_trunc_bottom_num = 0;
    title_trunc_top_num = 0;

    _automedia_userid_tag_priority.clear();
    _automedia_userid_mining_type.clear();

    _automedia_userid_tag_priority_vec.clear();

    _automedia_tag_priority_vec.clear();

    _automedia_userid_map_tag.clear();

    _bes_target_tag_userid_set.clear();

    _use_xiaomi_mobile = false;

    // bes ctcvrq替换roiq流量标记
    _bes_pv_bsroiq_replace_asroiq = false;
    _bes_adv_bsroiq_replace_asroiq = false;

   /****** bes 全系统机制相关字段 ******/
   _bes_flow_price_methon = DFT_PRICE;
   _cpx_price_ratio = 0;
   /****** bes 全系统机制相关字段 ******/

   /****** bes mvp相关字段 ******/
   _bes_pv_mvp_need_backfill_support = false;
   /****** bes mvp相关字段 ******/

    /****** BE 扶持机制相关打点 ******/
    _bes_pv_need_strong_support = false;
    _bes_pv_need_coldboost_support = false;
    _bes_pv_need_cpm_support = false;
    _bes_pv_need_backfill_support = false;
    _bes_pv_need_top_support = false;
    _bes_boost_pv_level = 0;
    _bes_boost_black_support_type = 0;

    _bes_pv_support_sort_target = BesSupportCpmMax;
    _bes_coldboot_total_cpm = 0;
    _bes_pv_hit_tu_blacklist = false;
    _bes_pv_need_under_cpm = false;

    _bes_pv_backfill_truncate_num = 0;
    _bes_pv_backfill_adcpm_sum = 0;
    _bes_flow_adcpm_type = BES_FLOW_MINCPM_OTHER;
    /****** BE 扶持机制相关打点 ******/

    // clear convprofile

    attention_video_convprofile = "-";
    short_attentions_convprofile = "-";
    attention_statics_convprofile = "-";
    secondary_cate_convprofile = "-";
    video_subcate_convprofile = "-";
    news_style_convprofile = "-";
    short_recent_convprofile = "-";
    age_gender_convprofile = "-";
    refresh_convprofile = "-";
    feedas_cur_time = time(NULL);
    // clear bes session profile 
    bes_userid_timegap_clk_conv_profile_week = "-";
    bes_planid_timegap_clk_conv_profile_week = "-";
    bes_unitid_timegap_clk_conv_profile_week = "-";
    bes_ideaid_timegap_clk_conv_profile_week = "-";
    bes_mtid_timegap_clk_conv_profile_week = "-";
    bes_brand_timegap_clk_conv_profile_week = "-";
    bes_subject_timegap_clk_conv_profile_week = "-";
    bes_megtrade_timegap_clk_conv_profile_week = "-";
    bes_cmatch_rank_timegap_clk_conv_profile_week = "-";
    bes_tu_timegap_clk_conv_profile_week = "-";
    bes_transtype_timegap_clk_conv_profile_week = "-";
    bes_deviceidpv_timegap_clk_conv_profile_week = "-";

    //bes eshow click session
    bes_cmatch_eshow_click_session_48hour = "-";
    bes_userid_eshow_click_session_48hour = "-";
    bes_ideaid_eshow_click_session_48hour = "-";
    bes_rank_eshow_click_session_48hour = "-";
    bes_query_eshow_click_session_48hour = "-";
    bes_brand_eshow_click_session_48hour = "-";
    bes_planid_eshow_click_session_48hour = "-";
    bes_unitid_eshow_click_session_48hour = "-";
    bes_appid_eshow_click_session_48hour = "-";
    bes_app_sid_eshow_click_session_48hour = "-";
    bes_mt_id_eshow_click_session_48hour = "-";
    bes_deviceid_pv_eshow_click_session_48hour = "-";
    bes_video_id_eshow_click_session_48hour = "-";
    bes_subject_sign_eshow_click_session_48hour = "-";
    bes_app_trade2_eshow_click_session_48hour = "-";

    //bes click session
    bes_cmatch_click_session_48hour = "-";
    bes_userid_click_session_48hour = "-";
    bes_ideaid_click_session_48hour = "-";
    bes_unitid_click_session_48hour = "-";
    bes_appid_click_session_48hour = "-";
    bes_app_sid_click_session_48hour = "-";

    // clear bes deep session 
    if g_switches_on(enable_compute_bes_deep_long_cvt) {
        bes_subject_deep_session = "-\x02-\x02-";
        bes_brand_deep_session = "-\x02-\x02-";
        bes_userid_deep_session = "-\x02-\x02-";
        bes_unitid_deep_session = "-\x02-\x02-";
        bes_ideaid_deep_session = "-\x02-\x02-";
        bes_feed_ori_mtid_deep_session = "-\x02-\x02-";
        bes_transtype_deep_session = "-\x02-\x02-";
        bes_cmatch_deep_session = "-\x02-\x02-";
        bes_charge_name_deep_session = "-\x02-\x02-";
        bes_app_sid_deep_session = "-\x02-\x02-";
        bes_tu_deep_session = "-\x02-\x02-";
        bes_media_category_deep_session = "-\x02-\x02-";
        bes_wnettype_deep_session = "-\x02-\x02-";
        bes_ad_app_id_deep_session = "-\x02-\x02-";
    } else {
        bes_subject_deep_session = "-";
        bes_brand_deep_session = "-";
        bes_userid_deep_session = "-";
        bes_unitid_deep_session = "-";
        bes_ideaid_deep_session = "-";
        bes_feed_ori_mtid_deep_session = "-";
        bes_transtype_deep_session = "-";
        bes_cmatch_deep_session = "-";
        bes_charge_name_deep_session = "-";
        bes_app_sid_deep_session = "-";
        bes_tu_deep_session = "-";
        bes_media_category_deep_session = "-";
        bes_wnettype_deep_session = "-";
        bes_ad_app_id_deep_session = "-";
    }

    
    // bes_mtj_profile
    bes_mtj_title_term_7day_profile = "-";  
    
    //bes mobile brand info
    dev_sale_price = "-";
    dev_cur_price = "-";
    dev_month_gap = "-";

    //bes phone location info
    merged_phone_loc_cid = DEFAULT_MERGE_MAGIC;
    merged_phone_loc_pid = DEFAULT_MERGE_VALUE;
    merged_phone_loc_source = DEFAULT_MERGE_VALUE;

    //bes newtrade profile
    newtrade_appsid_matrix_profile = "-";
    newtrade_appsid_trade_1st_profile = "-";
    newtrade_appsid_trade_2nd_profile = "-";
    newtrade_tu_crowd_tag_profile = "-";
    newtrade_tu_crowd_channel_profile = "-";

    //dev_entity_clk_conv_1m_cate_profile_address
    bes_address_level = "-";
    dev_entity_clk_1m_cate_profile = "-";
    dev_entity_cv_1m_cate_profile = "-";
    dev_entity_clk_1m_profile = "-";
    dev_entity_cv_1m_profile = "-";

 
    // k_entity_profle
    bes_k_entity = "-";
    bes_k_root_cate = "-";
    bes_k_leaf_cate = "-";
 
    //bes clkpatterns and interest terms
    clks_pattern_bes = "-";
    main_interest_2day_bes = "-";
    general_interest_2day_bes = "-";
    main_interest_7day_bes = "-";
    general_interest_7day_bes = "-";
    main_interest_14day_bes = "-";
    general_interest_14day_bes = "-";
    main_interest_30day_bes = "-";
    general_interest_30day_bes = "-";

    clks_pattern_mtj = "-";
    main_interest_2day_mtj = "-";
    general_interest_2day_mtj = "-";
    main_interest_7day_mtj = "-";
    general_interest_7day_mtj = "-";
    main_interest_14day_mtj = "-";
    general_interest_14day_mtj = "-";
    main_interest_30day_mtj = "-";
    general_interest_30day_mtj = "-";

    // bes game trade profile
    game_query_profile = "-";
    game_title_profile = "-";
    game_gt_profile = "-";
    game_tag_profile = "-";
    game_mtj_title_profile = "-";
    game_entity_profile = "-";
    game_tieba_profile = "-";
    game_attention = "-"; 

    // bes Idtype fea
    media_idtype_map.clear();
    media_idtype_info = "-";
    media_valid_idtype_info = "-";

    bes_lptime_profile_fea.Clear();

    bes_cuidbook_fea.Clear();
    bes_at_cuidbook_fea.Clear();
    bes_dxd_fea.Clear();
    bes_history_query_fea.Clear();
    bes_appsid_user_action.Clear();
    bes_user_visit_action.Clear();
    bes_user_k_action.Clear();
    bes_user_action_str_intent = "-";
    bes_long_gs.Clear();

    pv_has_rta_bid_type = false;
    pv_cpc_rta_bid = 0;
    pv_has_hot_tag = false;

    interest_in_game = false;
    search_game_time = 0;
    attention_word_num = 0;

    // media feature
    clk_as_csid_prof = "-";
    clk_as_vid_prof = "-";
    clk_as_4w1_prof = "-";
    clk_vs_csid_prof = "-";
    clk_vs_vid_prof = "-";
    clk_vs_4w1_prof = "-";
    eplay_vs_coec = "-";

    // 60 * 60 * 24 = 86400, when logging, more than or equal to 86400 will be set '-'
    last_refresh2now = 86400;
    session_start2now = 86400;

    is_immersive_play = false;

    kfield_keys_info_map.clear();

    need_request_preconvq.clear();

    reshow_userid_set.clear();
    reshow_userid_exclusion_set.clear();
    _need_reshow = false;

    rt_play_time_list.clear();
    rt_play_ratio_list.clear();
    rt_expose_tonow_list.clear();
    rt_time_tonow_list.clear();
    rt_nums_tonow_list.clear();
    rt_full_stat_list.clear();
    rt_clk_userid_list.clear();
    splay_mt_id_profile_8hour.clear();
    splay_total_profile_8hour.clear();
    splay_bucket_nums.clear();
    splay_trade2_profile_8hour.clear();
    rt_trade2_playtimes_map.clear();
    rt_brandsign_playtimes_map.clear();
    has_video_session_feas = false;
    _video_session_cmatches.clear();

    /****** BES保价报价相关字段 ******/
    _is_adcpm_strategy_tu = false;
    bes_adcpm_flow_type = BES_DEFAULT_FLOW;
    bes_adcpm_target_ratio = 0.60;
    bes_adcpm_min_ratio = 1.0;
    bes_adcpm_max_ratio = 1.0;
    _adcpm_bucket_list.clear();
    /****** BES保价报价相关字段 ******/

    /****** BES竞得率实时决策字段 ******/
    winq_shows_up_adjust_ratio = 1.0;
    winq_eshow_status = 0;
    /****** BES竞得率实时决策字段 ******/

    /****** 机制优选(端智能)字段 ******/
    _pv_mt_comp_whitelist = false;
    _pv_mt_comp_blacklist = false;
    /****** 机制优选(端智能)字段 ******/

    /****** 曝光频控(扶持统一)字段 ******/
    eshow_freq_control_userid_set.clear();
    eshow_freq_cnt = 0;
    eshow_xbox_succ = false;
    bid_eshow_thr = INT_MAX;
    price_eshow_thr = INT_MAX;
    adcpm_ratio_eshow_thr = INT_MAX;
    mt_comp_eshow_thr = INT_MAX;
    fc_stra_label = 0;
    pv_ee_ratio = 1.0;
    ctr_ee_ratio_bucket_list.clear();
    /****** 曝光频控(扶持统一)字段 ******/

    acb_level_bucket_list.clear();
    iaa_shuaci_pv = 0;

    //激励图集相关字段
    _is_support_encourage_pics = false;

    _is_cache_take_onlineq = false;

    _bes_pd_tu_mincpm_strategy = 0;
    
    pa_is_only_oaid = false;
    pa_is_use_oaid = false;
    is_parse_bes_wise_query_list = false;
    
    global_tower_tag = 0;
    
    // 设置随机圈流量的比例
    user_qratio_adjust_random_rate = 0;

    is_bes_zhitou_url = false;

    is_shoubai_bes_overlap_ann = false;

    is_baidu_inter_media = false;

    _is_use_persuit_comp = 0;

    bes_crowd_remark_freq_msg_map.clear();
    bes_crowd_tag_freq_msg_map.clear();
    automedia_userid_tag.clear();
    bes_freq_control_tag.clear();
    bes_crowd_remark_need_freq = false;
    bes_crowd_tag_need_freq = false;

    dt_interest_1 = "-";
    dt_interest_2 = "-";
    interest_1_query_info.clear();
    interest_2_query_info.clear();
    xiutan_app_name = "-";
    xiutan_app_trade = "-";
    adv_cache_type = 0;

    medium_category = "-";
    sub_medium_category = "-";
    is_earning_online = "-";

    // 用户模型实体
    user_intention_ad_list.clear();
    user_intention_query_list.clear();
    user_intention_short_zhuida_list.clear();
    user_intention_app_list.clear();
    user_intention_merged_list.clear();
    device_brand_format_dict_ptr = nullptr;
    bes_third_adx_adcpm_ratio = 1.0;

    user_query_bidword_list.clear();
    user_title_bidword_list.clear();
    
    us_interest_180days_conv = "";
    us_interest_180days_clk = "";
    us_interest_30days_conv = "";
    us_interest_30days_clk = "";
    us_interest_7days_conv = "";
    us_interest_7days_clk = "";

    winq_adx_brand = "-";
    winq_adx_bucket_left = 0;
    winq_adx_bucket_right = 0;
    winq_param1 = 0;
    winq_param2 = 0;
    adx_winq_stra = 0;
    winq_request_model_tag = 0;
    survival_winq_list.clear();

    winq_efc_label = 0;

    winserver_info = "";

    // 近24小时广告点击&播放list
    _realtime_ad_list.clear();
    _realtime_ad_cmatch_whitelist.clear();

    // jianfang expo list
    _jianfang_adv_eshow_list.clear();
    _jianfang_userid_list.clear();
    _jianfang_cmatches.clear();
    ue_filt_entity_list.clear();
    ue_filt_trade_list.clear();
    jf_show_size = 0;
    jf_entity_cnt = 0;
    jf_entity_filt_cnt = 0;

    // user pop sum
    _user_pop_sum.clear();

    video_funnel_info_notice_str.clear();

    candidate_bid.clear();
    candidate_obid.clear();
    candidate_reach_adjust_coe.clear();
    candidate_cpm.clear();
    candidate_price.clear();
    trans_success_ad_num = 0;
    trans_fail_ad_num = 0;
    after_filter_ad_num = 0;
    real_need_trans_ad_num = 0;
    _videoq_clk_advs.clear();
    _videoq_eplay_advs.clear();
    is_setvideoq_emb = false;
    _videoq_emb_data.clear();
    _videoq_emb_dict.clear();

    mmidct_clkads.clear();
    mmdict_eplayads.clear();
    mmdict_clkfeas.clear();
    mmdict_eplayfeas.clear();

    candidate_max_cpm = 0.0;
    agile_control_typeid2bitmap.clear();

    rand_seed = 0;

    rec24h_quant_cluster_list.clear();
    rec24h_quant_category.clear();
    rec24h_quant_cluster1.clear();
    rec24h_quant_cluster2.clear();
    rec24h_quant_cluster3.clear();
    rec24h_quant_cluster4.clear();

    eplay_30d_title_coa_mmdict.clear();
    eplay_30d_title_fine_mmdict.clear();
    eplay_30d_title_coa_wcnt_mmdict.clear();
    eplay_30d_title_fine_wcnt_mmdict.clear();

    eplay_30d_url_coa_mmdict.clear();
    eplay_30d_url_fine_mmdict.clear();
    eplay_30d_url_coa_wcnt_mmdict.clear();
    eplay_30d_url_fine_wcnt_mmdict.clear();

    eplay_30days_ideaid.clear();

    rank_pos_params_map.clear();

    _long_feed_ad_eplay_list.clear();
    _long_wise_query_list.clear();
    
    _fc_click_ad_list.clear();
    _fc_conv_ad_list.clear();

    bes_wise_query_list.clear();

    appstore_search_query_list_short.clear();
    appstore_search_query_list_long.clear();

    is_parse_operator_id = false;
    operator_id = 0;

    click_titles_180days.clear();

    transtype_need_request_k12flq.clear();
    ovlexp_set.clear();

    feed_rta_user_info_map.clear();
    rta_client.clear();
    
    caid_vec.clear();
    rta_ios_aaid.clear();
    rta_ios_bt.clear();
    rta_ios_ut.clear();
    file_boot_time[0] = '\0';
    paid.clear();
    
    floor_ctrl_time_interval = 0;
    floor_interval_lower_limit = 0;
    floor_interval_upper_limit = 0;
    floor_request_trigger_count = 0;
    refresh_first_floor = 0;
    boot_first_floor = 0;

    long_play_request_time = -1;
    long_play_insert_time = -1;
    long_play_refresh_first_floor = 0;

    haokan_interaction = 0;
    haokan_protected_user_type = 0;

    ue_entity_threshold_map.clear();
    ue_trade_threshold_map.clear();
    ue_zhuida_move_down_params.clear();

    download_filter_work = 0;
    download_filter_count = 0;

    //video cdn restrict
    enable_video_cdn_restrict = false;
    video_speed_control_download_times = 0;
    video_speed_control_split_second = 0;
    bd265_video_play_score = -1;
    bd265_video_device_score = -1;

    enable_program_transform = false;
    program_transform_ftype_set.clear();

    bes_banner_transform_identify_ziti.clear();
    open_screen_size_id_map.clear();

    boost_adv_operation_num = 0;
    boost_adv_normal_num = 0;
    boost_adv_operation_add_delta_cpm_num = 0;
    boost_adv_normal_add_delta_cpm_num = 0;
    global_bid_adjustment_num = 0;

    need_new_download_url = false;

    is_need_remove_title_wildcard = false;

    vc_upin_user_dedup_set.clear();

    not_request_feedpat = false;
    is_antisend = false;

    // 放在最后！放在最后！放在最后！
    _region.reset();
    // _xbox_region.reset();
    if (FLAGS_enable_request_pat) {
        pat_client->clear();
    }
    is_request_rtaserver = true;
    if (FLAGS_enable_pdsuserq_client) {
        pdsuserq_client->clear();
    }

    record_crowd_index_set.clear();

    acg_person_credit = 0;
    acg_job_stable = 0;
    acg_high_consumer = 0;
    acg_bx_score_13 = 0;
    acg_bx_score_10 = 0;
    acg_wx_model_694 = 0;
    acg_newuser = 0;
    acg_za_fraud = 0;
    acg_jiexin_score = 0;
    final_position_reset_count = 0;

    skip_splice_open_screen = false;

    headers.clear();

    sdk_total_profile.clear();
    sdk_cmatch_profile.clear();
    sdk_trade_profile.clear();
    sdk_brand_profile.clear();
    sdk_apppkg_profile.clear();
    sdk_gamename_profile.clear();
    sdk_gametag_profile.clear();
    
    // ltvq_multi_class
    ltvq_multi_class_untrusty_area_left_vector.clear();
    ltvq_multi_class_untrusty_area_right_vector.clear();
    ltvq_multi_class_untrusty_area_bid_ratio_vector.clear();

    game_crowd_id = 0;
    bes_ann_info_map.clear();
    timeout_truncate_adv_num = 0;

    has_freq_loc = false;
    is_offsite_crowd = true;

    realtime_subject_eshow_sequence_map.clear();
    realtime_subject_click_sequence_map.clear();
    realtime_entity_eshow_sequence_map.clear();
    realtime_entity_click_sequence_map.clear();
    realtime_brand_eshow_sequence_map.clear();
    realtime_brand_click_sequence_map.clear();

    mri_adv_monitor.clear();
    skip_lite_intent = false;
    device_id_cache[0] = '\0';

    cmatch_transtype_list_vector.clear();
    cmatch_first = false;
    clk_num_last_pv = 0;
    roiq_cmatch_tower_idx_str.clear();
    cmatch_tower_idx_str.clear();
    transtype_list_vector.clear();

    video_entity_profile.clear();
    video_mmdict_profile.clear();
    is_need_video_mmdict_profile = false;
    is_need_proxy_assistq = false;
    video_content_tag_profile.clear();
    hit_tu_level = false;

    xbox_model_configs.clear();
    need_request_xbox_models.clear();
    xbox_qvalue_by_cuid.clear();
    xbox_qvalue_by_modelid.clear();
    
    pv_assistq_models.clear();
    modelid_predictor_mapping.clear();

    query_cputime.store(0, std::memory_order_relaxed);
    main_search_thread_cputime = -1;

    mri_need_trace = 0;
    online_list_set.clear();
    get_empty_cache = false;

    invalid_deviceid = false;
    new_strategy_framework_stats->clear();
    tu_in_empty_blacklist = false;
    cache_empty_by_epvq = 0;

    // 一键继承相关
    inheritor_to_be_bound_num = 0;
    inheritor_bound_num = 0;
    inheritor_orphan_adv_num = 0;
    inheritor_parent_filtered_adv_num = 0;
    inheritor_parent_preempted_adv_num = 0;
    inheritor_adv_dedup_num = 0;
    being_inherited_adv_dedup_num = 0;

    is_satisfy_q_inheritance_condition = false;

    device_selling_price = 0;
    device_current_price = 0;
    device_selling_timestamp = 0;

    md5_device_id.clear();
    base64_device_id.clear();

    moduleid_to_metric_map.clear();
    moduleid_to_metric_map = {
        {BESAS, 0},
        {BESPREDICTORSUM, 0},
        {BESADV, 0},
        {BESINDEX, 0},
        {BESADPLUSINDEX, 0},
        {BESINDEXPLUS, 0},
        {TRADEINDEX, 0},
        {TRADETURBO, 0}
    };
    predictor_cputms.clear();

    device_id_type = 0;
    c_stat = 0;

    // time
    if (FLAGS_yacl_set_hour_condition) {
        memset(&now, 0, sizeof(now));
        memset(&now_tm, 0, sizeof(now_tm));
    }
    
    _deviceid_null = false;

    _compet_status = false;
    _compet_price = 0;
    _compet_boost_v1 = false;
    _compet_fc_ratio = 1.0;
    _compet_back_type = 0;

    media_groupid.clear();
    
    if (FLAGS_enable_besproxy_nanoservice) {
        besproxy_nanosvr_qctx.clear();
        if (besproxy_completion) {
            delete besproxy_completion;
        }
        besproxy_completion = NULL;
    }

    if (FLAGS_enable_rta_idea_bid) {
        rtaserver_bid_client.reset();
    }

    if (FLAGS_qa_full_cov) {
        bthread_setspecific(for_ep::bthread_for_ep_sid, (void *)aspreq_data.search_id);
        for_ep::thread_for_ep_sid[0] = '\0';
    }

    if (FLAGS_enable_sonar_trace) {
        if (sonar_mgr != NULL) {
            sonar_mgr->reset();
        }

        if (proxy_sonar_handler != NULL) {
            proxy_sonar_handler->reset();
        }
    } 

    if (FLAGS_enable_besas_flow_control) {
        flow_control_manager.clear();
    }
    // _xbox_query_context.reset();

    userid_show_control_cmatches.clear();
    userid_adv_show_map.clear();

    nearline_adv_items.clear();

    if (FLAGS_new_nl_platform || FLAGS_nl_post_processing) {
        _write_handler->clear();
        nl_write_2_redis_count = 0;
        has_write_pv_com_cache = false;
    }

    if (FLAGS_eyeserver_req) {
        for (auto iter : eyeserver_resp_ques) {
            if (iter.second != nullptr) {
                iter.second->Clear();
            }
        }
        if (default_eyeserver_resp) {
            default_eyeserver_resp->Clear();
        }
    }

    stra_adv_stat.clear();
    monitor_exposure_url_black_wildcards.clear();
    CDEBUG_LOG("thread_ptr:%p, q_env:%p", thread_data_ptr, im::gst::g_tls_query_env);

    CDEBUG_LOG("thread data clear td:%p xbox::%p", this, xbox::xbox_query_context);
    return 0;
}

int ThreadData::data_prepare_stra_sf_init() {
    if (DataPrepareStraSmartFlow::is_main_smart_flow) {
        data_prepare_stra_sf_instance = PD()->data_prepare_stra_smart_flow()->get_graph_instance();
        if (data_prepare_stra_sf_instance.get() == nullptr) {
            CFATAL_LOG("get data prepare stra smartflow instance failed");
            return -1;
        }
    }

    CDEBUG_LOG("data prepare stra smartflow init succ");
    return 0;
}

int ThreadData::besas_main_sf_init() {
    if (BesasMainSmartFlow::is_main_smart_flow) {
        besas_main_sf_instance = PD()->besas_main_smart_flow()->get_graph_instance();
        if (besas_main_sf_instance.get() == nullptr) {
            CFATAL_LOG("get besas main smartflow instance failed");
            return -1;
        }
    }

    CDEBUG_LOG("besas main sf init succ");
    return 0;
}

void QueryEnv::reset() {
    CDEBUG_LOG("reset %p ", im::gst::g_tls_query_env);
    if (im::g_mempool == NULL) {
        CFATAL_LOG("reset:g_mempool is NULL");
        im::g_mempool = new im::Mempool;
    }
    im::g_mempool->release_block();
    // if (FLAGS_besas_smart_flow_add_node) {
    //     _g_feedas_search_id = nullptr;
    //     im::aserver::__aserver_search_id = nullptr;
    //     _g_feedas_search_id_uint64 = 0;
    //     thread_data_ptr = nullptr;
    //     thread_init_succ = false;
    //     xbox::xbox_query_context = nullptr;
    // }
}


void QueryEnv::construct() {
    _g_feedas_search_id = _sid;
    im::aserver::__aserver_search_id = _sid;
    if (_td_ptr) {
        _g_feedas_search_id_uint64 = _td_ptr->aspreq_data.qid_64;
    }

    CDEBUG_LOG("constructor %p:%p [%s:%p]", this, im::gst::g_tls_query_env, _sid, _td_ptr);

    if (im::g_mempool == NULL) {
        CFATAL_LOG("construct:g_mempool is NULL");
        im::g_mempool = new im::Mempool;
    }
    
    if (_region == NULL) {
        CFATAL_LOG("construct:_region is NULL");
    }
    im::g_mempool->reset_region(_region);

    if (_zcopy_region) {
        _zcopy_region->reset(im::GlobalMempool::instance());
        im::zcopy::g_message_region = _zcopy_region;
    }

    if (im::remix::Environment::get_instance()->get_yacl_manager().set_thread_context(*_yacl_context) < 0) {
        CFATAL_LOG("set yacl thread context fail."); 
    }

    if (_g_query_context_manager == NULL) {
        CFATAL_LOG("construct _g_query_context_manager is NULL");
    }
    im::mri::g_query_context_manager = _g_query_context_manager;

    if (_xbox_query_context) {
        xbox::xbox_query_context = _xbox_query_context;
        im::RegionBasedMempool<xbox::QueryContext>::instance()->reset_region(_task_region);
    }

    // if (FLAGS_besas_smart_flow_add_node && _xbox_query_context) {
    //     xbox::xbox_query_context = _xbox_query_context;
    //     // xbox_query_context不是线程安全的，当bftl创建多个bthread分别请求xbox时，可能会出问题：
    //     // QueryEnv初始化的时候，只会初始化_region，不会初始化_xbox_region，只有当调用fork的时候，才会给_xbox_region赋值
    //     // construct的时候先判断_xbox_region是否为空，如果不为空说明当前QueryEnv是给bftl场景使用，RegionBasedMempool
    //     // 使用_xbox_region；如果_xbox_region为空，则保持原来的逻辑，RegionBasedMempool使用_region
    //     if (_xbox_region) {
    //         im::RegionBasedMempool<xbox::QueryContext>::instance()->reset_region(_xbox_region);
    //     } else {
    //         CFATAL_LOG("_xbox_region is null");
    //     }
    // }

    thread_data_ptr = _td_ptr;
    thread_init_succ = _thread_init_succ;
    CDEBUG_LOG("thread_ptr:%p, q_env:%p, this:%p", thread_data_ptr, im::gst::g_tls_query_env, this);

    /* 
     *  还有以下__thread变量没有在queryenv中切换，
     *  主要考虑是不会在besproxy线程中使用，没有数据乱写问题
     *  g_thrd_data
     *  s_debug_td
     *  _running_in_worker
     *  g_thrd_init_succ
    */
}

void QueryEnv::fork(const QueryEnv& env, xbox::QueryContext* xbox_query_context, im::fugue::memory::Region* task_region) {
    _sid = env._sid;
    _td_ptr = env._td_ptr;
    _region = env._region;
    _yacl_context = env._yacl_context;
    _g_query_context_manager = env._g_query_context_manager;
    _zcopy_region = env._zcopy_region;
    _thread_init_succ = env._thread_init_succ;

    _xbox_query_context = xbox_query_context;
    _task_region = task_region;

    xbox::xbox_query_context = _xbox_query_context;
    im::RegionBasedMempool<xbox::QueryContext>::instance()->reset_region(_task_region);
}

void QueryEnv::init(const char* sid, 
        ThreadData* td_ptr,
        im::remix::QueryContext* q_ctx) {
    _sid = sid;
    _td_ptr = td_ptr;
    _region = &(td_ptr->_region);
    _yacl_context = q_ctx->get_yacl_context();
    _g_query_context_manager = &(td_ptr->mri_qcm);
    _zcopy_region = &(td_ptr->_zcopy_region);
    _thread_init_succ = thread_init_succ;
    // _xbox_query_context = &(td_ptr->_xbox_query_context);
    // _xbox_region = &(td_ptr->_xbox_region);
    construct();
}

void print_ovlexp_in_stack_trace(std::fstream* f) {
    // (*f) << std::endl;
    // (*f) << "Ovlexp: " << (thread_data_ptr? thread_data_ptr->ovlexp_id_list : "null") << std::endl;
}

char BES_STATIC_PARAMS_DICT[] = "bes_static_params_dict";
void BesStaticParams::init() {
    // 这么写是方便后面新增参数时nodiff
    std::vector<std::pair<bool, const char*>> _record_name = {
        {g_switches_on(whole_log_v5_enable_simplify_text), PARAM_BID_TRACE_TRUNCATE},
        {g_switches_on(whole_log_v5_enable_simplify_text), PARAM_PRICE_TRACE_TRUNCATE},
        {g_switches_on(whole_log_v5_enable_simplify_text), PARAM_ADCPM_RATIO_TRACE_TRUNCATE},
    };

    for (auto &[b, key]: _record_name) {
        if (b) {
            auto ptr = BesStaticParamsDict::seek(key);
            if (ptr != nullptr) {
                _static_params[key] = ptr->value();
                CDEBUG_LOG("bes_static_params set key[%s] value[%u]", key, ptr->value());
            } else {
                CDEBUG_LOG("bes_static_params set key[%s] empty", key);
            }
        }
    }
    CDEBUG_LOG("bes_static_params cnt[%u]", _static_params.size());
}

}
}

/* vim: set expandtab ts=4 sw=4 sts=4 tw=100: */
