/***************************************************************************
 * 
 * Copyright (c) 2020 Baidu.com, Inc. All Rights Reserved
 * 
 **************************************************************************/

/**
 * @file src/feedas_mri_trace.cpp
 * @author zhangshijing01@baidu.com
 * @date 2020/10/30 11:35:00
 * @brief 
 *  
 **/

#include "feedas_mri_trace.h"
#include "feedas_thread_data.h"
#include "feedas_gflags.h"

namespace feed {
namespace feedas {

int pv_key_handler(const void* query_context, im::mri::GeneralKey* key) {
    const ThreadData* td = static_cast<const ThreadData*>(query_context);
    if (NULL == td) {
        CFATAL_LOG("[MRI] ThreadData* td is null");
        return -1;
    }
    im::mri::PvKey* pv_key = key->mutable_pv_key();
    if (NULL == pv_key) {
        CFATAL_LOG("[MRI] PvKey* pv_key is null");
        return -1;
    }
    for (int i = 0; i < td->aspreq_data.src_num; ++i) {
        if (FLAGS_nl_mri_src) {
            //only open in nl
            pv_key->add_src(td->aspreq_data.src_id[i] * 10);
        } else if (FLAGS_new_nl_platform) {
            pv_key->add_src(td->aspreq_data.src_id[i] * 10 + 1);
        } else {
            pv_key->add_src(td->aspreq_data.src_id[i]);
        }
        CDEBUG_LOG("[MRI] trace log src_id: %d", td->aspreq_data.src_id[i]);
    }
    pv_key->set_ovlexp(td->ovlexp_id_list); 
    if (td->aspreq_data.baidu_id[0] != 0) {
        pv_key->set_baidu_id(td->aspreq_data.baidu_id);
    }
    if (td->aspreq_data.mob_cuid[0] != 0) {
        pv_key->set_cuid(td->aspreq_data.mob_cuid);
    }
    pv_key->set_pid(td->aspreq_data.region_idx[0]);
    pv_key->set_cid(td->aspreq_data.region_idx[1]);
    pv_key->set_request_time(td->aspreq_data.request_time);
    //tu, appsid后续补充
    if (td->aspreq_data.chargelog[0].tu[0] != 0) {
        pv_key->set_tu(td->aspreq_data.chargelog[0].tu);
    }
    if (td->aspreq_data.chargelog[0].app_sid[0] != 0) {
        pv_key->set_app_sid(td->aspreq_data.chargelog[0].app_sid);
    }
    if (g_switches_on(mri_source_type)) {
        if (g_switches_on(record_empty_source) && td->get_empty_cache) {
            pv_key->set_source_type(4);
            CDEBUG_LOG("[MRI] set source_type[empty cache]");
        } else if (td->is_request_redis_status == 2) {
            // == 2 means hit cache
            pv_key->set_source_type(1);
            CDEBUG_LOG("[MRI] set source_type[cache]");
        } else {
            // online
            pv_key->set_source_type(0);
            CDEBUG_LOG("[MRI] set source_type[online]");
        }
    }

    if (g_switches_on(set_mri_async_mode)) {
        if (td->aspreq_data.is_feed_async_ad == 0) {
            pv_key->set_asyn_mode(0);
        } else {
            pv_key->set_asyn_mode(1);
        }
        CDEBUG_LOG("[MRI] set asyn mode[%d]", pv_key->asyn_mode());
    }

    if (td->aspreq_data.epvq_level < 0 || td->aspreq_data.epvq_level > 100) {
        pv_key->set_epvq_level(0);
    } else {
        pv_key->set_epvq_level(td->aspreq_data.epvq_level);
    }
    pv_key->set_bes_level(td->aspreq_data.bes_stra.bes_level);

    if (g_switches_on(set_mri_trochi)) {
        pv_key->set_trochi_index(td->aspreq_data.bes_stra.trochi_index);
        CDEBUG_LOG("[MRI] set trochi_index[%u]", pv_key->trochi_index());
    }

    return 0;
}

int sample_handler(const void* query_context, im::mri::Sampler::Options* options) {
    const ThreadData* td = static_cast<const ThreadData*>(query_context);
    if (NULL == td) {
        CFATAL_LOG("[MRI] sample_handler ThreadData* td is null");
        return -1;
    }
    //在start之前已经算好了要不要采样，这里直接用
    if (td->aspreq_data.need_funnel_info == 1 || g_switches_on(change_mri_ratio_flag)) {
        options->request_ratio = 1000;
    } else {
        options->request_ratio = 0;//默认clear成0，这行不写也可以
    }
    return 0;
}

int gst_data_handler(const std::vector<im::mri::GstDataCopy>& vec, void* query_context) {
    ThreadData* td = static_cast<ThreadData*>(query_context);
    if (NULL == td || NULL == td->_qa_asp_res_writer) {
        CFATAL_LOG("[MRI] gst_data_handler td or td._qa_asp_res_writer is null");
        return -1;
    }
    CDEBUG_LOG("[MRI] enter gst_data_handler, vec.size[%zu]", vec.size());

    const std::string& qa_bda_ignore_gst_downstreams = PD()->global_params_conf->qa_bda_ignore_gst_downstreams();

    char tmo_key_buf[2048];
    for (const auto& gst_data : vec) {
        if (is_string_in_config(qa_bda_ignore_gst_downstreams, gst_data.downstream.c_str())) {  // 忽略模块
            CDEBUG_LOG("[MRI] gst downstream[%s] partition[%d] matches qa_bda_ignore_gst_downstreams[%s]",
                gst_data.downstream.c_str(), gst_data.partition_id, qa_bda_ignore_gst_downstreams.c_str());
            continue;
        }
        for (size_t i = 0; i < gst_data.package_data.size(); ++i) {
            const auto& package = gst_data.package_data[i];
            if (package.error_num == 0) {
                continue;
            }
            CDEBUG_LOG("[MRI] gst downstream[%s] partition[%u] package[%zu] talk failed: error_code[%d]", 
                gst_data.downstream.c_str(), gst_data.partition_id, i, package.error_num);

            tmo_key_buf[0] = '\0';
            snprintf(tmo_key_buf, sizeof(tmo_key_buf), "%s_%d_%zu", gst_data.downstream.c_str(), gst_data.partition_id, i);
            if (td->_qa_asp_res_writer->set_time_info(tmo_key_buf, 0, false) < 0) {
                CWARNING_LOG("[MRI] set time_info[%s] failed", tmo_key_buf);
            }
        }
    }
    return 0;
}

int set_q_tracer_key(const im::remix::QueryContext* qct, im::mri::GeneralKey* key) {
    key->mutable_pv_key()->set_feed_data_kind_tag_id(3);
    CDEBUG_LOG("[MRI] set_q_tracer_key feed_data_kind_tag_id[3]");
    return 0;
}

int set_pv_strategy_key(const im::remix::QueryContext* qct, im::mri::GeneralKey* key) {
    key->mutable_pv_key()->set_feed_data_kind_tag_id(1);
    CDEBUG_LOG("[MRI] set_pv_strategy_key feed_data_kind_tag_id[1]");
    return 0;
}

int set_src_matchtype_filter_tracer_key(const tracer_pv_key* in_tracer_pv_key, im::mri::GeneralKey* key) {
    key->mutable_pv_key()->set_feed_data_kind_tag_id(2);
    if (FLAGS_nl_mri_src) {
        //only open in nl
        key->mutable_pv_key()->add_src(in_tracer_pv_key->src_id * 10);
    } else {
        key->mutable_pv_key()->add_src(in_tracer_pv_key->src_id);
    }
    key->mutable_pv_key()->set_trigger_branch(in_tracer_pv_key->match_type);
    key->mutable_pv_key()->set_advlist_type(in_tracer_pv_key->advlist_type);
    CDEBUG_LOG("[MRI] set_src_matchtype_filter_tracer_key [2][%u][%u][%u]",
            in_tracer_pv_key->src_id, in_tracer_pv_key->match_type, in_tracer_pv_key->advlist_type);
    return 0;
}

int set_item_num_key(const tracer_pv_key* in_tracer_pv_key, im::mri::GeneralKey* key) {
    if (in_tracer_pv_key == NULL || key == NULL) {
        CFATAL_LOG("[MRI] has null arg(s)");
        return -1;
    }

    // do nothing
    return 0;
}

int set_adv_pv_key(const adv_mri_key* field, im::mri::GeneralKey* key) {
    if (NULL == field || NULL == key) {
        return -1;
    }
    if (MRI_DEFAULT_UNSET != field->_mining_type) {
        key->mutable_pv_key()->set_mining_type((int)(field->_mining_type));
    }
    if (MRI_DEFAULT_UNSET != field->_bstype) {
        key->mutable_pv_key()->set_bstype(field->_bstype);
    }
    if (MRI_DEFAULT_UNSET != field->_bid_type) {
        CDEBUG_LOG("set bid type[%u]", field->_bid_type);
        key->mutable_pv_key()->set_bid_type(field->_bid_type);
    }
    key->mutable_pv_key()->set_feed_data_kind_tag_id(field->_tag_id);
    return 0;
}

int set_adv_q_key(const im::remix::QueryContext* qct, im::mri::GeneralKey* key) {
    if (NULL == qct || NULL == key) {
        return -1;
    }

    key->mutable_pv_key()->set_feed_data_kind_tag_id(tag_id_type::Q_VALUE);
    CDEBUG_LOG("[MRI] set_adv_q_key feed_data_kind_tag_id[2]");
    return 0;
}

int set_adv_feature_key(const im::remix::QueryContext* qct, im::mri::GeneralKey* key) {
    if (NULL == qct || NULL == key) {
        return -1;
    }

    key->mutable_pv_key()->set_feed_data_kind_tag_id(tag_id_type::FEATURE);
    CDEBUG_LOG("[MRI] set_adv_feature_key feed_data_kind_tag_id[3]");
    return 0;
}

int set_adv_distribution_key(const im::remix::QueryContext* qct, im::mri::GeneralKey* key) {
    if (NULL == qct || NULL == key) {
        return -1;
    }

    key->mutable_pv_key()->set_feed_data_kind_tag_id(tag_id_type::DISTRIBUTION);
    CDEBUG_LOG("[MRI] set_adv_distribution_key feed_data_kind_tag_id[4]");
    return 0;
}

int set_adv_value_key(const im::remix::QueryContext* qct, im::mri::GeneralKey* key) {
    if (NULL == qct || NULL == key) {
        return -1;
    }
    
    key->mutable_pv_key()->set_feed_data_kind_tag_id(tag_id_type::AVG);
    CDEBUG_LOG("[MRI] set_adv_value_key feed_data_kind_tag_id[5]");
    return 0;
}

}
}
