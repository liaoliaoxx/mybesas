/*
 * Copyright (c) 2020 Baidu.com, Inc. All Rights Reserved
 * 
 * @file auto_ut_common.cpp
 * @author wangdongdong06
 * @date 2021/01/28/ 18:27:54
 * @brief 
 *
*/
#include "auto_ut_common.h"
#include "req_process_module.h"
using namespace feed::feedas;

// 获取resource_pool指针
bsl::ResourcePool* ut_get_resourcepoll_ptr() {
    im::remix::QueryContext * q_ctx = ut_get_query_context_ptr();
    auto req_ctx = dynamic_cast<feed::feedas::ReqProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx,
                                ReqProcessModule));
    return req_ctx->get_p_resource_pool();
}

// 获取bsl::var::IVar指针
bsl::var::IVar* ut_get_ivar_ptr() {
    const char* var_str = "{\"indata\":[1,3,2]}";
    bsl::ResourcePool* p_resource_pool = ut_get_resourcepoll_ptr();
    try {
        bsl::var::JsonDeserializer jd(*p_resource_pool);
        bsl::var::IVar& json_dict = jd.deserialize(var_str);
        return &json_dict;
    } catch (...) {
        return nullptr;
    } 
    return nullptr;
}
