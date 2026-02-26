// Copyright 2022 Baidu Inc. All Rights Reserved.
// File name: parallel_strategy_plugin_manager.h
// Create time: 2022-04-25
// Description: 

#pragma once
#include <bftl.h>
#include "strategy_plugin_conf.yacl.h"
#include "feedas_adv_data.h"

namespace feed::feedas {

constexpr uint32_t MAX_PLUGIN_PARALLEL_NUM = 8;

class ParallelStrategyPluginRuntime;

// 插件的抽象，包括preprocess、process、postprocess三个接口
class ParallelStrategyPluginBase {
public:
    ParallelStrategyPluginBase() {}
    
    // 某些插件可能计算过程缓存了某些数据，提供create接口
    // 用户在自定义的preprocess和process中自行reinterpret_cast
    virtual void* create_plugin_data() {
        return NULL;
    }

    virtual void destroy_plugin_data(void*) {
        return;
    }

    // preprocess完成插件数据准备工作，并缓存在td或者plugin object中，在process中使用,单线程执行
    // 注意：最好不修改adv数据，交给相应的process执行，以充分发挥并行化的优势
    virtual int preprocess(
            uint64_t gid, const PluginParams* params, 
            im::remix::QueryContext* q_ctx, ParallelStrategyPluginRuntime*) { 
        return 0; 
    }

    // process完成插件对adv数据的修改，多线程并发执行
    // 注意：td内数据的改写不能在process执行，会多线程竞争引发core，只能进行td.original_advlist内adv数据的改写
    // 注意：QueryContext这里是只读的，但是为了兼容已有代码的接口，没有作const，
    // 以此获取td数据并改写是危险的，开发者应该了解
    // shard_num为advlist分片号
    virtual int process(
            uint64_t, const PluginParams*, int shard_num,
            im::remix::QueryContext*, adv_list_t*, ParallelStrategyPluginRuntime*) {
        return 0;
    }
    
    virtual int postprocess(
            uint64_t, const PluginParams*, 
            im::remix::QueryContext*, adv_list_t*, ParallelStrategyPluginRuntime*) {
        return 0;
    }
    
private:
    ParallelStrategyPluginBase(ParallelStrategyPluginBase&);
    ParallelStrategyPluginBase& operator=(ParallelStrategyPluginBase&);
};

// 插件执行环境
struct ParallelStrategyPluginRuntime {
    const char* plugin_name;
    const PluginParams* param;
    ParallelStrategyPluginBase* plugin;
    void* plugin_data;

    ParallelStrategyPluginRuntime(
            const char* name, 
            const PluginParams* params,
            ParallelStrategyPluginBase* plg) : plugin_name(name), plugin(plg), param(params) {
        if (plg) {
            plugin_data = plg->create_plugin_data();
        }
    }

    ~ParallelStrategyPluginRuntime() {
        if (plugin && plugin_data) {
            plugin->destroy_plugin_data(plugin_data);
        }
    }
};

// 一个phase执行过程日志记录数据
struct ParallelStrategyPluginStats {
    struct PhaseStat {
        const char* phase_name;
        bool enable_parallel;
        uint32_t ori_adv_num;
        uint32_t fin_adv_num;
        uint32_t latency;

        PhaseStat() :
            ori_adv_num (0),
            fin_adv_num (0),
            latency (0),
            phase_name(NULL),
            enable_parallel(false) {}
    };

    std::vector<PhaseStat> phases;

    void clear() {
        phases.clear();
    }
};

class ParallelStrategyPluginManager {
public:
    static ParallelStrategyPluginManager& instance() {
        static ParallelStrategyPluginManager _ins;
        return _ins;
    }
    
    ~ParallelStrategyPluginManager() {}
    
    int run_one_phase_parallel(
        const StrategyDescription& , uint64_t , 
        im::remix::QueryContext*, adv_list_t&,
        ParallelStrategyPluginStats& stats);

    int register_plugin_name(const char*, ParallelStrategyPluginBase*);
    ParallelStrategyPluginBase* get_plugin_by_name(const std::string&);

private:
    int collect_one_phase_plugins(
        const StrategyDescription& , 
        std::vector<ParallelStrategyPluginRuntime>& );

    int partition_parallel_adv_list(
        const char* , adv_list_t& , uint32_t , 
        std::vector<adv_list_t>& );

    int merge_parallel_adv_list(
        adv_list_t& , std::vector<adv_list_t>& );
    
    int execute_parallel_plugins(
        uint32_t gid, 
        std::vector<ParallelStrategyPluginRuntime>& ,
        im::remix::QueryContext* q_ctx,
        std::vector<adv_list_t>& );

    static void execute_item_op_post(
        uint32_t gid, uint32_t shard_num,
        std::vector<ParallelStrategyPluginRuntime>&, 
        im::remix::QueryContext* q_ctx,
        adv_list_t& advs);

    static void execute_item_op(
        uint32_t gid, 
        ParallelStrategyPluginRuntime& runtime, 
        im::remix::QueryContext* q_ctx, 
        adv_list_t& advs);
    
    static void set_scheduler_env(
        im::remix::QueryContext* q_ctx);

    int execute_plugins(
        bool use_shared_op_prev, 
        uint32_t gid,
        std::vector<ParallelStrategyPluginRuntime>& ,
        im::remix::QueryContext* q_ctx,
        adv_list_t& adv_list);

    void get_default_plugin_params(
        const std::string& stra_name, 
        const std::string& plugin_name, 
        const PluginParams** params);

    ParallelStrategyPluginManager() {}
    ParallelStrategyPluginManager(const ParallelStrategyPluginManager&);
    ParallelStrategyPluginManager& operator=(const ParallelStrategyPluginManager&);

    std::unordered_map<std::string, ParallelStrategyPluginBase*> _plugins_map;
};

inline int ParallelStrategyPluginManager::register_plugin_name(
        const char* plugin_name, ParallelStrategyPluginBase* plugin) {
    if (_plugins_map.emplace(plugin_name, plugin).second == false) {
        CFATAL_LOG("%s has been registered already", plugin_name);
        return -1;
    }
    return 0;
}

inline ParallelStrategyPluginBase* ParallelStrategyPluginManager::get_plugin_by_name(const std::string& name) {
    auto it = _plugins_map.find(name);
    return it == _plugins_map.end() ? NULL : it->second;
}

class ParallelStrategyPluginRegister {
public:
    ParallelStrategyPluginRegister(const char* plugin_name, ParallelStrategyPluginBase* plugin) {
        ParallelStrategyPluginManager::instance().register_plugin_name(plugin_name, plugin);
    }   
};

}

#define REGISTER_PARALLEL_STRATEGY_PLUGIN(plugin_name, plugin_class)\
static ParallelStrategyPluginRegister plugin_name##_parallel_plugin_register(#plugin_name, new plugin_class);
