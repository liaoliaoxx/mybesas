/***************************************************************************
 * 
 * Copyright (c) 2017 Baidu.com, Inc. All Rights Reserved
 * 
 **************************************************************************/

/**
 * @file gbdt_model.h
 * @author wanlunjun(com@baidu.com)
 * @date 2017/07/26 16:24:00
 * @brief 
 *  
 **/

#ifndef APP_ECOM_FEED_FEEDAS_STRATEGY_BUDGET_CONTROL_H
#define APP_ECOM_FEED_FEEDAS_STRATEGY_BUDGET_CONTROL_H

#include "remix_pub.h"
#include "feedas_process_data.h"
#include "feedas_adv_data.h"
#include "strategy_plugin_conf.yacl.h"
#include "strategy_plugin_dict.pb.h"
#include "strategy_plugin_manager.h"


namespace feed {
namespace feedas {

typedef adv_list_t::iterator iterator;

DECLARE_PLUGIN_FUNCTION(over_charge_control)
DECLARE_PLUGIN_FUNCTION(bes_near_line_cal)

bool game_mid_page_charge_control(advt_data_t * adv, 
        im::remix::QueryContext *q_ctx,
        const PluginParams* params);

int speed_model_fea_extract(
        float * fea_buf, 
        float * pv_buf,
        uint32_t fea_num,
        uint32_t pv_num,
        advt_data_t * adv);

int get_charge_speed_by_model(advt_data_t * adv);
double speed_regularize(double ori_speed);
void execute_budget_pacing_v1(
        im::remix::QueryContext* q_ctx,
        adv_list_t* advlist,
        const PluginParams* params,
        uint32_t src_id);
void over_charge_control_strategy(
        im::remix::QueryContext* q_ctx,
        adv_list_t* advlist,
        const PluginParams* params,
        uint32_t src_id);

} // namespace feedas
} // namespace feed

#endif // APP_ECOM_FEED_FEEDAS_BUDGET_CONTROL_H
