// Copyright (c) 2019 Baidu.com, Inc. All Rights Reserved
//

#include "intentservice_process_module.h"
#include "feedas_defines.h"
#include <string>
#include <limits>
#include "data_manager_module.h"
#include "req_process_module.h"
#include "common_data_struct.h"
#include "feedas_gflags.h"
#include "feedas_ubmonitor.h"
#include "feedas_debugpf_api.h"
#include "feedas_fengsui.h"
#include "kaiwu_process_module.h"
#include <xbuiltin/DictV2.h>
#include <cmath>
#include "utility.h"
#include "cm_utility/cm_url.h"
#include "uas_process_module.h"
#include "intentservice_tuappsid_whitelist.pb.h"
#include "intentservice_conf.yacl.h"
#include "xboxcenter_process_module.h"
#include "feedas_lib_md5.h"
#include "feedas_utils.h"
#include "usercenter_process_module.h"
#include "tu_dict.pb.h"
#include "module_ioc.h"
#include "intent_did_to_kaiwu_district.pb.h"
#include "strategy_plugin_dict.pb.h"
#include "intent_session_framework.h"
#include <cstddef>

#define MOD_NAME "IntentServiceProcessModule"

#define Big2Little32(A) ((uint32_t)(A & 0xff000000) >> 24 | (uint32_t)( A & 0x00ff0000) >> 8 | \
                         (uint32_t)(A & 0x0000ff00) << 8 | (uint32_t)(A & 0x000000ff) << 24)
namespace feed {
namespace feedas {

MODULE_REGISTER(IntentServiceProcessModule)
const char* gps_prefix = "gps:";
static const unsigned int MAX_KAIWU_EI_QUERY_LIST_TO_ASPLOG_NUM = 10;
static const unsigned int MAX_KAIWU_WISE_QUERY_LIST = 202;
static const char* DEFAULT_PLATFORM_NAME = "n";
static const uint32_t UTF_TO_GBK_BUFF_SIZE = 1024;
static const uint32_t VEC_INIT_SIZE = 2;
static const uint32_t VIDEO_SESSION_IS_CLICK = 1;
static const uint32_t VIDEO_SESSION_IS_EPLAY = 2;
static const uint32_t VIDEO_SESSION_IS_KUAIHUA = 4;
static const uint32_t VIDEO_SESSION_MAX_NUMS = 20;
static const uint32_t BES_USER_ACTION_MAX_FIELDS_NUM = 14;
extern const char* URL_WILDCARD_CUID;
extern const char* MZ_URL_WILDCARD_CUID;
extern const char* URL_WILDCARD_BAIDU_ID;
extern const char* MZ_URL_WILDCARD_BAIDU_ID;
extern const char* URL_WILDCARD_IMEI;
extern const char* URL_WILDCARD_IMEI_MD5;
extern const char* MZ_URL_WILDCARD_IMEI_MD5;
extern const char* URL_WILDCARD_OAID_MD5;
extern const char* MZ_URL_WILDCARD_OAID_MD5;
extern const char* URL_WILDCARD_OAID;
extern const char* MZ_URL_WILDCARD_OAID;
extern const char* URL_WILDCARD_USER_DEVICE_MAC_MD5;
extern const char* MZ_URL_WILDCARD_USER_DEVICE_MAC_MD5;
extern const char* URL_WILDCARD_NOCOLON_MAC_MD5;
extern const char* MZ_URL_WILDCARD_NOCOLON_MAC_MD5;
extern const char* URL_WILDCARD_IDFA;
extern const char* MZ_URL_WILDCARD_IDFA;
const std::map<std::string, uint32_t> OperatorMapper = {
    {"中国移动", 1},
    {"中国联通", 2},
    {"中国电信", 3}
};

int IntentServiceProcessProcData::initialize(const im::remix::RemixConfUnit* module_conf_unit) {
    if (module_conf_unit == NULL) {
        CFATAL_LOG("module_conf_unit == NULL");
        return -1;
    }

    // Read Conf Here
    return 0;
}

int IntentServiceProcessQueryCtx::init_context() {
    
    clear();
    return 0;
}

int IntentServiceProcessQueryCtx::clear() {
    PbrpcModQueryContext::clear();
    _intentservice_ip.clear();
    _is_intentservice_valid = false;
    if (FLAGS_besas_enable_main_sf) {
        PROTOBUF_CLEAR_PTR(im::goldengate::intent::IntentAllRequest, _intentservice_request);
        PROTOBUF_CLEAR_PTR(im::goldengate::intent::IntentAllResponse, _intentservice_response);
    } else {
        _intentservice_response = NULL;
        _intentservice_request = NULL;
    }
    if (_intentservice_cntl) {
        delete _intentservice_cntl;
        _intentservice_cntl = nullptr;
    }
    _intent_dmp_info = NULL;
    _kaiwu_attr.clear_all();
    _pa_kt_list.clear();
    _hao_kan_list.clear();
    _pa_user_profile.clear();
    _pa_user_query.clear();
    _looklike_crowds.clear();
    _app_infos.clear();
    _kaiwu_education = 0;
    _getui_applist.clear();
    _getui_attribute.clear();
    _getui_device.clear();
    _getui_interest.clear();
    _getui_user_vector.clear();
    _getui_applist_info.clear();
    _getui_applist_with_active_scores.clear();
    _getui_applist_active_clusters.clear();
    _use_idm_result.clear();
    freq_locs_home.clear();
    freq_locs_company.clear();
    freqlocs_add_confidence_str.clear();
    
    _ignore_uas = true;
    _ignore_dmp = true;
    _has_set_ignore_dmp = false;
    _ignore_intent4uc = true;

    _has_set_uas_compatible = false;
    _uas_compatible = false;
    _intent_common_profile_res.clear();
    return 0;
}

// 打印notice日志
void IntentServiceProcessQueryCtx::record_notice_log(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);

    // 在此添加需要的notice日志
    ThreadData& td = TD(q_ctx);
    bsl::string& notice_log = td.notice_log_buffer;
    notice_log.appendf("intent_ip=%s ", _intentservice_ip.c_str());

    // intentservice特征打点
    IntentServiceProcessQueryCtx* intent_ctx = 
        dynamic_cast<IntentServiceProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, IntentServiceProcessModule));
    KaiwuProcessQueryCtx* kaiwu_ctx = 
        dynamic_cast<KaiwuProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, KaiwuProcessModule));
    CHECK_NULL_VOID(intent_ctx != NULL && kaiwu_ctx != NULL);
    if (g_switches_on(add_new_intent)) {
        notice_log.appendf("intent_st=%u|%u|%u|%u|%u|%u|%u|%u|%u|%u|%u|%u|%u|%u|%u|%u|%u|%u ",
                (uint32_t)_is_intentservice_valid,
                (uint32_t)_looklike_crowds.size(),
                (uint32_t)_pa_user_profile.size(),
                (uint32_t)_kaiwu_attr.kaiwu_ei_query_list_info_list.size(),
                (uint32_t)_kaiwu_attr.kaiwu_rest_ei_query_list_info_list.size(),
                (uint32_t)_kaiwu_attr.kaiwu_30day_wise_query_list.size(),
                (uint32_t)_kaiwu_attr.kaiwu_interest_list.size(),
                (uint32_t)_kaiwu_attr.kaiwu_user_locations.current_locations_size(),
                (uint32_t)_app_infos.size(),
                (uint32_t)_hao_kan_list.size(),
                (uint32_t)_pa_kt_list.size(),
                (uint32_t)_pa_user_query.size(),
                (uint32_t)_getui_attribute.size(),
                (uint32_t)_getui_device.size(),
                (uint32_t)_getui_interest.size(),
                (uint32_t)_getui_applist.size(),
                (uint32_t)_getui_user_vector.size(),
                (uint32_t)_getui_applist_info.size()
                );
    } else {
        notice_log.appendf("intent_st=%u|%u|%u ",
                (uint32_t)_is_intentservice_valid,
                (uint32_t)kaiwu_ctx->_looklike_crowds.size(),
                (uint32_t)kaiwu_ctx->_pa_user_profile.size());
    }
    notice_log.appendf("idm=");
    for (auto v : _use_idm_result) {
        notice_log.appendf("%u|", v);
    }
    notice_log.appendf(" ");
    if (g_switches_on(dynamic_jianfang_entity_control_notice)) {
        notice_log.appendf("jfe=(%u|%u|%u) ", td.jf_show_size, td.jf_entity_cnt, td.jf_entity_filt_cnt);
    }

    if (g_switches_on(write_index_log)) {
        record_index_log(q_ctx);
    }
    return;
}

// 添加监控项
void IntentServiceProcessQueryCtx::record_monitor_items(im::remix::QueryContext* qctx) {
    CHECK_NULL_VOID(qctx);
    FEEDAS_ADD_MONITOR(ubmonitor::INTENTSERVICE_PROCESS_TIME, _mod_query_time.usec_elapsed());
}

void IntentServiceProcessQueryCtx::record_index_log(im::remix::QueryContext *qctx) {
    CHECK_NULL_VOID(qctx);
}

im::remix::remix_ret_t IntentServiceProcessModule::prepare_request(
        im::remix::Environment *env,
        im::remix::QueryContext *q_ctx) {
    MriLatencyTracer mri_tracer(&INTENT_REQ);
    CHECK_WARNING_RETURN_REMIX(env != NULL && q_ctx != NULL);

    IntentServiceProcessQueryCtx* curr_ctx = dynamic_cast<IntentServiceProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, IntentServiceProcessModule));
    CHECK_WARNING_RETURN_REMIX(curr_ctx != NULL);

    im::goldengate::intent::IntentAllRequest* intentservice_request = nullptr;
    if (FLAGS_besas_enable_main_sf) {
        if (curr_ctx->_intentservice_request == nullptr) {
            intentservice_request = new (std::nothrow) im::goldengate::intent::IntentAllRequest();
            curr_ctx->_intentservice_request = intentservice_request;
        } else {
            intentservice_request = curr_ctx->_intentservice_request;
        }
    } else {
        intentservice_request = dynamic_cast<im::goldengate::intent::IntentAllRequest*>(q_ctx->alloc_message(_request_message_name));
    }
    CHECK_FATAL_RETURN_REMIX(intentservice_request != NULL);

    CHECK_FUNC(make_intentservice_resquest(q_ctx, intentservice_request) == 0,
            im::remix::REMIX_ERROR, "make_intentservice_resquest fail");
    
    ////////// FETE_TRACE_LOG //////////
    if (FLAGS_qa_fete_trace) {
        print_fete_trace_log(TD(q_ctx).aspreq_data.qid_64, "intentservice", FETE_TRACE_REQUEST, intentservice_request);
    }
    ////////// FETE_TRACE_LOG //////////
    im::rpc::GSTRpcController* cntl = nullptr;
    if (FLAGS_besas_enable_main_sf) {
        cntl = new (std::nothrow) im::rpc::GSTRpcController();
        curr_ctx->_intentservice_cntl = cntl;
    } else {
        cntl = q_ctx->alloc_rpc_controller();
    }
    CHECK_WARNING_RETURN_REMIX(cntl != NULL);
    cntl->set_partition(0);
    cntl->set_qid(TD(q_ctx).aspreq_data.qid_64);
    set_ovlexp(cntl, q_ctx);

    im::goldengate::intent::IntentAllResponse* intentservice_response = nullptr;
    if (FLAGS_besas_enable_main_sf) {
        if (curr_ctx->_intentservice_response == nullptr) {
            intentservice_response = new (std::nothrow) im::goldengate::intent::IntentAllResponse();
            curr_ctx->_intentservice_response = intentservice_response;
        } else {
            intentservice_response = curr_ctx->_intentservice_response;
        }
        CHECK_WARNING_RETURN_REMIX(intentservice_response != NULL);
        curr_ctx->add_request(cntl, intentservice_request, intentservice_response);
    } else {
        add_request(q_ctx, cntl, intentservice_request);
    }
    
    CDEBUG_LOG( "prepare intentservice request sucess");

    return im::remix::REMIX_GO_ON;
}

im::remix::remix_ret_t IntentServiceProcessModule::handle_response(
        im::remix::Environment *env,
        im::remix::QueryContext *q_ctx) {
    MriLatencyTracer mri_tracer(&INTENT_PARSE);

    CHECK_WARNING_RETURN_REMIX(env != NULL && q_ctx != NULL);

    IntentServiceProcessQueryCtx* curr_ctx = dynamic_cast<IntentServiceProcessQueryCtx*>(get_self_context(q_ctx));
    CHECK_WARNING_RETURN_REMIX(curr_ctx != NULL);

    ::google::protobuf::RpcController* rpc_cntl = NULL;
    im::goldengate::intent::IntentAllResponse* response
        = dynamic_cast<im::goldengate::intent::IntentAllResponse*>(get_response(q_ctx, 0, &rpc_cntl));
    im::rpc::GSTRpcController* cntl = dynamic_cast<im::rpc::GSTRpcController*>(rpc_cntl);
    CHECK_WARNING_RETURN_REMIX(cntl != NULL);
    CHECK_WARNING_RETURN_REMIX(response != NULL);
    im::gst::GSTController* gst_cntl = cntl->get_transport_controller();
    CHECK_WARNING_RETURN_REMIX(gst_cntl != NULL);
    curr_ctx->_intentservice_ip = gst_cntl->get_ip();
    CDEBUG_LOG("intentservice ip[%s]", gst_cntl->get_ip());

    if (g_switches_on(asplog_record_latency)) {
        TD(q_ctx).elastic_manager.set_latency(ELASTIC_CONTROL_MODULE::INTENTSERVICE_MODULE, cntl);
    }
    bool gst_succ = false;
    
    if (cntl->Failed()) {
        CWARNING_LOG("receive intentservice response fail[%s] for src[%u]", cntl->ErrorText().c_str(),
                TD(q_ctx).aspreq_data.src_id[0]);
        add_intent_succ_mri_log(q_ctx, gst_succ);
        return im::remix::REMIX_ERROR;
    } else {
        gst_succ = true;
    }

    curr_ctx->_is_intentservice_valid = true;
    curr_ctx->_intentservice_response = response;
    CDEBUG_LOG("get intentservice response[%s]", curr_ctx->_intentservice_response->ShortDebugString().c_str());

    ////////// FETE_TRACE_LOG //////////
    if (FLAGS_qa_fete_trace) {
        print_fete_trace_log(TD(q_ctx).aspreq_data.qid_64, "intentservice", FETE_TRACE_RESPONSE, response);
    }
    ////////// FETE_TRACE_LOG //////////

    CHECK_FUNC(parse_response(q_ctx) == 0, im::remix::REMIX_ERROR, "parse intentservice response fail");

    if (g_switches_on(intentservice_entity)) {
        if (get_merged_intention(q_ctx) != 0) {
            CWARNING_LOG("get merged intention failed");
        }
    }
    
    add_intent_succ_mri_log(q_ctx, gst_succ);

    return im::remix::REMIX_GO_ON;
}
int IntentServiceProcessModule::set_feature_to_location(
        const uap::proto::interface::UserLocationFeatureItem& loc_feature_item, 
        uap::utility::ei_transformer::mizong::Location* loc) {
    CHECK_WARNING_RETURN(loc);
    if (loc_feature_item.has_property()) {
        const uap::proto::interface::UserLocationFeatureProperty& property = 
            loc_feature_item.property();
        loc->set_interest_weight(1000);
        CHECK_AND_SET_FIELD(property, interest_weight, loc, interest_weight);
        loc->set_confidence(1);
        CHECK_AND_SET_FIELD(property, confidence, loc, confidence);
        CHECK_AND_SET_FIELD(property, country, loc, country);
        CHECK_AND_SET_FIELD(property, province, loc, province);
        CHECK_AND_SET_FIELD(property, city, loc, city);
        CHECK_AND_SET_FIELD(property, district, loc, district);
        CHECK_AND_SET_REPEATED_FIELD(property, classification_id, loc, classification_id);
        CHECK_AND_SET_REPEATED_FIELD(property, region, loc, region);
        if (property.has_mct_lat_lng()) {
            loc->mutable_mct_lat_lng()->set_lng(property.mct_lat_lng().lng());
            loc->mutable_mct_lat_lng()->set_lat(property.mct_lat_lng().lat());
        }
        for (int i = 0; i < property.point_type_size(); ++i) {
            switch (property.point_type(i))
            {
                case uap::proto::interface::UserLocationFeatureProperty::HOME:
                    loc->add_type(uap::utility::ei_transformer::mizong::Location::HOME);
                    break;
                case uap::proto::interface::UserLocationFeatureProperty::OFFICE:
                    loc->add_type(uap::utility::ei_transformer::mizong::Location::OFFICE);
                    break;
                case uap::proto::interface::UserLocationFeatureProperty::MERCHANT:
                    loc->add_type(uap::utility::ei_transformer::mizong::Location::MERCHANT);
                    break;
                case uap::proto::interface::UserLocationFeatureProperty::BUILDING:
                    loc->add_type(uap::utility::ei_transformer::mizong::Location::BUILDING);
                    break;
                case uap::proto::interface::UserLocationFeatureProperty::POINT:
                    loc->add_type(uap::utility::ei_transformer::mizong::Location::POINT);
                    break;
                case uap::proto::interface::UserLocationFeatureProperty::TRAVEL:
                    loc->add_type(uap::utility::ei_transformer::mizong::Location::TRAVEL);
                    break;
                case uap::proto::interface::UserLocationFeatureProperty::FAVOR_REGION:
                    loc->add_type(uap::utility::ei_transformer::mizong::Location::FAVOR_REGION);
                    break;
                
                default:
                    break;
            }
        }
        for (int i = 0; i < property.lbs_times_size(); ++i) {
            const uap::proto::interface::UserLocationFeatureProperty::LBSTimeInfo& time = property.lbs_times(i);
            loc->add_timestamp_s(time.timestamp());
            CHECK_AND_SET_FIELD(time, duration_s, loc, duration_s);
        }
    }
    CHECK_AND_SET_FIELD(loc_feature_item.basic(), id, loc, poi_id);
    CHECK_AND_SET_FIELD(loc_feature_item.basic(), text, loc, unsigned_poi_name);
    return 0;
}
int IntentServiceProcessModule::parse_haokan_list(const im::goldengate::intent::DMPResponse& dmp_response, im::remix::QueryContext* q_ctx) {

    CHECK_WARNING_RETURN(q_ctx != NULL);
    IntentServiceProcessQueryCtx* curr_ctx = get_self_context(q_ctx);
    CHECK_WARNING_RETURN(curr_ctx != NULL);
    
    curr_ctx->_hao_kan_list.resize(dmp_response.haokan_list_size());
    for (int i = 0; i < dmp_response.haokan_list_size(); ++i) {
        kaiwu::kaiwu4nad::Haokan* haokan = &curr_ctx->_hao_kan_list[i];
        const uap::proto::interface::HaokanItem& haokan_item = dmp_response.haokan_list(i);
        CHECK_AND_SET_FIELD(haokan_item.basic(), id, haokan, vid);
        CHECK_AND_SET_FIELD(haokan_item.basic(), timestamp, haokan, timestamp);
        CHECK_AND_SET_FIELD(haokan_item, watch_time, haokan, playing_time);
        uint32_t behavior_source = 0;
        for (int j = 0; j < haokan_item.basic().source_size(); ++j) {
            behavior_source |= haokan_item.basic().source(j);
        }
        if (behavior_source == 1) {
            haokan->set_behavior_src(kaiwu::kaiwu4nad::Haokan::SHOUBAI_BAR_VIDEO_CLICK);
        } else {
            haokan->set_behavior_src(kaiwu::kaiwu4nad::Haokan::HAOKAN_CLICK);
        }
        CDEBUG_LOG("intent haokan:%s", haokan->DebugString().c_str());
    }
    return 0;
}
int IntentServiceProcessModule::parse_pa_kt_list(const im::goldengate::intent::DMPResponse& dmp_response, im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    IntentServiceProcessQueryCtx* curr_ctx = get_self_context(q_ctx);
    CHECK_WARNING_RETURN(curr_ctx != NULL);
    curr_ctx->_pa_kt_list.resize(dmp_response.pa_bid_word_size());
    for (int i = 0; i < dmp_response.pa_bid_word_size(); ++i) {
        kaiwu::kaiwu4nad::EIQueryItem* pa_kt_word = &curr_ctx->_pa_kt_list[i];
        if (!pa_kt_word) {
            continue;
        }
        const uap::proto::interface::PaBidWordItem& pa_bid_word = dmp_response.pa_bid_word(i);
        CHECK_AND_SET_FIELD(pa_bid_word.basic(), id, pa_kt_word, ei_id);
        uint32_t behavior_source = 0;
        for (int j = 0; j < pa_bid_word.basic().source_size(); ++j) {
            behavior_source |= pa_bid_word.basic().source(j);
        }
        pa_kt_word->set_behavior_source(behavior_source);
        uint32_t behavior_type = 
            uap::proto::dmp::UserFeature::EntityIntention::QUERY | uap::proto::dmp::UserFeature::EntityIntention::CLICK;
        pa_kt_word->set_behavior_type(behavior_type); 
        CHECK_AND_SET_FIELD(pa_bid_word.basic(), weight, pa_kt_word, weight);
        CHECK_AND_SET_FIELD(pa_bid_word.basic(), weight, pa_kt_word, partial_match_score);
        CHECK_AND_SET_FIELD(pa_bid_word.basic(), timestamp, pa_kt_word, timestamp);
        CDEBUG_LOG("intent pa_kt_list:%s", pa_kt_word->DebugString().c_str());
    }
    return 0;
}

int IntentServiceProcessModule::parse_pa_user_query(
        const im::goldengate::intent::DMPResponse& dmp_response, im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    IntentServiceProcessQueryCtx* curr_ctx = get_self_context(q_ctx);
    CHECK_WARNING_RETURN(curr_ctx != NULL);
    curr_ctx->_pa_user_query.resize(dmp_response.user_query_size());
    for (int i = 0; i < dmp_response.user_query_size(); ++i) {
        kaiwu::kaiwu4nad::QueryItem* pa_user_query = &curr_ctx->_pa_user_query[i];
        if (!pa_user_query) {
            continue;
        }
        const uap::proto::interface::UserFeatureBasic& query_item = dmp_response.user_query(i).basic();
        pa_user_query->set_timestamp(query_item.timestamp());
        pa_user_query->set_query(query_item.text());
        CDEBUG_LOG("intent pa_user_query:%s", pa_user_query->DebugString().c_str());
    }

    return 0;
}

int IntentServiceProcessModule::fill_flow_info(im::remix::QueryContext* q_ctx,
        im::goldengate::intent::IntentAllRequest* intentservice_request) {
    CHECK_WARNING_RETURN(q_ctx != NULL && intentservice_request != NULL);
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& asp_req = td.aspreq_data;
    uint32_t src_id = asp_req.src_id[0];
    const SrcInfoDesc* src_info = PD()->get_src_info_conf(src_id);
    CHECK_STAT(src_info != NULL, -1, "src_info is null");
    im::goldengate::intent::FlowInfo* flow_info = intentservice_request->mutable_flow_info();
    if (!flow_info) {
        return -1;
    }
    if (asp_req.user_ip == 0) {
        flow_info->set_ipv6(asp_req.user_ipv6_str);
    } else {
        flow_info->set_ip(Big2Little32(asp_req.user_ip));
    }
    if (g_switches_on(enable_ipdx_support_other_pidcid)) {
        CDEBUG_LOG("set ip hit witches2");
        if(asp_req.ipdx_ip != 0){
            CDEBUG_LOG("set ip hit witches2 set ip==[%d]", asp_req.ipdx_ip);
            flow_info->set_other_ipv4(Big2Little32(asp_req.ipdx_ip));
        }
    }
    flow_info->set_mob_os_id(td.aspreq_data.os_id);
    switch (src_info->flow_type()) {
        case FLOW_TYPE_APP:
            flow_info->add_flow_type(im::goldengate::intent::APP);
            break;
        case FLOW_TYPE_WAP:
            flow_info->add_flow_type(im::goldengate::intent::WAP);
            break;
    }
    if (asp_req.mob_cuid[0] != '\0') {
        im::goldengate::intent::idm::UserId* user_id = flow_info->add_user_ids();
        CHECK_STAT_FATAL(user_id != NULL, -1, "user_id is null");
        user_id->set_type(im::goldengate::intent::idm::CUID);
        user_id->set_id(asp_req.mob_cuid);

        if (g_switches_on(enable_bes_req_dump)) {
            baidu::feedas::bes_req_dump_pblog::ReqId* add_req_id = TD(q_ctx).bes_req_dump->add_req();
            add_req_id->set_stage(AS_INTENTSERVICE);
            add_req_id->set_id_type(DUMP_CUID);
            add_req_id->set_id_value(user_id->id());
            CDEBUG_LOG("bes_req_dump: stage[%u] id_type[%u] id_value[%s]",
                    add_req_id->stage(), add_req_id->id_type(), add_req_id->id_value().c_str());
        }
    }
    if (asp_req.baidu_id[0] != '\0') {
        im::goldengate::intent::idm::UserId* user_id = flow_info->add_user_ids();
        CHECK_STAT_FATAL(user_id != NULL, -1, "user_id is null");
        user_id->set_type(im::goldengate::intent::idm::BAIDUID);
        user_id->set_id(asp_req.baidu_id);

        if (g_switches_on(enable_bes_req_dump)) {
            baidu::feedas::bes_req_dump_pblog::ReqId* add_req_id = TD(q_ctx).bes_req_dump->add_req();
            add_req_id->set_stage(AS_INTENTSERVICE);
            add_req_id->set_id_type(DUMP_BAIDU_ID);
            add_req_id->set_id_value(user_id->id());
            CDEBUG_LOG("bes_req_dump: stage[%u] id_type[%u] id_value[%s]",
                    add_req_id->stage(), add_req_id->id_type(), add_req_id->id_value().c_str());
        }
    }
    if (asp_req.imei[0] != '\0') {
        im::goldengate::intent::idm::UserId* user_id = flow_info->add_user_ids();
        CHECK_STAT_FATAL(user_id != NULL, -1, "user_id is null");
        user_id->set_type(im::goldengate::intent::idm::IMEI);
        user_id->set_id(asp_req.imei);

        if (g_switches_on(enable_bes_req_dump)) {
            baidu::feedas::bes_req_dump_pblog::ReqId* add_req_id = TD(q_ctx).bes_req_dump->add_req();
            add_req_id->set_stage(AS_INTENTSERVICE);
            add_req_id->set_id_type(DUMP_IMEI);
            add_req_id->set_id_value(user_id->id());
            CDEBUG_LOG("bes_req_dump: stage[%u] id_type[%u] id_value[%s]",
                    add_req_id->stage(), add_req_id->id_type(), add_req_id->id_value().c_str());
        }
    }
    if (asp_req.imei_md5[0] != '\0') {
        im::goldengate::intent::idm::UserId* user_id = flow_info->add_user_ids();
        CHECK_STAT_FATAL(user_id != NULL, -1, "user_id is null");
        user_id->set_type(im::goldengate::intent::idm::IMEI_MD5);
        user_id->set_id(asp_req.imei_md5);

        if (g_switches_on(enable_bes_req_dump)) {
            baidu::feedas::bes_req_dump_pblog::ReqId* add_req_id = TD(q_ctx).bes_req_dump->add_req();
            add_req_id->set_stage(AS_INTENTSERVICE);
            add_req_id->set_id_type(DUMP_IMEI_MD5);
            add_req_id->set_id_value(user_id->id());
            CDEBUG_LOG("bes_req_dump: stage[%u] id_type[%u] id_value[%s]",
                    add_req_id->stage(), add_req_id->id_type(), add_req_id->id_value().c_str());
        }
    }
    if (asp_req.idfa[0] != '\0') {
        im::goldengate::intent::idm::UserId* user_id = flow_info->add_user_ids();
        CHECK_STAT_FATAL(user_id != NULL, -1, "user_id is null");
        user_id->set_type(im::goldengate::intent::idm::IDFA);
        user_id->set_id(asp_req.idfa);
        if (g_switches_on(enable_bes_req_dump)) {
            baidu::feedas::bes_req_dump_pblog::ReqId* add_req_id = TD(q_ctx).bes_req_dump->add_req();
            add_req_id->set_stage(AS_INTENTSERVICE);
            add_req_id->set_id_type(DUMP_IDFA);
            add_req_id->set_id_value(user_id->id());
            CDEBUG_LOG("bes_req_dump: stage[%u] id_type[%u] id_value[%s]",
                    add_req_id->stage(), add_req_id->id_type(), add_req_id->id_value().c_str());
        }
        char idfa_md5[NORMAL_BUFFER_LEN];
        MDString(idfa_md5, asp_req.idfa);
        if (idfa_md5[0] != '\0') {
            im::goldengate::intent::idm::UserId* user_id = flow_info->add_user_ids();
            CHECK_STAT_FATAL(user_id != NULL, -1, "user_id is null");
            user_id->set_type(im::goldengate::intent::idm::IDFA_MD5);
            user_id->set_id(idfa_md5);

            if (g_switches_on(enable_bes_req_dump)) {
                baidu::feedas::bes_req_dump_pblog::ReqId* add_req_id = TD(q_ctx).bes_req_dump->add_req();
                add_req_id->set_stage(AS_INTENTSERVICE);
                add_req_id->set_id_type(DUMP_IDFA_MD5);
                add_req_id->set_id_value(user_id->id());
                CDEBUG_LOG("bes_req_dump: stage[%u] id_type[%u] id_value[%s]",
                    add_req_id->stage(), add_req_id->id_type(), add_req_id->id_value().c_str());
            }
        }
    }
    if (asp_req.oaid[0] != '\0') {
        im::goldengate::intent::idm::UserId* user_id = flow_info->add_user_ids();
        CHECK_STAT_FATAL(user_id != NULL, -1, "user_id is null");
        user_id->set_type(im::goldengate::intent::idm::OAID);
        user_id->set_id(asp_req.oaid);

        if (g_switches_on(enable_bes_req_dump)) {
            baidu::feedas::bes_req_dump_pblog::ReqId* add_req_id = TD(q_ctx).bes_req_dump->add_req();
            add_req_id->set_stage(AS_INTENTSERVICE);
            add_req_id->set_id_type(DUMP_OAID);
            add_req_id->set_id_value(user_id->id());
            CDEBUG_LOG("bes_req_dump: stage[%u] id_type[%u] id_value[%s]",
                    add_req_id->stage(), add_req_id->id_type(), add_req_id->id_value().c_str());
        }
    }
    if (asp_req.oaid_md5[0] != '\0') {
        im::goldengate::intent::idm::UserId* user_id = flow_info->add_user_ids();
        CHECK_STAT_FATAL(user_id != NULL, -1, "user_id is null");
        user_id->set_type(im::goldengate::intent::idm::OAID_MD5);
        user_id->set_id(asp_req.oaid_md5);

        if (g_switches_on(enable_bes_req_dump)) {
            baidu::feedas::bes_req_dump_pblog::ReqId* add_req_id = TD(q_ctx).bes_req_dump->add_req();
            add_req_id->set_stage(AS_INTENTSERVICE);
            add_req_id->set_id_type(DUMP_OAID_MD5);
            add_req_id->set_id_value(user_id->id());
            CDEBUG_LOG("bes_req_dump: stage[%u] id_type[%u] id_value[%s]",
                    add_req_id->stage(), add_req_id->id_type(), add_req_id->id_value().c_str());
        }
    }

    if (g_switches_on(udwid_pass_intent) && !asp_req.udwid.empty()) {
        im::goldengate::intent::idm::UserId* user_id = flow_info->add_user_ids();
        CHECK_STAT_FATAL(user_id!= NULL, -1, "user_id is null");
        user_id->set_type(im::goldengate::intent::idm::UDWID);
        user_id->set_id(asp_req.udwid);
        CDEBUG_LOG("pass udwid [%s] to intent", user_id->id().c_str());
    }

    if (g_switches_on(enable_intent_user_action)) {
        const feed::BesDeviceIdInfo& bes_device_id_info_src = TD(q_ctx).aspreq_data.bes_device_id_info;
        if (bes_device_id_info_src.has_device_id() && bes_device_id_info_src.device_id().has_id()
            && bes_device_id_info_src.device_id().id().length() > 0) {
            const std::string& device_id_v2 = bes_device_id_info_src.device_id().id();
            flow_info->set_device_id_v2(device_id_v2.c_str());
            CDEBUG_LOG("set_intent_flow_info_with_deviceIdV2: [%s]", device_id_v2.c_str());
        }
    }

    if (g_switches_on(enable_intent_deviceid)) {
        if (asp_req.device_id[0] != '\0') {
            flow_info->set_device_id(asp_req.device_id);
        }
        CDEBUG_LOG("set_intent_flow_info_with_deviceId: [%s]", asp_req.device_id);
    }

    if (g_switches_on(enable_passport_id_pass_through)) {
        if (asp_req.android_id[0] != '\0') {
            im::goldengate::intent::idm::UserId* user_id = flow_info->add_user_ids();
            CHECK_STAT_FATAL(user_id != NULL, -1, "user_id is null");
            user_id->set_type(im::goldengate::intent::idm::ANDROID_ID);
            user_id->set_id(asp_req.android_id);

            if (g_switches_on(enable_bes_req_dump)) {
                baidu::feedas::bes_req_dump_pblog::ReqId* add_req_id = TD(q_ctx).bes_req_dump->add_req();
                add_req_id->set_stage(AS_INTENTSERVICE);
                add_req_id->set_id_type(DUMP_OAID_MD5);
                add_req_id->set_id_value(user_id->id());
                CDEBUG_LOG("bes_req_dump: stage[%u] id_type[%u] id_value[%s]",
                    add_req_id->stage(), add_req_id->id_type(), add_req_id->id_value().c_str());
            }
        }
        if (asp_req.mac[0] != '\0') {
            im::goldengate::intent::idm::UserId* user_id = flow_info->add_user_ids();
            CHECK_STAT_FATAL(user_id != NULL, -1, "user_id is null");
            user_id->set_type(im::goldengate::intent::idm::MAC);
            user_id->set_id(asp_req.mac);

            if (g_switches_on(enable_bes_req_dump)) {
                baidu::feedas::bes_req_dump_pblog::ReqId* add_req_id = TD(q_ctx).bes_req_dump->add_req();
                add_req_id->set_stage(AS_INTENTSERVICE);
                add_req_id->set_id_type(DUMP_MAC);
                add_req_id->set_id_value(user_id->id());
                CDEBUG_LOG("bes_req_dump: stage[%u] id_type[%u] id_value[%s]",
                    add_req_id->stage(), add_req_id->id_type(), add_req_id->id_value().c_str());
            }
        }
        if (asp_req.passport_user_id != 0) {
            im::goldengate::intent::idm::UserId* user_id = flow_info->add_user_ids();
            CHECK_STAT_FATAL(user_id != NULL, -1, "user_id is null");
            user_id->set_type(im::goldengate::intent::idm::USERID);
            user_id->set_id(std::to_string(asp_req.passport_user_id));

            if (g_switches_on(enable_bes_req_dump)) {
                baidu::feedas::bes_req_dump_pblog::ReqId* add_req_id = TD(q_ctx).bes_req_dump->add_req();
                add_req_id->set_stage(AS_INTENTSERVICE);
                add_req_id->set_id_type(DUMP_PASSPORT_ID);
                add_req_id->set_id_value(user_id->id());
                CDEBUG_LOG("bes_req_dump: stage[%u] id_type[%u] id_value[%s]",
                    add_req_id->stage(), add_req_id->id_type(), add_req_id->id_value().c_str());
            }
        }
    }

    for (int i = 0; i < td.aspreq_data.caid_company_group.size(); ++i) {
        const caid_company_group_t& caid_company_group = td.aspreq_data.caid_company_group[i];
        uint32_t vendor;
        uint64_t generate_timestamp;
        try {
            vendor = std::stoul(caid_company_group.vendor);
            generate_timestamp = std::stoull(caid_company_group.generateTime);
        } catch (...) {
            CWARNING_LOG("error caid in vendor[%s] and generate_timestamp[%s]",
                    caid_company_group.vendor.c_str(), caid_company_group.generateTime.c_str());
            continue;
        }

        for (int j = 0; j < caid_company_group.caid_version_group_vec.size(); ++j) {
            const caid_version_group_t& caid_version_group = caid_company_group.caid_version_group_vec[j];

            im::goldengate::intent::idm::UserId* user_id = flow_info->add_user_ids();
            CHECK_STAT_FATAL(user_id != NULL, -1, "user_id is null");

            user_id->set_type(im::goldengate::intent::idm::CAID);
            user_id->set_vendor(vendor);
            user_id->set_generate_timestamp(generate_timestamp);
            user_id->set_version(caid_version_group.version);
            user_id->set_id(caid_version_group.caid);
            CDEBUG_LOG("add caid[%s] vendor[%u] generate_timestamp[%lu] version[%s] to IntentServiceReq",
                    caid_version_group.caid.c_str(), vendor, generate_timestamp, caid_version_group.version.c_str());

            if (g_switches_on(enable_bes_req_dump)) {
                baidu::feedas::bes_req_dump_pblog::ReqId* add_req_id = TD(q_ctx).bes_req_dump->add_req();
                add_req_id->set_stage(AS_INTENTSERVICE);
                add_req_id->set_id_type(DUMP_CAID);
                add_req_id->set_id_value(user_id->id());
                CDEBUG_LOG("bes_req_dump: stage[%u] id_type[%u] id_value[%s]",
                    add_req_id->stage(), add_req_id->id_type(), add_req_id->id_value().c_str());
            }
        }
    }

    // 厂商流量请求意图中台升级预取功能，需要填充adx下发原始sid
    if (g_switches_on(enable_as_req_intent_upgrade)) {
        const std::string& as_req_intent_upgrade_srcids = PD()->global_params_conf->as_req_intent_upgrade_srcids();
        if (is_src_in_config(as_req_intent_upgrade_srcids, src_id) && asp_req.adx_trans_req.has_search_id()) {
            uint64_t adx_sid;
            adx_sid = std::strtoul(asp_req.adx_trans_req.search_id().c_str(), NULL, 16);
            flow_info->set_search_id(adx_sid);
            CDEBUG_LOG("src_id[%u] in as_req_intent_upgrade_srcids sid16=[%s] sid=[%lu]", src_id, asp_req.adx_trans_req.search_id().c_str(), adx_sid);
        } else {
            CDEBUG_LOG("src_id[%u] not in as_req_intent_upgrade_srcids", src_id);
            flow_info->set_search_id(asp_req.qid_64);
        }
    } else {
        flow_info->set_search_id(asp_req.qid_64);
    }

    for (int index = 0; index < asp_req.src_num && index < MAX_SRC_NUM; ++index) {
        flow_info->add_srcids(asp_req.src_id[index]);
    }
    if (g_switches_on(enable_cmatch_wbwsid_in_flow_info)) {
        flow_info->set_client_id(im::goldengate::intent::FEEDAS);
        flow_info->set_wbwsid(asp_req.browser_id);
        CDEBUG_LOG("fill wbwsid[%u] in flow info", flow_info->wbwsid());
        for (int index = 0; index < asp_req.src_num && index < MAX_SRC_NUM; ++index) {
            flow_info->add_cmatch_list(asp_req.cmatch[index]);
        }
        CDEBUG_LOG("fill %d cmatch in flow info", flow_info->cmatch_list_size());
    }

    CDEBUG_LOG("getui flow_info[%s]", flow_info->DebugString().c_str());
    return 0;
}

int IntentServiceProcessModule::fill_flow_info_new(im::remix::QueryContext* q_ctx,
        im::goldengate::intent::FlowInfo* flow_info) {
    CHECK_WARNING_RETURN(q_ctx != NULL && flow_info != NULL);
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& asp_req = td.aspreq_data;
    uint32_t src_id = asp_req.src_id[0];
    const SrcInfoDesc* src_info = td.src_info;
    CHECK_STAT(src_info != NULL, -1, "src_info is null");
    flow_info->set_client_id(im::goldengate::intent::FEEDAS);
    flow_info->set_search_id(asp_req.qid_64);
    if (asp_req.user_ip == 0) {
        flow_info->set_ipv6(asp_req.user_ipv6_str);
    } else {
        flow_info->set_ip(Big2Little32(asp_req.user_ip));
    }
    if(asp_req.ipdx_ip != 0){
        CDEBUG_LOG("flow_info set other_ipv4 with ipdx_ip[%d]", asp_req.ipdx_ip);
        flow_info->set_other_ipv4(Big2Little32(asp_req.ipdx_ip));
    }
    flow_info->set_pv_info(im::goldengate::intent::FEEDAS_BASIC); // 14
    flow_info->set_wbwsid(asp_req.browser_id);
    flow_info->set_mob_os_id(asp_req.os_id);

    switch (src_info->flow_type()) {
        case FLOW_TYPE_APP:
            flow_info->add_flow_type(im::goldengate::intent::APP);
            break;
        case FLOW_TYPE_WAP:
            flow_info->add_flow_type(im::goldengate::intent::WAP);
            break;
    }

    int src_num = min(asp_req.src_num, MAX_SRC_NUM);
    for (int idx = 0; idx < src_num; ++idx) {
        flow_info->add_srcids(asp_req.src_id[idx]);
        flow_info->add_cmatch_list(asp_req.cmatch[idx]);
    }

    if (asp_req.mob_cuid[0] != '\0') {
        im::goldengate::intent::idm::UserId* user_id = flow_info->add_user_ids();
        CHECK_STAT_FATAL(user_id != NULL, -1, "user_id is null");
        user_id->set_type(im::goldengate::intent::idm::CUID);
        user_id->set_id(asp_req.mob_cuid);
    }
    if (asp_req.baidu_id[0] != '\0') {
        im::goldengate::intent::idm::UserId* user_id = flow_info->add_user_ids();
        CHECK_STAT_FATAL(user_id != NULL, -1, "user_id is null");
        user_id->set_type(im::goldengate::intent::idm::BAIDUID);
        user_id->set_id(asp_req.baidu_id);
    }
    if (asp_req.imei[0] != '\0') {
        im::goldengate::intent::idm::UserId* user_id = flow_info->add_user_ids();
        CHECK_STAT_FATAL(user_id != NULL, -1, "user_id is null");
        user_id->set_type(im::goldengate::intent::idm::IMEI);
        user_id->set_id(asp_req.imei);
    }
    if (asp_req.imei_md5[0] != '\0') {
        im::goldengate::intent::idm::UserId* user_id = flow_info->add_user_ids();
        CHECK_STAT_FATAL(user_id != NULL, -1, "user_id is null");
        user_id->set_type(im::goldengate::intent::idm::IMEI_MD5);
        user_id->set_id(asp_req.imei_md5);
    }
    if (asp_req.idfa[0] != '\0') {
        im::goldengate::intent::idm::UserId* user_id = flow_info->add_user_ids();
        CHECK_STAT_FATAL(user_id != NULL, -1, "user_id is null");
        user_id->set_type(im::goldengate::intent::idm::IDFA);
        user_id->set_id(asp_req.idfa);
        char idfa_md5[NORMAL_BUFFER_LEN];
        MDString(idfa_md5, asp_req.idfa);
        if (idfa_md5[0] != '\0') {
            im::goldengate::intent::idm::UserId* user_id = flow_info->add_user_ids();
            CHECK_STAT_FATAL(user_id != NULL, -1, "user_id is null");
            user_id->set_type(im::goldengate::intent::idm::IDFA_MD5);
            user_id->set_id(idfa_md5);
        }
    }
    if (asp_req.oaid[0] != '\0') {
        im::goldengate::intent::idm::UserId* user_id = flow_info->add_user_ids();
        CHECK_STAT_FATAL(user_id != NULL, -1, "user_id is null");
        user_id->set_type(im::goldengate::intent::idm::OAID);
        user_id->set_id(asp_req.oaid);
    }
    if (asp_req.oaid_md5[0] != '\0') {
        im::goldengate::intent::idm::UserId* user_id = flow_info->add_user_ids();
        CHECK_STAT_FATAL(user_id != NULL, -1, "user_id is null");
        user_id->set_type(im::goldengate::intent::idm::OAID_MD5);
        user_id->set_id(asp_req.oaid_md5);
    }
    if (asp_req.android_id[0] != '\0') {
        im::goldengate::intent::idm::UserId* user_id = flow_info->add_user_ids();
        CHECK_STAT_FATAL(user_id != NULL, -1, "user_id is null");
        user_id->set_type(im::goldengate::intent::idm::ANDROID_ID);
        user_id->set_id(asp_req.android_id);
    }
    if (asp_req.mac[0] != '\0') {
        im::goldengate::intent::idm::UserId* user_id = flow_info->add_user_ids();
        CHECK_STAT_FATAL(user_id != NULL, -1, "user_id is null");
        user_id->set_type(im::goldengate::intent::idm::MAC);
        user_id->set_id(asp_req.mac);
    }
    if (asp_req.passport_user_id != 0) {
        im::goldengate::intent::idm::UserId* user_id = flow_info->add_user_ids();
        CHECK_STAT_FATAL(user_id != NULL, -1, "user_id is null");
        user_id->set_type(im::goldengate::intent::idm::USERID);
        user_id->set_id(std::to_string(asp_req.passport_user_id));
    }
    if (asp_req.passport_user_id_ums != 0) {
        im::goldengate::intent::idm::UserId* user_id = flow_info->add_user_ids();
        CHECK_STAT_FATAL(user_id != NULL, -1, "user_id is null");
        user_id->set_type(im::goldengate::intent::idm::USERID_UMS);
        user_id->set_id(std::to_string(asp_req.passport_user_id_ums));
    }

    for (size_t com_idx = 0; com_idx < asp_req.caid_company_group.size(); ++com_idx) {
        const caid_company_group_t& caid_company_group = asp_req.caid_company_group[com_idx];
        uint32_t vendor = 0;
        uint64_t generate_timestamp = 0;
        try {
            vendor = std::stoul(caid_company_group.vendor);
            generate_timestamp = std::stoull(caid_company_group.generateTime);
        } catch (...) {
            CWARNING_LOG("error caid in vendor[%s] and generate_timestamp[%s]",
                    caid_company_group.vendor.c_str(), caid_company_group.generateTime.c_str());
            continue;
        }
        for (size_t ver_idx = 0; ver_idx < caid_company_group.caid_version_group_vec.size(); ++ver_idx) {
            const caid_version_group_t& caid_version_group = caid_company_group.caid_version_group_vec[ver_idx];
            im::goldengate::intent::idm::UserId* user_id = flow_info->add_user_ids();
            CHECK_STAT_FATAL(user_id != NULL, -1, "user_id is null");
            user_id->set_type(im::goldengate::intent::idm::CAID);
            user_id->set_vendor(vendor);
            user_id->set_generate_timestamp(generate_timestamp);
            user_id->set_version(caid_version_group.version);
            user_id->set_id(caid_version_group.caid);
            CDEBUG_LOG("add caid[%s] vendor[%u] generate_timestamp[%lu] version[%s] to IntentServiceReq",
                    caid_version_group.caid.c_str(), vendor, generate_timestamp, caid_version_group.version.c_str());
        }
    }
    CDEBUG_LOG("intent add flow_info[%s]", flow_info->ShortDebugString().c_str());
    return 0;
}

int IntentServiceProcessModule::fill_location_request(im::remix::QueryContext *q_ctx,
        im::goldengate::intent::sinan::LocationRequest* location_request) {
    CHECK_WARNING_RETURN(q_ctx != NULL && location_request != NULL);
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& asp_req = td.aspreq_data;
    uint32_t src_id = asp_req.src_id[0];
    const SrcInfoDesc* src_info = td.src_info;
    CHECK_STAT(src_info != NULL, -1, "src_info is null");

    if (0 == src_info->src_params().intent_location_alive()) {
        return 0;
    }
    location_request->set_need_poi_info(true);
    location_request->set_need_formatted_address(true);
    location_request->add_request_profile_list(im::goldengate::intent::sinan::LocationRequest::REALTIME_LOC_PROFILE);
    location_request->add_request_profile_list(im::goldengate::intent::sinan::LocationRequest::VISIT_SITE_PROFILE);
    location_request->add_request_profile_list(im::goldengate::intent::sinan::LocationRequest::HOME_PROFILE);
    location_request->add_request_profile_list(im::goldengate::intent::sinan::LocationRequest::COMPANY_PROFILE);

    // add location with gps info
    if (asp_req.location_type[0] != '1') {
        CDEBUG_LOG("intent add location");
        im::goldengate::intent::sinan::Coordinate* coord = location_request->mutable_coord();
        CHECK_WARNING_RETURN(nullptr != coord);
        coord->set_standard(im::goldengate::intent::sinan::Coordinate::BD_09_MC);
        if (td.aspreq_data.encoded_gps[0] != '\0') {
            int prefix_len = strlen(gps_prefix);
            if (strncmp(gps_prefix, td.aspreq_data.encoded_gps, prefix_len) == 0) {
                std::vector<std::string> gps_info_list;
                string_split(gps_info_list, td.aspreq_data.encoded_gps + prefix_len, '_');
                if (gps_info_list.size() == 5) {
                    double x = 0;
                    double y = 0;
                    uint32_t r = 0;
                    uint64_t time_stamp = 0;
                    if (convert_to_double(gps_info_list[0].c_str(), &x) == 0) {
                        coord->set_x(x);
                    }
                    if (convert_to_double(gps_info_list[1].c_str(), &y) == 0) {
                        coord->set_y(y);
                    }
                    if (convert_to_uint32(gps_info_list[2].c_str(), &r) == 0) {
                        coord->set_radius(r);
                    }
                    if (convert_to_uint64(gps_info_list[4].c_str(), &time_stamp) == 0) {
                        coord->set_time_stamp((time_stamp / 1000));
                    }

                }
            }
        }
    } else {
        CDEBUG_LOG("intent not add location");
    }
    
    CDEBUG_LOG("intent add location_request[%s]",
            location_request->ShortDebugString().c_str());
    return 0;
}

int IntentServiceProcessModule::fill_intent_uas_info(
        im::remix::QueryContext *q_ctx,
        const aspreq_data_t &asp_req,
        im::goldengate::intent::IntentAllRequest *req) {

    auto* flow_info = req->mutable_flow_info();
    auto *idm_request = req->mutable_idm_request();
    if (asp_req.adx_trans_req.is_intent_prefetch()) {
        // 意图侧根据pv_type == BES_FROM_SA识别预取流量，返回uas_response
        flow_info->set_pv_info(im::goldengate::intent::BES_FROM_SA);
        if (!hit_intent_prefetch_kpi_opt(q_ctx)) {
            idm_request->add_idm_mapping_types(im::goldengate::intent::idm::UDWID);
        } else {
            CDEBUG_LOG("[fill_uas] ignore idm req param");
        }
 
        auto* curr_ctx = get_self_context(q_ctx);
        // 透传ignore_uas降级信号 
        if (curr_ctx && curr_ctx->_ignore_uas) {
            flow_info->set_level_info(INTENT_LEVEL_IGNORE_UAS);
        }
    } else {
        // 其他流量，不返回uas_response，也就无所谓降级
        flow_info->set_pv_info(im::goldengate::intent::BES_FROM_BFP);
    }

    CDEBUG_LOG("fill pv_info[%u] level_info[%u] in flow info",
            flow_info->pv_info(), flow_info->level_info());
    return 0;
}

int IntentServiceProcessModule::fill_idm_request(im::remix::QueryContext* q_ctx,
        im::goldengate::intent::IntentAllRequest* intentservice_request) {
    CHECK_WARNING_RETURN(q_ctx != NULL && intentservice_request != NULL);
    ThreadData& td = TD(q_ctx);

    if (g_switches_on(enable_getui_add_idm)) {
        intentservice_request->mutable_idm_request()->set_source(im::goldengate::intent::idm::BDG_AND_DMP);
        intentservice_request->mutable_idm_request()->add_idm_mapping_types(im::goldengate::intent::idm::UUID);
        intentservice_request->mutable_idm_request()->add_idm_mapping_types(im::goldengate::intent::idm::IMEI);
        CDEBUG_LOG("add IMEI mapping succ");
        intentservice_request->mutable_idm_request()->add_idm_mapping_types(im::goldengate::intent::idm::IMEI_MD5);
        intentservice_request->mutable_idm_request()->add_idm_mapping_types(im::goldengate::intent::idm::OAID);
        intentservice_request->mutable_idm_request()->add_idm_mapping_types(im::goldengate::intent::idm::OAID_MD5);
        intentservice_request->mutable_idm_request()->add_idm_mapping_types(im::goldengate::intent::idm::IDFA);
        intentservice_request->mutable_idm_request()->add_idm_mapping_types(im::goldengate::intent::idm::IDFA_MD5);
        intentservice_request->mutable_idm_request()->add_idm_mapping_types(im::goldengate::intent::idm::CUID);
    }

    if (td.aspreq_data.is_intentservice_idm) {
        intentservice_request->mutable_idm_request()->add_idm_mapping_types(im::goldengate::intent::idm::CUID);
        intentservice_request->mutable_idm_request()->add_idm_mapping_types(im::goldengate::intent::idm::BAIDUID);
        if (!g_switches_on(render_wildcard_from_idm) || td.aspreq_data.imei[0] == '\0') {
            intentservice_request->mutable_idm_request()->add_idm_mapping_types(im::goldengate::intent::idm::IMEI);
        }
        if (!g_switches_on(render_wildcard_from_idm) || td.aspreq_data.oaid[0] == '\0') {
            intentservice_request->mutable_idm_request()->add_idm_mapping_types(im::goldengate::intent::idm::OAID);
        }
        intentservice_request->mutable_idm_request()->add_idm_mapping_types(im::goldengate::intent::idm::IDFA);
        if (g_switches_on(render_wildcard_from_idm) && td.aspreq_data.mac[0] == '\0') {
            intentservice_request->mutable_idm_request()->add_idm_mapping_types(im::goldengate::intent::idm::MAC);
        }
    }

    CDEBUG_LOG("fill idm request succ");
    return 0;
}


int IntentServiceProcessModule::parse_getui_info(const im::goldengate::intent::GetuiResponse* getui_response,
                im::remix::QueryContext* q_ctx){
    CHECK_WARNING_RETURN(getui_response != NULL && q_ctx != NULL);
    IntentServiceProcessQueryCtx* curr_ctx = get_self_context(q_ctx);
    CHECK_WARNING_RETURN(curr_ctx != NULL);
    if (getui_response->has_attribute()) {
        getui_item getui_item;
        for (int i = 0; i < getui_response->attribute().items_size(); i++) {
            int ret = snprintf(getui_item.name, sizeof(getui_item.name), "%s",
                    getui_response->attribute().items(i).name().c_str());
            if (ret < 0 || (unsigned int)ret >= sizeof(getui_item.name)) {
                CWARNING_LOG("snprintf getui attribute name error");
                continue;
            }
            getui_item.id = getui_response->attribute().items(i).id();
            curr_ctx->_getui_attribute.push_back(getui_item);
            CDEBUG_LOG("get getui attribute name[%s] id[%u]", getui_item.name,getui_item.id);
        }
    }
    if (getui_response->has_device_info()) {
        ThreadData& td = TD(q_ctx);
        getui_item getui_item;
        for (int i = 0; i < getui_response->device_info().items_size(); i++) {
            int ret = snprintf(getui_item.name, sizeof(getui_item.name), "%s",
                    getui_response->device_info().items(i).name().c_str());
            if (ret < 0 || (unsigned int)ret >= sizeof(getui_item.name)) {
                CWARNING_LOG("snprintf getui device name error");
                continue;
            }
            getui_item.id = getui_response->device_info().items(i).id();
            curr_ctx->_getui_device.push_back(getui_item);
            CDEBUG_LOG("get getui device name[%s] id[%u]", getui_item.name,getui_item.id);

            // 取出whale来源的手机归属地，包括省份、地级市
            if (g_switches_on(enable_bes_phone_loc_log)) {
                if (strncmp(getui_item.name, "mobile_phone_loc", strlen(getui_item.name)) == 0) {
                    uint32_t whale_phone_loc_pid = getui_item.id / DEFAULT_MERGE_MAGIC;
                    uint32_t whale_phone_loc_cid = getui_item.id % DEFAULT_MERGE_MAGIC;
                    CDEBUG_LOG("get whale pid: [%u], cid: [%u]", whale_phone_loc_pid, whale_phone_loc_cid);
                    // 如果uas没有手机归属地，而whale有，则取whale
                    // 如果uas和whale都有手机归属地，则取whale
                    if (td.merged_phone_loc_pid == DEFAULT_MERGE_VALUE || g_switches_on(enable_bes_phone_loc_whale_before_uas)) {
                        td.merged_phone_loc_pid = whale_phone_loc_pid;
                        td.merged_phone_loc_cid = whale_phone_loc_cid;
                        td.merged_phone_loc_source = MERGE_JINGYU_SOURCE;
                    }
                }
            }
        }
        CDEBUG_LOG("bes phone loc pid[%u], cid[%u], source[%u]", td.merged_phone_loc_pid, td.merged_phone_loc_cid, td.merged_phone_loc_source);
    }
    if (getui_response->has_interest()) {
        getui_item getui_item;
        for (int i = 0; i < getui_response->interest().items_size(); i++) {
            int ret = snprintf(getui_item.name, sizeof(getui_item.name), "%s",
                    getui_response->interest().items(i).name().c_str());
            if (ret < 0 || (unsigned int)ret >= sizeof(getui_item.name)) {
                CWARNING_LOG("snprintf getui interest name error");
                continue;
            }
            ret = snprintf(getui_item.category, sizeof(getui_item.category), "%s",
                    getui_response->interest().items(i).category().c_str());
            if (ret < 0 || (unsigned int)ret >= sizeof(getui_item.category)) {
                CWARNING_LOG("snprintf getui attribute category error");
                continue;
            }
            getui_item.id = getui_response->interest().items(i).weight();
            curr_ctx->_getui_interest.push_back(getui_item);
            CDEBUG_LOG("get getui interest name[%s] category[%s] id[%u]", 
                    getui_item.name, getui_item.category, getui_item.id);
        }
    }
    if (getui_response->has_applist()){
        if (g_switches_on(enable_getui_add_active_from_intent)) {      
           int items_size = getui_response->applist().items_size();
           if (getui_response->applist().has_user_vec()){   
                for (int i = 0; i < getui_response->applist().user_vec().val_size(); i++) {   
                    curr_ctx->_getui_user_vector.emplace_back(getui_response->applist().user_vec().val(i)); 
                    CDEBUG_LOG("get getui user vector[%f]", curr_ctx->_getui_user_vector.back());  
                }    
            }
            std::map<uint64_t, uint64_t> ios_appid_map;
            if (g_switches_on(enable_gt_ios_mapping_appid) && TD(q_ctx).aspreq_data.os_id == MOB_OS_ID_IPHONE) {
                yacl::YaclConfPtr<IadApplistConf>& iad_applist_conf = PD()->iad_applist_conf;
                if (&iad_applist_conf != nullptr) {
                    for (int i = 0; i < iad_applist_conf->iad_app_conf_size(); ++i) {
                        const IadAppConf& iad_app_conf = iad_applist_conf->iad_app_conf(i);
                        if (iad_app_conf.has_ios_app_id() && iad_app_conf.has_ios_pkg_app_id()) {
                            ios_appid_map[iad_app_conf.ios_pkg_app_id()] = iad_app_conf.ios_app_id();
                            CDEBUG_LOG("add map pkg_appid:[%lu], schema_appid:[%lu]", iad_app_conf.ios_pkg_app_id(), iad_app_conf.ios_app_id());
                        }
                    }
                }
            }
            for (int i = 0; i < getui_response->applist().items_size(); i++) {   
                getui_app_info_t _getui_applist_info_tmp;
                _getui_applist_info_tmp.app_id=getui_response->applist().items(i).appid(); 
                CDEBUG_LOG("get getui appid[%lu]", _getui_applist_info_tmp.app_id);
                curr_ctx->_getui_applist.emplace_back(getui_response->applist().items(i).appid());
                CDEBUG_LOG("get getui appid[%lu]", curr_ctx->_getui_applist.back());
                if (g_switches_on(enable_gt_ios_mapping_appid) && TD(q_ctx).aspreq_data.os_id == MOB_OS_ID_IPHONE) {
                    const auto& iter = ios_appid_map.find(curr_ctx->_getui_applist.back());
                    if (iter != ios_appid_map.end()) {
                        CDEBUG_LOG("map ios appid, pkg_appid:[%lu], schema_appid:[%lu]", curr_ctx->_getui_applist.back(), iter->second);
                        curr_ctx->_getui_applist.emplace_back(iter->second);
                    }
                }
 
                if (getui_response->applist().items(i).has_idf()){
                    _getui_applist_info_tmp._getui_app_idf=getui_response->applist().items(i).idf();
                    CDEBUG_LOG("get getui app_idf[%f]", _getui_applist_info_tmp._getui_app_idf);
                } 
                for (int j = 0; j < getui_response->applist().items(i).act_days_size(); j++) {     
                    _getui_applist_info_tmp._getui_act_days.emplace_back(getui_response->applist().items(i).act_days(j));
                    CDEBUG_LOG("get getui act_days[%u]", _getui_applist_info_tmp._getui_act_days[j]);
                }
                for (int k = 0; k < getui_response->applist().items(i).notact_days_size(); k++) {      
                     _getui_applist_info_tmp._getui_notact_days.emplace_back(getui_response->applist().items(i).notact_days(k));
                     CDEBUG_LOG("get getui notact_days[%u]", _getui_applist_info_tmp._getui_notact_days[k]);
                }
                for (int l = 0; l < getui_response->applist().items(i).unknown_days_size(); l++) {    
                    _getui_applist_info_tmp._getui_unknown_days.emplace_back(getui_response->applist().items(i).unknown_days(l));
                    CDEBUG_LOG("get getui unknown_days[%u]", _getui_applist_info_tmp._getui_unknown_days[l]);   
                }            
                curr_ctx->_getui_applist_info.emplace_back(_getui_applist_info_tmp);
                CDEBUG_LOG("get getui appid[%lu]", curr_ctx->_getui_applist_info.back().app_id);
                if(g_switches_on(parse_iadid_ex_for_besroiq_model) || g_switches_on(enable_get_besprofile_activeapp_isin_features) ){
                    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
                    aspreq_data.getui_applist_info_isin_feature[std::to_string(_getui_applist_info_tmp.app_id)] = _getui_applist_info_tmp._getui_act_days;
                    if (g_switches_on(enable_gt_ios_mapping_appid) && TD(q_ctx).aspreq_data.os_id == MOB_OS_ID_IPHONE) {
                        const auto& iter = ios_appid_map.find(_getui_applist_info_tmp.app_id);
                        if (iter != ios_appid_map.end()) {
                            _getui_applist_info_tmp.app_id = iter->second;
                            aspreq_data.getui_applist_info_isin_feature[std::to_string(_getui_applist_info_tmp.app_id)] = _getui_applist_info_tmp._getui_act_days;
                            CDEBUG_LOG("before append, last appid:[%lu]", curr_ctx->_getui_applist_info.back().app_id);
                            curr_ctx->_getui_applist_info.emplace_back(_getui_applist_info_tmp);
                            CDEBUG_LOG("after append, last appid:[%lu]", curr_ctx->_getui_applist_info.back().app_id);
                        }
                    }
                }
                _getui_applist_info_tmp.clear_all();
            }
        } else {
            for (int i = 0; i < getui_response->applist().appid_size(); i++) {
                curr_ctx->_getui_applist.emplace_back(getui_response->applist().appid(i));
                CDEBUG_LOG("get getui appid[%lu]", curr_ctx->_getui_applist.back());
            }
        }
    }

    uint32_t bes_annq_active_app_cluster_num =
        PD()->global_params_conf->bes_annq_active_app_cluster_num(); 
    const std::string& bes_annq_active_app_score_weigths = 
        PD()->global_params_conf->bes_annq_active_app_score_weigths();
    if (bes_annq_active_app_cluster_num > 0 && bes_annq_active_app_score_weigths.length() > 0
            && curr_ctx->_getui_applist_info.size() > 0){
        std::vector<getui_app_info_t>& getui_applist_info = curr_ctx->_getui_applist_info;

        // 计算活跃度score
        std::vector<app_active_score_t>& applist_with_active_scores = curr_ctx->_getui_applist_with_active_scores;
        applist_with_active_scores.clear();
        applist_with_active_scores.reserve(getui_applist_info.size());
        float score_sum = 0.0f;
        std::vector<float> score_weigths;
        parse_string_into_float_vector(bes_annq_active_app_score_weigths, score_weigths);
        for (int i = 0; i < getui_applist_info.size(); ++i){
            app_active_score_t _app_active_score_tmp;
            _app_active_score_tmp.app_id = getui_applist_info[i].app_id;
            const std::vector<uint64_t>& getui_act_days = getui_applist_info[i]._getui_act_days;
            float score = 0.0f;
            if (getui_act_days.size() == 0){
                continue;
            }
            for (int j = 0; j < score_weigths.size() && j < getui_act_days.size(); ++j){
                score += score_weigths[j] * getui_act_days[j];
            }
            if (score < 1e-5){
                continue;
            }
            score_sum += score;
            _app_active_score_tmp.score = score;
            applist_with_active_scores.emplace_back(_app_active_score_tmp);
        }
        std::sort(applist_with_active_scores.begin(), applist_with_active_scores.end());
        CDEBUG_LOG("get getui_applist_with_active_scores, active_app_num[%d], score_sum[%.2f]", 
                applist_with_active_scores.size(), score_sum);
        if (UL_LOG_DEBUG <= _el_log_level) {
            bsl::string str_temp;
            for (int idx_score = 0; idx_score < applist_with_active_scores.size(); ++idx_score){
                str_temp.appendf("%lu:%.3f, ", applist_with_active_scores[idx_score].app_id, 
                            applist_with_active_scores[idx_score].score);
            }
            CDEBUG_LOG("get _getui_applist_with_active_scores[%s]", str_temp.c_str());
        }

        // 按活跃度聚类
        curr_ctx->_getui_applist_active_clusters.clear();
        curr_ctx->_getui_applist_active_clusters.resize(bes_annq_active_app_cluster_num);
        float now_score = 0.0f;
        for (int i = 0; i < curr_ctx->_getui_applist_with_active_scores.size(); ++i){
            size_t idx = int(now_score / score_sum * bes_annq_active_app_cluster_num);
            uint64_t app_id = curr_ctx->_getui_applist_with_active_scores[i].app_id;
            float score = curr_ctx->_getui_applist_with_active_scores[i].score;
            if (idx < curr_ctx->_getui_applist_active_clusters.size()){
                curr_ctx->_getui_applist_active_clusters[idx].push_back(app_id);
            }
            now_score += score;
        }
        if (UL_LOG_DEBUG <= _el_log_level) {
            for (int i = 0; i < curr_ctx->_getui_applist_active_clusters.size(); ++i){
                const std::vector<uint64_t>& active_applist = curr_ctx->_getui_applist_active_clusters[i];
                bsl::string str_temp;
                for (int j = 0; j < active_applist.size(); ++j){
                    str_temp.appendf("%lu,", active_applist[j]);
                }
                CDEBUG_LOG("get _getui_applist_active_clusters[%d]:%s", i, str_temp.c_str());
            }
        }
    }
    
    return 0;
}

int IntentServiceProcessModule::parse_idm_response(const im::goldengate::intent::idm::IDMResponse* idm_response,
                im::remix::QueryContext* q_ctx){
    CHECK_WARNING_RETURN(idm_response != NULL && q_ctx != NULL);
    ThreadData& td = TD(q_ctx);
    aspreq_data_t* asp_req = &(td.aspreq_data);
    IntentServiceProcessQueryCtx* curr_ctx = get_self_context(q_ctx);
    CHECK_WARNING_RETURN(curr_ctx != NULL);
    curr_ctx->_use_idm_result.resize(IDM_COUNT, 0);
    for (size_t i(0); i < idm_response->user_ids_size(); ++i) {
        if (idm_response->user_ids(i).type() == im::goldengate::intent::idm::UserIdType::CUID) {
            int ret = snprintf(asp_req->mob_cuid, sizeof(asp_req->mob_cuid), "%s",
                    idm_response->user_ids(i).id().c_str());
            curr_ctx->_use_idm_result[IDM_CUID] = 1;
            if (ret < 0 || (unsigned int)ret >= sizeof(asp_req->mob_cuid)) {
                CWARNING_LOG("snprintf asp_req->mob_cuid error");
                continue;
            } else {
                CDEBUG_LOG("idm update asp_req->mob_cuid[%s]", asp_req->mob_cuid);
            }
        } else if (idm_response->user_ids(i).type() == im::goldengate::intent::idm::UserIdType::BAIDUID) {
            int ret = snprintf(asp_req->baidu_id, sizeof(asp_req->baidu_id), "%s",
                    idm_response->user_ids(i).id().c_str());
            curr_ctx->_use_idm_result[IDM_BAIDUID] = 1;
            if (ret < 0 || (unsigned int)ret >= sizeof(asp_req->baidu_id)) {
                CWARNING_LOG("snprintf asp_req->baidu_id error");
                continue;
            } else {
                CDEBUG_LOG("idm update asp_req->baidu_id[%s]", asp_req->baidu_id);
            }
        } else if (idm_response->user_ids(i).type() == im::goldengate::intent::idm::UserIdType::IMEI) {
            if (g_switches_on(render_wildcard_from_idm) && 
                (asp_req->imei[0] != '\0' || idm_response->user_ids(i).id().empty())) {
                continue;
            }
            int ret = snprintf(asp_req->imei, sizeof(asp_req->imei), "%s",
                    idm_response->user_ids(i).id().c_str());
            curr_ctx->_use_idm_result[IDM_IMEI] = 1;
            if (ret < 0 || (unsigned int)ret >= sizeof(asp_req->imei)) {
                CWARNING_LOG("snprintf asp_req->imei error");
                continue;
            } else {
                CDEBUG_LOG("idm update asp_req->imei[%s]", asp_req->imei);
            }
            if (g_switches_on(render_wildcard_from_idm)) {
                MDString(asp_req->imei_md5, asp_req->imei);
                REPLACE_URL_MAP(asp_req->aspreq_url_wildcard_map, URL_WILDCARD_IMEI_MD5, asp_req->imei_md5);
                REPLACE_URL_MAP(asp_req->aspreq_url_wildcard_map, MZ_URL_WILDCARD_IMEI_MD5, asp_req->imei_md5);
                CDEBUG_LOG("got imei_md5[%s] from idm[%s].", asp_req->imei_md5, asp_req->imei);
            }
        } else if (idm_response->user_ids(i).type() == im::goldengate::intent::idm::UserIdType::IDFA) {
            int ret = snprintf(asp_req->idfa, sizeof(asp_req->idfa), "%s",
                    idm_response->user_ids(i).id().c_str());
            curr_ctx->_use_idm_result[IDM_IDFA] = 1;
            if (ret < 0 || (unsigned int)ret >= sizeof(asp_req->idfa)) {
                CWARNING_LOG("snprintf asp_req->idfa error");
                continue;
            } else {
                CDEBUG_LOG("idm update asp_req->idfa[%s]", asp_req->idfa);
            }
        } else if (idm_response->user_ids(i).type() == im::goldengate::intent::idm::UserIdType::OAID) {
            if (g_switches_on(render_wildcard_from_idm) && 
                (asp_req->oaid[0] != '\0' || idm_response->user_ids(i).id().empty())) {
                continue;
            }
            int ret = snprintf(asp_req->oaid, sizeof(asp_req->oaid), "%s",
                idm_response->user_ids(i).id().c_str());
            curr_ctx->_use_idm_result[IDM_OAID] = 1;
            if (ret < 0 || (unsigned int)ret >= sizeof(asp_req->oaid)) {
                CWARNING_LOG("snprintf asp_req->oaid error");
                continue;
            } else {
                CDEBUG_LOG("idm update asp_req->oaid[%s]", asp_req->oaid);
            }
            if (g_switches_on(render_wildcard_from_idm)) {
                MDString(asp_req->oaid_md5, asp_req->oaid);
                REPLACE_URL_MAP(asp_req->aspreq_url_wildcard_map, URL_WILDCARD_OAID_MD5, asp_req->oaid_md5);
                REPLACE_URL_MAP(asp_req->aspreq_url_wildcard_map, MZ_URL_WILDCARD_OAID_MD5, asp_req->oaid_md5);
                REPLACE_URL_MAP(asp_req->aspreq_url_wildcard_map, URL_WILDCARD_OAID, asp_req->oaid);
                REPLACE_URL_MAP(asp_req->aspreq_url_wildcard_map, MZ_URL_WILDCARD_OAID, asp_req->oaid);
                CDEBUG_LOG("got oaid_md5[%s] from idm[%s].", asp_req->oaid_md5, asp_req->oaid);
            }
        } else if (g_switches_on(render_wildcard_from_idm)
            && idm_response->user_ids(i).type() == im::goldengate::intent::idm::UserIdType::MAC 
            && asp_req->mac[0] == '\0'
            && !idm_response->user_ids(i).id().empty()) {
            int ret = snprintf(asp_req->mac, sizeof(asp_req->mac), "%s", idm_response->user_ids(i).id().c_str());
            if (ret < 0 || (unsigned int)ret >= sizeof(asp_req->mac)) {
                CWARNING_LOG("snprintf asp_req->mac error");
                continue;
            } else {
                CDEBUG_LOG("idm update asp_req->mac[%s]", asp_req->mac);
            }
            MDString(asp_req->mac_md5, asp_req->mac);
            REPLACE_URL_MAP(asp_req->aspreq_url_wildcard_map, URL_WILDCARD_USER_DEVICE_MAC_MD5, asp_req->mac_md5);
            REPLACE_URL_MAP(asp_req->aspreq_url_wildcard_map, MZ_URL_WILDCARD_USER_DEVICE_MAC_MD5, asp_req->mac_md5);
            // noncolon format
            asp_req->mac_nocolon = "";
            for (int i = 0; i < strlen(asp_req->mac); ++i) {
                if (asp_req->mac[i] != ':') {
                    asp_req->mac_nocolon += asp_req->mac[i];
                }
            }
            MDString(asp_req->mac_nocolon_md5, const_cast<char*>(asp_req->mac_nocolon.c_str()));
            REPLACE_URL_MAP(asp_req->aspreq_url_wildcard_map, 
                URL_WILDCARD_NOCOLON_MAC_MD5, asp_req->mac_nocolon_md5);
            REPLACE_URL_MAP(asp_req->aspreq_url_wildcard_map, 
                MZ_URL_WILDCARD_NOCOLON_MAC_MD5, asp_req->mac_nocolon_md5);
            CDEBUG_LOG("idm got mac[%s][%s][%s][%s].", 
                asp_req->mac, asp_req->mac_md5, asp_req->mac_nocolon.c_str(), asp_req->mac_nocolon_md5);
        }
    }
    return 0;
}

IdmIndex get_index_from_type(im::goldengate::intent::idm::UserIdType type) {
    switch (type) {
    case im::goldengate::intent::idm::UserIdType::CUID:
        return IDM_CUID;
    case im::goldengate::intent::idm::UserIdType::BAIDUID:
        return IDM_BAIDUID;
    case im::goldengate::intent::idm::UserIdType::IMEI:
        return IDM_IMEI;
    case im::goldengate::intent::idm::UserIdType::IDFA:
        return IDM_IDFA;
    case im::goldengate::intent::idm::UserIdType::OAID:
        return IDM_OAID;
    case im::goldengate::intent::idm::UserIdType::MAC:
        return IDM_MAC;
    }
    return IDM_COUNT;
}

int IntentServiceProcessModule::parse_app_info(const im::goldengate::intent::DMPResponse* dmp_response, im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(dmp_response != NULL && q_ctx != NULL);
    IntentServiceProcessQueryCtx* curr_ctx = get_self_context(q_ctx);
    CHECK_WARNING_RETURN(curr_ctx != NULL);
    uint32_t apps_size = dmp_response->user_app_size();
    curr_ctx->_app_infos.resize(apps_size); 
    for (int i = 0; i < apps_size; ++i) {
        const uap::proto::interface::UserAppFeatureItem& user_app_feature = dmp_response->user_app(i);
        kaiwu::kaiwu4nad::AppItem* app_item = &curr_ctx->_app_infos[i];
        CHECK_AND_SET_FIELD(user_app_feature.basic(), id, app_item, app_id);
        CHECK_AND_SET_REPEATED_FIELD(user_app_feature, categories, app_item, category);
        CHECK_AND_SET_FIELD(user_app_feature, app_package, app_item, app_package);
        CHECK_AND_SET_FIELD(user_app_feature.basic(), text, app_item, app_name);
        if (user_app_feature.has_app_feature_type()) {
            switch (user_app_feature.app_feature_type())
            {
                case uap::proto::interface::UserAppFeatureItem::APP_INSTALL:
                    app_item->set_app_behavior_type(kaiwu::kaiwu4nad::AppItem::APP_INSTALL);
                    break;
            
                case uap::proto::interface::UserAppFeatureItem::APP_UNINSTLL:
                    app_item->set_app_behavior_type(kaiwu::kaiwu4nad::AppItem::APP_UNINSTALL);
                    break;
                default:
                    break;
            }
        }
        CDEBUG_LOG("intent app_item:%s", app_item->DebugString().c_str());
    }
    CDEBUG_LOG("kaiwu app_size[%lu]", apps_size);
    return 0;
}

char INTENT_DID_TO_KAIWU_DISTRICT[] = "intent_did_to_kaiwu_district";
int IntentServiceProcessModule::replace_dmp_location_to_intent_service(
                uap::utility::ei_transformer::mizong::Location& location,
                im::remix::QueryContext* q_ctx) {
    ThreadData& td = TD(q_ctx);
    CDEBUG_LOG("begin replace location from dmp to intent_service");
    if (td.intent_pid != location.province()) {
        CDEBUG_LOG("province not match, return");
        return 0;
    }
    if (td.intent_pid != BEIJING && td.intent_pid != TIANJIN && 
            td.intent_pid != CHONGQING && td.intent_pid != SHANGHAI &&
            td.intent_cid != location.city()) {
        CDEBUG_LOG("not zhixiashi and city not match, return");
        return 0;
    }
    CDEBUG_LOG("before replace_dmp_location_to_intent_service, current location:%s", location.DebugString().c_str());
    if (td.intent_place_type == im::goldengate::intent::sinan::BUSINESS) {
        location.clear_region();
        location.add_region(td.intent_placeid);
    }
    feedas::dict::IntentDidToKaiwuDistrict intent_did_to_kaiwu_district;
    if (xbuiltin::RESULT_FOUND == MDict::seek<INTENT_DID_TO_KAIWU_DISTRICT>(
            td.intent_did, &intent_did_to_kaiwu_district)) {
        location.set_district(intent_did_to_kaiwu_district.kaiwu_district());
    } else {
        location.set_district(td.intent_did);
    }
    CDEBUG_LOG("after replace_dmp_location_to_intent_service, current location:%s", location.DebugString().c_str());
    return 0;
}

int IntentServiceProcessModule::parse_user_locations(const im::goldengate::intent::DMPResponse* dmp_response,
                kaiwu_attr_t& kaiwu_attr, im::remix::QueryContext* q_ctx){
    CHECK_WARNING_RETURN(dmp_response != NULL && q_ctx != NULL);
    IntentServiceProcessQueryCtx* curr_ctx = get_self_context(q_ctx);
    CHECK_WARNING_RETURN(curr_ctx != NULL);
    uint32_t user_location_size = dmp_response->user_location_size();
    for (size_t i = 0; i < user_location_size; ++i) {
        const uap::proto::interface::UserLocationFeatureItem& location_item = dmp_response->user_location(i);
        if (location_item.has_lbs_type()) {
            if (location_item.lbs_type() == uap::proto::interface::UserLocationFeatureItem::CURRENT) {
                uap::utility::ei_transformer::mizong::Location* location = 
                    kaiwu_attr.kaiwu_user_locations.add_current_locations();
                CHECK_WARNING_RETURN(location);
                set_feature_to_location(location_item, location);
                CDEBUG_LOG("intent current location:%s", location->DebugString().c_str());
            } else if (location_item.lbs_type() == uap::proto::interface::UserLocationFeatureItem::HISTORY) {
                uap::utility::ei_transformer::mizong::Location* location = 
                    kaiwu_attr.kaiwu_user_locations.add_historical_locations();
                CHECK_WARNING_RETURN(location);
                set_feature_to_location(location_item, location);
                CDEBUG_LOG("intent history location:%s", location->DebugString().c_str());
            } else if (location_item.lbs_type() == uap::proto::interface::UserLocationFeatureItem::QUASI_REALTIME) {
                uap::utility::ei_transformer::mizong::Location* location = 
                    kaiwu_attr.kaiwu_user_locations.add_quasi_realtime_locations();
                CHECK_WARNING_RETURN(location);
                set_feature_to_location(location_item, location);
                CDEBUG_LOG("intent quasi_realtime location:%s", location->DebugString().c_str());
            }
        }
    }
    using ::uap::utility::ei_transformer::mizong::UserLocations;
    using ::uap::utility::ei_transformer::mizong::Location;
    using ::uap::utility::ei_transformer::mizong::LatLng;
    const UserLocations& user_locations = kaiwu_attr.kaiwu_user_locations;
    if (user_locations.current_locations_size() > 0) {
        for (uint32_t idx = 0; idx < user_locations.current_locations_size(); idx++) {
            Location cur_item = user_locations.current_locations(idx);
            if (replace_dmp_location_to_intent_service(cur_item, q_ctx) != 0) {
                CWARNING_LOG("replace_dmp_location_to_intent_service failed");
            }
        }
    }
    return 0;
}

int IntentServiceProcessModule::parse_user_basic_tag(const im::goldengate::intent::DMPResponse* dmp_response,
                kaiwu_attr_t& kaiwu_attr, im::remix::QueryContext* q_ctx){
    CHECK_WARNING_RETURN(dmp_response != NULL && q_ctx != NULL);
    IntentServiceProcessQueryCtx* curr_ctx = get_self_context(q_ctx);
    CHECK_WARNING_RETURN(curr_ctx != NULL);
    int profile_num = dmp_response->user_basic_tag_size();
    for (int i = 0; i < profile_num; i++) {
        const uap::proto::interface::UserBasicTag& user_basic_tag = dmp_response->user_basic_tag(i);
        if (user_basic_tag.has_type()) {
            if (user_basic_tag.type() == uap::proto::interface::UserBasicTag::IT) {
                for (int tag_idx = 0; tag_idx < user_basic_tag.tags_size(); ++tag_idx){
                    dt_interest_t tmp;
                    tmp.id = static_cast<uint64_t>(user_basic_tag.tags(tag_idx).basic().id());
                    tmp.weight = static_cast<int32_t>(user_basic_tag.tags(tag_idx).basic().weight());
                    kaiwu_attr.kaiwu_interest_list.push_back(tmp);
                    CDEBUG_LOG("add kaiwu interest id[%d], weight[%u]", tmp.id, tmp.weight); 
                
                }
            } else if (user_basic_tag.type() == uap::proto::interface::UserBasicTag::EDU) {
                if (user_basic_tag.tags_size() > 0) {
                    curr_ctx->_kaiwu_education = user_basic_tag.tags(0).basic().id();
                    CDEBUG_LOG("add kaiwu education[%d]", curr_ctx->_kaiwu_education); 
                }
            }
        }
    }
    return 0; 
}
int IntentServiceProcessModule::set_lookalike_item(kaiwu::kaiwu4nad::UserProfile*lal_crowd, const
        uap::proto::interface::UserBusinessTagItem& tag_item, int source) {
    if (!lal_crowd) {
        return -1;
    }
    CHECK_AND_SET_FIELD(tag_item.basic(), id, lal_crowd, tag_id);
    CHECK_AND_SET_FIELD(tag_item.basic(), weight, lal_crowd, weight);
    CHECK_AND_SET_FIELD(tag_item.basic(), timestamp, lal_crowd, timestamp);
    lal_crowd->set_source(kaiwu::kaiwu4nad::UserProfile::OpenIDSource(source));
    uap::proto::dmp::UserFeature::UserProfile::ProfileTag::OpenidProperty* openid_prop 
        = lal_crowd->mutable_openid_property();
    CHECK_POINTER_NULL(openid_prop);
    if (tag_item.has_property()) {
        CHECK_AND_SET_FIELD(tag_item.property(), has_good, openid_prop, has_good);
        CHECK_AND_SET_FIELD(tag_item.property(), url, openid_prop, url);
        CHECK_AND_SET_FIELD(tag_item.property(), user_class, openid_prop, user_class);
        for (int k = 0; k < tag_item.property().pa_property_list_size(); ++k) {
            const uap::proto::interface::BusinessTagProperty::PaProperty& ori_pa_property = 
                tag_item.property().pa_property_list(k);
            uap::proto::dmp::UserFeature::UserProfile::ProfileTag::OpenidProperty::PaProperty* pa_property = 
                openid_prop->add_pa_property_list();
            switch (ori_pa_property.trade_id()) {
                case uap::proto::interface::BusinessTagProperty::PaProperty::ECOM:
                    pa_property->set_trade_id(PaProperty_Old::ECOM);
                    break;
                case uap::proto::interface::BusinessTagProperty::PaProperty::TRAVEL:
                    pa_property->set_trade_id(PaProperty_Old::TRAVEL);
                    break;
                case uap::proto::interface::BusinessTagProperty::PaProperty::TRAFFIC:
                    pa_property->set_trade_id(PaProperty_Old::TRAFFIC);
                    break;
                case uap::proto::interface::BusinessTagProperty::PaProperty::REAL_ESTATE:
                    pa_property->set_trade_id(PaProperty_Old::REAL_ESTATE);
                    break;
                default:
                    break;
            }
            CHECK_AND_SET_FIELD(ori_pa_property, timestamp, pa_property, timestamp);
            CHECK_AND_SET_FIELD(ori_pa_property, good_id, pa_property, good_id);
            CHECK_AND_SET_FIELD(ori_pa_property, brand_id, pa_property, brand_id);
            CHECK_AND_SET_FIELD(ori_pa_property, city_id, pa_property, city_id);
            CHECK_AND_SET_FIELD(ori_pa_property, region_id, pa_property, region_id);
            CHECK_AND_SET_FIELD(ori_pa_property, category_id, pa_property, category_id);
            CHECK_AND_SET_FIELD(ori_pa_property, user_class, pa_property, user_class);
            CHECK_AND_SET_FIELD(ori_pa_property, bhv_type, pa_property, bhv_type);
            CHECK_AND_SET_FIELD(ori_pa_property, good_weight, pa_property, good_weight);
            CHECK_AND_SET_FIELD(ori_pa_property, price, pa_property, price);
            CHECK_AND_SET_FIELD(ori_pa_property, depart_id, pa_property, depart_id);
            CHECK_AND_SET_FIELD(ori_pa_property, dest_id, pa_property, dest_id);
            CHECK_AND_SET_FIELD(ori_pa_property, shop_id, pa_property, shop_id);
            CHECK_AND_SET_REPEATED_FIELD(ori_pa_property, category_ids, pa_property, category_ids);
            CHECK_AND_SET_FIELD(ori_pa_property, url, pa_property, url);
        }
    }
 

    return 0;
}

char RECORD_CROWD_INFO_DICT[] = "record_crowd_info_dict";
int IntentServiceProcessModule::parse_new_looklike_crowds(const im::goldengate::intent::DMPResponse& dmp_response,
                im::remix::QueryContext* q_ctx){
    CHECK_WARNING_RETURN(q_ctx != NULL);
    IntentServiceProcessQueryCtx* curr_ctx = get_self_context(q_ctx);
    CHECK_WARNING_RETURN(curr_ctx != NULL);
    ThreadData& td = TD(q_ctx);

    uint32_t intent_lookalike_truncate_num =
        PD()->global_params_conf->intent_lookalike_truncate_num(); 
    uint32_t intent_pa_lookalike_truncate_num = PD()->global_params_conf->intent_pa_lookalike_truncate_num();
    curr_ctx->_pa_user_profile.reserve(intent_pa_lookalike_truncate_num);
    curr_ctx->_looklike_crowds.reserve(intent_lookalike_truncate_num);
    uint32_t intent_lookalike_cur_num = 0;
    uint32_t intent_pa_lookalike_cur_num = 0;
    for (int i = 0; i < dmp_response.user_business_tag_size(); ++i) {
        if (intent_lookalike_cur_num >= intent_lookalike_truncate_num &&
                intent_pa_lookalike_cur_num >= intent_pa_lookalike_truncate_num) {
            break;
        }
        int source = dmp_response.user_business_tag(i).type();

        for (int j = 0; j < dmp_response.user_business_tag(i).tags_size(); ++j) {
            if (intent_lookalike_cur_num >= intent_lookalike_truncate_num &&
                    intent_pa_lookalike_cur_num >= intent_pa_lookalike_truncate_num) {
                break;
            }
            const uap::proto::interface::UserBusinessTagItem& tag_item = dmp_response.user_business_tag(i).tags(j);

            if (g_switches_on(fix_looklike)){
                if (tag_item.has_property() && tag_item.property().has_only_for_pa() &&
                        tag_item.property().only_for_pa()) {
                    if (intent_pa_lookalike_cur_num < intent_pa_lookalike_truncate_num) {
                        curr_ctx->_pa_user_profile.push_back(kaiwu::kaiwu4nad::UserProfile());
                        kaiwu::kaiwu4nad::UserProfile& pa_user_profile = curr_ctx->_pa_user_profile.back();
                        set_lookalike_item(&pa_user_profile, tag_item, source);
                        const feed::feedas::new_dict::z::RecordCrowdInfoDict::V* dict_result_ptr = NULL;
                        if (g_switches_on(record_crowd_info) &&
                                tag_item.basic().has_id() && 
                                (dict_result_ptr = RecordCrowdInfoDict::seek(tag_item.basic().id())) != NULL) {
                            td.record_crowd_index_set.insert(dict_result_ptr->record_index());
                            CDEBUG_LOG("insert record crowd index, crowd=%lu record_index=%lu", 
                                    tag_item.basic().id(), dict_result_ptr->record_index());
                            CDEBUG_LOG("svip-crowd-record set looklike item1, cmatch=%lu id=%lu weight=%lu ts=%lu format_ts=%s "
                            "device_id_type=%u device_id_encrypt_type=%s device_id=%s baiduid=%s "
                            "oaid=%s oaid_md5=%s imei=%s imei_md5=%s idfa=%s sid=%s",
                                    td.aspreq_data.cmatch[0],
                                    tag_item.basic().id(),
                                    tag_item.basic().weight(),
                                    tag_item.basic().timestamp(),
                                    format_timestamp(tag_item.basic().timestamp()).c_str(),
                                    td.aspreq_data.device_id_type,
                                    td.aspreq_data.device_id_encrypt_type,
                                    td.aspreq_data.device_id,
                                    td.aspreq_data.baidu_id,
                                    td.aspreq_data.oaid,
                                    td.aspreq_data.oaid_md5,
                                    td.aspreq_data.imei,
                                    td.aspreq_data.imei_md5,
                                    td.aspreq_data.idfa,
                                    td.aspreq_data.search_id);
                        }
                        
                        ++intent_pa_lookalike_cur_num;
                    }
                } else {
                    if (intent_lookalike_cur_num < intent_lookalike_truncate_num) {
                        curr_ctx->_looklike_crowds.push_back(kaiwu::kaiwu4nad::UserProfile());
                        kaiwu::kaiwu4nad::UserProfile& looklike_crowd = curr_ctx->_looklike_crowds.back();
                        set_lookalike_item(&looklike_crowd, tag_item, source);
                        const feed::feedas::new_dict::z::RecordCrowdInfoDict::V* dict_result_ptr = NULL;
                        if (g_switches_on(record_crowd_info) &&
                                tag_item.basic().has_id() && 
                                (dict_result_ptr = RecordCrowdInfoDict::seek(tag_item.basic().id())) != NULL) {
                            td.record_crowd_index_set.insert(dict_result_ptr->record_index());
                            CDEBUG_LOG("insert record crowd index, crowd=%lu record_index=%lu", 
                                    tag_item.basic().id(), dict_result_ptr->record_index());
                            CDEBUG_LOG("svip-crowd-record set looklike item2, cmatch=%lu id=%lu weight=%lu ts=%lu format_ts=%s "
                            "device_id_type=%u device_id_encrypt_type=%s device_id=%s baiduid=%s "
                            "oaid=%s oaid_md5=%s imei=%s imei_md5=%s idfa=%s sid=%s",
                                            td.aspreq_data.cmatch[0],
                                            tag_item.basic().id(),
                                            tag_item.basic().weight(),
                                            tag_item.basic().timestamp(),
                                            format_timestamp(tag_item.basic().timestamp()).c_str(),
                                            td.aspreq_data.device_id_type,
                                            td.aspreq_data.device_id_encrypt_type,
                                            td.aspreq_data.device_id,
                                            td.aspreq_data.baidu_id,
                                            td.aspreq_data.oaid,
                                            td.aspreq_data.oaid_md5,
                                            td.aspreq_data.imei,
                                            td.aspreq_data.imei_md5,
                                            td.aspreq_data.idfa,
                                            td.aspreq_data.search_id);
                        }
                        ++intent_lookalike_cur_num;
                    }
                }
            } else {
                if (intent_pa_lookalike_cur_num < intent_pa_lookalike_truncate_num) {
                    curr_ctx->_pa_user_profile.push_back(kaiwu::kaiwu4nad::UserProfile());
                    kaiwu::kaiwu4nad::UserProfile& pa_user_profile = curr_ctx->_pa_user_profile.back();
                    set_lookalike_item(&pa_user_profile, tag_item, source);
                    ++intent_pa_lookalike_cur_num;
                }
                if (intent_lookalike_cur_num < intent_lookalike_truncate_num) {
                    curr_ctx->_looklike_crowds.push_back(kaiwu::kaiwu4nad::UserProfile());
                    kaiwu::kaiwu4nad::UserProfile& looklike_crowd = curr_ctx->_looklike_crowds.back();
                    set_lookalike_item(&looklike_crowd, tag_item, source);
                    ++intent_lookalike_cur_num;
                }
            }
        }
    }
    CDEBUG_LOG("new looklike pa_size[%u], not_pa_size[%u]", curr_ctx->_pa_user_profile.size(),
            curr_ctx->_looklike_crowds.size());
    return 0; 
}

int IntentServiceProcessModule::parse_new_mini_app_feature(const im::goldengate::intent::DMPResponse& dmp_response,
                im::remix::QueryContext* q_ctx){
    CHECK_WARNING_RETURN(q_ctx != NULL);
    IntentServiceProcessQueryCtx* curr_ctx = get_self_context(q_ctx);
    CHECK_WARNING_RETURN(curr_ctx != NULL);
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    
    aspreq_data.sp_page_id = std::strtoull(dmp_response.mini_app_feature().page_feature().page_id().c_str(), NULL, 0);
    CDEBUG_LOG("aspreq_new get smart_program_page_id[%lu]", aspreq_data.sp_page_id);

    aspreq_data.sp_app_id = std::strtoull(dmp_response.mini_app_feature().page_feature().app_id().c_str(), NULL, 0);
    CDEBUG_LOG("aspreq_new get smart_program_app_id[%lu]", aspreq_data.sp_app_id);

    aspreq_data.sp_title = dmp_response.mini_app_feature().page_feature().title().c_str();
    CDEBUG_LOG("aspreq_new get smart_program_title[%s]", aspreq_data.sp_title.c_str());

    std::string tmp_str("");
    for (uint32_t idx = 0; idx < dmp_response.mini_app_feature().page_feature().tags_size(); idx ++) {
        tmp_str += dmp_response.mini_app_feature().page_feature().tags(idx);
        tmp_str += ";";
    }
    aspreq_data.sp_tags = tmp_str.c_str();
    CDEBUG_LOG("aspreq_new get smart_program_tags[%s]", aspreq_data.sp_tags.c_str());

    aspreq_data.sp_url = dmp_response.mini_app_feature().page_feature().url().c_str();
    CDEBUG_LOG("aspreq_new get smart_program_url[%s]", aspreq_data.sp_url.c_str());

    aspreq_data.sp_category = dmp_response.mini_app_feature().page_feature().category().c_str();
    CDEBUG_LOG("aspreq_new get smart_program_category[%s]", aspreq_data.sp_category.c_str());

    aspreq_data.sp_sub_category = dmp_response.mini_app_feature().page_feature().sub_category().c_str();
    CDEBUG_LOG("aspreq_new get smart_program_sub_category[%s]", aspreq_data.sp_sub_category.c_str());

    aspreq_data.sp_category_id = std::atoi(dmp_response.mini_app_feature().page_feature().category_id().c_str());
    CDEBUG_LOG("aspreq_new get smart_program_category_id[%d]", aspreq_data.sp_category_id);

    aspreq_data.sp_sub_category_id = std::atoi(dmp_response.mini_app_feature().page_feature().sub_category_id().c_str());
    CDEBUG_LOG("aspreq_new get smart_program_sub_category_id[%d]", aspreq_data.sp_sub_category_id);

    aspreq_data.sp_web_url = dmp_response.mini_app_feature().page_feature().web_url().c_str();
    CDEBUG_LOG("aspreq_new get smart_program_web_url[%s]", aspreq_data.sp_web_url.c_str());

    aspreq_data.sp_wd_title = dmp_response.mini_app_feature().page_feature().wd_title().c_str();
    CDEBUG_LOG("aspreq_new get smart_program_wd_title[%s]", aspreq_data.sp_wd_title.c_str());

    aspreq_data.sp_description = dmp_response.mini_app_feature().page_feature().description().c_str();
    CDEBUG_LOG("aspreq_new get smart_program_description[%s]", aspreq_data.sp_description.c_str());

    std::string tmp_words("");
    for (uint32_t idx = 0; idx < dmp_response.mini_app_feature().page_feature().keywords_size(); idx++) {
        tmp_words += dmp_response.mini_app_feature().page_feature().keywords(idx);
        tmp_words += ";";
    }
    aspreq_data.sp_keywords = tmp_words.c_str();
    CDEBUG_LOG("aspreq_new get smart_program_keywords[%s]", aspreq_data.sp_keywords.c_str());

    return 0;
}

int IntentServiceProcessModule::parse_looklike_crowds(const im::goldengate::intent::DMPResponse& dmp_response,
                im::remix::QueryContext* q_ctx){
    CHECK_WARNING_RETURN(q_ctx != NULL);
    IntentServiceProcessQueryCtx* curr_ctx = get_self_context(q_ctx);
    CHECK_WARNING_RETURN(curr_ctx != NULL);
    ThreadData& td = TD(q_ctx);

    uint32_t dmp_lookalike_num_limit = PD()->global_params_conf->dmp_lookalike_num_limit(); 
    uint32_t dmp_rt_tag_num_limit = PD()->global_params_conf->dmp_rt_tag_num_limit();
    curr_ctx->_pa_user_profile.reserve(dmp_rt_tag_num_limit);
    curr_ctx->_looklike_crowds.reserve(dmp_lookalike_num_limit);
    // 解析商业标签(含custom_id和custom_tag)
    bool loop_flag = true;
    for (uint32_t user_tag_idx = 0;
            loop_flag && user_tag_idx < dmp_response.user_business_tag_size(); ++user_tag_idx) {
        for (uint32_t tag_idx = 0;
                loop_flag && tag_idx < dmp_response.user_business_tag(user_tag_idx).tags_size(); ++tag_idx) {
            const uap::proto::interface::UserBusinessTagItem& tag_item =
                    dmp_response.user_business_tag(user_tag_idx).tags(tag_idx);
            const uap::proto::interface::UserFeatureBasic& feature_basic = tag_item.basic();
            if (tag_item.has_property()) {
                // 闪投标签
                if (curr_ctx->_pa_user_profile.size() < dmp_rt_tag_num_limit) {
                    curr_ctx->_pa_user_profile.push_back(kaiwu::kaiwu4nad::UserProfile());
                    kaiwu::kaiwu4nad::UserProfile& pa_user_profile = curr_ctx->_pa_user_profile.back();
                    pa_user_profile.set_tag_id(feature_basic.id());
                    pa_user_profile.set_weight(feature_basic.weight());
                    pa_user_profile.set_source(kaiwu::kaiwu4nad::UserProfile::SHANTOU);
                    pa_user_profile.set_timestamp(feature_basic.timestamp());
                    set_pa_user_profile_openid_property(pa_user_profile, tag_item.property());
                    CDEBUG_LOG("pa_user_profile[%s]", pa_user_profile.ShortDebugString().c_str());
                }
            } else {
                // 非闪投标签
                if (curr_ctx->_looklike_crowds.size() < dmp_lookalike_num_limit) {
                    curr_ctx->_looklike_crowds.push_back(kaiwu::kaiwu4nad::UserProfile());
                    kaiwu::kaiwu4nad::UserProfile& looklike_crowd = curr_ctx->_looklike_crowds.back();
                    looklike_crowd.set_tag_id(feature_basic.id());
                    looklike_crowd.set_weight(feature_basic.weight());
                    looklike_crowd.set_source(kaiwu::kaiwu4nad::UserProfile::LOOKALIKE);
                    CDEBUG_LOG("looklike_item[%s]", looklike_crowd.ShortDebugString().c_str());
                }
            }
            if (!(curr_ctx->_pa_user_profile.size() < dmp_rt_tag_num_limit ||
                        curr_ctx->_looklike_crowds.size() < dmp_lookalike_num_limit)) {
                loop_flag = false;
            }
        }
    }
    // 当实际大小远小于reserve值时优化性能
    std::vector<kaiwu::kaiwu4nad::UserProfile> (curr_ctx->_looklike_crowds).swap(curr_ctx->_looklike_crowds);
    std::vector<kaiwu::kaiwu4nad::UserProfile> (curr_ctx->_pa_user_profile).swap(curr_ctx->_pa_user_profile);
    return 0;
}
int IntentServiceProcessModule::parse_new_ei_query_list_info(const im::goldengate::intent::DMPResponse* dmp_response,
                kaiwu_attr_t& kaiwu_attr, im::remix::QueryContext* q_ctx){
    CHECK_WARNING_RETURN(dmp_response != NULL && q_ctx != NULL);
    uint32_t dmp_ei_truncate_num = PD()->global_params_conf->dmp_ei_truncate_num(); 
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    try{
        size_t index = 0;
        int ret_num = dmp_response->user_query_size();
        CDEBUG_LOG("ei_query_list size:%d", ret_num);
        for (int i = 0; i < ret_num; i++) {
            if (index >= dmp_ei_truncate_num) {
                break;
            }
            const uap::proto::interface::UserFeatureBasic& ei_query_item =
                dmp_response->user_query(i).basic();
            if (ei_query_item.id() == 0) {
                continue;
            }
            aspreq_data.adx_ei_query.push_back(ei_query_item.id());
            index++;
        }
        for (int i = 0; i < dmp_response->user_baidu_view_size(); ++i) {
            if (index >= dmp_ei_truncate_num) {
                break;
            }
            const uap::proto::interface::UserFeatureBasic& baidu_view_item =
                dmp_response->user_baidu_view(i).basic();
            aspreq_data.adx_ei_query.push_back(baidu_view_item.id());
            index++;
        }
        for (int i = 0; i < dmp_response->user_union_view_size(); ++i) {
            if (index >= dmp_ei_truncate_num) {
                break;
            }
            const uap::proto::interface::UserFeatureBasic& union_view_item =
                dmp_response->user_union_view(i).basic();
            aspreq_data.adx_ei_query.push_back(union_view_item.id());
            index++;
        }
        CDEBUG_LOG("ei_query_list result size:%d", aspreq_data.adx_ei_query.size());

        if (g_switches_on(send_ei_query_to_bs) && aspreq_data.is_bes_ei_query) {
            uint32_t bes_ei_query_truncate_num = PD()->global_params_conf->bes_ei_query_truncate_num();
            CDEBUG_LOG("bes_ei_query_truncate_num [%u]", bes_ei_query_truncate_num);
            int index = 0;
            std::string item_id_string = "";
            for (int i = 0; i < dmp_response->user_query_size(); ++i) {
                if (index >= bes_ei_query_truncate_num) {
                    break;
                }
                const uap::proto::interface::UserFeatureBasic& ei_query_item = dmp_response->user_query(i).basic();
                // id==0为用户原始query. id!=0为ei_query
                if (ei_query_item.id() != 0) {
                    continue;
                }
                // +2表示"_"和"\0"
                if (item_id_string.size() + ei_query_item.text().size() + 2 >= aspreq_data.tieba_info.MAX_FORUM_DIR_LEN) {
                    continue;
                }
                item_id_string += ei_query_item.text() + "_";
                ++index;
            }
            snprintf(aspreq_data.tieba_info.forum_dir, sizeof(aspreq_data.tieba_info.forum_dir), "%s", item_id_string.c_str());
            item_id_string = "";
            for (int i = 0; i < dmp_response->user_baidu_view_size(); ++i) {
                if (i >= bes_ei_query_truncate_num) {
                    break;
                }
                const uap::proto::interface::UserFeatureBasic& baidu_view_item = dmp_response->user_baidu_view(i).basic();
                if (item_id_string.size() + baidu_view_item.text().size() + 2 >= aspreq_data.tieba_info.MAX_FORUM_SECOND_DIR_LEN) {
                    continue;
                }
                item_id_string += baidu_view_item.text() + "_";
            }
            snprintf(aspreq_data.tieba_info.forum_second_dir, sizeof(aspreq_data.tieba_info.forum_second_dir), "%s", item_id_string.c_str());
            item_id_string = "";
            for (int i = 0; i < dmp_response->user_union_view_size(); ++i) {
                if (i >= bes_ei_query_truncate_num) {
                    break;
                }
                const uap::proto::interface::UserFeatureBasic& union_view_item = dmp_response->user_union_view(i).basic();
                if (item_id_string.size() + union_view_item.text().size() + 2 >= aspreq_data.tieba_info.MAX_FORUM_NAME_LEN) {
                    continue;
                }
                item_id_string += union_view_item.text() + "_";
            }
            snprintf(aspreq_data.tieba_info.forum_name, sizeof(aspreq_data.tieba_info.forum_name), "%s", item_id_string.c_str());
            CDEBUG_LOG("send_ei_query_to_bs. user_query:[%s] user_baidu_view:[%s] user_union_view:[%s]", aspreq_data.tieba_info.forum_dir, aspreq_data.tieba_info.forum_second_dir, aspreq_data.tieba_info.forum_name);
        }
    } catch (...) {
        CWARNING_LOG("get kaiwu ei_query_list failed");
        return -1;
    } 

    return 0;
}
int IntentServiceProcessModule::parse_ei_query_list_info(const im::goldengate::intent::DMPResponse* dmp_response,
                kaiwu_attr_t& kaiwu_attr, im::remix::QueryContext* q_ctx){
    CHECK_WARNING_RETURN(dmp_response != NULL && q_ctx != NULL);
    try{
        size_t index = 0;
        size_t wise_query_cnt = 0;
        int ret_num = dmp_response->user_query_size();
        CDEBUG_LOG("ei_query_list size:%d", ret_num);
        for (int i = 0; i < ret_num; i++) {
            kaiwu_ei_query_list_info_t ei_query_list_item;
            const uap::proto::interface::UserFeatureBasic& ei_query_item =
                dmp_response->user_query(i).basic();
            if (ei_query_item.id() == 0) {
                if (wise_query_cnt >= MAX_KAIWU_WISE_QUERY_LIST) {
                    continue;
                }
                // wise query
                kaiwu_wise_query_t kaiwu_30day_wise_query_item;
                
                if (ei_query_item.has_timestamp()) {
                    kaiwu_30day_wise_query_item.timestamp = ei_query_item.timestamp();
                }
                int ret = snprintf(kaiwu_30day_wise_query_item.query, sizeof(kaiwu_30day_wise_query_item.query), "%s",
                        ei_query_item.text().c_str());
                if (ret < 0 || (unsigned int)ret >= sizeof(kaiwu_30day_wise_query_item.query)) {
                    CWARNING_LOG("snprintf ei_query_list_item query error");
                    continue;
                }
                kaiwu_attr.kaiwu_30day_wise_query_list.push_back(kaiwu_30day_wise_query_item);
                ++wise_query_cnt;
                CDEBUG_LOG("add history query[%s]", kaiwu_30day_wise_query_item.query);
                
                continue;
            }
            int ret = snprintf(ei_query_list_item.query, sizeof(ei_query_list_item.query), "%s",
                    ei_query_item.text().c_str());
            if (ret < 0 || (unsigned int)ret >= sizeof(ei_query_list_item.query)) {
                CWARNING_LOG("snprintf ei_query_list_item query error");
                continue;
            }
            if (ei_query_item.has_weight()) {
                ei_query_list_item.weight = ei_query_item.weight();
            }
            uint32_t behavior_source = 0;
            for (int j = 0; j < ei_query_item.source_size(); ++j) {
                behavior_source |= ei_query_item.source(j);
            }
            ei_query_list_item.behavior_source = behavior_source;
            if (ei_query_item.has_timestamp()) {
                ei_query_list_item.timestamp = ei_query_item.timestamp();
            }
            if (index >= MAX_KAIWU_EI_QUERY_LIST_TO_ASPLOG_NUM) {
                CDEBUG_LOG("the num of parsed kaiwu_ei_query has been equal to %u.",
                        MAX_KAIWU_EI_QUERY_LIST_TO_ASPLOG_NUM);
                kaiwu_attr.kaiwu_rest_ei_query_list_info_list.push_back(ei_query_list_item);
                CDEBUG_LOG("rest parse the %luth ei_query_list from kaiwu succeed."
                    "query[%s] weight[%u] behavior_source[%llu] timestamp[%u] ",
                    (unsigned long)index,
                    ei_query_list_item.query,
                    ei_query_list_item.weight,
                    (unsigned long long)ei_query_list_item.behavior_source,
                    ei_query_list_item.timestamp);
            } else {
                kaiwu_attr.kaiwu_ei_query_list_info_list.push_back(ei_query_list_item);
                CDEBUG_LOG("parse the %luth ei_query_list from kaiwu succeed."
                       "query[%s] weight[%u] behavior_source[%llu] timestamp[%u] ",
                       (unsigned long)i,
                       ei_query_list_item.query,
                       ei_query_list_item.weight,
                       (unsigned long long)ei_query_list_item.behavior_source,
                       ei_query_list_item.timestamp);

            }
            index++;
        }
        for (int i = 0; i < dmp_response->user_baidu_view_size(); ++i) {
            const uap::proto::interface::UserFeatureBasic& baidu_view_item =
                dmp_response->user_baidu_view(i).basic();
            kaiwu_ei_query_list_info_t ei_query_list_item;
            int ret = snprintf(ei_query_list_item.query, sizeof(ei_query_list_item.query), "%s",
                    baidu_view_item.text().c_str());
            if (ret < 0 || (unsigned int)ret >= sizeof(ei_query_list_item.query)) {
                CWARNING_LOG("snprintf ei_query_list_item query error");
                continue;
            }
            if (baidu_view_item.has_weight()) {
                ei_query_list_item.weight = baidu_view_item.weight();
            }
            uint32_t behavior_source = 0;
            for (int j = 0; j < baidu_view_item.source_size(); ++j) {
                behavior_source |= baidu_view_item.source(j);
            }
            ei_query_list_item.behavior_source = behavior_source;
            if (baidu_view_item.has_timestamp()) {
                ei_query_list_item.timestamp = baidu_view_item.timestamp();
            }
            if (index >= MAX_KAIWU_EI_QUERY_LIST_TO_ASPLOG_NUM) {
                CDEBUG_LOG("the num of parsed kaiwu_ei_query has been equal to %u.",
                        MAX_KAIWU_EI_QUERY_LIST_TO_ASPLOG_NUM);
                kaiwu_attr.kaiwu_rest_ei_query_list_info_list.push_back(ei_query_list_item);
                CDEBUG_LOG("rest parse the %luth ei_query_list from kaiwu succeed."
                    "query[%s] weight[%u] behavior_source[%llu] timestamp[%u] ",
                    (unsigned long)index,
                    ei_query_list_item.query,
                    ei_query_list_item.weight,
                    (unsigned long long)ei_query_list_item.behavior_source,
                    ei_query_list_item.timestamp);
            } else {
                kaiwu_attr.kaiwu_ei_query_list_info_list.push_back(ei_query_list_item);
                CDEBUG_LOG("parse the %luth ei_query_list from kaiwu succeed."
                       "query[%s] weight[%u] behavior_source[%llu] timestamp[%u] ",
                       (unsigned long)i,
                       ei_query_list_item.query,
                       ei_query_list_item.weight,
                       (unsigned long long)ei_query_list_item.behavior_source,
                       ei_query_list_item.timestamp);

            }
            index++;
        }
        for (int i = 0; i < dmp_response->user_union_view_size(); ++i) {
            const uap::proto::interface::UserFeatureBasic& union_view_item =
                dmp_response->user_union_view(i).basic();
            kaiwu_ei_query_list_info_t ei_query_list_item;
            int ret = snprintf(ei_query_list_item.query, sizeof(ei_query_list_item.query), "%s",
                    union_view_item.text().c_str());
            if (ret < 0 || (unsigned int)ret >= sizeof(ei_query_list_item.query)) {
                CWARNING_LOG("snprintf ei_query_list_item query error");
                continue;
            }
            if (union_view_item.has_weight()) {
                ei_query_list_item.weight = union_view_item.weight();
            }
            uint32_t behavior_source = 0;
            for (int j = 0; j < union_view_item.source_size(); ++j) {
                behavior_source |= union_view_item.source(j);
            }
            ei_query_list_item.behavior_source = behavior_source;
            if (union_view_item.has_timestamp()) {
                ei_query_list_item.timestamp = union_view_item.timestamp();
            }
            if (index >= MAX_KAIWU_EI_QUERY_LIST_TO_ASPLOG_NUM) {
                CDEBUG_LOG("the num of parsed kaiwu_ei_query has been equal to %u.",
                        MAX_KAIWU_EI_QUERY_LIST_TO_ASPLOG_NUM);
                kaiwu_attr.kaiwu_rest_ei_query_list_info_list.push_back(ei_query_list_item);
                CDEBUG_LOG("rest parse the %luth ei_query_list from kaiwu succeed."
                    "query[%s] weight[%u] behavior_source[%llu] timestamp[%u] ",
                    (unsigned long)index,
                    ei_query_list_item.query,
                    ei_query_list_item.weight,
                    (unsigned long long)ei_query_list_item.behavior_source,
                    ei_query_list_item.timestamp);
            } else {
                kaiwu_attr.kaiwu_ei_query_list_info_list.push_back(ei_query_list_item);
                CDEBUG_LOG("parse the %luth ei_query_list from kaiwu succeed."
                       "query[%s] weight[%u] behavior_source[%llu] timestamp[%u] ",
                       (unsigned long)i,
                       ei_query_list_item.query,
                       ei_query_list_item.weight,
                       (unsigned long long)ei_query_list_item.behavior_source,
                       ei_query_list_item.timestamp);

            }
            index++;
        }
    } catch (...) {
        CWARNING_LOG("get kaiwu ei_query_list failed");
        return -1;
    } 

    return 0;
}
int IntentServiceProcessModule::parse_user_realtime_locations(const im::goldengate::intent::sinan::LocationResponse& location_response,
        im::remix::QueryContext* q_ctx){
    if (!q_ctx) {
        return -1;
    }
    if (location_response.status() != im::goldengate::intent::sinan::LocationResponse::STATUS_OK) {
        return -1;
    }
    ThreadData& td = TD(q_ctx);
    if (location_response.has_realtime_loc()) {
        const im::goldengate::intent::sinan::LocationResult& realtime_loc =
            location_response.realtime_loc();
        if (realtime_loc.has_pid()) {
            td.intent_pid = realtime_loc.pid();
        }
        if (realtime_loc.has_cid()) {
            td.intent_cid = realtime_loc.cid();
        }
        if (realtime_loc.has_did()) {
            td.intent_did = realtime_loc.did();        
        }
        if (g_switches_on(use_intent_pid_cid)) {
            td.aspreq_data.region_idx[0] = td.intent_pid; 
            td.aspreq_data.region_idx[1] = td.intent_cid; 
            td.location_select_type = 2;
        }
        CDEBUG_LOG("intent loc info:intent_pid[%u], intent_cid[%u], intent_did[%u], pid[%u], cid[%u]",
                td.intent_pid, td.intent_cid, td.intent_did, td.aspreq_data.region_idx[0],
                td.aspreq_data.region_idx[1]);
        CDEBUG_LOG("parse intent_placeid and intent_place_type");
        if (realtime_loc.has_place_id()) {
            td.intent_placeid = realtime_loc.place_id();
        }
        if (realtime_loc.has_place_type()) {
            td.intent_place_type = realtime_loc.place_type();
        }
        CDEBUG_LOG("intent loc info:intent_placeid[%lu], intent_place_type[%lu]",
                td.intent_placeid, td.intent_place_type);
    }

    // 取出uas来源的手机归属地，包括省份、地级市
    if (g_switches_on(enable_bes_phone_loc_log)) {
        if (location_response.phone_loc_cid_list_size() > 0) {
            td.merged_phone_loc_cid = location_response.phone_loc_cid_list(0);
            td.merged_phone_loc_source = MERGE_UAS_SOURCE;
            const feed::feedas::new_dict::z::BesPhoneLocDict::V* result_ptr = BesPhoneLocDict::seek(td.merged_phone_loc_cid);
            if (result_ptr != NULL) {
                td.merged_phone_loc_pid = result_ptr->pid();
                CDEBUG_LOG("found dict, cid key: [%u], pid: [%u]", td.merged_phone_loc_cid, td.merged_phone_loc_pid);
            } else {
                CDEBUG_LOG("not found dict, cid key: [%u]", td.merged_phone_loc_cid);
            }
        }
        CDEBUG_LOG("get uas pid: [%u], cid: [%u]", td.merged_phone_loc_pid, td.merged_phone_loc_cid);
    }

    return 0;
}

bool parse_location_result(const im::goldengate::intent::sinan::HistoricalLocation& loc_his,
        const im::goldengate::intent::sinan::LocationResult& loc_res, LocationInfo& loc) {
    if (loc_res.has_pid()) {
        loc.pid = loc_res.pid();
    }
    if (loc_res.has_cid()) {
        loc.cid = loc_res.cid();
    }
    if (loc_res.has_did()) {
        loc.did = loc_res.did();
    }
    if (loc_his.has_frenquency()){
        loc.frenquency = loc_his.frenquency();
    }
    if (loc_his.has_last_timestamp()){
        loc.last_timestamp = loc_his.last_timestamp();
    }
    if (loc_his.has_confidence()){
        loc.confidence = loc_his.confidence();
    }
    if (loc_his.has_duration()){
        loc.duration = loc_his.duration();
    }
    return true;
}

bool operator<(const LocationInfo& lhs, const LocationInfo& rhs) {
    return lhs.confidence < rhs.confidence;
}

bool operator==(const LocationInfo& lhs, const LocationInfo& rhs) {
    return lhs.pid == rhs.pid &&
           lhs.cid == rhs.cid &&
           lhs.did == rhs.did &&
           lhs.frenquency == rhs.frenquency &&
           lhs.last_timestamp == rhs.last_timestamp &&
           lhs.confidence == rhs.confidence &&
           lhs.duration == rhs.duration;
}

bool operator>(const LocationInfo& lhs, const LocationInfo& rhs) {
    return lhs.confidence > rhs.confidence;
}

int IntentServiceProcessModule::parse_user_freq_locations(const im::goldengate::intent::sinan::LocationResponse& location_response,
        im::remix::QueryContext* q_ctx){
    CHECK_WARNING_RETURN(q_ctx != NULL);
    if (location_response.status() != im::goldengate::intent::sinan::LocationResponse::STATUS_OK){
        CWARNING_LOG("location_response status is not status_ok");
        return -1;
    }
    IntentServiceProcessQueryCtx* curr_ctx = get_self_context(q_ctx);
    CHECK_WARNING_RETURN(curr_ctx != NULL);
    ThreadData& td = TD(q_ctx);
    CDEBUG_LOG("parse_user_freq_locations start parse res");
    for (size_t index = 0; index < location_response.homes_size(); ++index){
        if (location_response.homes(index).has_loc()){
            LocationInfo loc = LocationInfo();
            const im::goldengate::intent::sinan::HistoricalLocation& loc_his = location_response.homes(index);
            const im::goldengate::intent::sinan::LocationResult& loc_res = location_response.homes(index).loc();
            if (parse_location_result(loc_his, loc_res, loc)){
                curr_ctx->freq_locs_home.emplace_back(loc);
            }
        }
    }

    for (size_t index = 0; index < location_response.companies_size(); ++index){
        if (location_response.companies(index).has_loc()){
            const im::goldengate::intent::sinan::HistoricalLocation& loc_his = location_response.companies(index);
            const im::goldengate::intent::sinan::LocationResult& loc_res = location_response.companies(index).loc();
            LocationInfo loc = LocationInfo();
            if (parse_location_result(loc_his, loc_res, loc)){
                curr_ctx->freq_locs_company.emplace_back(loc);
            }
        }
    }

    // sort by confidence
    std::sort(curr_ctx->freq_locs_home.begin(), curr_ctx->freq_locs_home.end(), std::greater<LocationInfo>());
    std::sort(curr_ctx->freq_locs_company.begin(), curr_ctx->freq_locs_company.end(), std::greater<LocationInfo>());
    curr_ctx->freq_locs_home.erase(std::unique(curr_ctx->freq_locs_home.begin(), curr_ctx->freq_locs_home.end()), curr_ctx->freq_locs_home.end());
    curr_ctx->freq_locs_company.erase(std::unique(curr_ctx->freq_locs_company.begin(), curr_ctx->freq_locs_company.end()), curr_ctx->freq_locs_company.end());

    uint32_t truncate_num = PD()->global_params_conf->freq_location_truncate_num();
    CDEBUG_LOG("freq_location_truncate_num[%u]", truncate_num);

    for (int loc_index = 0; loc_index < curr_ctx->freq_locs_home.size() && loc_index < truncate_num; ++loc_index){
        LocationInfo& loc = curr_ctx->freq_locs_home[loc_index];
        CDEBUG_LOG("parse_user_freq_locations homes, pid[%u], cid[%u], did[%u], frenquency[%u], last_timestamp[%u], confidence[%u], duration[%u]",
                loc.pid, loc.cid, loc.did, loc.frenquency, loc.last_timestamp, loc.confidence, loc.duration);
        curr_ctx->freqlocs_add_confidence_str.appendf("%u_%u_%u_%u_%u_%u_%u|", loc.pid, loc.cid, loc.did,
                loc.frenquency, loc.last_timestamp, loc.confidence, loc.duration);

        if (g_switches_on(enable_offsite_crowd_signal)) {
            CDEBUG_LOG("has_freq_loc");
            td.has_freq_loc = true;
            if (td.aspreq_data.region_idx[0] == loc.pid && td.aspreq_data.region_idx[1] == loc.cid) {
               td.is_offsite_crowd = false; // [in freq loc, local crowd]
               CDEBUG_LOG("hit_freq_loc");
            }
        }
    }

    curr_ctx->freqlocs_add_confidence_str.appendf(";");
    for (int loc_index = 0; loc_index < curr_ctx->freq_locs_company.size() && loc_index < truncate_num; ++loc_index){
        LocationInfo& loc = curr_ctx->freq_locs_company[loc_index];
        CDEBUG_LOG("parse_user_freq_locations companies, pid[%u], cid[%u], did[%u], frenquency[%u], last_timestamp[%u], confidence[%u], duration[%u]",
                loc.pid, loc.cid, loc.did, loc.frenquency, loc.last_timestamp, loc.confidence, loc.duration);
        curr_ctx->freqlocs_add_confidence_str.appendf("%u_%u_%u_%u_%u_%u_%u|", loc.pid, loc.cid, loc.did,
                loc.frenquency, loc.last_timestamp, loc.confidence, loc.duration);
    }


    if (g_switches_on(enable_offsite_crowd_signal)) {
        if (td.has_freq_loc == true && td.is_offsite_crowd == true) {
            CDEBUG_LOG("offsite_crowd_signal");
            feed::HierarchyTriggerSignals offsite_crowd_signals;
            offsite_crowd_signals.set_signal_type("lbs_fea");
            offsite_crowd_signals.add_signals("offsite");
            td._hierarchy_trigger_signals.emplace_back(std::move(offsite_crowd_signals));
        }
    }
    return 0;
}


int IntentServiceProcessModule::make_entity_request(im::remix::QueryContext* q_ctx,
        im::goldengate::intent::IntentAllRequest* intentservice_request) {
    CHECK_WARNING_RETURN(q_ctx != NULL && intentservice_request != NULL);
    ThreadData& td = TD(q_ctx);
    aspreq_data_t* asp_req = &(td.aspreq_data);
    uint32_t src_id = asp_req->src_id[0];
    const SrcInfoDesc* src_info = PD()->get_src_info_conf(src_id);
    CHECK_STAT(src_info != NULL, -1, "src_info is null");
    if (src_info->usercenter_cmd() != 1) { // low quatify flow no need entity
        return 0;
    }

    intentservice_request->mutable_intent_request()->add_intent_entity_types(im::goldengate::intent::ALL);
    CDEBUG_LOG("make_entity_request");

    return 0;
}

int IntentServiceProcessModule::make_invest_will_request(im::remix::QueryContext* q_ctx,
        im::goldengate::intent::IntentAllRequest* intentservice_request) {
    CHECK_WARNING_RETURN(q_ctx != NULL && intentservice_request != NULL);
    ThreadData& td = TD(q_ctx);
    aspreq_data_t* asp_req = &(td.aspreq_data);

    im::goldengate::intent::UserProfileRequest* user_profile_request = intentservice_request->mutable_user_profile_request();
    CHECK_STAT_FATAL(user_profile_request != NULL, -1, "user_profile_request is null");
    user_profile_request->add_request_user_profile_types(im::goldengate::intent::BASIC_PROFILE);
    CDEBUG_LOG("make_user_profile_invest_will_request");

    return 0;
}

int IntentServiceProcessModule::make_bes_user_profile_request(im::remix::QueryContext* q_ctx,
        im::goldengate::intent::IntentAllRequest* intentservice_request) {
    CHECK_WARNING_RETURN(q_ctx != NULL && intentservice_request != NULL);
    ThreadData& td = TD(q_ctx);
    aspreq_data_t* asp_req = &(td.aspreq_data);
 
    im::goldengate::intent::UserProfileRequest* user_profile_request = intentservice_request->mutable_user_profile_request();
    CHECK_STAT_FATAL(user_profile_request != NULL, -1, "user_profile_request is null");
    user_profile_request->add_request_user_profile_types(im::goldengate::intent::BES_CLK_CVT_PROFILE);
    CDEBUG_LOG("make_bes_user_profile_request");
 
    return 0;
}

int IntentServiceProcessModule::make_behavior_request(im::remix::QueryContext* q_ctx,
        im::goldengate::intent::IntentAllRequest* intentservice_request) {
    CHECK_WARNING_RETURN(q_ctx != NULL && intentservice_request != NULL);
    ThreadData& td = TD(q_ctx);
    aspreq_data_t* asp_req = &(td.aspreq_data);
    uint32_t src_id = asp_req->src_id[0];
    const SrcInfoDesc* src_info = PD()->get_src_info_conf(src_id);
    CHECK_STAT(src_info != NULL, -1, "src_info is null");
    const std::string& intentservice_realtime_ad_srcids = PD()->global_params_conf->intentservice_realtime_ad_srcids();
    const std::string& intentservice_realtime_ad_vc_srcids = PD()->global_params_conf->intentservice_realtime_ad_vc_srcids();

    const std::string& videoq_cmatch_whitelist = PD()->global_params_conf->videoq_realtime_cmatch_whitelist();
    const std::string& videoq_title_emb_srcids = PD()->global_params_conf->videoq_title_emb_srcids();
    const std::string& videoq_mmdict_srcids = PD()->global_params_conf->videoq_mmdict_srcids();
    const std::string& videoq_mmdict_cmatchs = PD()->global_params_conf->videoq_mmdict_cmatchs();

    if (g_switches_on(add_new_download_url)) {
        const std::string& new_download_url_src_white_list =
            PD()->global_params_conf->new_download_url_src_white_list();
        td.need_new_download_url = is_src_in_config(new_download_url_src_white_list, src_id);
    }
    bool is_vc_src = is_src_in_config(intentservice_realtime_ad_vc_srcids, src_id);

    if (is_src_in_config(intentservice_realtime_ad_srcids, src_id) || is_vc_src || 
       (g_switches_on(enable_videoq_title_emb) && is_src_in_config(videoq_title_emb_srcids, src_id)) ||
       (g_switches_on(enable_videoq_mmdict) && is_src_in_config(videoq_mmdict_srcids, src_id))) {
        CDEBUG_LOG("src_id[%u] in intentservice_realtime_ad_srcids or videoq_title_emb_srcids or mmdict_srcids", src_id);
    } else {
        CDEBUG_LOG("src_id[%u] not in intentservice_realtime_ad_srcids or videoq_title_emb_srcids or mmdict_srcids", src_id);
        return 0;
    }

    im::goldengate::intent::BehaviorRequest* behavior_request = intentservice_request->mutable_behavior_request();
    CHECK_STAT_FATAL(behavior_request != NULL, -1, "behavior_request is null");
    behavior_request->add_request_behavior_types(im::goldengate::intent::FEED_AD_CLICK);
    behavior_request->add_request_behavior_types(im::goldengate::intent::LONG_WISE_QUERY);
    behavior_request->add_request_behavior_types(im::goldengate::intent::LONG_FEED_AD_EPLAY);

    bool fc_ad_click_added = false;
    std::set<uint32_t> fc_click_ad_cmatch_whitelists;
    if (g_switches_on(enable_fc_click_ad)) {
        behavior_request->add_request_behavior_types(im::goldengate::intent::FC_AD_CLICK);
        fc_ad_click_added  = true;
        const std::string& fc_click_ad_cmatch_list = src_info->src_params().fc_click_ad_cmatch_list();
        if (!parse_string_into_uint_set(fc_click_ad_cmatch_list, fc_click_ad_cmatch_whitelists)) {
            CWARNING_LOG("parse_string_into_uint_set failed, fc_click_ad_cmatch_list[%s]", fc_click_ad_cmatch_list.c_str());
            return -1;
        }
    }

    if (g_switches_on(enable_fc_conv_ad)) {
        behavior_request->add_request_behavior_types(im::goldengate::intent::FC_CONV);
    }

    const std::string& cmatch_whitelist = PD()->global_params_conf->realtime_ad_cmatch_whitelist();
    const std::string& cmatch_vc_whitelist = PD()->global_params_conf->realtime_ad_vc_cmatch_whitelist();
    td._realtime_ad_cmatch_whitelist.clear();
    std::set<uint32_t> ad_cmatch_whitelists;
    if (g_switches_on(enable_intentservice_realtime_vc_ad) && is_vc_src) {
        CDEBUG_LOG("change realtime_ad_src to vc src");
        if (!parse_string_into_uint_set(cmatch_vc_whitelist, td._realtime_ad_cmatch_whitelist)) {
            CWARNING_LOG("parse_string_into_uint_set failed, realtime_ad_vc_cmatch_whitelist[%s]", cmatch_vc_whitelist.c_str());
            return -1;
        }
        if (!parse_string_into_uint_set(cmatch_vc_whitelist, ad_cmatch_whitelists)) {
            CWARNING_LOG("parse_string_into_uint_set failed, realtime_ad_vc_cmatch_whitelist[%s]", cmatch_vc_whitelist.c_str());
            return -1;
        }
    } else {
        if (!parse_string_into_uint_set(cmatch_whitelist, td._realtime_ad_cmatch_whitelist)) {
            CWARNING_LOG("parse_string_into_uint_set failed, realtime_ad_cmatch_whitelist[%s]", cmatch_whitelist.c_str());
            return -1;
        }
        if (!parse_string_into_uint_set(cmatch_whitelist, ad_cmatch_whitelists)) {
            CWARNING_LOG("parse_string_into_uint_set failed, realtime_ad_cmatch_whitelist[%s]", cmatch_whitelist.c_str());
            return -1;
        }
    }

    if (g_switches_on(enable_videoq_title_emb)){
        if (!parse_string_into_uint_set(videoq_cmatch_whitelist, ad_cmatch_whitelists)) {
            CWARNING_LOG("parse_string_into_uint_set failed, videoq_cmatch_whitelist[%s]", videoq_cmatch_whitelist.c_str());
            return -1;
        }    
    }

    if (g_switches_on(enable_videoq_mmdict) && is_src_in_config(videoq_mmdict_srcids, src_id)){
        if (!parse_string_into_uint_set(videoq_mmdict_cmatchs, ad_cmatch_whitelists)) {
            CWARNING_LOG("parse_string_into_uint_set failed, videoq_mmdict_cmatchs[%s]", videoq_mmdict_cmatchs.c_str());
            return -1;
        }    
    }

    if (g_switches_on(enable_long_feed_ad_eplay) && src_info->src_params().has_long_realtime_eplay_ad_cmatch_list()) {
        const std::string& long_realtime_eplay_ad_cmatch_whitelist = src_info->src_params().long_realtime_eplay_ad_cmatch_list();
        if (!parse_string_into_uint_set(long_realtime_eplay_ad_cmatch_whitelist, ad_cmatch_whitelists)) {
            CWARNING_LOG("parse_string_into_uint_set failed, long_realtime_eplay_ad_cmatch_whitelist[%s]", 
                long_realtime_eplay_ad_cmatch_whitelist.c_str());
            return -1;
        }
    }

    for (const uint32_t cmatch : ad_cmatch_whitelists) {
        behavior_request->add_ad_click_cmatch_whitelist(cmatch);
    }
    for (const uint32_t cmatch : fc_click_ad_cmatch_whitelists) {
        behavior_request->add_fc_click_ad_cmatch_whitelist(cmatch);
    }
    ad_cmatch_whitelists.clear();
    fc_click_ad_cmatch_whitelists.clear();
    CDEBUG_LOG("make_behavior_request");
    return 0;
}

int IntentServiceProcessModule::make_ad_jianfang_behavior_request(im::remix::QueryContext* q_ctx, 
        im::goldengate::intent::IntentAllRequest* intentservice_request) {
    CHECK_WARNING_RETURN(q_ctx != NULL && intentservice_request != NULL);
    ThreadData& td = TD(q_ctx);
    aspreq_data_t* asp_req = &(td.aspreq_data);
    uint32_t src_id = asp_req->src_id[0];
    const std::string& intentservice_jianfang_expo_srclist = PD()->global_params_conf->intentservice_jianfang_expo_srcids();
    if (is_src_in_config(intentservice_jianfang_expo_srclist, src_id)) {
        CDEBUG_LOG("src_id[%u] in intentservice_jianfang_expo_srclist", src_id);
    } else {
        CDEBUG_LOG("src_id[%u] not in intentservice_jianfang_expo_srclist", src_id);
        return 0;
    }
    im::goldengate::intent::BehaviorRequest* behavior_request = intentservice_request->mutable_behavior_request();
    CHECK_STAT_FATAL(behavior_request != NULL, -1, "behavior_request is null");
    behavior_request->add_request_behavior_types(im::goldengate::intent::FEED_AD_EXPOSE);
    const std::string& jianfang_cmatches = PD()->global_params_conf->jianfang_cmatch_whitelist();
    td._jianfang_cmatches.clear();
    if (!parse_string_into_uint_set(jianfang_cmatches, td._jianfang_cmatches)) {
        CWARNING_LOG("jianfang_cmatch_parse_failed[%s]", jianfang_cmatches.c_str());
        return -1;
    }
    for (const uint32_t cmatch : td._jianfang_cmatches) {
        behavior_request->add_ad_expose_cmatch_whitelist(cmatch);
    }
    CDEBUG_LOG("make_jianfang_behavior_request");
    return 0;
}


int IntentServiceProcessModule::make_video_session_request(im::remix::QueryContext* q_ctx, 
        im::goldengate::intent::IntentAllRequest* intentservice_request) {
    CHECK_WARNING_RETURN(q_ctx != NULL && intentservice_request != NULL);
    ThreadData& td = TD(q_ctx);
    aspreq_data_t* asp_req = &(td.aspreq_data);
    uint32_t src_id = asp_req->src_id[0];
    const std::string& video_agg_session_info_srcids = PD()->global_params_conf->video_agg_session_info_srcids();
    if (is_src_in_config(video_agg_session_info_srcids, src_id)) {
        CDEBUG_LOG("src_id[%u] in video_agg_session_info_srcids", src_id);
    } else {
        CDEBUG_LOG("src_id[%u] not in video_agg_session_info_srcids", src_id);
        return 0;
    }
    im::goldengate::intent::BehaviorRequest* behavior_request = intentservice_request->mutable_behavior_request();
    CHECK_STAT_FATAL(behavior_request != NULL, -1, "behavior_request is null");
    behavior_request->add_request_behavior_types(im::goldengate::intent::FEED_AD_EXPOSE);
    const std::string& video_sess_cmatch_list = PD()->global_params_conf->video_sess_cmatch_list();
    td._video_session_cmatches.clear();
    if (!parse_string_into_uint_set(video_sess_cmatch_list, td._video_session_cmatches)) {
        CWARNING_LOG("_video_session_cmatches parse_failed[%s]", video_sess_cmatch_list.c_str());
        return -1;
    }
    for (const uint32_t cmatch : td._video_session_cmatches) {
        behavior_request->add_ad_expose_cmatch_whitelist(cmatch);
        behavior_request->add_ad_show_cmatch_whitelist(cmatch);
    }
    CDEBUG_LOG("make_video_session_request");
    return 0;
}

int IntentServiceProcessModule::parse_cca_iploc(const im::goldengate::intent::IntentAllResponse* intent_all_response,
        im::remix::QueryContext* q_ctx){
    if (!q_ctx || !intent_all_response) {
        return -1;
    }
    
    ThreadData& td = TD(q_ctx);
    if (intent_all_response->has_is_hit_givt_ip_devid_blacklist()) {
        td.cca_hit_givt = intent_all_response->is_hit_givt_ip_devid_blacklist();
        CDEBUG_LOG("intent cca_hit_givt info:[%u]", td.cca_hit_givt);
    }

    const im::goldengate::intent::sinan::LocationResponse& location_response = intent_all_response->location_response();
    if (location_response.status() != im::goldengate::intent::sinan::LocationResponse::STATUS_OK) {
        return -1;
    }

    if (location_response.has_caa_iploc()) {
        const im::goldengate::intent::sinan::CAAIPLocation& cca_iploc = location_response.caa_iploc();
        if (cca_iploc.has_pid()) {
            td.cca_pid = cca_iploc.pid();
        }
        if (cca_iploc.has_cid()) {
            td.cca_cid = cca_iploc.cid();
        }
        CDEBUG_LOG("intent cca_iploc info:cca_pid[%u], cca_cid[%u]", td.cca_pid, td.cca_cid);
    }

    return 0;
}

int IntentServiceProcessModule::parse_other_cca_iploc(const im::goldengate::intent::IntentAllResponse* intent_all_response,
        im::remix::QueryContext* q_ctx){
    if (!q_ctx || !intent_all_response) {
        return -1;
    }
    CDEBUG_LOG("parse_other_cca_iploc");
    ThreadData& td = TD(q_ctx);
    const im::goldengate::intent::sinan::LocationResponse& location_response = intent_all_response->location_response();
    if (location_response.status() != im::goldengate::intent::sinan::LocationResponse::STATUS_OK) {
        return -1;
    }

    if (location_response.has_caa_other_iploc()) {
        const im::goldengate::intent::sinan::CAAIPLocation& cca_iploc = location_response.caa_other_iploc();
        if (cca_iploc.has_pid()) {
            td.cca_other_pid = cca_iploc.pid();
        }
        if (cca_iploc.has_cid()) {
            td.cca_other_cid = cca_iploc.cid();
        }
        CDEBUG_LOG("intent cca_other_iploc info:cca_other_pid[%u], cca_cid[%u]", td.cca_other_pid, td.cca_other_cid);
    }

    return 0;
}

int IntentServiceProcessModule::make_dmp_request(im::remix::QueryContext* q_ctx,
        im::goldengate::intent::IntentAllRequest* req) {
    CHECK_WARNING_RETURN(q_ctx != NULL && req != NULL);
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& asp_req = td.aspreq_data;
    uint32_t src_id = asp_req.src_id[0];
    const SrcInfoDesc* src_info = PD()->get_src_info_conf(src_id);
    CHECK_STAT(src_info != NULL, -1, "src_info is null");

    {
        req->mutable_thirdparty_request()->add_request_type(im::goldengate::intent::ThirdPartyDataRequest::GETUI);
        if (!g_switches_on(enable_unified_flow_info_and_idm_request)) {
            req->mutable_idm_request()->set_source(im::goldengate::intent::idm::DMP);
            if (fill_flow_info(q_ctx, req) != 0) {
                CWARNING_LOG("getui fill flow_info failed");
            }
        }
        CDEBUG_LOG("make_getui_request");
    }

    if (g_switches_on(add_intent_query_bidword)) {
        req->mutable_intent_request()->add_intent_rewrite_types(im::goldengate::intent::FEED_BIDWORD);
        if (!g_switches_on(enable_unified_flow_info_and_idm_request)) {
            req->mutable_idm_request()->add_idm_mapping_types(im::goldengate::intent::idm::UUID);
        }
        CDEBUG_LOG("make_intent_query_request");
    }

    if (g_switches_on(add_intent_title_bidword)) {
        req->mutable_intent_request()->add_intent_rewrite_types(im::goldengate::intent::TITLE_REWRITE);
        if (!hit_intent_prefetch_kpi_opt(q_ctx)) {
            req->mutable_idm_request()->add_idm_mapping_types(im::goldengate::intent::idm::UDWID);
        } else {
            CDEBUG_LOG("[fill_dmp] ignore idm req param");
        }
        CDEBUG_LOG("title_bidword, make_intent_query_request");
    }

    // 使用 lite intentservice 的不构造dmp请求
    if (g_switches_on(enable_lite_intentservice) && !g_switches_on(fix_fetch_location_bug)) {
        const std::string& lite_intentservice_srcids = PD()->global_params_conf->lite_intentservice_srcids();
        if (is_src_in_config(lite_intentservice_srcids, src_id)) {
            CDEBUG_LOG("src_id[%d] in lite_intentservice_srcids[%s], skip dmp_request",
                    src_id, lite_intentservice_srcids.c_str());
            return 0;
        }
    }

    if (g_switches_on(add_intent_location) && src_info->src_params().intent_location_alive() == 1) {
        im::goldengate::intent::sinan::LocationRequest* location_request = req->mutable_location_request();
        if (!location_request) {
            return -1;
        }
        location_request->set_need_poi_info(true);
        location_request->set_need_formatted_address(true);
        location_request->add_request_profile_list(im::goldengate::intent::sinan::LocationRequest::REALTIME_LOC_PROFILE);
        if (g_switches_on(intent_user_locations)) {
            location_request->add_request_profile_list(
                    im::goldengate::intent::sinan::LocationRequest::VISIT_SITE_PROFILE);
            location_request->add_request_profile_list(
                    im::goldengate::intent::sinan::LocationRequest::HOME_PROFILE);
            location_request->add_request_profile_list(
                    im::goldengate::intent::sinan::LocationRequest::COMPANY_PROFILE);
        }

        // add location with gps info
        if (td.aspreq_data.location_type[0] != '1') {
            CDEBUG_LOG("intent add location");
            im::goldengate::intent::sinan::Coordinate* coord = location_request->mutable_coord();
            if (!coord) {
                return -1;
            }
            coord->set_standard(im::goldengate::intent::sinan::Coordinate::BD_09_MC);
            if (td.aspreq_data.encoded_gps[0] != '\0') {
                int prefix_len = strlen(gps_prefix);
                if (strncmp(gps_prefix, td.aspreq_data.encoded_gps, prefix_len) == 0) {
                    std::vector<std::string> gps_info_list;
                    string_split(gps_info_list, td.aspreq_data.encoded_gps + prefix_len, '_');
                    if (gps_info_list.size() == 5) {
                        double x = 0;
                        double y = 0;
                        uint32_t r = 0;
                        uint64_t time_stamp = 0;
                        if (convert_to_double(gps_info_list[0].c_str(), &x) == 0) {
                            coord->set_x(x);
                        }
                        if (convert_to_double(gps_info_list[1].c_str(), &y) == 0) {
                            coord->set_y(y);
                        }
                        if (convert_to_uint32(gps_info_list[2].c_str(), &r) == 0) {
                            coord->set_radius(r);
                        }
                        if (convert_to_uint64(gps_info_list[4].c_str(), &time_stamp) == 0) {
                            coord->set_time_stamp((time_stamp / 1000));
                        }

                    }
                }
            }
        } else {
            CDEBUG_LOG("intent not add location");
        }
    
        CDEBUG_LOG("intent add location_request[%s]",
                location_request->ShortDebugString().c_str());
    }

    if (g_switches_on(enable_lite_intentservice) && g_switches_on(fix_fetch_location_bug)) {
        const std::string& lite_intentservice_srcids = PD()->global_params_conf->lite_intentservice_srcids();
        CDEBUG_LOG("skip dmp_request after make_location_request");
        if (is_src_in_config(lite_intentservice_srcids, src_id)) {
            CDEBUG_LOG("src_id[%d] in lite_intentservice_srcids[%s], skip dmp_request",
                    src_id, lite_intentservice_srcids.c_str());
            return 0;
        }
    }

    // 封装dmp请求
    const IntentServiceReq* intentservice_req_conf = PD()->get_intentservice_req_conf(src_info->intentservice_id());
    if (!intentservice_req_conf) {
        return -1;
    }

    const DMPRequest* dmp_request_conf = &(intentservice_req_conf->intent_all_request().dmp_request());
    CHECK_STAT(dmp_request_conf != NULL, -1, "dmp_request_conf is null");
    im::goldengate::intent::DMPRequest* dmp_request = req->mutable_dmp_request();
    CHECK_STAT_FATAL(dmp_request != NULL, -1, "dmp_request is null");
    if (dmp_request_conf->has_client_id()) {
        dmp_request->set_client_id(dmp_request_conf->client_id());
    }

    // flow_info
    im::goldengate::intent::FlowInfo* flow_info = req->mutable_flow_info();
    if (!flow_info) {
        return -1;
    }

    if (dmp_request_conf->client_id() == im::goldengate::intent::NOVA_ADX ||
            dmp_request_conf->client_id() == im::goldengate::intent::PS_PREFETCHER ||
            dmp_request_conf->client_id() == im::goldengate::intent::FEEDAS ||
            dmp_request_conf->client_id() == im::goldengate::intent::FEED_GD_SEARCH ||
            dmp_request_conf->client_id() == im::goldengate::intent::GXP) {
        flow_info->set_client_id(im::goldengate::intent::ClientId(dmp_request_conf->client_id()));
    }

    // feature
    for (uint32_t idx = 0; idx < dmp_request_conf->features_size(); ++idx) {
        const DMPFeatureDesc& dmp_feature_conf = dmp_request_conf->features(idx);
        if (!dmp_feature_conf.has_type()) {
            continue;
        }
        im::goldengate::intent::DMPRequest::FeatureParam* dmp_deature_param = dmp_request->add_feature_params();
        CHECK_STAT(dmp_deature_param != NULL, -1, "dmp_deature_oaram is null");
        dmp_deature_param->set_type(im::goldengate::intent::DMPRequest::FeatureType(dmp_feature_conf.type()));
        if (dmp_feature_conf.has_max_num()) {
            dmp_deature_param->set_max_num(dmp_feature_conf.max_num());
        }
        if (dmp_feature_conf.has_need_text()) {
            dmp_deature_param->set_need_text(dmp_feature_conf.need_text());
        }
        for (uint32_t flag_idx = 0; flag_idx < dmp_feature_conf.feature_flags_size(); ++flag_idx) {
            im::goldengate::intent::DMPRequest::FeatureFlag* dmp_deature_flag = dmp_deature_param->add_feature_flags();
            CHECK_STAT(dmp_deature_flag != NULL, -1, "dmp_deature_flag is null");
            dmp_deature_flag->set_flag_name(dmp_feature_conf.feature_flags(flag_idx).flag_name());
            dmp_deature_flag->set_flag_value(dmp_feature_conf.feature_flags(flag_idx).flag_value());
            dmp_deature_flag->set_flag_type(im::goldengate::intent::DMPRequest::FeatureFlag::FlagType(
                        dmp_feature_conf.feature_flags(flag_idx).flag_type()));
        }
    }
    if (asp_req.search_id != NULL){
        dmp_request->set_search_id(asp_req.search_id);
    }
    if (asp_req.mob_cuid[0] != '\0') {
        uap::proto::interface::UserID* user_id = dmp_request->add_user_ids();
        CHECK_STAT_FATAL(user_id != NULL, -1, "user_id is null");
        user_id->set_type(uap::proto::interface::UserID::CUID);
        user_id->set_id(asp_req.mob_cuid);
    }
    if (asp_req.baidu_id[0] != '\0') {
        uap::proto::interface::UserID* user_id = dmp_request->add_user_ids();
        CHECK_STAT_FATAL(user_id != NULL, -1, "user_id is null");
        user_id->set_type(uap::proto::interface::UserID::BAIDUID);
        user_id->set_id(asp_req.baidu_id);
    }
    if (asp_req.device_id[0] != '\0') {
        uap::proto::interface::UserID* user_id = dmp_request->add_user_ids();
        CHECK_STAT_FATAL(user_id != NULL, -1, "user_id is null");
        if (MOB_OS_ID_ANDROID == asp_req.os_id) {
            user_id->set_type(uap::proto::interface::UserID::IMEI);
            user_id->set_id(asp_req.device_id);
        } else if (MOB_OS_ID_IPHONE == asp_req.os_id) {
            user_id->set_type(uap::proto::interface::UserID::IDFA);
            user_id->set_id(asp_req.device_id);
        }
    }

    //asp_req ip
    if (asp_req.user_ip == 0) {
        dmp_request->set_user_ip(asp_req.user_ipv6_str);
    } else {
        dmp_request->set_user_ip(asp_req.user_ip_str);
    }
    // dmp_request->set_other_ipv4(Big2Little32(asp_req.ipdx_ip));

    //traffic type
    if (asp_req.is_app_req) {
        dmp_request->set_traffic_type(cm::APP_TRAFFIC_TYPE);
    } else if (asp_req.is_wap_req) {
        dmp_request->set_traffic_type(cm::WAP_TRAFFIC_TYPE);
    } else {
        dmp_request->set_traffic_type(cm::INVALID_TRAFFIC_TYPE);
    }

    {
        //query
        dmp_request->set_title(asp_req.original_query);
        //url
        dmp_request->set_url(asp_req.ui_url);
        if (g_switches_on(add_new_intent)) {
            //appsid
            if (asp_req.src_num < 1) {
                CWARNING_LOG("bes src_num is invalid");
            } else {
                dmp_request->set_app_id(asp_req.chargelog[0].app_sid);
                CDEBUG_LOG("set intent request app_sid:%s", asp_req.chargelog[0].app_sid);
            }
        }
    }
    // ovlexp_info
    control_header::ovlexp_t * ovlexp_info = TD(q_ctx).ovlexp_info;
    if (ovlexp_info != NULL) {
        for (uint32_t i = 0; i < ovlexp_info->exp_ids_size(); ++i) {
            dmp_request->add_exp_ids(ovlexp_info->exp_ids(i));
        }
        CDEBUG_LOG("set intentservice request exp_ids_size[%lu]", ovlexp_info->exp_ids_size());
    }
    if (g_switches_on(add_new_intent) && !asp_req.is_no_kaiwu_req) {
        char passport[64] = {'\0'};
        if (asp_req.passport_user_id_ums != 0) {
            snprintf(passport, sizeof(passport), "%lu", asp_req.passport_user_id_ums);
            uap::proto::interface::UserID* user_id = dmp_request->add_user_ids();
            CHECK_STAT_FATAL(user_id != NULL, -1, "user_id is null");
            user_id->set_type(uap::proto::interface::UserID::BAIDU_PASSPORT);
            user_id->set_id(passport);
            CDEBUG_LOG("set intent request ums passport:%lu", asp_req.passport_user_id_ums);
        } else if (asp_req.passport_user_id != 0) {
            snprintf(passport, sizeof(passport), "%lu", asp_req.passport_user_id);
            uap::proto::interface::UserID* user_id = dmp_request->add_user_ids();
            CHECK_STAT_FATAL(user_id != NULL, -1, "user_id is null");
            user_id->set_type(uap::proto::interface::UserID::BAIDU_PASSPORT);
            user_id->set_id(passport);
            CDEBUG_LOG("set intent request passport:%lu", asp_req.passport_user_id);
        }
        if (asp_req.oaid[0] != '\0') {
            uap::proto::interface::UserID* user_id = dmp_request->add_user_ids();
            CHECK_STAT_FATAL(user_id != NULL, -1, "user_id is null");
            user_id->set_type(uap::proto::interface::UserID::OAID);
            user_id->set_id(asp_req.oaid);
            CDEBUG_LOG("intent_request set oaid[%s]", asp_req.oaid);
        }
        //set os
        cm::Mobile* device_info = dmp_request->mutable_device_info();
        if (device_info != NULL){
            if (asp_req.os_id <= cm::Mobile::MAX_OS) {
                device_info->set_platform(cm::Mobile::OS(asp_req.os_id));
            } else {
                device_info->set_platform(cm::Mobile::UNKNOWN_OS);
                CDEBUG_LOG("erro os id[%d]", asp_req.os_id);
            }
        }
        cm::Geo* user_geo_info = dmp_request->mutable_user_geo_info();
        if (user_geo_info != NULL) {
            user_geo_info->set_citycode(asp_req.region_idx[1]);
            CDEBUG_LOG("set kaiwu request citycode:[%d]", asp_req.region_idx[1]);
            cm::Geo_Coordinate* coordinate = user_geo_info->add_user_coordinate();
            coordinate->set_standard(asp_req.coordinate_type);
            coordinate->set_longitude(asp_req.shoubai_longitude);
            coordinate->set_latitude(asp_req.shoubai_latitude);
        }
        if (g_switches_on(kaiwu_req_add_cmatch)) {
            for (int idx = 0; idx < asp_req.src_num; ++idx) {
                if (idx < MAX_SRC_NUM) {
                    dmp_request->add_cmatch(asp_req.cmatch[idx]);
                    CDEBUG_LOG("add cmatch[%d] into intent_request", asp_req.cmatch[idx]);
                } else {
                    CDEBUG_LOG("idx[%d] is not less than MAX_SRC_NUM[%d]", idx, MAX_SRC_NUM);
                }
            }
        }
    }
    return 0;
}

int IntentServiceProcessModule::make_intentservice_resquest(im::remix::QueryContext* q_ctx,
        im::goldengate::intent::IntentAllRequest* intentservice_request) {
    CHECK_WARNING_RETURN(q_ctx != NULL && nullptr != intentservice_request);
    IntentServiceProcessQueryCtx* curr_ctx = get_self_context(q_ctx);
    ThreadData& td = TD(q_ctx);
    CHECK_WARNING_RETURN(curr_ctx != NULL);
    aspreq_data_t& asp_req = td.aspreq_data;
    uint32_t src_id = asp_req.src_id[0];
    const SrcInfoDesc* src_info = PD()->get_src_info_conf(src_id);
    CHECK_STAT(src_info != NULL, -1, "src_info is null");
    if (0 != src_info->src_params().enable_intent_fetch()) {
        // intent 去配置化 & 读预取逻辑
        // https://console.cloud.baidu-int.com/devops/icode/repos/baidu/im-goldengate/intentservice-interface/blob/stable/proto/intent_service.proto
        intentservice_request->set_is_fetch(true);
        if (0 <= asp_req.mri_trace_tag && asp_req.mri_trace_tag <= std::numeric_limits<uint32_t>::max()) {
            intentservice_request->set_mri_trace_tag(static_cast<uint32_t>(asp_req.mri_trace_tag));
            CDEBUG_LOG("set intentservice mri_trace_tag[%ld]", td.aspreq_data.mri_trace_tag);
        }

        if (0 != fill_flow_info_new(q_ctx, intentservice_request->mutable_flow_info())) {
            CWARNING_LOG("fill flow_info failed");
        }

        if (0 != fill_location_request(q_ctx, intentservice_request->mutable_location_request())) {
            CWARNING_LOG("fill location_request failed");
        }

        // fill intentservice_request before this line
        CDEBUG_LOG("fill intentservice_request[%s]", intentservice_request->ShortDebugString().c_str());
        return 0;
    }

    if (g_switches_on(uas_to_intent)) {
        if (curr_ctx->_ignore_uas == false) {
            UasProcessModule* uas_module = GET_MODULE(UasProcessModule);
            baidu::uas::service::UasRequest* uas_request = intentservice_request->mutable_uas_request();
            if (uas_module == NULL || uas_request == NULL || uas_module->make_uas_request(q_ctx, uas_request) < 0) {
                CWARNING_LOG("make_uas_request failed");
                intentservice_request->clear_uas_request();
                curr_ctx->_ignore_uas = true;
            }
            CDEBUG_LOG("intent make uas request");
        }
    }

    // flow_info
    if (g_switches_on(enable_unified_flow_info_and_idm_request)) {
        if (fill_flow_info(q_ctx, intentservice_request) != 0) {
            CWARNING_LOG("fill flow_info failed when enable_unified_flow_info_and_idm_request");
        }

        if (fill_idm_request(q_ctx, intentservice_request) != 0) {
            CWARNING_LOG("fill idm request failed");
        }
    } else {
        im::goldengate::intent::FlowInfo* flow_info = intentservice_request->mutable_flow_info();
        if (!flow_info) {
            return -1;
        }
        if (asp_req.user_ip == 0) {
            flow_info->set_ipv6(asp_req.user_ipv6_str);
        } else {
            flow_info->set_ip(Big2Little32(asp_req.user_ip));
        }
        if (g_switches_on(enable_ipdx_support_other_pidcid)) {
            CDEBUG_LOG("set ip hit witches");
            if(asp_req.ipdx_ip != 0){
                CDEBUG_LOG("set ip hit witches set ip==[%d]", asp_req.ipdx_ip);
                flow_info->set_other_ipv4(Big2Little32(asp_req.ipdx_ip));
            }
        }
        switch (src_info->flow_type()) {
            case FLOW_TYPE_APP:
               flow_info->add_flow_type(im::goldengate::intent::APP);
               break;
            case FLOW_TYPE_WAP:
               flow_info->add_flow_type(im::goldengate::intent::WAP);
               break;
        }
        if (asp_req.mob_cuid[0] != '\0') {
            im::goldengate::intent::idm::UserId* user_id = flow_info->add_user_ids();
            CHECK_STAT_FATAL(user_id != NULL, -1, "user_id is null");
            user_id->set_type(im::goldengate::intent::idm::CUID);
            user_id->set_id(asp_req.mob_cuid);
        }
        if (asp_req.baidu_id[0] != '\0') {
            im::goldengate::intent::idm::UserId* user_id = flow_info->add_user_ids();
            CHECK_STAT_FATAL(user_id != NULL, -1, "user_id is null");
            user_id->set_type(im::goldengate::intent::idm::BAIDUID);
            user_id->set_id(asp_req.baidu_id);
        }
        if (asp_req.device_id[0] != '\0') {
            im::goldengate::intent::idm::UserId* user_id = flow_info->add_user_ids();
            CHECK_STAT_FATAL(user_id != NULL, -1, "user_id is null");
            if (MOB_OS_ID_ANDROID == asp_req.os_id) {
                user_id->set_type(im::goldengate::intent::idm::IMEI);
                user_id->set_id(asp_req.device_id);
            } else if (MOB_OS_ID_IPHONE == asp_req.os_id) {
                user_id->set_type(im::goldengate::intent::idm::IDFA);
                user_id->set_id(asp_req.device_id);
            }
        }
        // 厂商流量请求意图中台升级预取功能，需要填充adx下发原始sid
        if (g_switches_on(enable_as_req_intent_upgrade)) {
            const std::string& as_req_intent_upgrade_srcids = PD()->global_params_conf->as_req_intent_upgrade_srcids();
            if (is_src_in_config(as_req_intent_upgrade_srcids, src_id) && asp_req.adx_trans_req.has_search_id()) {
                uint64_t adx_sid;
                adx_sid = std::strtoul(asp_req.adx_trans_req.search_id().c_str(), NULL, 16);
                flow_info->set_search_id(adx_sid);
                CDEBUG_LOG("src_id[%u] in as_req_intent_upgrade_srcids sid16=[%s] sid=[%lu]", src_id, asp_req.adx_trans_req.search_id().c_str(), adx_sid);
            } else {
                CDEBUG_LOG("src_id[%u] not in as_req_intent_upgrade_srcids", src_id);
                flow_info->set_search_id(asp_req.qid_64);
            }
        } else {
            flow_info->set_search_id(asp_req.qid_64);
        }
        
        for (int index = 0; index < asp_req.src_num && index < MAX_SRC_NUM; ++index) {
            flow_info->add_srcids(asp_req.src_id[index]);
        }
        CDEBUG_LOG("flow_info[%s]", flow_info->DebugString().c_str());
    }


    if (g_switches_on(add_huichuan_pvinfo)) {
        {
            // 通过sa-intent预取请求，获取UAS
            if (g_switches_on(uas_by_intent)) {
                fill_intent_uas_info(q_ctx, asp_req, intentservice_request);
            }
        }
        CDEBUG_LOG("new fill pv_info[%u]", intentservice_request->mutable_flow_info()->pv_info());
    } else {
        if (g_switches_on(uas_by_intent)) {
            fill_intent_uas_info(q_ctx, asp_req, intentservice_request);
        }
    }

    if (g_switches_on(agile_feedback_control)) {
        CDEBUG_LOG("agile card request set client id");
        im::goldengate::intent::FlowInfo* flow_info = intentservice_request->mutable_flow_info();
        check_set_agile_card_client_id(*flow_info);
    }


    if (g_switches_on(elastic_framework) && td.elastic_manager.elastic_id()
            && td.elastic_manager.get_intent_level()) {
        im::goldengate::intent::FlowInfo* flow_info = intentservice_request->mutable_flow_info();
        CHECK_STAT(flow_info != NULL, -1, "flow_info is null");
        flow_info->set_level_info(td.elastic_manager.get_intent_level());
        CDEBUG_LOG("set intent level_info[%u]", flow_info->level_info());
    }

    if (FLAGS_besas_trochi_framework && g_switches_on(trochi_framework)
            && td.trochi_index_conf && td.trochi_index_conf->downstream_param().intent_level()) {

        im::goldengate::intent::FlowInfo* flow_info = intentservice_request->mutable_flow_info();
        CHECK_STAT(flow_info != NULL, -1, "flow_info is null");
        flow_info->set_level_info(td.trochi_index_conf->downstream_param().intent_level());
        CDEBUG_LOG("set intent level_info[%u]", flow_info->level_info());
    }

    if (g_switches_on(intent_set_level_with_tmo_switch)) { //按照实际tmo调整levelinfo
        im::gst::GSHandler *handler = curr_ctx->_rpc_channel->get_handler();
        CHECK_FATAL_RETURN_REMIX(handler != NULL);
        uint32_t revert_tmo_us = (uint32_t)handler->get_read_tmo_ms() * 1000;
        uint32_t intent_levelinfo_tmo_split0_us = PD()->global_params_conf->intent_levelinfo_tmo_split0_us();

        im::goldengate::intent::FlowInfo *flow_info = intentservice_request->mutable_flow_info();
        CHECK_STAT(flow_info != NULL, -1, "flow_info is null");
        //将tmo时间线分为两段，前半部分levelinfo=2,后半部分levelinfo=0
        if (revert_tmo_us < intent_levelinfo_tmo_split0_us) {
            flow_info->set_level_info(INTENT_LEVEL_IGNORE_IDM_UAS_REWRITE);
        } else if (revert_tmo_us >= intent_levelinfo_tmo_split0_us) {
            flow_info->set_level_info(INTENT_LEVEL_NORMAL);
        }
        CDEBUG_LOG("[kpi_opt] set intent level_info with tmo, levelinfo:[%u], real_tmo:[%u], split0:[%u]", flow_info->level_info(), revert_tmo_us, intent_levelinfo_tmo_split0_us);
    } else if (hit_intent_prefetch_kpi_opt(q_ctx)) { //厂商预取流量意图uas数据上移SA，通过level_info=2识别
        im::goldengate::intent::FlowInfo *flow_info = intentservice_request->mutable_flow_info();
        CHECK_STAT(flow_info != NULL, -1, "flow_info is null");
        flow_info->set_level_info(INTENT_LEVEL_IGNORE_IDM_UAS_REWRITE);
        CDEBUG_LOG("[kpi_opt] set intent level_info[%u]", INTENT_LEVEL_IGNORE_IDM_UAS_REWRITE);
    }

    // 厂商流量请求意图中台升级预取功能，需要填充is_fetch标志
    if (g_switches_on(enable_as_req_intent_upgrade)) {
        const std::string& as_req_intent_upgrade_srcids = PD()->global_params_conf->as_req_intent_upgrade_srcids();
        if (is_src_in_config(as_req_intent_upgrade_srcids, src_id)) {
            CDEBUG_LOG("src_id[%u] in as_req_intent_upgrade_srcids, is_fetch=true", src_id);
            intentservice_request->set_is_fetch(true);
        } else {
            CDEBUG_LOG("src_id[%u] not in as_req_intent_upgrade_srcids, is_fetch=false", src_id);
            intentservice_request->set_is_fetch(false);
        }
    } else {
        intentservice_request->set_is_fetch(false);
    }
    
    if (g_switches_on(intentservice_entity) && make_entity_request(q_ctx, intentservice_request) != 0) {
        CWARNING_LOG("make entity request failed");
    }

    if (g_switches_on(enable_video_agg_session_feas) && make_video_session_request(q_ctx, intentservice_request) != 0) {
        CWARNING_LOG("make video session request failed");
    }

    if (make_invest_will_request(q_ctx, intentservice_request) != 0) {
        CWARNING_LOG("make user profile invest will failed");
    }

    if (make_behavior_request(q_ctx, intentservice_request) != 0) {
        CWARNING_LOG("make behavior request failed");
    }
    
    if (make_ad_jianfang_behavior_request(q_ctx, intentservice_request) != 0) {
        CWARNING_LOG("make jianfang request failed");
    }

    if (curr_ctx->_ignore_dmp == false && make_dmp_request(q_ctx, intentservice_request) < 0) {
        CWARNING_LOG("make_dmp_request failed");
        return -1;
    }

    if (g_switches_on(enable_uc2intentserivce) && curr_ctx->_ignore_intent4uc == false) {
        uc2intentservice(q_ctx, intentservice_request);
    }

    if ((g_switches_on(enable_bes_roiq_short_click_cv_session) || g_switches_on(enable_bes_deep_cv_session) || g_switches_on(enable_bes_eshow_click_session)) 
            && make_bes_user_profile_request(q_ctx, intentservice_request) != 0) {
        CWARNING_LOG("make behavior request failed");
    }

    // intentservice请求构造散落在各种策略逻辑里，在此统一简化请求包，进行字段去重等处理
    clean_intentservice_request(q_ctx, intentservice_request);

    curr_ctx->_intentservice_request = intentservice_request;

    CDEBUG_LOG("intentservice_request[%s]", intentservice_request->ShortDebugString().c_str());
    return 0;
}

void IntentServiceProcessModule::clean_intentservice_request(
        im::remix::QueryContext * /*q_ctx*/,
        im::goldengate::intent::IntentAllRequest *req) {
    auto *idm_types = req->mutable_idm_request()->mutable_idm_mapping_types();

    std::unordered_set<int> uids(idm_types->begin(), idm_types->end());

    idm_types->Clear();
    for(auto uid : uids) {
        idm_types->Add(uid);
    }
}

int IntentServiceProcessModule::parse_entity_response(im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    IntentServiceProcessQueryCtx* curr_ctx = get_self_context(q_ctx);
    CHECK_WARNING_RETURN(curr_ctx != NULL);
    im::goldengate::intent::IntentAllResponse* intentservice_response = curr_ctx->_intentservice_response;
    CHECK_WARNING_RETURN(intentservice_response != NULL);
 
    ThreadData& td = TD(q_ctx);

    // feed流量
    // 1. ums, move to ums module
    // 2. ad-click
    for (const auto& entity : 
            intentservice_response->intent_response().feed_ad_clk_entity_list()) {
        UserIntentionItem item;
        make_user_intention_item(entity, item);
        td.user_intention_ad_list.emplace_back(item);
    }
    std::sort(td.user_intention_ad_list.begin(), td.user_intention_ad_list.end());

    // 3. cuid-query & query-query
    for (const auto& entity : 
        intentservice_response->intent_response().search_query_entity_list()) {
        UserIntentionItem item;
        make_user_intention_item(entity, item);
        td.user_intention_query_list.emplace_back(item);
    }
    std::sort(td.user_intention_query_list.begin(), td.user_intention_query_list.end());

    // 4. merge, depend intentservice/ums valid

    CDEBUG_LOG("parse_entity_response");

    return 0;
}

int IntentServiceProcessModule::parse_invest_will_response(im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    IntentServiceProcessQueryCtx* curr_ctx = get_self_context(q_ctx);
    CHECK_WARNING_RETURN(curr_ctx != NULL);
    im::goldengate::intent::IntentAllResponse* intentservice_response = curr_ctx->_intentservice_response;
    CHECK_WARNING_RETURN(intentservice_response != NULL);
 
    ThreadData& td = TD(q_ctx);

    if (intentservice_response->has_user_profile_response() &&
            intentservice_response->user_profile_response().has_basic_profile()) {
        const im::goldengate::intent::BasicProfile& basic_profile_response = intentservice_response->user_profile_response().basic_profile();
        CDEBUG_LOG("intent start to get invest will info");

        if (basic_profile_response.has_invest_will()) {
            td._invest_will = basic_profile_response.invest_will();
            CDEBUG_LOG("get invest_will [%lu]", td._invest_will);
        }
    }

    CDEBUG_LOG("parse_invest_will_response");

    return 0;
}

int IntentServiceProcessModule::parse_bes_user_profile_response(im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    IntentServiceProcessQueryCtx* curr_ctx = get_self_context(q_ctx);
    CHECK_WARNING_RETURN(curr_ctx != NULL);
    im::goldengate::intent::IntentAllResponse* intentservice_response = curr_ctx->_intentservice_response;
    CHECK_WARNING_RETURN(intentservice_response != NULL);
 
    ThreadData& td = TD(q_ctx);

    if (intentservice_response->has_user_profile_response() &&
            intentservice_response->user_profile_response().has_bes_clk_cvt_profile()) {
        const im::goldengate::intent::BesClickConversionProfile& bes_clk_cvt_profile_response = 
            intentservice_response->user_profile_response().bes_clk_cvt_profile();
        CDEBUG_LOG("intent start to get user_profile_response");
 
        if (bes_clk_cvt_profile_response.has_userid_timegap_profile_week()) {
            td.bes_userid_timegap_clk_conv_profile_week = bes_clk_cvt_profile_response.userid_timegap_profile_week();
            CDEBUG_LOG("get bes_userid_timegap_clk_conv_profile_week [%s]", td.bes_userid_timegap_clk_conv_profile_week.c_str());
        }
        if (bes_clk_cvt_profile_response.has_planid_timegap_profile_week()) {
            td.bes_planid_timegap_clk_conv_profile_week = bes_clk_cvt_profile_response.planid_timegap_profile_week();
            CDEBUG_LOG("get bes_planid_timegap_clk_conv_profile_week [%s]", td.bes_planid_timegap_clk_conv_profile_week.c_str());
        }
        if (bes_clk_cvt_profile_response.has_unitid_timegap_profile_week()) {
            td.bes_unitid_timegap_clk_conv_profile_week = bes_clk_cvt_profile_response.unitid_timegap_profile_week();
            CDEBUG_LOG("get bes_unitid_timegap_clk_conv_profile_week [%s]", td.bes_unitid_timegap_clk_conv_profile_week.c_str());
        }
        if (bes_clk_cvt_profile_response.has_ideaid_timegap_profile_week()) {
            td.bes_ideaid_timegap_clk_conv_profile_week = bes_clk_cvt_profile_response.ideaid_timegap_profile_week();
            CDEBUG_LOG("get bes_ideaid_timegap_clk_conv_profile_week [%s]", td.bes_ideaid_timegap_clk_conv_profile_week.c_str());
        }
        if (bes_clk_cvt_profile_response.has_mtid_timegap_profile_week()) {
            td.bes_mtid_timegap_clk_conv_profile_week = bes_clk_cvt_profile_response.mtid_timegap_profile_week();
            CDEBUG_LOG("get bes_mtid_timegap_clk_conv_profile_week [%s]", td.bes_mtid_timegap_clk_conv_profile_week.c_str());
        }
        if (bes_clk_cvt_profile_response.has_brand_timegap_profile_week()) {
            td.bes_brand_timegap_clk_conv_profile_week = bes_clk_cvt_profile_response.brand_timegap_profile_week();
            CDEBUG_LOG("get bes_brand_timegap_clk_conv_profile_week [%s]", td.bes_brand_timegap_clk_conv_profile_week.c_str());
        }
        if (bes_clk_cvt_profile_response.has_subject_timegap_profile_week()) {
            td.bes_subject_timegap_clk_conv_profile_week = bes_clk_cvt_profile_response.subject_timegap_profile_week();
            CDEBUG_LOG("get bes_subject_timegap_clk_conv_profile_week [%s]", td.bes_subject_timegap_clk_conv_profile_week.c_str());
        }
        if (bes_clk_cvt_profile_response.has_megtrade_timegap_profile_week()) {
            td.bes_megtrade_timegap_clk_conv_profile_week = bes_clk_cvt_profile_response.megtrade_timegap_profile_week();
            CDEBUG_LOG("get bes_megtrade_timegap_clk_conv_profile_week[%s]", td.bes_megtrade_timegap_clk_conv_profile_week.c_str());
        }
        if (bes_clk_cvt_profile_response.has_cmatch_rank_timegap_profile_week()) {
            td.bes_cmatch_rank_timegap_clk_conv_profile_week = bes_clk_cvt_profile_response.cmatch_rank_timegap_profile_week();
            CDEBUG_LOG("get bes_cmatch_rank_timegap_clk_conv_profile_week [%s]", td.bes_cmatch_rank_timegap_clk_conv_profile_week.c_str());
        }
        if (bes_clk_cvt_profile_response.has_tu_timegap_profile_week()) {
            td.bes_tu_timegap_clk_conv_profile_week = bes_clk_cvt_profile_response.tu_timegap_profile_week();
            CDEBUG_LOG("get bes_tu_timegap_clk_conv_profile_week [%s]", td.bes_tu_timegap_clk_conv_profile_week.c_str());
        }
        if (bes_clk_cvt_profile_response.has_transtype_timegap_profile_week()) {
            td.bes_transtype_timegap_clk_conv_profile_week = bes_clk_cvt_profile_response.transtype_timegap_profile_week();
            CDEBUG_LOG("get bes_transtype_timegap_clk_conv_profile_week [%s]", td.bes_transtype_timegap_clk_conv_profile_week.c_str());
        }
        if (bes_clk_cvt_profile_response.has_deviceidpv_timegap_profile_week()) {
            td.bes_deviceidpv_timegap_clk_conv_profile_week = bes_clk_cvt_profile_response.deviceidpv_timegap_profile_week();
            CDEBUG_LOG("get bes_deviceidpv_timegap_clk_conv_profile_week [%s]", td.bes_deviceidpv_timegap_clk_conv_profile_week.c_str());
        }
    }

    if (intentservice_response->has_user_profile_response() &&
            intentservice_response->user_profile_response().has_bes_clk_deepcvt_session()) {
        const im::goldengate::intent::BesClickDeepConversionSession& bes_clk_deepcvt_session_response = 
            intentservice_response->user_profile_response().bes_clk_deepcvt_session();
        CDEBUG_LOG("intent start to get user_bes_deep_session_response");
 
        if (bes_clk_deepcvt_session_response.has_subject_deep_session()) {
            td.bes_subject_deep_session = bes_clk_deepcvt_session_response.subject_deep_session();
            CDEBUG_LOG("get bes_subject_deep_session [%s]", td.bes_subject_deep_session.c_str());
        }

        if (bes_clk_deepcvt_session_response.has_brand_deep_session()) {
            td.bes_brand_deep_session = bes_clk_deepcvt_session_response.brand_deep_session();
            CDEBUG_LOG("get bes_brand_deep_session [%s]", td.bes_brand_deep_session.c_str());
        }

        if (bes_clk_deepcvt_session_response.has_userid_deep_session()) {
            td.bes_userid_deep_session = bes_clk_deepcvt_session_response.userid_deep_session();
            CDEBUG_LOG("get bes_userid_deep_session [%s]", td.bes_userid_deep_session.c_str());
        }

        if (bes_clk_deepcvt_session_response.has_unitid_deep_session()) {
            td.bes_unitid_deep_session = bes_clk_deepcvt_session_response.unitid_deep_session();
            CDEBUG_LOG("get bes_unitid_deep_session [%s]", td.bes_unitid_deep_session.c_str());
        }

        if (bes_clk_deepcvt_session_response.has_ideaid_deep_session()) {
            td.bes_ideaid_deep_session = bes_clk_deepcvt_session_response.ideaid_deep_session();
            CDEBUG_LOG("get bes_ideaid_deep_session [%s]", td.bes_ideaid_deep_session.c_str());
        }

        if (bes_clk_deepcvt_session_response.has_feed_ori_mtid_deep_session()) {
            td.bes_feed_ori_mtid_deep_session = bes_clk_deepcvt_session_response.feed_ori_mtid_deep_session();
            CDEBUG_LOG("get bes_feed_ori_mtid_deep_session [%s]", td.bes_feed_ori_mtid_deep_session.c_str());
        }

        if (bes_clk_deepcvt_session_response.has_transtype_deep_session()) {
            td.bes_transtype_deep_session = bes_clk_deepcvt_session_response.transtype_deep_session();
            CDEBUG_LOG("get bes_transtype_deep_session [%s]", td.bes_transtype_deep_session.c_str());
        }

        if (bes_clk_deepcvt_session_response.has_cmatch_deep_session()) {
            td.bes_cmatch_deep_session = bes_clk_deepcvt_session_response.cmatch_deep_session();
            CDEBUG_LOG("get bes_cmatch_deep_session [%s]", td.bes_cmatch_deep_session.c_str());
        }

        if (bes_clk_deepcvt_session_response.has_charge_name_deep_session()) {
            td.bes_charge_name_deep_session = bes_clk_deepcvt_session_response.charge_name_deep_session();
            CDEBUG_LOG("get bes_charge_name_deep_session [%s]", td.bes_charge_name_deep_session.c_str());
        }

        if (bes_clk_deepcvt_session_response.has_app_sid_deep_session()) {
            td.bes_app_sid_deep_session = bes_clk_deepcvt_session_response.app_sid_deep_session();
            CDEBUG_LOG("get bes_app_sid_deep_session [%s]", td.bes_app_sid_deep_session.c_str());
        }

        if (bes_clk_deepcvt_session_response.has_tu_deep_session()) {
            td.bes_tu_deep_session = bes_clk_deepcvt_session_response.tu_deep_session();
            CDEBUG_LOG("get bes_tu_deep_session [%s]", td.bes_tu_deep_session.c_str());
        }

        if (bes_clk_deepcvt_session_response.has_media_category_deep_session()) {
            td.bes_media_category_deep_session = bes_clk_deepcvt_session_response.media_category_deep_session();
            CDEBUG_LOG("get bes_media_category_deep_session [%s]", td.bes_media_category_deep_session.c_str());
        }

        if (bes_clk_deepcvt_session_response.has_wnettype_deep_session()) {
            td.bes_wnettype_deep_session = bes_clk_deepcvt_session_response.wnettype_deep_session();
            CDEBUG_LOG("get bes_wnettype_deep_session [%s]", td.bes_wnettype_deep_session.c_str());
        }

        if (bes_clk_deepcvt_session_response.has_ad_app_id_deep_session()) {
            td.bes_ad_app_id_deep_session = bes_clk_deepcvt_session_response.ad_app_id_deep_session();
            CDEBUG_LOG("get bes_ad_app_id_deep_session [%s]", td.bes_ad_app_id_deep_session.c_str());
        }

    }

    if (intentservice_response->has_user_profile_response() &&
            intentservice_response->user_profile_response().has_bes_eshow_click_session_48hour()) {
        const im::goldengate::intent::Bes48HourEshowClickSession& bes_eshow_click_session_48hour_response = 
            intentservice_response->user_profile_response().bes_eshow_click_session_48hour();
        CDEBUG_LOG("intent start to get user_bes_eshow_click_session_48hour_response");
 
        if (bes_eshow_click_session_48hour_response.has_cmatch_eshow_click_session_48hour()) {
            td.bes_cmatch_eshow_click_session_48hour = bes_eshow_click_session_48hour_response.cmatch_eshow_click_session_48hour();
            CDEBUG_LOG("get bes_cmatch_eshow_click_session_48hour [%s]", td.bes_cmatch_eshow_click_session_48hour.c_str());
        }

        if (bes_eshow_click_session_48hour_response.has_userid_eshow_click_session_48hour()) {
            td.bes_userid_eshow_click_session_48hour = bes_eshow_click_session_48hour_response.userid_eshow_click_session_48hour();
            CDEBUG_LOG("get bes_userid_eshow_click_session_48hour [%s]", td.bes_userid_eshow_click_session_48hour.c_str());
        }

        if (bes_eshow_click_session_48hour_response.has_ideaid_eshow_click_session_48hour()) {
            td.bes_ideaid_eshow_click_session_48hour = bes_eshow_click_session_48hour_response.ideaid_eshow_click_session_48hour();
            CDEBUG_LOG("get bes_ideaid_eshow_click_session_48hour [%s]", td.bes_ideaid_eshow_click_session_48hour.c_str());
        }

        if (bes_eshow_click_session_48hour_response.has_rank_eshow_click_session_48hour()) {
            td.bes_rank_eshow_click_session_48hour = bes_eshow_click_session_48hour_response.rank_eshow_click_session_48hour();
            CDEBUG_LOG("get bes_rank_eshow_click_session_48hour [%s]", td.bes_rank_eshow_click_session_48hour.c_str());
        }

        if (bes_eshow_click_session_48hour_response.has_query_eshow_click_session_48hour()) {
            td.bes_query_eshow_click_session_48hour = bes_eshow_click_session_48hour_response.query_eshow_click_session_48hour();
            CDEBUG_LOG("get bes_query_eshow_click_session_48hour [%s]", td.bes_query_eshow_click_session_48hour.c_str());
        }

        if (bes_eshow_click_session_48hour_response.has_brand_eshow_click_session_48hour()) {
            td.bes_brand_eshow_click_session_48hour = bes_eshow_click_session_48hour_response.brand_eshow_click_session_48hour();
            CDEBUG_LOG("get bes_brand_eshow_click_session_48hour [%s]", td.bes_brand_eshow_click_session_48hour.c_str());
        }

        if (bes_eshow_click_session_48hour_response.has_planid_eshow_click_session_48hour()) {
            td.bes_planid_eshow_click_session_48hour = bes_eshow_click_session_48hour_response.planid_eshow_click_session_48hour();
            CDEBUG_LOG("get bes_planid_eshow_click_session_48hour [%s]", td.bes_planid_eshow_click_session_48hour.c_str());
        }

        if (bes_eshow_click_session_48hour_response.has_unitid_eshow_click_session_48hour()) {
            td.bes_unitid_eshow_click_session_48hour = bes_eshow_click_session_48hour_response.unitid_eshow_click_session_48hour();
            CDEBUG_LOG("get bes_unitid_eshow_click_session_48hour [%s]", td.bes_unitid_eshow_click_session_48hour.c_str());
        }

        if (bes_eshow_click_session_48hour_response.has_appid_eshow_click_session_48hour()) {
            td.bes_appid_eshow_click_session_48hour = bes_eshow_click_session_48hour_response.appid_eshow_click_session_48hour();
            CDEBUG_LOG("get bes_appid_eshow_click_session_48hour [%s]", td.bes_appid_eshow_click_session_48hour.c_str());
        }

        if (bes_eshow_click_session_48hour_response.has_app_sid_eshow_click_session_48hour()) {
            td.bes_app_sid_eshow_click_session_48hour = bes_eshow_click_session_48hour_response.app_sid_eshow_click_session_48hour();
            CDEBUG_LOG("get bes_app_sid_eshow_click_session_48hour [%s]", td.bes_app_sid_eshow_click_session_48hour.c_str());
        }

        if (bes_eshow_click_session_48hour_response.has_mt_id_eshow_click_session_48hour()) {
            td.bes_mt_id_eshow_click_session_48hour = bes_eshow_click_session_48hour_response.mt_id_eshow_click_session_48hour();
            CDEBUG_LOG("get bes_mt_id_eshow_click_session_48hour [%s]", td.bes_mt_id_eshow_click_session_48hour.c_str());
        }

        if (bes_eshow_click_session_48hour_response.has_bes_deviceid_pv_eshow_click_session_48hour()) {
            td.bes_deviceid_pv_eshow_click_session_48hour = bes_eshow_click_session_48hour_response.bes_deviceid_pv_eshow_click_session_48hour();
            CDEBUG_LOG("get bes_deviceid_pv_eshow_click_session_48hour [%s]", td.bes_deviceid_pv_eshow_click_session_48hour.c_str());
        }

        if (bes_eshow_click_session_48hour_response.has_video_id_eshow_click_session_48hour()) {
            td.bes_video_id_eshow_click_session_48hour = bes_eshow_click_session_48hour_response.video_id_eshow_click_session_48hour();
            CDEBUG_LOG("get bes_video_id_eshow_click_session_48hour [%s]", td.bes_video_id_eshow_click_session_48hour.c_str());
        }

        if (bes_eshow_click_session_48hour_response.has_subject_sign_eshow_click_session_48hour()) {
            td.bes_subject_sign_eshow_click_session_48hour = bes_eshow_click_session_48hour_response.subject_sign_eshow_click_session_48hour();
            CDEBUG_LOG("get bes_subject_sign_eshow_click_session_48hour [%s]", td.bes_subject_sign_eshow_click_session_48hour.c_str());
        }

        if (bes_eshow_click_session_48hour_response.has_app_trade2_eshow_click_session_48hour()) {
            td.bes_app_trade2_eshow_click_session_48hour = bes_eshow_click_session_48hour_response.app_trade2_eshow_click_session_48hour();
            CDEBUG_LOG("get bes_app_trade2_eshow_click_session_48hour [%s]", td.bes_app_trade2_eshow_click_session_48hour.c_str());
        }
    }

    if (intentservice_response->has_user_profile_response() &&
            intentservice_response->user_profile_response().has_bes_click_session_48hour()) {
        const im::goldengate::intent::Bes48HourClickSession& bes_click_session_48hour_response =
            intentservice_response->user_profile_response().bes_click_session_48hour();
        CDEBUG_LOG("intent start to get user_bes_click_session_48hour_response");

        if (bes_click_session_48hour_response.has_cmatch_click_session_48hour()) {
            td.bes_cmatch_click_session_48hour = bes_click_session_48hour_response.cmatch_click_session_48hour();
            CDEBUG_LOG("get bes_cmatch_click_session_48hour [%s]", td.bes_cmatch_click_session_48hour.c_str());
        }

        if (bes_click_session_48hour_response.has_userid_click_session_48hour()) {
            td.bes_userid_click_session_48hour = bes_click_session_48hour_response.userid_click_session_48hour();
            CDEBUG_LOG("get bes_userid_click_session_48hour [%s]", td.bes_userid_click_session_48hour.c_str());
        }

        if (bes_click_session_48hour_response.has_ideaid_click_session_48hour()) {
            td.bes_ideaid_click_session_48hour = bes_click_session_48hour_response.ideaid_click_session_48hour();
            CDEBUG_LOG("get bes_ideaid_click_session_48hour [%s]", td.bes_ideaid_click_session_48hour.c_str());
        }

        if (bes_click_session_48hour_response.has_unitid_click_session_48hour()) {
            td.bes_unitid_click_session_48hour = bes_click_session_48hour_response.unitid_click_session_48hour();
            CDEBUG_LOG("get bes_unitid_click_session_48hour [%s]", td.bes_unitid_click_session_48hour.c_str());
        }

        if (bes_click_session_48hour_response.has_appid_click_session_48hour()) {
            td.bes_appid_click_session_48hour = bes_click_session_48hour_response.appid_click_session_48hour();
            CDEBUG_LOG("get bes_appid_click_session_48hour [%s]", td.bes_appid_click_session_48hour.c_str());
        }

        if (bes_click_session_48hour_response.has_app_sid_click_session_48hour()) {
            td.bes_app_sid_click_session_48hour = bes_click_session_48hour_response.app_sid_click_session_48hour();
            CDEBUG_LOG("get bes_app_sid_click_session_48hour [%s]", td.bes_app_sid_click_session_48hour.c_str());
        }
    }
 
    CDEBUG_LOG("parse_bes_user_profile_response");
 
    return 0;
}

int IntentServiceProcessModule::parse_haokan_interaction_response(im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    IntentServiceProcessQueryCtx* curr_ctx = get_self_context(q_ctx);
    CHECK_WARNING_RETURN(curr_ctx != NULL);
    im::goldengate::intent::IntentAllResponse* intentservice_response = curr_ctx->_intentservice_response;
    CHECK_WARNING_RETURN(intentservice_response != NULL);
    ThreadData& td = TD(q_ctx);

    uint32_t src_id = td.aspreq_data.src_id[0];
    const std::string& haokan_interaction_srcids = PD()->global_params_conf->haokan_interaction_srcids();
    if (!is_src_in_config(haokan_interaction_srcids, src_id)) {
        return 0;
    }

    if (intentservice_response->has_user_profile_response() &&
            intentservice_response->user_profile_response().has_basic_profile()) {
        const im::goldengate::intent::BasicProfile& basic_profile_response = intentservice_response->user_profile_response().basic_profile();
        CDEBUG_LOG("intent start to get haokan_interaction info");
        if (basic_profile_response.has_haokan_interaction()) {
            td.haokan_interaction = basic_profile_response.haokan_interaction();
            CDEBUG_LOG("get haokan_interaction[%u]", td.haokan_interaction);
        }
    }
    CDEBUG_LOG("finish parse_haokan_interaction_response");
    return 0;
}

int IntentServiceProcessModule::get_us_interest_feature(const im::goldengate::intent::TagItem& interest_info,
    std::string& us_interest_conv_click, uint32_t start_timestamp, bool is_click) {
    float min_threshold = 0.000001;
    try{
        uint64_t interest_id = 0;
        if (convert_to_uint64(interest_info.text().c_str(), &interest_id) != 0) {
            CWARNING_LOG("get interest_id error!");
            return -1;
        }
        std::string interest_id_string = std::to_string(int(interest_id));
        uint32_t click_time = interest_info.it_tag_info().click_time();
        uint32_t show_time = interest_info.it_tag_info().show_time();
        float click =  interest_info.it_tag_info().click();
        float show = interest_info.it_tag_info().shows();
        float conv = interest_info.it_tag_info().conv();

        // concat string
        if(click_time >= start_timestamp) {
            if(is_click && click > min_threshold) {
                std::string click_string = std::to_string(int(ceil(click)));
                us_interest_conv_click += interest_id_string + ":" + click_string + "#";
            }
            if(!is_click && conv > min_threshold) {
                std::string conv_string = std::to_string(int(ceil(conv)));
                us_interest_conv_click += interest_id_string + ":" + conv_string + "#";
            }
        }
    } catch (const bsl::Exception &cre) {
        CWARNING_LOG("bsl except msg:%s", cre.what());
        CWARNING_LOG("bsl except stack:%s", cre.stack());
        return -1;
    } catch (...) {
        CWARNING_LOG("other except");
        return -1;
    }
    return 0;
}

int IntentServiceProcessModule::parse_interest_7_30_180_response(im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    IntentServiceProcessQueryCtx* curr_ctx = get_self_context(q_ctx);
    CHECK_WARNING_RETURN(curr_ctx != NULL);
    im::goldengate::intent::IntentAllResponse* intentservice_response = curr_ctx->_intentservice_response;
    CHECK_WARNING_RETURN(intentservice_response != NULL);

    ThreadData& td = TD(q_ctx);
    uint32_t cur_time = std::time(NULL);
    uint32_t time_before_7_days = cur_time - 24*60*60*7;
    uint32_t time_before_30_days = cur_time - 24*60*60*30;
    uint32_t time_before_180_days = cur_time - 24*60*60*180;

    for (const auto& interest_info :
        intentservice_response->user_tag_response().it2_tags()) {
        // start concat
        get_us_interest_feature(interest_info, td.us_interest_180days_conv, time_before_180_days, false);
        get_us_interest_feature(interest_info, td.us_interest_180days_clk, time_before_180_days ,true);
        get_us_interest_feature(interest_info, td.us_interest_30days_conv, time_before_30_days ,false);
        get_us_interest_feature(interest_info, td.us_interest_30days_clk, time_before_30_days ,true);
        get_us_interest_feature(interest_info, td.us_interest_7days_conv, time_before_7_days ,false);
        get_us_interest_feature(interest_info, td.us_interest_7days_clk, time_before_7_days, true);
    }

    us_interest_conv_click_substr(td.us_interest_180days_conv);
    us_interest_conv_click_substr(td.us_interest_180days_clk);
    us_interest_conv_click_substr(td.us_interest_30days_conv);
    us_interest_conv_click_substr(td.us_interest_30days_clk);
    us_interest_conv_click_substr(td.us_interest_7days_conv);
    us_interest_conv_click_substr(td.us_interest_7days_clk);

    CDEBUG_LOG("save us_interest_180days_conv [%s] us_interest_180days_clk [%s] us_interest_30days_conv [%s] us_interest_30days_clk [%s] us_interest_7days_conv [%s] us_interest_7days_clk[%s]",
        td.us_interest_180days_conv.c_str(),
        td.us_interest_180days_clk.c_str(),
        td.us_interest_30days_conv.c_str(),
        td.us_interest_30days_clk.c_str(),
        td.us_interest_7days_conv.c_str(),
        td.us_interest_7days_clk.c_str()
    );

    CDEBUG_LOG("parse_interest_7_30_180_response success.");
    return 0;
}

int IntentServiceProcessModule::us_interest_conv_click_substr(std::string& us_interest_conv_click) {
    if(us_interest_conv_click.size() == 0) {
        us_interest_conv_click = "-";
    }else {
        us_interest_conv_click = us_interest_conv_click.substr(0, us_interest_conv_click.size()-1);
    }
    return 0;
}

int IntentServiceProcessModule::parse_behavior_realtime_ad(im::remix::QueryContext* q_ctx, const im::goldengate::intent::BehaviorResponse& bev_res) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    ThreadData& td = TD(q_ctx);
    td._realtime_ad_list.clear();
    int src_id = td.aspreq_data.src_id[0];

    int32_t pop_eshow_sum = 0;
    int32_t pop_close_sum = 0;
    std::string pop_cmatch_list = PD()->global_params_conf->user_pop_cmatches();
    std::string pop_src_list = PD()->global_params_conf->user_pop_srcids();
    bool if_cal_pop = is_src_in_config(pop_src_list, src_id);
    if (g_switches_on(enable_user_pop_block) && if_cal_pop) {
        td._user_pop_sum.clear();
        CDEBUG_LOG("user_pop_sum parsing");
    }
    const SrcInfoDesc* src_info = PD()->get_src_info_conf(src_id);
    if (src_info == NULL) {
        // 不退出
        CWARNING_LOG("src_info is NULL");
    }

    for (const auto& ad_expose_info : bev_res.ad_expose_list()) {
        if (td._realtime_ad_cmatch_whitelist.find(ad_expose_info.cmatch()) == td._realtime_ad_cmatch_whitelist.end()) {
            CDEBUG_LOG("cmatch[%u] not found in _realtime_ad_cmatch_whitelist", ad_expose_info.cmatch());
            continue;
        }
        
        for (const auto& ad_info : ad_expose_info.advs()) {
            if (ad_info.has_unitid() && 
                    (ad_info.is_click() || ad_info.is_eplay() 
                    || ad_info.is_like() || ad_info.is_share())){
                td._realtime_ad_list.emplace_back(
                    ad_expose_info.cmatch(),
                    ad_info.unitid(),
                    ad_info.ideaid(),
                    ad_info.is_click(),
                    ad_info.is_eplay(),
                    ad_info.play_time(),
                    ad_info.video_time(),
                    ad_info.is_like(),
                    ad_info.is_share());
                CDEBUG_LOG("insert ad_info to _realtime_ad_list, cmatch[%u] ad_info[%s]", 
                    ad_expose_info.cmatch(),
                    ad_info.ShortDebugString().c_str());
            } 
        
            if (g_switches_on(enable_user_pop_block) && ad_info.has_is_pop_show() && if_cal_pop &&
                    is_src_in_config(pop_cmatch_list, ad_expose_info.cmatch())){
                if (ad_info.pop_close()) {
                    pop_eshow_sum += 1;
                    pop_close_sum += 1;
                } else if (ad_info.pop_show()) {
                    pop_eshow_sum += 1;
                }
            }
        }
    }

    CDEBUG_LOG("add realtime_ad_list_len monitor: [%u]", td._realtime_ad_list.size());
    ubmonitor::monitor_record_general_value(q_ctx, td._realtime_ad_list.size() * 1.0, "realtime_ad_list_len", "realtime_ad");
        
    if (g_switches_on(enable_user_pop_block) && if_cal_pop) {
        td._user_pop_sum.sum_pop_eshow = pop_eshow_sum;
        td._user_pop_sum.sum_pop_close = pop_close_sum;
    }

    return 0;
}


int IntentServiceProcessModule::parse_operators(im::remix::QueryContext* q_ctx, const im::goldengate::intent::UserProfileResponse & user_profile) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    ThreadData& td = TD(q_ctx);
    uint32_t final_operator = 0;
    uint32_t final_operator_last_tm = 0;
    bool is_parse_operator_id = false;


    if (td.is_parse_operator_id) {
        CDEBUG_LOG("operator_id has been parsed");
        return 0;
    }

    if (user_profile.devices().size() == 0) {
        CDEBUG_LOG("user_profile has no devices");
        return -1;
    }

    for (const auto& device_info : user_profile.devices()) {
        if (device_info.operators().size() > 0 && device_info.operators().size() == device_info.operator_last_tm().size()) {
            CDEBUG_LOG("device_info has operators and operator_last_tm");
            for (int i = 0; i < device_info.operators().size(); i++) {
                if (final_operator_last_tm <= device_info.operator_last_tm()[i] 
                                && OperatorMapper.find(device_info.operators()[i].c_str()) != OperatorMapper.end()) {
                    CDEBUG_LOG("operator %s found in OperatorMapper", device_info.operators()[i].c_str());
                    final_operator = OperatorMapper[device_info.operators()[i]];
                    is_parse_operator_id = true;
                } else {
                    CDEBUG_LOG("operator %s not found in OperatorMapper", device_info.operators()[i].c_str());
                }   
            } 
            CDEBUG_LOG("operator value is [%u]", final_operator);
        } else {
            CDEBUG_LOG("user_profile has no operator or size error");
        }
    }
    if (is_parse_operator_id) {
        td.operator_id = final_operator;
        td.is_parse_operator_id = true;
        CDEBUG_LOG("td.operator_id set [%lu]", td.operator_id);
    } else {
        CDEBUG_LOG("user_profile has no operator");
    }

    return 0;
}

int IntentServiceProcessModule::parse_bes_win_lose_info(
        im::remix::QueryContext* q_ctx, const im::goldengate::intent::BehaviorResponse& bev_res) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    ThreadData& td = TD(q_ctx);
    CHECK_WARNING_RETURN(PD() != NULL);
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    const std::string& app_sid = td.aspreq_data.chargelog[0].app_sid;
    const uint32_t win_size = bev_res.bes_win_lose().size();

    for (const auto& win_lose_info : bev_res.bes_win_lose()) {
        if (!win_lose_info.has_log_type() || win_lose_info.log_type() != 0) continue;
        // 不需要判断ec == 203
        if (!g_switches_on(enable_compet_winserver)) {
            if (!win_lose_info.has_ec() || win_lose_info.ec() != 203) continue;
        }
        if (!win_lose_info.has_win_info()) continue;
        // 过滤掉通配符
        if (g_switches_on(enable_compet_winserver)) {
            CDEBUG_LOG("win_lose_info.win_info[%s]", win_lose_info.win_info().c_str());
            if ((win_lose_info.win_info().find("${AUCTION_WININFO}") != std::string::npos) 
                || (win_lose_info.win_info().find("${ECPM}") != std::string::npos)) continue;
        }
        // 过滤掉竞败app_id和本次pv的app_id不同的
        if (g_switches_on(enable_compet_winserver_appsid)) {
            if(!win_lose_info.has_app_id() || win_lose_info.app_id() != app_sid) continue;
            CDEBUG_LOG("after filter, win_lose_info.app_id[%s], app_sid[%s]", win_lose_info.app_id().c_str(), app_sid.c_str());
        }

        std::string win_app_sid = "-";
        std::string wins_s = "-";
        std::string win_wnid = "-";
        std::string win_tu = "-";
        uint32_t win_inner_dsp = 0;
        if (g_switches_on(enable_winserver_info)) {
            if (win_lose_info.has_s()) wins_s = win_lose_info.s();
            if (win_lose_info.has_wnid()) win_wnid = win_lose_info.wnid();
            if (win_lose_info.has_app_id()) win_app_sid = win_lose_info.app_id();
            if (win_lose_info.has_ad_block_id()) win_tu = win_lose_info.ad_block_id();
            if (win_lose_info.has_buyer_id()) win_inner_dsp = win_lose_info.buyer_id();
        }

        aspreq_data.compet_cnt += 1;

        std::vector<std::string> win_info_list;
        if (g_switches_on(enable_compet_winserver)) {
            char decode_win_info[win_lose_info.win_info().length() + 1];
            snprintf(decode_win_info, win_lose_info.win_info().length() + 1,
                    "%s", win_lose_info.win_info().c_str());
            if (!cm_utility::url_decode(decode_win_info, win_lose_info.win_info().length() + 1)) {
                CDEBUG_LOG("decode win_lose_info.win_info() failed [win_lose_info.win_info():%s]", win_lose_info.win_info().c_str());
                return -1;
            }
            
            CDEBUG_LOG("decode decode_win_info:%s", decode_win_info);
            if (string_split(win_info_list, decode_win_info, '#') == 0) {
                if (win_info_list.size() < 1) {
                    CDEBUG_LOG("bes_win_info[%s] not right for winlose with log_type[%u] ec[%u].",
                            decode_win_info, win_lose_info.log_type(), win_lose_info.ec());
                    continue;
                }
                double tmp_compet_ecpm = 0.0;
                double tmp_compet_dsp = 0.0;
                if ((0 > convert_to_double(win_info_list[0].c_str(), &tmp_compet_ecpm))) {
                    CDEBUG_LOG("bes_win_info item_0[%s] not number",
                            win_info_list[0].c_str());
                    continue;
                }
                aspreq_data.compet_ecpm = static_cast<uint64_t>(tmp_compet_ecpm);
                aspreq_data.compet_log = 1;
                CDEBUG_LOG("bes_win_info[%s] set compet_ecpm[%lu] compet_dsp[%u] compet_log[%u] "
                        "for winlose with log_type[%u] ec[%u].",
                        win_lose_info.win_info().c_str(), aspreq_data.compet_ecpm,
                        aspreq_data.compet_dsp, aspreq_data.compet_log,
                        win_lose_info.log_type(), win_lose_info.ec());

                if (win_info_list.size() > 1) {
                    if(win_lose_info.win_info().find("${ADN}") != std::string::npos) continue;
                    if (0 > convert_to_double(win_info_list[1].c_str(), &tmp_compet_dsp)) {
                        CDEBUG_LOG("bes_win_info item_1[%s] not number",
                                win_info_list[1].c_str());
                        continue;
                    }
                        
                    aspreq_data.compet_dsp = static_cast<uint32_t>(tmp_compet_dsp);
                    CDEBUG_LOG("bes_win_info[%s] set compet_ecpm[%lu] compet_dsp[%u] compet_log[%u] "
                            "for winlose with log_type[%u] ec[%u].",
                            win_lose_info.win_info().c_str(), aspreq_data.compet_ecpm,
                            aspreq_data.compet_dsp, aspreq_data.compet_log,
                            win_lose_info.log_type(), win_lose_info.ec());
                } 

                if (g_switches_on(enable_winserver_info) && win_info_list.size() > 1) {
                    if (g_switches_on(bes_change_winlose_source_v1)){
                        td.winserver_info = std::to_string(aspreq_data.compet_cnt) + '&' + std::to_string(win_size) + '&' 
                            + wins_s + '&' + win_wnid + '&' + win_app_sid + '&' + win_tu + '&' 
                            + std::to_string(win_inner_dsp) + '&' + win_info_list[0] + '&' + win_info_list[1];

                        CDEBUG_LOG("winserver_info set win_idx[%u] win_size[%u] wins_s[%s] "
                                        "win_wnid[%s] win_app_sid[%s] win_tu[%s] " 
                                        "win_inner_dsp[%u] win_ecpm[%s] win_ourter_dsp[%s].",
                                aspreq_data.compet_log, win_size, wins_s.c_str(), 
                                win_wnid.c_str(), win_app_sid.c_str(), win_tu.c_str(), 
                                win_inner_dsp, win_info_list[0].c_str(), win_info_list[1].c_str());
                    } else {
                        td.winserver_info = std::to_string(aspreq_data.compet_cnt) + '_' + std::to_string(win_size) + '_' 
                            + wins_s + '_' + win_wnid + '_' + win_app_sid + '_' + win_tu + '_' 
                            + std::to_string(win_inner_dsp) + '_' + win_info_list[0] + '_' + win_info_list[1];

                        CDEBUG_LOG("winserver_info set win_idx[%u] win_size[%u] wins_s[%s] "
                                        "win_wnid[%s] win_app_sid[%s] win_tu[%s] " 
                                        "win_inner_dsp[%u] win_ecpm[%s] win_ourter_dsp[%s].",
                                aspreq_data.compet_log, win_size, wins_s.c_str(), 
                                win_wnid.c_str(), win_app_sid.c_str(), win_tu.c_str(), 
                                win_inner_dsp, win_info_list[0].c_str(), win_info_list[1].c_str());
                    }
                }
                break;
            }
        } else {
            if (string_split(win_info_list, win_lose_info.win_info().c_str(), '#') == 0) {
                if (win_info_list.size() < 2) {
                    CDEBUG_LOG("bes_win_info[%s] not right for winlose with log_type[%u] ec[%u].",
                            win_lose_info.win_info().c_str(), win_lose_info.log_type(), win_lose_info.ec());
                    continue;
                }
                double tmp_compet_ecpm = 0.0;
                double tmp_compet_dsp = 0.0;
                if ((0 > convert_to_double(win_info_list[0].c_str(), &tmp_compet_ecpm))
                        || (0 > convert_to_double(win_info_list[1].c_str(), &tmp_compet_dsp))) {
                    CDEBUG_LOG("bes_win_info item_0[%s] item_1[%s] not number",
                            win_info_list[0].c_str(), win_info_list[1].c_str());
                    continue;
                }

                aspreq_data.compet_ecpm = static_cast<uint64_t>(tmp_compet_ecpm);
                aspreq_data.compet_dsp = static_cast<uint32_t>(tmp_compet_dsp);
                aspreq_data.compet_log = 1;
                CDEBUG_LOG("bes_win_info[%s] set compet_ecpm[%lu] compet_dsp[%u] compet_log[%u] "
                        "for winlose with log_type[%u] ec[%u].",
                        win_lose_info.win_info().c_str(), aspreq_data.compet_ecpm,
                        aspreq_data.compet_dsp, aspreq_data.compet_log,
                        win_lose_info.log_type(), win_lose_info.ec());
                break;
            }
        }
    }

    return 0;
}

int IntentServiceProcessModule::parse_bes_appstore_search_query(im::remix::QueryContext* q_ctx, const im::goldengate::intent::BehaviorResponse& bev_res) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    ThreadData& td = TD(q_ctx);
    CHECK_WARNING_RETURN(PD() != NULL);
    // click
    uint32_t bes_appstore_search_query_limit = PD()->global_params_conf->bes_appstore_search_query_limit();

    uint64_t cur_time = td.feedas_cur_time;
    uint32_t days_of_appstore_search_query_short = PD()->global_params_conf->days_of_appstore_search_query_short();
    uint32_t days_of_appstore_search_query_long = PD()->global_params_conf->days_of_appstore_search_query_long();

    std::unordered_set<std::string> sd_query_dedup_set_1day;
    std::unordered_set<std::string> sd_query_dedup_set_7day;
    std::unordered_set<std::string> sd_query_dedup_set_30day;

    // appstore_search_query_list_short.clear();
    uint32_t time_intervals_short = 3600 * 24 * days_of_appstore_search_query_short; 
    uint32_t time_intervals_long = 3600 * 24 * days_of_appstore_search_query_long; 
    
    // query list 7 days 
    auto& appstore_search_query_list_short = td.appstore_search_query_list_short;
    auto& appstore_search_query_list_long = td.appstore_search_query_list_long;

    for (const auto& query_info : bev_res.bes_appstore_search_query_list_30day() ) {
        if (cur_time <= query_info.search_time() + time_intervals_short && appstore_search_query_list_short.size() < bes_appstore_search_query_limit) {
            appstore_search_query_list_short.emplace_back(query_info.query());
            CDEBUG_LOG("query [%s] is added into appstore_search_query_list_short, timestamp [%ld] < 7days", query_info.query().c_str(), query_info.search_time());
        } else if (cur_time <= query_info.search_time() + time_intervals_long && appstore_search_query_list_long.size() < bes_appstore_search_query_limit) {
            appstore_search_query_list_long.emplace_back(query_info.query());
            CDEBUG_LOG("query [%s] is added into appstore_search_query_list_long, search_time [%ld] < 30days", query_info.query().c_str(), query_info.search_time());
        } else {
            CDEBUG_LOG("query [%s] is not added into appstore_search_query_list, search_time [%ld] > 30days", query_info.query().c_str(), query_info.search_time());
        }
        if (g_switches_on(enable_hierarchy_store_query_30day)){
            if (cur_time <= query_info.search_time() + 3600 * 24 * 1){
                    sd_query_dedup_set_1day.insert(query_info.query());
                    CDEBUG_LOG("hierarchy_sdquery query[%s] is added in 1day", query_info.query().c_str());
                }

            if (cur_time <= query_info.search_time() + 3600 * 24 * 7 && cur_time > query_info.search_time() + 3600 * 24 * 1){
                sd_query_dedup_set_7day.insert(query_info.query());
                CDEBUG_LOG("hierarchy_sdquery query[%s] is added in 7day", query_info.query().c_str());
            }

            if (cur_time <= query_info.search_time() + 3600 * 24 * 30 && cur_time > query_info.search_time() + 3600 * 24 * 7){
                sd_query_dedup_set_30day.insert(query_info.query());
                CDEBUG_LOG("hierarchy_sdquery query[%s] is added in 30day", query_info.query().c_str());
            }
        }
    }

    CDEBUG_LOG("length of appstore_search_query_list_short [%u]", td.appstore_search_query_list_short.size());
    CDEBUG_LOG("length of appstore_search_query_list_long [%u]", td.appstore_search_query_list_long.size());

    if (g_switches_on(enable_hierarchy_store_query_30day)){

        if (sd_query_dedup_set_1day.size() > 0){
            feed::HierarchyTriggerSignals query_hierarchy_signals_item_1day;
            for (const auto& query_item : sd_query_dedup_set_1day) {
                query_hierarchy_signals_item_1day.set_signal_type("sd_query_1");
                query_hierarchy_signals_item_1day.add_signals(query_item);
            }
            td._hierarchy_trigger_signals.emplace_back(std::move(query_hierarchy_signals_item_1day));
            CDEBUG_LOG("hierarchy_trigger_signals add [%lu] 1day sd query", sd_query_dedup_set_1day.size());
        }

        if (sd_query_dedup_set_7day.size() > 0){
            feed::HierarchyTriggerSignals query_hierarchy_signals_item_7day;
            for (const auto& query_item : sd_query_dedup_set_7day) {
                query_hierarchy_signals_item_7day.set_signal_type("sd_query_7");
                query_hierarchy_signals_item_7day.add_signals(query_item);
            }
            td._hierarchy_trigger_signals.emplace_back(std::move(query_hierarchy_signals_item_7day));
            CDEBUG_LOG("hierarchy_trigger_signals add [%lu] 7day sd query", sd_query_dedup_set_7day.size());
        }

        if (sd_query_dedup_set_30day.size() > 0){
            feed::HierarchyTriggerSignals query_hierarchy_signals_item_30day;
            for (const auto& query_item : sd_query_dedup_set_30day) {
                query_hierarchy_signals_item_30day.set_signal_type("sd_query_30");
                query_hierarchy_signals_item_30day.add_signals(query_item);
            }
            td._hierarchy_trigger_signals.emplace_back(std::move(query_hierarchy_signals_item_30day));
            CDEBUG_LOG("hierarchy_trigger_signals add [%lu] 30day sd query", sd_query_dedup_set_30day.size());
        }
    }
    return 0;
} 

char TRIGGER_SIGNAL_MAP[] = "trigger_signal_map";
int IntentServiceProcessModule::parse_user_understand_xbox_signal(im::remix::QueryContext* q_ctx, const im::goldengate::intent::UserTagResponse& user_tag) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    ThreadData& td = TD(q_ctx);

    CDEBUG_LOG("length of user customize signal size [%u]", user_tag.user_understand_signals().size());
    for(const auto& hierarchy_signal : user_tag.user_understand_signals()){
        feed::HierarchyTriggerSignals xbox_hierarchy_signals_item;

        if (!hierarchy_signal.has_signal_type() || hierarchy_signal.signal_type().length() == 0 
                    || hierarchy_signal.signals_size() == 0) {
                CDEBUG_LOG("user_understand_xbox_signal check failed.");
                continue;
        }

        if (g_switches_on(buy_sell_package_fix) && td.trigger_signal_mining_type == 0) {
            uint32_t max_tag_lens = PD()->global_params_conf->trigger_signal_mining_type_quota();
            auto signal_type = hierarchy_signal.signal_type().c_str();
            for (size_t i = 0; i < hierarchy_signal.signals_size() && i < max_tag_lens; i++) {
                auto singal = hierarchy_signal.signals(i).c_str();
                auto ret = TriggerSignalMap::seek(signal_type, singal);
                if (ret != nullptr) {
                    td.trigger_signal_mining_type = ret->mining_type();
                    CDEBUG_LOG("signal_type[%s] singal[%s] -> target mining_type[%u]", 
                        signal_type, singal, td.trigger_signal_mining_type);
                    break;
                }
            }
        }

        xbox_hierarchy_signals_item.set_signal_type(hierarchy_signal.signal_type());
        xbox_hierarchy_signals_item.mutable_signals()->CopyFrom(hierarchy_signal.signals());
        td._hierarchy_trigger_signals.emplace_back(std::move(xbox_hierarchy_signals_item));

        CDEBUG_LOG("xbox user signal_type [%s], singal_value length [%lu] is insert", hierarchy_signal.signal_type().c_str(), hierarchy_signal.signals().size());
    }
    return 0;
}

int IntentServiceProcessModule::parse_bes_user_action_info(im::remix::QueryContext* q_ctx, const im::goldengate::intent::UserProfileResponse & user_profile) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    ThreadData& td = TD(q_ctx);

    int parse_succ_size = 0;
    std::vector<std::string> all_action_data_vector;
    const std::string& app_sid = td.aspreq_data.chargelog[0].app_sid;
    // app_sid, bqt, media_type...
    std::unordered_set<std::string> data_type_set{app_sid}; 
    CDEBUG_LOG("before_parse_user_action, appsid:[%s]", app_sid.c_str());

    // prefech high priority
    if (td.bes_user_action_str_intent != "" && td.bes_user_action_str_intent != "-") {
        CDEBUG_LOG("get_InternServiceRes_succ, skip prefech");
        return 0;
    }

    if (user_profile.has_common_profile() && user_profile.common_profile().has_bes_user_action_info()) {
        const std::string& user_action_info = user_profile.common_profile().bes_user_action_info();
        // str for asp log
        td.bes_user_action_str_intent = user_action_info;
        CDEBUG_LOG("bes_user_action_info_from_intent: [%s]", user_action_info.c_str());

        string_split(all_action_data_vector, user_action_info.c_str(), '\003', false);
        for (size_t i = 0; i < all_action_data_vector.size(); ++i) {
            std::vector<std::string> action_data_vector;
            string_split(action_data_vector, all_action_data_vector[i].c_str(), '\002', false);
            if (action_data_vector.size() < BES_USER_ACTION_MAX_FIELDS_NUM) {
                CDEBUG_LOG("BES_USER_ACTION_MAX_FIELDS_NUM check error");
                continue;
            }
            const std::string& data_type = action_data_vector[13];
            if (data_type_set.find(data_type) == data_type_set.end()) {
                CDEBUG_LOG("skip data_type:[%s], [%s]", data_type.c_str(), app_sid.c_str());
                continue;
            }
            
            // get appsid visit info
            if (data_type == app_sid) {
                td.bes_appsid_user_action.set_visit_days(action_data_vector[0]);
                td.bes_appsid_user_action.set_visit_days_last_week(action_data_vector[1]);
                td.bes_appsid_user_action.set_visit_seq_last_week_by_weekday(action_data_vector[2]);
                td.bes_appsid_user_action.set_visit_seq_last_week_by_time(action_data_vector[3]);
                td.bes_appsid_user_action.set_visit_hours(action_data_vector[4]);
                td.bes_appsid_user_action.set_visit_hours_last_week(action_data_vector[5]);
                td.bes_appsid_user_action.set_visit_hours_holiday(action_data_vector[6]);
                td.bes_appsid_user_action.set_visit_hours_1day_ago_holiday(action_data_vector[7]);
                td.bes_appsid_user_action.set_visit_hours_1day_later_holiday(action_data_vector[8]);
                td.bes_appsid_user_action.set_top_freq_visit_hour(action_data_vector[9]);
                td.bes_appsid_user_action.set_top_freq_visit_weekday(action_data_vector[10]);
                td.bes_appsid_user_action.set_visit_hours_by_weekday(action_data_vector[11]);
                td.bes_appsid_user_action.set_data_date(action_data_vector[12]);
                td.bes_appsid_user_action.set_data_type(data_type);
            }
            CDEBUG_LOG("data_type:[%s], action_value:[%s]", data_type.c_str(), all_action_data_vector[i].c_str());
            parse_succ_size++; 
        }
    }
    CDEBUG_LOG("user_action recv_size:[%d], succ_parse_size:[%d]", all_action_data_vector.size(), parse_succ_size);
    return 0;
}

char FC_QUERY_MAP[] = "fc_query_map";
int IntentServiceProcessModule::parse_fc_query(im::remix::QueryContext* q_ctx, const im::goldengate::intent::BehaviorResponse& bev_res) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    ThreadData& td = TD(q_ctx);
    int src_id = td.aspreq_data.src_id[0];

    const SrcInfoDesc* src_info = PD()->get_src_info_conf(src_id);
    CHECK_WARNING_RETURN(src_info != NULL);
    CHECK_STAT(src_info != NULL, -1, "src_info is null");
    uint32_t wise_query_list_limit = src_info->src_params().wise_query_list_limit();

    CDEBUG_LOG("wise_query_list status [%u], wise_query_list_limit [%u] of srcid [%u]", td.is_parse_bes_wise_query_list, wise_query_list_limit, src_id);

    uint64_t cur_time = td.feedas_cur_time;
    uint32_t days_of_query = src_info->src_params().days_of_fc_query();
    uint32_t time_intervals = 3600 * 24 * days_of_query; 

    if (g_switches_on(fc_query_new_quota)) {
        wise_query_list_limit = PD()->global_params_conf->wise_query_list_limit();
        time_intervals = 3600 * 24 * PD()->global_params_conf->wise_query_time_limit();
    }

    std::unordered_set<std::string> query_dedup_set_1day;
    std::unordered_set<std::string> query_dedup_set_7day;
    std::unordered_set<std::string> query_dedup_set_30day;
    std::unordered_set<std::string> query_dedup_set_180day;

    std::unordered_map<std::string, std::pair<std::function<bool(uint32_t, uint32_t)>, 
            std::unordered_set<std::string>>> query_dedup_set_diy;

    if (g_switches_on(fc_query_map)) {
        if (FLAGS_bda_test) {
            cur_time = 1718365324;
        }
        // 支持配置化自定义回传query的时间窗口
        for (size_t i = 0; i < PD()->global_params_conf->fc_query_traits_size(); i++) {
            const auto &trait_conf = PD()->global_params_conf->fc_query_traits(i);
            if (trait_conf.alive()) {
                if (time_intervals < trait_conf.time_diff()) {
                    CWARNING_LOG("invalid trait time[%u]", trait_conf.time_diff());
                    continue;
                }
                std::string trait_label = trait_conf.label();
                auto trait_pair = query_dedup_set_diy.find(trait_label);
                if (trait_pair == query_dedup_set_diy.end()) {
                    query_dedup_set_diy[trait_label] = std::make_pair([&trait_conf](uint32_t a, uint32_t b) {
                            return a - b <= trait_conf.time_diff();
                        }, std::unordered_set<std::string>());
                    CDEBUG_LOG("register new label[%s] time_diff[%u]", trait_label.c_str(), trait_conf.time_diff());
                }
            }
        }
    }

    CDEBUG_LOG("before inserting, length of bes_wise_query_list [%u]", td.bes_wise_query_list.size());


    if (g_switches_on(enable_wise_query_list_180day) && bev_res.has_wise_query_list_180day()) {

        CDEBUG_LOG("before inserting, length of wise_query_list_180day of intentservice [%u]", bev_res.wise_query_list_180day().query_items().size());
        std::set<std::string> query_dedup_set;
        auto& wise_query_list = td.bes_wise_query_list;
        for (const auto& query_info : bev_res.wise_query_list_180day().query_items()) {
            std::string query_item = query_info.query();

            if (g_switches_on(fc_query_map)) {
                // 限定下发的query在白名单内，避免字段超长
                auto ptr = FcQueryMap::seek(query_item.c_str());
                if (ptr == nullptr) {
                    CDEBUG_LOG("unseek query[%s]", query_item.c_str());
                } else {
                    CDEBUG_LOG("map query[%s]->[%s]", query_item.c_str(), ptr->new_query().c_str());
                    query_item = ptr->new_query().c_str();
                }
            }

            if (cur_time <= query_info.timestamp() + time_intervals) {
                if(query_dedup_set.find(query_info.query()) == query_dedup_set.end()) {
                    if (wise_query_list.size() >= wise_query_list_limit) {
                        CDEBUG_LOG("length of bes_wise_query_list [%u] has reached wise_query_list_limit [%u] in 180day", wise_query_list.size(), wise_query_list_limit);
                        break;
                    }
                    wise_query_list.emplace_back(query_info.query());
                    query_dedup_set.insert(query_info.query());
                    CDEBUG_LOG("bes_wise_query_list query[%s] is added in 180day", query_info.query().c_str());
                    
                    if (g_switches_on(fc_query_map)) {
                        for (auto &[query_label, check_pair]: query_dedup_set_diy) {
                            if (check_pair.first(cur_time, query_info.timestamp())) {
                                check_pair.second.insert(query_item);
                                CDEBUG_LOG("hierarchy_query query[%s] is add in %s", 
                                        query_item.c_str(), query_label.c_str());
                            }
                        }
                    }
                } else {
                    CDEBUG_LOG("dedup, query [%s] is not added into wise_query_list, timestamp [%ld] in 180day", query_info.query().c_str(), query_info.timestamp());
                }
            } else {
                CDEBUG_LOG("query [%s] is not added into wise_query_list, timestamp [%ld] in 180day", query_info.query().c_str(), query_info.timestamp());
            }

            if (g_switches_on(enable_hierarchy_query_180day)) {
                if (cur_time <= query_info.timestamp() + 3600 * 24 * 1 ) {
                    query_dedup_set_1day.insert(query_info.query());
                    CDEBUG_LOG("hierarchy_query query[%s] is added in 1day", query_info.query().c_str());
                }

                if (cur_time <= query_info.timestamp() + 3600 * 24 * 7 && cur_time > query_info.timestamp() + 3600 * 24 * 1) {
                    query_dedup_set_7day.insert(query_info.query());
                    CDEBUG_LOG("hierarchy_query query[%s] is added in 7day", query_info.query().c_str());
                }

                if (cur_time <= query_info.timestamp() + 3600 * 24 * 30 && cur_time > query_info.timestamp() + 3600 * 24 * 7) {
                    query_dedup_set_30day.insert(query_info.query());
                    CDEBUG_LOG("hierarchy_query [%s] is added in 30day", query_info.query().c_str());
                }

                if (cur_time <= query_info.timestamp() + 3600 * 24 * 180 && cur_time > query_info.timestamp() + 3600 * 24 * 30) {
                    query_dedup_set_180day.insert(query_info.query());
                    CDEBUG_LOG("hierarchy_query [%s] is added in 180day", query_info.query().c_str());
                }
            }

        }

        if (g_switches_on(fc_query_map)) {
            for (auto &[query_label, check_pair]: query_dedup_set_diy) {
                if (check_pair.second.size() > 0) {
                    feed::HierarchyTriggerSignals query_hierarchy_signals_item;
                    query_hierarchy_signals_item.set_signal_type(query_label);
                    for (auto &query_item: check_pair.second) {
                        query_hierarchy_signals_item.add_signals(query_item);
                    }
                    td._hierarchy_trigger_signals.emplace_back(std::move(query_hierarchy_signals_item));
                    CDEBUG_LOG("hierarchy_trigger_signals add [%u] %s",
                            check_pair.second.size(),query_label.c_str());
                } else {
                    CDEBUG_LOG("hierarchy_trigger_signals empty [%u] %s",
                            check_pair.second.size(),query_label.c_str());
                }
            }
        }

        if (g_switches_on(enable_hierarchy_query_180day)) {

            if (query_dedup_set_1day.size() > 0){
                feed::HierarchyTriggerSignals query_hierarchy_signals_item_1day;
                for (const auto& query_item : query_dedup_set_1day) {
                    query_hierarchy_signals_item_1day.set_signal_type("fc_query_1");
                    query_hierarchy_signals_item_1day.add_signals(query_item);
                }
                td._hierarchy_trigger_signals.emplace_back(std::move(query_hierarchy_signals_item_1day));
                CDEBUG_LOG("hierarchy_trigger_signals add [%lu] 1day fc query", query_dedup_set_1day.size());

            }

            if (query_dedup_set_7day.size() > 0){
                feed::HierarchyTriggerSignals query_hierarchy_signals_item_7day;
                for (const auto& query_item : query_dedup_set_7day) {
                    query_hierarchy_signals_item_7day.set_signal_type("fc_query_7");
                    query_hierarchy_signals_item_7day.add_signals(query_item);
                }
                td._hierarchy_trigger_signals.emplace_back(std::move(query_hierarchy_signals_item_7day));
                CDEBUG_LOG("hierarchy_trigger_signals add [%lu] 7day fc query", query_dedup_set_7day.size());
            }

            if (query_dedup_set_30day.size() > 0){
                feed::HierarchyTriggerSignals query_hierarchy_signals_item_30day;
                for (const auto& query_item : query_dedup_set_30day) {
                    query_hierarchy_signals_item_30day.set_signal_type("fc_query_30");
                    query_hierarchy_signals_item_30day.add_signals(query_item);
                }
                td._hierarchy_trigger_signals.emplace_back(std::move(query_hierarchy_signals_item_30day));
                CDEBUG_LOG("hierarchy_trigger_signals add [%lu] 30day fc query", query_dedup_set_30day.size());
            }

            if (query_dedup_set_180day.size() > 0){
                feed::HierarchyTriggerSignals query_hierarchy_signals_item_180day;
                for (const auto& query_item : query_dedup_set_180day) {
                    query_hierarchy_signals_item_180day.set_signal_type("fc_query_180");
                    query_hierarchy_signals_item_180day.add_signals(query_item);
                }
                td._hierarchy_trigger_signals.emplace_back(std::move(query_hierarchy_signals_item_180day));
                CDEBUG_LOG("hierarchy_trigger_signals add [%lu] 180day fc query", query_dedup_set_180day.size());
            }

        }

    } else if (g_switches_on(enable_bes_wise_query_list) && bev_res.has_wise_query_list()) {

        CDEBUG_LOG("before inserting, length of wise_query_list of intentservice [%u]", bev_res.wise_query_list().query_items().size());
        std::set<std::string> query_dedup_set;
        query_dedup_set.clear();
        auto& wise_query_list = td.bes_wise_query_list;
        for (const auto& query_info : bev_res.wise_query_list().query_items()) {

            if (cur_time <= query_info.timestamp() + time_intervals) {
                if(query_dedup_set.find(query_info.query()) == query_dedup_set.end()) {
                    if (wise_query_list.size() >= wise_query_list_limit) {
                        CDEBUG_LOG("length of bes_wise_query_list [%u] has reached wise_query_list_limit [%u]", wise_query_list.size(), wise_query_list_limit);
                        break;
                    }
                    wise_query_list.emplace_back(query_info.query());
                    query_dedup_set.insert(query_info.query());
                    CDEBUG_LOG("bes_wise_query_list query[%s] is added", query_info.query().c_str());
                    
                } else {
                    CDEBUG_LOG("dedup, query [%s] is not added into wise_query_list, timestamp [%ld]", query_info.query().c_str(), query_info.timestamp());
                }
            } else {
                CDEBUG_LOG("query [%s] is not added into wise_query_list, timestamp [%ld]", query_info.query().c_str(), query_info.timestamp());
            }

        }
    }
    CDEBUG_LOG("after inserting, length of bes_wise_query_list [%u]", td.bes_wise_query_list.size());
    return 0;
}

int IntentServiceProcessModule::parse_behavior_query_and_ad(im::remix::QueryContext* q_ctx, const im::goldengate::intent::BehaviorResponse& bev_res) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    ThreadData& td = TD(q_ctx);
    int src_id = td.aspreq_data.src_id[0];

    const SrcInfoDesc* src_info = PD()->get_src_info_conf(src_id);
    CHECK_STAT(src_info != NULL, -1, "src_info is null");

    if (g_switches_on(enable_long_wise_query)) {
        std::vector<std::pair<std::string, uint32_t> >& long_wise_query_list = td._long_wise_query_list;
        for (const auto& query_info : bev_res.long_wise_query_list().query_items()) {
            long_wise_query_list.emplace_back(std::pair<std::string, uint32_t>(query_info.query(), query_info.score()));
            CDEBUG_LOG("get long_wise_query from intentservice [%s] score [%u]", query_info.query().c_str(), query_info.score());
        }
    }

    if (g_switches_on(enable_long_feed_ad_eplay)) {
        std::vector<std::pair<uint64_t, uint32_t> >& long_feed_ad_eplay_list = td._long_feed_ad_eplay_list;
        for (const auto& long_feed_epay_ad_info : bev_res.ad_eplay_list()) {
            long_feed_ad_eplay_list.emplace_back(std::pair<uint64_t, uint32_t>(long_feed_epay_ad_info.unitid(), long_feed_epay_ad_info.score()));
            CDEBUG_LOG("get long_feed_eplay_ad from intentservice [%lu] score [%u]", long_feed_epay_ad_info.unitid(), long_feed_epay_ad_info.score());
        }
    }

    if (g_switches_on(enable_fc_click_ad)) {
        if (src_info->src_params().has_fc_click_ad_cmatch_list() && src_info->src_params().has_fc_click_ad_limit()) {
            const std::string& fc_click_ad_cmatch_list = src_info->src_params().fc_click_ad_cmatch_list();
            std::set<uint32_t> fc_click_ad_cmatch_set;
            if (!parse_string_into_uint_set(fc_click_ad_cmatch_list, fc_click_ad_cmatch_set)) {
                CWARNING_LOG("parse_string_into_uint_set failed, fc_click_ad_cmatch_list");
                return -1;
            }
            uint32_t fc_click_ad_limit = src_info->src_params().fc_click_ad_limit();
            for (int i = 0; i < bev_res.fc_click_list().size(); ++i) {
                if (td._fc_click_ad_list.size() >= fc_click_ad_limit) {
                    CDEBUG_LOG("fc_click_ad_list hit limit");
                    break;
                }
                const auto& ad_info = bev_res.fc_click_list(i);
                if (!ad_info.has_cmatch() || !ad_info.has_unitid()) {
                    continue;
                }
                if (fc_click_ad_cmatch_set.count(ad_info.cmatch()) > 0) {
                    if (std::find(td._fc_click_ad_list.begin(), td._fc_click_ad_list.end(), ad_info.unitid()) == td._fc_click_ad_list.end()) {
                        td._fc_click_ad_list.emplace_back(ad_info.unitid());
                        CDEBUG_LOG("fc_click_ad_list add unitid[%llu]", ad_info.unitid());
                    }
                }
            }
        }
    }

    if (g_switches_on(enable_fc_conv_ad)) {
        if (src_info->src_params().has_fc_conv_ad_cmatch_list() && src_info->src_params().has_fc_conv_ad_limit()) {
            const std::string& fc_conv_ad_cmatch_list = src_info->src_params().fc_conv_ad_cmatch_list();
            std::set<uint32_t> fc_conv_ad_cmatch_set;
            if (!parse_string_into_uint_set(fc_conv_ad_cmatch_list, fc_conv_ad_cmatch_set)) {
                CWARNING_LOG("parse_string_into_uint_set failed, fc_conv_ad_cmatch_list");
                return -1;
            }
            uint32_t fc_conv_ad_limit = src_info->src_params().fc_conv_ad_limit();
            for (int i = 0; i < bev_res.fc_conv_list().size(); ++i) {
                if (td._fc_conv_ad_list.size() >= fc_conv_ad_limit) {
                    CDEBUG_LOG("fc_conv_ad_list hit limit");
                    break;
                }
                const auto& ad_info = bev_res.fc_conv_list(i);
                if (!ad_info.has_cmatch() || !ad_info.has_unitid()) {
                    continue;
                }
                if (fc_conv_ad_cmatch_set.count(ad_info.cmatch()) > 0) {
                    if (std::find(td._fc_conv_ad_list.begin(), td._fc_conv_ad_list.end(), ad_info.unitid()) == td._fc_conv_ad_list.end()) {
                        td._fc_conv_ad_list.emplace_back(ad_info.unitid());
                        CDEBUG_LOG("fc_conv_ad_list add unitid[%llu]", ad_info.unitid());
                    }
                }
            }
        }
    }

    return 0;
}


int IntentServiceProcessModule::parse_half_year_clk_titles(im::remix::QueryContext* q_ctx, const im::goldengate::intent::BehaviorResponse& bev_res) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    ThreadData& td = TD(q_ctx);

    CHECK_WARNING_RETURN(PD() != NULL);
    uint32_t ori_titles_180day_list_limit = PD()->global_params_conf->ori_titles_180day_list_limit();

    uint64_t cur_time = td.feedas_cur_time;
    uint32_t days_of_click_title = PD()->global_params_conf->user_click_title_days();
    uint64_t title_time_intervals = 3600 * 24 * days_of_click_title; 


    std::unordered_set<std::string> title_dedup_set;
    uint32_t bes_ad_click_title_num = 0;
    uint32_t feed_ad_click_title_num = 0;
    uint32_t fc_ad_click_title_num = 0;

    title_dedup_set.reserve(ori_titles_180day_list_limit);
    td.click_titles_180days.reserve(ori_titles_180day_list_limit);


    for(int i = 0; i < bev_res.bes_ad_click_title_list_180day_size() && td.click_titles_180days.size() < ori_titles_180day_list_limit; i++){
        const auto& click_title_info = bev_res.bes_ad_click_title_list_180day(i);
        if (cur_time <= bev_res.bes_ad_click_title_list_180day(i).click_time() + title_time_intervals) {
            if(title_dedup_set.find(click_title_info.title()) == title_dedup_set.end()) {
                td.click_titles_180days.emplace_back(click_title_info.title());
                title_dedup_set.insert(click_title_info.title());
                bes_ad_click_title_num += 1;
                CDEBUG_LOG("bes_ad_click_title [%s] is added in click_titles_180days", click_title_info.title().c_str());
            }else{
                CDEBUG_LOG("bes_ad_click_title [%s] is dedup", click_title_info.title().c_str());
            }
        }else{
            CDEBUG_LOG("cur_time:[%lu],bes_ad_click_title click time [%lu] over interval", cur_time, bev_res.bes_ad_click_title_list_180day(i).click_time());
        }
    }


    for(int i = 0; i < bev_res.feed_ad_click_title_list_180day_size() && td.click_titles_180days.size() < ori_titles_180day_list_limit; i++){
        const auto& click_title_info = bev_res.feed_ad_click_title_list_180day(i);
        if (cur_time <= bev_res.feed_ad_click_title_list_180day(i).click_time() + title_time_intervals) {
            if(title_dedup_set.find(click_title_info.title()) == title_dedup_set.end()) {
                td.click_titles_180days.emplace_back(click_title_info.title());
                title_dedup_set.insert(click_title_info.title());
                feed_ad_click_title_num += 1;
                CDEBUG_LOG("feed_ad_click_title [%s] is added in click_titles_180days", click_title_info.title().c_str());
            }else{
                CDEBUG_LOG("feed_ad_click_title [%s] is dedup", click_title_info.title().c_str());
            }
        }else{
            CDEBUG_LOG("cur_time:[%lu],feed_ad_click_title click time[%lu] over interval", cur_time, bev_res.feed_ad_click_title_list_180day(i).click_time());
        }
    }


    for(int i = 0; i < bev_res.fc_ad_click_title_list_180day_size() && td.click_titles_180days.size() < ori_titles_180day_list_limit; i++){
        const auto& click_title_info = bev_res.fc_ad_click_title_list_180day(i);
        if (cur_time <= bev_res.fc_ad_click_title_list_180day(i).click_time() + title_time_intervals) {
            if(title_dedup_set.find(click_title_info.title()) == title_dedup_set.end()) {
                td.click_titles_180days.emplace_back(click_title_info.title());
                title_dedup_set.insert(click_title_info.title());
                fc_ad_click_title_num += 1;
                CDEBUG_LOG("fc_ad_click_title [%s] is added in click_titles_180days", click_title_info.title().c_str());
            }else{
                CDEBUG_LOG("fc_ad_click_title [%s] is dedup", click_title_info.title().c_str());
            }
        }else{
            CDEBUG_LOG("cur_time:[%lu],fc_ad_click_title click time[%lu] over interval", cur_time, bev_res.fc_ad_click_title_list_180day(i));
        }
    }

    CDEBUG_LOG("total get [%u] click_titles, has bes_clk_title_num [%u], feed_clk_title_num [%u], fc_clk_title_num [%u]", td.click_titles_180days.size(), bes_ad_click_title_num, feed_ad_click_title_num, fc_ad_click_title_num);

    return 0;
}

int IntentServiceProcessModule::parse_behavior_response(im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    IntentServiceProcessQueryCtx* curr_ctx = get_self_context(q_ctx);
    CHECK_WARNING_RETURN(curr_ctx != NULL);
    im::goldengate::intent::IntentAllResponse* intentservice_response = curr_ctx->_intentservice_response;
    CHECK_WARNING_RETURN(intentservice_response != NULL);


    if (!intentservice_response->has_behavior_response()) {
        return 0;
    }
 
    const auto& bev_res = intentservice_response->behavior_response();
    CDEBUG_LOG("behavior_response[%s]", bev_res.ShortDebugString().c_str());

    parse_behavior_realtime_ad(q_ctx, bev_res);
    parse_behavior_query_and_ad(q_ctx, bev_res);

    ThreadData& td = TD(q_ctx);
    if (g_switches_on(enable_parse_fc_query) && !g_switches_on(enable_parse_fc_query_in_lite_intentservice)
            && !td.is_parse_bes_wise_query_list) {
        CDEBUG_LOG("bes_wise_query_list has not been parsed, length of bes_wise_query_list is [%u]", td.bes_wise_query_list.size());
        parse_fc_query(q_ctx, bev_res);
        td.is_parse_bes_wise_query_list = true;
        CDEBUG_LOG("after bes_wise_query_list been parsed, length of bes_wise_query_list is [%u]", td.bes_wise_query_list.size());
    } else {
        CDEBUG_LOG("bes_wise_query_list has been parsed or no need to be parsed, length of bes_wise_query_list is [%u]",
                     td.bes_wise_query_list.size());
    }
    
    if (g_switches_on(bes_change_winlose_source)) {
        CDEBUG_LOG("bes_win_lose_info get request result from intentservice response");
        parse_bes_win_lose_info(q_ctx, bev_res);
    }

    if (g_switches_on(agile_feedback_control)) {
        CDEBUG_LOG("agilecard get request result from intentservice response");
        parse_agile_card_feedback(q_ctx, bev_res);
    }

    if (g_switches_on(enable_parse_bes_appstore_search_query_fix)
            && td.appstore_search_query_list_short.size() == 0 && td.appstore_search_query_list_long.size() == 0) {
        CDEBUG_LOG("req parse_bes_appstore_search_query from behavior_response");
        parse_bes_appstore_search_query(q_ctx, bev_res);
        CDEBUG_LOG("after parse_bes_appstore_search_query been parsed, length of parse_bes_appstore_search_query short is [%u]", td.appstore_search_query_list_short.size());
        CDEBUG_LOG("after parse_bes_appstore_search_query been parsed, length of parse_bes_appstore_search_query long is [%u]", td.appstore_search_query_list_long.size());
    } else {
        CDEBUG_LOG("bes_wise_query_list has been parsed or no need to be parsed, length of parse_bes_appstore_search_query long is [%u]", td.appstore_search_query_list_long.size());
        CDEBUG_LOG("bes_wise_query_list has been parsed or no need to be parsed, length of parse_bes_appstore_search_query short is [%u]", td.appstore_search_query_list_short.size());
    }
 

   if (g_switches_on(enable_dislike_dataflow_from_intentservice)) {
        ReqProcessQueryCtx* curr_ctx = dynamic_cast<ReqProcessQueryCtx*>(
                GET_MODULE_CONTEXT(q_ctx, ReqProcessModule));
        CHECK_WARNING_RETURN(curr_ctx);
        // bsl::ResourcePool* p_resource_pool = curr_ctx->get_p_resource_pool();
        std::set<uint64_t>& user_dislike_idea_dedup_set = curr_ctx->get_user_dislike_idea_dedup_set();
        std::set<uint32_t>& user_dislike_userid_dedup_set = curr_ctx->get_user_dislike_userid_dedup_set();
        std::map<std::string, std::vector<uint32_t> >& user_dislike_high_trade_table = curr_ctx->get_user_dislike_high_trade_table();
        uint32_t dislike_freq = curr_ctx->get_user_dislike_freq();
        std::vector<DislikeAdvItem>& user_dislike_advlist = curr_ctx->get_user_dislike_advlist();
        std::vector<uint64_t>& user_dislike_time_vector = curr_ctx->get_user_dislike_time_vector();
        std::map<uint32_t, DislikeTrade1Item>& user_dislike_trade1_table = curr_ctx->get_user_dislike_trade1_table();
        std::map<uint32_t, DislikeTrade1Item>& user_dislike_meg_trade1_table = curr_ctx->get_user_dislike_meg_trade1_table();
        CDEBUG_LOG("start parse intentservice dislike data");
        uint64_t cur_time = time(NULL);
        for (const auto& ad_dislike_info : bev_res.ad_dislike_list()) {

            if (g_switches_on(ignore_video_dislike) && ad_dislike_info.has_cmatch()) {
                uint32_t src_id = TD(q_ctx).aspreq_data.src_id[0];
                const SrcInfoDesc* src_info = PD()->get_src_info_conf(src_id);
                CHECK_STAT(src_info != NULL, -1, "src_info is null");

                uint32_t req_cmatch = TD(q_ctx).aspreq_data.is_inner ?
                    src_info->inner_cmatch() : src_info->outer_cmatch();
                uint32_t dislike_cmatch = ad_dislike_info.cmatch();
                std::string ignore_video_dislike_cmatch = 
                    PD()->global_params_conf->ignore_video_dislike_cmatch();
                if (is_src_in_config(ignore_video_dislike_cmatch, req_cmatch)
                        && is_src_in_config(ignore_video_dislike_cmatch, dislike_cmatch)) {
                    CDEBUG_LOG("ignore video cmatch[%u] in req_cmatch[%u]", dislike_cmatch, req_cmatch);
                    continue;
                }
            }
            for (const auto& ad_info: ad_dislike_info.advs()) {
                if (ad_info.has_is_dislike() && !ad_info.is_dislike()) {
                    CDEBUG_LOG("ad[%lu] is not dislike adv", ad_info.ideaid());
                    continue;
                }

                if (g_switches_on(using_dislike_same_entity) &&
                        ad_info.has_ideaid() &&
                        ad_info.has_dislike_time()) {
                    DislikeAdvItem item;
                    item.ideaid = ad_info.ideaid();
                    item.timestamp = ad_info.dislike_time();
                    user_dislike_advlist.push_back(item);
                    CDEBUG_LOG("user_dislike_advlist push item with ideaid[%lu], timestamp[%lu]", item.ideaid, item.timestamp);
                }

                if (g_switches_on(using_dislike_clk_count)
                        && ad_info.has_dislike_time()) {
                    uint64_t timestamp = ad_info.dislike_time();
                    user_dislike_time_vector.push_back(timestamp);
                    CDEBUG_LOG("user_dislike_time_vector push timestamp[%lu]", timestamp);
                }

                if (g_switches_on(using_user_dislike_trade1_filter) &&
                        ad_info.has_userid() &&
                        ad_info.has_dislike_time()) {
                    uint32_t userid = ad_info.userid();
                    uint32_t dislike_time = ad_info.dislike_time();
                    if (g_switches_on(update_dislike_ssg_trade_to_meg_trade)) {
                        const NewMegUserTrade::ValueType* trade_dict = NewMegUserTrade::seek(userid);
                        if (trade_dict != NULL) {
                            uint32_t trade1 = trade_dict->trade1();
                        
                            if (user_dislike_meg_trade1_table.find(trade1) == user_dislike_meg_trade1_table.end()) {
                                DislikeTrade1Item item(1, dislike_time);
                                user_dislike_meg_trade1_table[trade1] = item;
                                CDEBUG_LOG("add user_dislike_meg_trade1_table, userid[%u], trade1[%u], dislike_count[%u], dislike_time[%lu]",
                                    userid, trade1, 1, dislike_time);
                            } else {
                                DislikeTrade1Item& item = user_dislike_meg_trade1_table[trade1];
                                item.dislike_count += 1;
                                item.dislike_time = item.dislike_time > dislike_time ? item.dislike_time : dislike_time;
                                CDEBUG_LOG("update user_dislike_meg_trade1_table, userid[%u], trade1[%u], dislike_count[%u], dislike_time[%lu]",
                                    userid, trade1, item.dislike_count, item.dislike_time);
                            }
                        }
                    }
                    const new_dict::z::UserTrade::V* res_trade = NULL;
                    if (res_trade = UserTrade::seek(userid)) {
                        uint32_t trade1 = res_trade->trade1();
                        if (user_dislike_trade1_table.find(trade1) == user_dislike_trade1_table.end()) {
                            DislikeTrade1Item item(1, dislike_time);
                            user_dislike_trade1_table[trade1] = item;
                            CDEBUG_LOG("add user_dislike_trade1_table, userid[%u], trade1[%u], dislike_count[%u], dislike_time[%lu]",
                                userid, trade1, 1, dislike_time);
                        } else {
                            DislikeTrade1Item& item = user_dislike_trade1_table[trade1];
                            item.dislike_count += 1;
                            item.dislike_time = item.dislike_time > dislike_time ? item.dislike_time : dislike_time;
                            CDEBUG_LOG("update user_dislike_trade1_table, userid[%u], trade1[%u], dislike_count[%u], dislike_time[%lu]",
                                userid, trade1, item.dislike_count, item.dislike_time);
                        }
                    }
                }

                if (ad_info.has_dislike_time() &&
                        ad_info.has_userid()) {
                    uint64_t ad_time = ad_info.dislike_time(); 
                    uint32_t userid = ad_info.userid();
                    struct tm *p;
                    time_t t = (time_t)ad_time;
                    p = gmtime(&t);
                    char s[100];
                    strftime(s, sizeof(s), "%Y-%m-%d", p);
                    std::string date_key = s;
                    if (user_dislike_high_trade_table.find(date_key) == user_dislike_high_trade_table.end()) {
                        std::vector<uint32_t> dislike_userid;
                        user_dislike_high_trade_table[date_key] = dislike_userid;        
                    }
                    user_dislike_high_trade_table[date_key].push_back(userid);
                    CDEBUG_LOG("process user_dislike_high_trade_table[%s] insert user_id[%u] size[%u]",
                        date_key.c_str(), userid, user_dislike_high_trade_table[date_key].size());
                }

                uint64_t ad_time = ad_info.dislike_time();
                uint64_t dislike_freq_time_interval = PD()->global_params_conf->dislike_freq_time_interval();

                if (FLAGS_bda_test) {
                    cur_time = 1556007566;
                    CDEBUG_LOG("bda nodiff cur_time[%lu] for high_freq_dislike", cur_time);
                }

                int64_t time_delay = cur_time - ad_time;
                if (time_delay < dislike_freq_time_interval) {
                    dislike_freq += 1;
                }
                if (g_switches_on(enable_user_dislike_freq_add_intentservice)) {
                    uint32_t pre_user_dislike_freq = curr_ctx->get_user_dislike_freq();
                    uint32_t new_dislike_freq = user_dislike_idea_dedup_set.size();
                    curr_ctx->set_user_dislike_freq(new_dislike_freq);
                    CDEBUG_LOG("addictive add user dislike_freq [%u]", new_dislike_freq - pre_user_dislike_freq);
                }
                CDEBUG_LOG("dislike freq[%u] in limited time", dislike_freq);

                if (ad_info.has_userid()) {
                    uint32_t userid = ad_info.userid();
                    user_dislike_userid_dedup_set.insert(userid);
                    CDEBUG_LOG("process insert userid[%lu]", userid);
                }
            }
        }
    }
    CDEBUG_LOG("parse_behavior_response");
    return 0;
}

bool sort_pair_by_time_desc(std::pair<uint64_t, uint64_t>& ra, std::pair<uint64_t, uint64_t>& rb) {
    return ra.second > rb.second;
}

int IntentServiceProcessModule::parse_ad_jianfang_behavior_response(im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    IntentServiceProcessQueryCtx* curr_ctx = get_self_context(q_ctx);
    CHECK_WARNING_RETURN(curr_ctx != NULL);
    im::goldengate::intent::IntentAllResponse* intentservice_response = curr_ctx->_intentservice_response;
    CHECK_WARNING_RETURN(intentservice_response != NULL);
    ThreadData& td = TD(q_ctx);
    
    td._jianfang_userid_list.clear();
    td._jianfang_adv_eshow_list.clear();
    CDEBUG_LOG("behavior_response[%s]", intentservice_response->behavior_response().ShortDebugString().c_str());
    aspreq_data_t* asp_req = &(td.aspreq_data);
    int src_id = asp_req->src_id[0];
    const uint32_t& time_delta = PD()->global_params_conf->dynamic_jf_seconds_delta();
    const uint32_t& entity_thr = PD()->global_params_conf->dynamic_jf_entity_show_thr();
    const float& percent_thr = PD()->global_params_conf->dynamic_jf_entity_percent_thr();
    const std::string& trade_list = PD()->global_params_conf->dynamic_jf_meg_trade_list();
    const std::string& target_cmatches = PD()->global_params_conf->dynamic_jf_target_cmatch();
    std::set<uint32_t> trade_set;
    std::set<uint32_t> jf_cmatches;
    if (!parse_string_into_uint_set(trade_list, trade_set)) {
        CWARNING_LOG("parse jf_trade_set failed");
    }
    if (!parse_string_into_uint_set(target_cmatches, jf_cmatches)) {
        CWARNING_LOG("parse jf_cmatch_set failed");
    }
    CDEBUG_LOG("get_jf_global_parameter [%u|%u|%.2f|%s]", time_delta, entity_thr, percent_thr, trade_list.c_str());
    for (const auto& ad_expose_info : intentservice_response->behavior_response().ad_expose_list()) {
        if (td._jianfang_cmatches.find(ad_expose_info.cmatch()) == td._jianfang_cmatches.end()) {
            CDEBUG_LOG("cmatch[%u] not found in _jianfang_cmatches", ad_expose_info.cmatch());
            continue;
        }
        if (g_switches_on(dynamic_jianfang_entity_control) &&
                jf_cmatches.find(ad_expose_info.cmatch()) != jf_cmatches.end()) {
            parse_ad_jianfang_behavior_use_entity(td, ad_expose_info, time_delta, entity_thr, percent_thr, trade_set);
        }
        for (const auto& adv : ad_expose_info.advs()) {
            if (adv.has_is_small_expose() && adv.has_eshow_time() && adv.has_userid() 
                    && adv.is_small_expose()) {
                td._jianfang_adv_eshow_list.emplace_back(adv.userid(), adv.eshow_time());
                CDEBUG_LOG("insert ad_info to _jianfang_userid_list, cmatch[%u] userid[%lu]",
                    ad_expose_info.cmatch(),
                    adv.userid());
                CDEBUG_LOG("_jianfang_userid_list ad_info[%s]", adv.ShortDebugString().c_str());
            }
        }
    }
    // keep latest advs and limit size
    std::sort(td._jianfang_adv_eshow_list.begin(), td._jianfang_adv_eshow_list.end(), sort_pair_by_time_desc);
    if (PD()->global_params_conf->has_jianfang_adv_list_limit() && 
            (td._jianfang_adv_eshow_list.size() > PD()->global_params_conf->jianfang_adv_list_limit())) {
        td._jianfang_adv_eshow_list.resize(PD()->global_params_conf->jianfang_adv_list_limit());
        CDEBUG_LOG("adv_expo_info_size[%u] resize to[%u]", td._jianfang_adv_eshow_list.size(),
                       PD()->global_params_conf->jianfang_adv_list_limit());
    }
    for (size_t i = 0; i < td._jianfang_adv_eshow_list.size(); i++) {
        td._jianfang_userid_list.emplace_back(td._jianfang_adv_eshow_list[i].first);
    }
    CDEBUG_LOG("parse_jianfang_behavior_response_finish");
    return 0;
}

// ref: http://agroup.baidu.com/share/md/44cc568d86ba4b36b083938a3a9281f4
void IntentServiceProcessModule::parse_ad_jianfang_behavior_use_entity(
        ThreadData& td, 
        const im::goldengate::intent::AdExposeInfo& ad_expose_info,
        const uint32_t& time_delta, const uint32_t& entity_thr, const float& percent_thr, 
        const std::set<uint32_t>& trade_set) {
    uint64_t ctime = td.feedas_cur_time;
    if (FLAGS_bda_test){
        ctime = 1640141000;
    }
    std::unordered_map<std::string, uint32_t> entity_cnt_map;    
    entity_cnt_map.reserve(PD()->global_params_conf->jianfang_adv_list_limit());
    uint32_t all_show = ad_expose_info.advs_size();
    uint32_t filt_cnt = 0;
    CDEBUG_LOG("jf_cur_time ad_expose_info [%lu|%u]", ctime, all_show);

    for (const auto& adv : ad_expose_info.advs()) {
        bool use_flag = adv.has_is_small_expose() && adv.is_small_expose()
                && adv.has_eshow_time() && adv.has_entity() && adv.has_trade2();
        CDEBUG_LOG("jf_adv_check_state [%u]", use_flag);
        if (use_flag) {
            bool time_match = (ctime - adv.eshow_time() < time_delta);
            bool trade_match = trade_set.find(adv.trade2()) != trade_set.end();
            CDEBUG_LOG("jf_adv_check_info [%u|%u|%lu|%u|%s]", time_match, trade_match, adv.eshow_time(), adv.trade2(), adv.entity().c_str());
            if ((!time_match) || (!trade_match)) {
                continue;
            }
            if (entity_cnt_map.find(adv.entity()) == entity_cnt_map.end()) {
                entity_cnt_map[adv.entity()] = 1;
            } else {
                entity_cnt_map[adv.entity()] += 1;
            }
        }
    }

    for (auto iter = entity_cnt_map.begin(); iter != entity_cnt_map.end(); ++iter) {
        bool to_filter = (iter->second >= entity_thr) && (iter->second >= all_show * percent_thr);
        CDEBUG_LOG("jf_entity_check_state [%u|%s|%u]", to_filter, (iter->first).c_str(), iter->second);
        if (to_filter) {
            uint64_t entity_sign = get_creat_sign64((iter->first).c_str());
            td.ue_related_filt_info_table[ENTITY_EXPLORE_AND_EXIT_TYPE].emplace_back(std::to_string(entity_sign));
            CDEBUG_LOG("jf_entity_filt_info [%lu]", entity_sign);
            filt_cnt += 1;
        }
    }
    
    if (g_switches_on(dynamic_jianfang_entity_control_notice)) {
        td.jf_show_size += all_show;
        td.jf_entity_cnt += entity_cnt_map.size();
        td.jf_entity_filt_cnt += filt_cnt;
        CDEBUG_LOG("jf_entity_filt_notice [%u|%u|%u]", td.jf_show_size, td.jf_entity_cnt, td.jf_entity_filt_cnt);
    }
    
}

void IntentServiceProcessModule::make_user_intention_item(
        const im::goldengate::intent::IntentEntityItem& entity,
        UserIntentionItem& item) {
    item.entity = entity.entity();
    item.type = user_intention_type(static_cast<uint32_t>(entity.type()));
    item.click = entity.click();
    item.show = entity.show();
    item.conv = entity.conv();
    item.click_timestamp = entity.click_timestamp();
    item.show_timestamp = entity.show_timestamp();
    item.score = entity.score();
    item.show_on_click = entity.show_on_click();
    CDEBUG_LOG("make user intention item entity[%s] type[%u] click[%f] show[%f], show_on_click[%u], debug_string[%s]", 
            item.entity.c_str(), item.type, item.click, item.show, item.show_on_click, entity.ShortDebugString().c_str());
}

void IntentServiceProcessModule::make_user_intent_query_bidword_item(
        const im::goldengate::intent::IntentRewriteItem& entity,
        UserIntentRewriteItem& item) {
    item.rewrite_intent = entity.rewrite_intent();
    item.timestamp = entity.timestamp();
    item.predict_cpm = entity.predict_cpm();
    for (const auto& tag_id : entity.tag_ids()) {
        item.tag_ids.emplace_back(tag_id);

    }
    CDEBUG_LOG("make user intention query bidword item rewrite_intent[%s] timestamp[%u] predict_cpm[%f], tag_ids[%u]", 
            item.rewrite_intent.c_str(), item.timestamp, item.predict_cpm, item.tag_ids.size());

    CDEBUG_LOG("make user intention query bidword item rewrite_intent[%s] timestamp[%u] predict_cpm[%f], tag_ids[%u]", 
            item.rewrite_intent.c_str(), item.timestamp, item.predict_cpm, item.tag_ids.size());
}

void IntentServiceProcessModule::make_user_intent_title_bidword_item(
        const im::goldengate::intent::IntentRewriteItem& entity,
        UserIntentRewriteItem& item) {
    item.rewrite_intent = entity.rewrite_intent();
    item.timestamp = entity.timestamp();
    item.predict_cpm = entity.predict_cpm();
    item.source = entity.source();
    for (const auto& tag_id : entity.tag_ids()) {
        item.tag_ids.emplace_back(tag_id);

    }
    CDEBUG_LOG("make user intention title bidword item rewrite_intent[%s] timestamp[%u] predict_cpm[%f], source[%u] tag_ids[%u]", 
            item.rewrite_intent.c_str(), item.timestamp, item.predict_cpm, item.source, item.tag_ids.size());

}

void IntentServiceProcessModule::set_return_expids(im::remix::QueryContext* q_ctx,
        im::goldengate::intent::IntentAllResponse* intentservice_response) {
    if (!q_ctx || !intentservice_response) {
        return;
    }
    control_header::ovlexp_t * ovlexp_info = TD(q_ctx).ovlexp_info;
    if (!ovlexp_info) {
        return;
    }
    uint32_t ovlexp_ids_size = ovlexp_info->exp_ids_size();
    int intent_exp_id_size = intentservice_response->ads_exp_id_size();
    for (int idx = 0; idx < intent_exp_id_size; ++idx) {
        ovlexp_info->set_exp_ids(idx + ovlexp_ids_size, intentservice_response->ads_exp_id(idx).c_str());
        CDEBUG_LOG("add intent_exp_id[%s] into ovlexp_info exp_ids",
                ovlexp_info->exp_ids(idx + ovlexp_ids_size));
    }
    if (intent_exp_id_size == 0) {
        CDEBUG_LOG("get no kaiwu dmp_exp_id, no need to update ovlexp_id_list");
    } else {
        // ?ü??ovlexp_id_list: ??'_'·???
        if (cat_all_expids(TD(q_ctx).ovlexp_info, TD(q_ctx).ovlexp_id_list,
                    sizeof(TD(q_ctx).ovlexp_id_list), '_') < 0) {
            CDEBUG_LOG("ovlexp cat all expid failed!");
        } else {
            CDEBUG_LOG("update ovlexp_id_list succ, now is: %s", TD(q_ctx).ovlexp_id_list);
        }
    }

}
int IntentServiceProcessModule::parse_videoq_embdict(im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    IntentServiceProcessQueryCtx* curr_ctx = get_self_context(q_ctx);
    CHECK_WARNING_RETURN(curr_ctx != NULL);
    im::goldengate::intent::IntentAllResponse* intentservice_response = curr_ctx->_intentservice_response;
    CHECK_WARNING_RETURN(intentservice_response != NULL);
    ThreadData& td = TD(q_ctx);
    uint32_t emb_size = PD()->global_params_conf->videoq_title_emb_size();
    td._videoq_emb_dict.clear();
    if (!intentservice_response->has_intent_response()) {
        CDEBUG_LOG("parse_videoq_embdict failed, intentservice_response not have intent_response");
        return 0;
    }
    CDEBUG_LOG("videoq intent_response[%s]", intentservice_response->intent_response().ShortDebugString().c_str());
    for (const auto& intent_item : intentservice_response->intent_response().intent_vec_list()) {
        if (intent_item.has_src_value_int() && (intent_item.vector_size() == emb_size)
            && (td._videoq_emb_dict.find((uint64_t)intent_item.src_value_int()) == td._videoq_emb_dict.end())) {
                uint64_t ideaid = (uint64_t)intent_item.src_value_int();
                td._videoq_emb_dict[ideaid] = std::vector<float>();
                for (auto& vector_iterm : intent_item.vector()) {
                    td._videoq_emb_dict[ideaid].emplace_back(vector_iterm);
                }
        }
    }
    CDEBUG_LOG("parse videoq_embdict, dict nums[%u]", (uint32_t)td._videoq_emb_dict.size());
    return 0;
}
bool videoq_adv_compare(const VideoqAdvInfo &x, const VideoqAdvInfo &y) {
    return x.show_time > y.show_time;
}
int IntentServiceProcessModule::parse_videoq_advs(im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    IntentServiceProcessQueryCtx* curr_ctx = get_self_context(q_ctx);
    CHECK_WARNING_RETURN(curr_ctx != NULL);
    im::goldengate::intent::IntentAllResponse* intentservice_response = curr_ctx->_intentservice_response;
    CHECK_WARNING_RETURN(intentservice_response != NULL);
    ThreadData& td = TD(q_ctx);
    td._videoq_clk_advs.clear();
    td._videoq_eplay_advs.clear();
    if (!intentservice_response->has_behavior_response()) {
        CDEBUG_LOG("parse_videoq_advs failed, intentservice_response not had behavior_response");
        return 0;
    }
    CDEBUG_LOG("videoq behavior_response[%s]", 
        intentservice_response->behavior_response().ShortDebugString().c_str());
    int cmatch = td.aspreq_data.cmatch[0];
    uint64_t filter_adv_time = td.feedas_cur_time - PD()->global_params_conf->videoq_title_emb_ttl();
    for (const auto& ad_expose_info : intentservice_response->behavior_response().ad_expose_list()) {
        if (ad_expose_info.cmatch() != cmatch) {
            CDEBUG_LOG("cmatch[%u] not eq this pv cmatch[%d]", ad_expose_info.cmatch(), cmatch);
            continue;
        }
        for (const auto& ad_info : ad_expose_info.advs()) {
            uint64_t adv_time = 0;
            if (ad_info.has_show_time()) {
                adv_time = ad_info.show_time();
            } else if (ad_info.has_play_timestamp()) {
                adv_time = ad_info.play_timestamp();
            } else if (ad_info.has_click_time()) {
                adv_time = ad_info.click_time();
            } else {
                adv_time = filter_adv_time;
            }
            if (ad_info.has_ideaid() && adv_time >= filter_adv_time) {
                if (ad_info.is_click()) {
                    td._videoq_clk_advs.emplace_back(
                        ad_info.ideaid(),
                        adv_time
                    );
                    CDEBUG_LOG("insert ad_info to _videoq_clk_advs, cmatch[%d] ad_info[%s]", 
                    cmatch, ad_info.ShortDebugString().c_str());
                }
                if (ad_info.is_ctr_eplay()) {
                    td._videoq_eplay_advs.emplace_back(
                        ad_info.ideaid(),
                        adv_time
                    );
                    CDEBUG_LOG("insert ad_info to _videoq_eplay_advs, cmatch[%d] ad_info[%s]", 
                    cmatch, ad_info.ShortDebugString().c_str());
                }
            }
        }
    }
    std::sort(td._videoq_clk_advs.begin(), td._videoq_clk_advs.end(), videoq_adv_compare);
    std::sort(td._videoq_eplay_advs.begin(), td._videoq_eplay_advs.end(), videoq_adv_compare);
    CDEBUG_LOG("parse_videoq_advs success  clknum[%u] eplaynum[%u]", 
    (uint32_t)td._videoq_clk_advs.size(), (uint32_t)td._videoq_eplay_advs.size());
    return 0;
}
const static int VIDEOQ_MAX_EMBNUMS = 512;
int IntentServiceProcessModule::parse_videoq_emb(im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    ThreadData& td = TD(q_ctx);
    uint32_t emb_size = PD()->global_params_conf->videoq_title_emb_size();
    if ((2 * emb_size + 2) > VIDEOQ_MAX_EMBNUMS) {
        CFATAL_LOG("videoq_title_emb_size is to large");
        return -1;
    }
    int ret = 0;
    //ret += parse_videoq_advs(q_ctx);
    ret += parse_videoq_embdict(q_ctx);
    if (ret != 0){
        CWARNING_LOG("parse videoq advs or embdict failed");
        return -1;
    }
    if ((td._videoq_emb_dict.size() == 0) || ((td._videoq_clk_advs.size() == 0) && (td._videoq_eplay_advs.size() == 0))) {
        CDEBUG_LOG("no emb item, skip parse videoq_emb");
        return 0;
    }
    td._videoq_emb_data.clear();
    td.is_setvideoq_emb = false;
    uint32_t max_nums = PD()->global_params_conf->videoq_title_max_nums();
    float tem_vec[VIDEOQ_MAX_EMBNUMS] = {0};
    int clknums = 0;
    int eplaynums = 0;
    int cur_index = 2;
    for (int index = 0; index < td._videoq_clk_advs.size(); ++index) {
        uint64_t ideaid = td._videoq_clk_advs[index].ideaid;
        if (td._videoq_emb_dict.find(ideaid) != td._videoq_emb_dict.end()) {
            for (int vec_index = 0; vec_index < emb_size; ++vec_index) {
                tem_vec[cur_index + vec_index] += td._videoq_emb_dict[ideaid][vec_index];
            }
            clknums += 1;
        }
        if (clknums >= max_nums){
            break;
        }
    }
    cur_index = 2 + emb_size;
    for (int index = 0; index < td._videoq_eplay_advs.size(); ++index) {
        uint64_t ideaid = td._videoq_eplay_advs[index].ideaid;
        if (td._videoq_emb_dict.find(ideaid) != td._videoq_emb_dict.end()) {
            for (int vec_index = 0; vec_index < emb_size; ++vec_index) {
                tem_vec[cur_index + vec_index] += td._videoq_emb_dict[ideaid][vec_index];
            }
            eplaynums += 1;
        }
        if (eplaynums >= max_nums) {
            break;
        }
    }
    if (clknums > 0 || eplaynums > 0) {
        td.is_setvideoq_emb = true;
        tem_vec[0] = (float)clknums;
        tem_vec[1] = (float)eplaynums;
        for(int index = 0; index < (emb_size * 2 + 2); ++index) {
            td._videoq_emb_data.emplace_back(tem_vec[index]);
        }
    }
    CDEBUG_LOG("parse videoq emb_response clknums[%d] eplaynums[%d]", clknums, eplaynums);
    return 0;
}

int IntentServiceProcessModule::parse_response(im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    IntentServiceProcessQueryCtx* curr_ctx = get_self_context(q_ctx);
    CHECK_WARNING_RETURN(curr_ctx != NULL);
    im::goldengate::intent::IntentAllResponse* intentservice_response = curr_ctx->_intentservice_response;
    CHECK_WARNING_RETURN(intentservice_response != NULL);
    ThreadData& td = TD(q_ctx);
    uint32_t src_id = td.aspreq_data.src_id[0];
    if (td.aspreq_data.is_intentservice_idm) {
        parse_idm_response(&intentservice_response->idm_response(), q_ctx);
    }

    if (g_switches_on(uas_to_intent)) {
        if (curr_ctx->_ignore_uas == false) {
            UasProcessModule* uas_module = GET_MODULE(UasProcessModule);
            UasProcessQueryCtx* uas_ctx = dynamic_cast<UasProcessQueryCtx*>(
                    GET_MODULE_CONTEXT(q_ctx, UasProcessModule));
            if (uas_module != NULL && intentservice_response->has_uas_response()) {
                uas_ctx->_uas_res = &intentservice_response->uas_response();
                uas_module->parse_uas_response(q_ctx, uas_ctx->_uas_res);
                uas_ctx->_is_uas_valid = true;
                td.is_uas_valid = 1;
                CDEBUG_LOG("intent parse uas response");
            }
        }
    }

    if (g_switches_on(uas_by_intent)) {
        if (!curr_ctx->_ignore_uas) {
            auto* uas_module = GET_MODULE(UasProcessModule);
            auto* uas_ctx = dynamic_cast<
                UasProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, UasProcessModule));

            if (uas_module != nullptr && uas_ctx != nullptr
                    && intentservice_response->has_user_profile_response()) {
                // 从意图新接口里解析UAS
                uas_module->handle_intent_merged_uas_data(q_ctx, *intentservice_response);
                CDEBUG_LOG("intent parse uas response");
            }
        }
    }

    KaiwuProcessQueryCtx* kaiwu_ctx = 
        dynamic_cast<KaiwuProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, KaiwuProcessModule));
    CHECK_WARNING_RETURN(kaiwu_ctx != NULL);
    if (g_switches_on(enable_uc2intentserivce) && curr_ctx->_ignore_intent4uc == false) {
        parse_uc_als_res(q_ctx);
    }

    if (g_switches_on(intentservice_entity) && parse_entity_response(q_ctx) != 0) {
        CWARNING_LOG("parse entity resposne failed");
    }

    if (parse_invest_will_response(q_ctx) != 0) {
        CWARNING_LOG("parse invest will info resposne failed");
    }

    if (g_switches_on(enable_parse_haokan_interaction) &&
        parse_haokan_interaction_response(q_ctx) != 0) {
        CWARNING_LOG("parse haokan interaction resposne failed");
    }

    if (parse_behavior_response(q_ctx) != 0) {
        CWARNING_LOG("parse behavior resposne failed");
    }

    if (parse_ad_jianfang_behavior_response(q_ctx) != 0) {
        CWARNING_LOG("parse jianfang resposne failed");
    }

    if (g_switches_on(add_intent_query_bidword)) {
        CDEBUG_LOG("outer intent query bidword");

        uint64_t cur_time = td.feedas_cur_time;
        uint32_t one_week = 3600 * 24 * 7; 

        for (const auto& entity : 
                intentservice_response->intent_response().search_query_rewrite_feedbw_list()) {
            UserIntentRewriteItem item;
            make_user_intent_query_bidword_item(entity, item);
            TD(q_ctx).user_query_bidword_list.emplace_back(item);

            CDEBUG_LOG("current timestamp [%ld]", cur_time);
            if (g_switches_on(move_search_keyword_to_as)) {
                if (cur_time <= entity.timestamp() + one_week) {

                    CDEBUG_LOG("bidword [%s] is added into searchkeyword, timestamp [%ld]", entity.rewrite_intent().c_str(), entity.timestamp());
                    const char* query = entity.rewrite_intent().c_str();
                    uint32_t query_len = strlen(query);
                    uint32_t high = 0;
                    uint32_t low = 0;
                    creat_sign_fs64(const_cast<char*>(query), query_len, &high, &low);
                    uint64_t query_sign = (static_cast<uint64_t>(high) << 32) | low;

                    IntentInfoAs searchkeyword_info;
                    searchkeyword_info.query_sign = query_sign;
                    searchkeyword_info.query = entity.rewrite_intent();
                    searchkeyword_info.branch = SQ_WIDE;
                    searchkeyword_info.time_type = SQ_SEVEN_DAY;
                    searchkeyword_info.query_trigger = "as_intentservice";
                    
                    TD(q_ctx).search_keyword_list.emplace_back(searchkeyword_info);
                } else {
                    CDEBUG_LOG("bidword [%s] is not added into searchkeyword, timestamp [%ld]", entity.rewrite_intent().c_str(), entity.timestamp());

                }
            }

        }

        CDEBUG_LOG("length of searchkeyword [%d]", TD(q_ctx).search_keyword_list.size());
    }

    if (g_switches_on(add_intent_title_bidword)) {
        CDEBUG_LOG("outer intent title bidword");
        for (const auto& entity : 
                intentservice_response->intent_response().title_rewrite_bidword_list()) {
            UserIntentRewriteItem item(INTENT_TITLE_BIDWORD);
            make_user_intent_title_bidword_item(entity, item);
            TD(q_ctx).user_title_bidword_list.emplace_back(item);
        }
    }
    
    if (g_switches_on(enable_bes_roiq_short_click_cv_session) || g_switches_on(enable_bes_deep_cv_session) || g_switches_on(enable_bes_eshow_click_session)) {
        if (parse_bes_user_profile_response(q_ctx) != 0) {
            CDEBUG_LOG("outer bes user profile"); 
        }
    }

    if(g_switches_on(enable_intent_user_action) && intentservice_response->has_user_profile_response()){
        CDEBUG_LOG("begin to parse user_action_info in intentservice");
        parse_bes_user_action_info(q_ctx, intentservice_response->user_profile_response());
    }

    if(g_switches_on(enable_parse_operators) && intentservice_response->has_user_profile_response()){
        CDEBUG_LOG("begin to parse operators in intentservice");
        parse_operators(q_ctx, intentservice_response->user_profile_response());
    }

    // parse dmp data
    // http://icode.baidu.com/repos/baidu/im-goldengate/intentservice-interface/blob/stable:proto/uap.proto
    // UserBusinessTag http://icode.baidu.com/repos/baidu/uap-proto/interface/blob/stable:proto/uap_feature.proto
    // kaiwu dmp: http://icode.baidu.com/repos/baidu/uap-proto/dmp/blob/stable:dmp_service.proto
    if (g_switches_on(add_intent_location)) {
        if (td.src_info != NULL && td.src_info->src_params().intent_location_alive() == 1) {
            const im::goldengate::intent::sinan::LocationResponse& location_response =
                intentservice_response->location_response();
            if (parse_user_realtime_locations(location_response, q_ctx) != 0) {
                CWARNING_LOG("parse_user_realtime_locations failed");
            }
        }
    }

    if (g_switches_on(add_freq_location)) {
        const im::goldengate::intent::sinan::LocationResponse& location_response =
            intentservice_response->location_response();
        if (parse_user_freq_locations(location_response, q_ctx) != 0) {
            CWARNING_LOG("parse_user_freq_locations failed");
        }
    }

    if (g_switches_on(intent_cca_ip)) {
        if (parse_cca_iploc(intentservice_response, q_ctx) != 0) {
            CWARNING_LOG("parse_cca_iploc failed");
        }
    }

    if (g_switches_on(enable_ipdx_support_other_pidcid)) {
        if (parse_other_cca_iploc(intentservice_response, q_ctx) != 0) {
            CWARNING_LOG("parse_other_cca_iploc failed");
        }
    }

    if (g_switches_on(add_data_monitor)) {
        set_return_expids(q_ctx, intentservice_response);
    }
    const std::string& videoq_title_emb_srcids = PD()->global_params_conf->videoq_title_emb_srcids();
    const std::string& videoq_mmdict_srcids = PD()->global_params_conf->videoq_mmdict_srcids();
    if ((g_switches_on(enable_videoq_title_emb) && is_src_in_config(videoq_title_emb_srcids, src_id)) || 
        (g_switches_on(enable_videoq_mmdict) && is_src_in_config(videoq_mmdict_srcids, src_id))){
        if (parse_videoq_advs(q_ctx) != 0) {
            CWARNING_LOG("parse_videoq_advs failed");
        }
        if (g_switches_on(enable_videoq_title_emb) && is_src_in_config(videoq_title_emb_srcids, src_id)) {
            if (parse_videoq_emb(q_ctx) != 0) {
                CWARNING_LOG("parse videoq emb failed");
            }
        }
    }
    const std::string& video_agg_session_info_srcids = PD()->global_params_conf->video_agg_session_info_srcids();
    if (g_switches_on(enable_video_agg_session_feas) && is_src_in_config(video_agg_session_info_srcids, src_id)) {
        parse_video_agg_session_feas(q_ctx);
    }
    const std::string& video_entity_profile_srcid_list = PD()->global_params_conf->video_entity_profile_srcid_list();
    if (g_switches_on(enable_video_entity_profile) && is_src_in_config(video_entity_profile_srcid_list, src_id)) {
        parse_video_entity_profile(q_ctx);
    }
    if (g_switches_on(enable_video_mmdict_profile) && TD(q_ctx).is_need_video_mmdict_profile) {
        parse_video_mmdict_profile(q_ctx);
    }

    const std::string& video_content_tag_profile_srcid_list = PD()->global_params_conf->video_content_tag_profile_srcid_list();
    if (g_switches_on(enable_video_content_tag_profile) && is_src_in_config(video_content_tag_profile_srcid_list, src_id)) {
        parse_video_content_tag_profile(q_ctx);
    }

    const std::string& realtime_cuid_sequence_srcids = PD()->global_params_conf->realtime_cuid_sequence_srcids();
    if (g_switches_on(enable_realtime_cuid_sequence) && is_src_in_config(realtime_cuid_sequence_srcids, src_id)) {
        parse_realtime_cuid_sequence(q_ctx);
        CDEBUG_LOG("parse_realtime_cuid_sequence");
    }

    if (g_switches_on(enable_userid_show_control) && (!g_switches_on(enable_userid_show_control_ios) 
                    || TD(q_ctx).aspreq_data.os_id == MOB_OS_ID_IPHONE)) {
        parse_user_id_show_map(q_ctx);
        CDEBUG_LOG("enable_userid_show_control");
    }

    if (curr_ctx->_ignore_dmp == false && g_switches_on(add_new_intent)) {
        const im::goldengate::intent::DMPResponse& dmp_response = intentservice_response->dmp_response();
        curr_ctx->_intent_dmp_info = (im::goldengate::intent::DMPResponse*)&dmp_response;
        kaiwu_attr_t& kaiwu_attr = curr_ctx->_kaiwu_attr;
        if (parse_ei_query_list_info(&dmp_response, kaiwu_attr, q_ctx) != 0) {
            CWARNING_LOG("parse_ei_query_list_info failed");
        }
        if (parse_user_basic_tag(&dmp_response, kaiwu_attr, q_ctx) != 0) {
            CWARNING_LOG("parse_user_basic_tag failed");
        }
        if (parse_user_locations(&dmp_response, kaiwu_attr, q_ctx) != 0) {
            CWARNING_LOG("parse_user_locations failed");
        }
        if (parse_app_info(&dmp_response, q_ctx) != 0) {
            CWARNING_LOG("parse_app_info failed");
        }
        if (parse_looklike_crowds(dmp_response, q_ctx) != 0) {
            CWARNING_LOG("parse_looklike_crowds failed");
        }
        if (intentservice_response->has_thirdparty_response()
                && intentservice_response->thirdparty_response().has_getui()) {
            const im::goldengate::intent::GetuiResponse& getui_response =
                intentservice_response->thirdparty_response().getui();
            CDEBUG_LOG("outer adx start to get getui info");
            if ((parse_getui_info(&getui_response, q_ctx)) != 0) {
                CWARNING_LOG("parse_getui_info failed");
            }
        } else {
            CWARNING_LOG("intent service has no getui response");
        }
        if (parse_haokan_list(dmp_response, q_ctx) != 0) {
            CWARNING_LOG("parse_haokan_list failed");
        }
        if (parse_pa_kt_list(dmp_response, q_ctx) != 0) {
            CWARNING_LOG("parse_pa_kt_list failed");
        }
        if (g_switches_on(pa_add_kaiwu_query)) {
            if (parse_pa_user_query(dmp_response, q_ctx) != 0) {
                CWARNING_LOG("parse_user_query failed");
            }
        }
        return 0;
         
    }
    if (curr_ctx->_ignore_dmp == false 
            && intentservice_response->has_dmp_response()) {
        const im::goldengate::intent::DMPResponse& dmp_response = intentservice_response->dmp_response();
        uint32_t dmp_lookalike_num_limit = PD()->global_params_conf->dmp_lookalike_num_limit(); 
        uint32_t dmp_rt_tag_num_limit = PD()->global_params_conf->dmp_rt_tag_num_limit();
        kaiwu_ctx->_pa_user_profile.reserve(dmp_rt_tag_num_limit);
        kaiwu_ctx->_looklike_crowds.reserve(dmp_lookalike_num_limit);
        // 解析商业标签(含custom_id和custom_tag)
        bool loop_flag = true;
        for (uint32_t user_tag_idx = 0;
                loop_flag && user_tag_idx < dmp_response.user_business_tag_size(); ++user_tag_idx) {
            for (uint32_t tag_idx = 0;
                    loop_flag && tag_idx < dmp_response.user_business_tag(user_tag_idx).tags_size(); ++tag_idx) {
                const uap::proto::interface::UserBusinessTagItem& tag_item =
                        dmp_response.user_business_tag(user_tag_idx).tags(tag_idx);
                const uap::proto::interface::UserFeatureBasic& feature_basic = tag_item.basic();
                if (tag_item.has_property()) {
                    // 闪投标签
                    if (kaiwu_ctx->_pa_user_profile.size() < dmp_rt_tag_num_limit) {
                        kaiwu_ctx->_pa_user_profile.push_back(kaiwu::kaiwu4nad::UserProfile());
                        kaiwu::kaiwu4nad::UserProfile& pa_user_profile = kaiwu_ctx->_pa_user_profile.back();
                        pa_user_profile.set_tag_id(feature_basic.id());
                        pa_user_profile.set_weight(feature_basic.weight());
                        pa_user_profile.set_source(kaiwu::kaiwu4nad::UserProfile::SHANTOU);
                        pa_user_profile.set_timestamp(feature_basic.timestamp());
                        set_pa_user_profile_openid_property(pa_user_profile, tag_item.property());
                        CDEBUG_LOG("pa_user_profile[%s]", pa_user_profile.ShortDebugString().c_str());
                    }
                } else {
                    // 非闪投标签
                    if (kaiwu_ctx->_looklike_crowds.size() < dmp_lookalike_num_limit) {
                        kaiwu_ctx->_looklike_crowds.push_back(kaiwu::kaiwu4nad::UserProfile());
                        kaiwu::kaiwu4nad::UserProfile& looklike_crowd = kaiwu_ctx->_looklike_crowds.back();
                        looklike_crowd.set_tag_id(feature_basic.id());
                        looklike_crowd.set_weight(feature_basic.weight());
                        looklike_crowd.set_source(kaiwu::kaiwu4nad::UserProfile::LOOKALIKE);
                        CDEBUG_LOG("looklike_item[%s]", looklike_crowd.ShortDebugString().c_str());
                    }
                }
                if (!(kaiwu_ctx->_pa_user_profile.size() < dmp_rt_tag_num_limit ||
                            kaiwu_ctx->_looklike_crowds.size() < dmp_lookalike_num_limit)) {
                    loop_flag = false;
                }
            }
        }
        // 当实际大小远小于reserve值时优化性能
        std::vector<kaiwu::kaiwu4nad::UserProfile> (kaiwu_ctx->_looklike_crowds).swap(kaiwu_ctx->_looklike_crowds);
        std::vector<kaiwu::kaiwu4nad::UserProfile> (kaiwu_ctx->_pa_user_profile).swap(kaiwu_ctx->_pa_user_profile);
    }
    if (FLAGS_enable_intent_session_framework &&
            g_switches_on(enable_intent_session_framework)) {
        parse_common_profile(q_ctx, intentservice_response);
        if (g_switches_on(enable_lite_intentservice_auto_trans_fea) 
                && td.aspreq_data.adx_trans_req.has_intent_all_response()) {
            parse_common_profile(q_ctx, &(td.aspreq_data.adx_trans_req.intent_all_response()));
        }
    }
    return 0;
}

int IntentServiceProcessModule::parse_common_profile(im::remix::QueryContext* q_ctx, 
            const im::goldengate::intent::IntentAllResponse* intentservice_response) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    IntentServiceProcessQueryCtx* curr_ctx = get_self_context(q_ctx);
    CHECK_WARNING_RETURN(curr_ctx != NULL);
    CHECK_WARNING_RETURN(intentservice_response != NULL);

    if (intentservice_response->has_user_profile_response() &&
            intentservice_response->user_profile_response().has_common_profile()) {
        CDEBUG_LOG("IntentSessionFramework parse_intent_common_profile start");
        const auto& common_profile = intentservice_response->user_profile_response().common_profile();
        IntentSessionFramework::parse_intent_common_profile(common_profile, &(curr_ctx->get_intent_common_profile_res()));
    }

    return 0;
}

#define SET(field) if (intent_adv.has_##field()) { adv->set_##field(intent_adv.field()); }
void IntentServiceProcessModule::pick_adv(
        const im::goldengate::intent::Adv& intent_adv, feed::usercenter::Adv* adv) {
    SET(show_time)
    SET(eshow_time)
    SET(winfoid)
    SET(ideaid)
    SET(planid)
    SET(userid)
    SET(subject)
    SET(fdmcid)
    SET(match_type)
    SET(word)
    SET(triggered_query)
    SET(is_click)
    SET(title_sign)
    SET(brand_sign)
    SET(streaming_start_time)
    SET(streaming_end_time)
    SET(xbox_receive_ts)
    SET(duration)
    SET(refresh_state)
    SET(rank)
    SET(subject_sign)
    SET(video_id)
    SET(video_sign)
    SET(slot_duration)
    SET(eshow_ratio)
    SET(video_duration)
    SET(scroll_info)
    SET(unitid)
    SET(rec_reason_sign)
    SET(hot_tag_sign)
    SET(entity)
    SET(afd_floor)
    if (g_switches_on(enable_intentservice_eshow2click) || g_switches_on(bes_smart_crowd_freq_control)) {
        SET(click_time)
    }


    adv->mutable_mt_id()->CopyFrom(intent_adv.mt_id());
    if (g_switches_on(change_product_list)) {
        adv->mutable_pa_feed_adv_info()->mutable_product_list()->CopyFrom(
            intent_adv.product_list()); 
        CDEBUG_LOG("use res.product_list()");
    } else {
        adv->mutable_pa_feed_adv_info()->mutable_product_list()->CopyFrom(
            intent_adv.pa_feed_adv_info().product_list());
        CDEBUG_LOG("use res.pa_feed_adv_info().product_list()");
    }
    adv->mutable_csids()->CopyFrom(intent_adv.csids());
    adv->mutable_mul_entity()->CopyFrom(intent_adv.entity_list());
}
#undef SET

bool IntentServiceProcessModule::bes_expose_filter(
    const feed::usercenter::UserCenterRequest& _uc_req, const im::goldengate::intent::Adv& adv) {
    if (_uc_req.cmd() != 2 || !_uc_req.has_bes_freq_select()) {
        return false;
    }
    uint32_t freq_type = _uc_req.bes_freq_select().freq_type();
    if (freq_type == FREQ_TYPE_TU) {
        for (auto& tuapp : _uc_req.bes_freq_select().tu()) {
            if (tuapp == adv.tu()) {
                return false;
            }
        }
        CDEBUG_LOG("bes_expose not ok tu %s", adv.tu().c_str());
        return true;
    } else if (freq_type == FREQ_TYPE_APPSID) {
        for (auto& appsid : _uc_req.bes_freq_select().appsid()) {
            if (appsid == adv.app_sid()) {
                return false;
            }
        }
        CDEBUG_LOG("bes_expose not ok appsid %s", adv.app_sid().c_str());
        return true;
    }
    return false;
}

int IntentServiceProcessModule::parse_freq_session(im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    IntentServiceProcessQueryCtx* curr_ctx = get_self_context(q_ctx);
    CHECK_WARNING_RETURN(curr_ctx != NULL);
    im::goldengate::intent::IntentAllResponse* intentservice_response = curr_ctx->_intentservice_response;
    CHECK_WARNING_RETURN(intentservice_response != NULL);
 
    ThreadData& td = TD(q_ctx);
    UserCenterProcessModule* uc_module = GET_MODULE(UserCenterProcessModule);
    UserCenterProcessQueryCtx* uc_ctx =
        dynamic_cast<UserCenterProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, UserCenterProcessModule));
    CHECK_WARNING_RETURN(uc_ctx != NULL);
    aspreq_data_t* asp_req = &(td.aspreq_data);
    uint32_t src_id = asp_req->src_id[0];
    const SrcConf* src_conf = PD()->get_freq_control_src_conf(src_id);
    CHECK_WARNING_RETURN(src_conf != NULL);
    const SrcInfoDesc* src_info = PD()->get_src_info_conf(src_id);
    CHECK_STAT(src_info != NULL, -1, "src_info is null");

    uc_ctx->_freq_session.Clear();
    for (uint32_t i = 0; i < intentservice_response->behavior_response().ad_expose_list_size(); ++i) {
        const im::goldengate::intent::AdExposeInfo& expose = 
                intentservice_response->behavior_response().ad_expose_list(i);
        bool is_freq = false;
        if (!g_switches_on(bes_add_cmatch_freq_control)) {
            for (auto& freq_cm : uc_ctx->_uc_req.freq_cmatch_list()) {
                if (freq_cm == expose.cmatch()) {
                    is_freq = true;
                    break;
                }
            }
            if (is_freq == false) {
                continue;
            }
        } else {
            CDEBUG_LOG("bes_add_cmatch_freq_control not check expose_cmatch");
        }
        feed::usercenter::SrcInfo* add_src_info = uc_ctx->_freq_session.add_src_infos();
        CHECK_FATAL_RETURN(add_src_info);
        add_src_info->set_cmatch(expose.cmatch());
        for (uint32_t j = 0; j < expose.advs_size(); ++j) {
            if (g_switches_on(bes_fix_freq_control)) {
                if (expose.advs(j).is_click() == false && (expose.advs(j).is_expose() == false ||
                    bes_expose_filter(uc_ctx->_uc_req, expose.advs(j)))) {
                    CDEBUG_LOG("parse_freq_session bes_fix_freq_control not click continue");
                    continue;
                }
                CDEBUG_LOG("parse_freq_session bes_fix_freq_control click not continue");
            } else if (g_switches_on(enable_intentservice_eshow2click) || g_switches_on(bes_smart_crowd_freq_control)) {
                if ((expose.advs(j).is_click() == false && expose.advs(j).is_expose() == false) ||
                    bes_expose_filter(uc_ctx->_uc_req, expose.advs(j))) {
                    continue;
                }
            } else {
                if (expose.advs(j).is_expose() == false || bes_expose_filter(uc_ctx->_uc_req, expose.advs(j))) {
                    continue;
                }
            }
            feed::usercenter::Adv* adv = add_src_info->add_advs();
            if (adv == NULL) {
                continue;
            }
            pick_adv(expose.advs(j), adv);
            if (adv->has_subject_sign()) {
                bsl::string str_temp;
                str_temp.clear();
                str_temp.appendf("%lu", adv->subject_sign());
                adv->set_subject(str_temp.c_str());
                CDEBUG_LOG("subject_sign[%lu] trans to subject[%s]",
                        adv->subject_sign(), adv->subject().c_str());
            }
            uint32_t is_low_quality_control = 0;
            if (src_conf->has_is_low_quality_control()) {
                is_low_quality_control = src_conf->is_low_quality_control();
            }   
            if (is_low_quality_control && adv->has_is_click() && adv->is_click()) {
                uc_ctx->_freq_click_cnt++;
            }
            if (adv->has_is_click() && adv->is_click() && adv->has_unitid()) {
                uint64_t unitid = adv->unitid();
                td.clk_unitid_set.insert(to_string(unitid));
            }
            feed::usercenter::Pv* pv = add_src_info->add_pvs();
            if (pv == NULL) {
                continue;
            }
            pv->set_query(expose.advs(j).query());
            pv->set_search_time(expose.advs(j).show_time());
            CDEBUG_LOG("add %u adv %s add pv %s", is_low_quality_control, 
                adv->ShortDebugString().c_str(), pv->ShortDebugString().c_str());
        }
    }
    return 0;
}
int IntentServiceProcessModule::parse_asp_show_session(im::remix::QueryContext* q_ctx, uint32_t cmd) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    IntentServiceProcessQueryCtx* curr_ctx = get_self_context(q_ctx);
    CHECK_WARNING_RETURN(curr_ctx != NULL);
    im::goldengate::intent::IntentAllResponse* intentservice_response = curr_ctx->_intentservice_response;
    CHECK_WARNING_RETURN(intentservice_response != NULL);
 
    ThreadData& td = TD(q_ctx);
    UserCenterProcessModule* uc_module = GET_MODULE(UserCenterProcessModule);
    UserCenterProcessQueryCtx* uc_ctx =
        dynamic_cast<UserCenterProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, UserCenterProcessModule));
    CHECK_WARNING_RETURN(uc_ctx != NULL);
    uc_ctx->_asp_show_session.Clear();

    for (uint32_t i = 0; i < intentservice_response->behavior_response().ad_expose_list_size(); ++i) {
        const im::goldengate::intent::AdExposeInfo& expose = intentservice_response->behavior_response().ad_expose_list(i);
        bool is_show = false;
        for (auto& freq_cm : uc_ctx->_uc_req.show_cmatch_list()) {
            if (freq_cm == expose.cmatch()) {
                is_show = true;
                break;
            }
        }
        if (is_show == false) {
            continue;
        }
        for (uint32_t j = 0; j < expose.advs_size(); ++j) {
            if (cmd == 1 && expose.advs(j).is_show() == false) {
                continue;
            }
            if (cmd == 2 && expose.advs(j).is_show() == false && expose.advs(j).is_expose() == false) {
                continue;
            }
            feed::usercenter::ShowAdv *show_adv = uc_ctx->_asp_show_session.add_show_adv();
            CHECK_FATAL_RETURN(show_adv);
            show_adv->set_cmatch(expose.cmatch());
            if (expose.advs(j).is_expose()) {
                show_adv->set_is_eshow(1);
            }
            #define SET(f1, f2) if (expose.advs(j).has_##f1()) { show_adv->set_##f2(expose.advs(j).f1()); }
            SET(ideaid, idea_id)
            SET(winfoid, winfo_id)
            SET(planid, plan_id)
            SET(match_type, match_type)
            SET(show_time, show_time)
            SET(eshow_time, eshow_time)
            SET(unitid, unit_id)
            SET(userid, user_id)
            SET(ftype, ftype)
            #undef SET
            CDEBUG_LOG("get show_adv %s", show_adv->ShortDebugString().c_str());
        }
    }
    return 0;
}

int IntentServiceProcessModule::parse_user_id_show_map(im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    IntentServiceProcessQueryCtx* curr_ctx = get_self_context(q_ctx);
    CHECK_WARNING_RETURN(curr_ctx != NULL);
    im::goldengate::intent::IntentAllResponse* intentservice_response = curr_ctx->_intentservice_response;
    CHECK_WARNING_RETURN(intentservice_response != NULL);
 
    ThreadData& td = TD(q_ctx);

    const std::string& userid_show_control_cmatches = PD()->global_params_conf->userid_show_control_cmatches();
    td.userid_show_control_cmatches.clear();
    if (!parse_string_into_uint_set(userid_show_control_cmatches, td.userid_show_control_cmatches)) {
        CWARNING_LOG("userid_show_control_cmatches parse_failed[%s]", userid_show_control_cmatches.c_str());
        return -1;
    }

    for (uint32_t i = 0; i < intentservice_response->behavior_response().ad_expose_list_size(); ++i) {
        const im::goldengate::intent::AdExposeInfo& expose = intentservice_response->behavior_response().ad_expose_list(i);

        // 只处理支持的match流量
        if (td.userid_show_control_cmatches.find(expose.cmatch()) == td.userid_show_control_cmatches.end()) {
            continue;
        }

        for (auto& intent_adv: expose.advs()) {
    
            if (intent_adv.is_expose() == false) {
                continue;
            }

            if (!intent_adv.has_userid()) {
                continue;
            }
            
            td.userid_adv_show_map[intent_adv.userid()]++;
            CDEBUG_LOG("enable_userid_show_control user_id[%u], expose", intent_adv.userid());
        }
    }
    return 0;
}

bool sort_adv_by_time(const im::goldengate::intent::Adv* x, const im::goldengate::intent::Adv* y) {
    return x->eshow_time() < y->eshow_time();
}

int IntentServiceProcessModule::parse_agg_session_info(im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    IntentServiceProcessQueryCtx* curr_ctx = get_self_context(q_ctx);
    CHECK_WARNING_RETURN(curr_ctx != NULL);
    im::goldengate::intent::IntentAllResponse* intentservice_response = curr_ctx->_intentservice_response;
    CHECK_WARNING_RETURN(intentservice_response != NULL);
 
    ThreadData& td = TD(q_ctx);
    UserCenterProcessModule* uc_module = GET_MODULE(UserCenterProcessModule);
    UserCenterProcessQueryCtx* uc_ctx =
        dynamic_cast<UserCenterProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, UserCenterProcessModule));
    CHECK_WARNING_RETURN(uc_ctx != NULL);
    uint32_t agg_session_info_time_truncate = PD()->global_params_conf->agg_session_info_time_truncate();
    uint32_t sess_info_size = PD()->global_params_conf->sess_info_size();
    uc_ctx->_agg_session_info.Clear();
    std::vector<const im::goldengate::intent::Adv*> adv_vec;
    adv_vec.reserve(sess_info_size);
    for (uint32_t i = 0; i < intentservice_response->behavior_response().ad_expose_list_size(); ++i) {
        const im::goldengate::intent::AdExposeInfo& expose = intentservice_response->behavior_response().ad_expose_list(i);
        bool is_sess = false;
        for (auto& freq_cm : uc_ctx->_uc_req.sess_cmatch_list()) {
            CDEBUG_LOG("huojunyi session 666 check[%lu]", freq_cm);
            if (freq_cm == expose.cmatch()) {
                is_sess = true;
                break;
            }
        }
        if (is_sess == false) {
            continue;
        }
        for (uint32_t j = 0; j < expose.advs_size(); ++j) {
            if (expose.advs(j).is_expose() == false 
                || (expose.advs(j).eshow_time() + agg_session_info_time_truncate < td.feedas_cur_time)) {
                continue;
            }
            adv_vec.push_back(&expose.advs(j));
        }
    }
    std::sort(adv_vec.rbegin(), adv_vec.rend(), sort_adv_by_time);
    if (adv_vec.size() > sess_info_size) {
        adv_vec.resize(sess_info_size);
    }
    for (uint32_t i = 0; i < adv_vec.size(); ++i) {
        const im::goldengate::intent::Adv* adv = adv_vec[i];
        if (adv == NULL) {
            continue;
        }
        feed::usercenter::SessionItem* item = uc_ctx->_agg_session_info.mutable_sess_info()->add_items();
        CHECK_FATAL_RETURN(item);
        item->set_ideaid(adv->ideaid());
        item->set_userid(adv->userid());
        item->set_eshow_time(adv->eshow_time() * 1000);
        if (!g_switches_on(add_unitid_to_session)) {
            item->set_show_time(adv->show_time() * 1000);
        }
        if (adv->is_click()) {
            item->set_click(1);
            item->set_click_time(adv->click_time());
        }
        char tmp_buf[UTF_TO_GBK_BUFF_SIZE] = {'\0'};
        char brand_str[UTF_TO_GBK_BUFF_SIZE] = {'\0'};
        snprintf(brand_str, sizeof(brand_str), "%s", adv->brand().c_str());
        TRANS_STR_TO_GBK(tmp_buf, brand_str); 
        CDEBUG_LOG("brand %s to str %s", adv->brand().c_str(), brand_str);
        item->set_brand(brand_str);
        if (adv->has_trade2()) {
            item->set_trade2(adv->trade2());
        }
        if(g_switches_on(add_interest_meg_trade_to_session)){
           if(adv->has_trade1_meg()) {
               item->set_trade1_meg(adv->trade1_meg());
           }
           CDEBUG_LOG("add trade1_meg to agg_session_info [%lu]", adv->trade1_meg());
           if(adv->has_feed_ad_interest_tag()) {
               item->set_feed_ad_interest_tag(adv->feed_ad_interest_tag());
           }
           CDEBUG_LOG("add feed_ad_interest_tag to agg_session_info [%s]", adv->feed_ad_interest_tag().c_str()); 
        }
        if(g_switches_on(add_ad_entity_to_session)){
           if(adv->has_entity()) {
               item->set_entity(adv->entity());
               CDEBUG_LOG("add ad_entity to agg_session_info [%s]", adv->entity().c_str());
           }
        }
         
        if (g_switches_on(add_unitid_to_session)) {
            if (adv->has_unitid()) {
                item->set_unitid(adv->unitid());
                CDEBUG_LOG("add unitid to agg_session_info [%lu]", adv->unitid());
            }
        }
        CDEBUG_LOG("add agg_session_info %s", item->ShortDebugString().c_str());
    }
    return 0;
}
bool sort_video_agg_session_adv(const std::pair<const im::goldengate::intent::Adv*, uint32_t>& x, const std::pair<const im::goldengate::intent::Adv*, uint32_t>& y) {
    return x.first->show_time() < y.first->show_time();
}
int IntentServiceProcessModule::video_agg_session_setadv(feed::usercenter::SessionItem* item, const im::goldengate::intent::Adv* adv) {
    CHECK_WARNING_RETURN(item != NULL);
    CHECK_WARNING_RETURN(adv != NULL);
    item->set_ideaid(adv->ideaid());
    item->set_userid(adv->userid());
    item->set_eshow_time(adv->eshow_time() * 1000);
    item->set_show_time(adv->show_time() * 1000);
    if (adv->has_play_timestamp()) {
        item->set_play_timestamp(adv->play_timestamp());
    }
    if (adv->has_play_time()) {
        item->set_play_time(adv->play_time());
    }
    if (adv->has_video_time()) {
        item->set_video_time(adv->video_time());
    }
    if (adv->is_click()) {
        item->set_click(1);
        item->set_click_time(adv->click_time());
    }
    if (adv->has_brand()) {
        item->set_brand(adv->brand());
    }
    if (adv->mt_id_size() > 0) {
        bsl::string mtid;
        for (int idx = 0; idx < adv->mt_id_size(); ++idx){
            if (idx == 0) {
                mtid.appendf("%u", adv->mt_id(idx));
            } else {
                mtid.appendf("#%u", adv->mt_id(idx));
            }
        }
        item->set_mt_id(mtid.c_str());
    }

    const NewMegUserTrade::ValueType* trade_dict = NewMegUserTrade::seek(adv->userid());
    if (trade_dict != NULL) {
        item->set_trade1(trade_dict->trade1());
        item->set_trade2(trade_dict->trade2());
        CDEBUG_LOG("video_agg_session_setadv get trade1[%u] trade2[%u] for useid[%lu]",
                trade_dict->trade1(), trade_dict->trade2(), adv->userid());
    }

    if(g_switches_on(add_interest_meg_trade_to_session)){
        if(adv->has_trade1_meg()) {
            item->set_trade1_meg(adv->trade1_meg());
        }
        CDEBUG_LOG("add trade1_meg to agg_session_info [%lu]", adv->trade1_meg());
        if(adv->has_feed_ad_interest_tag()) {
            item->set_feed_ad_interest_tag(adv->feed_ad_interest_tag());
        }
        CDEBUG_LOG("add feed_ad_interest_tag to agg_session_info [%s]", adv->feed_ad_interest_tag().c_str()); 
    }
    CDEBUG_LOG("add video_agg_session_info %s", item->ShortDebugString().c_str());
    return 0;
}
int IntentServiceProcessModule::parse_video_agg_session_info(im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    IntentServiceProcessQueryCtx* curr_ctx = get_self_context(q_ctx);
    CHECK_WARNING_RETURN(curr_ctx != NULL);
    im::goldengate::intent::IntentAllResponse* intentservice_response = curr_ctx->_intentservice_response;
    CHECK_WARNING_RETURN(intentservice_response != NULL);
 
    ThreadData& td = TD(q_ctx);
    UserCenterProcessModule* uc_module = GET_MODULE(UserCenterProcessModule);
    UserCenterProcessQueryCtx* uc_ctx =
        dynamic_cast<UserCenterProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, UserCenterProcessModule));
    CHECK_WARNING_RETURN(uc_ctx != NULL);
    uint32_t video_agg_session_info_time_truncate = PD()->global_params_conf->video_agg_session_info_time_truncate();
    uint32_t video_sess_info_size = PD()->global_params_conf->video_sess_info_size();
    uc_ctx->_agg_session_info.Clear();
    uc_ctx->_agg_session_info.mutable_sess_info()->set_cur_time(td.feedas_cur_time * 1000);
    //(adv, cmatch)
    std::vector<std::pair<const im::goldengate::intent::Adv*, uint32_t>> adv_vec;
    adv_vec.reserve(video_sess_info_size);
    for (uint32_t i = 0; i < intentservice_response->behavior_response().ad_expose_list_size(); ++i) {
        const im::goldengate::intent::AdExposeInfo& expose = intentservice_response->behavior_response().ad_expose_list(i);
        bool is_sess = false;
        for (auto& freq_cm : uc_ctx->_uc_req.sess_cmatch_list()) {
            if (freq_cm == expose.cmatch()) {
                is_sess = true;
                break;
            }
        }
        if (is_sess == false) {
            CDEBUG_LOG("cmatch[%u] not in sess_cmatch_list, skip it", expose.cmatch());
            continue;
        }
        for (uint32_t j = 0; j < expose.advs_size(); ++j) {
            if (expose.advs(j).is_expose() == false 
                || ((expose.advs(j).show_time() + video_agg_session_info_time_truncate < td.feedas_cur_time) && 
                (expose.advs(j).eshow_time() + video_agg_session_info_time_truncate < td.feedas_cur_time))) {
                continue;
            }
            adv_vec.emplace_back(std::make_pair(&expose.advs(j), expose.cmatch()));
        }
    }
    std::sort(adv_vec.rbegin(), adv_vec.rend(), sort_video_agg_session_adv);
    if (adv_vec.size() > video_sess_info_size) {
        adv_vec.resize(video_sess_info_size);
    }
    CDEBUG_LOG("parse_video_agg_session_info get adv nums[%u]", (uint32_t)adv_vec.size());
    for (uint32_t i = 0; i < adv_vec.size(); ++i) {
        const im::goldengate::intent::Adv* adv = adv_vec[i].first;
        uint32_t cmatch = adv_vec[i].second;
        if (adv == NULL) {
            continue;
        }
        feed::usercenter::SessionItem* item = uc_ctx->_agg_session_info.mutable_sess_info()->add_items();
        CHECK_FATAL_RETURN(item);
        item->set_cmatch(cmatch);
        video_agg_session_setadv(item, adv);
    }
    return 0;
}

void set_splay_profile_map(std::map<uint32_t, SplayProfileItem>& profile_map, uint32_t key, uint32_t play_time) {
    if (profile_map.find(key) == profile_map.end()) {
        SplayProfileItem item(key, 0, 0, 3, 10);
        profile_map[key] = item;
    }
    if (play_time <= 2) {
        profile_map[key].add_splay();
    } else {
        profile_map[key].add_show();
    }
}
bool sort_splay_profile(const SplayProfileItem* x, const SplayProfileItem* y) {
    return x->get_score() > y->get_score();
}
void get_splay_profile(std::map<uint32_t, SplayProfileItem>& tMap, bsl::string& profile_string){  
    std::vector<SplayProfileItem*> tVector;
    for (std::map<uint32_t, SplayProfileItem>::iterator curr = tMap.begin(); curr != tMap.end(); ++curr){
        tVector.push_back(&(curr->second));
    }
    std::sort(tVector.begin(), tVector.end(), sort_splay_profile);
    if (tVector.size() > VIDEO_SESSION_MAX_NUMS) {
        tVector.resize(VIDEO_SESSION_MAX_NUMS);
    }
    for (size_t i = 0; i < tVector.size(); ++i) {
        SplayProfileItem* item = tVector[i];
        if (i == 0) {
            profile_string.appendf("%u:%u-%u", item->key, item->show, item->splay);
        } else {
            profile_string.appendf(",%u:%u-%u", item->key, item->show, item->splay);
        }
    }
}
int IntentServiceProcessModule::parse_splay_profile(const std::vector<const im::goldengate::intent::Adv*>& adv_vec, im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    ThreadData& td = TD(q_ctx);
    uint32_t show_times = 0;
    uint32_t splay_times = 0;
    uint32_t play0s_nums = 0;
    uint32_t play1s_nums = 0;
    uint32_t play2s_nums = 0;
    uint32_t play3s_5snums = 0;
    uint32_t play6s_10snums = 0;
    uint32_t morethen_10snums = 0;
    std::map<uint32_t, SplayProfileItem> mtid_profile_map;
    std::map<uint32_t, SplayProfileItem> trade2_profile_map;
    for (size_t i = 0; i < adv_vec.size(); ++i) {
        const im::goldengate::intent::Adv* adv = adv_vec[i];
        if (!adv->has_play_time() || !adv->has_video_time() || adv->video_time() <= 0) {
            continue;
        }
        show_times += 1;
        if (adv->play_time() <= 2) {
            splay_times += 1;
        }
        if (adv->play_time() == 0) {
            play0s_nums += 1;
        } else if (adv->play_time() == 1) {
            play1s_nums += 1;
        } else if (adv->play_time() == 2) {
            play2s_nums += 1;
        } else if (adv->play_time() >= 3 && adv->play_time() <= 5) {
            play3s_5snums += 1;
        } else if (adv->play_time() >= 6 && adv->play_time() <= 10) {
            play6s_10snums += 1;
        } else {
            morethen_10snums += 1;
        }
        for (uint32_t idx = 0; idx < adv->mt_id_size(); ++idx) {
            uint32_t mt_id = adv->mt_id(idx);
            set_splay_profile_map(mtid_profile_map, mt_id, adv->play_time());
        }
        const NewMegUserTrade::ValueType* res_meg_trade = NewMegUserTrade::seek(adv->userid());
        if (res_meg_trade != NULL) {
            uint32_t trade2 = res_meg_trade->trade2();
            set_splay_profile_map(trade2_profile_map, trade2, adv->play_time());
            if (td.rt_trade2_playtimes_map[trade2].size() < VIDEO_SESSION_MAX_NUMS) {
                td.rt_trade2_playtimes_map[trade2].emplace_back(adv->play_time());
            }
        }
        if (adv->has_brand_sign()) {
            uint64_t brand_sign = adv->brand_sign();
            if (td.rt_brandsign_playtimes_map[brand_sign].size() < VIDEO_SESSION_MAX_NUMS) {
                td.rt_brandsign_playtimes_map[brand_sign].emplace_back(adv->play_time());
            }
        }
    }
    if (!mtid_profile_map.empty()) {
        get_splay_profile(mtid_profile_map, td.splay_mt_id_profile_8hour);
        CDEBUG_LOG("get splay_mt_id_profile_8hour[%s]", td.splay_mt_id_profile_8hour.c_str());
    }
    if (!trade2_profile_map.empty()) {
        get_splay_profile(trade2_profile_map, td.splay_trade2_profile_8hour);
        CDEBUG_LOG("get splay_trade2_profile_8hour[%s]", td.splay_trade2_profile_8hour.c_str());
    }
    td.splay_total_profile_8hour.appendf("%u-%u", show_times, splay_times);
    CDEBUG_LOG("get splay_total_profile_8hour[%s]", td.splay_total_profile_8hour.c_str());
    td.splay_bucket_nums.appendf("1_%u,2_%u,3_%u,4_%u,5_%u,6_%u", play0s_nums, play1s_nums, play2s_nums, 
        play3s_5snums, play6s_10snums, morethen_10snums);
    CDEBUG_LOG("get splay_bucket_nums[%s]", td.splay_bucket_nums.c_str());
    return 0;
}

int IntentServiceProcessModule::video_agg_session_getfeas(const std::vector<const im::goldengate::intent::Adv*>& adv_vec, im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    ThreadData& td = TD(q_ctx);
    td.rt_play_time_list.clear();
    td.rt_play_ratio_list.clear();
    td.rt_expose_tonow_list.clear();
    td.rt_time_tonow_list.clear();
    td.rt_nums_tonow_list.clear();
    td.rt_full_stat_list.clear();
    td.rt_clk_userid_list.clear();
    td.has_video_session_feas = true;
    std::vector<uint32_t> play_time_list;
    std::vector<uint32_t> play_ratio_list;
    std::vector<uint32_t> expose_tonow_list;
    std::vector<uint32_t> full_stat_list;
    std::vector<uint64_t> clk_userid_list;
    const std::vector<uint32_t> ttl_array = {900, 1800, 3600, 7200, 14400, 28800};
    //last is kuaihua nums
    std::vector<uint32_t> nums_tonow_list = {0, 0, 0, 0, 0, 0, 0};
    CHECK_WARNING_RETURN(ttl_array.size() + 1 == nums_tonow_list.size());
    int show_to_now = -1;
    int eplay_to_now = -1;
    int clk_to_now = -1;
    int kuaihua_to_now = -1;
    uint32_t video_nums = 0;
    for (int i = 0; i < adv_vec.size(); ++i) {
        const im::goldengate::intent::Adv* adv = adv_vec[i];
        uint32_t expose_to_now = td.feedas_cur_time - adv->eshow_time();
        if (adv->has_play_time() && adv->has_video_time() && adv->video_time() > 0){
            // video ad;
            video_nums += 1;
            if (play_time_list.size() < VIDEO_SESSION_MAX_NUMS) {
                play_time_list.emplace_back(adv->play_time());
            }
            if (play_ratio_list.size() < VIDEO_SESSION_MAX_NUMS) {
                uint32_t play_ratio = (uint32_t)(adv->play_time() * 100.0 / adv->video_time());
                play_ratio_list.emplace_back(play_ratio);
            }
            if (full_stat_list.size() < VIDEO_SESSION_MAX_NUMS) {
                uint32_t full_stat = 0;
                if (adv->is_click()) {
                    full_stat |= VIDEO_SESSION_IS_CLICK;
                }
                if ((adv->play_time() >= 10) || ((float)adv->play_time()/(float)adv->video_time()) >= 0.95) {
                    full_stat |= VIDEO_SESSION_IS_EPLAY;
                }
                if (adv->play_time() <= 3) {
                    full_stat |= VIDEO_SESSION_IS_KUAIHUA;
                }
                full_stat_list.emplace_back(full_stat);
            }
            if (adv->play_time() <= 3) {
                if (kuaihua_to_now < 0 ) {
                    kuaihua_to_now = expose_to_now / 60;
                }
                if (expose_to_now < 3600) {
                    nums_tonow_list[ttl_array.size()] += 1;
                }
            }
            if (eplay_to_now < 0 && ((adv->play_time() >= 10) || 
                ((float)adv->play_time()/(float)adv->video_time()) >= 0.95)) {
                eplay_to_now = expose_to_now / 60;
            }
        } 
        if (expose_tonow_list.size() < VIDEO_SESSION_MAX_NUMS) {
            expose_tonow_list.emplace_back(expose_to_now / 60);
        }
        if (clk_userid_list.size() < VIDEO_SESSION_MAX_NUMS && adv->is_click()) {
            clk_userid_list.emplace_back(adv->userid());
        }
        for (int ttl_index = 0; ttl_index < ttl_array.size(); ++ttl_index) {
            if (expose_to_now <= ttl_array[ttl_index]) {
                nums_tonow_list[ttl_index] += 1;
            }
        }
        if (show_to_now < 0) {
            show_to_now = expose_to_now / 60;
        }
        if (clk_to_now < 0 && adv->is_click()) {
            clk_to_now = expose_to_now / 60;
        }
    }
    CDEBUG_LOG("add video_agg_secession_video_len monitor: [%u]", video_nums);
    ubmonitor::monitor_record_general_value(q_ctx, video_nums * 1.0, "video_agg_secession_video_len", "video_agg_secession");
    td.rt_time_tonow_list.appendf("s_%d,e_%d,c_%d,k_%d", show_to_now, eplay_to_now, 
    clk_to_now, kuaihua_to_now);
    parse_uint32_vector_into_string_withindex(play_time_list, td.rt_play_time_list);
    parse_uint32_vector_into_string_withindex(play_ratio_list, td.rt_play_ratio_list);
    parse_uint32_vector_into_string_withindex(expose_tonow_list, td.rt_expose_tonow_list);
    parse_uint32_vector_into_string_withindex(full_stat_list, td.rt_full_stat_list);
    parse_uint32_vector_into_string_withindex(nums_tonow_list, td.rt_nums_tonow_list);
    parse_uint64_vector_into_string(clk_userid_list, td.rt_clk_userid_list);
    CDEBUG_LOG("video_agg_session_getfeas:rt_time_tonow_list[%s],"
    "rt_play_time_list[%s],rt_play_ratio_list[%s],rt_expose_tonow_list[%s],"
    "rt_full_stat_list[%s],rt_nums_tonow_list[%s],rt_clk_userid_list[%s]", td.rt_time_tonow_list.c_str(),
    td.rt_play_time_list.c_str(), td.rt_play_ratio_list.c_str(), td.rt_expose_tonow_list.c_str(), td.rt_full_stat_list.c_str(),
    td.rt_nums_tonow_list.c_str(), td.rt_clk_userid_list.c_str());
    return 0;
}

// cuid sequential
int IntentServiceProcessModule::realtime_cuid_sequence_getfeas(const std::vector<const im::goldengate::intent::Adv*>& adv_vec, im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    ThreadData& td = TD(q_ctx);
    for (int i = 0; i < adv_vec.size(); ++i) {
        const im::goldengate::intent::Adv* adv = adv_vec[i];
        uint32_t is_click = adv->is_click();
        auto it = td.realtime_subject_eshow_sequence_map.find(adv->subject());
        if (it == td.realtime_subject_eshow_sequence_map.end()) {
            td.realtime_subject_eshow_sequence_map.insert({adv->subject(), 1});
        } else {
            it->second = (it->second << 1) & 0x3FFFFFFF | 1;
        }
        it = td.realtime_subject_click_sequence_map.find(adv->subject());
        if (it == td.realtime_subject_click_sequence_map.end()) {
            td.realtime_subject_click_sequence_map.insert({adv->subject(), is_click});
        } else {
            it->second = (it->second << 1) & 0x3FFFFFFF | is_click;
        }
        if (adv->entity_list_size() > 0) {
            it = td.realtime_entity_eshow_sequence_map.find(adv->entity_list(0));
            if (it == td.realtime_entity_eshow_sequence_map.end()) {
                td.realtime_entity_eshow_sequence_map.insert({adv->entity_list(0), 1});
            } else {
                it->second = (it->second << 1) & 0x3FFFFFFF | 1;
            }
            it = td.realtime_entity_click_sequence_map.find(adv->entity_list(0));
            if (it == td.realtime_entity_click_sequence_map.end()) {
                td.realtime_entity_click_sequence_map.insert({adv->entity_list(0), is_click});
            } else {
                it->second = (it->second << 1) & 0x3FFFFFFF | is_click;
            }
        }
        it = td.realtime_brand_eshow_sequence_map.find(adv->brand());
        if (it == td.realtime_brand_eshow_sequence_map.end()) {
            td.realtime_brand_eshow_sequence_map.insert({adv->brand(), 1});
        } else {
            it->second = (it->second << 1) & 0x3FFFFFFF | 1;
        }
        it = td.realtime_brand_click_sequence_map.find(adv->brand());
        if (it == td.realtime_brand_click_sequence_map.end()) {
            td.realtime_brand_click_sequence_map.insert({adv->brand(), is_click});
        } else {
            it->second = (it->second << 1) & 0x3FFFFFFF | is_click;
        }
    }

    CDEBUG_LOG("realtime_cuid_sequence_getfeas");
    return 0;
}

int IntentServiceProcessModule::parse_video_entity_profile(im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    IntentServiceProcessQueryCtx* curr_ctx = get_self_context(q_ctx);
    CHECK_WARNING_RETURN(curr_ctx != NULL);
    im::goldengate::intent::IntentAllResponse* intentservice_response = curr_ctx->_intentservice_response;
    CHECK_WARNING_RETURN(intentservice_response != NULL);
    ThreadData& td = TD(q_ctx);

    if (intentservice_response->has_user_profile_response() &&
            intentservice_response->user_profile_response().has_feed_video_entity_profile()) {
        const im::goldengate::intent::FeedVideoEntityProfile& feed_video_entity_profile = intentservice_response->user_profile_response().feed_video_entity_profile();
        td.video_entity_profile.not_click_subject_seq_week = feed_video_entity_profile.not_click_subject_seq_week();
        td.video_entity_profile.click_subject_seq_week = feed_video_entity_profile.click_subject_seq_week();
        td.video_entity_profile.not_conv_subject_seq_week = feed_video_entity_profile.not_conv_subject_seq_week();
        td.video_entity_profile.conv_subject_seq_week = feed_video_entity_profile.conv_subject_seq_week();
        td.video_entity_profile.not_click_entity_seq_week = feed_video_entity_profile.not_click_entity_seq_week();
        td.video_entity_profile.click_entity_seq_week = feed_video_entity_profile.click_entity_seq_week();
        td.video_entity_profile.not_conv_entity_seq_week = feed_video_entity_profile.not_conv_entity_seq_week();
        td.video_entity_profile.conv_entity_seq_week = feed_video_entity_profile.conv_entity_seq_week();
        td.video_entity_profile.not_click_brand_seq_week = feed_video_entity_profile.not_click_brand_seq_week();
        td.video_entity_profile.click_brand_seq_week = feed_video_entity_profile.click_brand_seq_week();
        td.video_entity_profile.not_conv_brand_seq_week = feed_video_entity_profile.not_conv_brand_seq_week();
        td.video_entity_profile.conv_brand_seq_week = feed_video_entity_profile.conv_brand_seq_week();

        CDEBUG_LOG("parse_video_entity_profile: %s", feed_video_entity_profile.ShortDebugString().c_str());
    }
    return 0;
}

int IntentServiceProcessModule::parse_video_mmdict_profile(im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    IntentServiceProcessQueryCtx* curr_ctx = get_self_context(q_ctx);
    CHECK_WARNING_RETURN(curr_ctx != NULL);
    im::goldengate::intent::IntentAllResponse* intentservice_response = curr_ctx->_intentservice_response;
    CHECK_WARNING_RETURN(intentservice_response != NULL);
    ThreadData& td = TD(q_ctx);
 
    if (intentservice_response->has_user_profile_response() &&
            intentservice_response->user_profile_response().has_feed_video_mmdict_profile()) {
        const int video_mmdict_profile_size = PD()->global_params_conf->video_mmdict_profile_size();
 
        const im::goldengate::intent::FeedVideoMMdictProfile& feed_video_mmdict_profile = intentservice_response->user_profile_response().feed_video_mmdict_profile();
        parse_video_mmdict_profile_map(feed_video_mmdict_profile.title_mmdict_cluster(), video_mmdict_profile_size, td.video_mmdict_profile.title_mmdict_cluster_map);
        parse_video_mmdict_profile_map(feed_video_mmdict_profile.title_mmdict_first_cluster(), video_mmdict_profile_size, td.video_mmdict_profile.title_mmdict_first_cluster_map);
        parse_video_mmdict_profile_map(feed_video_mmdict_profile.title_mmdict_second_cluster(), video_mmdict_profile_size, td.video_mmdict_profile.title_mmdict_second_cluster_map);
        parse_video_mmdict_profile_map(feed_video_mmdict_profile.title_mmdict_third_cluster(), video_mmdict_profile_size, td.video_mmdict_profile.title_mmdict_third_cluster_map);
        parse_video_mmdict_profile_map(feed_video_mmdict_profile.title_mmdict_fourth_cluster(), video_mmdict_profile_size, td.video_mmdict_profile.title_mmdict_fourth_cluster_map);
        parse_video_mmdict_profile_map(feed_video_mmdict_profile.url_mmdict_cluster(), video_mmdict_profile_size, td.video_mmdict_profile.url_mmdict_cluster_map);
        parse_video_mmdict_profile_map(feed_video_mmdict_profile.url_mmdict_first_cluster(), video_mmdict_profile_size, td.video_mmdict_profile.url_mmdict_first_cluster_map);
        parse_video_mmdict_profile_map(feed_video_mmdict_profile.url_mmdict_second_cluster(), video_mmdict_profile_size, td.video_mmdict_profile.url_mmdict_second_cluster_map);
        parse_video_mmdict_profile_map(feed_video_mmdict_profile.url_mmdict_third_cluster(), video_mmdict_profile_size, td.video_mmdict_profile.url_mmdict_third_cluster_map);
        parse_video_mmdict_profile_map(feed_video_mmdict_profile.url_mmdict_fourth_cluster(), video_mmdict_profile_size, td.video_mmdict_profile.url_mmdict_fourth_cluster_map);
        parse_video_mmdict_profile_map(feed_video_mmdict_profile.title_url_mmdict_cluster(), video_mmdict_profile_size, td.video_mmdict_profile.title_url_mmdict_cluster_map);
 
        td.video_mmdict_profile.title_mmdict_cluster_session = feed_video_mmdict_profile.title_mmdict_cluster_session();
        td.video_mmdict_profile.title_mmdict_first_cluster_session = feed_video_mmdict_profile.title_mmdict_first_cluster_session();
        td.video_mmdict_profile.title_mmdict_second_cluster_session = feed_video_mmdict_profile.title_mmdict_second_cluster_session();
        td.video_mmdict_profile.title_mmdict_third_cluster_session = feed_video_mmdict_profile.title_mmdict_third_cluster_session();
        td.video_mmdict_profile.title_mmdict_fourth_cluster_session = feed_video_mmdict_profile.title_mmdict_fourth_cluster_session();
        td.video_mmdict_profile.url_mmdict_cluster_session = feed_video_mmdict_profile.url_mmdict_cluster_session();
        td.video_mmdict_profile.url_mmdict_first_cluster_session = feed_video_mmdict_profile.url_mmdict_first_cluster_session();
        td.video_mmdict_profile.url_mmdict_second_cluster_session = feed_video_mmdict_profile.url_mmdict_second_cluster_session();
        td.video_mmdict_profile.url_mmdict_third_cluster_session = feed_video_mmdict_profile.url_mmdict_third_cluster_session();
        td.video_mmdict_profile.url_mmdict_fourth_cluster_session = feed_video_mmdict_profile.url_mmdict_fourth_cluster_session();
        td.video_mmdict_profile.title_url_mmdict_cluster_session = feed_video_mmdict_profile.title_url_mmdict_cluster_session();
        td.video_mmdict_profile.title_mmdict_cluster_profile = feed_video_mmdict_profile.title_mmdict_cluster_profile();
        td.video_mmdict_profile.url_mmdict_cluster_profile = feed_video_mmdict_profile.url_mmdict_cluster_profile();
 
        CDEBUG_LOG("parse_video_mmdict_profile: %s", feed_video_mmdict_profile.ShortDebugString().c_str());
    }
    return 0;
}

void IntentServiceProcessModule::parse_video_mmdict_profile_map(const ::google::protobuf::RepeatedPtrField< ::std::string>& items, 
        const int max_size, std::unordered_map<std::string, std::string>& item_map) {
    int valid_size = min(items.size(), max_size);
    vector<std::string> vec;
    // key@value格式
    const int vec_size = 2;

    for (int i = 0; i < valid_size; ++i) {
        const std::string& item = items.Get(i);
        string_split(vec, item.c_str(), '@', false);
        if (vec.size() == vec_size) {
            item_map.emplace(vec[0], vec[1]);
            CDEBUG_LOG("video mmdict profile insert pair: [%s] [%s]", vec[0].c_str(), vec[1].c_str());
        } else {
            CDEBUG_LOG("video mmdict profile error: [%s]", item.c_str());
        }
        vec.clear();
    }
}

int IntentServiceProcessModule::parse_video_content_tag_profile(im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    IntentServiceProcessQueryCtx* curr_ctx = get_self_context(q_ctx);
    CHECK_WARNING_RETURN(curr_ctx != NULL);
    im::goldengate::intent::IntentAllResponse* intentservice_response = curr_ctx->_intentservice_response;
    CHECK_WARNING_RETURN(intentservice_response != NULL);
    ThreadData& td = TD(q_ctx);

    if (intentservice_response->has_user_profile_response() &&
            intentservice_response->user_profile_response().has_feed_video_content_tag_profile()) {
        const im::goldengate::intent::FeedVideoContentTagProfile& feed_video_content_tag_profile = intentservice_response->user_profile_response().feed_video_content_tag_profile();
        td.video_content_tag_profile.clk_mmdict_subid_all = feed_video_content_tag_profile.clk_mmdict_subid_all();
        td.video_content_tag_profile.clk_format = feed_video_content_tag_profile.clk_format();
        td.video_content_tag_profile.clk_mmdict_rootid = feed_video_content_tag_profile.clk_mmdict_rootid();
        td.video_content_tag_profile.clk_brightness = feed_video_content_tag_profile.clk_brightness();
        td.video_content_tag_profile.clk_content_type = feed_video_content_tag_profile.clk_content_type();
        td.video_content_tag_profile.clk_marketing_cls = feed_video_content_tag_profile.clk_marketing_cls();
        td.video_content_tag_profile.clk_subtitle_position = feed_video_content_tag_profile.clk_subtitle_position();
        td.video_content_tag_profile.eplay_price_advantage = feed_video_content_tag_profile.eplay_price_advantage();
        td.video_content_tag_profile.eplay_format = feed_video_content_tag_profile.eplay_format();
        td.video_content_tag_profile.eplay_marketing_cls = feed_video_content_tag_profile.eplay_marketing_cls();

        CDEBUG_LOG("parse_video_content_tag_profile: %s", feed_video_content_tag_profile.ShortDebugString().c_str());
    }
    return 0;
}

int IntentServiceProcessModule::parse_video_agg_session_feas(im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    IntentServiceProcessQueryCtx* curr_ctx = get_self_context(q_ctx);
    CHECK_WARNING_RETURN(curr_ctx != NULL);
    im::goldengate::intent::IntentAllResponse* intentservice_response = curr_ctx->_intentservice_response;
    CHECK_WARNING_RETURN(intentservice_response != NULL);
    ThreadData& td = TD(q_ctx);
    uint32_t video_agg_session_info_time_truncate = PD()->global_params_conf->video_agg_session_info_time_truncate();
    uint32_t video_sess_info_size = PD()->global_params_conf->video_sess_info_size();
    
    std::vector<const im::goldengate::intent::Adv*> adv_vec;
    adv_vec.reserve(video_sess_info_size);
    for (uint32_t i = 0; i < intentservice_response->behavior_response().ad_expose_list_size(); ++i) {
        const im::goldengate::intent::AdExposeInfo& expose = intentservice_response->behavior_response().ad_expose_list(i);
        if (td._video_session_cmatches.find(expose.cmatch()) == td._video_session_cmatches.end()) {
            CDEBUG_LOG("cmatch[%u] not in video_sess_cmatch_list, skip it", expose.cmatch());
            continue;
        }
        for (uint32_t j = 0; j < expose.advs_size(); ++j) {
            if (expose.advs(j).is_expose() == false || 
                expose.advs(j).eshow_time() + video_agg_session_info_time_truncate < td.feedas_cur_time) {
                CDEBUG_LOG("parse_video_agg_session_feas:adv[%s] will be filter", expose.advs(j).ShortDebugString().c_str());
                continue;
            }
            if (expose.advs(j).eshow_time() < td.feedas_cur_time) {
                CDEBUG_LOG("parse_video_agg_session_feas:add adv[%s] to adv_vec", expose.advs(j).ShortDebugString().c_str());
                adv_vec.emplace_back(&expose.advs(j));
            }
        }
    }
    std::sort(adv_vec.rbegin(), adv_vec.rend(), sort_adv_by_time);
    if (adv_vec.size() > video_sess_info_size) {
        adv_vec.resize(video_sess_info_size);
    }
    CDEBUG_LOG("parse_video_agg_session_feas get adv nums[%u]", (uint32_t)adv_vec.size());
    CDEBUG_LOG("add video_agg_secession_all_len monitor: [%u]", (uint32_t)adv_vec.size());
    ubmonitor::monitor_record_general_value(q_ctx, adv_vec.size() * 1.0, "video_agg_secession_all_len", "video_agg_secession");
    if (adv_vec.size() > 0) {
        video_agg_session_getfeas(adv_vec, q_ctx);
        if (g_switches_on(enable_splay_profile)) {
            CDEBUG_LOG("parse splay profile, adv nums[%d]", adv_vec.size());
            parse_splay_profile(adv_vec, q_ctx);
        }
    }
    return 0;
}

int IntentServiceProcessModule::parse_realtime_cuid_sequence(im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    IntentServiceProcessQueryCtx* curr_ctx = get_self_context(q_ctx);
    CHECK_WARNING_RETURN(curr_ctx != NULL);
    im::goldengate::intent::IntentAllResponse* intentservice_response = curr_ctx->_intentservice_response;
    CHECK_WARNING_RETURN(intentservice_response != NULL);
    ThreadData& td = TD(q_ctx);
    std::set<int> cmatchs_set;
    parse_string_into_int_set(PD()->global_params_conf->realtime_cuid_sequence_cmatchs(), cmatchs_set);
    uint32_t cuid_sequence_info_size = PD()->global_params_conf->cuid_sequence_info_size();
    uint32_t cuid_sequence_info_time_truncate = PD()->global_params_conf->cuid_sequence_info_eshow_time_truncate();
    std::vector<const im::goldengate::intent::Adv*> adv_vec;
    adv_vec.reserve(cuid_sequence_info_size);
    for (uint32_t i = 0; i < intentservice_response->behavior_response().ad_expose_list_size(); ++i) {
        const im::goldengate::intent::AdExposeInfo& expose = intentservice_response->behavior_response().ad_expose_list(i);
        if (cmatchs_set.find((int)expose.cmatch()) != cmatchs_set.end()) {
            for (uint32_t j = 0; j < expose.advs_size(); ++j) {
                if (td.feedas_cur_time - expose.advs(j).eshow_time() <= cuid_sequence_info_time_truncate 
                        && expose.advs(j).eshow_time() < td.feedas_cur_time) {
                    CDEBUG_LOG("parse_realtime_cuid_sequence:add adv[%s] to adv_vec", expose.advs(j).ShortDebugString().c_str());
                    adv_vec.emplace_back(&expose.advs(j));
                }
            }
        }
    }

    std::sort(adv_vec.begin(), adv_vec.end(), sort_adv_by_time);
    if (adv_vec.size() > cuid_sequence_info_size) {
        adv_vec.resize(cuid_sequence_info_size);
    }
    CDEBUG_LOG("parse_realtime_cuid_sequence get adv nums[%u]", (uint32_t)adv_vec.size());
    CDEBUG_LOG("add realtime_cuid_sequence_len monitor: [%u]", (uint32_t)adv_vec.size());
    ubmonitor::monitor_record_general_value(q_ctx, adv_vec.size() * 1.0, "realtime_cuid_sequence_len", "realtime_cuid_sequence");
    if (adv_vec.size() > 0) {
        realtime_cuid_sequence_getfeas(adv_vec, q_ctx);
    }
    return 0;
}

int cmp_exposed_record(const bes_rtprofile_item * x, const bes_rtprofile_item * y){
    if (x->click_num > y->click_num){
        return true;
    }
    else if (x->click_num == y->click_num){
        return x->show_num > y->show_num;
    }
    else {
        return false;
    }
}

void sort_map_by_value(std::map<std::string, bes_rtprofile_item>& tMap, std::vector<const bes_rtprofile_item *>& tVector){  
    for (std::map<std::string, bes_rtprofile_item>::iterator curr = tMap.begin(); curr != tMap.end(); curr++){
        tVector.push_back(&(curr->second));
    }
    std::sort(tVector.begin(), tVector.end(), cmp_exposed_record);
}

void filter_for_bes_exposed(std::map<std::string, bes_rtprofile_item>& tMap, std::vector<const bes_rtprofile_item *>& tVector, int min_click_num, int min_eshow_num, int max_nums){
    // 鎸塩lick-show闄嶅簭鎺掑垪
    sort_map_by_value(tMap, tVector);
    int total_count  = 0;
    auto iter = tVector.begin();
    while (iter != tVector.end()){
        int tmp_show = (**iter).show_num;
        int tmp_click = (**iter).click_num;
        // 鎸塩lick-show鏁扮洰杩囨护
        if ( tmp_click < min_click_num && tmp_show < min_eshow_num){
            iter = tVector.erase(iter);
        }
        // 鎸夊崟鏉?profile鏈?澶氫釜鏁版埅鏂?1?7
        else if ( 1 + total_count > max_nums ){
            // iter = tVector.erase(iter);
            break;
        }
        else{
            iter++;
            total_count += 1;
        }
    }
    tVector.resize(total_count);
}

void filter_for_bes_exposed_new(std::map<std::string, bes_rtprofile_item>& tMap, std::vector<const bes_rtprofile_item *>& tVector, int min_click_num, int min_eshow_num, int max_nums, int max_length){
    // 按click-show降序排列
    std::vector<const bes_rtprofile_item *> tmp_Vector;
    sort_map_by_value(tMap, tmp_Vector);
    int total_count  = 0;
    int total_length = 0;
    auto iter = tmp_Vector.begin();
    while (iter != tmp_Vector.end()){
        int tmp_show = (**iter).show_num;
        int tmp_click = (**iter).click_num;
        bsl::string cur_item;
        cur_item.appendf("%s:%d:%d", (**iter).id.c_str(), tmp_show, tmp_click);
        CDEBUG_LOG("cur_item is [%s]", cur_item.c_str());
        // 按click-show数目过滤
        if ( tmp_click < min_click_num && tmp_show < min_eshow_num){
            iter ++;
            continue;
        }
        // 按单个profile维度id个数进行截断
        else if ( 1 + total_count > max_nums ){
            break;
        }
        // 按单个profile维度长度进行截断
        else if (1 + cur_item.size() + total_length >  max_length){
            CDEBUG_LOG("cur_total_length:[%d], cur_item_length:[%d], over max_length[%d], break", total_length, cur_item.size(), max_length);
            break;
        }
        else{
            tVector.push_back(&(**iter));
            iter ++;
            total_count += 1;
            total_length += cur_item.size() + 1;
        }
    }
}

void bes_rtprofile_add_item(std::map<std::string, bes_rtprofile_item>& tMap, const std::string& tItem, int show_num, int click_num){
    if (tMap.find(tItem) == tMap.end()) {
        bes_rtprofile_item item;
        tMap[tItem] = item;
        tMap[tItem].id = tItem;
        tMap[tItem].show_num += show_num;
        tMap[tItem].click_num += click_num;
    } else {
        tMap[tItem].show_num += show_num;
        tMap[tItem].click_num += click_num;
    }
}

int IntentServiceProcessModule::parse_bes_agg_info(im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    ThreadData& td = TD(q_ctx);
    IntentServiceProcessQueryCtx* curr_ctx = get_self_context(q_ctx);
    CHECK_WARNING_RETURN(curr_ctx != NULL);
    im::goldengate::intent::IntentAllResponse* intentservice_response = curr_ctx->_intentservice_response;
    CHECK_WARNING_RETURN(intentservice_response != NULL);
 
    UserCenterProcessModule* uc_module = GET_MODULE(UserCenterProcessModule);
    UserCenterProcessQueryCtx* uc_ctx =
        dynamic_cast<UserCenterProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, UserCenterProcessModule));
    CHECK_WARNING_RETURN(uc_ctx != NULL);

    uc_ctx->_agg_session_info.Clear();
    try {
        int total_click = 0;
        int total_show = 0;
        int tu_click = 0;
        int tu_show = 0;
        int app_click = 0;
        int app_show = 0;
        for (uint32_t i = 0; i < intentservice_response->behavior_response().ad_expose_list_size(); ++i) {
            const im::goldengate::intent::AdExposeInfo& expose = 
                    intentservice_response->behavior_response().ad_expose_list(i);
            // add cmatch/tu/appsid/userid/ideaid/title_sign/brand_sign/mt_id show_clk
            if (g_switches_on(enable_add_bes_realtime_total_info_expand_to_asp_log)){
                int32_t exposedcmatch = expose.cmatch();
                const std::string& parse_bes_agg_info_cmatchs = PD()->global_params_conf->parse_bes_agg_info_cmatchs();
 
                if (!is_src_in_config(parse_bes_agg_info_cmatchs, exposedcmatch)) {
                    CDEBUG_LOG("cmatch[%d] not in parse_bes_agg_info_cmatchs", exposedcmatch);
                    continue;
                }
                int tmp_cmatch_click = 0;
                int tmp_cmatch_show = 0;
                for (uint32_t j = 0; j < expose.advs_size(); ++j) {
                    if (expose.advs(j).is_expose() == false && expose.advs(j).is_click() == false) {
                        continue;
                    }
                    int is_show = 1;
                    int is_click = expose.advs(j).is_click();
                    tmp_cmatch_show ++;
                    tmp_cmatch_click += is_click;
 
                    const std::string& exposedtu = expose.advs(j).tu();
                    const std::string& exposedappsid = expose.advs(j).app_sid();
                    const std::string& exposeduserid = std::to_string(expose.advs(j).userid());
                    const std::string& exposedtitle_sign = std::to_string(expose.advs(j).title_sign());
                    const std::string& exposedbrand_sign = std::to_string(expose.advs(j).brand_sign());
                    const std::string& exposedideaid = std::to_string(expose.advs(j).ideaid());
                    bes_rtprofile_add_item(td.aspreq_data.exposedtu2records, exposedtu, is_show, is_click);
                    bes_rtprofile_add_item(td.aspreq_data.exposedappsid2records, exposedappsid, is_show, is_click);
                    bes_rtprofile_add_item(td.aspreq_data.exposeduserid2records, exposeduserid, is_show, is_click);
                    bes_rtprofile_add_item(td.aspreq_data.exposedtitle_sign2records, exposedtitle_sign, is_show, is_click);
                    bes_rtprofile_add_item(td.aspreq_data.exposedbrand_sign2records, exposedbrand_sign, is_show, is_click);
                    bes_rtprofile_add_item(td.aspreq_data.exposedideaid2records, exposedideaid, is_show, is_click);
 
                    if (expose.advs(j).mt_id_size() > 0) {
                        for (int idx = 0; idx < expose.advs(j).mt_id_size(); ++idx){
                            const std::string& exposedmt_id = std::to_string(expose.advs(j).mt_id(idx));
                            bes_rtprofile_add_item(td.aspreq_data.exposedmt_id2records, exposedmt_id, is_show, is_click);
                        }
                    }   
                }
                const std::string& exposedcmatch_str = std::to_string(exposedcmatch);
                bes_rtprofile_add_item(td.aspreq_data.exposedcmatch2records, exposedcmatch_str, tmp_cmatch_show, tmp_cmatch_click);
            }
            bool is_freq = false;
            for (auto& freq_cm  : uc_ctx->_uc_req.freq_cmatch_list()) {
                if (freq_cm == expose.cmatch()) {
                    is_freq = true;
                    break;
                }
            }
            if (is_freq == false) {
                continue;
            }
            for (uint32_t j = 0; j < expose.advs_size(); ++j) {
                if (expose.advs(j).is_expose() == false && expose.advs(j).is_click() == false) {
                    continue;
                }
                ++total_show;
                total_click += expose.advs(j).is_click();
                for (auto& tuapp : uc_ctx->_uc_req.bes_freq_select().tu()) {
                    if (tuapp == expose.advs(j).tu()) {
                        ++tu_show;
                        tu_click += expose.advs(j).is_click();
                        break;
                    }
                }
                for (auto& tuapp : uc_ctx->_uc_req.bes_freq_select().appsid()) {
                    if (tuapp == expose.advs(j).app_sid()) {
                        ++app_show;
                        app_click += expose.advs(j).is_click();
                        break;
                    }
                }
            }
        }
        char str_buf[NORMAL_BUFFER_LEN];
        snprintf(str_buf, sizeof(str_buf), "%u_%u", total_show, total_click);
        uc_ctx->_bes_realtime_total_info.set_cmatch_total_info(str_buf);
        snprintf(str_buf, sizeof(str_buf), "%u_%u", tu_show, tu_click);
        uc_ctx->_bes_realtime_total_info.set_tu_total_info(str_buf);
        snprintf(str_buf, sizeof(str_buf), "%u_%u", app_show, app_click);
        uc_ctx->_bes_realtime_total_info.set_appsid_total_info(str_buf);
        CDEBUG_LOG("get bes_realtime_total_info %s", uc_ctx->_bes_realtime_total_info.ShortDebugString().c_str());
        if (g_switches_on(enable_add_bes_realtime_total_info_expand_to_asp_log)) {
            int max_rt_item_nums = PD()->global_params_conf->max_rt_item_nums();
            int min_eshow_num = PD()->global_params_conf->bes_rtprofile_min_eshow_num();
            int min_click_num = PD()->global_params_conf->bes_rtprofile_min_click_num();
            if(g_switches_on(enable_add_bes_realtime_total_info_expand_max_length)){
                int max_rt_item_length = PD()->global_params_conf->max_rt_item_length();
                filter_for_bes_exposed_new(td.aspreq_data.exposedcmatch2records, td.aspreq_data.bes_realtime_expand_info_cmatch, min_click_num, min_eshow_num, max_rt_item_nums, max_rt_item_length);
                filter_for_bes_exposed_new(td.aspreq_data.exposedtu2records, td.aspreq_data.bes_realtime_expand_info_tu, min_click_num, min_eshow_num, max_rt_item_nums, max_rt_item_length);
                filter_for_bes_exposed_new(td.aspreq_data.exposedappsid2records, td.aspreq_data.bes_realtime_expand_info_appsid, min_click_num, min_eshow_num, max_rt_item_nums, max_rt_item_length);
                filter_for_bes_exposed_new(td.aspreq_data.exposeduserid2records, td.aspreq_data.bes_realtime_expand_info_userid,  min_click_num, min_eshow_num, max_rt_item_nums, max_rt_item_length);
                filter_for_bes_exposed_new(td.aspreq_data.exposedideaid2records, td.aspreq_data.bes_realtime_expand_info_ideaid,  min_click_num, min_eshow_num, max_rt_item_nums, max_rt_item_length);
                filter_for_bes_exposed_new(td.aspreq_data.exposedtitle_sign2records, td.aspreq_data.bes_realtime_expand_info_title, min_click_num, min_eshow_num, max_rt_item_nums, max_rt_item_length);
                filter_for_bes_exposed_new(td.aspreq_data.exposedbrand_sign2records, td.aspreq_data.bes_realtime_expand_info_brand, min_click_num, min_eshow_num, max_rt_item_nums, max_rt_item_length);
                filter_for_bes_exposed_new(td.aspreq_data.exposedmt_id2records, td.aspreq_data.bes_realtime_expand_info_mt, min_click_num, min_eshow_num, max_rt_item_nums, max_rt_item_length);
            }else{
                filter_for_bes_exposed(td.aspreq_data.exposedcmatch2records, td.aspreq_data.bes_realtime_expand_info_cmatch, min_click_num, min_eshow_num, max_rt_item_nums);
                filter_for_bes_exposed(td.aspreq_data.exposedtu2records, td.aspreq_data.bes_realtime_expand_info_tu, min_click_num, min_eshow_num, max_rt_item_nums);
                filter_for_bes_exposed(td.aspreq_data.exposedappsid2records, td.aspreq_data.bes_realtime_expand_info_appsid, min_click_num, min_eshow_num, max_rt_item_nums);
                filter_for_bes_exposed(td.aspreq_data.exposeduserid2records, td.aspreq_data.bes_realtime_expand_info_userid,  min_click_num, min_eshow_num, max_rt_item_nums);
                filter_for_bes_exposed(td.aspreq_data.exposedideaid2records, td.aspreq_data.bes_realtime_expand_info_ideaid,  min_click_num, min_eshow_num, max_rt_item_nums);
                filter_for_bes_exposed(td.aspreq_data.exposedtitle_sign2records, td.aspreq_data.bes_realtime_expand_info_title, min_click_num, min_eshow_num, max_rt_item_nums);
                filter_for_bes_exposed(td.aspreq_data.exposedbrand_sign2records, td.aspreq_data.bes_realtime_expand_info_brand, min_click_num, min_eshow_num, max_rt_item_nums);
                filter_for_bes_exposed(td.aspreq_data.exposedmt_id2records, td.aspreq_data.bes_realtime_expand_info_mt, min_click_num, min_eshow_num, max_rt_item_nums);
            }
        }
    } AS_EXCEPT_CATCH(-1)
    return 0;
}

int IntentServiceProcessModule::parse_bes_user_tag(im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& asp_req = td.aspreq_data;
    IntentServiceProcessQueryCtx* curr_ctx = get_self_context(q_ctx);
    CHECK_WARNING_RETURN(curr_ctx != NULL);
    im::goldengate::intent::IntentAllResponse* intentservice_response = curr_ctx->_intentservice_response;
    CHECK_WARNING_RETURN(intentservice_response != NULL);
    UserCenterProcessModule* uc_module = GET_MODULE(UserCenterProcessModule);
    UserCenterProcessQueryCtx* uc_ctx =
        dynamic_cast<UserCenterProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, UserCenterProcessModule));
    CHECK_WARNING_RETURN(uc_ctx != NULL);
    if (!intentservice_response->has_user_tag_response()) {
        return 0;
    }

    if(g_switches_on(enable_hierarchy_singals_fix) && g_switches_on(enable_parse_hierarchy_singals) && intentservice_response->has_user_tag_response()){
        CDEBUG_LOG("fix parse hierarchy_trigger_signals in intentservice");
        parse_user_understand_xbox_signal(q_ctx, intentservice_response->user_tag_response());
    }

    uint32_t bes_user_tags_size = intentservice_response->user_tag_response().union_user_tags_size(); 
    uint32_t bes_target_tag_num_limit = PD()->global_params_conf->bes_target_tag_num_limit();
    uint32_t bes_user_tags_len = std::min(bes_user_tags_size, bes_target_tag_num_limit);
    if (bes_user_tags_len == 0) {
        return 0;
    }

    uint32_t shoubai_bes_overlap_ann_tag = PD()->global_params_conf->shoubai_bes_overlap_ann_tag();
    for (uint32_t j = 0; j < bes_user_tags_len; ++j){
        uint32_t user_tag = intentservice_response->user_tag_response().union_user_tags(j).id();
        td.bes_target_tag_vec.emplace_back(user_tag);
        if (user_tag == shoubai_bes_overlap_ann_tag) {
            td.is_shoubai_bes_overlap_ann = true;
        }
        CDEBUG_LOG("add user tag %u %d", user_tag, td.is_shoubai_bes_overlap_ann);
    }
    if (g_switches_on(bes_smart_crowd_freq_control)) {
        const feed::feedas::new_dict::z::BesRemarkTagDict::V* dict_result_ptr = NULL;
        char md5_deviceid[NORMAL_BUFFER_LEN];
        snprintf(md5_deviceid, NORMAL_BUFFER_LEN, "%s", td.aspreq_data.device_id);
        CharToLowerASCII(md5_deviceid);
        char tmp_str[NORMAL_BUFFER_LEN];
        if (strlen(md5_deviceid) != 32) {
            tmp_str[0] = '\0';
            MDString(tmp_str, md5_deviceid);
            md5_deviceid[0] = '\0';
            snprintf(md5_deviceid, NORMAL_BUFFER_LEN, "%s", tmp_str);
        }
        
        if ((dict_result_ptr = BesRemarkTagDict::seek(md5_deviceid)) != NULL) {
            
            uint32_t bes_remark_tag = dict_result_ptr->bes_target_tag();

            td.bes_target_tag_vec.clear();
            td.bes_target_tag_vec.emplace_back(bes_remark_tag);

            CDEBUG_LOG("(Intentservice)BesRemarkTagDict: find md5_deviceid[%s]->bes_remark_tag[%u]", 
                    md5_deviceid, bes_remark_tag);
        } else {
            CDEBUG_LOG("(Intentservice)BesRemarkTagDict: not find");
        }
    }

    if(!g_switches_on(enable_hierarchy_singals_fix) && g_switches_on(enable_parse_hierarchy_singals) && intentservice_response->has_user_tag_response()){
        CDEBUG_LOG("begin to parse hierarchy_trigger_signals in intentservice");
        parse_user_understand_xbox_signal(q_ctx, intentservice_response->user_tag_response());
    }



    return 0;
}

// ref: http://agroup.baidu.com/feedueg/md/article/4066846
int IntentServiceProcessModule::parse_user_dislike_entity(im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    ThreadData& td = TD(q_ctx);
    IntentServiceProcessQueryCtx* curr_ctx = get_self_context(q_ctx);
    CHECK_WARNING_RETURN(curr_ctx != NULL);
    im::goldengate::intent::IntentAllResponse* intentservice_response = curr_ctx->_intentservice_response;
    CHECK_WARNING_RETURN(intentservice_response != NULL);
    UserCenterProcessModule* uc_module = GET_MODULE(UserCenterProcessModule);
    CHECK_WARNING_RETURN(uc_module != NULL);
    UserCenterProcessQueryCtx* uc_ctx =
        dynamic_cast<UserCenterProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, UserCenterProcessModule));
    CHECK_WARNING_RETURN(uc_ctx != NULL);
    if (!intentservice_response->has_intent_response()) {
        return 0;
    }
    int entity_size = intentservice_response->intent_response().feed_short_ad_entity_list_size();
    if (entity_size == 0) {
        return 0;
    }
    uint32_t entity_total_num = 0;
    uint32_t entity_num = 0;
    for (uint32_t i = 0; i < entity_size; ++i){

        const im::goldengate::intent::IntentEntityItem& entity_item = 
                intentservice_response->intent_response().feed_short_ad_entity_list(i);
        if (entity_total_num > ENTITY_EXPLORE_AND_EXIT_MAX_NUM_TOTAL){
            break;
        }
        if (entity_item.type() != im::goldengate::intent::FEED_AD_CLK) {
            continue;
        }
        ++entity_total_num;
        uint64_t last_eshow_time = entity_item.show_timestamp();
        uint32_t eshows = entity_item.show();
        const std::string& key = entity_item.entity();
        std::vector<std::string> temp_vector;
        temp_vector.reserve(VEC_INIT_SIZE);
        base::StringSplitter sp(key.c_str(), '_'); 
        while (sp) {
            std::string field1(sp.field(), sp.length());
            temp_vector.emplace_back(std::move(field1));
            ++sp;
        }
        if (temp_vector.size() != 2){
            continue;
        }
        try {
            uint32_t type  = boost::lexical_cast<uint32_t>(temp_vector[0].c_str());
            if (EXPLORE_KEY_TYPE_ENTITY != type)
                continue;
            if (entity_num > ENTITY_EXPLORE_AND_EXIT_MAX_NUM){
                break;
            }
            ++entity_num;
        } catch (const boost::bad_lexical_cast &e) {
            CWARNING_LOG("entity explore and exit exception:%s", e.what());
            continue;
        }
        
        const std::string& entity = temp_vector[1];
        uint64_t entity_sign = get_creat_sign64(entity.c_str());
        uint64_t cur_time = td.feedas_cur_time;

        const std::string& ue_threshold_srcids = PD()->global_params_conf->ue_threshold_srcids();
        if (g_switches_on(enable_ue_threshold) && g_switches_on(enable_ue_zhuida_threshold)
                && is_src_in_config(ue_threshold_srcids, td.aspreq_data.src_id[0])) {
            std::tuple<std::string, uint64_t, uint64_t, uint32_t> ue_zhuida_move_down_param(
                    entity, entity_sign, last_eshow_time, eshows);
            td.ue_zhuida_move_down_params.emplace_back(ue_zhuida_move_down_param);
            CDEBUG_LOG("zhuida move down, record entity[%s] entity_sign[%lu] last_eshow_time[%lu] eshows[%u]",
                    entity.c_str(), entity_sign, last_eshow_time, eshows);
        } else {
            if (parse_user_short_term_entity_to_exit(q_ctx, td,
                    entity, entity_sign, last_eshow_time, eshows,
                    *uc_module) != 0) {
                return -1;
            }
        }

        uint32_t user_intention_short_zhuida_eshow_limit = PD()->global_params_conf->user_intention_short_zhuida_eshow_limit();
        uint32_t user_intention_short_zhuida_seconds_delta = PD()->global_params_conf->user_intention_short_zhuida_seconds_delta();
        if (eshows > user_intention_short_zhuida_eshow_limit && cur_time - last_eshow_time < user_intention_short_zhuida_seconds_delta) {
            UserIntentionItem short_zhuida_item;
            short_zhuida_item.entity = entity;
            // eshows赋值给float show有NaN风险，临时用click_timestamp替代，不影响逻辑
            short_zhuida_item.click_timestamp = eshows;
            short_zhuida_item.show_timestamp = last_eshow_time;
            td.user_intention_short_zhuida_list.emplace_back(short_zhuida_item);
        }
    }

    std::sort(td.user_intention_short_zhuida_list.begin(), td.user_intention_short_zhuida_list.end(), user_intention_short_zhuida_cmp);

    return 0;
}

int IntentServiceProcessModule::parse_user_intention_ad(im::remix::QueryContext* q_ctx) {
    if (g_switches_on(intentservice_entity)) {
        return 0;
    }
    CHECK_WARNING_RETURN(q_ctx != NULL);
    ThreadData& td = TD(q_ctx);
    IntentServiceProcessQueryCtx* curr_ctx = get_self_context(q_ctx);
    CHECK_WARNING_RETURN(curr_ctx != NULL);
    im::goldengate::intent::IntentAllResponse* intentservice_response = curr_ctx->_intentservice_response;
    CHECK_WARNING_RETURN(intentservice_response != NULL);
    UserCenterProcessModule* uc_module = GET_MODULE(UserCenterProcessModule);
    UserCenterProcessQueryCtx* uc_ctx =
        dynamic_cast<UserCenterProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, UserCenterProcessModule));
    CHECK_WARNING_RETURN(uc_ctx != NULL);
    int entity_size = intentservice_response->intent_response().feed_ad_clk_entity_list_size();
    if (!intentservice_response->has_intent_response() || entity_size == 0) {
        return 0;
    }
    for (uint32_t i = 0; i < entity_size; i++){
        const im::goldengate::intent::IntentEntityItem& entity_adv_agg_item = 
                intentservice_response->intent_response().feed_ad_clk_entity_list(i);
        if (!entity_adv_agg_item.has_entity() || entity_adv_agg_item.type() != 
                im::goldengate::intent::FEED_AD_CLK) {
            CWARNING_LOG("the user intention ad at index [%u] has no key", i);
            continue;
        }
        UserIntentionItem user_intention_ad_item;
        user_intention_ad_item.entity = entity_adv_agg_item.entity();
        user_intention_ad_item.type = UIT_AD;
        user_intention_ad_item.conv = entity_adv_agg_item.has_conv() ? entity_adv_agg_item.conv() : 0.0;
        user_intention_ad_item.click = entity_adv_agg_item.has_click() ? entity_adv_agg_item.click() : 0.0;
        user_intention_ad_item.show = entity_adv_agg_item.has_show() ? entity_adv_agg_item.show() : 0.0;
        user_intention_ad_item.click_timestamp = 
                entity_adv_agg_item.has_click_timestamp() ? entity_adv_agg_item.click_timestamp() : 0;
        user_intention_ad_item.show_timestamp = 
                entity_adv_agg_item.has_show_timestamp() ? entity_adv_agg_item.show_timestamp() : 0;
        td.user_intention_ad_list.emplace_back(user_intention_ad_item);
        CDEBUG_LOG("add user_intention_ad_item %s", entity_adv_agg_item.ShortDebugString().c_str());
    }
    std::sort(td.user_intention_ad_list.begin(), td.user_intention_ad_list.end());
    return 0;
}

int IntentServiceProcessModule::parse_uc_als_res(im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    IntentServiceProcessQueryCtx* curr_ctx = get_self_context(q_ctx);
    CHECK_WARNING_RETURN(curr_ctx != NULL);
    im::goldengate::intent::IntentAllResponse* intentservice_response = curr_ctx->_intentservice_response;
    CHECK_WARNING_RETURN(intentservice_response != NULL);
 
    ThreadData& td = TD(q_ctx);
    UserCenterProcessModule* uc_module = GET_MODULE(UserCenterProcessModule);
    CHECK_WARNING_RETURN(uc_module != NULL);
    UserCenterProcessQueryCtx* uc_ctx =
        dynamic_cast<UserCenterProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, UserCenterProcessModule));
    CHECK_WARNING_RETURN(uc_ctx != NULL);
    int cmd = uc_ctx->_uc_req.cmd();
    if (g_switches_on(enable_freq_sess_intentserivce)) {
        td.is_uc_freq_succ = true;
        parse_freq_session(q_ctx);
    }
    if (g_switches_on(enable_show_sess_intentserivce) && parse_asp_show_session(q_ctx, cmd) == 0) {
       if (td.bes_high_quality_advs_info[BHQ_TU_HIT]) {
           uc_module->bes_fill_show_set(q_ctx);
       } else {
           uc_module->fill_show_set(q_ctx);
       }
    }

    if (g_switches_on(enable_agg_sess_intentserivce)) {
        uint32_t src_id = td.aspreq_data.src_id[0];
        parse_bes_agg_info(q_ctx);
        parse_agg_session_info(q_ctx);
    }

    if (g_switches_on(enable_entity_intentserivce)) {
        parse_user_dislike_entity(q_ctx);
        parse_user_intention_ad(q_ctx);
    }
    if (g_switches_on(enable_bes_tag_intentserivce)) {
        parse_bes_user_tag(q_ctx);
    }
    if (!g_switches_on(jump_usercenter) && uc_ctx->_parse_res_done == false) {
        uc_ctx->_parse_res_done = true;
        CDEBUG_LOG("intentservice _parse_res_done true");
    } else {
        uc_module->post_process(q_ctx);
    }

    return 0;
}

bool IntentServiceProcessModule::set_ignore_dmp(im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    IntentServiceProcessQueryCtx* curr_ctx = get_self_context(q_ctx);
    CHECK_STAT(curr_ctx != NULL, true, "curr_ctx is null");
    if (curr_ctx->_has_set_ignore_dmp) {
        CDEBUG_LOG("has ignore_dmp[%u]", curr_ctx->_ignore_dmp);
        return curr_ctx->_ignore_dmp;
    }
    curr_ctx->_ignore_dmp = ignore_dmp(q_ctx);
    curr_ctx->_has_set_ignore_dmp = true;
    return curr_ctx->_ignore_dmp;
}

bool IntentServiceProcessModule::ignore_dmp(im::remix::QueryContext* q_ctx) {
    CHECK_STAT(q_ctx != NULL, true, "q_ctx is null");
    ThreadData& td = TD(q_ctx);
    uint32_t src_id = td.aspreq_data.src_id[0];
    const SrcInfoDesc* src_info = PD()->get_src_info_conf(src_id);
    CHECK_STAT(src_info != NULL, true, "src_info is null");
    if (!src_info->has_intentservice_id()) {
        CDEBUG_LOG("intentservice ignore for no intentservice_id");
        return true;
    } else {
        const IntentServiceReq* intentservice_req_conf
            = PD()->get_intentservice_req_conf(src_info->intentservice_id());
        if (!intentservice_req_conf) {
            return true;
        }
    }

    if (g_switches_on(enable_intent_req_alignment_by_flag)) {
        if (td.aspreq_data.adx_trans_req.has_is_intent_feature()
                && td.aspreq_data.adx_trans_req.is_intent_feature()
                && td.aspreq_data.adx_trans_req.is_intent_prefetch() == false) {
            CDEBUG_LOG("intentservice ignore dmp for has intent_feature from adx");
            return true;
        }
    } else {
        // 若adx已访问意图中台并下发了结果 则在as中就不再访问。否则，在as中请求意图中台
        if (g_switches_on(enable_intent_req_alignment)) {
            if (!td.aspreq_data.adx_trans_req.has_intent_all_response()) {
                CDEBUG_LOG("adx has no intent_all_response, intentservice go on");
                return false;
            }
            CDEBUG_LOG("intentservice ignore dmp for has intent_all_response from adx");
            return true;
        }
    }
    // is_in_tuappsid_whitelist 的，请求intent需要带上dmp_request
    if (g_switches_on(add_new_intent) && td._is_req_intent){
        if (is_in_tuappsid_whitelist(q_ctx)) {
            CDEBUG_LOG("intentservice not ignore dmp for in tuappsid_whitelist");
            return false;
        } else {
            if (!td.aspreq_data.is_no_kaiwu_req) {
                CDEBUG_LOG("src[%u] request intentservice for kaiwu req", src_id);
                return false;
            }
        } 
        CDEBUG_LOG("intentservice is not go on (ignore_dmp)");
        return true;
    }
    if (!is_in_tuappsid_whitelist(q_ctx)) {
        CDEBUG_LOG("intentservice ignore dmp for not in tuappsid_whitelist");
        return true;
    }
    CDEBUG_LOG("intentservice is go on (not ignore_dmp)");
    return false;
}

bool IntentServiceProcessModule::ignore_intent4uc(im::remix::QueryContext* q_ctx) {
    if (!g_switches_on(enable_uc2intentserivce)) {
        return true;
    }
    ThreadData& td = TD(q_ctx);
    if (td.aspreq_data.bes_stra.ignore_feedas_module & TU_IGNORE_USERCENTER) {
        CDEBUG_LOG("ignore_feedas_module is [%u], ignore behavior module",
                td.aspreq_data.bes_stra.ignore_feedas_module);
        return true;
    }
    if (!td.aspreq_data.is_usercenter_req) {
        CDEBUG_LOG("no usercenter req ignore");
        return true;
    }
    return false;
}

bool IntentServiceProcessModule::should_ignore(im::remix::Environment* env,
        im::remix::QueryContext* q_ctx) {
    CHECK_STAT(env != NULL && q_ctx != NULL, true, "env or q_ctx is null");
    if (!(FLAGS_enable_intentservice && g_switches_on(enable_intentservice))) {
        CDEBUG_LOG("FLAGS_enable_intentservice is off, not enabled request intentservice");
        return true;
    }

    if (FLAGS_besas_trochi_framework && g_switches_on(trochi_framework) && TD(q_ctx).trochi_index_conf) {
        if (TD(q_ctx).trochi_index_conf->downstream_param().ignore_intentservice()) {
            CDEBUG_LOG("trochi[%u] skip intentservice", TD(q_ctx).aspreq_data.bes_stra.trochi_index);
            return true;
        }

    } else {

    if (g_switches_on(elastic_framework) && TD(q_ctx).elastic_manager.elastic_id()) {
        if (TD(q_ctx).elastic_manager.skip_module(feedas_feed::IGNORE_INTENTSERVICE)) {
            CDEBUG_LOG("elastic_ignore_downstream is [%lu], ignore intentservice module",
                    TD(q_ctx).elastic_manager.elastic_ignore_downstream());
            return true;
        }
    }

    }

    IntentServiceProcessQueryCtx* curr_ctx = get_self_context(q_ctx);
    CHECK_STAT(curr_ctx != NULL, true, "curr_ctx is null");

    if (g_switches_on(use_intent_pid_cid)) {
        set_ignore_dmp(q_ctx); 
    } else {
        curr_ctx->_ignore_dmp = ignore_dmp(q_ctx);
    }
    curr_ctx->_ignore_intent4uc = ignore_intent4uc(q_ctx);

    if (g_switches_on(uas_to_intent)) {
        ThreadData& td = TD(q_ctx);
        curr_ctx->_ignore_uas = (!td.aspreq_data.is_uas_req)
            || (td.aspreq_data.bes_stra.ignore_feedas_module & TU_IGNORE_UAS);
        if (curr_ctx->_ignore_uas == false) {
            return false;
        }
    }

    if (g_switches_on(uas_by_intent)) {
        auto* uas_module = GET_MODULE(UasProcessModule);
        // 不需要UAS数据，或不能预取UAS，或可以使用上游下发的UAS，则ignore_uas
        curr_ctx->_ignore_uas = (uas_module == nullptr || uas_module->set_ignore_uas(q_ctx))
            || !set_uas_compatible(q_ctx);

        if (!curr_ctx->_ignore_uas && g_switches_on(adx_uas_info)) {
            // 当_ignore_uas == false时，必为厂商流量，而厂商流量理论上不会带有adx_uas_info，
            // 所以这个分支没有作用。
            // 以防万一，当厂商流量也带有adx_uas_info时，优先用adx_uas_info，无需请求intent-uas预取
            // 结果。
            auto *req_module = GET_MODULE(ReqProcessModule);
            curr_ctx->_ignore_uas =
                (req_module != nullptr && req_module->use_adx_trans_uas(TD(q_ctx).aspreq_data));
            CDEBUG_LOG("use_adx_trans_uas set ignore_uas[%u]", curr_ctx->_ignore_uas);
        }
        if (!curr_ctx->_ignore_uas) {
            CDEBUG_LOG("get uas from Intentservice");
            return false;
        }
        CDEBUG_LOG("ignore uas from Intentservice");
    }
    return curr_ctx->_ignore_dmp & curr_ctx->_ignore_intent4uc;
}

bool IntentServiceProcessModule::set_uas_compatible(im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    auto* curr_ctx = get_self_context(q_ctx);
    CHECK_STAT(curr_ctx != NULL, true, "curr_ctx is null");

    if (curr_ctx->_has_set_uas_compatible) {
        CDEBUG_LOG("has uas_compatible[%u]", curr_ctx->_uas_compatible);
        return curr_ctx->_uas_compatible;
    }
    ThreadData& td = TD(q_ctx);
    curr_ctx->_uas_compatible = uas_compatible(td);
    curr_ctx->_has_set_uas_compatible = true;
    return curr_ctx->_uas_compatible;
}

// 合并请求UAS的条件：上游预取（厂商流量）
bool IntentServiceProcessModule::uas_compatible(const ThreadData &td) const {
    if (g_switches_on(enable_intent_req_alignment_by_flag)) {
        // bes预取流量（厂商）
        if (td.aspreq_data.adx_trans_req.is_intent_prefetch()) {
            return true;
        }
    }
    CDEBUG_LOG("intent cannot merge with uas request, "
            "adx_trans_req: is_intent_feature[%u] is_intent_prefetch[%u]",
            td.aspreq_data.adx_trans_req.is_intent_feature(),
            td.aspreq_data.adx_trans_req.is_intent_prefetch());
    return false;
}

char INTENTSERVICE_TUAPPSID_WHITELIST_DICT[] = "intentservice_tuappsid_whitelist_dict";
bool IntentServiceProcessModule::is_in_tuappsid_whitelist(im::remix::QueryContext* q_ctx) {
    CHECK_STAT(q_ctx != NULL, true, "q_ctx is null");
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& asp_req = td.aspreq_data;
    uint32_t cmatch = asp_req.cmatch[0];
    int src_num = min(asp_req.src_num, MAX_SRC_NUM);
    feedas::dict::IntentServiceTuAppsidWhiteListDict intentservice_wl_dict;
    // 白名单中未配置的不过滤
    if (xbuiltin::RESULT_FOUND != MDict::seek<INTENTSERVICE_TUAPPSID_WHITELIST_DICT>(
                cmatch, &intentservice_wl_dict)) {
        CDEBUG_LOG("cmatch[%u] not in tuappsid_whitelist", cmatch);
        return true;
    }
    // 白名单中配置但未命中的过滤
    if (0 < intentservice_wl_dict.tu_size()) {
        std::set<std::string> tu_wl;
        for (uint32_t idx = 0; idx < intentservice_wl_dict.tu_size(); ++idx) {
            tu_wl.insert(intentservice_wl_dict.tu(idx));
        }
        for (int src_idx = 0; src_idx < src_num; ++src_idx) {
            if (tu_wl.find(asp_req.chargelog[src_idx].tu) != tu_wl.end()) {
                CDEBUG_LOG("tu[%s] in tuappsid_whitelist", asp_req.chargelog[src_idx].tu);
                return true;
            }
        }
    }
    if (0 < intentservice_wl_dict.appsid_size()) {
        std::set<std::string> appsid_wl;
        for (uint32_t idx = 0; idx < intentservice_wl_dict.appsid_size(); ++idx) {
            appsid_wl.insert(intentservice_wl_dict.appsid(idx));
        }
        for (int src_idx = 0; src_idx < src_num; ++src_idx) {
            if (appsid_wl.find(asp_req.chargelog[src_idx].app_sid) != appsid_wl.end()) {
                CDEBUG_LOG("appsid[%s] in tuappsid_whitelist",
                        asp_req.chargelog[src_idx].app_sid);
                return true;
            }
        }
    }
    if (0 == intentservice_wl_dict.tu_size() && 0 == intentservice_wl_dict.appsid_size()) {
        return true;
    }
    return false;
}

im::remix::remix_ret_t IntentServiceProcessModule::init_monitor_item() {
    CHECK_FUNC(ubmonitor::intentservice_process_register_monitor(),
            im::remix::REMIX_ERROR,
            "failed to regieter monitor for intentservice_process");

    return im::remix::REMIX_GO_ON;
}

void IntentServiceProcessModule::set_ovlexp(im::rpc::GSTRpcController* cntl,
                im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    control_header::ovlexp_t * ovlexp_info = TD(q_ctx).ovlexp_info; 
    if (ovlexp_info != NULL && cntl != NULL) {
        size_t actual_size = ovlexp_info->save(TD(q_ctx).intentservice_ovlexp_buff, 
                        sizeof(TD(q_ctx).intentservice_ovlexp_buff));
        cntl->set_ovlexp_binary((void*)(TD(q_ctx).intentservice_ovlexp_buff), actual_size);
        if (ovlexp_info->module_params_size() > 0) {
            if (ovlexp_info->module_params(0).params_size() > 0) {
                CDEBUG_LOG("ovlexp params[0]: name[%s], value[%s], intentservice_ovlexp[%s]",
                                ovlexp_info->module_params(0).params(0).name(),
                                ovlexp_info->module_params(0).params(0).value(),
                                TD(q_ctx).intentservice_ovlexp_buff);
            }
        }
    } else {
        CDEBUG_LOG("set intentservice request ovlexp_info is null");
    }
}

int IntentServiceProcessModule::expect_run_time() {
    uint32_t intentservice_expect_run_time = PD()->global_params_conf->intentservice_expect_run_time();
    CDEBUG_LOG("get intentservice expect_run_time[%u]ms", intentservice_expect_run_time);
    if (intentservice_expect_run_time > 0) {
        CDEBUG_LOG("return intentservice expect_run_time[%u] by setting", intentservice_expect_run_time);
        return intentservice_expect_run_time;
    } else {
        CDEBUG_LOG("return intentservice expect_run_time by transport get_read_timeout");
        return PbrpcBaseModule::expect_run_time();
    }
}

im::remix::remix_ret_t IntentServiceProcessModule::create_rpc_channel(
        im::remix::Environment *env,
        im::remix::QueryContext *q_ctx) {
    CHECK_WARNING_RETURN_REMIX(env);
    CHECK_WARNING_RETURN_REMIX(q_ctx);
    im::remix::PbrpcModQueryContext *ctx = this->get_self_context(q_ctx);
    if (ctx == NULL) {
        CFATAL_LOG("RawBufferModQueryContext is NULL");
        return im::remix::REMIX_ERROR;
    }

    im::gst::GSTransport* transport = 
        im::remix::RemixTransport::instance().get_transport(_service_name);
    if (transport == NULL) {
        CFATAL_LOG("transport is NULL");
        return im::remix::REMIX_ERROR;
    }

    int create_result = -1;
    if (FLAGS_besas_enable_main_sf) {
        ctx->_rpc_channel = new im::rpc::GSTRpcChannel(transport, im::GlobalMempool::instance());
    } else {
        ctx->_rpc_channel = new im::rpc::GSTRpcChannel(transport, q_ctx->get_mem_pool());
    }
    
    if (ctx->_rpc_channel == NULL){
        CFATAL_LOG("_rpc_channel is NULL");
        return im::remix::REMIX_ERROR;
    }
    char condition[NORMAL_BUFFER_LEN];
    const char* ovlexp_route = get_exp_route(TD(q_ctx).ovlexp_info, "feedas2intent");
    const char* plat_tag = PD()->process_data_conf->intent_platform_tag().c_str();
    uint32_t intentservice_read_timeout = TD(q_ctx).aspreq_data.intentservice_read_timeout;
    
    if (g_switches_on(intentservice_set_read_timeout) && intentservice_read_timeout > 0) {     
        if (ovlexp_route != NULL){
            snprintf(condition, sizeof(condition), "%s:%s", plat_tag, ovlexp_route);
            create_result = ctx->_rpc_channel->create_channel(condition, intentservice_read_timeout);
            if (create_result != 0) {
                snprintf(condition, sizeof(condition), "%s:%s", plat_tag, DEFAULT_PLATFORM_NAME);
                create_result = ctx->_rpc_channel->create_channel(condition, intentservice_read_timeout);
            }
        } else {
            if (FLAGS_intent_exp_platform_on) {
                snprintf(condition, sizeof(condition), "%s:%s",
                        plat_tag, FLAGS_intent_exp_platform.c_str());
            } else {
                snprintf(condition, sizeof(condition), "%s:%s", plat_tag, DEFAULT_PLATFORM_NAME);
            }
            create_result = ctx->_rpc_channel->create_channel(condition, intentservice_read_timeout);
        }

        CDEBUG_LOG("set intentservice_read_timeout[%u]", intentservice_read_timeout);
    } else {  
        if (ovlexp_route != NULL){
            snprintf(condition, sizeof(condition), "%s:%s", plat_tag, ovlexp_route);
            create_result = ctx->_rpc_channel->create_channel(condition);
            if (create_result != 0) {
                snprintf(condition, sizeof(condition), "%s:%s", plat_tag, DEFAULT_PLATFORM_NAME);
                create_result = ctx->_rpc_channel->create_channel(condition);
            }
        } else {
            if (FLAGS_intent_exp_platform_on) {
                snprintf(condition, sizeof(condition), "%s:%s",
                        plat_tag, FLAGS_intent_exp_platform.c_str());
            } else {
                snprintf(condition, sizeof(condition), "%s:%s", plat_tag, DEFAULT_PLATFORM_NAME);
            }
            create_result = ctx->_rpc_channel->create_channel(condition);
        }
    }

    if (create_result != 0) {
        CFATAL_LOG("gst rpc channel failed to create channel");
        return im::remix::REMIX_ERROR;
    }

    if (FLAGS_besas_trochi_framework && g_switches_on(trochi_framework)
            && TD(q_ctx).trochi_index_conf && TD(q_ctx).trochi_index_conf->downstream_param().intentservice_tmo()) {

        uint32_t limit_time = TD(q_ctx).trochi_index_conf->downstream_param().intentservice_tmo();
        im::gst::GSHandler* handler = ctx->_rpc_channel->get_handler();
        CHECK_FATAL_RETURN_REMIX(handler != NULL);
        handler->set_read_tmo_ms(limit_time);
        handler->set_hedge_tmo_ms(limit_time);
        CDEBUG_LOG("trochi[%u] set intent timeout[%u]", TD(q_ctx).aspreq_data.bes_stra.trochi_index, limit_time);

    } else {

    if (g_switches_on(elastic_framework) && TD(q_ctx).elastic_manager.elastic_id()) {
        uint32_t limit_time = TD(q_ctx).elastic_manager.calc_limit_time(ELASTIC_CONTROL_MODULE::INTENTSERVICE_MODULE);
        CDEBUG_LOG("elastic[%u] get intent timeout[%u]", TD(q_ctx).elastic_manager.elastic_id(), limit_time);

        if (limit_time && g_switches_on(elastic_framework_use_intentservice_timeout)) {
            im::gst::GSHandler* handler = ctx->_rpc_channel->get_handler();
            CHECK_FATAL_RETURN_REMIX(handler != NULL);
            handler->set_read_tmo_ms(limit_time);
            if (g_switches_on(fixed_elastic_hedge)) {
                handler->set_hedge_tmo_ms(limit_time);
            }
            CDEBUG_LOG("elastic[%u] set intent timeout[%u]", TD(q_ctx).elastic_manager.elastic_id(), limit_time);
        }
    }

    }

    if (g_switches_on(mri_add_intentservice_tmo)) {
        im::gst::GSHandler* handler = ctx->_rpc_channel->get_handler();
        CHECK_FATAL_RETURN_REMIX(handler != NULL);
        int64_t revert_tmo_us = std::max((uint32_t)0, 1000 - (uint32_t)handler->get_read_tmo_ms()) * 1000;
        im::mri::trace_latency(INTENTSERVICE_LATENCY_LIMIT, im::mri::LATENCY_US, revert_tmo_us);
        CDEBUG_LOG("add intentservice tmo[%lu] to mri", revert_tmo_us);
    }
    
    return im::remix::REMIX_GO_ON;
}

int IntentServiceProcessModule::set_pa_user_profile_openid_property(
        kaiwu::kaiwu4nad::UserProfile& pa_user_profile,
        const uap::proto::interface::BusinessTagProperty& property) {
    uap::proto::dmp::UserFeature::UserProfile::ProfileTag::OpenidProperty* openid_property =
        pa_user_profile.mutable_openid_property();
    CHECK_STAT(openid_property != NULL, -1, "openid_property is null");
    
    // 定义闪投字段拷贝宏
#define COPY_PA_FIELD(res, src, field) \
    if (src.has_##field()) { \
        res->set_##field(src.field()); \
    }

    COPY_PA_FIELD(openid_property, property, has_good);
    COPY_PA_FIELD(openid_property, property, user_class);
    COPY_PA_FIELD(openid_property, property, url);
    for (uint32_t idx = 0; idx < property.pa_property_list_size(); ++idx) {
        uap::proto::dmp::UserFeature::UserProfile::ProfileTag::OpenidProperty::PaProperty* dmp_pa_property =
            openid_property->add_pa_property_list();
        CHECK_STAT(dmp_pa_property != NULL, -1, "dmp_pa_property is null");
        const uap::proto::interface::BusinessTagProperty::PaProperty& intent_pa_property =
            property.pa_property_list(idx);
        if (intent_pa_property.has_trade_id()) {
            dmp_pa_property->set_trade_id(uap::proto::dmp::UserFeature::UserProfile::ProfileTag::OpenidProperty::
                    PaProperty::TradeID(intent_pa_property.trade_id()));
        }
        if (0 < intent_pa_property.category_ids_size()) {
            ::google::protobuf::RepeatedField< ::google::protobuf::uint64 >* dmp_category_ids = 
                dmp_pa_property->mutable_category_ids();
            CHECK_STAT(dmp_category_ids != NULL, -1, "dmp_category_ids is null");
            dmp_category_ids->CopyFrom(intent_pa_property.category_ids()); //RepeatedField copy
        }
        COPY_PA_FIELD(dmp_pa_property, intent_pa_property, timestamp);
        COPY_PA_FIELD(dmp_pa_property, intent_pa_property, good_id);
        COPY_PA_FIELD(dmp_pa_property, intent_pa_property, brand_id);
        COPY_PA_FIELD(dmp_pa_property, intent_pa_property, city_id);
        COPY_PA_FIELD(dmp_pa_property, intent_pa_property, region_id);
        COPY_PA_FIELD(dmp_pa_property, intent_pa_property, category_id);
        COPY_PA_FIELD(dmp_pa_property, intent_pa_property, user_class);
        COPY_PA_FIELD(dmp_pa_property, intent_pa_property, bhv_type);
        COPY_PA_FIELD(dmp_pa_property, intent_pa_property, good_weight);
        COPY_PA_FIELD(dmp_pa_property, intent_pa_property, price);
        COPY_PA_FIELD(dmp_pa_property, intent_pa_property, depart_id);
        COPY_PA_FIELD(dmp_pa_property, intent_pa_property, dest_id);
        COPY_PA_FIELD(dmp_pa_property, intent_pa_property, shop_id);
        COPY_PA_FIELD(dmp_pa_property, intent_pa_property, url);
    }

#undef COPY_PA_FIELD
    return 0;
}

int IntentServiceProcessModule::uc2intentservice(
    im::remix::QueryContext* q_ctx, im::goldengate::intent::IntentAllRequest* req) {
    CHECK_WARNING_RETURN(q_ctx != NULL && req != NULL);
    ThreadData& td = TD(q_ctx);
    aspreq_data_t* asp_req = &(td.aspreq_data);
    uint32_t src_id = asp_req->src_id[0];
    const SrcInfoDesc* src_info = PD()->get_src_info_conf(src_id);
    CHECK_STAT(src_info != NULL, -1, "src_info is null");
    IntentServiceProcessQueryCtx* curr_ctx = get_self_context(q_ctx);
    UserCenterProcessModule* uc_module = GET_MODULE(UserCenterProcessModule);
    UserCenterProcessQueryCtx* uc_ctx =
        dynamic_cast<UserCenterProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, UserCenterProcessModule));
    CHECK_WARNING_RETURN(uc_ctx != NULL);
    CHECK_WARNING_RETURN(curr_ctx != NULL);
    CHECK_WARNING_RETURN(uc_module != NULL);
    im::goldengate::intent::BehaviorRequest* behavior_request = req->mutable_behavior_request();
    CHECK_STAT_FATAL(behavior_request != NULL, -1, "behavior_request is null");
    // freq_cmatch_list
    uint32_t cmd = 0;
    if (src_info->has_usercenter_cmd()) {
        cmd = src_info->usercenter_cmd();
    }
    if (uc_ctx->_fill_req_done == false) {
        if (uc_module->make_usercenter_request(q_ctx, &uc_ctx->_uc_req) < 0) {
            CWARNING_LOG("make_usercenter_request failed");
            return -1;
        }
        uc_ctx->_fill_req_done = true;
    }

    for (auto& cmatch : uc_ctx->_uc_req.freq_cmatch_list()) {
        behavior_request->add_ad_expose_cmatch_whitelist(cmatch);
    }
    for (auto& cmatch : uc_ctx->_uc_req.show_cmatch_list()) {
        behavior_request->add_ad_show_cmatch_whitelist(cmatch);
    }
    if (cmd == 1) {
        behavior_request->add_request_behavior_types(im::goldengate::intent::FEED_AD_EXPOSE);
        if (g_switches_on(enable_dislike_dataflow_from_intentservice)) {
            behavior_request->add_request_behavior_types(im::goldengate::intent::FEED_AD_DISLIKE);
            CDEBUG_LOG("behavior_request add FEED_AD_DISLIKE");
        }

        for (auto& cmatch : uc_ctx->_uc_req.sess_cmatch_list()) {
            behavior_request->add_ad_expose_cmatch_whitelist(cmatch);
            behavior_request->add_ad_show_cmatch_whitelist(cmatch);
        }
        if (!g_switches_on(intentservice_entity)) {
            im::goldengate::intent::IntentRequest* intent_req = req->mutable_intent_request();
            CHECK_WARNING_RETURN(intent_req != NULL);
            intent_req->add_intent_entity_types(im::goldengate::intent::FEED_AD_CLK);
        }
    }
    if (cmd == 2) {
        behavior_request->add_request_behavior_types(im::goldengate::intent::FEED_AD_EXPOSE_LQ);
        im::goldengate::intent::UserTagRequest* user_tag_req = req->mutable_user_tag_request();
        CHECK_WARNING_RETURN(user_tag_req != NULL);
        user_tag_req->add_request_tag_types(im::goldengate::intent::UNION_USER_TAG);
        for (auto& cmatch : uc_ctx->_uc_req.freq_cmatch_list()) {
            behavior_request->add_ad_click_cmatch_whitelist(cmatch);
        }
        CDEBUG_LOG("fix bes req");
    }
    if (behavior_request->ad_show_cmatch_whitelist_size() > 0) {
        behavior_request->add_request_behavior_types(im::goldengate::intent::FEED_AD_SHOW);
    }
    CDEBUG_LOG("uc2intentservice done");
    return 0;
}

int IntentServiceProcessModule::parse_user_short_term_entity_to_exit(im::remix::QueryContext* q_ctx, ThreadData& td, 
        const std::string& entity, uint64_t entity_sign, uint64_t last_eshow_time, uint32_t eshows, 
        UserCenterProcessModule& uc_module) {
    CHECK_WARNING_RETURN(q_ctx != NULL);
    td.entity_sign_eshow_times[entity_sign] = eshows;
    CDEBUG_LOG("entity_sign_eshow_times add entity [%s] entity_sign [%lu], eshows[%u]",
            entity.c_str(), entity_sign, eshows);
    uint64_t time_interval_entity = uc_module.get_entity_dedup_time_interval(eshows);
    uint64_t cur_time = td.feedas_cur_time;
    CDEBUG_LOG("time cmpare cur_time[%lu] last_eshow_time[%lu] time_interval_entity[%lu]",
        cur_time, last_eshow_time, time_interval_entity);
    if (g_switches_on(top_entity_zhuida)){
        time_interval_entity = uc_module.get_entity_dedup_time_interval(eshows, entity);
    }

    if (cur_time < (last_eshow_time + time_interval_entity)){
        if (td.ue_related_filt_info_table.find(ENTITY_EXPLORE_AND_EXIT_TYPE) ==
                    td.ue_related_filt_info_table.end()) {
            std::vector<std::string> filter_tags;
            td.ue_related_filt_info_table[ENTITY_EXPLORE_AND_EXIT_TYPE] = filter_tags;
        }

        td.ue_related_filt_info_table[ENTITY_EXPLORE_AND_EXIT_TYPE].push_back(std::to_string(entity_sign));
     
        if (g_switches_on(entity_zhuida_state)) {
            td._zhuida_state_map[entity] = last_eshow_time + time_interval_entity;
            CDEBUG_LOG("intentservice add zhuida_state to cache entity [%s] timestamp [%u]",
                    entity.c_str(), td._zhuida_state_map[entity]);
        }
    }
    return 0;
}

im::remix::remix_ret_t IntentServiceProcessModule::record_debugpf_info(
        im::remix::Environment* env, im::remix::QueryContext* q_ctx) {
    if (!g_switches_on(debug_intentservice_eshow_session)) {
        return im::remix::REMIX_GO_ON;
    }
    // 用户数据入debug平台
    CHECK_WARNING_RETURN_REMIX(env != NULL && q_ctx != NULL);
    UNUSED(env);
    UserCenterProcessQueryCtx* uc_ctx =
        dynamic_cast<UserCenterProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, UserCenterProcessModule));
    CHECK_WARNING_RETURN_REMIX(uc_ctx != NULL);
    // 用户曝光数据
    const feed::usercenter::FreqFeedSessionDict& eshow_session = uc_ctx->_freq_session;
    im::debugpf::debug_array_t uc_eshow_arr = D_ARRAY();
    bsl::string tmpstr;
    // 转码缓存
    char trans_buf[NORMAL_BUFFER_LEN] = {0};
    for (int i = 0; i < eshow_session.src_infos_size(); ++i) {
        const feed::usercenter::SrcInfo& src_info = eshow_session.src_infos(i);
        for (int j = 0; j < src_info.advs_size(); ++j) {
            const feed::usercenter::Adv& adv = src_info.advs(j);
            im::debugpf::debug_object_t adv_obj(uc_eshow_arr);
            adv_obj.put("cmatch", src_info.cmatch());
            adv_obj.put("show_time", adv.show_time());
            adv_obj.put("eshow_time", adv.eshow_time());
            if (0 < ul_utf8_to_gbk(trans_buf, sizeof(trans_buf), adv.query().c_str())) {
                adv_obj.put("query", trans_buf);
            }
            adv_obj.put("winfoid", adv.winfoid());
            adv_obj.put("ideaid", adv.ideaid());
            adv_obj.put("unitid", adv.unitid());
            adv_obj.put("planid", adv.planid());
            adv_obj.put("userid", adv.userid());
            if (0 < ul_utf8_to_gbk(trans_buf, sizeof(trans_buf), adv.title().c_str())) {
                adv_obj.put("title", trans_buf);
            }
            adv_obj.put("title_sign", adv.title_sign());
            adv_obj.put("subject", adv.subject().c_str());
            if (0 < ul_utf8_to_gbk(trans_buf, sizeof(trans_buf), adv.brand().c_str())) {
                adv_obj.put("brand", trans_buf);
            }
            adv_obj.put("brand_sign", adv.brand_sign());
            adv_obj.put("fdmcid", adv.fdmcid().c_str());
            adv_obj.put("match_type", adv.match_type());
            if (0 < ul_utf8_to_gbk(trans_buf, sizeof(trans_buf), adv.word().c_str())) {
                adv_obj.put("word", trans_buf);
            }
            if (0 < ul_utf8_to_gbk(trans_buf, sizeof(trans_buf), adv.triggered_query().c_str())) {
                adv_obj.put("triggered_query", trans_buf);
            }
            adv_obj.put("is_click", adv.is_click());
            adv_obj.put("duration", adv.duration());
            adv_obj.put("refresh_state", adv.refresh_state());
            adv_obj.put("video_id", adv.video_id().c_str());
            adv_obj.put("video_sign", adv.video_sign());
            adv_obj.put("slot_duration", adv.slot_duration().c_str());
            adv_obj.put("eshow_ratio", adv.eshow_ratio());
            adv_obj.put("video_duration", adv.video_duration());
            adv_obj.put("scroll_info", adv.scroll_info().c_str());
            tmpstr.clear();
            for (int k = 0; k < adv.pa_feed_adv_info().product_list_size(); ++k) {
                if (k == 0) {
                    tmpstr.appendf("%lu",adv.pa_feed_adv_info().product_list(k));
                } else {
                    tmpstr.appendf(",%lu",adv.pa_feed_adv_info().product_list(k));
                }
            }
            adv_obj.put("pa_feed_adv_info", tmpstr.c_str());
            tmpstr.clear();
            for (int k = 0; k < adv.mt_id_size(); ++k) {
                if (k == 0) {
                    tmpstr.appendf("%u", adv.mt_id(k));
                } else {
                    tmpstr.appendf(",%u", adv.mt_id(k));
                }
            }
            adv_obj.put("mt_id", tmpstr.c_str());
            tmpstr.clear();
            for (int k = 0; k < adv.csids_size(); ++k) {
                if (k == 0) {
                    tmpstr.appendf("%lu", adv.csids(k));
                } else {
                    tmpstr.appendf(",%lu", adv.csids(k));
                }
            }
            adv_obj.put("csids", tmpstr.c_str());
            adv_obj.close();
        }
    }
    uc_eshow_arr.close();
    D_BRIEF("/user_profile/uc_eshow_session", uc_eshow_arr); // collect information
    return im::remix::REMIX_GO_ON;
}

// ref: http://agroup.baidu.com/feedueg/md/article/4218172
int IntentServiceProcessModule::parse_agile_card_feedback(im::remix::QueryContext* query_ctx, 
        const im::goldengate::intent::BehaviorResponse& bev_res) {
    CHECK_WARNING_RETURN(query_ctx != NULL);
    ThreadData& td = TD(query_ctx);
    bool agile_card_response_flag = true;
    uint64_t cur_time = td.feedas_cur_time;
    if (FLAGS_bda_test){
        cur_time = 1631790000;
    }
    const uint32_t& time_interval = PD()->global_params_conf->agile_card_time_interval();
    const uint32_t& time_delta = PD()->global_params_conf->agile_card_time_delta();
    const uint32_t& time_range = PD()->global_params_conf->agile_card_time_range();
    const uint32_t& active_cnt_bound = PD()->global_params_conf->agile_card_active_bound();
    const uint32_t& agile_show_bound = PD()->global_params_conf->agile_card_show_bound();
    CDEBUG_LOG("get agile_card_list from intentservice");
    uint32_t clk_cnt_within_time_interval = 0;
    uint32_t show_cnt_within_time_interval = 0;

    if (bev_res.has_ad_agilecard_feedback_list()) {
        for (const auto& adv : bev_res.ad_agilecard_feedback_list().adv_list()) {
            if (!adv.has_log_type() || !adv.has_cmatch() || !adv.has_plan_id()
                || !adv.has_unit_id() || !adv.has_idea_id() || !adv.has_user_id()) {
                CDEBUG_LOG("agile adv may has no [log_type cmatch plan_id unit_id idea_id user_id]");
                continue;
            }
            if (AgileCardLogType(adv.log_type()) == AgileCardLogType::AGILECARD_ABANDON) continue;
            CDEBUG_LOG("agile log_type cmatch plan_id unit_id idea_id user_id: [%u|%u|%lu|%lu|%lu|%lu]", 
                    adv.log_type(), adv.cmatch(), adv.plan_id(), adv.unit_id(), adv.idea_id(), adv.user_id());
            if (adv.has_timestamp()) {
                CDEBUG_LOG("agile adv has timestamp [%lu]", adv.timestamp());
                uint64_t adv_time = adv.timestamp()/1000;
                if (AgileCardLogType(adv.log_type()) == AgileCardLogType::AGILECARD_EXPOSE && (cur_time - adv_time < time_delta)) {
                    agile_card_response_flag = false;
                }
                if (AgileCardLogType(adv.log_type()) == AgileCardLogType::AGILECARD_EXPOSE && (cur_time - adv_time < time_interval)) {
                    show_cnt_within_time_interval += 1;
                }
                if (AgileCardLogType(adv.log_type()) == AgileCardLogType::AGILECARD_CLK && (cur_time - adv_time < time_interval)) {
                    clk_cnt_within_time_interval += 1;
                }
            }

            if (adv.has_feedback_type()) {
                CDEBUG_LOG("agile adv has feedback_type [%s]", adv.feedback_type().c_str());
                agile_feedback_type_handle(query_ctx, adv);// feedas-5974
            }

        }
        if ((show_cnt_within_time_interval > agile_show_bound) 
                && (clk_cnt_within_time_interval < active_cnt_bound)) {
            agile_card_response_flag = false;
        }
    }

    td.agile_card_response_flag = agile_card_response_flag;
    return 0;
}

void IntentServiceProcessModule::check_set_agile_card_client_id(im::goldengate::intent::FlowInfo& flow_info) {
    flow_info.set_client_id(im::goldengate::intent::FEEDAS);
}

// ref: https://console.cloud.baidu-int.com/devops/icafe/issue/feedas-5974/show?from=page
int IntentServiceProcessModule::agile_feedback_type_handle(im::remix::QueryContext* query_ctx, 
        const im::goldengate::intent::AgileCardAdv& agile_adv) {
    CHECK_WARNING_RETURN(query_ctx != NULL);
    UpinProcessQueryCtx* upin_ctx = dynamic_cast<UpinProcessQueryCtx*>(
            GET_MODULE_CONTEXT(query_ctx, UpinProcessModule));
    if (upin_ctx == NULL) return 0;
    UserCenterProcessQueryCtx* uc_ctx = dynamic_cast<UserCenterProcessQueryCtx*>(
            GET_MODULE_CONTEXT(query_ctx, UserCenterProcessModule));
    if (uc_ctx == NULL) return 0;
    ReqProcessQueryCtx* req_ctx = dynamic_cast<ReqProcessQueryCtx*>(
            GET_MODULE_CONTEXT(query_ctx, ReqProcessModule));
    CHECK_WARNING_RETURN(req_ctx != NULL);

    uint32_t adv_trade = 0;
    uint32_t adv_trade1 = 0;
    const NewMegUserTrade::ValueType* trade_dict = NewMegUserTrade::seek(agile_adv.user_id());
    if (trade_dict != NULL) {
        adv_trade = trade_dict->trade2();
        adv_trade1 = adv_trade/100;
    }
    CDEBUG_LOG("agile_adv_has_meg_trade [%u]", adv_trade);

    const uint32_t& time_interval = PD()->global_params_conf->agile_card_time_interval();
    uint32_t feedback_type = 0;
    convert_to_uint32(agile_adv.feedback_type().c_str(), &feedback_type);
    CDEBUG_LOG("agile adv has feedback_type [%s|%d]", agile_adv.feedback_type().c_str(), feedback_type);

    if (AgileCardFeedbackType(feedback_type) == AgileCardFeedbackType::AGILE_DISLIKE 
            || AgileCardFeedbackType(feedback_type) == AgileCardFeedbackType::AGILE_NONEED) {// use dislike strategy
        std::set<uint64_t>& user_dislike_idea_dedup_set = req_ctx->get_user_dislike_idea_dedup_set();
        std::set<uint64_t>& user_dislike_idea_for_entity_dedup_set = req_ctx->get_user_dislike_idea_for_entity_dedup_set();
        std::set<uint32_t>& user_dislike_userid_dedup_set = req_ctx->get_user_dislike_userid_dedup_set();
        std::map<uint32_t, DislikeTrade1Item>& user_dislike_meg_trade1_table = req_ctx->get_user_dislike_meg_trade1_table();
        
        user_dislike_idea_dedup_set.insert(agile_adv.idea_id());
        user_dislike_idea_for_entity_dedup_set.insert(agile_adv.idea_id());
        user_dislike_userid_dedup_set.insert(agile_adv.user_id());
        
        if (adv_trade1 != 0) {
            if (user_dislike_meg_trade1_table.find(adv_trade1) == user_dislike_meg_trade1_table.end()) {
                DislikeTrade1Item item(1, time_interval);
                user_dislike_meg_trade1_table[adv_trade1] = item;
            } else {
                DislikeTrade1Item& item = user_dislike_meg_trade1_table[adv_trade1];
                item.dislike_count += 1;
            }
        }

        CDEBUG_LOG("agile_feeback_dislike_or_no_need [%lu|%lu|%u]", agile_adv.idea_id(), agile_adv.user_id(), adv_trade1);
    } else if (AgileCardFeedbackType(feedback_type) == AgileCardFeedbackType::AGILE_LESS) {// use freq_control strategy
        std::set<uint32_t>& upin_user_dedup_set = upin_ctx->get_upin_user_dedup_set();
        std::set<uint64_t>& upin_ideaid_dedup_set = upin_ctx->get_upin_ideaid_dedup_set();
        std::set<uint64_t>& upin_planid_dedup_set = upin_ctx->get_upin_planid_dedup_set();
        std::set<uint32_t>& upin_trade2_dedup_set = upin_ctx->get_upin_trade2_dedup_set();
        if (TD(query_ctx).is_uc_freq_succ) {
            upin_user_dedup_set = uc_ctx->get_upin_user_dedup_set();
            upin_ideaid_dedup_set = uc_ctx->get_upin_ideaid_dedup_set();
            upin_planid_dedup_set = uc_ctx->get_upin_planid_dedup_set();
            upin_trade2_dedup_set = uc_ctx->get_upin_trade2_dedup_set();
        }

        std::set<uint32_t>& showninfo_user_dedup_set = req_ctx->get_showninfo_user_dedup_set();
        std::set<uint64_t>& showninfo_ideaid_dedup_set = req_ctx->get_showninfo_ideaid_dedup_set();
        std::set<uint32_t>& showninfo_trade2_dedup_set = req_ctx->get_showninfo_trade2_dedup_set();

        const float& agile_card_less_prob = PD()->global_params_conf->agile_card_less_prob();
        float prob = static_cast<float>(std::rand()) / RAND_MAX;
        if (FLAGS_bda_test) prob = 0.0;

        if (prob < agile_card_less_prob) {
            upin_user_dedup_set.insert(agile_adv.user_id());
            upin_ideaid_dedup_set.insert(agile_adv.idea_id());
            upin_planid_dedup_set.insert(agile_adv.plan_id());
            showninfo_user_dedup_set.insert(agile_adv.user_id());
            showninfo_ideaid_dedup_set.insert(agile_adv.idea_id());
            if (adv_trade != 0) {
                upin_trade2_dedup_set.insert(adv_trade);
                showninfo_trade2_dedup_set.insert(adv_trade);
            }
        }
        CDEBUG_LOG("agile_adv_user_less [%lu|%lu|%lu|%u]", 
                agile_adv.idea_id(), agile_adv.user_id(), agile_adv.plan_id(), adv_trade);
    }
    return 0;
}

// 判断是否为厂商意图降级流量，命中则不请求idm, https://ku.baidu-int.com/knowledge/HFVrC7hq1Q/olRtB0K0wh/yDbH7CcCxs/-gZy37sUkoCKeg
bool IntentServiceProcessModule::hit_intent_prefetch_kpi_opt(im::remix::QueryContext *q_ctx) {
    ThreadData &td = TD(q_ctx);

    if (g_switches_on(intent_kpi_opt_add_ignore_uas)) {
        IntentServiceProcessQueryCtx *curr_ctx = dynamic_cast<IntentServiceProcessQueryCtx *>(get_self_context(q_ctx));

        if (curr_ctx && curr_ctx->_ignore_uas) {
            CDEBUG_LOG("ignore_uas set levelinfo=2");
            return true;
        }
    }

    //未命中实验和预取条件
    if (!td.aspreq_data.adx_trans_req.is_intent_prefetch()) {
        return false;
    }

    //只有uas降级逻辑会做本次优化
    bool hit_intent_kpi_opt = false;
    if (g_switches_on(elastic_framework) && td.elastic_manager.elastic_id()
            && td.elastic_manager.get_intent_level()) {
        if (INTENT_LEVEL_IGNORE_UAS == td.elastic_manager.get_intent_level()) {
            hit_intent_kpi_opt = true;
        }
        CDEBUG_LOG("elastic_framework set intent level_info[%u]", td.elastic_manager.get_intent_level());
    }

    if (FLAGS_besas_trochi_framework && g_switches_on(trochi_framework) && td.trochi_index_conf && td.trochi_index_conf->downstream_param().intent_level()) {
        if (INTENT_LEVEL_IGNORE_UAS == td.trochi_index_conf->downstream_param().intent_level()) {
            hit_intent_kpi_opt = true;
        }
        CDEBUG_LOG("trochi_framework set intent level_info[%u]", td.trochi_index_conf->downstream_param().intent_level());
    }

    return hit_intent_kpi_opt;
}

int IntentServiceProcessModule::add_intent_succ_mri_log(im::remix::QueryContext *q_ctx, bool gst_succ) {
    if (!g_switches_on(intent_add_level_mri_tmo_switch)) {
        CDEBUG_LOG("not hit level_mri_tmo");
        return 0;
    }
    IntentServiceProcessQueryCtx *curr_ctx = dynamic_cast<IntentServiceProcessQueryCtx *>(get_self_context(q_ctx));
    CHECK_WARNING_RETURN_REMIX(curr_ctx != NULL);
    im::goldengate::intent::IntentAllRequest* intentservice_request = curr_ctx->_intentservice_request;
    if (!intentservice_request) {
        return -1;
    }

    //level_info
    im::goldengate::intent::FlowInfo* flow_info = intentservice_request->mutable_flow_info();
    CHECK_STAT(flow_info != NULL, -1, "flow_info is null");
    uint32_t level_info = flow_info->level_info();
    uint32_t pv_info = flow_info->pv_info();
    uint32_t duration = gst_succ ? 10000000 : 0;
    if (im::goldengate::intent::BES_FROM_BFP == pv_info) {
        im::mri::trace_latency_duration(MRI_INTENT_BFP_NORMAL_SUCC, duration);
    } else if (im::goldengate::intent::BES_FROM_SA == pv_info) {
        switch(level_info) { 
            case INTENT_LEVEL_NORMAL:
                im::mri::trace_latency_duration(MRI_INTENT_SA_NORMAL_SUCC, duration);
                break;
            case INTENT_LEVEL_IGNORE_UAS:
                im::mri::trace_latency_duration(MRI_INTENT_SA_IGNORE_UAS_SUCC, duration);
                break;
            case INTENT_LEVEL_IGNORE_IDM_UAS_REWRITE:
                im::mri::trace_latency_duration(MRI_INTENT_SA_IGNORE_IDM_UAS_REWRITE_SUCC, duration);
                break;
        }
    }
    CDEBUG_LOG("add_low_tmo_mri_log");
    return 0;
}

} // namespace feedas
} // namespace feed
#undef MOD_NAME
/* vim: set ts=4 sw=4 sts=4 tw=100 et: */
