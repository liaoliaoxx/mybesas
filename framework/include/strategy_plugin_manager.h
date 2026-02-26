#ifndef APP_ECOM_FEED_FEEDAS_STRATEGY_PLUGIN_MANAGER_H
#define APP_ECOM_FEED_FEEDAS_STRATEGY_PLUGIN_MANAGER_H

#include "strategy_plugin_conf.yacl.h"
#include "strategy_plugin_params_conf.yacl.h"
#include "strategy_plugin_dict.pb.h"
#include "product_common_plugin_dict.pb.h"
#include "feedas_adv_data.h"
#include "minbid_whitelist.pb.h"

namespace feed {
namespace feedas {

#define DECLARE_PLUGIN_FUNCTION(plugin_name) \
    int plugin_name(\
            im::remix::QueryContext* q_ctx, \
            uint64_t gid, \
            const PluginParams* params, \
            adv_list_t* adv_list, \
            void* extra_params, \
            int run_level = DFT_LEVEL);

#define REGISTER_PLUGIN_FUNCTION(plugin_name) \
    static StrategyPluginRegister plugin_name##_register(#plugin_name, plugin_name);

#define DECLARE_SET_STATUS_FUNCTION(plugin_name) \
    int plugin_name(\
            im::remix::QueryContext* q_ctx, \
            const PluginParams* params, \
            iterator& iter);

#define DECLARE_SET_PV_STATUS_FUNCTION(plugin_name) \
    int plugin_name(\
            im::remix::QueryContext* q_ctx, \
            const PluginParams* params);

#define DECLARE_SET_ADV_STATUS_FUNCTION(plugin_name) \
    int plugin_name(\
            im::remix::QueryContext* q_ctx, \
            const PluginParams* params, \
            adv_list_t* advlist);

#define DECLARE_SET_ADV_RANK_STATUS_FUNCTION(plugin_name) \
    int plugin_name(\
            im::remix::QueryContext* q_ctx, \
            const PluginParams* params, \
            iterator& iter, \
            uint32_t rank);

#define DECLARE_DO_ADV_FILTER_FUNCTION(plugin_name) \
    int plugin_name(\
            im::remix::QueryContext* q_ctx, \
            const PluginParams* params, \
            adv_list_t* adv_list, \
            iterator& iter);

static const int DFT_LEVEL = 0; //默认值,无任何含义
static const int GID_LEVEL = 1; //运行在gid级别
static const int SRC_LEVEL = 2; //运行在多广告位队列级别

static const int KEEP_OLD_ORDER = 0;
static const int PIC_TEXT_IN_FRONT = 1;
static const int VIDEO_IN_FRONT = 2;

enum run_type{
    ALL_RUN = 0,
    PIC_TEXT_RUN = 1,
    VIDEO_RUN = 2
};

typedef int (*PluginFunctionPtr)(
        im::remix::QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* reserve,/*reserve参数保留,可用来传递额外的输入输出参数*/
        int run_level/*标记插件运行的层级*/);

typedef void *(*PluginInParamsFunctionPtr)(void);
typedef void *(*PluginOutParamsFunctionPtr)(void *);

uint32_t get_src_by_run_level(im::remix::QueryContext* q_ctx, 
        const uint64_t& gid, const int& run_level);

struct PluginFunction {
    PluginFunctionPtr func;
    PluginInParamsFunctionPtr in_params_func;
    PluginOutParamsFunctionPtr out_params_func;
    PluginFunction() : func(NULL), in_params_func(NULL), out_params_func(NULL) {};
};

typedef std::map<std::string, PluginFunction> PluginFunctionMap;

class StrategyPluginManager {
public:
    ~StrategyPluginManager() {};

    static StrategyPluginManager* instance() {
        static StrategyPluginManager _s_instance; //lixingdong add this line
        return &_s_instance;
    }

    yacl::YaclConfPtr<StrategyPluginConf>& strategy_plugin_conf() {
        return _strategy_plugin_conf;
    }
    
    yacl::YaclConfPtr<StrategyPluginParamsConf>& strategy_plugin_params_conf() {
        return _strategy_plugin_params_conf;
    }

    int run_global_plugins(im::remix::QueryContext* q_ctx, adv_list_t& adv_list);

    int run_all_plugins(im::remix::QueryContext* q_ctx,
            uint64_t gid, adv_list_t& adv_list);

    int run_src_plugins(im::remix::QueryContext* q_ctx,
            uint64_t src_id, adv_list_t& adv_list);
    int run_parent_src_plugins(im::remix::QueryContext* q_ctx,
        uint64_t src_id, uint64_t child_src_id, adv_list_t& adv_list);

    int register_plugin_function(
            const std::string& name,
            PluginFunctionPtr func,
            PluginInParamsFunctionPtr in_params_func = NULL,
            PluginOutParamsFunctionPtr out_params_func = NULL
            );

    const GidConf* get_single_gid_conf(uint64_t gid);
    
    int run_data_prepare_sf_graph(im::remix::QueryContext* q_ctx, 
            adv_list_t& adv_list, StrategyDescription* stra_desc);
    int run_plugins_in_sf_by_stra_desc(im::remix::QueryContext *q_ctx, 
            const StrategyDescription *stra_desc, int cur_exec_nodeid);
private:
    int get_plugin_function_by_plugin_name(
            const std::string& plugin_name, PluginFunction& function);
    void get_default_plugin_params(const std::string& stra_name, 
            const std::string& plugin_name, PluginParams& params);
    void get_default_src_plugin_params(const std::string& stra_name, 
            const std::string& plugin_name, PluginParams& params);
    const SrcidConf* get_single_src_id_conf(uint64_t gid);
    int get_plugin_params_from_conf(
        im::remix::QueryContext* q_ctx,
        const std::string& plugin_name,
        PluginParams& params, int run_level, uint64_t gid);
    const PluginDesc* get_plugin_params_conf(const std::string& plugin_name);
    void get_parent_plugin_desc(const uint32_t src_id, const std::string& stra_name,
        const std::string& plugin_name, PluginDescription& parent_plugin_desc);

private:
    StrategyPluginManager() {};

    PluginFunctionMap _plugin_function_map;
    yacl::YaclConfPtr<StrategyPluginConf> _strategy_plugin_conf;
    yacl::YaclConfPtr<StrategyPluginParamsConf> _strategy_plugin_params_conf;
};

class StrategyPluginRegister {
public:
    StrategyPluginRegister(const std::string& plugin_name, PluginFunctionPtr func) {
        StrategyPluginManager::instance()->register_plugin_function(plugin_name, func);
    };
};

class StrategyPluginDictManager {
public:
    ~StrategyPluginDictManager() {};
    static StrategyPluginDictManager* instance() {
        return &_s_instance;
    };


private:
    StrategyPluginDictManager() {};
    static StrategyPluginDictManager _s_instance;

};

//#undef DECLARE_DICT_ITEM
} // feedas
} // feed

#endif
