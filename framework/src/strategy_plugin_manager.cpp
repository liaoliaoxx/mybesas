#include "strategy_plugin_manager.h"
#include "data_manager_module.h"
#include "feedas_debugpf_api.h"
#include "feedas_utils.h"
#include "feedas_defines.h"
#include "feedas_gflags.h"
#include "data_prepare.h"
#include "query_context.h"
#include "parallel_strategy_plugin_manager.h"
#include "besas_smart_flow.h"
#include "base_message.h"
#include "predictor_gst.h"

namespace feed {
namespace feedas {

StrategyPluginDictManager StrategyPluginDictManager::_s_instance;
uint32_t get_src_by_run_level(im::remix::QueryContext* q_ctx, 
        const uint64_t& gid, const int& run_level) {
    uint32_t src_temp = 0;
    switch (run_level) {
        case GID_LEVEL:
            src_temp = TD(q_ctx).aspreq_data.src_id[0];
            break;
        case SRC_LEVEL:
            src_temp  = (uint32_t)(gid & 0xFFFFFFFF);
            break;
        default:
            CFATAL_LOG("invalid run_level:%d", run_level);
            return 0;
    }
    return src_temp;
}

void get_boost_adv_list(im::remix::QueryContext* q_ctx, adv_list_t& origin_adv_list) {
    if (!q_ctx) {
        CWARNING_LOG("q_ctx is null");
        return; 
    }    
    ThreadData& td = TD(q_ctx);
    for (iterator iter = origin_adv_list.begin(); iter != origin_adv_list.end(); ++iter) {
        advt_data_t* adv = *iter;
        if (!adv) {
            continue;
        }
        if (adv->boost_info.is_boost_adv && adv->boost_info.boost_type == BOOST_COLD_BOOT) {
            TD(q_ctx).boost_adv_num++;
            TD(q_ctx).boost_adv_list.insert_adv(adv);
            CDEBUG_LOG("insert adv into boost_adv list ideaid[%lu], is_boost_adv[%d]", adv->idea_id, adv->boost_info.is_boost_adv);
        }
    }
} 

void cluster_boost_adv(im::remix::QueryContext* q_ctx) {
    if (!q_ctx) {
        CWARNING_LOG("q_ctx is null");
        return; 
    }    
    ThreadData& td = TD(q_ctx);
    for (iterator iter = td.boost_adv_list.begin(); iter != td.boost_adv_list.end(); ++iter) {
        advt_data_t* adv = *iter;
        if (!adv || adv->subject.empty()) {
            continue;
        }
        if (td.subject_boost_advlist.find((adv->subject).c_str()) == td.subject_boost_advlist.end()) {
            td.subject_boost_advlist[(adv->subject).c_str()] = {};
            CDEBUG_LOG("new boost adv list subject_id[%s]", (adv->subject).c_str());
        }
        
        TD(q_ctx).subject_boost_advlist[(adv->subject).c_str()].emplace_back(adv);
        CDEBUG_LOG("insert ideaid[%lu] into boost adv list subject_id[%s]", adv->idea_id, (adv->subject).c_str());
    }
    td.as_entry_have_boost_adv_subject_num = td.subject_boost_advlist.size();

} 

int StrategyPluginManager::run_global_plugins(im::remix::QueryContext* q_ctx, adv_list_t& adv_list) {

    CHECK_STAT((q_ctx != NULL), -1, "query context is NULL");
    ThreadData& td = TD(q_ctx);
    CHECK_STAT((td.trochi_index_conf != NULL), -1, "trochi_index_conf is NULL");

    uint32_t stra_desc_size = td.trochi_index_conf->strategy_descriptions_size();
    im::mri::Timer stra_mri_timer;
    for (uint32_t stra_index = 0; stra_index < stra_desc_size; stra_index++) {
        StraAdvStatGuard _g(&td.stra_adv_stat, &adv_list, '|');
        const StrategyDescription& stra_desc = td.trochi_index_conf->strategy_descriptions(stra_index); 
        CTRACE_LOG("begin stra desc[%s]", stra_desc.name().c_str());
        im::remix::timer_t stra_time;
        stra_time.start(); 
        stra_mri_timer.clear();
        stra_mri_timer.begin();
        uint32_t plugin_desc_size = stra_desc.plugin_desc_size();
        im::mri::Timer mri_timer;

        //data_prepare策略阶段切换smartflow
        if (FLAGS_besas_enable_smart_flow 
                && g_switches_on(besas_enable_smart_flow) 
                && g_switches_on(data_prepare_stra_smart_flow)
                && "data_prepare" == stra_desc.name()) {

            run_plugins_in_sf_by_stra_desc(q_ctx, &stra_desc, DATA_PREPARE_STRA_PRE_PLUGIN_NODE);
            
            CDEBUG_LOG("[sf_log] begin in %s ctx:%p %p %p %p", __FILE__, q_ctx, &TD(q_ctx), thread_data_ptr, xbox::xbox_query_context);
            if (run_data_prepare_sf_graph(q_ctx, adv_list, td.trochi_index_conf->mutable_strategy_descriptions(stra_index)) != 0) {
                CWARNING_LOG("run data_prepare strategy failed");
            }
            CDEBUG_LOG("[sf_log] end in %s ctx:%p %p %p %p", __FILE__, q_ctx, &TD(q_ctx), thread_data_ptr, xbox::xbox_query_context);
            stra_time.end();
            td._strategy_phase_times.emplace_back(stra_time.usec_elapsed());

            CDEBUG_LOG("execute add mri trace strategy");
            stra_mri_timer.end();
            std::string stra_mri_name = "STR_" + stra_desc.name();
            const im::mri::CheckPointBase* stra_cp = im::mri::get_checkpoint_by_name(stra_mri_name);
            if (stra_cp != NULL) {
                CDEBUG_LOG("[MRI] trace strategy [%s]", stra_mri_name.c_str());
                im::mri::trace_latency(*stra_cp, im::mri::LATENCY_US, stra_mri_timer);
            } else {
                CDEBUG_LOG("[MRI] Strategy CheckPoint[%s] hasn't been monitored, please define it's checkpoint", 
                        stra_mri_name.c_str());
            }
            continue;
        }

        if (FLAGS_enable_new_strategy_framework && stra_desc.enable_new_strategy_framework()
                && (td._ls_cache_info.cache_type == 0 || !g_switches_on(enable_new_strategy_framework_skip_cache))) {
            SFTaskInitializer initializer;
            ParallelStrategyPluginManager::instance().run_one_phase_parallel(
                    stra_desc, 0, q_ctx, adv_list, *td.new_strategy_framework_stats);
        } else {

        for (uint32_t plugin_index = 0; plugin_index < plugin_desc_size; plugin_index++) {
            SFTaskInitializer initializer;
            StraAdvStatGuard _g(&td.stra_adv_stat, &adv_list, ',');
            TimerHelper plugin_timer;
            const PluginDescription& plugin_desc = stra_desc.plugin_desc(plugin_index);
            if (!plugin_desc.alive()) {
                CTRACE_LOG("plugin[%s] is not alive", plugin_desc.plugin_name().c_str());
                continue;
            }
            mri_timer.clear();
            mri_timer.begin();
            PluginFunction function;
            
            auto plugin_name = plugin_desc.plugin_name();
            if (plugin_desc.has_plugin_name_exp() && !plugin_desc.plugin_name_exp().empty()) {
                plugin_name = plugin_desc.plugin_name_exp();
            }
            if (get_plugin_function_by_plugin_name(plugin_name, function) != 0) {
                CWARNING_LOG("get plugin function by plugin name[%s] failed",
                        plugin_desc.plugin_name().c_str());
                continue;
            }
            PluginParams params;
            const PluginParams* paramsP = &params;
            PluginParams video_params;
            const PluginParams* video_paramsP = &video_params;
            void* extra_params = NULL;
            if (function.in_params_func != NULL) {
                extra_params = function.in_params_func();
            }

            std::string index_name = stra_desc.name() + std::string("_") + plugin_desc.plugin_name();
            BEGIN_FUNC_TIME_TRACKER(q_ctx, index_name.c_str());
            {
                if (plugin_desc.has_plugin_params()) {
                    paramsP = &plugin_desc.plugin_params();
                } else {
                    get_default_plugin_params(stra_desc.name(), plugin_desc.plugin_name(), params);
                }

                // run_level = GID_LEVEL,gid plugin
                if (function.func(q_ctx, 0, paramsP, &adv_list, extra_params, GID_LEVEL) != 0) {
                    CWARNING_LOG("plugin[%s] exec failed", plugin_desc.plugin_name().c_str());
                }
            }
            END_FUNC_TIME_TRACKER(q_ctx, index_name.c_str());

            if (function.out_params_func != NULL) {
                function.out_params_func(extra_params);
            }
            mri_timer.end();
            CDEBUG_LOG("execute new mri trace plugin_name");
            std::string new_mri_name = "STR_" + stra_desc.name() + "__"+ plugin_desc.plugin_name();
            const im::mri::CheckPointBase* new_cp = im::mri::get_checkpoint_by_name(new_mri_name);
            if (new_cp != NULL) {
                CDEBUG_LOG("[MRI] trace new named strategy plugin[%s]", new_mri_name.c_str());
                im::mri::trace_latency(*new_cp, im::mri::LATENCY_US, mri_timer);
            } else {
                CDEBUG_LOG("[MRI] Strategy_plugin CheckPoint[%s] hasn't been monitored, please define it's checkpoint", 
                        new_mri_name.c_str());
            }
        }

        }

        stra_time.end();
        td._strategy_phase_times.emplace_back(stra_time.usec_elapsed());

        CDEBUG_LOG("execute add mri trace strategy");
        stra_mri_timer.end();
        std::string stra_mri_name = "STR_" + stra_desc.name();
        const im::mri::CheckPointBase* stra_cp = im::mri::get_checkpoint_by_name(stra_mri_name);
        if (stra_cp != NULL) {
            CDEBUG_LOG("[MRI] trace strategy [%s]", stra_mri_name.c_str());
            im::mri::trace_latency(*stra_cp, im::mri::LATENCY_US, stra_mri_timer);
        } else {
            CDEBUG_LOG("[MRI] Strategy CheckPoint[%s] hasn't been monitored, please define it's checkpoint", 
                    stra_mri_name.c_str());
        }
    }

    return 0;
}
        
int StrategyPluginManager::run_all_plugins(
        im::remix::QueryContext* q_ctx,
        uint64_t gid,
        adv_list_t& adv_list) {
    if (q_ctx == NULL) {
        CFATAL_LOG("query context is NULL");
        return -1;
    }

    const GidConf * single_gid_conf = get_single_gid_conf(gid);
    if (single_gid_conf == NULL) {
        CFATAL_LOG("gid=%lu conf lost, gid=0 default conf lost too", gid);
        return -1;
    }
    ThreadData& td = TD(q_ctx);
    uint32_t stra_desc_size = single_gid_conf->stra_desc_size();
    im::mri::Timer stra_mri_timer;
    for (uint32_t stra_index = 0; stra_index < stra_desc_size; stra_index++) {
        const StrategyDescription& stra_desc = single_gid_conf->stra_desc(stra_index);
        CTRACE_LOG("begin stra desc[%s]", stra_desc.name().c_str());
        im::remix::timer_t stra_time;
        stra_time.start(); 
        stra_mri_timer.clear();
        stra_mri_timer.begin();
        uint32_t plugin_desc_size = stra_desc.plugin_desc_size();
        im::mri::Timer mri_timer;
        if (FLAGS_enable_new_strategy_framework && stra_desc.enable_new_strategy_framework()
                && (td._ls_cache_info.cache_type == 0 || !g_switches_on(enable_new_strategy_framework_skip_cache))) {
            ParallelStrategyPluginManager::instance().run_one_phase_parallel(
                    stra_desc, gid, q_ctx, adv_list, *td.new_strategy_framework_stats);
        } else {

        for (uint32_t plugin_index = 0; plugin_index < plugin_desc_size; plugin_index++) {
            TimerHelper plugin_timer;
            if (g_switches_on(enable_notice_for_debug)) {
                plugin_timer.set_str(&td._strategy_plugin_time);
                if (0 < plugin_index) {
                    // 添加plugin分割符
                    td._strategy_plugin_time.appendf("|");
                    td._strategy_plugin_adv_num.appendf("|");
                }
                td._strategy_plugin_adv_num.appendf("%d", adv_list.size());
            }
            const PluginDescription& plugin_desc = stra_desc.plugin_desc(plugin_index);
            if (!plugin_desc.alive()) {
                CTRACE_LOG("plugin[%s] is not alive", plugin_desc.plugin_name().c_str());
                continue;
            }
            mri_timer.clear();
            mri_timer.begin();
            PluginFunction function;
            if (get_plugin_function_by_plugin_name(plugin_desc.plugin_name(), function) != 0) {
                CWARNING_LOG("get plugin function by plugin name[%s] failed",
                        plugin_desc.plugin_name().c_str());
                continue;
            }
            PluginParams params;
            const PluginParams* paramsP = &params;
            PluginParams video_params;
            const PluginParams* video_paramsP = &video_params;
            void* extra_params = NULL;
            if (function.in_params_func != NULL) {
                extra_params = function.in_params_func();
            }

            struct timeval start;
	        struct timeval end;
	        if (g_switches_on(write_index_log)){
	            gettimeofday(&start, NULL);
	        }

            std::string index_name = 
                    stra_desc.name() + std::string("_") + plugin_desc.plugin_name();
            BEGIN_FUNC_TIME_TRACKER(q_ctx, index_name.c_str());
            {
                if (plugin_desc.has_plugin_params()) {
                    paramsP = &plugin_desc.plugin_params();
                } else {
                    get_default_plugin_params(stra_desc.name(), plugin_desc.plugin_name(), params);
                }

                // run_level = GID_LEVEL,gid plugin
                if (function.func(q_ctx, gid, paramsP, &adv_list, extra_params, GID_LEVEL) != 0) {
                    CWARNING_LOG("plugin[%s] exec failed", plugin_desc.plugin_name().c_str());
                }
            }
            END_FUNC_TIME_TRACKER(q_ctx, index_name.c_str());

            if (g_switches_on(write_index_log)){
                gettimeofday(&end,  NULL);
                float time_use = (end.tv_sec-start.tv_sec)*1000000+(end.tv_usec-start.tv_usec);
	            std::string index_name = 
                    std::string("StrategyPluginManager_") + stra_desc.name()+plugin_desc.plugin_name();
	            INDEX_LOG(TD(q_ctx), index_name, time_use);
	        }
            if (function.out_params_func != NULL) {
                function.out_params_func(extra_params);
            }
            mri_timer.end();
            CDEBUG_LOG("execute new mri trace plugin_name");
            std::string new_mri_name = "STR_" + stra_desc.name() + "__"+ plugin_desc.plugin_name();
            const im::mri::CheckPointBase* new_cp = im::mri::get_checkpoint_by_name(new_mri_name);
            if (new_cp != NULL) {
                CDEBUG_LOG("[MRI] trace new named strategy plugin[%s]", new_mri_name.c_str());
                im::mri::trace_latency(*new_cp, im::mri::LATENCY_US, mri_timer);
            }
        }
        }
        if (g_switches_on(enable_notice_for_debug)) {
            // 添加phase分割符
            td._strategy_plugin_time.appendf("#");
            td._strategy_plugin_adv_num.appendf("#");
        }

        stra_time.end();
        td._strategy_phase_times.emplace_back(stra_time.usec_elapsed());

        CDEBUG_LOG("execute add mri trace strategy");
        stra_mri_timer.end();
        std::string stra_mri_name = "STR_" + stra_desc.name();
        const im::mri::CheckPointBase* stra_cp = im::mri::get_checkpoint_by_name(stra_mri_name);
        if (stra_cp != NULL) {
            CDEBUG_LOG("[MRI] trace strategy [%s]", stra_mri_name.c_str());
            im::mri::trace_latency(*stra_cp, im::mri::LATENCY_US, stra_mri_timer);
        } else {
            CWARNING_LOG("[MRI] Strategy CheckPoint[%s] hasn't been monitored, please define it's checkpoint", 
                    stra_mri_name.c_str());
        }
    }

    return 0;
}

int StrategyPluginManager::get_plugin_params_from_conf(
        im::remix::QueryContext* q_ctx,
        const std::string& plugin_name,
        PluginParams& params, int run_level, uint64_t gid) {
    CHECK_WARNING_RETURN(q_ctx);
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    uint32_t src_id = get_src_by_run_level(q_ctx, gid, run_level);
    uint32_t level = aspreq_data.bes_stra.bes_level;

    const PluginDesc * single_plugin_conf = get_plugin_params_conf(plugin_name);
    if (single_plugin_conf == NULL) {
        CFATAL_LOG("Can't get signle_plugin_conf, plugin_name[%s]", plugin_name.c_str());
        return -1;
    }
    uint32_t desc_size = single_plugin_conf->plugin_params_desc_size();
    
    // level flow by src_id & level find
    if (aspreq_data.bes_stra.is_bes_level_req || aspreq_data.bes_stra.is_flow_level_req) {
        for (uint32_t desc_index = 0; desc_index < desc_size; desc_index++) {
            const PluginParamsDesc& plugin_params_desc = single_plugin_conf->plugin_params_desc(desc_index);
            if (is_src_in_config(plugin_params_desc.level_list(), level) && // level_list default is "0"
                is_src_in_config(plugin_params_desc.src_list(), src_id)) {
                CDEBUG_LOG("src_id[%d] & level[%u] found in plugin_params_desc", src_id, level);
                params.CopyFrom(plugin_params_desc.plugin_params());
                return 0;
            }
        }
    }

    // not level flow ,by src_id found
    for (uint32_t desc_index = 0; desc_index < desc_size; desc_index++) {
        const PluginParamsDesc& plugin_params_desc = single_plugin_conf->plugin_params_desc(desc_index);
        if (is_src_in_config(plugin_params_desc.src_list(), src_id)) {
            CDEBUG_LOG("src_id[%d] found in plugin_params_desc", src_id);
            params.CopyFrom(plugin_params_desc.plugin_params());
            return 0;
        } 
    }
    return -1;
}

const PluginDesc* StrategyPluginManager::get_plugin_params_conf(const std::string& plugin_name) {
    uint32_t plugin_desc_size = _strategy_plugin_params_conf->plugin_desc_size();
    for (uint32_t plugin_index = 0; plugin_index < plugin_desc_size; plugin_index++) {
        const PluginDesc& plugin_desc = _strategy_plugin_params_conf->plugin_desc(plugin_index);
        if (strcmp(plugin_name.c_str(), plugin_desc.plugin_name().c_str()) == 0) {
            return &plugin_desc;
        }
    }
    return NULL;
}

void StrategyPluginManager::get_default_src_plugin_params(const std::string& stra_name, 
        const std::string& plugin_name, PluginParams& params) {
    const SrcidConf * single_src_id_conf = get_single_src_id_conf(0);
    if (single_src_id_conf == NULL) {
        return;
    }
    uint32_t stra_desc_size = single_src_id_conf->stra_desc_size();
    for (uint32_t stra_index = 0; stra_index < stra_desc_size; stra_index++) {
        const StrategyDescription& stra_desc =  single_src_id_conf->stra_desc(stra_index);
        if (strcmp(stra_name.c_str(), stra_desc.name().c_str()) == 0) {
            uint32_t plugin_desc_size = stra_desc.plugin_desc_size();
            for (uint32_t plugin_index = 0; 
                    plugin_index < plugin_desc_size; plugin_index++) {
                const PluginDescription& plugin_desc = stra_desc.plugin_desc(plugin_index);
                if (strcmp(plugin_name.c_str(), plugin_desc.plugin_name().c_str()) == 0) {
                    params.CopyFrom(plugin_desc.plugin_params());
                    break;
                }
            }
            break;
        }
    }
    return;
}

const SrcidConf* StrategyPluginManager::get_single_src_id_conf(uint64_t src_id) {
    //not found , return src_id=0 config
    uint32_t src_id_conf_size = _strategy_plugin_conf->src_id_conf_size();
    for (uint32_t src_id_index = 0; src_id_index < src_id_conf_size; src_id_index++) {
        if (_strategy_plugin_conf->src_id_conf(src_id_index).src_id() == src_id) {
            return &_strategy_plugin_conf->src_id_conf(src_id_index);
        }
    }
    for (uint32_t src_id_index = 0; src_id_index < src_id_conf_size; src_id_index++) {
        if (_strategy_plugin_conf->src_id_conf(src_id_index).src_id() == 0) {
            return &_strategy_plugin_conf->src_id_conf(src_id_index);
        }
    }
    return NULL;
}

int StrategyPluginManager::run_src_plugins(
        im::remix::QueryContext* q_ctx,
        uint64_t src_id,
        adv_list_t& adv_list) {
    if (q_ctx == NULL) {
        CFATAL_LOG("query context is NULL");
        return -1;
    }
    bsl::string src_name;
    src_name.appendf("src_%lu", src_id);

    const SrcidConf * single_src_id_conf = get_single_src_id_conf(src_id);
    // remove src_id=0 config, if not split advlist锛宯ot need run default config
    if (single_src_id_conf == NULL) {
        CFATAL_LOG("src_id=%lu conf lost, src_id=0 default conf lost too", src_id);
        return -1;
    }
    ThreadData& td = TD(q_ctx);
    
    if (g_switches_on(replace_old_adv) && !TD(q_ctx).have_cache_boost_adv_list) {
        get_boost_adv_list(q_ctx, adv_list);
        CDEBUG_LOG("get boost adv success");
    } 
    im::mri::Timer stra_mri_timer;
    uint32_t stra_desc_size = single_src_id_conf->stra_desc_size();
    for (uint32_t stra_index = 0; stra_index < stra_desc_size; stra_index++) {
        const StrategyDescription& stra_desc = single_src_id_conf->stra_desc(stra_index);
        im::remix::timer_t stra_time;
        stra_time.start(); 
        CTRACE_LOG("begin stra desc[%s]", stra_desc.name().c_str());
        stra_mri_timer.clear();
        stra_mri_timer.begin();
        uint32_t plugin_desc_size = stra_desc.plugin_desc_size();
        im::mri::Timer mri_timer;
        for (uint32_t plugin_index = 0; plugin_index < plugin_desc_size; plugin_index++) {
            TimerHelper plugin_timer(&td._strategy_plugin_time);
            if (0 < plugin_index) {
                // 添加plugin分割符
                td._strategy_plugin_time.appendf("|");
            }
            const PluginDescription& plugin_desc = stra_desc.plugin_desc(plugin_index);
            if (!plugin_desc.alive()) {
                CTRACE_LOG("plugin[%s] is not alive", plugin_desc.plugin_name().c_str());
                continue;
            }
            mri_timer.clear();
            mri_timer.begin();
            PluginFunction function;
            if (get_plugin_function_by_plugin_name(plugin_desc.plugin_name(), function) != 0) {
                CWARNING_LOG("get plugin function by plugin name[%s] failed",
                        plugin_desc.plugin_name().c_str());
                continue;
            }
            PluginParams params;
            const PluginParams* paramsP = &params;
            PluginParams video_params;
            const PluginParams* video_paramsP = &video_params;
            struct timeval start;
            struct timeval end;
            if (g_switches_on(write_index_log)){
                gettimeofday(&start, NULL);
            }
            std::string index_name =
                    stra_desc.name() + std::string("_") + plugin_desc.plugin_name();
            BEGIN_FUNC_TIME_TRACKER(q_ctx, index_name.c_str());
            void* extra_params = NULL;
            if (function.in_params_func != NULL) {
                extra_params = function.in_params_func();
            }
            {
                PluginParams video_params;
                if (plugin_desc.has_plugin_params()) {
                    paramsP = &plugin_desc.plugin_params();
                } else {
                    get_default_src_plugin_params(stra_desc.name(), plugin_desc.plugin_name(), params);
                }

                if (function.func(q_ctx, src_id, paramsP, &adv_list, extra_params, SRC_LEVEL) != 0) {
                    CWARNING_LOG("plugin[%s] exec failed", plugin_desc.plugin_name().c_str());
                }
            }
            // run_level = SRC_LEVEL,src plugin
            END_FUNC_TIME_TRACKER(q_ctx, index_name.c_str());

            if (g_switches_on(write_index_log)){
                gettimeofday(&end, NULL);
                float time_use = (end.tv_sec-start.tv_sec)*1000000+(end.tv_usec-start.tv_usec);
                std::string index_name = 
                    std::string("StrategyPluginManager_") + stra_desc.name()+plugin_desc.plugin_name();
                INDEX_LOG(TD(q_ctx), index_name, time_use);
            }

            if (function.out_params_func != NULL) {
                function.out_params_func(extra_params);
            }
            mri_timer.end();
            CDEBUG_LOG("execute new mri trace plugin_name");
            std::string new_mri_name = "STR_" + stra_desc.name() + "__"+ plugin_desc.plugin_name();
            const im::mri::CheckPointBase* new_cp = im::mri::get_checkpoint_by_name(new_mri_name);
            if (new_cp != NULL) {
                CDEBUG_LOG("[MRI] trace new named strategy plugin[%s]", new_mri_name.c_str());
                im::mri::trace_latency(*new_cp, im::mri::LATENCY_US, mri_timer);
            }
        }
        CDEBUG_LOG("execute add mri trace strategy");
        stra_mri_timer.end();
        std::string stra_mri_name = "STR_" + stra_desc.name();
        const im::mri::CheckPointBase* stra_cp = im::mri::get_checkpoint_by_name(stra_mri_name);
        if (stra_cp != NULL) {
            CDEBUG_LOG("[MRI] trace strategy [%s]", stra_mri_name.c_str());
            im::mri::trace_latency(*stra_cp, im::mri::LATENCY_US, stra_mri_timer);
        } else {
            CWARNING_LOG("[MRI] Strategy CheckPoint[%s] hasn't been monitored, please define it's checkpoint", 
                    stra_mri_name.c_str());
        }
        // 添加phase分割符
        td._strategy_plugin_time.appendf("#");

        stra_time.end();
        td._strategy_phase_times.emplace_back(stra_time.usec_elapsed());
    }
    
    if (g_switches_on(replace_old_adv) && !TD(q_ctx).have_cache_boost_adv_list) {
        cluster_boost_adv(q_ctx);
        TD(q_ctx).have_cache_boost_adv_list = 1;
        TD(q_ctx).cached_src_id = src_id;
        CDEBUG_LOG("cluster boost adv success have_cache_boost_adv_list[%u] src_id[%d]",
                TD(q_ctx).have_cache_boost_adv_list, TD(q_ctx).cached_src_id);
    } 

    return 0;
}

int StrategyPluginManager::register_plugin_function(
        const std::string& name,
        PluginFunctionPtr func,
        PluginInParamsFunctionPtr in_params_func,
        PluginOutParamsFunctionPtr out_params_func) {
    if (func == NULL) {
        CFATAL_LOG("func is NULL");
        return -1;
    }

    PluginFunction function;
    function.func = func;
    function.in_params_func = in_params_func;
    function.out_params_func = out_params_func;

    if (_plugin_function_map.find(name) != _plugin_function_map.end()) {
        CFATAL_LOG("plugin name[%s] exist", name.c_str());
        return -1;
    }

    _plugin_function_map[name] = function;
    return 0;
}

int StrategyPluginManager::get_plugin_function_by_plugin_name(
        const std::string& plugin_name,
        PluginFunction& function) {
    if (_plugin_function_map.find(plugin_name) == _plugin_function_map.end()) {
        CWARNING_LOG("plugin[%s] not found in plugin_function_map", plugin_name.c_str());
        return -1;
    }

    function = _plugin_function_map[plugin_name];
    return 0;
}

const GidConf* StrategyPluginManager::get_single_gid_conf(uint64_t gid) {
    //not found gid=0 config
    uint32_t gid_conf_size = _strategy_plugin_conf->gid_conf_size();
    for (uint32_t gid_index = 0; gid_index < gid_conf_size; gid_index++) {
        if (_strategy_plugin_conf->gid_conf(gid_index).gid() == gid) {
            return &_strategy_plugin_conf->gid_conf(gid_index);
        }
    }
    for (uint32_t gid_index = 0; gid_index < gid_conf_size; gid_index++) {
        if (_strategy_plugin_conf->gid_conf(gid_index).gid() == 0) {
            return &_strategy_plugin_conf->gid_conf(gid_index);
        }
    }
    return NULL;
}

void StrategyPluginManager::get_default_plugin_params(const std::string& stra_name, 
        const std::string& plugin_name, PluginParams& params) {
    const GidConf * single_gid_conf = get_single_gid_conf(0);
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
                    params.CopyFrom(plugin_desc.plugin_params());
                    break;
                }
            }
            break;
        }
    }
    return;
}

void StrategyPluginManager::get_parent_plugin_desc(const uint32_t src_id, const std::string& stra_name, 
        const std::string& plugin_name, PluginDescription& parent_plugin_desc) {
    const SrcidConf * single_src_id_conf = get_single_src_id_conf(src_id);
    if (single_src_id_conf == NULL) {
        CDEBUG_LOG("src_id=%lu conf lost, no need src_id=0 default conf", src_id);
        return;
    }
    uint32_t stra_desc_size = single_src_id_conf->stra_desc_size();
    for (uint32_t stra_index = 0; stra_index < stra_desc_size; stra_index++) {
        const StrategyDescription& stra_desc =  single_src_id_conf->stra_desc(stra_index);
        if (strcmp(stra_name.c_str(), stra_desc.name().c_str()) == 0) {
            uint32_t plugin_desc_size = stra_desc.plugin_desc_size();
            for (uint32_t plugin_index = 0; plugin_index < plugin_desc_size; plugin_index++) {
                const PluginDescription& plugin_desc = stra_desc.plugin_desc(plugin_index);
                if (plugin_name == plugin_desc.plugin_name() && plugin_desc.parent_flag() == 0) {
                    CDEBUG_LOG("child src_id[%u] plugin[%s] is replace", 
                            src_id, plugin_desc.plugin_name().c_str());
                    parent_plugin_desc.CopyFrom(plugin_desc);
                    break;
                }
            }
            break;
        }
    }
    return;
}

int StrategyPluginManager::run_parent_src_plugins(
        im::remix::QueryContext* q_ctx,
        uint64_t src_id, uint64_t child_src_id,
        adv_list_t& adv_list) {
    if (q_ctx == NULL) {
        CFATAL_LOG("query context is NULL");
        return -1;
    }

    const SrcidConf * single_src_id_conf = get_single_src_id_conf(src_id);
    if (single_src_id_conf == NULL) {
        CDEBUG_LOG("src_id=%lu conf lost, no need src_id=0 default conf", src_id);
        return 0;
    }
    im::mri::Timer stra_mri_timer;
    uint32_t stra_desc_size = single_src_id_conf->stra_desc_size();
    for (uint32_t stra_index = 0; stra_index < stra_desc_size; stra_index++) {
        const StrategyDescription& stra_desc = single_src_id_conf->stra_desc(stra_index);
        CTRACE_LOG("begin stra desc[%s]", stra_desc.name().c_str());
        stra_mri_timer.clear();
        stra_mri_timer.begin();
        im::remix::timer_t stra_time;
        stra_time.start(); 
        uint32_t plugin_desc_size = stra_desc.plugin_desc_size();
        im::mri::Timer mri_timer;
        for (uint32_t plugin_index = 0; plugin_index < plugin_desc_size; plugin_index++) {
            const PluginDescription& parent_plugin_desc = stra_desc.plugin_desc(plugin_index);

            PluginDescription plugin_desc;
            plugin_desc.CopyFrom(parent_plugin_desc);
            get_parent_plugin_desc(child_src_id, stra_desc.name(), plugin_desc.plugin_name(), plugin_desc);
               
            if (!plugin_desc.alive()) {
                CTRACE_LOG("plugin[%s] is not alive", plugin_desc.plugin_name().c_str());
                continue;
            }
            mri_timer.clear();
            mri_timer.begin();
            PluginFunction function;
            if (get_plugin_function_by_plugin_name(plugin_desc.plugin_name(), function) != 0) {
                CWARNING_LOG("get plugin function by plugin name[%s] failed",
                        plugin_desc.plugin_name().c_str());
                continue;
            }
            PluginParams params;
            const PluginParams* paramsP = &params;
            PluginParams video_params;
            const PluginParams* video_paramsP = &video_params;
            struct timeval start;
            struct timeval end;
            std::string index_name =
                    stra_desc.name() + std::string("_") + plugin_desc.plugin_name();
            BEGIN_FUNC_TIME_TRACKER(q_ctx, index_name.c_str());
            void* extra_params = NULL;
            if (function.in_params_func != NULL) {
                extra_params = function.in_params_func();
            }
            {
                PluginParams video_params;
                if (plugin_desc.has_plugin_params()) {
                    paramsP = &plugin_desc.plugin_params();
                } else {
                    get_default_src_plugin_params(stra_desc.name(), plugin_desc.plugin_name(), params);
                }
                
                if (function.func(q_ctx, child_src_id, paramsP, &adv_list, extra_params, SRC_LEVEL) != 0) {
                    CWARNING_LOG("plugin[%s] exec failed", plugin_desc.plugin_name().c_str());
                }
            }
            // run_level = SRC_LEVEL,src plugin
            END_FUNC_TIME_TRACKER(q_ctx, index_name.c_str());

            if (function.out_params_func != NULL) {
                function.out_params_func(extra_params);
            }
            mri_timer.end();
            CDEBUG_LOG("execute new mri trace plugin_name");
            std::string new_mri_name = "STR_" + stra_desc.name() + "__"+ plugin_desc.plugin_name();
            const im::mri::CheckPointBase* new_cp = im::mri::get_checkpoint_by_name(new_mri_name);
            if (new_cp != NULL) {
                CDEBUG_LOG("[MRI] trace new named strategy plugin[%s]", new_mri_name.c_str());
                im::mri::trace_latency(*new_cp, im::mri::LATENCY_US, mri_timer);
            } else {
                CWARNING_LOG("[MRI] Strategy_plugin CheckPoint[%s] hasn't been monitored, please define it's checkpoint", 
                        new_mri_name.c_str());
            }
        }
        CDEBUG_LOG("execute add mri trace strategy");
        stra_mri_timer.end();
        std::string stra_mri_name = "STR_" + stra_desc.name();
        const im::mri::CheckPointBase* stra_cp = im::mri::get_checkpoint_by_name(stra_mri_name);
        if (stra_cp != NULL) {
            CDEBUG_LOG("[MRI] trace strategy [%s]", stra_mri_name.c_str());
            im::mri::trace_latency(*stra_cp, im::mri::LATENCY_US, stra_mri_timer);
        } else {
            CWARNING_LOG("[MRI] Strategy CheckPoint[%s] hasn't been monitored, please define it's checkpoint", 
                    stra_mri_name.c_str());
        }
        stra_time.end();
        ThreadData& td = TD(q_ctx);
        td._strategy_phase_times.emplace_back(stra_time.usec_elapsed());
    }

    return 0;
}

int StrategyPluginManager::run_data_prepare_sf_graph(im::remix::QueryContext* q_ctx, adv_list_t& adv_list, StrategyDescription* stra_desc) {
    CDEBUG_LOG("[sf_log] data_prepare_graph begin run");
    ThreadData& td = TD(q_ctx);
    StrategyProcessQueryCtx *strategy_ctx = dynamic_cast<StrategyProcessQueryCtx *>(GET_MODULE_CONTEXT(q_ctx, StrategyProcessModule));
    QueryContextMsg *sf_data_prepare_msg = &strategy_ctx->sf_data_prepare_msg;

    if (sf_data_prepare_msg == nullptr) {
        CWARNING_LOG("[sf_log] strategy_ctx qc_msg is nullptr");
        return;
    }
    sf_data_prepare_msg->set_q_ctx(q_ctx);
    sf_data_prepare_msg->set_data_prepare_stra_desc(stra_desc);
    // important for use
    sf_data_prepare_msg->set_msg_id(0);

    std::vector<QueryContextMsg*>& sf_data_prepare_msg_vec = strategy_ctx->sf_data_prepare_msg_vec;
    sf_data_prepare_msg_vec.emplace_back(sf_data_prepare_msg);

    // start smart flow
    if (td.data_prepare_stra_sf_instance.get() == nullptr) {
        CWARNING_LOG("[sf_log] data_prepare_stra_sf_instance is nullptr");
        return -1;
    }

    if (td.data_prepare_stra_sf_instance->run(sf_data_prepare_msg_vec) < 0) {
        CWARNING_LOG("[sf_log] data_prepare_stra_sf_instance run failed");
        return -1;
    }

    //执行中间插件
    if (run_plugins_in_sf_by_stra_desc(q_ctx, stra_desc, DATA_PREPARE_STRA_MID_PLUGIN_NODE)) {
        CWARNING_LOG("run mid plugins failed");
    }

    //等待图执行完毕
    StrategyProcessQueryCtx * strategy_process_q_ctx = 
        dynamic_cast<StrategyProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, StrategyProcessModule));
    auto* p = strategy_process_q_ctx->sf_data_prepare_result_promise().get();
    if (p == nullptr) {
        CFATAL_LOG("[sf_log] _result_promise is nullptr");
        return;
    }
    auto f = p->get_future();
    CDEBUG_LOG("[sf_log] data_prepare_graph waiting smart_flow end");

    {
        im::gst::QueryEnvCaptureGuard g;
        f.wait();
    }

    //图执行完毕且中间插件执行完成后解析观星返回结果
    if (td.strategy_predictor->handle_response_all_model_sf(q_ctx) != 0) {
        CWARNING_LOG("[sf_log] handle all model response failed");
    } 
    td.strategy_predictor->end_predictor_time();

    //执行后置插件
    if (run_plugins_in_sf_by_stra_desc(q_ctx, stra_desc, DATA_PREPARE_STRA_AFTER_PLUGIN_NODE)) {
        CWARNING_LOG("run mid plugins failed");
    }

    CDEBUG_LOG("[sf_log] data_prepare_stra_sf_instance run succ");
    return 0;
}

int StrategyPluginManager::run_plugins_in_sf_by_stra_desc(im::remix::QueryContext *q_ctx, 
        const StrategyDescription *stra_desc, int cur_exec_nodeid) {
    SFTaskInitializer initializer;
    adv_list_t &adv_list = TD(q_ctx).original_advlist;
    uint32_t plugin_desc_size = stra_desc->plugin_desc_size();
    im::mri::Timer mri_timer;
    for (uint32_t plugin_index = 0; plugin_index < plugin_desc_size; plugin_index++) {
        TimerHelper plugin_timer;
        const PluginDescription& plugin_desc = stra_desc->plugin_desc(plugin_index);
        if (!plugin_desc.alive()) {
            CTRACE_LOG("plugin[%s] is not alive", plugin_desc.plugin_name().c_str());
            continue;
        }
        CDEBUG_LOG("[sf_log] run in sf, cur_plugin:%s",
                plugin_desc.plugin_name().c_str());
        //不属于当前node的插件不运行
        if (plugin_desc.nodeid() != cur_exec_nodeid) {
            CTRACE_LOG("plugin[%s] is not run in cur node[%d]", plugin_desc.plugin_name().c_str(), cur_exec_nodeid);
            continue;
        }
        mri_timer.clear();
        mri_timer.begin();
        PluginFunction function;
        if (get_plugin_function_by_plugin_name(plugin_desc.plugin_name(), function) != 0) {
            CWARNING_LOG("[sf_log] get plugin function by plugin name[%s] failed",
                    plugin_desc.plugin_name().c_str());
            continue;
        }
        PluginParams params;
        const PluginParams* paramsP = &params;
        PluginParams video_params;
        const PluginParams* video_paramsP = &video_params;
        void* extra_params = NULL;
        if (function.in_params_func != NULL) {
            extra_params = function.in_params_func();
        }

        std::string index_name = stra_desc->name() + std::string("_") + plugin_desc.plugin_name();
        BEGIN_FUNC_TIME_TRACKER(q_ctx, index_name.c_str());
        {
            if (plugin_desc.has_plugin_params()) {
                paramsP = &plugin_desc.plugin_params();
            } else {
                get_default_plugin_params(stra_desc->name(), plugin_desc.plugin_name(), params);
            }

            // run_level = GID_LEVEL,gid plugin
            if (function.func(q_ctx, 0, paramsP, &adv_list, extra_params, GID_LEVEL) != 0) {
                CWARNING_LOG("plugin[%s] exec failed", plugin_desc.plugin_name().c_str());
            }
        }
        END_FUNC_TIME_TRACKER(q_ctx, index_name.c_str());

        if (function.out_params_func != NULL) {
            function.out_params_func(extra_params);
        }
        mri_timer.end();
        std::string new_mri_name = "STR_" + stra_desc->name() + "__"+ plugin_desc.plugin_name();
        CDEBUG_LOG("[sf_log] execute new mri trace plugin_name, new_mri_name:%s", new_mri_name.c_str());
        const im::mri::CheckPointBase* new_cp = im::mri::get_checkpoint_by_name(new_mri_name);
        if (new_cp != NULL) {
            CDEBUG_LOG("[sf_log] [MRI] trace new named strategy plugin[%s]", new_mri_name.c_str());
            im::mri::trace_latency(*new_cp, im::mri::LATENCY_US, mri_timer);
        } else {
            CWARNING_LOG("[sf_log] [MRI] Strategy_plugin CheckPoint[%s] hasn't been monitored, please define it's checkpoint",
                         new_mri_name.c_str());
        }
    }
    return 0;
}

} // namespace feedas
} // namespace feed
