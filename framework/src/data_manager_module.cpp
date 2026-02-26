/***************************************************************************
 *
 * Copyright (c) 2016 Baidu.com, Inc. All Rights Reserved
 *
 **************************************************************************/



/**
 * @file src/data_manager_module.cpp
 * @author fangyanwu(com@baidu.com)
 * @date 2016/11/29 13:34:20
 * @brief
 *
 **/

#include "predict_schema_extractor.h"
#include "data_manager_module.h"
#include "feedas_defines.h"
#include "predictor_api.h"
#include "feedas_flow_control_manager.h"
#include "feedas_gflags.h"
#include "predictor_sdk.h"
#include "tear_predictor.h"
#include "pa_bdrp_device_updater.h"
#include "predict_schema_defines.h"
#include <bes_proxy_nanoservice.h>

namespace feed {
namespace feedas {

MODULE_REGISTER(DataManagerModule);

using baidu::paddle_serving::sdk_cpp::PredictorApi;

size_t get_feedas_search_id_uint64();

//===================DataManagerProcData 区域================

int DataManagerProcData::initialize(const im::remix::RemixConfUnit *module_conf_unit) {
    CDEBUG_LOG("begin to init ProcessData");
    im::gst::g_sid_fetcher = get_feedas_search_id_uint64;
    ProcessData* pd = ProcessData::instance();
    if (pd->initialize(module_conf_unit) < 0) {
        CFATAL_LOG("failed to init ProcessData");
        return -1;
    }
    //观星schema初始化
    SchemaExtractorManager* schema_manager = SchemaExtractorManager::instance();
    CHECK_FUNC_FATAL(schema_manager->initialize(), -1,
            "failed to init SchemaExtractorManager");
    CDEBUG_LOG("SchemaExtractorManager initialize done");
    PD()->new_predictor_api = &(PredictorApi::instance());
    CHECK_FATAL_RETURN(PD()->new_predictor_api != NULL);
    CHECK_FUNC_FATAL(PD()->new_predictor_api->create("./conf", "new_predictor_proxy.conf"),
            -1, "failed to init PD->new_predictor_api");
    return 0;
}

int DataManagerProcData::reload(const im::remix::RemixConfUnit *module_conf_unit) {
    CDEBUG_LOG("begin to reload ProcessData");
    ProcessData* pd = ProcessData::instance();
    if (pd->reload(module_conf_unit) < 0) {
        CWARNING_LOG("failed to init ProcessData");
        return -1;
    }

    if (FLAGS_enable_besproxy_nanoservice) {
        bes::proxy::AServerNanoServiceManager::instance().reload();
    }
    return 0;
}

//===================DataManagerQueryContext 区域================
__thread ThreadData* thread_data_ptr = NULL;
__thread bool thread_init_succ = false; //工作线程第一次成功执行prepare_context时置为true
int DataManagerQueryCtx::init_context() {

    CDEBUG_LOG("DataManager query ctx init context");
    if (_thread_data.initialize() < 0) {
        CFATAL_LOG("init ThreadData failed");
        return -1;
    }

    clear();

    return 0;
}
int DataManagerQueryCtx::prepare_context(bsl::mempool *mempool) {
    thread_data_ptr = &_thread_data;
    if (!thread_init_succ) {
        if (FLAGS_enable_pa_predictor) {
            if (im::tear::TearPredictor::instance()->thread_init() < 0) {
                CWARNING_LOG("pa predictor thread initialize failed. ");
                return -1;
            }
            CDEBUG_LOG("thread init predictor succ");
        }
        thread_init_succ = true;
    }
    return 0;
}

int DataManagerQueryCtx::clear() {

    ModBaseQueryContext::clear();

    CDEBUG_LOG("DataManager  query ctx clear");
    if (_thread_data.clear() < 0) {
        CFATAL_LOG("init ThreadData failed");
        return -1;
    }
    sf_main_stage_msg.clear();
    sf_main_stage_msg_vec.clear();

    return 0;
}

int check_predictor_models();
//===================DataManager区域================
im::remix::remix_ret_t DataManagerModule::register_conf() {
    ProcessData* pd = ProcessData::instance();
    FEEDAS_REG_CONF(pd->feed_src_info_conf, "./conf", "feed_src_info.conf");
    FEEDAS_REG_CONF(pd->src_info_conf, "./conf", "src_info.conf"); 
    FEEDAS_REG_CONF(pd->switches_conf, "./conf", "switches.conf");
    //FEEDAS_REG_CONF(pd->index_name_conf, "./conf", "index_name_conf.conf");
    FEEDAS_REG_CONF(pd->process_data_conf,  "./conf", pd->procdata_config_file);
    FEEDAS_REG_CONF(pd->_funcTranslateConf,  "./conf", "func_translate.conf");
    FEEDAS_REG_CONF(pd->new_predictor_conf,  "./conf", "new_predictor_models.conf");

    if (FLAGS_enable_feedroiq_transtype_control) {
        FEEDAS_REG_CONF(pd->feedroiq_transtype_control_conf,  "./conf", "feedroiq_transtype_control.conf");
    }

    // 观星schema校验是否重复
    if (check_predictor_models() < 0) {
        CFATAL_LOG("check predictor models failed");
        return im::remix::REMIX_ERROR;
    }

    FEEDAS_REG_CONF(pd->freq_control_conf,  "./conf", "freq_control.conf");
    FEEDAS_REG_CONF(pd->show_control_exp_conf,  "./conf", "show_control_exp.conf");
    if (FLAGS_use_adrest) {
        FEEDAS_REG_CONF(pd->newstyle_show_control_conf,  "./conf", "newstyle_show_control.conf");
    }
    FEEDAS_REG_CONF(pd->cibao_control_conf,  "./conf", "cibao_control.conf");
    FEEDAS_REG_CONF(pd->cibao_wildcard_conf,  "./conf", "cibao_wildcard.conf");
    FEEDAS_REG_CONF(pd->monitor_control_conf,  "./conf", "monitor_control.conf");
    FEEDAS_REG_CONF(pd->global_params_conf,  "./conf", "global_params.conf");
    FEEDAS_REG_CONF(pd->global_srcid_params_conf,  "./conf", "global_srcid_params.conf");
    FEEDAS_REG_CONF(pd->bes_framework_conf,  "./conf", "bes_framework.conf");
    if (FLAGS_besas_trochi_framework) {
        FEEDAS_REG_CONF(pd->trochi_framework_conf,  "./conf", "trochi_index_conf.conf");
    }
    if (FLAGS_enable_pa_mixer) {
        FEEDAS_REG_CONF(pd->pamixer_conf,  "./conf", "pamixer.conf");
    }
    FEEDAS_REG_CONF(pd->src_mt_info_conf,  "./conf", "src_mt_info.conf");
    FEEDAS_REG_CONF(pd->src_params_conf,  "./conf", "src_params.conf");
    FEEDAS_REG_CONF(pd->src_params_ocpc_conf,  "./conf", "src_params_ocpc.conf");
    FEEDAS_REG_CONF(pd->mt_info_conf,  "./conf", "mt_info.conf");
    FEEDAS_REG_CONF(pd->image_replace_conf,  "./conf", "image_replace.conf");
    FEEDAS_REG_CONF(pd->otpa_conf, "./conf", "otpa.conf");
    FEEDAS_REG_CONF(pd->query_process_conf, "./conf", "query_process.conf");
    if (FLAGS_intent_level) {
        FEEDAS_REG_CONF(pd->intent_level_conf,  "./conf", "intent_level.conf");
    }
    FEEDAS_REG_CONF(pd->mining_type_rel_ctr_ratio_conf,  "./conf", "mining_type_rel_ctr_ratio.conf");
    FEEDAS_REG_CONF(pd->ocpc_transtype_conf, "./conf", "ocpc_transtype.conf");
    FEEDAS_REG_CONF(pd->ocpc_deep_transtype_conf, "./conf", "ocpc_deep_transtype.conf");
    if (FLAGS_enable_pic_3to1_cmatch_info){
        FEEDAS_REG_CONF(pd->pic_3to1_cmatch_info_conf, "./conf", "pic_3to1_cmatch_info.conf");
    }
    if (FLAGS_enable_programmatic_creative) {
        FEEDAS_REG_CONF(pd->programmatic_creative_cmatch_mt_info_conf, "./conf",
"programmatic_creative_cmatch_mt_info.conf");
    }
    if (FLAGS_enable_ord_program) {
        FEEDAS_REG_CONF(pd->ord_adv_program_conf, "./conf", "ord_adv_program.conf");
    }
    if (FLAGS_enable_proq_fea){
        FEEDAS_REG_CONF(pd->proq_fea_conf, "./conf", "proq_fea.conf");
    }
    if (FLAGS_enable_mt_strategy_conf) {
        FEEDAS_REG_CONF(pd->mt_strategy_conf, "./conf", "mt_strategy.conf");
    }
    if (FLAGS_enable_newstyle_mt_info_conf) {
        FEEDAS_REG_CONF(pd->newstyle_mt_info_conf, "./conf", "newstyle_mt_info.conf");
    }
    if (FLAGS_ann_search) {
        FEEDAS_REG_CONF(pd->ann_search_conf, "./conf", "ann_search.conf");
    }

    if (FLAGS_intent_xq) {
        FEEDAS_REG_CONF(pd->intent_xq_conf,  "./conf", "intent_xq.conf");
    }

    FEEDAS_REG_CONF(pd->ubmq_fea_sign_conf,  "./conf", "fea_sign.conf");

    FEEDAS_REG_CONF(pd->imageq_fea_sign_conf,  "./conf", "image_fea_sign.conf");

    FEEDAS_REG_CONF(pd->adcpm_fea_sign_conf,  "./conf", "adcpm_fea_sign.conf");

    if (FLAGS_enable_title_normalize) {
        FEEDAS_REG_CONF(pd->title_normalize_conf,  "./conf", "title_normalize.conf");
    }

    FEEDAS_REG_CONF(pd->userid_category_conf,  "./conf", "userid_category.conf");

    FEEDAS_REG_CONF(pd->connection_timeout_conf,  "./conf", "connection_timeout.conf");

    FEEDAS_REG_CONF(pd->advanced_mt_conf,  "./conf", "advanced_mt_info.conf");
    
    FEEDAS_REG_CONF(pd->animation_mt_conf,  "./conf", "animation_mt_info.conf");

    FEEDAS_REG_CONF(pd->kfield_keys_info_conf, "./conf", "kfield_keys_info.conf");
    
    FEEDAS_REG_CONF(pd->wildcard_from_afd_conf, "./conf", "wildcard_from_afd.conf");

    FEEDAS_REG_CONF(pd->src_mt_newstyle_conf,  "./conf", "src_mt_newstyle.conf");
    
    FEEDAS_REG_CONF(pd->program_conf,  "./conf", "program.conf");

    if (FLAGS_use_feedbes_xbox) {
        FEEDAS_REG_CONF(pd->feedbes_xbox_conf, "./conf", "feedbes_xbox.conf");
    }

    FEEDAS_REG_CONF(pd->uas_data_source_conf, "./conf", "uas_data_source.conf");

    if (FLAGS_enable_redis) {
        FEEDAS_REG_CONF(pd->redis_conf, "./conf", "redis.conf");
    }

    if (FLAGS_enable_litesearch_redis){
        FEEDAS_REG_CONF(pd->cache_type_strategy_conf, "./conf", "cache_type_strategy.conf");
    }
    FEEDAS_REG_CONF(pd->bes_level_strategy_conf, "./conf", "bes_level_strategy.conf");

    if (FLAGS_flow_level_frame_v1) {
        FEEDAS_REG_CONF(pd->flow_level_strategy_conf, "./conf", "flow_level_strategy.conf");
    }
    FEEDAS_REG_CONF(pd->refresh_state_param_conf, "./conf", "refresh_state_param.conf");

    FEEDAS_REG_CONF(pd->src_geed_control, "./conf", "src_geed_control.conf");

    FEEDAS_REG_CONF(pd->iad_app_trade_list_conf,  "./conf", "iad_app_trade_list.conf");

    if (FLAGS_parse_app_deeplink_for_model) {
        FEEDAS_REG_CONF(pd->iad_applist_conf,  "./conf", "iad_applist.conf");
    }

    if (FLAGS_enable_use_quote_conf) {
        FEEDAS_REG_CONF(pd->quote_conf,  "./conf", "quote_conf.conf");
    }

    if (FLAGS_enable_mt_size_info) {
        FEEDAS_REG_CONF(pd->mt_size_info_conf,  "./conf", "mt_size_info.conf");
    }
    if (FLAGS_enable_intentservice) {
        FEEDAS_REG_CONF(pd->intentservice_req_conf, "./conf", "intentservice_req.conf");
    }
    
    if (FLAGS_enable_whole_log) {
        FEEDAS_REG_CONF(pd->whole_log_conf, "./conf", "whole_log.conf");
    }

    if (FLAGS_enable_realtime_redis) {
        FEEDAS_REG_CONF(pd->realtime_redis_conf, "./conf", "realtime_redis.conf");
    }
    
    FEEDAS_REG_CONF(pd->bank_account_conf, "./conf", "bank_account.conf");
    if (FLAGS_enable_pa_pre_process || FLAGS_move_pa_bdrp_to_upin_phase) {
        FEEDAS_REG_CONF(pd->pa_client_option_conf, "./conf", "pa_client_option.conf");
        FEEDAS_REG_CONF(pd->pa_adslot_conf, "./conf", "pa_adslot.conf");
        FEEDAS_REG_CONF(pd->pa_ex_rt_conf, "./conf", "pa_bdrp.conf");
        FEEDAS_REG_CONF(pd->bes_device_enc_conf, "./conf", "pa_bes_device_enc.conf");
        FEEDAS_REG_CONF(pd->exrt_prod_rec_conf, "./conf", "pa_exrt_prod_rec.conf");
        if (FLAGS_enable_pa_parse_feature) {
            FEEDAS_REG_CONF(pd->pa_rt_conf, "./conf", "pa_rt.conf");
            FEEDAS_REG_CONF(pd->feedpat_conf, "./conf", "feedpat.conf");
        }
        if (FLAGS_enable_pa_jd_updater) {
            if (!ExrtDevUpdater::get_instance()->start_update()) {
                CFATAL_LOG("start exrt device updater failed");
                return im::remix::REMIX_ERROR;
            }
            CWARNING_LOG("succ start exrt device updater");
        }
    }
    
    if (FLAGS_enable_pastore_refactor) {
        FEEDAS_REG_CONF_NAMESPACE(pd->store_adslot_conf, "./conf", "store_adslot.conf", "store");
        FEEDAS_REG_CONF(pd->pa_adrest_conf, "./conf", "pa_adrest.conf");
        FEEDAS_REG_CONF(pd->pa_opt_imgurl_replace_conf, "./conf", "pa_opt_imgurl_replace.conf");
        FEEDAS_REG_CONF(pd->pa_use_ori_prod_conf, "./conf", "pa_use_ori_prod.conf");
        FEEDAS_REG_CONF(pd->pa_prod_opt_info_conf, "./conf", "pa_prod_opt_info.conf");
        FEEDAS_REG_CONF(pd->pa_huishi_video_conf, "./conf", "pa_huishi_video.conf");
        FEEDAS_REG_CONF(pd->pa_image_render_conf, "./conf", "pa_image_render.conf");
        FEEDAS_REG_CONF(pd->pa_mt_trans_conf, "./conf", "pa_mt_trans.conf");
        FEEDAS_REG_CONF(pd->pa_mt_conf, "./conf", "pa_mt.conf");
        FEEDAS_REG_CONF(pd->pa_idea_dync_title_conf, "./conf", "pa_idea_dync_title.conf");
        FEEDAS_REG_CONF(pd->pa_url_template_white_name_conf, "./conf", "pa_url_template_white_name.conf");
        FEEDAS_REG_CONF(pd->pa_image_dedup_conf, "./conf", "pa_image_dedup.conf");
        FEEDAS_REG_CONF(pd->pa_huitu_video_conf, "./conf", "pa_huitu_video.conf");
        FEEDAS_REG_CONF(pd->pa_title_check_replace_conf, "./conf", "pa_title_check_replace.conf");
        FEEDAS_REG_CONF(pd->pa_program_idea_conf, "./conf", "pa_program_idea.conf");
        FEEDAS_REG_CONF(pd->store_adrest_conf, "./conf", "store_adrest.conf");
        FEEDAS_REG_CONF(pd->store_mt_comp_conf, "./conf", "store_mt_comp.conf");
    }

    if (FLAGS_enable_rta_exp_id) {
        FEEDAS_REG_CONF(pd->rta_exp_info_conf, "./conf", "rta_exp_info.conf");
        CDEBUG_LOG("init rta_exp_info_conf success");
    }

    // for service mesh
    if (FLAGS_enable_gst_brpc_switches) {
        FEEDAS_REG_CONF(pd->gst_brpc_switches, "./conf", "gst_brpc_switches.conf");
    }

    // for predictor cache
    if (FLAGS_enable_predictor_cache) {
        CDEBUG_LOG("register q_name_mappings");
        FEEDAS_REG_CONF(pd->q_name_mappings, "./conf", "q_name_mapping.conf");
    }

    if (FLAGS_enable_intent_session_framework) {
        FEEDAS_REG_CONF(pd->intent_session_framework_conf, "./conf", "intent_session_framework.conf");
        pd->register_query_schema_from_reflection();
        SchemaExtractorManager* schema_manager = SchemaExtractorManager::instance();
        CHECK_FUNC_FATAL(schema_manager != nullptr, im::remix::REMIX_ERROR,
            "get invalid SchemaExtractorManager ptr");
        for (auto iter = pd->get_schema_field_map().begin(); 
                iter != pd->get_schema_field_map().end(); ++iter) {
            const std::string & schema_name = iter->first;
            uint64_t sign = 0;
            auto_query_schema_extractor aq_extractor = predict::default_auto_query_schema;
            schema_manager->generate_key_sign(schema_name.c_str(), &sign);
            if (!schema_manager->exist_extractor(sign)) {
                schema_manager->register_extractor(schema_name, aq_extractor);
                CDEBUG_LOG("register extractor[%llu][%x] for schema_name[%s]", sign, aq_extractor, schema_name.c_str());
            } else {
                CFATAL_LOG("init auto_query_schema_extractor callback failed");
                return im::remix::REMIX_ERROR;
            }
        }
    }

    if (FLAGS_enable_besas_flow_control) {
        FEEDAS_REG_CONF(pd->flow_control_conf, "./conf", "flow_control.conf");
    }
    
    CDEBUG_LOG("data_manager_module register conf done");
    return im::remix::REMIX_GO_ON;
}

im::remix::remix_ret_t DataManagerModule::register_dict() {
    return im::remix::REMIX_GO_ON;
}

int check_predictor_models() {
    // 观星schema校验是否重复
    size_t phase_size = PD()->new_predictor_conf->new_predict_phases_size();
    for (size_t p_idx = 0; p_idx < phase_size; ++p_idx) {
        const NewPredictPhase& phase = PD()->new_predictor_conf->new_predict_phases(p_idx);
        size_t model_size = phase.models_size();
        for (size_t m_idx = 0; m_idx < model_size; ++m_idx) {
            const NewSeparateModelConf& model_conf = phase.models(m_idx);

            const NewSchemaSet& query_schema_set = model_conf.query_schemas();
            if (PD()->check_schema_key_unique(query_schema_set) < 0) {
                CFATAL_LOG("check model[%s] query_schema key unique failed",
                        model_conf.model_name().c_str());
                return -1;
            }

            const NewSchemaSet& pair_schema_set = model_conf.pair_schemas();
            if (PD()->check_schema_key_unique(pair_schema_set) < 0) {
                CFATAL_LOG("check model[%s] pair_schema key unique failed",
                        model_conf.model_name().c_str());
                return -1;
            }
        }
    }
    CDEBUG_LOG("check all schema succ");
    return 0;
}

// 全局searchid
__thread const char* _g_feedas_search_id = NULL;
__thread uint64_t _g_feedas_search_id_uint64 = 0;

size_t get_feedas_search_id_uint64() {
    return _g_feedas_search_id_uint64;
}

}
}
/* vim: set expandtab ts=4 sw=4 sts=4 tw=100: */
