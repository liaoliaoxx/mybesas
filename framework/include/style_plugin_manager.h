/***************************************************************************
 * 
 * Copyright (c) 2020 Baidu.com, Inc. All Rights Reserved
 * 
 **************************************************************************/
/**
 * @file include/style_plugin_manager.h
 * @author zhangshijing01@baidu.com
 * @date 2020/03/03 14:55:00
 * @brief 
 *  
 **/

#ifndef APP_ECOM_FEED_FEEDAS_STYLE_PLUGIN_MANAGER_H
#define APP_ECOM_FEED_FEEDAS_STYLE_PLUGIN_MANAGER_H

#include "style_plugin_conf.yacl.h"
#include "style_plugin_dict.pb.h"
#include "feedas_adv_data.h"

namespace feed {
namespace feedas {

static const int STYLE_PLUGIN_ADV_LEVEL = 0; //adv级别的stage level
static const int STYLE_PLUGIN_PV_LEVEL = 1; //pv级别的stage level
static const int STYLE_PLUGIN_FLOW_TYPE_BES = 1;//flow_type is bes

#define DECLARE_STYLE_PLUGIN_ADV_FUNCTION(plugin_name) \
    int plugin_name(\
            im::remix::QueryContext* q_ctx, \
            bsl::var::IVar& json_dict, \
            bsl::ResourcePool* p_resource_pool, \
            advt_data_t& adv_data, \
            const StylePluginParams* params);

#define DECLARE_STYLE_PLUGIN_PV_FUNCTION(plugin_name) \
    int plugin_name(\
            im::remix::QueryContext* q_ctx, \
            const StylePluginParams* params);

#define REGISTER_STYLE_PLUGIN_FUNCTION(plugin_name) \
    static StylePluginRegister plugin_name##_register(#plugin_name, plugin_name);

typedef int (*StylePluginAdvFunction)(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params);

typedef int (*StylePluginPvFunction)(
        im::remix::QueryContext* q_ctx,
        const StylePluginParams* params);

struct StylePluginFunction {
    StylePluginAdvFunction adv_func;
    StylePluginPvFunction pv_func;
    StylePluginFunction() : adv_func(NULL), pv_func(NULL) {};
};

typedef std::map<std::string, StylePluginFunction> StylePluginFunctionMap;

class StylePluginManager {
public:
    ~StylePluginManager() {};

    static StylePluginManager* instance() {
        static StylePluginManager _s_instance;
        return &_s_instance;
    }

    yacl::YaclConfPtr<StylePluginConf>& style_plugin_conf() {
        return _style_plugin_conf;
    }
    
    int run_all_plugins(im::remix::QueryContext* q_ctx);

    int register_plugin_adv_function(
            const std::string& name,
            StylePluginAdvFunction adv_func);
    
    int register_plugin_pv_function(
            const std::string& name,
            StylePluginPvFunction pv_func);

private:
    bool is_need_run_adv_plugin(
            im::remix::QueryContext* q_ctx,
            const StylePluginDescription* style_plugin_desc,
            advt_data_t& adv_data);

    bool is_need_run_pv_plugin(
            im::remix::QueryContext* q_ctx, 
            const StylePluginDescription* style_plugin_desc);

    int run_style_stage_adv_level(
            im::remix::QueryContext* q_ctx, 
            const StyleStageDescription* style_stage_desc);
    
    int run_style_stage_pv_level(
            im::remix::QueryContext* q_ctx, 
            const StyleStageDescription* style_stage_desc);

    int get_style_plugin_function_by_name(
            const std::string& plugin_name,
            StylePluginFunction& function);

    int post_process_json(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data);

private:
    StylePluginManager() {};
    StylePluginFunctionMap _style_plugin_function_map;
    yacl::YaclConfPtr<StylePluginConf> _style_plugin_conf;
};

class StylePluginRegister {
public:
    StylePluginRegister(const std::string& plugin_name, StylePluginAdvFunction func) {
        StylePluginManager::instance()->register_plugin_adv_function(plugin_name, func);
    };
    StylePluginRegister(const std::string& plugin_name, StylePluginPvFunction func) {
        StylePluginManager::instance()->register_plugin_pv_function(plugin_name, func);
    };
};

} // feedas
} // feed

#endif
