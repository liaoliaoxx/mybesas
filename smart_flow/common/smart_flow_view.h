//  Copyright (C) 2023 Baidu.com, Inc. All Rights Reserved.
//  @file smart_flow_view.h
//  @author panzeshi(panzeshi@baidu.com)
//  @date 2023/07/26
//  @brief

#pragma once

#include <smart_flow.h>

#include "base_message.h" // QueryContextMsg

namespace feed {
namespace feedas {

DECL_SF_VIEW(DataPrepareStraMidPlugin, QueryContextMsg) {
    const im::remix::QueryContext* get_q_ctx() const {
        return this->_msg->get_q_ctx();
    }

    im::remix::QueryContext* get_q_ctx() {
        return this->_msg->get_q_ctx();
    }

    void set_q_ctx(im::remix::QueryContext* ctx) {
        this->_msg->set_q_ctx(ctx);
    }

    const StrategyDescription* get_data_prepare_stra_desc() const {
        return this->_msg->get_data_prepare_stra_desc();
    }
};

DECL_SF_VIEW(DataPrepareStraProcessBeforePredictor, QueryContextMsg) {
    const im::remix::QueryContext* get_q_ctx() const {
        return this->_msg->get_q_ctx();
    }

    im::remix::QueryContext* get_q_ctx() {
        return this->_msg->get_q_ctx();
    }

    void set_q_ctx(im::remix::QueryContext* ctx) {
        this->_msg->set_q_ctx(ctx);
    }

    const StrategyDescription* get_data_prepare_stra_desc() const {
        return this->_msg->get_data_prepare_stra_desc();
    }
};

DECL_SF_VIEW(DataPrepareStraPredictor, QueryContextMsg) {
    SMART_FLOW_SAFE_MARKER;
    const im::remix::QueryContext* get_q_ctx() const {
        return this->_msg->get_q_ctx();
    }

    im::remix::QueryContext* get_q_ctx() {
        return this->_msg->get_q_ctx();
    }

    void set_q_ctx(im::remix::QueryContext* ctx) {
        this->_msg->set_q_ctx(ctx);
    }

    const StrategyDescription* get_data_prepare_stra_desc() const {
        return this->_msg->get_data_prepare_stra_desc();
    }
};

DECL_SF_VIEW(DataPrepareStraPredictorHandleResp, QueryContextMsg) {
    const im::remix::QueryContext* get_q_ctx() const {
        return this->_msg->get_q_ctx();
    }

    im::remix::QueryContext* get_q_ctx() {
        return this->_msg->get_q_ctx();
    }

    void set_q_ctx(im::remix::QueryContext* ctx) {
        this->_msg->set_q_ctx(ctx);
    }

    const StrategyDescription* get_data_prepare_stra_desc() const {
        return this->_msg->get_data_prepare_stra_desc();
    }
};

DECL_SF_VIEW(DataPrepareStraAfterPlugin, QueryContextMsg) {
    const im::remix::QueryContext* get_q_ctx() const {
        return this->_msg->get_q_ctx();
    }

    im::remix::QueryContext* get_q_ctx() {
        return this->_msg->get_q_ctx();
    }

    void set_q_ctx(im::remix::QueryContext* ctx) {
        this->_msg->set_q_ctx(ctx);
    }

    const StrategyDescription* get_data_prepare_stra_desc() const {
        return this->_msg->get_data_prepare_stra_desc();
    }
};

DECL_SF_VIEW(DataPrepareStraEnd, QueryContextMsg) {
    im::remix::QueryContext* get_q_ctx() {
        return this->_msg->get_q_ctx();
    }

    void set_q_ctx(im::remix::QueryContext* ctx) {
        this->_msg->set_q_ctx(ctx);
    }
};

DECL_SF_VIEW(QryView, QueryContextMsg) {
    im::remix::QueryContext* get_q_ctx() {
        return this->_msg->get_q_ctx();
    }

    void set_q_ctx(im::remix::QueryContext* ctx) {
        this->_msg->set_q_ctx(ctx);
    }
};

} // feedas
} // feed
/* vim: set expandtab ts=4 sw=4 sts=4 tw=100: */
