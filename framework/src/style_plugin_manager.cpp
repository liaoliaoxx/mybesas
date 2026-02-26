/***************************************************************************
  + * 
  + * Copyright (c) 2020 Baidu.com, Inc. All Rights Reserved
  + * 
  + **************************************************************************/
 
 
 
/**
  + * @file src/style_plugin_manager.cpp
  + * @author zhangshijing01@baidu.com
  + * @date 2020/03/03 15:34:00
  + * @brief 
  + *  
  + **/

#include "style_plugin_manager.h"
#include "data_manager_module.h"
#include "req_process_module.h"
#include "feedas_ubmonitor.h"
#include "feedas_debugpf_api.h"
#include "feedas_utils.h"
#include "feedas_defines.h"
#include "feedas_gflags.h"
#include "bsl/var/GbkJsonDeserializer.h"
#include "feedas_mri_trace.h"
#include "feedas_dict.h"

namespace feed {
namespace feedas {

char ERASE_DEEPLINK_URL_DICT[] = "erase_deeplink_url_dict";

int StylePluginManager::run_all_plugins(im::remix::QueryContext* q_ctx) {
    if (q_ctx == NULL) {
        CFATAL_LOG("query context is NULL");
        return -1;
    }

    ThreadData& td = TD(q_ctx);

    uint32_t style_stage_size = _style_plugin_conf->style_stage_desc_size();
    CDEBUG_LOG("StylePluginManager run_all_plugins stage size[%u]", style_stage_size);
    for (uint32_t stage_index = 0; stage_index < style_stage_size; stage_index++) {//遍历stage
        const StyleStageDescription* style_stage_desc = &_style_plugin_conf->style_stage_desc(stage_index);
        if (NULL == style_stage_desc) {
            return -1;
        }
        uint32_t run_level = style_stage_desc->run_level();
        //std::string stage_name = style_stage_desc->stage_name();
        CDEBUG_LOG("StylePluginManager run stage[%s] level[%u]", 
                style_stage_desc->stage_name().c_str(), run_level);

        if (STYLE_PLUGIN_ADV_LEVEL == run_level) {//adv level
            int res = run_style_stage_adv_level(q_ctx, style_stage_desc);
        } else if (STYLE_PLUGIN_PV_LEVEL == run_level) {//pv level
            int res = run_style_stage_pv_level(q_ctx, style_stage_desc);
        }
    }

    return 0;
}

bool StylePluginManager::is_need_run_adv_plugin(
        im::remix::QueryContext* q_ctx, 
        const StylePluginDescription* style_plugin_desc,
        advt_data_t& adv_data) {
    ThreadData& td = TD(q_ctx); 
    if (NULL == style_plugin_desc || q_ctx == NULL) {
        return false;
    }
    if (!is_need_run_pv_plugin(q_ctx, style_plugin_desc)) {
        return false;
    }
    if (style_plugin_desc->has_program_idea_level()) {
        uint64_t program_idea_level = style_plugin_desc->program_idea_level();
        if ((adv_data.is_program_idea || (g_switches_on(fix_style_prog_check) && adv_data.is_prog_adv))
                && program_idea_level == 2) {
            CDEBUG_LOG("StylePluginManager plugin[%s] not allow program_idea[%lu]",
                    style_plugin_desc->plugin_name().c_str(), adv_data.idea_id);
            return false;
        }
        if ((!adv_data.is_program_idea && !(g_switches_on(fix_style_prog_check) && adv_data.is_prog_adv))
                && program_idea_level == 1) {
            CDEBUG_LOG("StylePluginManager plugin[%s] not allow not_program_idea[%lu]",
                    style_plugin_desc->plugin_name().c_str(), adv_data.idea_id);
            return false;
        }

    }
    if (style_plugin_desc->has_mt_white_list()) {
        int mt_id = adv_data.mt_id;
        std::string mt_white_list = style_plugin_desc->mt_white_list();
        if (!is_src_in_config(mt_white_list, mt_id)) {
            CDEBUG_LOG("StylePluginManager plugin[%s] mt[%d] not in mt_white_list[%s]",
                    style_plugin_desc->plugin_name().c_str(), mt_id, mt_white_list.c_str());
            return false;
        }
    }
    if (style_plugin_desc->has_mt_black_list()) {
        int mt_id = adv_data.mt_id;
        std::string mt_black_list = style_plugin_desc->mt_black_list();
        if (is_src_in_config(mt_black_list, mt_id)) {
            CDEBUG_LOG("StylePluginManager plugin[%s] mt[%d] in mt_black_list[%s]",
                    style_plugin_desc->plugin_name().c_str(), mt_id, mt_black_list.c_str());
            return false;
        }
    }
    return true;
}

bool StylePluginManager::is_need_run_pv_plugin(
        im::remix::QueryContext* q_ctx, 
        const StylePluginDescription* style_plugin_desc) {
    if (NULL == style_plugin_desc || q_ctx == NULL) {
        return false;
    }
    ThreadData& td = TD(q_ctx); 
    int src_id = td.aspreq_data.src_id[0];
    std::string tu = td.aspreq_data.chargelog[0].tu; 
    if (0 == style_plugin_desc->alive()) {
        CDEBUG_LOG("StylePluginManager plugin[%s] not alive", 
                style_plugin_desc->plugin_name().c_str());
        return false;
    }
    if (style_plugin_desc->has_flow_type()) {
        uint64_t tmp_flow_type = 0;
        tmp_flow_type |= 1 << STYLE_PLUGIN_FLOW_TYPE_BES;
        if ((style_plugin_desc->flow_type() & tmp_flow_type) == 0) {
            CDEBUG_LOG("StylePluginManager plugin[%s] flow_type[%lu] and [%lu] not right", 
                    style_plugin_desc->plugin_name().c_str(), tmp_flow_type, style_plugin_desc->flow_type());
            return false;
        }
    }
    if (style_plugin_desc->enable_src_white_list() && style_plugin_desc->has_src_white_list()) {
        std::string src_white_list = style_plugin_desc->src_white_list();
        if (!is_src_in_config(src_white_list, src_id)) {
            CDEBUG_LOG("StylePluginManager plugin[%s] src[%d] not in src_white_list[%s]",
                    style_plugin_desc->plugin_name().c_str(), src_id, src_white_list.c_str());
            return false;
        }
    }
    if (style_plugin_desc->has_src_black_list()) {
        std::string src_black_list = style_plugin_desc->src_black_list();
        if (is_src_in_config(src_black_list, src_id)) {
            CDEBUG_LOG("StylePluginManager plugin[%s] src[%d] in src_black_list[%s]",
                    style_plugin_desc->plugin_name().c_str(), src_id, src_black_list.c_str());
            return false;
        }
    }
    if (style_plugin_desc->has_tu_white_list()) {
        std::string tu_white_list = style_plugin_desc->tu_white_list();
        if (!is_string_in_config(tu_white_list, tu.c_str())) {
            CDEBUG_LOG("StylePluginManager plugin[%s] tu[%s] not in tu_white_list[%s]",
                    style_plugin_desc->plugin_name().c_str(), tu.c_str(), tu_white_list.c_str());
            return false;
        }
    }
    if (style_plugin_desc->has_tu_black_list()) {
        std::string tu_black_list = style_plugin_desc->tu_black_list();
        if (is_string_in_config(tu_black_list, tu.c_str())) {
            CDEBUG_LOG("StylePluginManager plugin[%s] tu[%s] in tu_black_list[%s]",
                    style_plugin_desc->plugin_name().c_str(), tu.c_str(), tu_black_list.c_str());
            return false;
        }
    }
    return true;
}

int StylePluginManager::run_style_stage_adv_level(
        im::remix::QueryContext* q_ctx, 
        const StyleStageDescription* style_stage_desc) {
    if (q_ctx == NULL || style_stage_desc == NULL) {
        CFATAL_LOG("query context or style_stage_desc is NULL");
        return -1;
    }
    
    //策略升级，每个adv try catch一次，失败了就过滤广告
    if (g_switches_on(style_plugin_manager_upgrade)) {
        uint32_t style_strategy_desc_size = style_stage_desc->style_strategy_desc_size();
        CDEBUG_LOG("StylePluginManager run_style_stage_adv_level stage[%s] strategy size[%u]", 
                style_stage_desc->stage_name().c_str(), style_strategy_desc_size);
        
        ThreadData& td = TD(q_ctx); 
        src_res_t& src_res = td.src_adv_res;
        for (size_t src_idx = 0; src_idx < src_res.src_res_num; ++src_idx) {//遍历src
            src_adv_t& src_info = src_res.src_info[src_idx];
            adv_list_t& show_advlist = src_info.src_advlist;
            adv_list_t::iterator it = show_advlist.begin();
            for (; it != show_advlist.end();) {
                advt_data_t& adv_data = *(*it);
                //解析json，每个stage每个广告只解析这一次
                int catch_and_filter = 0; 
                try {//每条广告一个try catch，有异常过滤当前广告
                    bsl::ResourcePool* p_resource_pool = REQ_RP(q_ctx);
                    bsl::var::GBKJsonDeserializer jd(*p_resource_pool);
                    bsl::var::IVar& json_dict = jd.deserialize(adv_data.mt_json);
                    for (uint32_t strategy_index = 0; strategy_index < style_strategy_desc_size; strategy_index++) {//遍历strategy
                        const StyleStrategyDescription* style_strategy_desc = 
                            &style_stage_desc->style_strategy_desc(strategy_index);
                        if (NULL == style_strategy_desc) {
                            return -1;
                        }

                        uint32_t style_plugin_desc_size = style_strategy_desc->style_plugin_desc_size();
                        for (uint32_t plugin_index = 0; plugin_index < style_plugin_desc_size; ++plugin_index) {//遍历plugin
                            const StylePluginDescription* style_plugin_desc = 
                                &style_strategy_desc->style_plugin_desc(plugin_index);
                            if (NULL == style_plugin_desc) {
                                return -1;
                            }

                            if (!is_need_run_adv_plugin(q_ctx, style_plugin_desc, adv_data)) {//判断是否要执行plugin
                                continue;
                            }
                            CDEBUG_LOG("StylePluginManager idea[%lu] run plugin[%s]", 
                                    adv_data.idea_id, style_plugin_desc->plugin_name().c_str());
                            std::string plugin_name = style_plugin_desc->plugin_name();
                            StylePluginFunction function;
                            if (get_style_plugin_function_by_name(plugin_name, function) != 0) {//通过name获得function
                                CWARNING_LOG("get plugin function by plugin name[%s] failed",
                                        plugin_name.c_str());
                                continue;
                            }
                            const StylePluginParams* style_plugin_params = NULL;
                            if (style_plugin_desc->has_style_plugin_params()) {
                                style_plugin_params = &style_plugin_desc->style_plugin_params();
                            }

                            if (function.adv_func(q_ctx, json_dict, p_resource_pool, adv_data,
                                        style_plugin_params) != 0) {
                                CWARNING_LOG("StylePluginManager plugin[%s] exec failed", plugin_name.c_str());
                            }
                        }
                    }
                    // 兜底处理
                    post_process_json(q_ctx, json_dict, p_resource_pool, adv_data);
                    //json打包
                    bsl::AutoBuffer* p_buf = TD(q_ctx).p_auto_buf;
                    p_buf->clear();
                    bsl::var::JsonSerializer js;
                    js.set_input_encoding(bsl::var::JsonSerializer::GBK);
                    js.serialize(json_dict, *p_buf);
                    snprintf(adv_data.mt_json, sizeof(adv_data.mt_json), "%s", p_buf->c_str());
                    CDEBUG_LOG("adv[%lu] mt_id[%d] run_style_stage_adv_level stage[%s] json[%s]",
                            adv_data.idea_id, adv_data.mt_id, style_stage_desc->stage_name(), adv_data.mt_json);

                } catch (const bsl::Exception &cre) {
                    CWARNING_LOG("ideaid[%lu] bsl except msg:%s, stack:%s", adv_data.idea_id, cre.what(), cre.stack());
                    catch_and_filter = 1;
                } catch (const std::exception &cre) {
                    CWARNING_LOG("ideaid[%lu] std except msg:%s", adv_data.idea_id, cre.what());
                    catch_and_filter = 1;
                } catch (...) {
                    CWARNING_LOG("ideaid[%lu] other except", adv_data.idea_id);
                    catch_and_filter = 1;
                }

                if (catch_and_filter == 1) {//catch 到异常要过滤
                    RECORD_ADV_MONITOR(q_ctx, *it, STYLE_PLUGIN_EXCEPT_FLT_NUM, -1);
                    DEBUG_RECORD_DELETED_ADV(*it, "style_plugin_except");
                    it = show_advlist.delete_adv(it, STYLE_PLUGIN_EXCEPT_FLT_NUM);
                    continue;
                }
                
                ++it;
            }
        }
    }

    if (g_switches_on(style_plugin_manager_upgrade)) {
        return 0;
    }

    try {
        uint32_t style_strategy_desc_size = style_stage_desc->style_strategy_desc_size();
        CDEBUG_LOG("StylePluginManager run_style_stage_adv_level stage[%s] strategy size[%u]", 
                style_stage_desc->stage_name().c_str(), style_strategy_desc_size);
        
        ThreadData& td = TD(q_ctx); 
        src_res_t& src_res = td.src_adv_res;
        for (size_t src_idx = 0; src_idx < src_res.src_res_num; ++src_idx) {//遍历src
            src_adv_t& src_info = src_res.src_info[src_idx];
            adv_list_t& show_advlist = src_info.src_advlist;
            adv_list_t::iterator it = show_advlist.begin();
            for (; it != show_advlist.end(); ++it) {
                advt_data_t& adv_data = *(*it);
                //解析json，每个stage每个广告只解析这一次
                bsl::ResourcePool* p_resource_pool = REQ_RP(q_ctx);
                bsl::var::GBKJsonDeserializer jd(*p_resource_pool);
                bsl::var::IVar& json_dict = jd.deserialize(adv_data.mt_json);
                
                for (uint32_t strategy_index = 0; strategy_index < style_strategy_desc_size; strategy_index++) {//遍历strategy
                    const StyleStrategyDescription* style_strategy_desc = 
                        &style_stage_desc->style_strategy_desc(strategy_index);
                    if (NULL == style_strategy_desc) {
                        return -1;
                    }
                    uint32_t style_plugin_desc_size = style_strategy_desc->style_plugin_desc_size();
                    for (uint32_t plugin_index = 0; plugin_index < style_plugin_desc_size; ++plugin_index) {//遍历plugin
                        const StylePluginDescription* style_plugin_desc = 
                            &style_strategy_desc->style_plugin_desc(plugin_index);
                        if (NULL == style_plugin_desc) {
                            return -1;
                        }
                        if (!is_need_run_adv_plugin(q_ctx, style_plugin_desc, adv_data)) {//判断是否要执行plugin
                            continue;
                        }
                        CDEBUG_LOG("StylePluginManager idea[%lu] run plugin[%s]", 
                                adv_data.idea_id, style_plugin_desc->plugin_name().c_str());
                        std::string plugin_name = style_plugin_desc->plugin_name();
                        StylePluginFunction function;
                        if (get_style_plugin_function_by_name(plugin_name, function) != 0) {//通过name获得function
                            CWARNING_LOG("get plugin function by plugin name[%s] failed",
                                    plugin_name.c_str());
                            continue;
                        }
                        const StylePluginParams* style_plugin_params = NULL;
                        if (style_plugin_desc->has_style_plugin_params()) {
                            style_plugin_params = &style_plugin_desc->style_plugin_params();
                        }
                        if (function.adv_func(q_ctx, json_dict, p_resource_pool, adv_data, style_plugin_params) != 0) {
                            CWARNING_LOG("StylePluginManager plugin[%s] exec failed", plugin_name.c_str());
                        }
                    }
                }
                //json打包
                bsl::AutoBuffer* p_buf = TD(q_ctx).p_auto_buf;
                p_buf->clear();
                bsl::var::JsonSerializer js;
                js.set_input_encoding(bsl::var::JsonSerializer::GBK);
                js.serialize(json_dict, *p_buf);
                snprintf(adv_data.mt_json, sizeof(adv_data.mt_json), "%s", p_buf->c_str());
                CDEBUG_LOG("adv[%lu] mt_id[%d] run_style_stage_adv_level stage[%s] json[%s]",
                        adv_data.idea_id, adv_data.mt_id, style_stage_desc->stage_name(), adv_data.mt_json);
            }
        }
    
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

    return 0;
}

int StylePluginManager::run_style_stage_pv_level(
        im::remix::QueryContext* q_ctx, 
        const StyleStageDescription* style_stage_desc) {
    if (q_ctx == NULL || style_stage_desc == NULL) {
        CFATAL_LOG("query context or style_stage_desc is NULL");
        return -1;
    }
    uint32_t style_strategy_desc_size = style_stage_desc->style_strategy_desc_size();
    CDEBUG_LOG("StylePluginManager run_style_stage_pv_level stage[%s] strategy size[%u]", 
            style_stage_desc->stage_name().c_str(), style_strategy_desc_size);
    
    ThreadData& td = TD(q_ctx); 
    for (uint32_t strategy_index = 0; strategy_index < style_strategy_desc_size; strategy_index++) {//遍历strategy
        const StyleStrategyDescription* style_strategy_desc = &style_stage_desc->style_strategy_desc(strategy_index);
        if (NULL == style_strategy_desc) {
            return -1;
        }
        uint32_t style_plugin_desc_size = style_strategy_desc->style_plugin_desc_size();
        for (uint32_t plugin_index = 0; plugin_index < style_plugin_desc_size; ++plugin_index) {//遍历plugin
            const StylePluginDescription* style_plugin_desc = &style_strategy_desc->style_plugin_desc(plugin_index);
            if (NULL == style_plugin_desc) {
                return -1;
            }
            if (!is_need_run_pv_plugin(q_ctx, style_plugin_desc)) {//判断是否要执行plugin
                continue;
            }
            CDEBUG_LOG("StylePluginManager run plugin[%s]", 
                    style_plugin_desc->plugin_name().c_str());
            std::string plugin_name = style_plugin_desc->plugin_name();
            StylePluginFunction function;

            if (g_switches_on(bes_style_plugin_process_exp) && style_plugin_desc->has_plugin_name_exp()) {
                plugin_name = style_plugin_desc->plugin_name_exp();
                CDEBUG_LOG("besas: use style_plugin_desc->plugin_name_exp [%s]", plugin_name.c_str());
            }

            if (get_style_plugin_function_by_name(plugin_name, function) != 0) {//通过name获得function
                CWARNING_LOG("get plugin function by plugin name[%s] failed",
                        plugin_name.c_str());
                continue;
            }
            const StylePluginParams* style_plugin_params = NULL;
            if (style_plugin_desc->has_style_plugin_params()) {
                style_plugin_params = &style_plugin_desc->style_plugin_params();
            }
            
            if (function.pv_func(q_ctx, style_plugin_params) != 0) {
                CWARNING_LOG("StylePluginManager plugin[%s] exec failed", plugin_name.c_str());
            }
        }
    }
    return 0;
}

int StylePluginManager::register_plugin_adv_function(
        const std::string& name,
        StylePluginAdvFunction adv_func) {
    if (adv_func == NULL) {
        CFATAL_LOG("register_plugin_adv_function func is NULL");
        return -1;
    }
    StylePluginFunction function;
    function.adv_func = adv_func;

    if (_style_plugin_function_map.find(name) != _style_plugin_function_map.end()) {
        CFATAL_LOG("plugin name[%s] exist", name.c_str());
        return -1;
    }

    _style_plugin_function_map[name] = function;
    return 0;
}

int StylePluginManager::register_plugin_pv_function(
        const std::string& name,
        StylePluginPvFunction pv_func) {
    if (pv_func == NULL) {
        CFATAL_LOG("register_plugin_pv_function func is NULL");
        return -1;
    }
    StylePluginFunction function;
    function.pv_func = pv_func;

    if (_style_plugin_function_map.find(name) != _style_plugin_function_map.end()) {
        CFATAL_LOG("plugin name[%s] exist", name.c_str());
        return -1;
    }

    _style_plugin_function_map[name] = function;
    return 0;
}

int StylePluginManager::get_style_plugin_function_by_name(
        const std::string& plugin_name,
        StylePluginFunction& function) {
    if (_style_plugin_function_map.find(plugin_name) == _style_plugin_function_map.end()) {
        CWARNING_LOG("plugin[%s] not found in _style_plugin_function_map", plugin_name.c_str());
        return -1;
    }

    function = _style_plugin_function_map[plugin_name];
    return 0;
}


int StylePluginManager::post_process_json(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data) {
    
    ThreadData& td = TD(q_ctx);

    if (g_switches_on(add_customer_id_and_doc_id) && !json_dict["doc_id"].is_null()){
        //将json_dict下的doc_id转存入adv_data.doc_id
        adv_data.doc_id = json_dict["doc_id"].c_str();
    }


    // 对特定的账户，特定的调起协议，清空na_url
    if (g_switches_on(erase_deeplink_url) && !json_dict["na_url"].is_null() && json_dict["na_url"].c_str_len() > 0) {
        // 忽略长度超过15的前缀
        const static uint32_t NORMAL_PREFIX_LEN = 16;
        auto na_url = json_dict["na_url"].c_str();
        if(EraseDeeplinkUrlDict::seek(adv_data.user_id) != nullptr) {
            CDEBUG_LOG("before erase, adv[%u] na_url is [%s]", adv_data.user_id, na_url);
            auto first_colon = strchr(na_url, ':');
            if (first_colon != nullptr) {
                uint32_t offset = first_colon - na_url + 1;
                if (offset < NORMAL_PREFIX_LEN) {
                    char tmp_buf[NORMAL_PREFIX_LEN];
                    snprintf(tmp_buf, offset, "%s", na_url);
                    CDEBUG_LOG("na_url prefix[%s]", tmp_buf);
                    // 除白名单协议头外的url都置空
                    if (!is_string_in_config(PD()->global_params_conf->erase_deeplink_url_prefix(), tmp_buf)) {
                        json_dict["na_url"] = p_resource_pool->create<bsl::var::String>("");
                        CDEBUG_LOG("adv[%u] erase na_url", adv_data.user_id);
                    } else {
                        CDEBUG_LOG("adv[%u] skip erase for prefix match", adv_data.user_id);
                    }
                }
            }
            CDEBUG_LOG("after erase, adv[%u] na_url is [%s]", adv_data.user_id, json_dict["na_url"].c_str());
        }
    }

    return 0;
}

} // namespace feedas
} // namespace feed
