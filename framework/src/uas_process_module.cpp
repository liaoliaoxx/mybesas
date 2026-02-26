#include "uas_process_module.h"

#include <cmath>
#include <cstring>
#include <unordered_map>
#include <unordered_set>

#include "feedas_dict.h"
#include "req_process_module.h"
#include "feedas_thread_data.h"
#include "data_manager_module.h"
#include "feedas_ubmonitor.h"
#include "feedas_gflags.h"
#include "feedas_defines.h"
#include "feedas_debugpf_api.h"
#include "feedas_fengsui.h"
#include "bsl/var/GbkJsonDeserializer.h"
#include <xbuiltin/DictV2.h>
#include "dt_applist_new_whitelist.pb.h"
#include "uas_applist_freq.pb.h"

#define UPIN_MOD_NAME "UpinProcessModule"
#define MOD_NAME "UasProcessModule"

namespace uas_service = baidu::uas::service;
namespace feed {
namespace feedas {

MODULE_REGISTER(UasProcessModule);

using im::remix::remix_ret_t;
using im::remix::REMIX_GO_ON;
using im::remix::REMIX_ERROR;
using im::remix::Environment;
using im::remix::QueryContext;

// from upin
static const size_t MAX_UAS_APPLIST_VALUE_SIZE = 1024 * 1024;
static const size_t UAS_APPLIST_VALUE_PREFIX_UTF8_SIZE = 19;
static const size_t UAS_APPLIST_VALUE_PREFIX_GBK_SIZE = 13;
static const size_t MAX_UAS_DEVICEINFO_VALUE_SIZE = 1024;
static const size_t UAS_DEVICEINFO_VALUE_PREFIX_UTF8_SIZE = 13;
static const size_t UAS_DEVICEINFO_VALUE_PREFIX_GBK_SIZE = 9;
static const size_t MAX_DT_DEVICEINFO_SIZE = 64;
static const size_t MAX_UAS_ACG_HC_JS_VALUE_SIZE = 64;
static const size_t UAS_ACG_HIGH_CONSUMER_VALUE_SIZE = 12;
static const size_t UAS_ACG_JOB_STABLE_VALUE_SIZE = 12;

static const char* UAS_ATTR_NAME_STAGE = "人生阶段";

static const char* UAS_KEY_CLIENT_NAME = "feedas-wise";
static const char* UAS_KEY_PASSWORD = "701E9a6b-ugate";
static const char* UAS_KEY_ATTR_AGE = "年龄";
static const char* UAS_KEY_ATTR_AGE_NEW = "年龄v2";
static const char* UAS_KEY_ATTR_GENDER = "性别";
static const char* UAS_KEY_ATTR_INTEREST_LONGTIME = "长期兴趣";
static const char* UAS_KEY_ATTR_INTEREST_LONGTIME_UPDATE = "兴趣关注";
static const char* UAS_KEY_ATTR_INTEREST_REALTIME = "interest_realtime_attribute";
static const char* UAS_KEY_ATTR_FINE_GRAINED = "细粒度属性";
static const char* UAS_KEY_ATTR_INTENT = "intent_attribute";
static const char* UAS_KEY_ATTR_CONSTELLATION = "星座";
static const char* UAS_KEY_ATTR_TRADE = "所在行业";
static const char* UAS_KEY_ATTR_STAGE = "人生阶段";
static const char* UAS_KEY_ATTR_MARRIAGE = "婚姻状况";
static const char* UAS_KEY_ATTR_ASSET = "资产状况";
static const char* UAS_KEY_ATTR_INCOME = "收入水平";
static const char* UAS_KEY_ATTR_NEW_INCOME = "收入水平v5";
static const char* UAS_KEY_ATTR_APPLIST = "应用列表";
static const char* UAS_KEY_ATTR_AGEPOINT = "年龄点";
static const char* UAS_KEY_ATTR_EDUCATIONAL_LEVEL = "教育水平";
static const char* UAS_KEY_ATTR_JOB = "职业类别";
static const char* UAS_KEY_ATTR_CONSUMPTION = "消费水平";
static const char* UAS_KEY_ATTR_DEVICEINFO = "设备信息";
static const char* UAS_KEY_ATTR_NEW_DEVICEINFO = "设备信息v2";
static const char* UAS_KEY_ATTR_CONSUM_INTENT = "消费意愿";
static const char* UAS_DEFAULT_INTEREST_SOURCE = "VARIETY";
static const size_t UAS_BIG_TAG_VALUE = 50000000;
static const size_t UAS_MAX_ITEM_SIZE = 10;
static const char* UAS_KEY_ATTR_VIDEO_PROFILE = "video_profile_attribute";
static const int VIDEO_PROFILE_TOP_TAG_NUM = 10;
static const uint32_t SEC_OF_DAY = 24 * 60 * 60; 
static const int VIDEO_PROFILE_HOUR_INTERVAL = 3;
static const int VIDEO_PROFILE_DAY_INTERVAL = 10;
static const int MAX_DT_APPLIST_NEW_NUM = 30;
static const int APPLIST_LFREQ_VEC_INIT = 0;

// acgv2 score
static const char* UAS_KEY_ATTR_ACG_PPD_SCORE = "fsu_model_1";
static const char* UAS_KEY_ATTR_ACG_AN_FRAUD_V1 = "fsu_normal_score_v1";
static const char* UAS_KEY_ATTR_ACG_AN_FRAUD_V2 = "fsu_normal_score_v2";
static const char* UAS_KEY_ATTR_ACG_ZA_SCORE = "fsu_AccidentInsurance_underwrite_za_v1";
static const char* UAS_KEY_ATTR_ACG_BX_SCORE = "fsu_model_risk_intelli_v1";
static const char* UAS_KEY_ATTR_ACG_WX_SCORE = "fsu_wx_fstreload_v1";
static const char* UAS_KEY_ATTR_ACG_PERSON_CREDIT = "个人征信";
static const char* UAS_KEY_ATTR_ACG_SMALL_BREAK = "违约模型";
static const char* UAS_KEY_ATTR_ACG_ZA_FRAUD = "反作弊模型分";
static const char* UAS_KEY_ATTR_ACG_AFTER_MID_BREAK = "中额贷违约分（穿越）";
static const char* UAS_KEY_ATTR_ACG_MID_BREAK = "中额贷违约分";
static const char* UAS_KEY_ATTR_ACG_JIEXIN_SCORE = "综合意外险风险识别（含自驾意外）分";
static const char* UAS_KEY_ATTR_ACG_HC_JS_SCORE = "金融画像因子";



char UAS_INTEREST_DICT[] = "uas_interest_dict";

enum UasType {
    CuidUasType     = 1,
    BaiduidUasType  = 2,
    IdfaUasType     = 4,
    ImeiUasType     = 8,
    UseridUasType   = 16,
    OaidUasType     = 32,
    UdwidUasType    = 64,
};

enum UasApplistFreqType {
    ApplistHighFreq = 0,
    ApplistLowFreq = 1,
};

bool uas_interest_sort_by_weight(const dt_interest_t& in1, const dt_interest_t& in2) {
    return in1.weight > in2.weight;
}

bool uas_video_profile_tag_sort_by_weight(const video_profile_tag_t& in1, const video_profile_tag_t& in2) {
    return in1.weight > in2.weight;
}

void UasProcessQueryCtx::record_notice_log(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    ThreadData& td = TD(q_ctx);
    bsl::string& notice_log = td.notice_log_buffer;
    
    notice_log.appendf("uas_ip=%s ", _uas_ip.c_str());
    notice_log.appendf("use_uas=%u ", td.is_use_uas);
    // 用户画像
    if (g_switches_on(uas_info_update)) {
        notice_log.appendf(
                "uas_pf=%u,%u|%u,%u|%u|%u",
                td.age_id,
                td.new_age_id,
                td.age_v2_id,
                td.new_age_v2_id,
                td.gender_id,
                _is_uas_valid);
    } else {
        notice_log.appendf("uas_pf=%u,%u|%u|%u", td.age_id, td.new_age_id, td.gender_id, _is_uas_valid);
    }
    UpinProcessQueryCtx* upin_ctx =
        dynamic_cast<UpinProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, UpinProcessModule));
    if (upin_ctx) {
        const wise_dt_attr_info_t& upin_dt_res = upin_ctx->get_wise_dt_attr_info();
        // query_profile是用空格分隔的字符串
        const std::string& query_profile_str = upin_dt_res.query_profile;
        uint32_t query_profile_size = std::count(query_profile_str.begin(), query_profile_str.end(), ' ');
        query_profile_size = (query_profile_size > 0 ? query_profile_size + 1 : 0);
        notice_log.appendf("|%lu|%lu|%u|%u|%u|%u|%u",
                upin_dt_res.stage_id,
                upin_dt_res.marriage_id,
                upin_dt_res.update_time, 
                query_profile_size,
                (uint32_t)upin_dt_res.dt_intent_vector.size(),
                (uint32_t)upin_dt_res.dt_interest_vector.size(),
                (uint32_t)upin_dt_res.dt_applist.size());
        notice_log.appendf("|%lu", upin_dt_res.educational_level_id);
    } else {
        notice_log.appendf("|0|0|0|0|0|0|0|0");
    }
    // 前面追加uas字段
    notice_log.appendf(" ");
    
    return;
}

// 添加监控项
void UasProcessQueryCtx::record_monitor_items(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    ThreadData& td = TD(q_ctx);
    //module 整体处理耗时，等同于notice中tm耗时
    FEEDAS_ADD_MONITOR(ubmonitor::UAS_PROCESS_TIME, _mod_query_time.usec_elapsed());
    //module 网络等待耗时，等同于notice中it耗时
    FEEDAS_ADD_MONITOR(ubmonitor::UAS_IT_TIME, _wait_response_time.usec_elapsed());
    return;
}

remix_ret_t UasProcessModule::register_conf() {
    return REMIX_GO_ON;
}

remix_ret_t UasProcessModule::register_dict() {
    return REMIX_GO_ON;
}

remix_ret_t UasProcessModule::init_monitor_item() {
    CHECK_FUNC(ubmonitor::uas_process_register_monitor(),
            im::remix::REMIX_ERROR,
            "failed to register monitor for uas_process");
    return REMIX_GO_ON;
}

void UasProcessModule::uncompress_interest_weight(uint64_t compress_weight, int interest_weights[], int num) {
    int i = 0;
    const int bytes = 8;

    CDEBUG_LOG("compress_interest_weight[%u]", compress_weight);
    for (; i < num; i++) {
        interest_weights[i] = (compress_weight >> ( i * bytes)) & 0xFF;
        CDEBUG_LOG("uncompress_interest_weight index[%u] weight[%u]", i, interest_weights[i]);
    }
    return;
}

bool UasProcessModule::interest_source_valid_check(const char* interest_source) {
    if (std::strcmp(interest_source, "VARIETY") == 0 ||
        std::strcmp(interest_source, "FEED") == 0 ||
        std::strcmp(interest_source, "FC_QUERY") == 0 ||
        std::strcmp(interest_source, "OTHER_THAN_FEED") == 0 ||
        std::strcmp(interest_source, "ALL") == 0) {
        return true;
    }
    return false;
}

int UasProcessModule::add_request_input_attribute(
        uas_service::UasRequest::Item* uas_item,
        const char* name, bool need_plaintext, bool need_idmapping) {
    if (uas_item == NULL || name == NULL) {
        return -1;
    }
    uas_service::UasRequest::Item::Attribute* attribute_item = uas_item->add_attribute();
    attribute_item->set_name(name);
    attribute_item->set_need_plaintext(need_plaintext);
    attribute_item->set_need_idmapping(need_idmapping);
    CDEBUG_LOG("uas add_request_input_attribute, name[%s], need_plaintext[%u], "
            "need_idmapping[%u]", name, need_plaintext, need_idmapping);
    return 0;
}

int UasProcessModule::add_request_input_interest(
        uas_service::UasRequest::Item* uas_item,
        const char* name, bool need_plaintext, bool need_idmapping, const char* interest_source) {
    if (uas_item == NULL || name == NULL) {
        return -1;
    }
    uas_service::UasRequest::Item::Attribute* attribute_item = uas_item->add_attribute();
    if (std::strcmp(interest_source, "VARIETY") == 0) {
        attribute_item->set_interest_source(::baidu::erised::service::VARIETY);
    } else if (std::strcmp(interest_source, "FEED") == 0) {
        attribute_item->set_interest_source(::baidu::erised::service::FEED);
    } else if (std::strcmp(interest_source, "FC_QUERY") == 0) {
        attribute_item->set_interest_source(::baidu::erised::service::FC_QUERY);
    } else if (std::strcmp(interest_source, "OTHER_THAN_FEED") == 0) {
        attribute_item->set_interest_source(::baidu::erised::service::OTHER_THAN_FEED);
    } else if (std::strcmp(interest_source, "ALL") == 0) {
        attribute_item->set_interest_source(::baidu::erised::service::ALL);
    } else {
        CDEBUG_LOG("Couldn't find valid interest_source use old api.");
    }
    attribute_item->set_name(name);
    attribute_item->set_need_plaintext(need_plaintext);
    attribute_item->set_need_idmapping(need_idmapping);
    CDEBUG_LOG("uas add_request_input_attribute, name[%s], need_plaintext[%u], "
            "need_idmapping[%u], interest_source[%s]", name, need_plaintext, need_idmapping, interest_source);
    return 0;
}

void UasProcessModule::uas_condition_check_and_update(uas_service::UasRequest::Item* request_item_bd) {
    std::string uas_interest_source_type = PD()->global_params_conf->uas_interest_source_type();
    // source_type ["ALL", "VARIETY", "FEED", "FC_QUERY", "OTHER_THAN_FEED"]
    // ALL: VARIETY + FEED + FC_QUERY + OTHER_THAN_FEED
    // VARIETY: 180days all data
    // FEED: 40 days feed data
    // FC_QUERY: 40 days query_ad
    // OTHER_THAN_FEED: 180 days data except feed data source
    bool valid = interest_source_valid_check(uas_interest_source_type.c_str());
    if (uas_interest_source_type.empty() || !valid){
        CDEBUG_LOG("Couldn't find global parameters uas_interest_source_type");
        std::string default_interest_source_type = UAS_DEFAULT_INTEREST_SOURCE;
        CDEBUG_LOG("using UAS_KEY_ATTR_INTEREST_LONGTIME_UPDATE");
        add_request_input_interest(request_item_bd, UAS_KEY_ATTR_INTEREST_LONGTIME_UPDATE, 0, 1, default_interest_source_type.c_str());
    }else{
        CDEBUG_LOG("uas_interest_source_type[%s]", uas_interest_source_type.c_str());
        CDEBUG_LOG("using UAS_KEY_ATTR_INTEREST_LONGTIME_UPDATE");
        add_request_input_interest(request_item_bd, UAS_KEY_ATTR_INTEREST_LONGTIME_UPDATE, 0, 1, uas_interest_source_type.c_str());
    }
    return;
}

int UasProcessModule::make_uas_request(QueryContext* q_ctx,
        uas_service::UasRequest* uas_request) {
    if (q_ctx == NULL || uas_request == NULL) {
        CWARNING_LOG("q_ctx or uas request is null");
        return -1;
    }
    ThreadData& td = TD(q_ctx);
    aspreq_data_t* asp_req = &(td.aspreq_data);
    
    bool need_request_uas_with_deviceid = 0; 
    std::string request_uas_with_deviceid_srcids = PD()->global_params_conf->request_uas_with_deviceid_srcids();
    int src_id = asp_req->src_id[0];
    if (is_src_in_config(request_uas_with_deviceid_srcids, src_id)) {
        if (g_switches_on(uas_bes_oaid)) {
            if (asp_req->baidu_id[0] == '\0' && asp_req->mob_cuid[0] == '\0' && asp_req->device_id[0] =='\0' && asp_req->oaid[0] == '\0') {
                CDEBUG_LOG("Filter");
                return -1;
            }
            if ((asp_req->device_id[0] != '\0' || asp_req->oaid[0] != '\0' ) && 
                    (asp_req->os_id == MOB_OS_ID_IPHONE || asp_req->os_id == MOB_OS_ID_ANDROID)) {
                need_request_uas_with_deviceid = 1;
            }
        } else {
             if (asp_req->baidu_id[0] == '\0' && asp_req->mob_cuid[0] == '\0' && asp_req->device_id[0] =='\0') {
                return -1;
            }
            if (asp_req->device_id[0] != '\0' && 
                    (asp_req->os_id == MOB_OS_ID_IPHONE || asp_req->os_id == MOB_OS_ID_ANDROID)) {
                need_request_uas_with_deviceid = 1;
            }
        }   
    } else {
        if (asp_req->baidu_id[0] == '\0' && asp_req->mob_cuid[0] == '\0' ) {
            return -1;
        }
    }

    uas_request->mutable_authentication()->set_client_name(UAS_KEY_CLIENT_NAME);
    uas_request->mutable_authentication()->set_password(UAS_KEY_PASSWORD);
    uas_request->set_plugin_name("Merge");
    bsl::string flow_type_sid;
    if (asp_req->is_app_req) {
        flow_type_sid.appendf("%s", "app");
    } else if (asp_req->is_wap_req) {
        flow_type_sid.appendf("%s", "wap");
    } else {
        flow_type_sid.appendf("%s", "unknow-");
    }
    flow_type_sid.appendf("-%d", asp_req->src_id[0]);
    flow_type_sid.appendf("-%s", asp_req->search_id);
    uas_request->mutable_authentication()->set_client_identity(flow_type_sid.c_str());
    CDEBUG_LOG("uas_request set client_identity[%s]", flow_type_sid.c_str());

    bool is_cuid_empty = false;
    if (g_switches_on(uas_req_optimize)) {
        if ('\0' == asp_req->mob_cuid[0]) {
            is_cuid_empty = true;
            CDEBUG_LOG("uas req cuid empty, req with baidu_id[%s]", asp_req->baidu_id);
        } else {
            CDEBUG_LOG("uas req with cuid[%s]", asp_req->mob_cuid);
        }
    }

    if ((!g_switches_on(uas_req_optimize) || is_cuid_empty) &&
            asp_req->baidu_id[0] != '\0') {
        uas_service::UasRequest::Item* request_item_bd = uas_request->add_user_attribute();
        uas_service::UserId* user_id = request_item_bd->mutable_user_id();
        user_id->set_id(asp_req->baidu_id);
        user_id->set_type("baiduid");
        add_request_input_attribute(request_item_bd, UAS_KEY_ATTR_AGE, 0, 1);
        if (g_switches_on(uas_info_update)) {
            add_request_input_attribute(request_item_bd, UAS_KEY_ATTR_AGE_NEW, 0, 1);
        }
        add_request_input_attribute(request_item_bd, UAS_KEY_ATTR_GENDER, 0, 1);
        if (g_switches_on(set_uas_api_update)) {
            uas_condition_check_and_update(request_item_bd); 
        }else{
            add_request_input_attribute(request_item_bd, UAS_KEY_ATTR_INTEREST_LONGTIME, 0, 1);
        }
        if (!g_switches_on(remove_uas_realtime_attrs)) {
            add_request_input_attribute(request_item_bd, UAS_KEY_ATTR_INTEREST_REALTIME, 0, 0);
        }
        add_request_input_attribute(request_item_bd, UAS_KEY_ATTR_FINE_GRAINED, 1, 1);
        add_request_input_attribute(request_item_bd, UAS_KEY_ATTR_INTENT, 1, 1);
        add_request_input_attribute(request_item_bd, UAS_KEY_ATTR_CONSTELLATION, 0, 1);
        add_request_input_attribute(request_item_bd, UAS_KEY_ATTR_TRADE, 0, 1);
        add_request_input_attribute(request_item_bd, UAS_KEY_ATTR_STAGE, 0, 1);
        add_request_input_attribute(request_item_bd, UAS_KEY_ATTR_ASSET, 0, 1);
        add_request_input_attribute(request_item_bd, UAS_KEY_ATTR_NEW_INCOME, 0, 1);
        add_request_input_attribute(request_item_bd, UAS_KEY_ATTR_APPLIST, 1, 1);
        add_request_input_attribute(request_item_bd, UAS_KEY_ATTR_AGEPOINT, 0, 1);
        add_request_input_attribute(request_item_bd, UAS_KEY_ATTR_EDUCATIONAL_LEVEL, 0, 1);
        add_request_input_attribute(request_item_bd, UAS_KEY_ATTR_JOB, 0, 1);
        add_request_input_attribute(request_item_bd, UAS_KEY_ATTR_CONSUMPTION, 0, 1);
        add_request_input_attribute(request_item_bd, UAS_KEY_ATTR_NEW_DEVICEINFO, 1, 1);
        add_request_input_attribute(request_item_bd, UAS_KEY_ATTR_MARRIAGE, 0, 1);
        add_request_input_attribute(request_item_bd, UAS_KEY_ATTR_CONSUM_INTENT, 0, 1);
        add_request_input_attribute(request_item_bd, UAS_KEY_ATTR_VIDEO_PROFILE, 1, 1);
        if(g_switches_on(enable_acgv2_credit_score)){
            add_request_input_attribute(request_item_bd, UAS_KEY_ATTR_ACG_PPD_SCORE, 1, 1);
            add_request_input_attribute(request_item_bd, UAS_KEY_ATTR_ACG_AN_FRAUD_V1, 1, 1);
            add_request_input_attribute(request_item_bd, UAS_KEY_ATTR_ACG_AN_FRAUD_V2, 1, 1);
            add_request_input_attribute(request_item_bd, UAS_KEY_ATTR_ACG_ZA_SCORE, 1, 1);
            add_request_input_attribute(request_item_bd, UAS_KEY_ATTR_ACG_BX_SCORE, 1, 1);
            add_request_input_attribute(request_item_bd, UAS_KEY_ATTR_ACG_WX_SCORE, 1, 1);
            add_request_input_attribute(request_item_bd, UAS_KEY_ATTR_ACG_PERSON_CREDIT, 1, 1);
            add_request_input_attribute(request_item_bd, UAS_KEY_ATTR_ACG_SMALL_BREAK, 1, 1);
            add_request_input_attribute(request_item_bd, UAS_KEY_ATTR_ACG_ZA_FRAUD, 1, 1);
            add_request_input_attribute(request_item_bd, UAS_KEY_ATTR_ACG_AFTER_MID_BREAK, 1, 1);
            add_request_input_attribute(request_item_bd, UAS_KEY_ATTR_ACG_MID_BREAK, 1, 1);
            add_request_input_attribute(request_item_bd, UAS_KEY_ATTR_ACG_JIEXIN_SCORE, 1, 1);
            add_request_input_attribute(request_item_bd, UAS_KEY_ATTR_ACG_HC_JS_SCORE, 1, 1);
        }
    }

    if (asp_req->mob_cuid[0] != '\0') {
        uas_service::UasRequest::Item* request_item_cd = uas_request->add_user_attribute();
        uas_service::UserId* user_id = request_item_cd->mutable_user_id();
        user_id->set_id(asp_req->mob_cuid);
        user_id->set_type("CUID");
        add_request_input_attribute(request_item_cd, UAS_KEY_ATTR_AGE, 0, 1);
        if (g_switches_on(uas_info_update)) {
            add_request_input_attribute(request_item_cd, UAS_KEY_ATTR_AGE_NEW, 0, 1);
        }
        add_request_input_attribute(request_item_cd, UAS_KEY_ATTR_GENDER, 0, 1);
        if (g_switches_on(set_uas_api_update)) {
            uas_condition_check_and_update(request_item_cd); 
        }else{
            add_request_input_attribute(request_item_cd, UAS_KEY_ATTR_INTEREST_LONGTIME, 0, 1);
        }
        if (!g_switches_on(remove_uas_realtime_attrs)) {
            add_request_input_attribute(request_item_cd, UAS_KEY_ATTR_INTEREST_REALTIME, 0, 0);
        }
        add_request_input_attribute(request_item_cd, UAS_KEY_ATTR_FINE_GRAINED, 1, 1);
        add_request_input_attribute(request_item_cd, UAS_KEY_ATTR_INTENT, 1, 1);
        add_request_input_attribute(request_item_cd, UAS_KEY_ATTR_CONSTELLATION, 0, 1);
        add_request_input_attribute(request_item_cd, UAS_KEY_ATTR_TRADE, 0, 1);
        add_request_input_attribute(request_item_cd, UAS_KEY_ATTR_STAGE, 0, 1);
        add_request_input_attribute(request_item_cd, UAS_KEY_ATTR_ASSET, 0, 1);
        add_request_input_attribute(request_item_cd, UAS_KEY_ATTR_NEW_INCOME, 0, 1);
        add_request_input_attribute(request_item_cd, UAS_KEY_ATTR_APPLIST, 1, 1);
        add_request_input_attribute(request_item_cd, UAS_KEY_ATTR_AGEPOINT, 0, 1);
        add_request_input_attribute(request_item_cd, UAS_KEY_ATTR_EDUCATIONAL_LEVEL, 0, 1);
        add_request_input_attribute(request_item_cd, UAS_KEY_ATTR_JOB, 0, 1);
        add_request_input_attribute(request_item_cd, UAS_KEY_ATTR_CONSUMPTION, 0, 1);
        add_request_input_attribute(request_item_cd, UAS_KEY_ATTR_NEW_DEVICEINFO, 1, 1);
        add_request_input_attribute(request_item_cd, UAS_KEY_ATTR_MARRIAGE, 0, 1);
        add_request_input_attribute(request_item_cd, UAS_KEY_ATTR_CONSUM_INTENT, 0, 1);
        add_request_input_attribute(request_item_cd, UAS_KEY_ATTR_VIDEO_PROFILE, 1, 1);
        if(g_switches_on(enable_acgv2_credit_score)){
            add_request_input_attribute(request_item_cd, UAS_KEY_ATTR_ACG_PPD_SCORE, 1, 1);
            add_request_input_attribute(request_item_cd, UAS_KEY_ATTR_ACG_AN_FRAUD_V1, 1, 1);
            add_request_input_attribute(request_item_cd, UAS_KEY_ATTR_ACG_AN_FRAUD_V2, 1, 1);
            add_request_input_attribute(request_item_cd, UAS_KEY_ATTR_ACG_ZA_SCORE, 1, 1);
            add_request_input_attribute(request_item_cd, UAS_KEY_ATTR_ACG_BX_SCORE, 1, 1);
            add_request_input_attribute(request_item_cd, UAS_KEY_ATTR_ACG_WX_SCORE, 1, 1);
            add_request_input_attribute(request_item_cd, UAS_KEY_ATTR_ACG_PERSON_CREDIT, 1, 1);
            add_request_input_attribute(request_item_cd, UAS_KEY_ATTR_ACG_SMALL_BREAK, 1, 1);
            add_request_input_attribute(request_item_cd, UAS_KEY_ATTR_ACG_ZA_FRAUD, 1, 1);
            add_request_input_attribute(request_item_cd, UAS_KEY_ATTR_ACG_AFTER_MID_BREAK, 1, 1);
            add_request_input_attribute(request_item_cd, UAS_KEY_ATTR_ACG_MID_BREAK, 1, 1);
            add_request_input_attribute(request_item_cd, UAS_KEY_ATTR_ACG_JIEXIN_SCORE, 1, 1);
            add_request_input_attribute(request_item_cd, UAS_KEY_ATTR_ACG_HC_JS_SCORE, 1, 1);
        }
    }

    if (need_request_uas_with_deviceid) {
        uas_service::UasRequest::Item* request_item_cd = uas_request->add_user_attribute();
        if (request_item_cd != NULL) {
            uas_service::UserId* user_id = request_item_cd->mutable_user_id();
            if (user_id != NULL) {
                if (asp_req->os_id == MOB_OS_ID_IPHONE) {
                    user_id->set_id(asp_req->idfa);
                    user_id->set_type("IDFA");
                    CDEBUG_LOG("request_uas with IDFA = [%s]", asp_req->idfa);
                } else if (asp_req->os_id == MOB_OS_ID_ANDROID) {
                        
                    if (g_switches_on(uas_bes_oaid)) {
                        if (asp_req->imei[0] != '\0') {
                            user_id->set_id(asp_req->imei);
                            user_id->set_type("IMEI");
                            CDEBUG_LOG("request_uas with IMEI under uas_bes_oaid on = [%s]", asp_req->imei);
                        }else{
                            user_id->set_id(asp_req->oaid);
                            user_id->set_type("OAID");
                            CDEBUG_LOG("request_uas with OAID = [%s]", asp_req->oaid);
                        }
                    }else{
                        user_id->set_id(asp_req->imei);
                        user_id->set_type("IMEI");
                        CDEBUG_LOG("request_uas with IMEI = [%s]", asp_req->imei);
                    }
                } else {
                    return -1;
                }
                add_request_input_attribute(request_item_cd, UAS_KEY_ATTR_AGE, 0, 1);
                if (g_switches_on(uas_info_update)) {
                    add_request_input_attribute(request_item_cd, UAS_KEY_ATTR_AGE_NEW, 0, 1);
                }
                add_request_input_attribute(request_item_cd, UAS_KEY_ATTR_GENDER, 0, 1);
                if (g_switches_on(set_uas_api_update)) {
                    uas_condition_check_and_update(request_item_cd); 
                } else {
                    add_request_input_attribute(request_item_cd, UAS_KEY_ATTR_INTEREST_LONGTIME, 0, 1);
                }
                if (!g_switches_on(remove_uas_realtime_attrs)) {
                    add_request_input_attribute(request_item_cd, UAS_KEY_ATTR_INTEREST_REALTIME, 0, 0);
                }
                add_request_input_attribute(request_item_cd, UAS_KEY_ATTR_FINE_GRAINED, 1, 1);
                add_request_input_attribute(request_item_cd, UAS_KEY_ATTR_INTENT, 1, 1);
                add_request_input_attribute(request_item_cd, UAS_KEY_ATTR_CONSTELLATION, 0, 1);
                add_request_input_attribute(request_item_cd, UAS_KEY_ATTR_TRADE, 0, 1);
                add_request_input_attribute(request_item_cd, UAS_KEY_ATTR_STAGE, 0, 1);
                add_request_input_attribute(request_item_cd, UAS_KEY_ATTR_ASSET, 0, 1);
                add_request_input_attribute(request_item_cd, UAS_KEY_ATTR_NEW_INCOME, 0, 1);
                add_request_input_attribute(request_item_cd, UAS_KEY_ATTR_APPLIST, 1, 1);
                add_request_input_attribute(request_item_cd, UAS_KEY_ATTR_AGEPOINT, 0, 1);
                add_request_input_attribute(request_item_cd, UAS_KEY_ATTR_EDUCATIONAL_LEVEL, 0, 1);
                add_request_input_attribute(request_item_cd, UAS_KEY_ATTR_JOB, 0, 1);
                add_request_input_attribute(request_item_cd, UAS_KEY_ATTR_CONSUMPTION, 0, 1);
                add_request_input_attribute(request_item_cd, UAS_KEY_ATTR_NEW_DEVICEINFO, 1, 1);
                add_request_input_attribute(request_item_cd, UAS_KEY_ATTR_MARRIAGE, 0, 1);
                add_request_input_attribute(request_item_cd, UAS_KEY_ATTR_CONSUM_INTENT, 0, 1);
                add_request_input_attribute(request_item_cd, UAS_KEY_ATTR_VIDEO_PROFILE, 1, 1);
                if(g_switches_on(enable_acgv2_credit_score)){
                    add_request_input_attribute(request_item_cd, UAS_KEY_ATTR_ACG_PPD_SCORE, 1, 1);
                    add_request_input_attribute(request_item_cd, UAS_KEY_ATTR_ACG_AN_FRAUD_V1, 1, 1);
                    add_request_input_attribute(request_item_cd, UAS_KEY_ATTR_ACG_AN_FRAUD_V2, 1, 1);
                    add_request_input_attribute(request_item_cd, UAS_KEY_ATTR_ACG_ZA_SCORE, 1, 1);
                    add_request_input_attribute(request_item_cd, UAS_KEY_ATTR_ACG_BX_SCORE, 1, 1);
                    add_request_input_attribute(request_item_cd, UAS_KEY_ATTR_ACG_WX_SCORE, 1, 1);
                    add_request_input_attribute(request_item_cd, UAS_KEY_ATTR_ACG_PERSON_CREDIT, 1, 1);
                    add_request_input_attribute(request_item_cd, UAS_KEY_ATTR_ACG_SMALL_BREAK, 1, 1);
                    add_request_input_attribute(request_item_cd, UAS_KEY_ATTR_ACG_ZA_FRAUD, 1, 1);
                    add_request_input_attribute(request_item_cd, UAS_KEY_ATTR_ACG_AFTER_MID_BREAK, 1, 1);
                    add_request_input_attribute(request_item_cd, UAS_KEY_ATTR_ACG_MID_BREAK, 1, 1);
                    add_request_input_attribute(request_item_cd, UAS_KEY_ATTR_ACG_JIEXIN_SCORE, 1, 1);
                    add_request_input_attribute(request_item_cd, UAS_KEY_ATTR_ACG_HC_JS_SCORE, 1, 1);
                }
            }
        }
    }

    const SrcInfoDesc* src_info = PD()->get_src_info_conf(asp_req->src_id[0]);
    if (src_info) {
        const UasDataSourceProduct* uas_data_source_product = 
            PD()->get_uas_data_source_product(src_info->flow_type(),src_info->product_type());
        if (uas_data_source_product) {
            uas_request->set_data_source(uas_data_source_product->data_source().c_str());
            CDEBUG_LOG("flow_type[%d] product[%d] add uas_data_source[%s]",
                    src_info->flow_type(), src_info->product_type(), uas_data_source_product->data_source().c_str());
        }
    }
    CDEBUG_LOG("uas_request[%s]", uas_request->DebugString().c_str());
    return 0;
}

int UasProcessModule::get_uas_response_item(QueryContext* q_ctx,
        const uas_service::UasResponse* uas_response, uas_service::UasResponse::Item& res_item) {
    if (q_ctx == NULL || uas_response == NULL) {
        CWARNING_LOG("q_ctx or uas_response is NULL");
        return -1;
    }
    
    ThreadData& td = TD(q_ctx);
    for (int idx = 0; idx < uas_response->user_attribute_size(); ++idx) {
        const uas_service::UasResponse::Item& user_attribute_item = uas_response->user_attribute(idx);
        if (user_attribute_item.has_user_id()) {
            const uas_service::UserId& user_id = user_attribute_item.user_id();
            if (user_id.has_type()) {
                if (user_id.type().compare("CUID") == 0 || user_id.type().compare("cuid") == 0) {
                    td.uas_type |= CuidUasType;
                } else if (user_id.type().compare("BAIDUID") == 0 || user_id.type().compare("baiduid") == 0) {
                    td.uas_type |= BaiduidUasType;
                } else if (user_id.type().compare("IDFA") == 0 || user_id.type().compare("idfa") == 0) {
                    td.uas_type |= IdfaUasType;
                } else if (user_id.type().compare("IMEI") == 0 || user_id.type().compare("imei") == 0) {
                    td.uas_type |= ImeiUasType;
                } else if (user_id.type().compare("USERID") == 0 || user_id.type().compare("userid") == 0) {
                    td.uas_type |= UseridUasType;
                } else if (user_id.type().compare("OAID") == 0 || user_id.type().compare("oaid") == 0) {
                    td.uas_type |= OaidUasType;
                }
            }
        }
    }
    CDEBUG_LOG("uas_type = [%u]", td.uas_type);

    // 1. 使用cuid返回的数据
    for (int idx = 0; idx < uas_response->user_attribute_size(); ++idx) {
        const uas_service::UasResponse::Item& user_attribute_item = uas_response->user_attribute(idx);
        if (user_attribute_item.has_user_id()) {
            const uas_service::UserId& user_id = user_attribute_item.user_id();
            if (user_id.has_type() &&
                (user_id.type().compare("CUID") == 0 || user_id.type().compare("cuid") == 0)) {
                res_item = uas_response->user_attribute(idx);
                CDEBUG_LOG("get uas cuid response data");
                if (user_id.has_id()) {
                    td.uas_user_id = user_id.id();
                }
                CDEBUG_LOG("get uas response through cuid type [%u], id [%s]", td.uas_type, td.uas_user_id.c_str());
                return 0;
            }
        }
    }
    // 2. 使用baiduid返回的数据
    for (int idx = 0; idx < uas_response->user_attribute_size(); ++idx) {
        const uas_service::UasResponse::Item& user_attribute_item = uas_response->user_attribute(idx);
        if (user_attribute_item.has_user_id()) {
            const uas_service::UserId& user_id = user_attribute_item.user_id();
            if (user_id.has_type() &&
                (user_id.type().compare("BAIDUID") == 0 || user_id.type().compare("baiduid") == 0)) {
                res_item = uas_response->user_attribute(idx);
                CDEBUG_LOG("get uas baiduid response data");
                if (user_id.has_id()) {
                    td.uas_user_id = user_id.id();
                }
                CDEBUG_LOG("get uas response through baiduid type [%u], id [%s]", td.uas_type, td.uas_user_id.c_str());
                return 0;
            }
        }
    }

    // 3. 使用deviceid返回的数据
    for (int idx = 0; idx < uas_response->user_attribute_size(); ++idx) {
        const uas_service::UasResponse::Item& user_attribute_item = uas_response->user_attribute(idx);
        if (user_attribute_item.has_user_id()) {
            const uas_service::UserId& user_id = user_attribute_item.user_id();
            if (user_id.has_type()) {
                if (user_id.type().compare("IDFA") == 0 || user_id.type().compare("idfa") == 0) {
                    res_item = uas_response->user_attribute(idx);
                    CDEBUG_LOG("get uas idfa response data");
                    if (user_id.has_id()) {
                        td.uas_user_id = user_id.id();
                    }
                    CDEBUG_LOG("get uas response through idfa type [%u], id [%s]", td.uas_type, td.uas_user_id.c_str());
                    return 0;
                }
                if (user_id.type().compare("IMEI") == 0 || user_id.type().compare("imei") == 0) {
                    res_item = uas_response->user_attribute(idx);
                    CDEBUG_LOG("get uas imei response data");
                    if (user_id.has_id()) {
                        td.uas_user_id = user_id.id();
                    }
                    CDEBUG_LOG("get uas response through imei type [%u], id [%s]", td.uas_type, td.uas_user_id.c_str());
                    return 0;
                }
                if (user_id.type().compare("OAID") == 0 || user_id.type().compare("oaid") == 0) {
                    res_item = uas_response->user_attribute(idx);
                    CDEBUG_LOG("get uas oaid response data");
                    if (user_id.has_id()) {
                        td.uas_user_id = user_id.id();
                    }
                    CDEBUG_LOG("get uas response through oaid type [%u], id [%s]", td.uas_type, td.uas_user_id.c_str());
                    return 0;
                }
            }
        }
    }


    return -1;
}

char UAS_APPLIST_FREQ[] = "uas_applist_freq";
int UasProcessModule::parse_applist_ext_freq(
        im::remix::QueryContext* q_ctx,
        wise_dt_attr_info_t* result,
        const char* applist_value) {
    CHECK_WARNING_RETURN(q_ctx != NULL && result != NULL && applist_value != NULL);
    try {
        bsl::ResourcePool* p_resource_pool = REQ_RP(q_ctx);
        bsl::var::GBKJsonDeserializer jd(*p_resource_pool);
        bsl::var::IVar& json_dict = jd.deserialize(applist_value);

        bsl::var::IVar::dict_iterator iterator = json_dict.dict_begin();
        std::vector<uint64_t> applist_hfreq_vec;
        uint32_t applist_hfreq_size = 3;
        uint32_t applist_lfreq_size = 5;
        applist_hfreq_vec.reserve(applist_hfreq_size);
        uint32_t applist_hfreq_cnt = 0;
        while (applist_hfreq_cnt < 3) {
            applist_hfreq_vec.emplace_back(0);
            ++applist_hfreq_cnt;
        }
        std::vector<uint64_t> applist_lfreq_vec;
        applist_lfreq_vec.reserve(applist_lfreq_size);
        uint64_t lfreq_flag = 0;
        for (; iterator != json_dict.dict_end(); ++iterator) {
            const bsl::string& id_key = iterator->key();
            if (!id_key.empty() && !json_dict[id_key].get("APPLIST").is_null()) {
                bsl::var::IVar& json_applist = json_dict[id_key]["APPLIST"];
                bsl::var::IVar::dict_iterator iter = json_applist.dict_begin();
                for (; iter != json_applist.dict_end(); ++iter) {
                    const bsl::string& app_name = iter->key();
                    if (!app_name.empty()) {
                        feedas::dict::UasApplistFreq appfreq;
                        if (MDict::seek<UAS_APPLIST_FREQ, dict::UasApplistFreq>(
                            app_name.c_str(), &appfreq) == xbuiltin::RESULT_FOUND){
                            CDEBUG_LOG("get freq list app name[%s]", app_name.c_str());
                            uint32_t app_freq_level = appfreq.freq_level();
                            uint16_t app_freq_index = appfreq.freq_index();
                            CDEBUG_LOG("app freq_leve[%u]", app_freq_level);
                            CDEBUG_LOG("app freq_index[%u]", app_freq_index);
                            if (app_freq_level == ApplistHighFreq) {
                                uint64_t h_num = app_freq_index / 64;
                                uint64_t h_index = app_freq_index % 64;
                                uint64_t hfreq_vec_index = 2 - h_num;
                                if (hfreq_vec_index >= 0 && hfreq_vec_index <= applist_hfreq_vec.size() - 1) {
                                    applist_hfreq_vec[hfreq_vec_index] += pow(2, h_index);
                                }
                            } else if (app_freq_level == ApplistLowFreq) {
                                if (lfreq_flag == APPLIST_LFREQ_VEC_INIT) {
                                    uint64_t pow_num = pow(2, (3 - lfreq_flag) * 16);
                                    uint64_t lfreq_num = pow_num * app_freq_index;
                                    applist_lfreq_vec.emplace_back(lfreq_num);
                                    CDEBUG_LOG("dt_applist_lfreq [%u] add [%lu] app_freq_index[%u]", lfreq_flag, lfreq_num, app_freq_index);
                                } else {
                                    uint64_t lfreq_vector_size = applist_lfreq_vec.size();
                                    uint64_t lfreq_num = applist_lfreq_vec[lfreq_vector_size - 1];
                                    uint64_t pow_num = pow(2, (3 - lfreq_flag) * 16);
                                    uint64_t add_num = pow_num * app_freq_index;
                                    lfreq_num += add_num;
                                    applist_lfreq_vec[lfreq_vector_size - 1] = lfreq_num;
                                    CDEBUG_LOG("dt_applist_lfreq pow_num[%u], add_num[%u], lfreq_num[%u]", pow_num, add_num, lfreq_num);
                                    CDEBUG_LOG("dt_applist_lfreq [%u] add [%lu] app_freq_index[%u]", lfreq_flag, lfreq_num, app_freq_index);
                                }
                                lfreq_flag += 1;
                                lfreq_flag = lfreq_flag % 4;
                            }
                        } else {
                            CDEBUG_LOG("not find app name[%s] in dict", app_name.c_str());
                        }
                    } else {
                        CDEBUG_LOG("empty app_name");
                        continue;
                    }
                }
            }
        }
        CDEBUG_LOG("applist_hfreq_vector size is [%u]", applist_hfreq_vec.size());
        CDEBUG_LOG("applist_lfreq_vector size is [%u]", applist_lfreq_vec.size());
        for (int i = 0; i < applist_hfreq_vec.size(); i++) {
            result->dt_applist_hfreq_vector.emplace_back(applist_hfreq_vec[i]);
        }
        for (int i = 0; i < applist_lfreq_vec.size(); i++) {
            result->dt_applist_lfreq_vector.emplace_back(applist_lfreq_vec[i]);
        }
    } catch (const bsl::Exception &cre) {
        CWARNING_LOG("bsl except msg:%s", cre.what());
        CWARNING_LOG("bsl except stack:%s", cre.stack());
        return -1;
    } catch (const std::exception &cre) {
        CWARNING_LOG("std except msg:%s", cre.what());
        return -1;
    } catch (...) {
        CWARNING_LOG("other except");
        return -1;
    }
    return 0;
}



char DT_APPLIST_NEW_WHITELIST[] = "dt_applist_new_whitelist";
int UasProcessModule::parse_applist_new(
        im::remix::QueryContext* q_ctx,
        wise_dt_attr_info_t* result,
        const char* applist_value) {

    CHECK_WARNING_RETURN(q_ctx != NULL && result != NULL && applist_value != NULL);
    try {
        bsl::ResourcePool* p_resource_pool = REQ_RP(q_ctx);
        bsl::var::GBKJsonDeserializer jd(*p_resource_pool);
        bsl::var::IVar& json_dict = jd.deserialize(applist_value); 

        // search all APPLIST
        std::vector<bsl::string> dt_applist_new_vector;
        bsl::var::IVar::dict_iterator iterator = json_dict.dict_begin();
        for (; iterator != json_dict.dict_end(); ++iterator) {
            const bsl::string& id_key = iterator->key();
            if (!id_key.empty() && !json_dict[id_key].get("APPLIST").is_null()) {
                bsl::var::IVar& json_applist = json_dict[id_key]["APPLIST"];
                bsl::var::IVar::dict_iterator iter = json_applist.dict_begin();
                for (; iter != json_applist.dict_end(); ++iter) {
                    char final_app_name[MAX_APP_NAME_LENGTH];
                    final_app_name[0] = '\0';
                    const bsl::string& app_name = iter->key();
                    if (!app_name.empty()) {
                        snprintf(final_app_name, MAX_APP_NAME_LENGTH, "%s", app_name.c_str());
                        CDEBUG_LOG("app name[%s]", app_name.c_str());
                    }
                    else {
                        CDEBUG_LOG("empty app_name");
                        continue;
                    }

                    const bsl::var::IVar& app_detail = iter->value();
                    if (!app_detail["TYPE"].is_null() &&
                        app_detail["TYPE"].to_uint32() == 1) {
                        CDEBUG_LOG("app name[%s] is filtered by type", app_name.c_str());
                        continue;
                    }

                    feedas::dict::DtApplistWhitelist res;
                    if (MDict::seek<DT_APPLIST_NEW_WHITELIST, dict::DtApplistWhitelist>(
                        final_app_name, &res) == xbuiltin::RESULT_FOUND) {
                        CDEBUG_LOG("get whitelist app name[%s]", final_app_name);
                        std::vector<bsl::string>::iterator dt_applist_new_vector_iter;
                        dt_applist_new_vector_iter = std::find(dt_applist_new_vector.begin(), dt_applist_new_vector.end(), final_app_name);
                        if (dt_applist_new_vector_iter == dt_applist_new_vector.end()) {
                            dt_applist_new_vector.push_back(final_app_name);
                            CDEBUG_LOG("put app name[%s] into dt_applist_new_vector", final_app_name);
                        } else {
                            CDEBUG_LOG("app name[%s] already in dt_applist_new_vector", final_app_name);
                        }
                    }
                    else {
                        CDEBUG_LOG("app name[%s] is not in DtApplistWhitelist", final_app_name);
                    }
                }
            } 
        }
        CDEBUG_LOG("dt_applist_new_vector size is [%u]", dt_applist_new_vector.size());
        for (int i = 0; i < dt_applist_new_vector.size(); i++) {
            if (i == 0) {
                result->dt_applist_new.appendf("%s", dt_applist_new_vector[i].c_str());
            } else if (i < MAX_DT_APPLIST_NEW_NUM) {
                result->dt_applist_new.appendf("#%s", dt_applist_new_vector[i].c_str());
            }
            CDEBUG_LOG("index [%d], and set [%s] to dt_applist_new", i, dt_applist_new_vector[i].c_str());
        }
        if (result->dt_applist_new.size() <= 0) result->dt_applist_new = "-";
 
    } catch (const bsl::Exception &cre) {
        CWARNING_LOG("bsl except msg:%s", cre.what());
        CWARNING_LOG("bsl except stack:%s", cre.stack());
        return -1;
    } catch (const std::exception &cre) {
        CWARNING_LOG("std except msg:%s", cre.what());
        return -1;
    } catch (...) {
        CWARNING_LOG("other except");
        return -1;
    }

    return 0;
}

int UasProcessModule::parse_applist(
        im::remix::QueryContext* q_ctx,
        wise_dt_attr_info_t* result,
        const char* applist_value) {
    CHECK_WARNING_RETURN(q_ctx != NULL && result != NULL && applist_value != NULL);
    try {
        bsl::ResourcePool* p_resource_pool = REQ_RP(q_ctx);
        bsl::var::GBKJsonDeserializer jd(*p_resource_pool);
        bsl::var::IVar& json_dict = jd.deserialize(applist_value); 

        aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;

        //search applist json by cuid, imei or idfa
        bsl::string applist_key;
        bsl::string cuid_key;
        cuid_key.appendf("cuid%s", aspreq_data.mob_cuid);
        CDEBUG_LOG("request applist json by cuid[%s]", aspreq_data.mob_cuid);

        bsl::var::IVar& cuid_applist = json_dict.get(cuid_key);
        if (!cuid_applist.is_null() &&
                !cuid_applist.get("APPLIST").is_null()) {
            applist_key = cuid_key;
            CDEBUG_LOG("search applist json by cuid[%s] success", cuid_key.c_str());
        } else if (MOB_OS_ID_ANDROID == aspreq_data.os_id) {
            if (g_switches_on(uas_bes_oaid)) {
                if (aspreq_data.device_id[0] != '\0') {
                    bsl::string imei_key;
                    imei_key.appendf("imei%s", aspreq_data.device_id);
                    CDEBUG_LOG("request applist json by imei[%s]", aspreq_data.device_id);
                    bsl::var::IVar& imei_applist = json_dict.get(imei_key);
                    if (!imei_applist.is_null() &&
                        !imei_applist.get("APPLIST").is_null()) {
                        applist_key = imei_key;
                        CDEBUG_LOG("search applist json by imei[%s] success", imei_key.c_str());
                    }
                } else {
                    bsl::string oaid_key;
                    oaid_key.appendf("oaid%s", aspreq_data.oaid);
                    CDEBUG_LOG("request applist json by oaid[%s]", aspreq_data.oaid);
                    bsl::var::IVar& oaid_applist = json_dict.get(oaid_key);
                    if (!oaid_applist.is_null() &&
                        !oaid_applist.get("APPLIST").is_null()) {
                        applist_key = oaid_key;
                        CDEBUG_LOG("search applist json by oaid[%s] success", oaid_key.c_str());
                        CDEBUG_LOG("search applist json by oaid[%s] success", oaid_key.c_str());
                    }
                }
            } else {
                bsl::string imei_key;
                imei_key.appendf("imei%s", aspreq_data.device_id);
                bsl::var::IVar& imei_applist = json_dict.get(imei_key);
                if (!imei_applist.is_null() &&
                    !imei_applist.get("APPLIST").is_null()) {
                    applist_key = imei_key;
                    CDEBUG_LOG("search applist json by imei[%s] success", imei_key.c_str());
                }
            }
        } else if (MOB_OS_ID_IPHONE == aspreq_data.os_id) {
            bsl::string idfa_key;
            idfa_key.appendf("idfa%s", aspreq_data.device_id);
            bsl::var::IVar& idfa_applist = json_dict.get(idfa_key);
            if (!idfa_applist.is_null() &&
                    !idfa_applist.get("APPLIST").is_null()) {
                applist_key = idfa_key;
                CDEBUG_LOG("search applist json by idfa[%s] success", idfa_key.c_str());
            }
        }

        //parse applist
        if (g_switches_on(fix_dt_applist_key)) {
            bsl::var::IVar::dict_iterator iterator = json_dict.dict_begin();
            std::set<bsl::string> appname_set;
            for (; iterator != json_dict.dict_end(); ++iterator) {
                const bsl::string& id_key = iterator->key();
                CDEBUG_LOG("search applist json by key[%s]", id_key.c_str());
                if (!id_key.empty() && !json_dict[id_key].get("APPLIST").is_null()) {
                    bsl::var::IVar& json_applist = json_dict[id_key]["APPLIST"];

                    push_dt_app_info(json_applist, result, appname_set);
                }
            }
        } else {
            if (!applist_key.empty()) {
                bsl::var::IVar& json_applist = json_dict[applist_key]["APPLIST"];
                std::set<bsl::string> appname_set;
    
                push_dt_app_info(json_applist, result, appname_set);
            } else {
                CDEBUG_LOG("search applist json fail"); 
            }
        }

    } catch (const bsl::Exception &cre) {
        CWARNING_LOG("bsl except msg:%s", cre.what());
        CWARNING_LOG("bsl except stack:%s", cre.stack());
        return -1;
    } catch (const std::exception &cre) {
        CWARNING_LOG("std except msg:%s", cre.what());
        return -1;
    } catch (...) {
        CWARNING_LOG("other except");
        return -1;
    }

    return 0;
}

int UasProcessModule::push_dt_app_info(
        bsl::var::IVar& json_applist,
        wise_dt_attr_info_t* result,
        std::set<bsl::string>& appname_set) {
    bsl::var::IVar::dict_iterator iter = json_applist.dict_begin();

    CDEBUG_LOG("enter push_dt_app_info success");
    for (; iter != json_applist.dict_end(); ++iter) {
        dt_app_info_t app_info;

        const bsl::string& app_name = iter->key();
        if (!app_name.empty()) {
            snprintf(app_info.app_name, MAX_APP_NAME_LENGTH, "%s", app_name.c_str());
            CDEBUG_LOG("app name[%s]", app_name.c_str());
        }
        else {
            CDEBUG_LOG("empty app_name");
            continue;
        }

        const bsl::var::IVar& app_detail = iter->value();
        if (!app_detail["RECENT_USE_FREQUENCEY"].is_null() &&
                app_detail["RECENT_USE_FREQUENCEY"].is_number()) {
            app_info.recent_use_frequency = app_detail["RECENT_USE_FREQUENCEY"].to_uint32();
            CDEBUG_LOG("app recent use frequency[%d]", app_info.recent_use_frequency);
        }

        if (!app_detail["LAST_IN"].is_null() &&
                app_detail["LAST_IN"].is_number()) {
            app_info.last_in = app_detail["LAST_IN"].to_uint64();
            CDEBUG_LOG("app last in[%ld]", app_info.last_in);
        }

        if (!app_detail["LAST_USE"].is_null() &&
                app_detail["LAST_USE"].is_string()) {
            snprintf(app_info.last_use, MAX_APP_LAST_USE_TIME_LENGTH,
                    "%s", app_detail["LAST_USE"].c_str());
            CDEBUG_LOG("app last use[%s]", app_info.last_use);
        }

        if (!app_detail["PACKAGE_NAME"].is_null() &&
                app_detail["PACKAGE_NAME"].is_array()) {
            const bsl::var::IVar& package_name = app_detail["PACKAGE_NAME"];
            for (size_t pkg_idx = 0; pkg_idx < package_name.size(); ++pkg_idx) {
                std::string package_item = package_name[pkg_idx].c_str();
                app_info.package_name.emplace_back(package_item);
                CDEBUG_LOG("app package name[%s]", package_item.c_str());
            }
        }

        if (g_switches_on(app_entity)) {
            if (!app_detail["INSTALL_ACTION"].is_null() &&
                    app_detail["INSTALL_ACTION"].is_number()) {
                app_info.install_timestamp = app_detail["INSTALL_ACTION"].to_uint32();
                CDEBUG_LOG("app install_timestamp [%u]", app_info.install_timestamp);
            }
        }

        if (g_switches_on(add_dt_applist_re_dupl)) {
            if (appname_set.count(app_name)) {
                continue;
            } else {
                appname_set.insert(app_name);
            }
        }

        result->dt_applist.emplace_back(app_info);
    }

    return 0;
}

int UasProcessModule::parse_deviceinfo(
        im::remix::QueryContext* q_ctx,
        wise_dt_attr_info_t* result,
        const char* deviceinfo_value) {
    CHECK_WARNING_RETURN(q_ctx != NULL && result != NULL && deviceinfo_value != NULL);
    try {
        bsl::ResourcePool* p_resource_pool = REQ_RP(q_ctx);
        bsl::var::GBKJsonDeserializer jd(*p_resource_pool);
        bsl::var::IVar& json_dict = jd.deserialize(deviceinfo_value);
        bsl::string deviceinfo;
        deviceinfo.appendf("%s#%s,",json_dict["brand"].to_string().c_str(),
        json_dict["model"].to_string().c_str());
        if (result->dt_deviceinfo.size() + deviceinfo.size() < MAX_DT_DEVICEINFO_SIZE) {
            result->dt_deviceinfo.appendf("%s",deviceinfo.c_str());
        }
    } catch (const bsl::Exception &cre) {
        CWARNING_LOG("bsl except msg:%s", cre.what());
        CWARNING_LOG("bsl except stack:%s", cre.stack());
        return -1;
    } catch (const std::exception &cre) {
        CWARNING_LOG("std except msg:%s", cre.what());
        return -1;
    } catch (...) {
        CWARNING_LOG("other except");
        return -1;
    }
    return 0;
}

int UasProcessModule::parse_video_profile_info(
        im::remix::QueryContext* q_ctx,
        wise_dt_attr_info_t* result,
        uas_service::UasResponse::Item& uas_res_item) {
        CHECK_WARNING_RETURN(q_ctx != NULL && result != NULL);
        if (uas_res_item.video_profile_attribute_size() < 1) {
            CDEBUG_LOG("video_profile_attribute_size is 0");
            return 0;
        }
        try {
            const ::baidu::erised::profile::VideoProfile& uas_video_profile = uas_res_item.video_profile_attribute(0);
            if (uas_video_profile.attentions_size() > 0) {
                std::set<uint32_t> timestamp_set;
                std::set<uint64_t> gapday_set;
                time_t cur_time = time(NULL);
                uint64_t cur_time_sec = static_cast<uint64_t>(cur_time);
                if (FLAGS_bda_test) {
                    cur_time_sec = 1578541689;
                } 
                std::vector<video_profile_tag_t> video_profile_vector;
                for (int i = 0; i < uas_video_profile.attentions_size(); ++i) {
                    const ::baidu::erised::profile::Tag& video_profile_tag_info = uas_video_profile.attentions(i);
                    if (video_profile_tag_info.has_weight() && video_profile_tag_info.has_last_ts()) {
                        float tmp_weight = video_profile_tag_info.weight();
                        uint32_t tmp_ts = video_profile_tag_info.last_ts();
                        const std::string tag_str = video_profile_tag_info.tag();
                        video_profile_tag_t temp_tag;
                        temp_tag.tag = tag_str;
                        temp_tag.weight = tmp_weight;
                        temp_tag.ts = tmp_ts;
                        video_profile_vector.push_back(temp_tag);
                        timestamp_set.insert(tmp_ts);
                        uint64_t tag_time_sec = static_cast<uint64_t>(tmp_ts); 
                        uint64_t gapday = (cur_time_sec - tag_time_sec) / SEC_OF_DAY;
                        gapday_set.insert(gapday);
                    } 
                }
                std::sort(video_profile_vector.begin(), video_profile_vector.end(), uas_video_profile_tag_sort_by_weight); 
                for (int i = 0; i < video_profile_vector.size(); ++i) {
                    if (i < VIDEO_PROFILE_TOP_TAG_NUM) {
                        if (i == 0) {
                            result->video_profile_truncate_tag.appendf("%s", video_profile_vector[i].tag.c_str());
                            result->video_profile_truncate.appendf("%s#%s#%s", 
                                    video_profile_vector[i].tag.c_str(),
                                    std::to_string(video_profile_vector[i].weight).c_str(),
                                    std::to_string(video_profile_vector[i].ts).c_str());
                        } else {
                            result->video_profile_truncate_tag.appendf("%%02%s", video_profile_vector[i].tag.c_str()); 
                            result->video_profile_truncate.appendf("%%02%s#%s#%s",
                                    video_profile_vector[i].tag.c_str(),
                                    std::to_string(video_profile_vector[i].weight).c_str(),
                                    std::to_string(video_profile_vector[i].ts).c_str());
                        }
                    }
                }
                if (timestamp_set.size() > 0) {
                    std::map<int, int> weekday_clks_map;
                    std::map<int, int> daytime_clks_map;
                    for (std::set<uint32_t>::iterator it = timestamp_set.begin(); it != timestamp_set.end(); ++it) {
                        struct tm _tm;
                        struct tm* tag_time_tm = NULL;
                        time_t tag_time_t = static_cast<time_t>(*it);
                        tag_time_tm = (g_switches_on(use_localtime_r) ? localtime_r(&tag_time_t, &_tm) : localtime(&tag_time_t));
                        if (tag_time_tm == NULL) {
                            CFATAL_LOG("tag_time_tm[%p] is null", tag_time_tm);
                            return -1;
                        }
                        if (weekday_clks_map.find(tag_time_tm->tm_wday) != weekday_clks_map.end()) {
                            weekday_clks_map[tag_time_tm->tm_wday]++;
                        } else {
                            weekday_clks_map[tag_time_tm->tm_wday] = 1;
                        }
                        if (daytime_clks_map.find((tag_time_tm->tm_hour / VIDEO_PROFILE_HOUR_INTERVAL)) != daytime_clks_map.end()) {
                            daytime_clks_map[(tag_time_tm->tm_hour / VIDEO_PROFILE_HOUR_INTERVAL)]++;
                        } else {
                            daytime_clks_map[(tag_time_tm->tm_hour / VIDEO_PROFILE_HOUR_INTERVAL)] = 1;
                        }
                    }
                    for (std::map<int, int>::iterator it = weekday_clks_map.begin(); it != weekday_clks_map.end(); ++it) {
                        if (it == weekday_clks_map.begin()) {
                            result->video_profile_weekday_clks.appendf("%s:%s",
                                                                            std::to_string(it->first).c_str(),
                                                                            std::to_string(it->second).c_str());
                        } else {
                            result->video_profile_weekday_clks.appendf("%%02%s:%s", 
                                                                            std::to_string(it->first).c_str(), 
                                                                            std::to_string(it->second).c_str());
                        }
                    }
                    for (std::map<int, int>::iterator it = daytime_clks_map.begin(); it != daytime_clks_map.end(); ++it) {
                        if (it == daytime_clks_map.begin()) {
                            result->video_profile_daytime_clks.appendf("%s:%s", 
                                                                            std::to_string(it->first).c_str(), 
                                                                            std::to_string(it->second).c_str());
                        } else {
                            result->video_profile_daytime_clks.appendf("%%02%s:%s", 
                                                                            std::to_string(it->first).c_str(), 
                                                                            std::to_string(it->second).c_str());
                        }
                    }

                } else {
                    CDEBUG_LOG("timestamp_size is 0");
                }
                if (gapday_set.size() > 0) {
                    std::map<uint64_t, int> gapday_clks_map;
                    for (std::set<uint64_t>::iterator it = gapday_set.begin(); it != gapday_set.end(); ++it) {
                        if (gapday_clks_map.find(((*it) / VIDEO_PROFILE_DAY_INTERVAL)) != gapday_clks_map.end()) {
                            gapday_clks_map[((*it) / VIDEO_PROFILE_DAY_INTERVAL)]++; 
                        } else {
                            gapday_clks_map[((*it) / VIDEO_PROFILE_DAY_INTERVAL)] = 1;
                        }
                    }
                    for (std::map<uint64_t, int>::iterator it = gapday_clks_map.begin(); it != gapday_clks_map.end(); ++it) {
                        if (it == gapday_clks_map.begin()) {
                            result->video_profile_gapday_clks.appendf("%s:%s", 
                                                                           std::to_string(it->first).c_str(), 
                                                                           std::to_string(it->second).c_str());
                        } else {
                            result->video_profile_gapday_clks.appendf("%%02%s:%s", 
                                                                           std::to_string(it->first).c_str(), 
                                                                           std::to_string(it->second).c_str());
                        }
                    }
                } else {
                    CDEBUG_LOG("gapday_size is 0");
                }
            } else {
                CDEBUG_LOG("uas_video_profile_attentions_size is 0");
            }
        } catch (const bsl::Exception &cre) {
            CWARNING_LOG("bsl except msg:%S", cre.what());
            CWARNING_LOG("bsl except stack:%s", cre.stack());
            return -1;
        } catch (const std::exception &cre) {
            CWARNING_LOG("std except msg:%s", cre.what());
            return -1;
        } catch (...) {
            CWARNING_LOG("other except");
            return -1;
        }
        return 0;
}

void UasProcessModule::append_dt_interest_vector_by_condition(
        wise_dt_attr_info_t* upin_dt_res, dt_interest_t temp) {
    feedas::dict::UasInterestMap uas_interest;
    if (xbuiltin::RESULT_FOUND == MDict::seek<UAS_INTEREST_DICT, \
        feedas::dict::UasInterestMap>(temp.id, &uas_interest)) {
        for (int i=0; i < uas_interest.feed_interest_id_size(); i++) {
            dt_interest_t _res_interest;
            _res_interest.weight = temp.weight;
            _res_interest.id = uas_interest.feed_interest_id(i);
            // check id type, if id / 10000000 > 0, it belongs to origin interest (8 digits)
            // else_if id / 1000000 > 0 it belongs to new interest_tag (6 digits)
            if (_res_interest.id / 10000000 > 0) { 
                upin_dt_res->dt_interest_vector.push_back(_res_interest);
                CDEBUG_LOG("uas interest_id after mapping [%u]", uas_interest.feed_interest_id(i));
                CDEBUG_LOG("uas interest_id [%u] map to feed_interest [%u]", temp.id, uas_interest.feed_interest_id(i));
            }
            if (g_switches_on(enable_new_interest_dict) && \
                ((_res_interest.id / 100000 > 0) && (_res_interest.id / 10000000 == 0))){
                upin_dt_res->dt_interest_vector.push_back(_res_interest);
                CDEBUG_LOG("uas interest_id after mapping [%u]", uas_interest.feed_interest_id(i));
                CDEBUG_LOG("uas interest_id [%u] map to feed_interest [%u]", temp.id, uas_interest.feed_interest_id(i));
            }
        }
        return;
    }

    if (temp.id < UAS_BIG_TAG_VALUE) {
        upin_dt_res->dt_interest_vector.push_back(temp);
        CDEBUG_LOG("add interest_id [%u] to dt_interest", temp.id);
    } else {
        CDEBUG_LOG("filter out interest_id [%u]", temp.id);
    }
}

char UT_AGE_ID_DICT[] = "ut_age_id_dict";
char APP_ENTITY_DICT[] = "app_entity_dict";
int UasProcessModule::parse_uas_response(QueryContext* q_ctx,
        const uas_service::UasResponse* uas_response) {
    if (q_ctx == NULL || uas_response == NULL) {
        CWARNING_LOG("q_ctx or uas_response is NULL");
        return -1;
    }

    UasProcessQueryCtx* curr_ctx = get_self_context(q_ctx);
    CHECK_WARNING_RETURN(curr_ctx != NULL);
    ThreadData& td = TD(q_ctx);

    if (!uas_response->has_status() || uas_response->status() != uas_service::UasResponse_Status_SUCCESS) {
        CDEBUG_LOG("uas_response has no status or status is error");
        td.is_use_uas = false;
        return -1;
    }
    uas_service::UasResponse::Item res_item;
    if (get_uas_response_item(q_ctx, uas_response, res_item) < 0 ) {
        CDEBUG_LOG("uas_response get_uas_response_item error");
        td.is_use_uas = false;
        return -1;
    }
    if (res_item.cookie_level_dt_size() < 1) {
        CDEBUG_LOG("parse wise_dt_attr result error");
        td.is_use_uas = false;
        return -1;
    }

    try {
        td.is_use_uas = true;
        ubmonitor::add_monitor_item(uas_response->ByteSize(), "%s.%s.HHTAGSsrcid.%d", 
                UPIN_MOD_NAME, ubmonitor::UPIN_KEY_WISE_DIRECTIONAL_CROWD,
                TD(q_ctx).aspreq_data.src_id[0]);
        UpinProcessQueryCtx* upin_ctx = dynamic_cast<UpinProcessQueryCtx*>(
                GET_MODULE_CONTEXT(q_ctx, UpinProcessModule));
        if (upin_ctx == NULL) {
            CFATAL_LOG("UpinProcessQueryCtx is null");
            return -1;
        }
        wise_dt_attr_info_t* upin_dt_res = &(upin_ctx->get_wise_dt_attr_info());
        if (upin_dt_res == NULL) {
            CDEBUG_LOG("parse wise_dt_attr result error");
            return -1;
        }
        const ::cookieid_level_dt& uas_dt_res = res_item.cookie_level_dt(0);
        if (uas_dt_res.has_update_time() && uas_dt_res.update_time() > 0) {
            upin_dt_res->update_time = uas_dt_res.update_time();
            CDEBUG_LOG("wise dt attr update_time: %d.", upin_dt_res->update_time);
        } else {
            upin_dt_res->update_time = 0;
            CDEBUG_LOG("update_time get failed");
        }

        if (uas_dt_res.has_age_id() && uas_dt_res.age_id() >= 1 && uas_dt_res.age_id() <= 7) {
            upin_dt_res->age_id = uas_dt_res.age_id();
            CDEBUG_LOG("wise dt attr age_id: %d.", upin_dt_res->age_id);
            ubmonitor::add_monitor_item(1, "%s.%s.HHTAGSsrcid.%d",
                    UPIN_MOD_NAME, ubmonitor::UPIN_AGE_ID_MONITOR, TD(q_ctx).aspreq_data.src_id[0]);
        } else {
            upin_dt_res->age_id = 0;
            ubmonitor::add_monitor_item(0, "%s.%s.HHTAGSsrcid.%d",
                    UPIN_MOD_NAME, ubmonitor::UPIN_AGE_ID_MONITOR, TD(q_ctx).aspreq_data.src_id[0]);

            CDEBUG_LOG("age_id get failed");
        }

        if (g_switches_on(uas_info_update)) {
            if (uas_dt_res.has_age_v2_id() && uas_dt_res.age_v2_id() >= 1 && uas_dt_res.age_v2_id() <= 7) {
                upin_dt_res->age_v2_id = uas_dt_res.age_v2_id();
                CDEBUG_LOG("wise dt attr age_v2_id: %d.", upin_dt_res->age_v2_id);
                ubmonitor::add_monitor_item(1, "%s.%s.HHTAGSsrcid.%d",
                        UPIN_MOD_NAME, ubmonitor::UPIN_AGE_ID_MONITOR, TD(q_ctx).aspreq_data.src_id[0]);
            } else {
                upin_dt_res->age_v2_id = 0;
                ubmonitor::add_monitor_item(0, "%s.%s.HHTAGSsrcid.%d",
                        UPIN_MOD_NAME, ubmonitor::UPIN_AGE_ID_MONITOR, TD(q_ctx).aspreq_data.src_id[0]);
                CDEBUG_LOG("age_v2_id get failed");
            }
        }

        if (uas_dt_res.has_age_v2_confidence() && uas_dt_res.age_v2_confidence().alpha() >= 0) {
            upin_dt_res->age_v2_confidence = uas_dt_res.age_v2_confidence().alpha();
            CDEBUG_LOG("wise dt attr age_v2_confidence: %d.", upin_dt_res->age_v2_confidence);
        }

        if (uas_dt_res.has_gender_id()
                && uas_dt_res.gender_id() >= 1
                && uas_dt_res.gender_id() <= 2) {
            upin_dt_res->gender_id = uas_dt_res.gender_id();
            CDEBUG_LOG("wise dt attr gender_id: %d.", upin_dt_res->gender_id);
            ubmonitor::add_monitor_item(1, "%s.%s.HHTAGSsrcid.%d",
                    UPIN_MOD_NAME, ubmonitor::UPIN_GENDER_ID_MONITOR, TD(q_ctx).aspreq_data.src_id[0]);
        } else {
            upin_dt_res->gender_id = 0;
            ubmonitor::add_monitor_item(0, "%s.%s.HHTAGSsrcid.%d",
                    UPIN_MOD_NAME, ubmonitor::UPIN_GENDER_ID_MONITOR, TD(q_ctx).aspreq_data.src_id[0]);
            CDEBUG_LOG("gender_id get failed");
        }

        if (uas_dt_res.has_gender_confidence() && uas_dt_res.gender_confidence().alpha() >= 0) {
            upin_dt_res->gender_confidence = uas_dt_res.gender_confidence().alpha();
            CDEBUG_LOG("wise dt attr gender_confidence: %d.", upin_dt_res->gender_confidence);
        }

        if (uas_dt_res.has_age_weight() && uas_dt_res.age_weight() >= 1 &&
                uas_dt_res.age_weight() <= 100) {
            upin_dt_res->age_weight = uas_dt_res.age_weight();
            CDEBUG_LOG("wise dt attr age_weight: %d.", upin_dt_res->age_weight);
        } else {
            upin_dt_res->age_weight = 0;
            CDEBUG_LOG("age_weight get failed");
        }

        if (uas_dt_res.has_gender_weight() && uas_dt_res.gender_weight() >= 1 &&
                uas_dt_res.gender_weight() <= 100) {
            upin_dt_res->gender_weight = uas_dt_res.gender_weight();
            CDEBUG_LOG("wise dt attr gender_weight: %d.", upin_dt_res->gender_weight);
        } else {
            upin_dt_res->gender_weight = 0;
            CDEBUG_LOG("gender_weight get failed");
        }

        if (uas_dt_res.has_query_profile()) {
            bsl::string query_profile_str;
            vector<bsl::string> query_profile_list;
            char query_profile_tmp[MAX_UPIN_TERM_LENGTH];
            snprintf(query_profile_tmp,
                    MAX_UPIN_TERM_LENGTH, "%s", uas_dt_res.query_profile().c_str());
            boost::split(query_profile_list, query_profile_tmp, boost::is_any_of(" "));
            for (uint32_t i = 0; i < query_profile_list.size() && i < MAX_ERISED_QUERY_PROFILE_NUM; ++i) {
                if (i == query_profile_list.size()-1 || i == MAX_ERISED_QUERY_PROFILE_NUM-1) {
                    query_profile_str.appendf("%s", query_profile_list[i].c_str());
                } else {
                    query_profile_str.appendf("%s ", query_profile_list[i].c_str());
                }
            }
            snprintf(upin_dt_res->query_profile,
                    MAX_UPIN_TERM_LENGTH, "%s", query_profile_str.c_str());
            if (!upin_dt_res->query_profile) {
                CWARNING_LOG("query_profile string dump failed");
            }
            CDEBUG_LOG("set dt query_profile [%s] from ubay success",
                    upin_dt_res->query_profile);
        } else {
            CDEBUG_LOG("query_profile get failed");
        }

        if (uas_dt_res.interest_size() > 0) {
            if (g_switches_on(set_uas_api_update)) {
                uint32_t uas_interest_num_limit = PD()->global_params_conf->uas_interest_num_limit_by_type();
                uint32_t uas_interest_weight_limit = PD()->global_params_conf->uas_interest_weight_limit_by_type();
                CDEBUG_LOG("uas_interest_limit[%u], uas_interest_weight_limit[%u]", uas_interest_num_limit, uas_interest_weight_limit);

                std::string uas_interest_source_type = PD()->global_params_conf->uas_interest_source_type();
                if (uas_interest_source_type.compare("ALL") == 0) {
                    // in ALL source type, we need to uncompress weight
                    std::string selected_interest_source_type = PD()->global_params_conf->uas_interest_source_type_for_weight_selected();
                    bool valid = interest_source_valid_check(selected_interest_source_type.c_str());
                    if (selected_interest_source_type.empty() || !valid) {
                        CDEBUG_LOG("invalid uas_interest_source_type_for_weight_selected[%s]", selected_interest_source_type.c_str());
                    }else{
                        int interest_index = 0; // default weight selected is "VARIETY"
                        CDEBUG_LOG("uas_interest_source_type_for_weight_selected[%s]", selected_interest_source_type.c_str());
                        if ((selected_interest_source_type.compare("FEED")) == 0) {
                            interest_index = 1;
                        } else if ((selected_interest_source_type.compare("FC_QUERY")) == 0) {
                            interest_index = 2;
                        } else if ((selected_interest_source_type.compare("OTHER_THAN_FEED")) == 0) {
                            interest_index = 3;
                        } else {
                            CDEBUG_LOG("global parameters interest_source_type does not match given list.");
                        }
                        for (int i = 0; i < uas_dt_res.interest_size(); i++) {
                            dt_interest_t temp;
                            temp.id = static_cast<uint64_t>(uas_dt_res.interest(i).id());
                            temp.weight = static_cast<int32_t>(uas_dt_res.interest(i).weight());
                            int interest_weight[] = {0, 0, 0, 0};
                            int num = 4; // equal to size of array interest_weight
                            uncompress_interest_weight(temp.weight, interest_weight, num); 

                            int local_weight = interest_weight[interest_index];
                            CDEBUG_LOG("select interest_weight [%u]", local_weight);
                            if (local_weight < uas_interest_weight_limit) {
                                continue;
                            }
                            //联盟用户画像置信度阈值检测
                            if (g_switches_on(enable_uas_attribute_threshold) &&
                                (is_src_in_config(PD()->global_params_conf->uas_attribute_threshold_srcids(),
                                    td.aspreq_data.src_id[0]))) {
                                //兴趣
                                if (uas_attribute_threshold_check("INTEREST", local_weight)){
                                    CDEBUG_LOG("uas_attribute_threshold INTEREST restore default value");
                                    continue;
                                }
                            }
                            temp.weight = static_cast<int32_t>(local_weight);
                            if (upin_dt_res->dt_interest_vector.size() < uas_interest_num_limit) {
                                append_dt_interest_vector_by_condition(upin_dt_res, temp);
                            }
                        }
                    }
                } else {
                    for (int i = 0; i < uas_dt_res.interest_size(); i++){
                        dt_interest_t temp;
                        temp.id = static_cast<uint64_t>(uas_dt_res.interest(i).id());
                        temp.weight = static_cast<int32_t>(uas_dt_res.interest(i).weight());
                        if (temp.weight < uas_interest_weight_limit) {
                            continue;
                        }
                        if (upin_dt_res->dt_interest_vector.size() < uas_interest_num_limit) {
                            append_dt_interest_vector_by_condition(upin_dt_res, temp);
                        }
                    }
                }
                std::sort(upin_dt_res->dt_interest_vector.begin(), upin_dt_res->dt_interest_vector.end(),
                        uas_interest_sort_by_weight);
                bsl::string log_str;
                for (uint32_t i = 0; i < upin_dt_res->dt_interest_vector.size(); i++) {
                    log_str.appendf("[id:%llu weight:%d]",
                            (unsigned long long)upin_dt_res->dt_interest_vector[i].id,
                            upin_dt_res->dt_interest_vector[i].weight);
                }
                CDEBUG_LOG("uas_api_update_wise dt interest info %s", log_str.c_str());
                CDEBUG_LOG("uas_api_update_wise dt interest num [%lu]", upin_dt_res->dt_interest_vector.size());
            } else {
                for (int i = 0; i < uas_dt_res.interest_size(); i++) {
                    dt_interest_t temp;
                    temp.id = static_cast<uint64_t>(uas_dt_res.interest(i).id());
                    temp.weight = static_cast<int32_t>(uas_dt_res.interest(i).weight());
                    if (temp.weight >= ERISED_INTEREST_WEIGHT_THR) {
                        upin_dt_res->dt_interest_vector.push_back(temp);
                    }
                }
                std::sort(upin_dt_res->dt_interest_vector.begin(), upin_dt_res->dt_interest_vector.end(),
                        uas_interest_sort_by_weight);
                bsl::string log_str;
                for (uint32_t i = 0; i < upin_dt_res->dt_interest_vector.size(); i++) {
                    log_str.appendf("[id:%llu weight:%d]",
                            (unsigned long long)upin_dt_res->dt_interest_vector[i].id,
                            upin_dt_res->dt_interest_vector[i].weight);
                }
                CDEBUG_LOG("wise dt interest info %s", log_str.c_str());
                CDEBUG_LOG("wise dt interest num [%lu]", upin_dt_res->dt_interest_vector.size());
            }
        } else {
            CDEBUG_LOG("get wise dt interest failed");
        }
        
        auto *intent_res = &uas_dt_res.intent();
        if (g_switches_on(use_uas_batch_intent)) {
            intent_res = &uas_dt_res.batch_intent();
        }

        if (intent_res->size() > 0) {
            for (int i = 0; i < intent_res->size(); ++i) {
                auto &intent = intent_res->Get(i);
                dt_intent_t temp;

                temp.type = intent.type();
                snprintf(temp.word, MAX_UPIN_TERM_LENGTH, "%s", intent.word().c_str());
                temp.weight = intent.weight();
                temp.update_time = intent.update_time();

                upin_dt_res->dt_intent_vector.push_back(temp);

                CDEBUG_LOG("wise dt intent item type[%d], word[%s], weight[%d], update_time[%d]", 
                        temp.type, temp.word, temp.weight, temp.update_time);
            }
            CDEBUG_LOG("wise dt intent item num [%d]", intent_res->size());

        } else {
            CDEBUG_LOG("get wise dt intent item failed");
        }

        if (uas_dt_res.other_attribute_size() > 0) {
            for (int i = 0; i < uas_dt_res.other_attribute_size(); i++) {
                const ::baidu::erised::service::ErisedAttribute& attr = uas_dt_res.other_attribute(i);
                const std::string& attr_name = attr.description().name();
                if (attr.item_size() > 0) {
                    if (attr_name == "收入水平") {
                        if (attr.item(0).has_id()) {
                            upin_dt_res->income_id = attr.item(0).id();
                        }
                    } else if (attr_name == "所在行业") {
                        if (attr.item(0).has_id()) {
                            upin_dt_res->trade_id = attr.item(0).id();
                        }
                    } else if (attr_name == "星座") {
                        if (attr.item(0).has_id()) {
                            upin_dt_res->constellation_id = attr.item(0).id();
                        }
                    } else if (attr_name == "应用列表") {
                        char trans_buf[MAX_UAS_APPLIST_VALUE_SIZE];
                        char trans_value[MAX_UAS_APPLIST_VALUE_SIZE];
                        int attr_item_size = attr.item_size();
                        for (int item_idx = 0; item_idx < attr_item_size; ++item_idx) {
                            if (attr.item(item_idx).has_value()) {
                                const std::string& value = attr.item(item_idx).value();
                                if (value.length() <= UAS_APPLIST_VALUE_PREFIX_UTF8_SIZE ||
                                        value.length() > MAX_UAS_APPLIST_VALUE_SIZE - 1) {
                                    CDEBUG_LOG("upin applist value too short or too long");
                                    continue;
                                }

                                //编码转换，将value从utf8转为gbk
                                snprintf(trans_value, sizeof(trans_value), "%s", value.c_str());
                                TRANS_STR_TO_GBK(trans_buf, trans_value);
                                CDEBUG_LOG("upin applist item value[%s]", trans_value);

                                if (strncmp(trans_value, "应用列表详情/",
                                            UAS_APPLIST_VALUE_PREFIX_GBK_SIZE) == 0) {
                                    CDEBUG_LOG("upin applist item detail value[%s]", trans_value);
                                    parse_applist(q_ctx, upin_dt_res,
                                            trans_value + UAS_APPLIST_VALUE_PREFIX_GBK_SIZE);
                                    parse_applist_new(q_ctx, upin_dt_res, 
                                            trans_value + UAS_APPLIST_VALUE_PREFIX_GBK_SIZE);
                                    CDEBUG_LOG("dt_applist_new is [%s]", upin_dt_res->dt_applist_new.c_str()); 

                                    parse_applist_ext_freq(q_ctx, upin_dt_res,
                                            trans_value + UAS_APPLIST_VALUE_PREFIX_GBK_SIZE);
                                    CDEBUG_LOG("dt_applist_hfreq_vector size is [%u]", upin_dt_res->dt_applist_hfreq_vector.size());
                                    CDEBUG_LOG("dt_applist_lfreq_vector size is [%u]", upin_dt_res->dt_applist_lfreq_vector.size());
                                }
                            }
                        }
                    } else if (attr_name == UAS_ATTR_NAME_STAGE) {
                        if (attr.item(0).has_id()) {
                            upin_dt_res->stage_id = attr.item(0).id();
                        }
                        CDEBUG_LOG("wise dt other_attribute: stu_id[%lu]", upin_dt_res->stage_id);
                        if (g_switches_on(enable_uas_attribute_threshold) &&
                            (is_src_in_config(PD()->global_params_conf->uas_attribute_threshold_srcids(), td.aspreq_data.src_id[0]))) {
                            upin_dt_res->stage_weight = attr.item(0).weight();
                            CDEBUG_LOG("wise dt other_attribute: stage_weight[%u]", upin_dt_res->stage_weight);
                        }
                    } else if (attr_name == "婚姻状况") {
                        if (attr.item(0).has_id()) {
                            upin_dt_res->marriage_id = attr.item(0).id();
                        }
                        CDEBUG_LOG("wise dt other_attribute: marriage_id[%lu]", upin_dt_res->marriage_id);
                        if (attr.item(0).has_confidence()) {
                            upin_dt_res->marriage_confidence = attr.item(0).confidence().alpha();
                            CDEBUG_LOG("wise dt other_attribute: marriage_confidence[%d]", upin_dt_res->marriage_confidence);
                        }
                    } else if (attr_name == UAS_KEY_ATTR_NEW_DEVICEINFO) {
                        char trans_buf[MAX_UAS_DEVICEINFO_VALUE_SIZE];
                        char trans_value[MAX_UAS_DEVICEINFO_VALUE_SIZE];
                        int attr_item_size = attr.item_size();
                        for (int item_idx = 0; item_idx < attr_item_size; ++item_idx) {
                            if (attr.item(item_idx).has_value()) {
                                const std::string& value = attr.item(item_idx).value();
                                if (value.length() <= UAS_DEVICEINFO_VALUE_PREFIX_UTF8_SIZE ||
                                        value.length() > MAX_UAS_DEVICEINFO_VALUE_SIZE - 1) {
                                    CDEBUG_LOG("upin deviceinfo value too short or too long");
                                    continue;
                                }
                                //编码转换，将value从utf8转为gbk
                                snprintf(trans_value, sizeof(trans_value), "%s", value.c_str());
                                TRANS_STR_TO_GBK(trans_buf, trans_value);
                                CDEBUG_LOG("upin deviceinfo item value[%s]", trans_value);

                                if (strncmp(trans_value, "设备详情/",
                                            UAS_DEVICEINFO_VALUE_PREFIX_GBK_SIZE) == 0) {
                                    parse_deviceinfo(q_ctx, upin_dt_res,
                                            trans_value + UAS_DEVICEINFO_VALUE_PREFIX_GBK_SIZE);
                                    CDEBUG_LOG("upin deviceinfo [%s]", upin_dt_res->dt_deviceinfo.c_str());
                                }
                            }
                        }
                    } else if (attr_name == "年龄点") {
                        if (attr.item(0).has_id()) {
                            upin_dt_res->agepoint_id = attr.item(0).id();
                        }
                    } else if (attr_name == "资产状况") {
                        if (attr.item(0).has_id()) {
                            upin_dt_res->asset_id = attr.item(0).id();
                        }
                    } else if (attr_name == "教育水平") {
                        if (attr.item(0).has_id()) {
                            upin_dt_res->educational_level_id = attr.item(0).id();
                        }
                        if (attr.item(0).has_confidence()) {
                            upin_dt_res->edu_confidence = attr.item(0).confidence().alpha();
                            CDEBUG_LOG("wise dt other_attribute: edu_confidence[%d]", upin_dt_res->edu_confidence);
                        }
                    } else if (attr_name == "职业类别") {
                        if (attr.item(0).has_id()) {
                            upin_dt_res->job_id = attr.item(0).id();
                        }
                    } else if (attr_name == "消费水平") {
                        if (attr.item(0).has_id()) {
                            upin_dt_res->consumption_id = attr.item(0).id();
                        }
                    } else if (attr_name == "收入水平v5") {
                        if (attr.item(0).has_id()) {
                            upin_dt_res->income_id = attr.item(0).id();
                        }
                    } else if (attr_name == UAS_KEY_ATTR_CONSUM_INTENT) {
                        size_t attr_item_size = attr.item_size();
                        upin_dt_res->dt_consum_intent_list.clear();
                        for (size_t item_idx = 0; item_idx < attr_item_size &&
                                upin_dt_res->dt_consum_intent_list.size() < UAS_MAX_ITEM_SIZE; ++item_idx) {
                            if (!attr.item(item_idx).has_id()) {
                                continue;
                            }
                            upin_dt_res->dt_consum_intent_list.push_back(attr.item(item_idx).id());
                            CDEBUG_LOG("uas add consum_intent[%u]", attr.item(item_idx).id());
                        }
                    } 
                    
                    // parse_acg_credit_score
                    if (g_switches_on(enable_acgv2_credit_score)){
                        if (attr_name == UAS_KEY_ATTR_ACG_PPD_SCORE){
                            if (attr.item(0).has_value()){
                                upin_dt_res->acg_v2_paipaidai_score = atof(attr.item(0).value().c_str());
                                CDEBUG_LOG("parse acg_v2_paipaidai_score succeed. acg_v2_paipaidai_score[%f]", 
                                                upin_dt_res->acg_v2_paipaidai_score);
                                CDEBUG_LOG("uas add acg_v2_paipaidai_score[%f]", upin_dt_res->acg_v2_paipaidai_score);
                            }
                        } else if (attr_name == UAS_KEY_ATTR_ACG_AN_FRAUD_V1){ // score1, score2
                            if (attr.item(0).has_value()){
                                const std::string& raw_value = attr.item(0).value();
                                CDEBUG_LOG("uas add acg_v2_an_fraud_v1[%s]", attr.item(0).value().c_str());
                                std::vector<std::string> score_vec;
                                string_split(score_vec, raw_value.c_str(), ',', false);
                                if (score_vec.size() < 2){
                                    CDEBUG_LOG("acg_v2_an_fraud_v1[%s] is not complete, drop it", attr.item(0).value().c_str());
                                    continue;
                                }

                                upin_dt_res->acg_v2_an_fraudv1_r0 = atof(score_vec[0].c_str());
                                upin_dt_res->acg_v2_an_fraudv1_r1 = atof(score_vec[1].c_str());
                                CDEBUG_LOG("parse acg_v2_an_fraudv1_r0 succeed. acg_v2_an_fraudv1_r0[%f]", 
                                                upin_dt_res->acg_v2_an_fraudv1_r0);
                                CDEBUG_LOG("parse acg_v2_an_fraudv1_r1 succeed. acg_v2_an_fraudv1_r1[%f]", 
                                                upin_dt_res->acg_v2_an_fraudv1_r1);
                                CDEBUG_LOG("uas add acg_v2_an_fraudv1_r0[%f]", upin_dt_res->acg_v2_an_fraudv1_r0);
                                CDEBUG_LOG("uas add acg_v2_an_fraudv1_r1[%f]", upin_dt_res->acg_v2_an_fraudv1_r1);
                            }
                        } else if (attr_name == UAS_KEY_ATTR_ACG_AN_FRAUD_V2){ // score1, score2, score3
                            if (attr.item(0).has_value()){
                                const std::string& raw_value = attr.item(0).value();
                                CDEBUG_LOG("uas add acg_v2_an_fraud_v2[%s]", attr.item(0).value().c_str());
                                std::vector<std::string> score_vec;
                                string_split(score_vec, raw_value.c_str(), ',', false);
                                if (score_vec.size() < 3){
                                    CDEBUG_LOG("acg_v2_an_fraud_v2[%s] is not complete, drop it", attr.item(0).value().c_str());
                                    continue;
                                }

                                upin_dt_res->acg_v2_an_fraudv2_r0 = atof(score_vec[0].c_str());
                                upin_dt_res->acg_v2_an_fraudv2_r1 = atof(score_vec[1].c_str());
                                upin_dt_res->acg_v2_an_fraudv2_r2 = atof(score_vec[2].c_str());

                                CDEBUG_LOG("parse acg_v2_an_fraudv2_r0 succeed. acg_v2_an_fraudv2_r0[%f]", 
                                                upin_dt_res->acg_v2_an_fraudv2_r0);
                                CDEBUG_LOG("parse acg_v2_an_fraudv2_r1 succeed. acg_v2_an_fraudv2_r1[%f]", 
                                                upin_dt_res->acg_v2_an_fraudv2_r1);
                                CDEBUG_LOG("parse acg_v2_an_fraudv2_r2 succeed. acg_v2_an_fraudv2_r2[%f]", 
                                                upin_dt_res->acg_v2_an_fraudv2_r2);

                                CDEBUG_LOG("uas add acg_v2_an_fraudv2_r0[%f]", upin_dt_res->acg_v2_an_fraudv2_r0);
                                CDEBUG_LOG("uas add acg_v2_an_fraudv2_r1[%f]", upin_dt_res->acg_v2_an_fraudv2_r1);
                                CDEBUG_LOG("uas add acg_v2_an_fraudv2_r2[%f]", upin_dt_res->acg_v2_an_fraudv2_r2);
                            }
                        } else if (attr_name == UAS_KEY_ATTR_ACG_ZA_SCORE){ 
                            if (attr.item(0).has_value()){
                                upin_dt_res->acg_v2_za_score = atof(attr.item(0).value().c_str());
                                CDEBUG_LOG("parse acg_v2_za_score succeed. acg_v2_za_score[%f]", 
                                                upin_dt_res->acg_v2_za_score);
                                CDEBUG_LOG("uas add acg_v2_za_score[%f]", upin_dt_res->acg_v2_za_score);
                            }
                        } else if (attr_name == UAS_KEY_ATTR_ACG_BX_SCORE){ // score1, score2
                            if (attr.item(0).has_value()){
                                const std::string& raw_value = attr.item(0).value();
                                CDEBUG_LOG("uas add acg_v2_baixin_score[%s]", attr.item(0).value().c_str());
                                std::vector<std::string> score_vec;
                                string_split(score_vec, raw_value.c_str(), ',', false);
                                if (score_vec.size() < 2){
                                    CDEBUG_LOG("acg_v2_baixin_score[%s] is not complete, drop it", attr.item(0).value());
                                    continue;
                                }

                                upin_dt_res->acg_v2_baixin_r0 = atof(score_vec[0].c_str());
                                upin_dt_res->acg_v2_baixin_r1 = atof(score_vec[1].c_str());
                                
                                CDEBUG_LOG("parse acg_v2_baixin_r0 succeed. acg_v2_baixin_r0[%f]", 
                                                upin_dt_res->acg_v2_baixin_r0);
                                CDEBUG_LOG("parse acg_v2_baixin_r1 succeed. acg_v2_baixin_r1[%f]", 
                                                upin_dt_res->acg_v2_baixin_r1);

                                CDEBUG_LOG("uas add acg_v2_baixin_score_r0[%f]", upin_dt_res->acg_v2_baixin_r0);
                                CDEBUG_LOG("uas add acg_v2_baixin_score_r1[%f]", upin_dt_res->acg_v2_baixin_r1);
                            }
                        } else if (attr_name == UAS_KEY_ATTR_ACG_WX_SCORE){
                            if (attr.item(0).has_value()){
                                upin_dt_res->acg_v2_wx_score = atof(attr.item(0).value().c_str());
                                CDEBUG_LOG("parse acg_v2_wx_score succeed. acg_v2_wx_score[%f]", 
                                                upin_dt_res->acg_v2_wx_score);
                                CDEBUG_LOG("uas add acg_v2_wx_score[%f]", upin_dt_res->acg_v2_wx_score);
                            }
                        } else if (attr_name == UAS_KEY_ATTR_ACG_PERSON_CREDIT){
                            if (attr.item(0).has_weight()){
                                upin_dt_res->acg_v2_person_credit = static_cast<float>(attr.item(0).weight());
                                CDEBUG_LOG("parse acg_v2_person_credit succeed. acg_v2_person_credit[%f]", 
                                                upin_dt_res->acg_v2_person_credit);
                                CDEBUG_LOG("uas add acg_v2_person_credit[%f]", upin_dt_res->acg_v2_person_credit);
                            }
                        } else if (attr_name == UAS_KEY_ATTR_ACG_SMALL_BREAK){
                            if (attr.item(0).has_weight()){
                                upin_dt_res->acg_v2_small_break = static_cast<float>(attr.item(0).weight());
                                CDEBUG_LOG("parse acg_v2_small_break succeed. acg_v2_small_break[%f]", 
                                                upin_dt_res->acg_v2_small_break);
                                CDEBUG_LOG("uas add acg_v2_small_break[%f]", upin_dt_res->acg_v2_small_break);
                            }
                        } else if (attr_name == UAS_KEY_ATTR_ACG_ZA_FRAUD){
                            if (attr.item(0).has_weight()){
                                upin_dt_res->acg_v2_za_fraud = static_cast<float>(attr.item(0).weight());
                                CDEBUG_LOG("parse acg_v2_za_fraud succeed. acg_v2_za_fraud[%f]", 
                                                upin_dt_res->acg_v2_za_fraud);
                                CDEBUG_LOG("uas add acg_v2_za_fraud[%f]", upin_dt_res->acg_v2_za_fraud);
                            }
                        } else if (attr_name == UAS_KEY_ATTR_ACG_AFTER_MID_BREAK){
                            if (attr.item(0).has_weight()){
                                upin_dt_res->acg_v2_after_mid_break = static_cast<float>(attr.item(0).weight());
                                CDEBUG_LOG("parse acg_v2_after_mid_break succeed. acg_v2_after_mid_break[%f]", 
                                                upin_dt_res->acg_v2_after_mid_break);
                                CDEBUG_LOG("uas add acg_v2_after_mid_break[%f]", upin_dt_res->acg_v2_after_mid_break);
                            }
                        } else if (attr_name == UAS_KEY_ATTR_ACG_MID_BREAK){
                            if (attr.item(0).has_weight()){
                                upin_dt_res->acg_v2_mid_break = static_cast<float>(attr.item(0).weight());
                                CDEBUG_LOG("parse acg_v2_mid_break succeed. acg_v2_mid_break[%f]", 
                                                upin_dt_res->acg_v2_mid_break);
                                CDEBUG_LOG("uas add acg_v2_mid_break[%f]", upin_dt_res->acg_v2_mid_break);
                            }
                        } else if (attr_name == UAS_KEY_ATTR_ACG_JIEXIN_SCORE){
                            if (attr.item(0).has_weight()){
                                upin_dt_res->acg_v2_jiexin_score = static_cast<float>(attr.item(0).weight());
                                CDEBUG_LOG("parse acg_v2_jiexin_score succeed. acg_v2_jiexin_score[%f]", 
                                                upin_dt_res->acg_v2_jiexin_score);
                                CDEBUG_LOG("uas add acg_v2_jiexin_score[%f]", upin_dt_res->acg_v2_jiexin_score);
                            }
                        } else if (attr_name == UAS_KEY_ATTR_ACG_HC_JS_SCORE){ // 高端消费指数、收入指数、职业稳定指数
                            char trans_buf[MAX_UAS_ACG_HC_JS_VALUE_SIZE];
                            char trans_value[MAX_UAS_ACG_HC_JS_VALUE_SIZE];
                            size_t attr_item_size = attr.item_size();
                            CDEBUG_LOG("Begin Processing Finance Up Index!, size is[%d]", attr_item_size);
                            for (size_t item_idx = 0; item_idx < attr_item_size; ++item_idx) {
                                if (!attr.item(item_idx).has_value()) {
                                    continue;
                                }
                                CDEBUG_LOG("Begin Processing [%s]", attr.item(item_idx).value().c_str());
                                
                                const std::string& value = attr.item(item_idx).value();
                                if (value.length() > MAX_UAS_ACG_HC_JS_VALUE_SIZE - 1) {
                                    CDEBUG_LOG("upin acg hs_js value too long");
                                    continue;
                                }
                                //编码转换，将value从utf8转为gbk
                                snprintf(trans_value, sizeof(trans_value), "%s", value.c_str());
                                TRANS_STR_TO_GBK(trans_buf, trans_value);
                                CDEBUG_LOG("upin acg hs_js value utf8[%s] to gbk[%s]", trans_value, trans_buf);
                                
                                if (attr.item(item_idx).has_weight()){
                                    CDEBUG_LOG("upin acg hs_js weight[%f]", static_cast<float>(attr.item(item_idx).weight()));
                                    if (strncmp(trans_value, "高端消费指数",
                                            UAS_ACG_HIGH_CONSUMER_VALUE_SIZE) == 0){
                                        upin_dt_res->acg_v2_high_consumer = static_cast<float>(attr.item(item_idx).weight());
                                        CDEBUG_LOG("parse acg_v2_high_consumer succeed. acg_v2_high_consumer[%f]", 
                                                        upin_dt_res->acg_v2_high_consumer);
                                        CDEBUG_LOG("uas add acg_v2_high_consumer[%f]", upin_dt_res->acg_v2_high_consumer);
                                    }else if (strncmp(trans_value, "职业稳定指数",
                                            UAS_ACG_JOB_STABLE_VALUE_SIZE) == 0){
                                        upin_dt_res->acg_v2_job_stable = static_cast<float>(attr.item(item_idx).weight());
                                        CDEBUG_LOG("parse acg_v2_job_stable succeed. acg_v2_job_stable[%f]", 
                                                        upin_dt_res->acg_v2_job_stable);
                                        CDEBUG_LOG("uas add acg_v2_job_stable[%f]", upin_dt_res->acg_v2_high_consumer);
                                    }
                                }
                            }

                        }
                    }
                    
                }
            }
            CDEBUG_LOG("wise dt other_attribute: income_id[%lu] trade_id[%lu] constellation_id[%lu]",
                    upin_dt_res->income_id, upin_dt_res->trade_id, upin_dt_res->constellation_id);
            CDEBUG_LOG("wise dt other_attribute: agepoint_id[%lu] asset_id[%lu] "
                    "educational_level_id[%lu] job_id[%lu] consumption_id[%lu]",
                    upin_dt_res->agepoint_id, upin_dt_res->asset_id, upin_dt_res->educational_level_id,
                    upin_dt_res->job_id, upin_dt_res->consumption_id);
        } else {
            CDEBUG_LOG("get wise dt other attribute failed");
        }
        parse_video_profile_info(q_ctx, upin_dt_res, res_item);
        CDEBUG_LOG("parse video profile succ. video_profile_weekday_clks[%s] "
               "video_profile_daytime_clks[%s] video_profile_gapday_clks[%s] "
               "video_profile_truncate[%s]",
                upin_dt_res->video_profile_weekday_clks.c_str(),
                upin_dt_res->video_profile_daytime_clks.c_str(),
                upin_dt_res->video_profile_gapday_clks.c_str(),
                upin_dt_res->video_profile_truncate.c_str());

        //联盟用户画像置信度阈值检测
        if (g_switches_on(enable_uas_attribute_threshold) &&
            (is_src_in_config(PD()->global_params_conf->uas_attribute_threshold_srcids(), td.aspreq_data.src_id[0]))) {
            uas_attribute_threshold(upin_dt_res);
        }

        TD(q_ctx).age_id = upin_dt_res->age_id;
        TD(q_ctx).gender_id = upin_dt_res->gender_id;
        CDEBUG_LOG("set TD.age_id[%d], TD.gender_id[%d]", TD(q_ctx).age_id, TD(q_ctx).gender_id);
        feedas::dict::AgeIdDict age_result;
        if (MDict::seek<UT_AGE_ID_DICT>(TD(q_ctx).age_id, &age_result)
                == xbuiltin::RESULT_FOUND) {
            TD(q_ctx).new_age_id = age_result.new_age_id();
            CDEBUG_LOG("set new_age_id[%u] for age_id[%d]",
                    TD(q_ctx).new_age_id, TD(q_ctx).age_id);
        }
        if (g_switches_on(uas_info_update)) {
            TD(q_ctx).age_v2_id = upin_dt_res->age_v2_id;
            CDEBUG_LOG("set TD.age_v2_id[%d]", TD(q_ctx).age_v2_id);
            feedas::dict::AgeIdDict age_v2_result;
            if (MDict::seek<UT_AGE_ID_DICT>(TD(q_ctx).age_v2_id, &age_v2_result)
                    == xbuiltin::RESULT_FOUND) {
                TD(q_ctx).new_age_v2_id = age_v2_result.new_age_id();
                CDEBUG_LOG("set new_age_v2_id[%u] for age_v2_id[%d]",
                        TD(q_ctx).new_age_v2_id, TD(q_ctx).age_v2_id);
            }
        }

        // transform app_name into entity
        if (g_switches_on(app_entity)) {
            const std::vector<dt_app_info_t>& applist = upin_dt_res->dt_applist;
            CDEBUG_LOG("dt_applist size is [%u]", applist.size());
            std::unordered_map<std::string, UserIntentionItem> app_entity_clks_map;
            for (std::vector<dt_app_info_t>::const_iterator iter = applist.begin(); iter != applist.end(); ++iter) {
                feedas::dict::UasAppEntityList uas_app_entity_list;
                if (MDict::seek<APP_ENTITY_DICT, feedas::dict::UasAppEntityList>(
                    iter->app_name, &uas_app_entity_list) == xbuiltin::RESULT_FOUND) {
                    for (size_t i = 0; i < uas_app_entity_list.app_entities_size(); ++i) {
                        const feedas::dict::UasAppEntityItem& app_entity_item = uas_app_entity_list.app_entities(i);
                        const std::string& entity = app_entity_item.entity();
                        const float& score = app_entity_item.score();
                        if (app_entity_clks_map.find(entity) != app_entity_clks_map.end()) {
                            CDEBUG_LOG("app entity [%s] is exist", entity.c_str());
                            app_entity_clks_map[entity].click += 1.0;
                            if (iter->install_timestamp > app_entity_clks_map[entity].click_timestamp) {
                                app_entity_clks_map[entity].click_timestamp = iter->install_timestamp;
                                app_entity_clks_map[entity].score = score;
                            }
                        } else {
                            CDEBUG_LOG("create new app entity [%s]", entity.c_str());
                            UserIntentionItem user_intention_app_item;
                            user_intention_app_item.entity = entity;
                            user_intention_app_item.type = UIT_APP;
                            user_intention_app_item.click = 1.0;
                            user_intention_app_item.click_timestamp = iter->install_timestamp;
                            user_intention_app_item.score = score;
                            app_entity_clks_map[user_intention_app_item.entity] = user_intention_app_item;
                        }
                    }
                }
            }
            for (std::unordered_map<std::string, UserIntentionItem>::iterator iter = app_entity_clks_map.begin(); iter != app_entity_clks_map.end(); ++iter){
                td.user_intention_app_list.push_back(iter->second);
                CDEBUG_LOG("add user intention app: entity [%s] type [%u] click [%f] show [%f] "\
                                "conv [%f] click_timestamp [%u] show_timestamp [%u] score [%f]",
                iter->second.entity.c_str(), iter->second.type, iter->second.click, iter->second.show,
                iter->second.conv, iter->second.click_timestamp, iter->second.show_timestamp, iter->second.score);
            }
        }
    } AS_EXCEPT_CATCH(-1)
    return 0;
}

int UasProcessModule::handle_intent_merged_uas_data(im::remix::QueryContext *q_ctx,
        const im::goldengate::intent::IntentAllResponse &intent_srv_resp) {
    CHECK_STAT(q_ctx != nullptr, -1, "q_ctx is null");
 
    auto* curr_ctx = get_self_context(q_ctx);
    CHECK_STAT(curr_ctx != nullptr, -1, "curr_ctx is null");

    auto* upin_ctx = dynamic_cast<UpinProcessQueryCtx*>(
            GET_MODULE_CONTEXT(q_ctx, UpinProcessModule));
    CHECK_STAT(upin_ctx != nullptr, -1, "upin_ctx is null");

    ThreadData& td = TD(q_ctx);

    td.is_uas_valid = 1;
    td.is_use_uas = true;
    curr_ctx->_is_uas_valid = true;
    // 意图返回/adx下发的IntentAllResponse里也会带有uas_profile
    curr_ctx->_uas_res = &intent_srv_resp.uas_response();

    ubmonitor::add_monitor_item(intent_srv_resp.user_profile_response().ByteSize(),
            "%s.%s.HHTAGSsrcid.%d", 
            UPIN_MOD_NAME, ubmonitor::UPIN_KEY_WISE_DIRECTIONAL_CROWD,
            td.aspreq_data.src_id[0]);

    auto &user_profile = intent_srv_resp.user_profile_response();
    auto &user_basic_profile = user_profile.basic_profile();
    auto &user_query_profile = user_profile.query_profile();
    auto &user_interest_profile = user_profile.interest_profile();
    auto &user_intention_profile = user_profile.intent_profile();
    auto &user_applist = user_profile.app_list();
    auto &user_device_list = user_profile.devices();
    auto &user_credit_score = user_profile.credit_score();
    auto &user_financial_profile = user_profile.financial_profile();
    auto &user_video_profile = user_profile.video_profile();

    auto &upin_dt_res = upin_ctx->get_wise_dt_attr_info();

    // Begin to do the parse work
    if (user_profile.has_interest_update_time()) {
        upin_dt_res.update_time = user_profile.interest_update_time();
        CDEBUG_LOG("upin wise_dt_attr_info update_time: %u", upin_dt_res.update_time);
    } else {
        upin_dt_res.update_time = 0;
        CDEBUG_LOG("uas interest_update_time value error: %lu",
                user_profile.interest_update_time());
    }
    // age_id, age_v2_id, gender_id原先来自feeduas with MergePlugin，
    // 将uas直接结果+1处理，现在intent返回的是uas直接结果，所以besas侧
    // 须自己+1处理，以做到新老策略/模型打平
    if (user_basic_profile.has_age_stage() &&
            (0 <= user_basic_profile.age_stage()
               && user_basic_profile.age_stage() <= 6)) {
        upin_dt_res.age_id = user_basic_profile.age_stage() + 1;
        CDEBUG_LOG("upin wise_dt_attr_info age_id: %lu", upin_dt_res.age_id);
    } else {
        upin_dt_res.age_id = 0;
        CDEBUG_LOG("uas basic_profile age_stage value error: %lu",
                user_basic_profile.age_stage());
    }

    if (user_basic_profile.has_age_v2_stage() &&
            (0 <= user_basic_profile.age_v2_stage()
               && user_basic_profile.age_v2_stage() <= 6)) {
        upin_dt_res.age_v2_id = user_basic_profile.age_v2_stage() + 1;
        CDEBUG_LOG("upin wise_dt_attr_info age_v2_id: %lu", upin_dt_res.age_v2_id);
    } else {
        upin_dt_res.age_v2_id = 0;
        CDEBUG_LOG("uas basic_profile age_v2_stage value error: %lu",
                user_basic_profile.age_v2_stage());
    }

    if (user_basic_profile.has_gender() &&
            (0 <= user_basic_profile.gender()
               && user_basic_profile.gender() <= 1)) {
        upin_dt_res.gender_id = user_basic_profile.gender() + 1;
        CDEBUG_LOG("upin wise_dt_attr_info gender_id: %lu", upin_dt_res.gender_id);
    } else {
        upin_dt_res.gender_id = 0;
        CDEBUG_LOG("uas basic_profile gender value error: %lu",
                user_basic_profile.gender());
    }

    if (user_basic_profile.car_level().size() > 0) {
        _parse_intent_uas_car_level(user_basic_profile.car_level(), upin_dt_res);
    } else {
        CDEBUG_LOG("uas car value error: []");
    }

    if (user_basic_profile.house_level().size() > 0) {
        _parse_intent_uas_house_level(user_basic_profile.house_level(), upin_dt_res);
    } else {
        CDEBUG_LOG("uas house value error: []");
    }

    ubmonitor::add_monitor_item((upin_dt_res.age_id > 0) + (upin_dt_res.age_v2_id > 0),
            "%s.%s.HHTAGSsrcid.%d", UPIN_MOD_NAME, ubmonitor::UPIN_AGE_ID_MONITOR,
            td.aspreq_data.src_id[0]);
    ubmonitor::add_monitor_item(upin_dt_res.gender_id > 0,
            "%s.%s.HHTAGSsrcid.%d", UPIN_MOD_NAME, ubmonitor::UPIN_GENDER_ID_MONITOR,
            td.aspreq_data.src_id[0]);

#define GET_USER_BASIC_PROFILE_UINT_FIELD(to, from, condition)               \
    if (user_basic_profile.has_##from() && (condition)) {                    \
        upin_dt_res.to = user_basic_profile.from();                          \
        CDEBUG_LOG("upin wise_dt_attr_info %s: %lu",                   \
                        #to, upin_dt_res.to);                                \
    } else {                                                                 \
        CDEBUG_LOG("uas basic_profile %s value error: %lu", #from,     \
                user_basic_profile.from());                                  \
    }
    GET_USER_BASIC_PROFILE_UINT_FIELD(age_weight, age_stage_weight,
        1 <= user_basic_profile.age_stage_weight()
                && user_basic_profile.age_stage_weight() <= 100);

    GET_USER_BASIC_PROFILE_UINT_FIELD(gender_weight, gender_weight,
        1 <= user_basic_profile.gender_weight()
                && user_basic_profile.gender_weight() <= 100);
    
    GET_USER_BASIC_PROFILE_UINT_FIELD(income_id, income_level, 1)
    GET_USER_BASIC_PROFILE_UINT_FIELD(trade_id, trade, 1)
    GET_USER_BASIC_PROFILE_UINT_FIELD(constellation_id, constellation, 1)
    GET_USER_BASIC_PROFILE_UINT_FIELD(stage_id, life_stage, 1)
    GET_USER_BASIC_PROFILE_UINT_FIELD(marriage_id, marriage, 1)
    GET_USER_BASIC_PROFILE_UINT_FIELD(agepoint_id, age_point, 1)
    GET_USER_BASIC_PROFILE_UINT_FIELD(asset_id, asset, 1)
    GET_USER_BASIC_PROFILE_UINT_FIELD(educational_level_id, education, 1)
    GET_USER_BASIC_PROFILE_UINT_FIELD(job_id, job, 1)
    GET_USER_BASIC_PROFILE_UINT_FIELD(consumption_id, consumption_level, 1)
 
#undef GET_USER_BASIC_PROFILE_UINT_FIELD

    // Query
    if (user_query_profile.size() > 0) {
        _parse_intent_uas_query_profile(user_query_profile, upin_dt_res);
    } else {
        CDEBUG_LOG("uas query_profile value error: []");
    }
    // 兴趣关注
    if (user_interest_profile.size() > 0) {
        _parse_intent_uas_interest_profile(user_interest_profile, upin_dt_res);
    } else {
        CDEBUG_LOG("uas interest_profile value error: []");
    }

    if (user_intention_profile.fc_intent_word_size() > 0
            || user_intention_profile.title_intent_word_size() > 0) {
        _parse_intent_uas_intention_profile(user_intention_profile, upin_dt_res);
    }

    // 应用列表 
    if (!user_applist.userid().empty()) {
        CDEBUG_LOG("uas app_list userid: %s", user_applist.userid().c_str());
        _parse_intent_uas_app_list(user_applist, upin_dt_res);
        _trans_dt_applist_to_intention_applist(upin_dt_res.dt_applist, td);
    } else {
        CDEBUG_LOG("uas app_list value error: empty userid");
    }
    
    // 设备信息v2
    if (user_device_list.size() > 0) {
        _parse_intent_uas_device_list(user_device_list, upin_dt_res);
    } else {
        CDEBUG_LOG("uas devices value error: []");
    }

    // 消费意愿
    {
        auto &dt_consum_intent_list = upin_dt_res.dt_consum_intent_list;
        auto &user_consume_intent = user_basic_profile.consume_intent();
        auto copied_end = user_consume_intent.size() > UAS_MAX_ITEM_SIZE ?
                    user_consume_intent.begin() + UAS_MAX_ITEM_SIZE : user_consume_intent.end();
        dt_consum_intent_list.insert(dt_consum_intent_list.begin(),
                user_consume_intent.begin(), copied_end);
        CDEBUG_LOG("upin wise_dt_attr_info dt_consum_intent_list size: %u",
                dt_consum_intent_list.size());
    }
    // 征信分数
    _parse_intent_uas_credit_score(user_credit_score, upin_dt_res);

    // 金融画像因子
    if (user_financial_profile.size() > 0) {
        _parse_intent_uas_financial_profile(user_financial_profile, upin_dt_res);
    } else {
        CDEBUG_LOG("uas financial value error: []");
    }

    // 视频 
    if (user_video_profile.size() > 0) {
        _parse_intent_uas_video_profile(user_video_profile, upin_dt_res);
    } else {
        CDEBUG_LOG("uas video profile value error: []");
    }

    // Transformation
    td.age_id = upin_dt_res.age_id;
    td.gender_id = upin_dt_res.gender_id;
    td.age_v2_id = upin_dt_res.age_v2_id;
    CDEBUG_LOG("set in td age_id[%d] gender_id[%d] age_v2_id[%d]",
            td.age_id, td.gender_id, td.age_v2_id);

    feedas::dict::AgeIdDict age_result;
    if (MDict::seek<UT_AGE_ID_DICT>(td.age_id, &age_result) == xbuiltin::RESULT_FOUND) {
        td.new_age_id = age_result.new_age_id();
        CDEBUG_LOG("fix td age_id[%d] to new_age_id[%u]", td.age_id, td.new_age_id);
    }

    feedas::dict::AgeIdDict age_v2_result;
    if (MDict::seek<UT_AGE_ID_DICT>(TD(q_ctx).age_v2_id, &age_v2_result)
            == xbuiltin::RESULT_FOUND) {
        td.new_age_v2_id = age_v2_result.new_age_id();
        CDEBUG_LOG("fix td age_v2_id[%d] to new_age_v2_id[%u]",
                td.age_v2_id, td.new_age_v2_id);
    }
    // End of the parse work
    return 0;
}

void UasProcessModule::_parse_intent_uas_query_profile(
        const google::protobuf::RepeatedPtrField<
            im::goldengate::intent::QueryProfile> &user_query_profile,
        wise_dt_attr_info_t &upin_dt_res) {
    // 将query list截断到 MAX_ERISED_QUERY_PROFILE_NUM
    size_t query_num = std::min(MAX_ERISED_QUERY_PROFILE_NUM,
            static_cast<uint32_t>(user_query_profile.size()));

    // 将query list以空格分隔拼接，装入upin_dt_res.query_profile里
    auto *append_pos = upin_dt_res.query_profile;
    auto left_size = sizeof(upin_dt_res.query_profile);
    for (auto i = 0U; i < query_num; ++i) {
        auto &query = user_query_profile.Get(i).query();
        if (left_size <= query.size()) {
            break;
        }
        memcpy(append_pos, query.c_str(), query.size());
        append_pos += query.size();
        *(append_pos++) = ' ';
        left_size -= (query.size() + 1);
    }
    *(--append_pos) = '\0';
    CDEBUG_LOG("upin wise_dt_attr_info query_profile(sz=%u): %s",
            strlen(upin_dt_res.query_profile),
            upin_dt_res.query_profile);
}

void UasProcessModule::_parse_intent_uas_interest_profile(
        const google::protobuf::RepeatedPtrField<
            im::goldengate::intent::InterestProfile> &user_interest_profile,
            wise_dt_attr_info_t &upin_dt_res) {

    static const std::array<std::string, 4>
        interest_source_type_list = {"VARIETY", "FEED", "FC_QUERY", "OTHER_THAN_FEED"};

    auto &global_conf_ptr = PD()->global_params_conf;

    auto interest_num_limit = global_conf_ptr->uas_interest_num_limit_by_type();
    auto interest_weight_limit = global_conf_ptr->uas_interest_weight_limit_by_type();
    auto &interest_source_type = global_conf_ptr->uas_interest_source_type_for_weight_selected();
    CDEBUG_LOG("uas_interest num_limit[%u], weight_limit[%u], source_type[%s]",
            interest_num_limit, interest_weight_limit, interest_source_type.c_str());

    size_t interest_index = std::distance(interest_source_type_list.begin(),
            std::find(interest_source_type_list.begin(), interest_source_type_list.end(),
                interest_source_type));
    if (interest_index >= interest_source_type_list.size()) {
        CDEBUG_LOG("invalid interest source type[%s]", interest_source_type.c_str());
    }

    int uncomp_res[interest_source_type_list.size()] = {};

    for (auto &interest_item : user_interest_profile) {
        if (upin_dt_res.dt_interest_vector.size() >= interest_num_limit) {
            break;
        }
        uncompress_interest_weight(interest_item.weight(), uncomp_res,
                interest_source_type_list.size());

        uint32_t local_weight = uncomp_res[interest_index];
        CDEBUG_LOG("for interest[%u] select weight[%d] from the compressed[%u]",
                interest_item.id(), local_weight, interest_item.weight());
        if (local_weight < interest_weight_limit) {
            continue;
        }
        dt_interest_t temp;
        temp.id = interest_item.id();
        temp.weight = local_weight;
        append_dt_interest_vector_by_condition(&upin_dt_res, temp);
    }
    auto &item_vec = upin_dt_res.dt_interest_vector;
    std::sort(item_vec.begin(), item_vec.end(), uas_interest_sort_by_weight);
    CDEBUG_LOG("upin wise_dt_attr_info dt_interest_vector size: %u",
            upin_dt_res.dt_interest_vector.size());
}

char UAS_INTENT_TYPE_FC_NEW_ID_DICT[] = "uas_intent_type_fc_new_id_dict";

void UasProcessModule::_parse_intent_uas_intention_profile(
        const im::goldengate::intent::IntentProfile &user_intention_profile,
        wise_dt_attr_info_t &upin_dt_res) {
    constexpr size_t MAX_UAS_INTENT_WORD_NUM = 100;
    constexpr int MAX_UAS_INTENT_WORD_WEIGHT = 100;

    auto &fc_intent_word = user_intention_profile.fc_intent_word();
    auto &title_intent_word = user_intention_profile.title_intent_word();
    using WeightedIntent = std::pair<int, const im::goldengate::intent::IntentItem*>;
    std::vector<WeightedIntent> weighted_intent_vec;
    weighted_intent_vec.reserve(MAX_UAS_INTENT_WORD_NUM);

    bool title_flag = false;
    int min_query_weight = 100;

    // 下面的while循环先扫描fc_intent_word，再扫描title_intent_word
    auto *scanning = &fc_intent_word;
    int i = 0;
    while (scanning == &fc_intent_word || i < title_intent_word.size()) {
        // fc_intent_word扫描完，切换到title_intent_word
        if (scanning == &fc_intent_word && i == scanning->size()) {
            scanning = &title_intent_word;
            i = 0;

            title_flag = true;

            CDEBUG_LOG("intent vector title_flag changed at size[%u], "
                    "fc_intent_word_size[%u] title_intent_word_size[%u]",
                    weighted_intent_vec.size(),
                    fc_intent_word.size(), title_intent_word.size());
            continue;
        }
        // 达到截断，跳出
        if (weighted_intent_vec.size() >= MAX_UAS_INTENT_WORD_NUM) {
            CDEBUG_LOG("intent vector truncated at size[%u] title_flag[%u], "
                    "fc_intent_word_size[%u] title_intent_word_size[%u]",
                MAX_UAS_INTENT_WORD_NUM, title_flag,
                fc_intent_word.size(), title_intent_word.size());
            break;
        }
        // 循环变量递增
        auto *it = &scanning->Get(i++);

        int weight = it->weight();
        if (title_flag) {
            weight = std::min(weight > 1 ? (weight / 2) : 1, min_query_weight);
        } else {
            min_query_weight = std::min(min_query_weight, weight);
        }
        weight = std::min(weight, MAX_UAS_INTENT_WORD_WEIGHT);
        CDEBUG_LOG("intent word weight[%d] origin[%d]", weight, it->weight());

        weighted_intent_vec.emplace_back(weight, &(*it));
    }
    // 按weight降序排列
    std::sort(weighted_intent_vec.begin(), weighted_intent_vec.end(),
            std::greater<WeightedIntent>{});

    for (auto &intent : weighted_intent_vec) {
        auto weight = intent.first;
        auto *intent_ptr = intent.second;

        upin_dt_res.dt_intent_vector.push_back({});
        auto &dt_intent = upin_dt_res.dt_intent_vector.back();

        dt_intent.weight = weight;
        dt_intent.update_time = intent_ptr->update_time();
        snprintf(dt_intent.word, sizeof(dt_intent.word), "%s",
                intent_ptr->word().c_str());

        int interest_id = 0;
        auto *found_res = UasIntentTypeFcNewIdDict::seek(intent_ptr->type());
        if (!found_res) {
            CDEBUG_LOG("intent type[%d] not found in %s",
                    intent_ptr->type(), UAS_INTENT_TYPE_FC_NEW_ID_DICT);
        } else {
            interest_id = found_res->interest_id();
        }
        dt_intent.type = interest_id;

        CDEBUG_LOG("add dt_intent word[%s] weight[%d] update_time[%u] type[%d]",
                dt_intent.word, dt_intent.weight, dt_intent.update_time, dt_intent.type);
    }
    CDEBUG_LOG("upin wise_dt_attr_info dt_intent_vector size: %u",
            upin_dt_res.dt_intent_vector.size());
}

void UasProcessModule::_parse_intent_uas_app_list(
        const im::goldengate::intent::AppList &user_applist,
        wise_dt_attr_info_t &upin_dt_res) {
    CDEBUG_LOG("uas app_list installed_app_list size: %u",
            user_applist.installed_app_list_size());
    _build_dt_applist(user_applist, upin_dt_res);
    _build_dt_applist_new(user_applist, upin_dt_res);
    _build_dt_applist_freq(user_applist, upin_dt_res);
}

void UasProcessModule::_build_dt_applist(
        const im::goldengate::intent::AppList &user_applist,
        wise_dt_attr_info_t &upin_dt_res) {
    std::unordered_set<std::string> dt_applist_set;

    for (auto &app_item : user_applist.installed_app_list()) {
        auto &app_name = app_item.name();
        if (app_name.empty()) {
            CDEBUG_LOG("empty app_name");
            continue;
        }

        if (dt_applist_set.find(app_name) != dt_applist_set.end()) {
            CDEBUG_LOG("app_name[%s] already in dt_applist_set", app_name.c_str());
            continue;
        } else {
            CDEBUG_LOG("put app_name[%s] into dt_applist_set", app_name.c_str());
            dt_applist_set.insert(app_name);
        }

        dt_app_info_t app_info;
        if (app_item.has_recent_use_freq()) {
            app_info.recent_use_frequency = app_item.recent_use_freq();
        }
        if (app_item.has_last_in()) {
            app_info.last_in = app_item.last_in();
        }

        snprintf(app_info.app_name, sizeof(app_info.app_name),
                    "%s", app_name.c_str());
        if (app_item.has_last_use()) {
            snprintf(app_info.last_use, sizeof(app_info.last_use),
                    "%lu", app_item.last_use());
        }

        for (auto &pkg_name : app_item.package_name()) {
            app_info.package_name.push_back(pkg_name);
        }
        if (app_item.has_install_action()) {
            app_info.install_timestamp = app_item.install_action();
        }

        CDEBUG_LOG("add dt_app_info app_name[%s] recent_use_frequency[%u] "
                "last_in[%lu] last_use[%s] install_timestamp[%u] package_name size[%u]",
                app_info.app_name, app_info.recent_use_frequency,
                app_info.last_in, app_info.last_use,
                app_info.install_timestamp, app_info.package_name.size());

        upin_dt_res.dt_applist.emplace_back(std::move(app_info));
    }
    CDEBUG_LOG("upin wise_dt_attr_info dt_applist size: %u",
            upin_dt_res.dt_applist.size());
}

void UasProcessModule::_build_dt_applist_new(
        const im::goldengate::intent::AppList &user_applist,
        wise_dt_attr_info_t &upin_dt_res) {

    char app_name_buf[MAX_APP_NAME_LENGTH] = {0};

    std::unordered_set<std::string> dt_applist_new_set;
    std::vector<const std::string*> dt_applist_new_vec;
    dt_applist_new_vec.reserve(user_applist.installed_app_list_size());

    for (auto &app_item : user_applist.installed_app_list()) {
        auto &app_name = app_item.name();
        if (app_name.empty()) {
            CDEBUG_LOG("empty app_name");
            continue;
        }

        if (app_item.type() == 1) {
            CDEBUG_LOG("app_name[%s] is filtered by type == 1", app_name.c_str());
            continue;
        }

        auto *app_name_ptr = app_name.c_str();
        if (app_name.size() >= sizeof(app_name_buf)) {
            memcpy(app_name_buf, app_name.c_str(), sizeof(app_name_buf) - 1);
            app_name_ptr = app_name_buf;
            CDEBUG_LOG("origin app_name[%s](sz=%u) truncate to app_name_buf[%s](sz=%u)",
                    app_name.c_str(), app_name.size(), app_name_buf, strlen(app_name_buf));
        }
        feedas::dict::DtApplistWhitelist value;
        if (MDict::seek<DT_APPLIST_NEW_WHITELIST, dict::DtApplistWhitelist>(
                app_name_ptr, &value) != xbuiltin::RESULT_FOUND) {
            CDEBUG_LOG("app_name[%s] not found in %s", app_name_ptr, DT_APPLIST_NEW_WHITELIST);
            continue;
        }
        // 去重并保持applist顺序
        auto res = dt_applist_new_set.emplace(app_name_ptr);
        if (!res.second) {
            CDEBUG_LOG("app_name[%s] already in dt_applist_new_set", app_name_ptr);
        } else {
            dt_applist_new_vec.push_back(&(*res.first));
            CDEBUG_LOG("put app_name[%s] into dt_applist_new_vec", res.first->c_str());
        }
    }
    CDEBUG_LOG("dt_applist_new_vec size is [%u]", dt_applist_new_vec.size());

    // 将app app_name以#分隔拼接，装入upin_dt_res.dt_applist_new里
    auto dt_applist_new_num = std::min(dt_applist_new_vec.size(),
            static_cast<size_t>(MAX_DT_APPLIST_NEW_NUM));
    for (auto i = 0U; i < dt_applist_new_num; ++i) {
        auto *app_name_ptr = dt_applist_new_vec[i];
        upin_dt_res.dt_applist_new.appendf(
                (i == 0 ? "%s" : "#%s"), app_name_ptr->c_str());
    }
    if (dt_applist_new_num == 0) {
        upin_dt_res.dt_applist_new = "-";
    }
    CDEBUG_LOG("upin wise_dt_attr_info dt_applist_new(sz=%u): %s",
                upin_dt_res.dt_applist_new.size(), upin_dt_res.dt_applist_new.c_str());
}

void UasProcessModule::_build_dt_applist_freq(
        const im::goldengate::intent::AppList &user_applist,
        wise_dt_attr_info_t &upin_dt_res) {

    std::vector<uint64_t> applist_hfreq_vec(3, 0);
    std::vector<uint64_t> applist_lfreq_vec;
    applist_lfreq_vec.reserve(5);

    uint64_t lfreq_flag = 0;

    for (auto &app_item : user_applist.installed_app_list()) {
        auto &app_name = app_item.name();
        if (app_name.empty()) {
            CDEBUG_LOG("empty app_name");
            continue;
        }

        feedas::dict::UasApplistFreq appfreq;
        if (MDict::seek<UAS_APPLIST_FREQ, dict::UasApplistFreq>(
                app_name.c_str(), &appfreq) != xbuiltin::RESULT_FOUND){
            CDEBUG_LOG("app_name[%s] not found in %s", app_name.c_str(), UAS_APPLIST_FREQ);
            continue;
        }
        uint32_t app_freq_level = appfreq.freq_level();
        uint16_t app_freq_index = appfreq.freq_index();
        CDEBUG_LOG("app_name[%s] freq_level[%u] freq_index[%u]",
                app_name.c_str(), app_freq_level, app_freq_index);

        if (app_freq_level == ApplistHighFreq) {
            uint64_t h_num = app_freq_index / 64;
            uint64_t h_index = app_freq_index % 64;
            uint64_t hfreq_vec_index = 2 - h_num;
            if (hfreq_vec_index >= 0 && hfreq_vec_index < applist_hfreq_vec.size()) {
                applist_hfreq_vec[hfreq_vec_index] += (1LU << h_index);
            }
        } else if (app_freq_level == ApplistLowFreq) {
            uint64_t pow_num = (1LU << ((3 - lfreq_flag) * 16));
            uint64_t lfreq_num = pow_num * app_freq_index;
            if (lfreq_flag == APPLIST_LFREQ_VEC_INIT) {
                applist_lfreq_vec.emplace_back(lfreq_num);
                CDEBUG_LOG("for app_freq_index[%u] push[%lu] to dt_applist_lfreq[%u]",
                        app_freq_index, lfreq_num, lfreq_flag);
            } else {
                applist_lfreq_vec.back() += lfreq_num;
                CDEBUG_LOG("for app_freq_index[%u] add[%lu] to dt_applist_lfreq[%u], after add[%lu]",
                        app_freq_index, lfreq_num, lfreq_flag, applist_lfreq_vec.back());
            }
            lfreq_flag += 1;
            lfreq_flag = lfreq_flag % 4;
        } else {
            CDEBUG_LOG("unknown app_freq_level[%u] for app_name[%s]",
                    app_freq_level, app_name.c_str());
        }
    }
    upin_dt_res.dt_applist_hfreq_vector = std::move(applist_hfreq_vec);
    upin_dt_res.dt_applist_lfreq_vector = std::move(applist_lfreq_vec);
    CDEBUG_LOG("upin wise_dt_attr_info dt_applist_hfreq_vector size: %u, "
                "dt_applist_lfreq_vector size: %u",
            upin_dt_res.dt_applist_hfreq_vector.size(),
            upin_dt_res.dt_applist_lfreq_vector.size());
}

void UasProcessModule::_trans_dt_applist_to_intention_applist(
        const std::vector<dt_app_info_t> &dt_applist, ThreadData &td) {

    std::unordered_map<std::string, UserIntentionItem> app_entity_clks_map;
    for (auto &app_info : dt_applist) {
        feedas::dict::UasAppEntityList uas_app_entity_list;
        if (MDict::seek<APP_ENTITY_DICT, feedas::dict::UasAppEntityList>(
                app_info.app_name, &uas_app_entity_list) != xbuiltin::RESULT_FOUND) {
            CDEBUG_LOG("app_name[%s] not found in %s", app_info.app_name, APP_ENTITY_DICT);
            continue;
        }
        for (auto &app_entity : uas_app_entity_list.app_entities()) {
            auto& entity = app_entity.entity();
            auto score = app_entity.score();

            auto it = app_entity_clks_map.find(entity);
            if (it != app_entity_clks_map.end()) {
                CDEBUG_LOG("app_entity[%s] already exist", entity.c_str());
                auto &intention_app = it->second;
                intention_app.click += 1.0;
                if (app_info.install_timestamp > intention_app.click_timestamp) {
                    intention_app.click_timestamp = app_info.install_timestamp;
                    intention_app.score = score;
                }
            } else {
                CDEBUG_LOG("create new app_entity[%s]", entity.c_str());
                UserIntentionItem user_intention_app_item;
                user_intention_app_item.entity = entity;
                user_intention_app_item.type = UIT_APP;
                user_intention_app_item.click = 1.0;
                user_intention_app_item.click_timestamp = app_info.install_timestamp;
                user_intention_app_item.score = score;

                app_entity_clks_map[user_intention_app_item.entity]
                    = std::move(user_intention_app_item);
            }
        }
    }
    for (auto &item : app_entity_clks_map) {
        auto &intention_app = item.second;
        CDEBUG_LOG("add user intention_app entity[%s] type[%u] click[%f] show[%f] "\
            "conv[%f] click_timestamp[%u] show_timestamp[%u] score[%f]",
                intention_app.entity.c_str(),
                intention_app.type,
                intention_app.click,
                intention_app.show,
                intention_app.conv,
                intention_app.click_timestamp,
                intention_app.show_timestamp,
                intention_app.score);

        td.user_intention_app_list.push_back(std::move(intention_app));
    }
    CDEBUG_LOG("transform dt_applist to intention_applist size: %u",
            td.user_intention_app_list.size());
}

void UasProcessModule::_parse_intent_uas_device_list(
        const google::protobuf::RepeatedPtrField<
            im::goldengate::intent::DeviceInfo> &user_device_list,
            wise_dt_attr_info_t &upin_dt_res) {
    static const char *default_series = "null";

    for (auto i = 0U; i < user_device_list.size(); ++i) {
        auto &device = user_device_list.Get(i);
        auto to_add_size = device.brand().size() + device.series().size() + 1;
        if (upin_dt_res.dt_deviceinfo.size() + to_add_size >= MAX_DT_DEVICEINFO_SIZE) {
            CDEBUG_LOG("uas device info list truncated at number[%u], total[%u] to add[%u]",
                    i, user_device_list.size(), to_add_size);
            break;
        }
        auto *series = device.series().empty() ? default_series : device.series().c_str();
        upin_dt_res.dt_deviceinfo.appendf(
                (i == 0 ? "%s#%s" : ",%s#%s"), device.brand().c_str(), series);
    }
    CDEBUG_LOG("upin wise_dt_attr_info dt_deviceinfo: %s", upin_dt_res.dt_deviceinfo.c_str());
}

void UasProcessModule::_parse_intent_uas_credit_score(
        const im::goldengate::intent::CreditScore &user_credit_score,
        wise_dt_attr_info_t &upin_dt_res) {
#define GET_USER_CREDIT_SCORE_FLOAT_FIELD(to, from, condition)             \
    if (user_credit_score.has_##from() && (condition)) {                   \
        upin_dt_res.to = static_cast<float>(user_credit_score.from());     \
        CDEBUG_LOG("upin wise_dt_attr_info %s: %f", #to, upin_dt_res.to);  \
    } else {                                                               \
        CDEBUG_LOG("uas credit_score %s value error: %f", #from,           \
                static_cast<float>(user_credit_score.from()));             \
    }
    
    GET_USER_CREDIT_SCORE_FLOAT_FIELD(acg_v2_paipaidai_score, fsu_model_1, 1);
    GET_USER_CREDIT_SCORE_FLOAT_FIELD(acg_v2_za_score,
            fsu_accident_insurance_underwrite_za_v1, 1);
    GET_USER_CREDIT_SCORE_FLOAT_FIELD(acg_v2_person_credit, person_credit, 1);
    GET_USER_CREDIT_SCORE_FLOAT_FIELD(acg_v2_small_break, break_score, 1);
    GET_USER_CREDIT_SCORE_FLOAT_FIELD(acg_v2_za_fraud, anti_fraud_score, 1);
    GET_USER_CREDIT_SCORE_FLOAT_FIELD(acg_v2_after_mid_break, after_mid_break_score, 1);
    GET_USER_CREDIT_SCORE_FLOAT_FIELD(acg_v2_mid_break, mid_break_score, 1);
    GET_USER_CREDIT_SCORE_FLOAT_FIELD(acg_v2_jiexin_score, comprehensive_risk_score, 1);

#undef GET_USER_CREDIT_SCORE_FLOAT_FIELD

    if (user_credit_score.fsu_normal_score_v1_size() >= 2) {
        upin_dt_res.acg_v2_an_fraudv1_r0 = user_credit_score.fsu_normal_score_v1(0);
        upin_dt_res.acg_v2_an_fraudv1_r1 = user_credit_score.fsu_normal_score_v1(1);

        CDEBUG_LOG("upin wise_dt_attr_info acg_v2_an_fraudv1_r0,1: %f,%f",
            upin_dt_res.acg_v2_an_fraudv1_r0, upin_dt_res.acg_v2_an_fraudv1_r1);
    } else {
        CDEBUG_LOG("uas credit_score fsu_normal_score_v1 value size error: %u",
            user_credit_score.fsu_normal_score_v1_size());
    }
    if (user_credit_score.fsu_normal_score_v2_size() >= 3) {
        upin_dt_res.acg_v2_an_fraudv2_r0 = user_credit_score.fsu_normal_score_v2(0);
        upin_dt_res.acg_v2_an_fraudv2_r1 = user_credit_score.fsu_normal_score_v2(1);
        upin_dt_res.acg_v2_an_fraudv2_r2 = user_credit_score.fsu_normal_score_v2(2);

        CDEBUG_LOG("upin wise_dt_attr_info acg_v2_an_fraudv1_r0,1,2: %f,%f,%f",
            upin_dt_res.acg_v2_an_fraudv2_r0, upin_dt_res.acg_v2_an_fraudv2_r1,
            upin_dt_res.acg_v2_an_fraudv2_r2);
    } else {
        CDEBUG_LOG("uas credit_score fsu_normal_score_v2 value size error: %u",
            user_credit_score.fsu_normal_score_v2_size());
    }

    if (user_credit_score.fsu_model_risk_intelli_v1_size() >= 2) {
        upin_dt_res.acg_v2_baixin_r0 = user_credit_score.fsu_model_risk_intelli_v1(0);
        upin_dt_res.acg_v2_baixin_r1 = user_credit_score.fsu_model_risk_intelli_v1(1);

        CDEBUG_LOG("upin wise_dt_attr_info acg_v2_baixin_r0,1: %f,%f",
            upin_dt_res.acg_v2_baixin_r0, upin_dt_res.acg_v2_baixin_r1);
    } else {
        CDEBUG_LOG("uas credit_score fsu_model_risk_intelli_v1 value size error: %u",
            user_credit_score.fsu_normal_score_v1_size());
    }

    if (user_credit_score.fsu_wx_fstreload_v1_size() >= 1) {
        upin_dt_res.acg_v2_wx_score = user_credit_score.fsu_wx_fstreload_v1(0); 
    } else {
        CDEBUG_LOG("uas credit_score fsu_wx_fstreload_v1 value size error: %u",
            user_credit_score.fsu_wx_fstreload_v1_size());
    }
}

void UasProcessModule::_parse_intent_uas_car_level(
        const google::protobuf::RepeatedPtrField<
            im::goldengate::intent::Item> &user_car_level,
        wise_dt_attr_info_t &upin_dt_res) {
    
    for (auto &car_item : user_car_level) {
        if (!car_item.has_weight()) {
            continue;
        }
        upin_dt_res.car_level_id = car_item.id();
        CDEBUG_LOG("upin wise_dt_attr_info car_level_id: %u",
            upin_dt_res.car_level_id);
    }
}

void UasProcessModule::_parse_intent_uas_house_level(
        const google::protobuf::RepeatedPtrField<
            im::goldengate::intent::Item> &user_house_level,
        wise_dt_attr_info_t &upin_dt_res) {
    
    bool house_level_code_flag = false;
    bool house_level_rank_flag = false;
    for (auto &house_item : user_house_level) {
        if (house_item.has_weight()) {
            switch (house_item.id()) {
            case 50060100: // ??????????
                if (house_level_code_flag) {
                    continue;
                }
                upin_dt_res.house_level_code = house_item.weight();
                CDEBUG_LOG("upin wise_dt_attr_info house_level_code: %u",
                    upin_dt_res.house_level_code);
                house_level_code_flag = true;
                break;
            case 50060200: // ????????
                if (house_level_rank_flag) {
                    continue;
                }
                upin_dt_res.house_level_rank = house_item.weight();
                CDEBUG_LOG("upin wise_dt_attr_info house_level_rank: %u",
                    upin_dt_res.house_level_rank);
                house_level_rank_flag = true;
                break;
            default:
                continue;
            }
        }
    }
}



void UasProcessModule::_parse_intent_uas_financial_profile(
        const google::protobuf::RepeatedPtrField<
            im::goldengate::intent::FinancialProfile> &user_financial_profile,
        wise_dt_attr_info_t &upin_dt_res) {

    for (auto &fin_item : user_financial_profile) {
        if (!fin_item.has_weight()) {
            continue;
        }
        switch (fin_item.id()) {
        case 50010100: // 高端消费指数
            upin_dt_res.acg_v2_high_consumer = static_cast<float>(fin_item.weight());
            CDEBUG_LOG("upin wise_dt_attr_info acg_v2_high_consumer: %f",
                upin_dt_res.acg_v2_high_consumer);
            break;
        case 50010300: // 职业稳定指数
            upin_dt_res.acg_v2_job_stable = static_cast<float>(fin_item.weight());
            CDEBUG_LOG("upin wise_dt_attr_info acg_v2_job_stable: %f",
                upin_dt_res.acg_v2_job_stable);
            break;
        default:
            continue;
        }
    }
}

void UasProcessModule::_parse_intent_uas_video_profile(
        const google::protobuf::RepeatedPtrField<
            im::goldengate::intent::VideoProfile> &user_video_profile,
        wise_dt_attr_info_t &upin_dt_res) {

    std::vector<video_profile_tag_t> video_profile_vec;
    video_profile_vec.reserve(user_video_profile.size());

    std::unordered_set<uint32_t> timestamp_set;
    std::unordered_set<uint32_t> gapday_set;
    time_t curr_time = time(NULL);
    uint64_t curr_time_sec = FLAGS_bda_test ? 1578541689 : curr_time;

    for (auto &video_item : user_video_profile) {
        if (!video_item.has_weight() || !video_item.has_last_ts()) {
            CDEBUG_LOG("uas video_profile tag[%s] value error: %f,%d",
                    video_item.tag().c_str(), video_item.weight(), video_item.last_ts());
            continue;
        }
        video_profile_tag_t temp;

        if (g_switches_on(use_gbk_video_profile_tag)) {
            temp.tag = video_item.tag();

        } else if (video_item.has_tag() && !video_item.tag().empty()) {
            // 意图user_profile_response接口返回数据为gbk编码，UAS老接口返回utf8，
            // 为了nodiff兼容，此处进行转码.
            auto &tag_gbk = video_item.tag();

            std::string tag_utf8(2 * tag_gbk.size(), '\0');

            auto len = ul_gbk_to_utf8(&tag_utf8[0], tag_utf8.size(), video_item.tag().c_str());
            if (len > 0) {
                tag_utf8.resize(len);
                temp.tag = std::move(tag_utf8);
                CDEBUG_LOG("translated gbk to utf8 for video profile tag[%s]", temp.tag.c_str());
            } else {
                CWARNING_LOG("failed to translate gbk to utf8 for video profile tag[%s]",
                        tag_gbk.c_str());
            }
        }
        temp.weight = video_item.weight();
        temp.ts = video_item.last_ts();

        video_profile_vec.push_back(std::move(temp));

        timestamp_set.insert(temp.ts);
        gapday_set.insert(std::max((curr_time_sec - temp.ts) / SEC_OF_DAY, 0LU));
    }

    std::sort(video_profile_vec.begin(), video_profile_vec.end(),
            uas_video_profile_tag_sort_by_weight);
    if (video_profile_vec.size() > VIDEO_PROFILE_TOP_TAG_NUM) {
        video_profile_vec.resize(VIDEO_PROFILE_TOP_TAG_NUM);
    }
    // 将tag、weight、ts拼接，装入upin_dt_res.video_profile_truncate
    for (auto it = video_profile_vec.begin();
              it != video_profile_vec.end(); ++it) {
        upin_dt_res.video_profile_truncate_tag.appendf(
                (it == video_profile_vec.begin() ? "%s" : "%%02%s"),
                it->tag.c_str());
        upin_dt_res.video_profile_truncate.appendf(
                (it == video_profile_vec.begin() ? "%s#%f#%u" : "%%02%s#%f#%u"),
                it->tag.c_str(), it->weight, it->ts);
    }
 
    if (timestamp_set.empty()) {
        CDEBUG_LOG("timestamp_size is 0");
    } else {
        std::map<int, int> weekday_clks_map;
        std::map<int, int> daytime_clks_map;
        for (auto ts : timestamp_set) {
            time_t tag_time_ts = ts;
            std::tm tag_time_tm{};  // zero initialise
            if (localtime_r(&tag_time_ts, &tag_time_tm) == nullptr) {
                CFATAL_LOG("localtime_r error");
                return;
            }
            auto wday_it = weekday_clks_map.find(tag_time_tm.tm_wday);
            if (wday_it != weekday_clks_map.end()) {
                ++(wday_it->second);
            } else {
                weekday_clks_map[tag_time_tm.tm_wday] = 1;
            }
            auto hour_interval = tag_time_tm.tm_hour / VIDEO_PROFILE_HOUR_INTERVAL;
            auto day_it = daytime_clks_map.find(hour_interval);
            if (day_it != daytime_clks_map.end()) {
                ++(day_it->second);
            } else {
                daytime_clks_map[hour_interval] = 1;
            }
        }
        for (auto it = weekday_clks_map.begin(); it != weekday_clks_map.end(); ++it) {
            upin_dt_res.video_profile_weekday_clks.appendf(
                (it == weekday_clks_map.begin() ? "%d:%d" : "%%02%d:%d"),
                it->first, it->second);
        }
        for (auto it = daytime_clks_map.begin(); it != daytime_clks_map.end(); ++it) {
            upin_dt_res.video_profile_daytime_clks.appendf(
                (it == daytime_clks_map.begin() ? "%d:%d" : "%%02%d:%d"),
                it->first, it->second);
        }
    }

    if (gapday_set.empty()) {
        CDEBUG_LOG("gapday_size is 0");
    } else {
        std::map<uint32_t, int> gapday_clks_map;
        for (auto it = gapday_set.begin(); it != gapday_set.end(); ++it) {
            auto day_interval = (*it) / VIDEO_PROFILE_DAY_INTERVAL;
            auto gapday_it = gapday_clks_map.find(day_interval);
            if (gapday_it != gapday_clks_map.end()) {
                ++(gapday_it->second);
            } else {
                gapday_clks_map[day_interval] = 1;
            }
        }
        for (auto it = gapday_clks_map.begin(); it != gapday_clks_map.end(); ++it) {
            upin_dt_res.video_profile_gapday_clks.appendf(
                (it == gapday_clks_map.begin() ? "%u:%d" : "%%02%u:%d"),
                it->first, it->second);
        }
    }
    CDEBUG_LOG("upin wise_dt_attr_info video_profile_weekday_clks[%s] "
           "video_profile_daytime_clks[%s] video_profile_gapday_clks[%s] "
           "video_profile_truncate[%s]",
            upin_dt_res.video_profile_weekday_clks.c_str(),
            upin_dt_res.video_profile_daytime_clks.c_str(),
            upin_dt_res.video_profile_gapday_clks.c_str(),
            upin_dt_res.video_profile_truncate.c_str());
}

int UasProcessModule::uas_attribute_threshold(wise_dt_attr_info_t* result) {
    CHECK_WARNING_RETURN(result != NULL);

    //年龄
    if (uas_attribute_threshold_check("AGE", result->age_weight)){
        result->age_id = 0;
        CDEBUG_LOG("uas_attribute_threshold AGE restore default value");
    }
    //性别
    if (uas_attribute_threshold_check("GENDER", result->gender_weight)){
        result->gender_id = 0;
        CDEBUG_LOG("uas_attribute_threshold GENDER restore default value");
    }
    //教育水平
    if (uas_attribute_threshold_check("EDUCATIONAL_LEVEL", result->education_weight)){
        result->educational_level_id = 0;
        CDEBUG_LOG("uas_attribute_threshold EDUCATIONAL_LEVEL restore default value");
    }
    //人生阶段
    if (uas_attribute_threshold_check("STAGE", result->stage_weight)){
        result->stage_id = 0;
        CDEBUG_LOG("uas_attribute_threshold STAGE restore default value");
    }

    return 0;
}

char UAS_ATTRIBUTE_THRESHOLD_DICT[] = "uas_attribute_threshold_dict";
bool UasProcessModule::uas_attribute_threshold_check(std::string uas_attribute_name, uint32_t uas_attribute_weight) {

    // 判断uas_attribute_name（key）是否有效
    if (uas_attribute_name == "" ){
        CDEBUG_LOG("in uas_attribute_threshold_check attribute_name invalid");
        return false;
    }

    //weight是否合法（兴趣不判断weight范围）
    if ((uas_attribute_weight >= 1 && uas_attribute_weight <= 100) || uas_attribute_name == "INTEREST") {
        feedas::dict::UasAttributeThresholdDict uas_attribute_threshold_result;
        //词典中是否配置特征对应的置信度阈值
        if (MDict::seek<UAS_ATTRIBUTE_THRESHOLD_DICT,
                dict::UasAttributeThresholdDict>(uas_attribute_name.c_str(), &uas_attribute_threshold_result)
                == xbuiltin::RESULT_FOUND) {
            uint32_t uas_attribute_threshold = uas_attribute_threshold_result.attribute_threshold();
            //weight是否小于置信度阈值
            if (uas_attribute_weight < uas_attribute_threshold){
                //特征字段还原默认值
                CDEBUG_LOG("in uas_attribute_threshold_check attribute_name[%s] weight[%u] "
                           "less than threshold[%u]",
                            uas_attribute_name.c_str(), uas_attribute_weight, uas_attribute_threshold);
                return true;
            } else {
                CDEBUG_LOG("in uas_attribute_threshold_check attribute_name[%s] weight[%u] "
                           "greater than threshold[%u]",
                            uas_attribute_name.c_str(), uas_attribute_weight, uas_attribute_threshold);
                return false;
            }
        } else {
            CDEBUG_LOG("in uas_attribute_threshold_check attribute_name[%s] not in dict",
                        uas_attribute_name.c_str());
            return false;
        }
    } else {
        CDEBUG_LOG("in uas_attribute_threshold_check attribute_name[%s] weight invalid",
                    uas_attribute_name.c_str());
        return false;
    }

    return false;
}

bool UasProcessModule::ignore_uas(im::remix::QueryContext* ctx) {
    if (g_switches_on(tu_ignore_feedas_module)) {
        if (TD(ctx).aspreq_data.bes_stra.ignore_feedas_module & TU_IGNORE_UAS) {
            CDEBUG_LOG("ignore_feedas_module is [%u], ignore uas module",
                    TD(ctx).aspreq_data.bes_stra.ignore_feedas_module);
            return true;
        }
    }

    ThreadData& td = TD(ctx);
    const aspreq_data_t& aspreq = td.aspreq_data;
    if (!aspreq.is_uas_req) {
        CDEBUG_LOG("search_id %016llx, ignored because is srcid",
                   static_cast<unsigned long long>(aspreq.qid_64));
        return true;
    }
    CDEBUG_LOG("uas is need");
    return false;
}

bool UasProcessModule::set_ignore_uas(im::remix::QueryContext* q_ctx) {
    CHECK_STAT(q_ctx != NULL, true, "q_ctx is null");
    auto* curr_ctx = get_self_context(q_ctx);
    CHECK_STAT(curr_ctx != NULL, true, "curr_ctx is null");

    if (curr_ctx->_has_set_ignore_uas) {
        CDEBUG_LOG("has ignore_uas[%u]", curr_ctx->_ignore_uas);
        return curr_ctx->_ignore_uas;
    }
    curr_ctx->_ignore_uas = ignore_uas(q_ctx);
    curr_ctx->_has_set_ignore_uas = true;
    return curr_ctx->_ignore_uas;
}

} // namespace feedas
} // namespace feed
#undef MOD_NAME
