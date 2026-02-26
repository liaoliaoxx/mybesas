// Copyright 2022 Baidu Inc. All Rights Reserved.
// File name: parallel_strategy_plugin_manager.cpp
// Create time: 2022-04-25
// Description: 

#include "parallel_strategy_plugin_manager.h"
#include "strategy_plugin_manager.h"
#include "data_manager_module.h"

#define DEPRECATED_BRANCH()\
    CFATAL_LOG("DEPRECATED_BRANCH!!!");

namespace feed::feedas {

struct PluginEnvRestore {
    PluginEnvRestore(im::remix::QueryContext* q_ctx) {
        _self_thread_init_succ = thread_init_succ;
        _self_thread_data_ptr = thread_data_ptr;
        _self_g_feedas_search_id = _g_feedas_search_id;
        thread_init_succ = true;
        thread_data_ptr = &(dynamic_cast<DataManagerQueryCtx*>(
                GET_MODULE_CONTEXT(q_ctx, DataManagerModule))->_thread_data);
        _g_feedas_search_id = thread_data_ptr->aspreq_data.search_id;
    }

    ~PluginEnvRestore() {
        thread_init_succ = _self_thread_init_succ;
        thread_data_ptr = _self_thread_data_ptr;
        _g_feedas_search_id = _self_g_feedas_search_id;
    }

private:
    bool _self_thread_init_succ;
    ThreadData* _self_thread_data_ptr;
    const char* _self_g_feedas_search_id;
};

void ParallelStrategyPluginManager::get_default_plugin_params(const std::string& stra_name, 
        const std::string& plugin_name, const PluginParams** params) {
    const GidConf * single_gid_conf = StrategyPluginManager::instance()->get_single_gid_conf(0);
    if (single_gid_conf == NULL) {
        return;
    }
    uint32_t stra_desc_size = single_gid_conf->stra_desc_size();
    for (uint32_t stra_index = 0; stra_index < stra_desc_size; stra_index++) {
        const StrategyDescription& stra_desc =  single_gid_conf->stra_desc(stra_index);
        if (strcmp(stra_name.c_str(), stra_desc.name().c_str()) == 0) {
            uint32_t plugin_desc_size = stra_desc.plugin_desc_size();
            for (uint32_t plugin_index = 0; 
                    plugin_index < plugin_desc_size; plugin_index++) {
                const PluginDescription& plugin_desc = stra_desc.plugin_desc(plugin_index);
                if (strcmp(plugin_name.c_str(), plugin_desc.plugin_name().c_str()) == 0) {
                    *params = &plugin_desc.plugin_params();
                    break;
                }
            }
            break;
        }
    }
    return;
}

int ParallelStrategyPluginManager::collect_one_phase_plugins(const StrategyDescription& stra_desc, 
        std::vector<ParallelStrategyPluginRuntime>& plugins_runtime) {
    CTRACE_LOG("begin stra desc[%s]", stra_desc.name().c_str());
    uint32_t plugin_desc_size = stra_desc.plugin_desc_size();
    bool stra_is_split = false;
    static const PluginParams default_params;
    for (uint32_t plugin_index = 0; plugin_index < plugin_desc_size; plugin_index++) {
        const PluginDescription& plugin_desc = stra_desc.plugin_desc(plugin_index);
        if (!plugin_desc.alive()) {
            CTRACE_LOG("plugin[%s] is not alive", plugin_desc.plugin_name().c_str());
            continue;
        }
        ParallelStrategyPluginBase* plugin = get_plugin_by_name(plugin_desc.plugin_name());
        if (!plugin) {
            CWARNING_LOG("get plugin function by plugin name[%s] failed",
                    plugin_desc.plugin_name().c_str());
            continue;
        }
        const PluginParams* paramsP = &default_params;
        {
            if (plugin_desc.has_plugin_params()) {
                if (g_switches_on(opt_plugin_params)) {
                    paramsP = &plugin_desc.plugin_params();
                } else {
                    DEPRECATED_BRANCH();
                }
            } else {
                get_default_plugin_params(stra_desc.name(), plugin_desc.plugin_name(), &paramsP);
            }

            if (g_switches_on(stra_advlist_split) && stra_is_split){
                DEPRECATED_BRANCH();
            }
        }

        plugins_runtime.emplace_back(plugin_desc.plugin_name().c_str(), paramsP, plugin);
    }
    return 0;
}

int ParallelStrategyPluginManager::run_one_phase_parallel(
        const StrategyDescription& stra_desc, uint64_t gid, 
        im::remix::QueryContext* q_ctx, adv_list_t& adv_list,
        ParallelStrategyPluginStats& stats) {
    
    stats.phases.emplace_back();
    stats.phases.back().phase_name = stra_desc.name().c_str();
    stats.phases.back().enable_parallel = stra_desc.enable_parallel();
    stats.phases.back().ori_adv_num = adv_list.size();

    // vector resize and copy ParallelStrategyPluginRuntime will
    // cause that plugin_data was destroyed twice
    std::vector<ParallelStrategyPluginRuntime> plugins_runtime;
    plugins_runtime.reserve(stra_desc.plugin_desc_size()); 

    im::remix::timer_t stra_time;
    stra_time.start(); 
    
    do {
        if (collect_one_phase_plugins(stra_desc, plugins_runtime) != 0) {
            CFATAL_LOG("collect_one_phase_plugins failed");
            break;
        }
        CDEBUG_LOG("run phase:[%s] %d plugins enable_parallel[%d]", 
                stra_desc.name().c_str(), plugins_runtime.size(),
                stra_desc.enable_parallel());

        if (stra_desc.enable_parallel()) {
            if (stra_desc.parallel_num() > MAX_PLUGIN_PARALLEL_NUM) {
                CFATAL_LOG("MAX_PLUGIN_PARALLEL_NUM is %d, parallel_num is %d",
                        MAX_PLUGIN_PARALLEL_NUM, stra_desc.parallel_num());
                break;
            }

            std::vector<adv_list_t> adv_shards(0, stra_desc.name().c_str());
            adv_shards.reserve(stra_desc.parallel_num());

            for (auto&& runtime : plugins_runtime) {
                runtime.plugin->preprocess(gid, runtime.param, q_ctx, &runtime);
            }

            if (partition_parallel_adv_list(stra_desc.name().c_str(), 
                    adv_list, stra_desc.parallel_num(), adv_shards) != 0) {
                CFATAL_LOG("partition_parallel_adv_list failed");
                break;
            }
            
            if (execute_parallel_plugins( 
                    gid, plugins_runtime, q_ctx, adv_shards) != 0) {
                CFATAL_LOG("execute_parallel_plugins failed");
                break;
            }
            
            if (merge_parallel_adv_list(adv_list, adv_shards) != 0) {
                CFATAL_LOG("merge_parallel_adv_list failed");
                break;
            }

            for (auto&& runtime : plugins_runtime) {
                runtime.plugin->postprocess(gid, runtime.param, q_ctx, &adv_list, &runtime);
            }

        } else {
            execute_plugins(stra_desc.enable_unified_sche(), 
                    gid, plugins_runtime, q_ctx, adv_list);
        }
    } while (0);

    stra_time.end();
    stats.phases.back().fin_adv_num = adv_list.size();
    stats.phases.back().latency = stra_time.usec_elapsed();

    return 0;
}

int ParallelStrategyPluginManager::partition_parallel_adv_list(
        const char* phase_name, adv_list_t& ori_adv_list, uint32_t shared_num, 
        std::vector<adv_list_t>& adv_shards) {
    if (!adv_shards.empty() || shared_num <= 1) {
        CFATAL_LOG("adv_shards is not empty() or shared_num[%s] <= 1", shared_num);
        return -1;
    }

    auto it = ori_adv_list.begin();
    auto shard_length = (ori_adv_list.size() + shared_num - 1) / shared_num;

    adv_list_t* shard = NULL;
    uint32_t insert_num = 0;
    for (auto it = ori_adv_list.begin(); it != ori_adv_list.end(); ++it) {
        if (!shard) {
            adv_shards.emplace_back(phase_name);
            shard = &adv_shards.back();
            CDEBUG_LOG("create new shard[%p]", shard);
        }

        if (insert_num < shard_length) {
            shard->insert_adv(*it);
            insert_num++;
        }
        
        if (insert_num >= shard_length) {
            shard = NULL;
            insert_num = 0;
        }
    }
    
    CDEBUG_LOG("advlist[%p][%d] shard[%d], adv num[%d]", 
            &ori_adv_list, ori_adv_list.size(), adv_shards.size(), shard_length);
    return 0;
}

int ParallelStrategyPluginManager::merge_parallel_adv_list(
        adv_list_t& ori_adv_list, std::vector<adv_list_t>& adv_shards) {
    if (adv_shards.empty() && !ori_adv_list.empty()) {
        CFATAL_LOG("adv_shards is empty() and ori_adv_list size is %d", ori_adv_list.size());
        return -1;
    }

    ori_adv_list.clear();
    for (auto&& shard : adv_shards) {
        CDEBUG_LOG("merge shard[%p] to adv_list[%p]", &shard, &ori_adv_list);
        ori_adv_list.append_advlist(&shard);
    }

    return 0;
}

int ParallelStrategyPluginManager::execute_parallel_plugins(
        uint32_t gid,
        std::vector<ParallelStrategyPluginRuntime>& plugins_runtime,
        im::remix::QueryContext* q_ctx,
        std::vector<adv_list_t>& adv_shards) {
    
    im::bftl::ConcurrentExecutor executor;
    CDEBUG_LOG("thread_init_succ[%d] thread_data_ptr[%p] _g_feedas_search_id[%llx]",
        thread_init_succ, thread_data_ptr, _g_feedas_search_id);
    for (int i = 0; i < adv_shards.size(); ++i) {
        executor.schedule_switchable(&execute_item_op_post, 
                gid, i, plugins_runtime, q_ctx, adv_shards[i]);
    }
    executor.join();

    return 0;
}

void ParallelStrategyPluginManager::execute_item_op_post(
        uint32_t gid, uint32_t shard_num, 
        std::vector<ParallelStrategyPluginRuntime>& plugins_runtime,
        im::remix::QueryContext* q_ctx, adv_list_t& advs) {
    if (shard_num >= MAX_PLUGIN_PARALLEL_NUM) {
        CFATAL_LOG("MAX_PLUGIN_PARALLEL_NUM is %d, shard_num is %d",
                MAX_PLUGIN_PARALLEL_NUM, shard_num);
        return;
    }
    {
        PluginEnvRestore restore(q_ctx);
        CDEBUG_LOG("thread_init_succ[%d] thread_data_ptr[%p] _g_feedas_search_id[%s]",
            thread_init_succ, thread_data_ptr, _g_feedas_search_id);
        for (auto&& runtime : plugins_runtime) {
            runtime.plugin->process(gid, runtime.param, shard_num, q_ctx, &advs, &runtime);
        }
    }
}

int ParallelStrategyPluginManager::execute_plugins(
        bool use_shared_op_prev, 
        uint32_t gid,
        std::vector<ParallelStrategyPluginRuntime>& plugins_runtime,
        im::remix::QueryContext* q_ctx,
        adv_list_t& adv_list) {

    if (use_shared_op_prev) {
        for (auto&& runtime : plugins_runtime) {
            runtime.plugin->preprocess(gid, runtime.param, q_ctx, &runtime);
        }
        
        for (auto&& runtime : plugins_runtime) {
            runtime.plugin->process(gid, runtime.param, 0, q_ctx, &adv_list, &runtime);
        }

        for (auto&& runtime : plugins_runtime) {
            runtime.plugin->postprocess(gid, runtime.param, q_ctx, &adv_list, &runtime);
        }
    } else {
        for (auto&& runtime : plugins_runtime) {
            runtime.plugin->preprocess(gid, runtime.param, q_ctx, &runtime);
            runtime.plugin->process(gid, runtime.param, 0, q_ctx, &adv_list, &runtime);
            runtime.plugin->postprocess(gid, runtime.param, q_ctx, &adv_list, &runtime);
        }
    }
    
    return 0;
}

} // namespace feed::feedas
