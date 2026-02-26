/*
 * Copyright (c) 2020 Baidu.com, Inc. All Rights Reserved
 * 
 * @file auto_ut_env_mgr.cpp
 * @author wangdongdong06
 * @date 2021/01/28/ 18:27:54
 * @brief 
 *
*/
#include "auto_ut_common.h"
#include "module_mgr.h"
#include "modules_topo.h"
#include "query_context.h"
#include "remix_gflags.h"
#include "remix_reloader.h"
#include "remix_searcher.h"
#include "im_log_lib.h"

using namespace feed::feedas;

int ut_remix_init(im::remix::Environment *env) {
    if (env == nullptr) {
        std::cout << "[GlobalEnvironment::SetUp] fail to get remix_env" << std::endl;
        return -1;
    }

    char *conf_name = "./conf/feedas.conf";
    snprintf(env->_remix_conf_file, 256, "%s", conf_name);
    if (IM_OPEN_COMLOG("./", env->_remix_conf_file) < 0) {
        WRITE_LOG(UL_LOG_FATAL, "im-log-lib opencomlog failed conf %s.", env->_remix_conf_file);
        return -1;
    }

    TRACE_FUN_RET(env->init_conf())
    TRACE_FUN_RET(env->init_pending_pool())
    TRACE_FUN_RET(env->init_ioc_containter())
    TRACE_FUN_RET(env->init_modules())
    TRACE_FUN_RET(env->init_yacl())
    TRACE_FUN_RET(env->init_xbuiltin())
    TRACE_FUN_RET(im::remix::RemixSearcher::init())
    return 0;
}

void ut_remix_unit() {
    im::remix::remix_uninit();
}


