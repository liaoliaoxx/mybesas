//  Copyright (C) 2024 Baidu.com, Inc. All Rights Reserved.
//  @file smart_flow_defines.h
//  @author zhiyicheng(zhiyicheng@baidu.com)
//  @date 2024/03/19
//  @brief

#pragma once

#include "feedas_defines.h"

namespace feed {
namespace feedas {

// 以后用is_node_ignored 判断是否ignore某个node

#define NODE_SKIP(module_name, module_ctx, q_ctx)                                           \
    module_name* module = GET_MODULE(module_name);                                          \
    CHECK_STAT_FATAL(module != nullptr, true, #module_name " ptr is null");                 \
    im::remix::Environment* env = im::remix::Environment::get_instance();                   \
    CHECK_STAT_FATAL(env != nullptr && q_ctx != nullptr, true, "env or q_ctx nullptr");     \
    auto* curr_ctx = dynamic_cast<module_ctx*>(GET_MODULE_CONTEXT(q_ctx, module_name));     \
    CHECK_STAT_FATAL(curr_ctx != nullptr, true, #module_ctx " ptr is null");                \
    if (curr_ctx->is_node_ignored() == -1) {                                                \
        curr_ctx->set_is_node_ignored(module->should_ignore(env, q_ctx));                   \
    }                                                                                       \
    return curr_ctx->is_node_ignored();    

}  // namespace feedas
}  // namespace feed