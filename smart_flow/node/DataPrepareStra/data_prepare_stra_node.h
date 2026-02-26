//  Copyright (C) 2023 Baidu.com, Inc. All Rights Reserved.
//  @file data_prepare_stra_node.h
//  @author panzeshi(panzeshi@baidu.com)
//  @date 2023/07/26
//  @brief

#pragma once

#include <com_log.h>
#include <smart_flow.h>

#include "base_message.h"
#include "smart_flow_view.h"
#include "feedas_defines.h"
#include "feedas_gflags.h"

namespace feed {
namespace feedas {

struct DataPrepareStraProcessBeforePredictorNode {
    static void process(
            im::smart_flow::Out<DataPrepareStraProcessBeforePredictor> m_qry);
};

struct DataPrepareStraMidPluginNode {
    static void process(
        im::smart_flow::In<DataPrepareStraProcessBeforePredictor> before_predictor,
        im::smart_flow::Out<DataPrepareStraMidPlugin> m_qry);
};

struct DataPrepareStraPredictorNode {
    static void process(
            void *cur_node_name, 
            im::smart_flow::In<DataPrepareStraProcessBeforePredictor> before_predictor, 
            im::smart_flow::Out<DataPrepareStraPredictor> m_qry);
    static bool skip(
            void *cur_node_name, 
            im::smart_flow::In<DataPrepareStraProcessBeforePredictor> before_predictor);
};

struct DataPrepareStraPredictorHandleRespNode {
    static void process(
            im::smart_flow::In<DataPrepareStraPredictor> predictor_qry,
            im::smart_flow::In<DataPrepareStraMidPlugin> mid_plugin_qry,
            im::smart_flow::Out<DataPrepareStraPredictorHandleResp> m_qry);
};

struct DataPrepareStraAfterPluginNode {
    static void process(
            im::smart_flow::In<DataPrepareStraPredictorHandleResp> predictor_handle_resp_qry, 
            im::smart_flow::Out<DataPrepareStraAfterPlugin> m_qry);
};

struct DataPrepareStraEndNode {
    static void process(
            im::smart_flow::In<DataPrepareStraPredictor> predictor_qry,
            im::smart_flow::Out<DataPrepareStraEnd> m_qry);
};

} // feedas
} // feed

/* vim: set expandtab ts=4 sw=4 sts=4 tw=100: */
