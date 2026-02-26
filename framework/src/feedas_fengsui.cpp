/***************************************************************************
 *
 * Copyright (c) 2018 Baidu.com, Inc. All Rights Reserved
 *
 **************************************************************************/


/**
 * @file include/feedas_fengsui.cpp
 * @author hewu(com@baidu.com)
 * @date 2018-01-03 13:41:20
 * @brief 烽燧日志打印
 *
 **/

#include "fengsui_log.h"
#include "feedas_user_xbox_center_module.h"
#include "feedas_fengsui.h"
#include "asp_display.pb.h"
#include "predictor_gst.h"
#include "feedas_gflags.h"
#include "data_manager_module.h"
#include "response_process_module.h"
#include "req_process_module.h"
#include "upin_process_module.h"
#include "kaiwu_process_module.h"
#include "litekaiwu_process_module.h"
#include "ums_process_module.h"
#include "adrest_xbox_module.h"
#include "adrest_process_module.h"
#include "feedproxy_process_module.h"
#include "strategy_process_module.h"
#include "post_process_module.h"
#include "user_embedding_process_module.h"
#include "uas_process_module.h"
#include "remix_pub.h"
#include "usercenter_process_module.h"
#include "redis_process_module.h"
#include "xboxcenter_process_module.h"
#include "intentservice_process_module.h"
#include "litesearch_redis_process_module.h"

namespace feed {
namespace feedas {

int collect_fengsui_info_after_process(im::remix::Environment *env,
        im::remix::QueryContext *q_ctx) {
    CHECK_WARNING_RETURN(env != NULL && q_ctx != NULL);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;

    ThreadData& td = TD(q_ctx);
    if (FLAGS_fengsui_func_time && g_switches_on(fengsui_func_time)) {
        return -1;
    }

    if (FLAGS_detail_time && FLAGS_post_processing) {

        //记录feedas response_module 的后处理post_processing耗时
        ResponseProcessQueryCtx* response_ctx =  
            dynamic_cast<ResponseProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, ResponseProcessModule));
        if (response_ctx) {
            response_ctx->_post_processing_time.end();
        }
    }
    return 0;
}

} // namespace feedas
} // namespace feed


