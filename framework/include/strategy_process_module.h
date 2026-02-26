#ifndef APP_ECOM_FEED_FEEDAS_STRATEGY_PROCESS_MODULE_H
#define APP_ECOM_FEED_FEEDAS_STRATEGY_PROCESS_MODULE_H

#include "remix_pub.h"
#include "strategy_plugin_manager.h"
#include "rtaserver_bid_client.h"
#include "base_message.h"
#include "nanoservice/bthread_executor.h"

namespace feed {
namespace feedas {

class StrategyProcessProcData : public im::remix::ModBaseProcData {
public:
    virtual int initialize(const im::remix::RemixConfUnit* module_conf_unit);
};

class StrategyProcessQueryCtx : public im::remix::ModBaseQueryContext {
public:
    im::remix::timer_t _predictor_wait_time;
    im::remix::timer_t _strategy_xbox_wait_time;
    im::remix::timer_t _nnimageq_wait_time;
    im::remix::timer_t _s_predictor_wait_time;
    int stra_adv_size;
    QueryContextMsg sf_data_prepare_msg;
    std::vector<QueryContextMsg*> sf_data_prepare_msg_vec; 
    std::shared_ptr<im::aserver::bpromise<void>> _sf_data_prepare_result_promise = nullptr;
    virtual int init_context() {
        CTRACE_LOG("strategy process query ctx init context");
        clear();
        return 0;
    }

    std::shared_ptr<im::aserver::bpromise<void>>& sf_data_prepare_result_promise() {
        return _sf_data_prepare_result_promise;
    }

    std::set<uint32_t> _budget_id_set;

    virtual int clear() {
        im::remix::ModBaseQueryContext::clear();
        _predictor_wait_time.clear();
        _nnimageq_wait_time.clear();
        _s_predictor_wait_time.clear();
        _strategy_xbox_wait_time.clear();
        _budget_id_set.clear();
        sf_data_prepare_msg.clear();
        sf_data_prepare_msg_vec.clear();
        _sf_data_prepare_result_promise = std::make_shared<im::aserver::bpromise<void>>();
        stra_adv_size = 0;

        CTRACE_LOG("strategy process query ctx clear");
        return 0;
    }
    // 添加notice日志
    void record_notice_log(im::remix::QueryContext* q_ctx);
    // 添加监控项
    void record_monitor_items(im::remix::QueryContext* qctx);
};

class StrategyProcessModule : public im::remix::FilterModule {
public:
    StrategyProcessModule(const std::string& identifier): FilterModule(identifier) {}

    DECLEAR_MODULE_PROC_DATA(StrategyProcessProcData)
    DECLEAR_MODULE_QUERY_CONTEXT(StrategyProcessQueryCtx)

    virtual im::remix::remix_ret_t handle_data(
            im::remix::Environment *env, im::remix::QueryContext* q_ctx);
    virtual im::remix::remix_ret_t register_conf();
    virtual im::remix::remix_ret_t register_dict();
    virtual im::remix::remix_ret_t init_monitor_item();
    void add_adv_is_video_tag(im::remix::QueryContext* q_ctx);
    bool should_ignore(im::remix::Environment* env,
            im::remix::QueryContext* q_ctx);

private:
    void traverse_global_plugins(im::remix::QueryContext* q_ctx);
    void traverse_src_plugins(im::remix::QueryContext* q_ctx);
};

} // namespace feedas
} // namespace feed

#endif
