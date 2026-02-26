// Copyright (c) 2016 Baidu.com, Inc. All Rights Reserved
//

#include "ums_process_module.h"
#include <string>
#include <baidu/rpc/policy/hasher.h>
#include "data_manager_module.h"
#include "req_process_module.h"
#include "xboxcenter_process_module.h"
#include "common_data_struct.h"
#include "feedas_gflags.h"
#include "feedas_ubmonitor.h"
#include "feedas_debugpf_api.h"
#define MOD_NAME "UmsProcessModule"
#include "feedas_fengsui.h"
#include <realtime_generated.h>
#include "module_ioc.h"

namespace feed {
namespace feedas {

MODULE_REGISTER(UmsProcessModule)

int UmsProcessProcData::initialize(const im::remix::RemixConfUnit* module_conf_unit) {
    return 0;
}

int UmsProcessQueryCtx::init_context() {
    clear();
    return 0;
}

int UmsProcessQueryCtx::clear() {
    PbrpcModQueryContext::clear();
    _ums_attr.clear_all();

    return 0;
}

// 打印notice日志
void UmsProcessQueryCtx::record_notice_log(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);

    // 在此添加需要的notice日志
    ThreadData& td = TD(q_ctx);
    bsl::string& notice_log = td.notice_log_buffer;
    if (g_switches_on(add_ums_notice)) {
        notice_log.appendf("ums_pf=0|%u|%u|%u|%u|%u|%u|%u|%u|%u|%u|%u",
            _ums_attr.ums_attention_short_attentions_list.size(),
            _ums_attr.ums_attention_statics_click_show_list.size(),
            _ums_attr.ums_attention_short_attentions2_list.size(),
            _ums_attr.ums_attention_video_list.size(),
            _ums_attr.ums_attention_video2_list.size(),
            _ums_attr.ums_primary_category_list.size(),
            _ums_attr.ums_secondary_category_list.size(),
            _ums_attr.ums_video_category_list.size(),
            _ums_attr.ums_video_sub_category_list.size(),
            _ums_attr.ums_news_style_super_list.size(),
            _ums_attr.ums_attention_dislike_list.size());
    }

    if (g_switches_on(ums_add_long_poi) && g_switches_on(uc_add_ums_trade2)) {
        notice_log.appendf("|%u", td._ums_advanced_user);
        CDEBUG_LOG("notice advanced user uc %u ", td._ums_advanced_user);
    }

    notice_log.appendf(" ");

    if (g_switches_on(notice_record_lite_taskuser_newuser)) {
        notice_log.appendf("active_df=(%s) ", _ums_attr.lite_taskuser_is_active_df.c_str());
        notice_log.appendf("pay=(%d) ", _ums_attr.lite_taskuser_is_new);
    }

    return;
}

// 添加监控项
void UmsProcessQueryCtx::record_monitor_items(im::remix::QueryContext* qctx) {
    CHECK_NULL_VOID(qctx);
    int src_id = TD(qctx).aspreq_data.src_id[0];
    ubmonitor::add_monitor_item(_ums_attr.ums_attention_short_attentions_list.size(), "%s.%s.HHTAGSsrcid.%d", MOD_NAME, ubmonitor::UMS_SHORT_ATTENTION, src_id);
    ubmonitor::add_monitor_item(_ums_attr.ums_attention_short_dislike_attention_list.size(), "%s.%s.HHTAGSsrcid.%d", MOD_NAME, ubmonitor::UMS_SHORT_DISLICK_ATTENTION, src_id);
    ubmonitor::add_monitor_item(_ums_attr.ums_attention_short_recent_click_list.size(), "%s.%s.HHTAGSsrcid.%d", MOD_NAME, ubmonitor::UMS_SHORT_RECENT_CLICK, src_id);
    ubmonitor::add_monitor_item(_ums_attr.ums_news_sub_category_list.size(), "%s.%s.HHTAGSsrcid.%d", MOD_NAME, ubmonitor::UMS_NES_SUB_CATEGORY, src_id);
    ubmonitor::add_monitor_item(_ums_attr.ums_attention_statics_click_show_list.size(), "%s.%s.HHTAGSsrcid.%d", MOD_NAME, ubmonitor::UMS_ATTENTION_STATICS_CLICK_SHOW, src_id);
    ubmonitor::add_monitor_item(_ums_attr.ums_news_category_list.size(), "%s.%s.HHTAGSsrcid.%d", MOD_NAME, ubmonitor::UMS_NRES_CATEGORY, src_id);
    ubmonitor::add_monitor_item(_ums_attr.ums_attention_video_list.size(), "%s.%s.HHTAGSsrcid.%d", MOD_NAME, ubmonitor::UMS_ATTENTION_VIDEO, src_id);

    return;
}

int UmsProcessModule::expect_run_time() {
    uint32_t ums_expect_run_time = PD()->global_params_conf->ums_expect_run_time();
    CDEBUG_LOG("get ums expect_run_time: %u ms", ums_expect_run_time);
    if (ums_expect_run_time > 0) {
        CDEBUG_LOG("return upin expect_run_time[%u] by setting", ums_expect_run_time);
        return ums_expect_run_time;
    } else {
        CDEBUG_LOG("return upin expect_run_time by transport get_read_timeout");
        return PbrpcBaseModule::expect_run_time();
    }
}

im::remix::remix_ret_t UmsProcessModule::prepare_request(
        im::remix::Environment *env,
        im::remix::QueryContext *q_ctx) {
    return im::remix::REMIX_GO_ON;
}

im::remix::remix_ret_t UmsProcessModule::handle_response(
        im::remix::Environment *env,
        im::remix::QueryContext *q_ctx) {
    return im::remix::REMIX_GO_ON;
}

bool UmsProcessModule::should_ignore(im::remix::Environment* env,
        im::remix::QueryContext* ctx) {
    CDEBUG_LOG("ums module offline");
    return true;
}

im::remix::remix_ret_t UmsProcessModule::init_monitor_item() {
    return im::remix::REMIX_GO_ON;
}

im::remix::remix_ret_t UmsProcessModule::create_rpc_channel(
        im::remix::Environment *env,
        im::remix::QueryContext *q_ctx) {
    return im::remix::REMIX_GO_ON;
}

} // namespace feedas
} // namespace feed
#undef MOD_NAME
/* vim: set ts=4 sw=4 sts=4 tw=100 et: */
