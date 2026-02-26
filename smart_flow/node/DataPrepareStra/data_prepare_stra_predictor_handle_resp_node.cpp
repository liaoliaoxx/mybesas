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

namespace feed {
namespace feedas {
    void DataPrepareStraPredictorHandleRespNode::process(
            im::smart_flow::In<DataPrepareStraPredictor> predictor_qry,
            im::smart_flow::In<DataPrepareStraMidPlugin> mid_plugin_qry,
            im::smart_flow::Out<DataPrepareStraPredictorHandleResp> m_qry) {
        im::remix::QueryContext *q_ctx = m_qry->get_q_ctx();

        ThreadData &td = TD(q_ctx);
        CDEBUG_LOG("[sf_log] begin in %s ctx:%p %p %p %p", __FILE__, q_ctx, &(TD(q_ctx)), 
                thread_data_ptr, xbox::xbox_query_context);
        
        //这里面需要判断发送请求了的才会处理返回结果
        if (td.strategy_predictor->handle_response_all_model_sf(q_ctx) != 0) {
            CWARNING_LOG("[sf_log] handle all model response failed");
        } 
        td.strategy_predictor->end_predictor_time();
        CDEBUG_LOG("[sf_log] end in %s ctx:%p %p %p %p", __FILE__, q_ctx, &(TD(q_ctx)), thread_data_ptr, xbox::xbox_query_context);
    }
} // feedas
} // feed

/* vim: set expandtab ts=4 sw=4 sts=4 tw=100: */
