//  Copyright (C) 2023 Baidu.com, Inc. All Rights Reserved.
//  @file data_prepare_stra_node.h
//  @author baisichen(baisichen@baidu.com)
//  @date 2023/08/01
//  @brief
#include "data_prepare_stra_node.h"
#include "data_prepare.h"
#include "data_manager_module.h"
#include "feedas_defines.h"
#include "predictor_gst.h"
#include "smart_flow_nodes_common.h"
#include "strategy_plugin_manager.h"
#include "smart_flow_util.h"

namespace feed {
namespace feedas {
    void DataPrepareStraProcessBeforePredictorNode::process(
            im::smart_flow::Out<DataPrepareStraProcessBeforePredictor> m_qry) {

        //SFTaskInitializer initializer;
        im::remix::QueryContext *q_ctx = m_qry->get_q_ctx();

        CDEBUG_LOG("[sf_log] begin in %s ctx:%p %p %p %p", __FILE__, q_ctx, &(TD(q_ctx)), 
                thread_data_ptr, xbox::xbox_query_context);
        //处理并行Q请求之前的逻辑
        // Calc video adv num before asq 
        add_video_notice_log_asq(q_ctx);
        
        ThreadData &td = TD(q_ctx);
        if (td.strategy_predictor->prepare_data_before_predictor_node_sf(q_ctx)!=0) {
            CWARNING_LOG("set_model_req_status failed");
        }
        td.strategy_predictor->start_predictor_time();
        CDEBUG_LOG("[sf_log] end in %s ctx:%p %p %p %p", __FILE__, q_ctx, &(TD(q_ctx)), 
                thread_data_ptr, xbox::xbox_query_context);
    }
} // feedas
} // feed

/* vim: set expandtab ts=4 sw=4 sts=4 tw=100: */
