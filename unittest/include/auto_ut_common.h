#ifndef FEED_FEEDADS_UT_AUTO_COMMON_H
#define FEED_FEEDADS_UT_AUTO_COMMON_H
#include "gtest/gtest.h"
#include <unistd.h>
#include "remix.h"
#include "remix_pub.h"
#include "remix_searcher.h"
#include "feedas_defines.h"
#include "upin_process_module.h"
#include "kaiwu_process_module.h"
#include "usercenter_process_module.h"
#include "feedas_process_data.h"
using namespace feed::feedas;

// 设置动态开关值
#define set_switch(xxx, status) ((feed::feedas::ProcessData::instance()->switches_conf._process_val\
[feed::feedas::ProcessData::instance()->switches_conf._cur_index]).set_dync_##xxx(status))

#define TRACE_FUN_RAISE_KILL(call_procedure) \
    if ((call_procedure) < 0)   \
    {   \
        WRITE_LOG(UL_LOG_FATAL, "GlobalEnvironment ut begin raise sigkill from func: %s", #call_procedure); \
        sync(); \
        raise(SIGKILL); \
    }   \
    else    \
    {   \
        WRITE_LOG(UL_LOG_NOTICE, "GlobalEnvironment ut run %s succ. ", #call_procedure);  \
    }

#define TRACE_FUN_RET(call_procedure) \
    if ((call_procedure) < 0)   \
    {   \
        WRITE_LOG(UL_LOG_FATAL, "GlobalEnvironment ut fail to run %s. ", #call_procedure);  \
        return -1;  \
    }   \
    else    \
    {   \
        WRITE_LOG(UL_LOG_NOTICE, "GlobalEnvironment ut run %s succ. ", #call_procedure);  \
    }

class GlobalEnvironment: public testing::Environment {
public:
    virtual void SetUp();
    virtual void TearDown();
    ~GlobalEnvironment() {}

    // 成员变量
    feed::feedas::adv_list_t* _adv_list;
};

// 获取Environment指针
im::remix::Environment* ut_get_env_ptr() {
    return im::remix::Environment::get_instance();
}

// 获取QueryContext指针
im::remix::QueryContext* ut_get_query_context_ptr() {
    return im::remix::RemixSearcher::get_context(0);
}

// 获取Module指针
template<typename T>
T* ut_get_module_ptr(std::string& module_name) {
    return dynamic_cast<T*>(im::remix::Environment::get_instance()->_module_mgr->get_module_by_id(module_name));
}

// 获取Module QueryContext指针
feed::feedas::UpinProcessQueryCtx* ut_get_upin_context_ptr() {
    return dynamic_cast<feed::feedas::UpinProcessQueryCtx*>(GET_MODULE_CONTEXT(ut_get_query_context_ptr(),
                feed::feedas::UpinProcessModule));
}

// 获取Module QueryContext指针
feed::feedas::KaiwuProcessQueryCtx* ut_get_kaiwu_context_ptr() {
    return dynamic_cast<feed::feedas::KaiwuProcessQueryCtx*>(GET_MODULE_CONTEXT(ut_get_query_context_ptr(),
                feed::feedas::KaiwuProcessModule));
}

// 获取Module QueryContext指针
feed::feedas::UserCenterProcessQueryCtx* ut_get_uc_context_ptr() {
    return dynamic_cast<feed::feedas::UserCenterProcessQueryCtx*>(GET_MODULE_CONTEXT(ut_get_query_context_ptr(),
                feed::feedas::UserCenterProcessModule));
}
/**
feed::feedas::advt_data_t* ut_get_advt_data_t() {
    return nullptr;
}
*/
extern GlobalEnvironment *g_ut_global_env;
feed::feedas::adv_list_t* ut_get_adv_list() {
    return g_ut_global_env != nullptr ? g_ut_global_env->_adv_list : nullptr;
}

bsl::ResourcePool* ut_get_resourcepoll_ptr();
bsl::var::IVar* ut_get_ivar_ptr();
#endif FEED_FEEDADS_UT_AUTO_COMMON_H
