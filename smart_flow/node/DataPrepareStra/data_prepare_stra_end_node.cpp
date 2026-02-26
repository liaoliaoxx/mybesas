//  Copyright (C) 2023 Baidu.com, Inc. All Rights Reserved.
//  @file data_prepare_stra_node.h
//  @author baisichen(baisichen@baidu.com)
//  @date 2023/08/01
//  @brief
#include "data_prepare_stra_node.h"
#include "strategy_plugin_manager.h"
#include "smart_flow_nodes_common.h"
#include "strategy_process_module.h"
#include "feedas_defines.h"
#include "smart_flow_util.h"

namespace feed {
namespace feedas {
    void DataPrepareStraEndNode::process(
            im::smart_flow::In<DataPrepareStraPredictor> predictor_qry,
            im::smart_flow::Out<DataPrepareStraEnd> m_qry) {
        //SFTaskInitializer initializer;
        CDEBUG_LOG("[sf_log] in DataPrepareStraEndNode process, "
                         "pthread:%lu, bthread:%lu \n",
                         pthread_self(), bthread_self());
        im::remix::QueryContext *q_ctx = m_qry->get_q_ctx();
        StrategyProcessQueryCtx * strategy_process_q_ctx = 
        dynamic_cast<StrategyProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, StrategyProcessModule));

        //ÉèÖÃµÄ´úÂë
        auto *p = strategy_process_q_ctx->sf_data_prepare_result_promise().get();
        if (p == nullptr) {
            CFATAL_LOG("_result_promise is nullptr");
            return;
        }
        p->set_value();
        CDEBUG_LOG("[sf_log] data_prepare graph set value suc, cpu_time[%lu]",
                base::cpuwide_time_us());
        CDEBUG_LOG("[sf_log] DataPrepareStraEndNode set value suc, cpu_time[%lu]",
                base::cpuwide_time_us());
    }
} // feedas
} // feed

/* vim: set expandtab ts=4 sw=4 sts=4 tw=100: */