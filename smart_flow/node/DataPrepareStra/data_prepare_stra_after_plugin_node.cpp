//  Copyright (C) 2023 Baidu.com, Inc. All Rights Reserved.
//  @file data_prepare_stra_node.h
//  @author baisichen(baisichen@baidu.com)
//  @date 2023/08/01
//  @brief
#include "data_prepare_stra_node.h"
#include "strategy_plugin_manager.h"
#include "smart_flow_nodes_common.h"
#include "data_manager_module.h"

namespace feed {
namespace feedas {
    void DataPrepareStraAfterPluginNode::process(
            im::smart_flow::In<DataPrepareStraPredictorHandleResp> predictor_handle_resp_qry, 
            im::smart_flow::Out<DataPrepareStraAfterPlugin> m_qry) {
        im::remix::QueryContext *q_ctx = m_qry->get_q_ctx();
        const StrategyDescription *stra_desc = m_qry->get_data_prepare_stra_desc();
        CDEBUG_LOG("[sf_log] begin in %s ctx:%p %p %p %p", __FILE__, q_ctx, &(TD(q_ctx)), 
                thread_data_ptr, xbox::xbox_query_context);

        StrategyPluginManager* plugin_manager = StrategyPluginManager::instance();
        if (plugin_manager->run_plugins_in_sf_by_stra_desc(q_ctx, stra_desc, DATA_PREPARE_STRA_AFTER_PLUGIN_NODE)) {
            CWARNING_LOG("[sf_log] run after plugins failed");
        }

        //最后一个node设置promise
        StrategyProcessQueryCtx * strategy_process_q_ctx = dynamic_cast<StrategyProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, StrategyProcessModule));
        auto *p = strategy_process_q_ctx->sf_data_prepare_result_promise().get();
        if (p == nullptr) {
            CFATAL_LOG("_result_promise is nullptr");
            return;
        }
        p->set_value();

        CDEBUG_LOG("[sf_log] end in %s ctx:%p %p %p %p", __FILE__, q_ctx, &(TD(q_ctx)), thread_data_ptr, xbox::xbox_query_context);
    }
} // feedas
} // feed

/* vim: set expandtab ts=4 sw=4 sts=4 tw=100: */
