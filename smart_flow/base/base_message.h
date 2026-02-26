//  Copyright (C) 2023 Baidu.com, Inc. All Rights Reserved.
//  @file base_message.h
//  @author panzeshi(panzeshi@baidu.com)
//  @date 2023/07/26
//  @brief

#pragma once

#include <smart_flow.h>
#include "query_context.h"
#include "strategy_plugin_conf.yacl.h"
#include "strategy_plugin_params_conf.yacl.h"

namespace feed {
namespace feedas {

DECL_SF_MESSAGE(QueryContextMsg) {
public:
    void clear() {
        // important for use
        // Important!!!!
        im::smart_flow::MessageBase::reset();

        q_ctx = nullptr;
        data_prepare_stra_desc = nullptr;
    }

    void set_q_ctx(im::remix::QueryContext* ctx) {
        q_ctx = ctx;
    }

    const im::remix::QueryContext* get_q_ctx() const {
        return q_ctx;
    }

    im::remix::QueryContext* get_q_ctx() {
        return q_ctx;
    }

    const StrategyDescription* get_data_prepare_stra_desc() const {
        return data_prepare_stra_desc;
    }

    void set_data_prepare_stra_desc(StrategyDescription* stra_desc) {
        data_prepare_stra_desc = stra_desc;
    }

private:
    im::remix::QueryContext* q_ctx = nullptr;
    StrategyDescription* data_prepare_stra_desc = nullptr;
};

DECL_SF_MESSAGE(AdMsg) {
};

} // feedas
} // feed

/* vim: set expandtab ts=4 sw=4 sts=4 tw=100: */
