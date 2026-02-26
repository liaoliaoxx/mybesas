//  Copyright (C) 2023 Baidu.com, Inc. All Rights Reserved.
//  @file data_prepare_stra_node.h
//  @author baisichen(baisichen@baidu.com)
//  @date 2023/08/01
//  @brief
#include "data_prepare_stra_node.h"
#include "strategy_plugin_manager.h"
#include "smart_flow_nodes_common.h"
#include "data_manager_module.h"
#include "smart_flow_util.h"

namespace feed {
namespace feedas {
    void DataPrepareStraMidPluginNode::process(
            im::smart_flow::In<DataPrepareStraProcessBeforePredictor> before_predictor, 
            im::smart_flow::Out<DataPrepareStraMidPlugin> m_qry) {
        // SFTaskInitializer sf_taskInitializer;
        im::remix::QueryContext *q_ctx = m_qry->get_q_ctx();
        const StrategyDescription *stra_desc = m_qry->get_data_prepare_stra_desc();
        CDEBUG_LOG("[sf_log] begin in %s ctx:%p %p %p %p", __FILE__, q_ctx, &(TD(q_ctx)), 
                thread_data_ptr, xbox::xbox_query_context);

        StrategyPluginManager* plugin_manager = StrategyPluginManager::instance();
        if (plugin_manager->run_plugins_in_sf_by_stra_desc(q_ctx, stra_desc, DATA_PREPARE_STRA_MID_PLUGIN_NODE)) {
            CWARNING_LOG("run pre plugins failed");
        }
        CDEBUG_LOG("[sf_log] end in %s ctx:%p %p %p %p", __FILE__, q_ctx, &(TD(q_ctx)), 
                thread_data_ptr, xbox::xbox_query_context);
    }
} // feedas
} // feed

/* vim: set expandtab ts=4 sw=4 sts=4 tw=100: */
