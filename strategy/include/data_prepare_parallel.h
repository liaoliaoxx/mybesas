// Copyright 2022 Baidu Inc. All Rights Reserved.
// File name: data_prepare_parallel.h
// Create time: 2022-06-06
// Description: 

#pragma once

#include "parallel_strategy_plugin_manager.h"

namespace feed::feedas {

struct set_status_before_predictor_t : public ParallelStrategyPluginBase {
    int preprocess(
        uint64_t gid, const PluginParams* params,
        QueryContext* q_ctx, ParallelStrategyPluginRuntime* p_plg_rt);

    int process(
        uint64_t gid, const PluginParams* params, int shard_num,
        QueryContext* q_ctx, adv_list_t* advlist, ParallelStrategyPluginRuntime* p_plg_rt);
    
    int postprocess(
        uint64_t gid, const PluginParams* params,
        QueryContext* q_ctx, adv_list_t* advlist, ParallelStrategyPluginRuntime* p_plg_rt);
    
    void* create_plugin_data() {
        return new plugin_data_t;
    }
    
    void destroy_plugin_data(void* d) {
        delete reinterpret_cast<plugin_data_t*>(d);
    }

    struct plugin_data_t {
        bool is_need_preconvq;
        std::map<uint32_t, int> transtype_model_id_mapping_dict;
        std::vector<bool> is_in_whitelist_vec;
        std::map<uint32_t, uint32_t> predict_transtype_mapping_dict;
        std::set<int> feedback_mod_set;
        bool pre_eplayq_cond;
        bool need_request_unified_feedroiq_novel;
        bool need_set_unified_feedroiq_livevideo_prod_status;
        uint32_t roiq_hack_transtype;
        std::vector<advt_data_t*> transtype_control_advs[MAX_PLUGIN_PARALLEL_NUM];

        std::vector<advt_data_t*> iaa_self_filter_advs[MAX_PLUGIN_PARALLEL_NUM];
        std::vector<advt_data_t*> dirty_device_filter_advs[MAX_PLUGIN_PARALLEL_NUM];
        std::vector<advt_data_t*> clk_freq_filter_advs[MAX_PLUGIN_PARALLEL_NUM];
    };
};

}
