//  Copyright (C) 2023 Baidu.com, Inc. All Rights Reserved.
//  @file data_prepare_stra_node.h
//  @author baisichen(baisichen@baidu.com)
//  @date 2023/08/01
//  @brief
#include "data_prepare_stra_node.h"
#include "strategy_plugin_manager.h"
#include "strategy_process_module.h"
#include "smart_flow_nodes_common.h"
#include "data_prepare.h"
#include "data_manager_module.h"
#include "feedas_process_data.h"
#include "feedas_defines.h"
#include "predictor_gst.h"
#include "query_context.h"
#include "smart_flow_util.h"

namespace feed {
namespace feedas {
    void DataPrepareStraPredictorNode::process(
            void* cur_node_name,
            im::smart_flow::In<DataPrepareStraProcessBeforePredictor> before_predictor,
            im::smart_flow::Out<DataPrepareStraPredictor> m_qry) {
        //SFTaskInitializer initializer;
        im::remix::QueryContext *q_ctx = m_qry->get_q_ctx();
        
        ThreadData &td = TD(q_ctx);
        const predictor_idx_name_t& model_idx_name = *(predictor_idx_name_t *)cur_node_name;
        // 识别是哪个model
        const string &model_name = model_idx_name.model_name;
                
        int m_idx = model_idx_name.m_idx;
        CDEBUG_LOG("[sf_log] begin in %s %s ctx:%p %p %p %p", __FILE__, model_name.c_str(), q_ctx, &(TD(q_ctx)), 
                thread_data_ptr, xbox::xbox_query_context);

        //发送请求并wait返回
        if (td.strategy_predictor->send_one_model_by_name_in_sf(q_ctx, model_name, m_idx) != 0) {
            CWARNING_LOG("run send model failed, model_name:%s", model_name.c_str());
        }
                
        CDEBUG_LOG("[sf_log] end in %s %s ctx:%p %p %p %p", __FILE__, model_name.c_str(), q_ctx, &(TD(q_ctx)), thread_data_ptr, xbox::xbox_query_context);
    }

    static bool DataPrepareStraPredictorNode::skip(
            void *cur_node_name, 
            im::smart_flow::In<DataPrepareStraProcessBeforePredictor> before_predictor) {
        im::remix::QueryContext *q_ctx = before_predictor->get_q_ctx();
        StrategyProcessQueryCtx * strategy_process_q_ctx = 
        dynamic_cast<StrategyProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, StrategyProcessModule));
        if (!strategy_process_q_ctx) {
            CFATAL_LOG("strategy_process_q_ctx is null");
            return true;
        }
        const string& model_name = *(const std::string*)cur_node_name;
        ThreadData& td = TD(q_ctx);
        if (g_switches_on(elastic_framework) && td.elastic_manager.elastic_id()) {
            if (td.elastic_manager.skip_module(feedas_feed::IGNORE_ASQ)) {
                CDEBUG_LOG("[sf_log] elastic_ignore_downstream is [%lu], ignore cur predictor node, [%s]",
                        td.elastic_manager.elastic_ignore_downstream(), model_name.c_str());
                return true;
            }
        }
        return false;
    }
} // feedas
} // feed

/* vim: set expandtab ts=4 sw=4 sts=4 tw=100: */
