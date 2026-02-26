// Copyright (c) 2016 Baidu.com, Inc. All Rights Reserved

#ifndef APP_ECOM_FEED_FEEDAS_UMS_PROCESS_MODULE_H
#define APP_ECOM_FEED_FEEDAS_UMS_PROCESS_MODULE_H

#include <rapidjson_1.0/document.h>
#include <rapidjson_1.0/writer.h>
#include <rapidjson_1.0/stringbuffer.h>
#include "remix_pub.h"
#include "pbrpc_module_data.h"
#include "pbrpc_base_module.h"
#include "um.pb.h"
#include "um_rpc.pb.h"
#include "upin_process_module.h"
#include "feedas_defines.h"
#include "feed_click.pb.h"

namespace feed {
namespace feedas {

struct ums_common_item {
    char term[FEED_MAX_QUERY_LEN];
    uint64_t timestamp;
    ums_common_item() {
        term[0] = '\0';
        timestamp = 0;
    }
};

struct ums_attr_t {
    int clear_all() {
        ums_attention_short_attentions_list.clear();
        ums_attention_short_attentions2_list.clear();
        ums_attention_short_dislike_attention_list.clear();
        ums_attention_short_recent_click_list.clear();
        ums_news_sub_category_list.clear();
        ums_attention_statics_click_show_list.clear();
        ums_news_category_list.clear();
        ums_primary_category_list.clear();
        ums_secondary_category_list.clear();
        ums_video_category_list.clear();
        ums_news_style_super_list.clear();
        ums_video_sub_category_list.clear();
        ums_attention_dislike_list.clear();
        ums_attention_video_list.clear();
        ums_attention_video2_list.clear();

        ums_attention_short_attentions_list_new.clear();
        ums_attention_statics_click_show_list_new.clear();
        ums_attention_short_attentions2_list_new.clear();
        ums_attention_video_list_new.clear();
        ums_attention_video2_list_new.clear();
        ums_primary_category_list_new.clear();
        ums_secondary_category_list_new.clear();
        ums_video_category_list_new.clear();
        ums_video_sub_category_list_new.clear();
        ums_news_style_super_list_new.clear();

        lite_taskuser_is_active_df.clear();
        lite_taskuser_is_new = -1;
        return 0;
    };

    vector<ums_common_item> ums_attention_short_attentions_list;
    vector<ums_common_item> ums_attention_short_attentions2_list;
    vector<ums_common_item> ums_attention_short_dislike_attention_list;
    vector<ums_common_item> ums_attention_short_recent_click_list;
    vector<ums_common_item> ums_news_sub_category_list;
    vector<ums_common_item> ums_attention_statics_click_show_list;
    vector<ums_common_item> ums_news_category_list;
    vector<ums_common_item> ums_primary_category_list;
    vector<ums_common_item> ums_secondary_category_list;
    vector<ums_common_item> ums_news_style_super_list;
    vector<ums_common_item> ums_video_category_list;
    vector<ums_common_item> ums_video_sub_category_list;
    vector<ums_common_item> ums_attention_dislike_list;
    vector<ums_common_item> ums_attention_video_list;
    vector<ums_common_item> ums_attention_video2_list;

    vector<ums_common_item> ums_attention_short_attentions_list_new; 
    vector<ums_common_item> ums_attention_statics_click_show_list_new;
    vector<ums_common_item> ums_attention_short_attentions2_list_new;
    vector<ums_common_item> ums_attention_video_list_new;
    vector<ums_common_item> ums_attention_video2_list_new;
    vector<ums_common_item> ums_primary_category_list_new;
    vector<ums_common_item> ums_secondary_category_list_new;
    vector<ums_common_item> ums_video_category_list_new;
    vector<ums_common_item> ums_video_sub_category_list_new;
    vector<ums_common_item> ums_news_style_super_list_new;

    std::string lite_taskuser_is_active_df;
    int lite_taskuser_is_new;
};

class UmsProcessProcData : public im::remix::ModBaseProcData {
public:
    UmsProcessProcData() {}
    ~UmsProcessProcData() {}

    int initialize(const im::remix::RemixConfUnit* module_conf_unit);

private:

};

class UmsProcessQueryCtx : public im::remix::PbrpcModQueryContext {
public:
    UmsProcessQueryCtx() {}
    ~UmsProcessQueryCtx() {}
    int init_context();
    int clear();

    ums_attr_t& get_ums_attr_t() {
        return  _ums_attr;
    }

    // 打印notice日志
    void record_notice_log(im::remix::QueryContext* qctx);
    // 添加监控项
    void record_monitor_items(im::remix::QueryContext* qctx);

    // ums
    ums_attr_t _ums_attr;
    friend class UmsProcessModule;
};

class UmsProcessModule : public im::remix::PbrpcBaseModule {
public:
    explicit UmsProcessModule(const std::string& identifier)
        : im::remix::PbrpcBaseModule(identifier) {}

    DECLEAR_MODULE_PROC_DATA(UmsProcessProcData)
    DECLEAR_MODULE_QUERY_CONTEXT(UmsProcessQueryCtx)

    im::remix::remix_ret_t prepare_request(
                im::remix::Environment *env,
                im::remix::QueryContext *q_ctx);

    im::remix::remix_ret_t handle_response(
                im::remix::Environment *env,
                im::remix::QueryContext *q_ctx);

    virtual im::remix::remix_ret_t create_rpc_channel(
            im::remix::Environment *env,
            im::remix::QueryContext *q_ctx);

    virtual im::remix::remix_ret_t init_monitor_item();

    virtual int expect_run_time();

    bool should_ignore(im::remix::Environment* env,
            im::remix::QueryContext* ctx);
    // 声明RpcService的Stub和Method, 生成send函数
    DECLARE_RPC_SEND_REQUEST_METHOD(rec::uudm::UserModelRpcService_Stub, get_feature,
            rec::uudm::FeatureRequest, rec::uudm::FeatureResponse)

public:

    // Module 禁止成员变量
};

}
} // namespace feedas

#endif  // APP_ECOM_FEED_FEEDAS_UMS_PROCESS_MODULE_H

/* vim: set ts=4 sw=4 sts=4 tw=100 et: */
