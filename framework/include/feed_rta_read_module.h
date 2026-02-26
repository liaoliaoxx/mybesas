// Copyright (c) 2021 Baidu.com, Inc. All Rights Reserved

#ifndef BAIDU_NATIVE_ADS_FEEDAS_FRAMEWORK_FEED_RTA_READ_MODULE_H
#define BAIDU_NATIVE_ADS_FEEDAS_FRAMEWORK_FEED_RTA_READ_MODULE_H

#include "remix_pub.h"
#include "feedas_adv_data.h"
#include "filter_base_module.h"
#include "rtaserver-interface.pb.h"
#include "rtaserver_process_module.h"

namespace feed {
namespace feedas {

extern const uint32_t REQ_UNKNOWN_OS_MAJOR_VERSION_MARK; 
extern const uint32_t OS_VERSION_ELEMENT_MIN_COUNT;
extern const uint32_t OS_VERSION_ELEMENT_MAX_COUNT;
extern const uint32_t OS_VERSION_MAJOR_INDEX;

struct FeedRtaSetting {
    bool is_pre_only;
    feed::rtaserver::CmdType rta_cmd;
};

class FeedRtaUtils {
public: 

    static int make_rtaserver_request(
    im::remix::QueryContext *q_ctx,
    feed::rtaserver::RtaServerRequest* rtaserver_request,
    const FeedRtaSetting& custom_setting);

    static int make_rtaserver_interact_info(
    im::remix::QueryContext *q_ctx,
    feed::rtaserver::RtaServerRequest* rtaserver_request,
    const FeedRtaSetting& custom_setting);

    static int make_rtaserver_common_info(
    im::remix::QueryContext *q_ctx,
    feed::rtaserver::RtaServerRequest* rtaserver_request);

    static int read_rta_user_info(im::remix::QueryContext *q_ctx);
    static bool should_interact_rta_server(im::remix::QueryContext* q_ctx, const FeedRtaUserInfo& user_info);
    
};

class FeedRtaReadModData : public im::remix::ModBaseProcData {
public:
    virtual int initialize(const im::remix::RemixConfUnit* module_conf_unit) {
        CTRACE_LOG("feed_rta_read_module proc data initialize");
        return 0;
    }
};

class FeedRtaReadModQueryCtx : public im::remix::ModBaseQueryContext {
public:
    FeedRtaReadModQueryCtx() {
        _is_rtaserver_valid = false;
        _rtaserver_res = NULL;
        _feed_rta_req_user_size = 0;
        _feed_rta_res_size = 0;
    }
    ~FeedRtaReadModQueryCtx() {}

    virtual int init_context() {
        CTRACE_LOG("feed_rta_read_module query ctx init context");
        clear();
        return 0;
    }

    virtual int clear() {
        im::remix::ModBaseQueryContext::clear();
        _is_rtaserver_valid = false;
        _rtaserver_res = NULL;
        _feed_rta_req_user_size = 0;
        _feed_rta_res_size = 0;
        return 0;
    }

    // 添加Notice日志
    void record_notice_log(im::remix::QueryContext *q_ctx);
    // 添加监控项
    void record_monitor_items(im::remix::QueryContext* qctx);

    bool is_rtaserver_valid() const {
        return _is_rtaserver_valid;
    }

    feed::rtaserver::RtaServerResponse* get_rtaserver_res() {
        return _rtaserver_res;
    }
    uint32_t get_feed_rta_req_user_size() {
        return _feed_rta_req_user_size;
    }
    uint32_t get_feed_rta_res_size() {
        return _feed_rta_res_size;
    }

    friend class FeedRtaReadModule;
private:
    bool _is_rtaserver_valid;
    feed::rtaserver::RtaServerResponse* _rtaserver_res;
    uint32_t _feed_rta_req_user_size;
    uint32_t _feed_rta_res_size;
};

class FeedRtaReadModule : public im::remix::FilterModule { 
    
public:
    FeedRtaReadModule(const std::string& identifier): FilterModule(identifier) {}

    DECLEAR_MODULE_PROC_DATA(FeedRtaReadModData)
    DECLEAR_MODULE_QUERY_CONTEXT(FeedRtaReadModQueryCtx)

    virtual im::remix::remix_ret_t handle_data(im::remix::Environment *env, im::remix::QueryContext *q_ctx);
    // virtual im::remix::remix_ret_t register_conf();
    // virtual im::remix::remix_ret_t register_dict();
    bool should_ignore(im::remix::Environment* env,
            im::remix::QueryContext* q_ctx);

private:
// =============请勿定义数据成员==========

};

} // namespace feedas
} // namespace feed

#endif // BAIDU_NATIVE_ADS_FEEDAS_FRAMEWORK_FEED_RTA_READ_MODULE_H
