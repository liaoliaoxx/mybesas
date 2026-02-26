/***************************************************************************
 *
 * Copyright (c) 2018 Baidu.com, Inc. All Rights Reserved
 *
 **************************************************************************/


/**
 * @file include/feedas_fengsui.h
 * @author hewu(com@baidu.com)
 * @date 2018-01-03 13:41:20
 * @brief ∑ÈÏ›»’÷æ¥Ú”°
 *
 **/

#ifndef APP_ECOM_FEED_FEEDAS_FRAMEWORK_FEEDAS_FENGSUI_H
#define APP_ECOM_FEED_FEEDAS_FRAMEWORK_FEEDAS_FENGSUI_H

#include "fengsui_log.h"
#include "feedas_gflags.h"
#include "remix_pub.h"
#include "feedas_defines.h"
#include "feedas_process_data.h"
#include "feedas_thread_data.h"
#include "remix_transport.h"

namespace feed {
namespace feedas {

int collect_fengsui_info_after_process(im::remix::Environment *env,
        im::remix::QueryContext *q_ctx);

} // namespace feedas
} // namespace feed

#endif // APP_ECOM_FEED_FEEDAS_FRAMEWORK_FEEDAS_FENGSUI_H

/* vim: set ts=4 sw=4 sts=4 tw=100 et: */
