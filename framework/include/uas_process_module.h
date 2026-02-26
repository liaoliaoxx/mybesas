#ifndef APP_ECOM_FEED_FEEDAS_UAS_PROCESS_MODULE_H
#define APP_ECOM_FEED_FEEDAS_UAS_PROCESS_MODULE_H

#include <google/protobuf/repeated_field.h>

#include "remix_pub.h"
#include "pbrpc_base_module.h"
#include "feedas_adv_data.h"
#include "upin_process_module.h"
#include "uas_service.pb.h"
#include "ut_age_id_dict.pb.h"
#include "uas_interest_dict.pb.h"
#include "uas_attribute_threshold_dict.pb.h"
#include "uas_app_entity.pb.h"

namespace feed {
namespace feedas {

class UasProcessProcData : public im::remix::ModBaseProcData {
public:
    virtual int initialize(const im::remix::RemixConfUnit* module_conf_unit) {
        CTRACE_LOG("uas process proc data initialize");
        return 0;
    }

private:
    friend class UasProcessModule;
}; // class UasProcessProcData

class UasProcessQueryCtx : public im::remix::PbrpcModQueryContext {
public:
    UasProcessQueryCtx()
        : _uas_ip(""),
        _is_uas_valid(false),
        _uas_res(NULL),
        _has_set_ignore_uas(false),
        _ignore_uas(true) {}

    virtual int init_context() {
        CTRACE_LOG("uas process query ctx init context");

        clear();
        return 0;
    }

    virtual int clear() {
        im::remix::PbrpcModQueryContext::clear();
        _uas_ip.clear();
        _is_uas_valid = false;
        _uas_res = NULL;

        _has_set_ignore_uas = false;
        _ignore_uas = true;
        return 0;
    }

    void record_notice_log(im::remix::QueryContext* q_ctx);
    // 添加监控项
    void record_monitor_items(im::remix::QueryContext* qctx);
    
    const std::string& get_uas_ip() const {
        return _uas_ip;
    }

    bool is_uas_valid() const {
        return _is_uas_valid;
    }

    const baidu::uas::service::UasResponse* get_uas_res() {
        return _uas_res;
    }

    bool _is_uas_valid;
 
    bool _ignore_uas;
    bool _has_set_ignore_uas;

    const baidu::uas::service::UasResponse* _uas_res;
private:
    // 交互的ip
    std::string _uas_ip;

    friend class UasProcessModule;
    friend class UasData;

}; // class UasProcessQueryCtx

class UasProcessModule : public im::remix::PbrpcBaseModule {
public:
    UasProcessModule(const std::string& identifier): PbrpcBaseModule(identifier) {}

    DECLEAR_MODULE_PROC_DATA(UasProcessProcData)
    DECLEAR_MODULE_QUERY_CONTEXT(UasProcessQueryCtx)

    virtual im::remix::remix_ret_t register_conf();
    virtual im::remix::remix_ret_t register_dict();
    virtual im::remix::remix_ret_t init_monitor_item();

    // uas 已合并至intentservice
    virtual bool should_ignore(im::remix::Environment* env, im::remix::QueryContext* ctx) {
        return true;
    }
    virtual im::remix::remix_ret_t prepare_request(im::remix::Environment* env, im::remix::QueryContext* q_ctx) {
        return im::remix::REMIX_GO_ON;
    }
    virtual im::remix::remix_ret_t handle_response(im::remix::Environment* env, im::remix::QueryContext* q_ctx) {
        return im::remix::REMIX_GO_ON;
    }
    virtual im::remix::remix_ret_t create_rpc_channel(im::remix::Environment *env, im::remix::QueryContext *q_ctx) {
        return im::remix::REMIX_GO_ON;
    }
    virtual int expect_run_time() {
        return 0;
    }

    bool set_ignore_uas(im::remix::QueryContext* q_ctx);
    bool ignore_uas(im::remix::QueryContext* ctx);

    // 声明RpcService的Stub和Method, 生成send函数
    DECLARE_RPC_SEND_REQUEST_METHOD(baidu::uas::service::UasService_Stub, search,
            baidu::uas::service::UasRequest, baidu::uas::service::UasResponse);
    int make_uas_request(im::remix::QueryContext* q_ctx, baidu::uas::service::UasRequest* uas_request);
    int parse_uas_response(im::remix::QueryContext* q_ctx, const baidu::uas::service::UasResponse* uas_response);
    int handle_intent_merged_uas_data(im::remix::QueryContext *q_ctx,
            const im::goldengate::intent::IntentAllResponse &intent_srv_resp);
private:
    void append_dt_interest_vector_by_condition(wise_dt_attr_info_t* upin_dt_res, dt_interest_t temp);
    void uncompress_interest_weight(uint64_t compress_weight, int interest_weights[], int num);
    int add_request_input_interest(baidu::uas::service::UasRequest::Item* uas_item,
            const char* name, bool need_plaintext, 
            bool need_idmapping, const char* interest_source);
    bool interest_source_valid_check(const char* interest_source);
    void uas_condition_check_and_update(baidu::uas::service::UasRequest::Item* request_item_bd);
    int add_request_input_attribute(baidu::uas::service::UasRequest::Item* uas_item,
            const char* name, bool need_plaintext, bool need_idmapping);
    int get_uas_response_item(im::remix::QueryContext* q_ctx, const baidu::uas::service::UasResponse* uas_response,
            baidu::uas::service::UasResponse::Item& res_item);
    int parse_applist(im::remix::QueryContext* q_ctx, wise_dt_attr_info_t* result, const char* applist_value);
    int parse_applist_new(im::remix::QueryContext* q_ctx, wise_dt_attr_info_t* result,
        const char* applist_value);
    int parse_applist_ext_freq(im::remix::QueryContext* q_ctx, wise_dt_attr_info_t* result,
        const char* applist_value);
    int push_dt_app_info(bsl::var::IVar& json_applist, wise_dt_attr_info_t* result,
            std::set<bsl::string>& appname_set);
    int parse_deviceinfo(im::remix::QueryContext* q_ctx, wise_dt_attr_info_t* result,
            const char* deviceinfo_value);
    int parse_video_profile_info(im::remix::QueryContext* q_ctx, 
            wise_dt_attr_info_t* result, 
            baidu::uas::service::UasResponse::Item& res_item);
    int uas_attribute_threshold(wise_dt_attr_info_t* result);
    bool uas_attribute_threshold_check(std::string uas_attribute_name, uint32_t uas_attribute_weight);

    // 解析IntentAllResponse/UserProfileResponse
    void _parse_intent_uas_query_profile(const google::protobuf::RepeatedPtrField<
            im::goldengate::intent::QueryProfile> &user_query_profile,
            wise_dt_attr_info_t &upin_dt_res);
    void _parse_intent_uas_interest_profile(const google::protobuf::RepeatedPtrField<
            im::goldengate::intent::InterestProfile> &user_query_profile,
            wise_dt_attr_info_t &upin_dt_res);
    void _parse_intent_uas_intention_profile(
            const im::goldengate::intent::IntentProfile &user_intention_profile,
            wise_dt_attr_info_t &upin_dt_res);
    void _parse_intent_uas_app_list(const im::goldengate::intent::AppList &user_applist,
            wise_dt_attr_info_t &upin_dt_res);
    void _build_dt_applist(const im::goldengate::intent::AppList &user_applist,
            wise_dt_attr_info_t &upin_dt_res);
    void _build_dt_applist_new(const im::goldengate::intent::AppList &user_applist,
            wise_dt_attr_info_t &upin_dt_res);
    void _build_dt_applist_freq(const im::goldengate::intent::AppList &user_applist,
            wise_dt_attr_info_t &upin_dt_res);
    void _trans_dt_applist_to_intention_applist(const std::vector<dt_app_info_t> &dt_applist,
            ThreadData &td);
    void _parse_intent_uas_device_list(const google::protobuf::RepeatedPtrField<
            im::goldengate::intent::DeviceInfo> &user_device_list,
            wise_dt_attr_info_t &upin_dt_res);
    void _parse_intent_uas_credit_score(const im::goldengate::intent::CreditScore &credit_score,
            wise_dt_attr_info_t &upin_dt_res);
    void _parse_intent_uas_financial_profile(const google::protobuf::RepeatedPtrField<
            im::goldengate::intent::FinancialProfile> &user_financial_profile,
            wise_dt_attr_info_t &upin_dt_res);
    void _parse_intent_uas_car_level(const google::protobuf::RepeatedPtrField<
            im::goldengate::intent::Item> &user_car_level,
            wise_dt_attr_info_t &upin_dt_res);
    void _parse_intent_uas_house_level(const google::protobuf::RepeatedPtrField<
            im::goldengate::intent::Item> &user_house_level,
            wise_dt_attr_info_t &upin_dt_res);
    void _parse_intent_uas_video_profile(const google::protobuf::RepeatedPtrField<
            im::goldengate::intent::VideoProfile> &user_video_profile,
            wise_dt_attr_info_t &upin_dt_res);

}; // class UasProcessQueryCtx

} // namespace feedas
} // namespace feed

#endif
