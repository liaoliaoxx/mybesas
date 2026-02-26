// Copyright (c) 2021 Baidu.com, Inc. All Rights Reserved

#include "feed_rta_read_module.h"

#include <ctime>

#include <xbuiltin/DictV2.h>

#include "data_manager_module.h"
#include "feedas_adv_data.h"
#include "feedas_defines.h"
#include "feedas_gflags.h"
#include "feedas_mri_trace.h"
#include "feedas_utils.h"
#include "feedas_thread_data.h"
#include "feedas_lib_md5.h" // MD5String
#include "rtaserver_utils.h"

#include "feedas_dict.h"
#include "strategy_plugin_dict.pb.h"
#include "rta_feed_user_dict.pb.h"

#define MOD_NAME "FeedRtaReadModule"

namespace feed {
namespace feedas {

MODULE_REGISTER(FeedRtaReadModule);

extern const uint32_t device_brand_id_default;

char FEED_RTA_USER_INFO_DICT[] = "feed_rta_user_info_dict";
int FeedRtaUtils::read_rta_user_info(im::remix::QueryContext *q_ctx){
    CHECK_WARNING_RETURN(NULL != q_ctx);
    ThreadData& td = TD(q_ctx);

    typedef xbuiltin::MTSVDict<dict::RtaUserInterDict> FeedRtaUserDict;
    FeedRtaUserDict* rta_user_dict = &InnerMDict<dict::RtaUserInterDict, FEED_RTA_USER_INFO_DICT>::instance();
    CHECK_WARNING_RETURN(NULL != rta_user_dict);

    typedef xbuiltin::TSVDict<dict::RtaUserInterDict> FeedRtaUserTSVDict;
    FeedRtaUserTSVDict* current_dict = rta_user_dict->current_dict();
    CHECK_WARNING_RETURN(NULL != current_dict);

    FeedRtaUserTSVDict::iterator iter = current_dict->begin();
    FeedRtaUserTSVDict::iterator rta_dict_end = current_dict->end();

    for (; iter != rta_dict_end; ++iter) {
        if (!iter->has_api_url() || !iter->has_token()) {
            CWARNING_LOG("FeedRtaUtils read_rta_user_info lack of api_url or token");
            continue;
        }

        std::string token = iter->token();
        std::unordered_map<std::string, FeedRtaUserInfo>::iterator info_map_iter = td.feed_rta_user_info_map.find(token);
        // if token first appear
        if (info_map_iter == td.feed_rta_user_info_map.end()) {
            CDEBUG_LOG("FeedRtaUtils read_rta_user_info first set token[%s]", token.c_str());
            FeedRtaUserInfo rta_user_info;
            rta_user_info.token = iter->token();
            rta_user_info.api_url = iter->api_url();
            rta_user_info.timeout = iter->timeout();
            rta_user_info.customer_operation = iter->customer_operation();
            rta_user_info.rta_qps_prob = iter->rta_qps_prob();
            rta_user_info.rta_cache_time = iter->rta_cache_time();
            
            rta_user_info.need_device_brand_id = iter->need_device_brand_id();
            rta_user_info.need_os_major_version = iter->need_os_major_version();
            rta_user_info.need_cuid = iter->need_cuid();
            rta_user_info.need_union_id = iter->need_union_id();
            rta_user_info.cunstomer_request_format = iter->cunstomer_request_format();
            rta_user_info.need_timestamp = iter->need_timestamp();
            rta_user_info.need_pre_fetch = iter->need_pre_fetch();

            for (int i = 0; i < iter->rta_ids_size(); ++i) {
                rta_user_info.rtaid_set.emplace(iter->rta_ids(i));
            }
            if (iter->has_rta_custom_token()) {
                rta_user_info.rta_custom_token = iter->rta_custom_token();
            }

            td.feed_rta_user_info_map[token] = rta_user_info;
            CDEBUG_LOG("FeedRtaUtils read_rta_user_info set token[%s] rta_info to feed_rta_user_info_map", token.c_str());
        } else {
            CDEBUG_LOG("FeedRtaUtils read_rta_user_info not first set token[%s]", token.c_str());
            FeedRtaUserInfo& rta_user_info = td.feed_rta_user_info_map[token];
            CDEBUG_LOG("FeedRtaUtils read_rta_user_info the size of rtaid_set before merge is [%zu]", rta_user_info.rtaid_set.size());
            for (int i = 0; i < iter->rta_ids_size(); ++i) {
                rta_user_info.rtaid_set.emplace(iter->rta_ids(i));
            }
            CDEBUG_LOG("FeedRtaUtils read_rta_user_info the size of rtaid_set after merge is [%zu]", rta_user_info.rtaid_set.size());
        }
    }
    return 0;
}

int FeedRtaUtils::make_rtaserver_common_info(
    im::remix::QueryContext* q_ctx, feed::rtaserver::RtaServerRequest* rtaserver_request) {
    
    CHECK_WARNING_RETURN(NULL != q_ctx && NULL != rtaserver_request);
    ThreadData& td = TD(q_ctx);
    const aspreq_data_t& aspreq_data = td.aspreq_data;
    feed::rtaserver::CommonInfo* common_info = rtaserver_request->mutable_common_info();

    // set srcid & cmatch
    for (int i = 0; i < aspreq_data.src_num; ++i) {
        common_info->add_src_id(aspreq_data.src_id[i]);
        common_info->add_cmatchs(aspreq_data.cmatch[i]);
    }

    // set os_type
    if (aspreq_data.os_id == MOB_OS_ID_ANDROID) {
        common_info->set_os_type(feed::rtaserver::ANDROID);
        if (aspreq_data.android_id[0] != '\0') {
            // set android_id
            common_info->set_android_id(aspreq_data.android_id);
        }
        if (aspreq_data.oaid[0] != '\0') {
            // set oaid
            common_info->set_oaid(aspreq_data.oaid);
        }
    } else if (aspreq_data.os_id == MOB_OS_ID_IPHONE) {
        common_info->set_os_type(feed::rtaserver::IOS);
    } else {
        common_info->set_os_type(feed::rtaserver::UNKNOWN);
    }

    // set device_id
    if (g_switches_on(feedrta_device_check) && aspreq_data.device_id[0] == '\0') {
        return -1;
    }
    common_info->set_device_id(aspreq_data.device_id);

    // set device_id_encrypt_type
    if (aspreq_data.device_id_encrypt_type[0] == '0') {
        common_info->set_device_id_encrypt_type(feed::rtaserver::ORIGINAL);
    } else if (aspreq_data.device_id_encrypt_type[0] == '1') {
        common_info->set_device_id_encrypt_type(feed::rtaserver::SHA1);
    } else if (aspreq_data.device_id_encrypt_type[0] == '2') {
        common_info->set_device_id_encrypt_type(feed::rtaserver::MD5);
    }

    // set default ip
    common_info->set_user_ip_v4(aspreq_data.user_ip_str);
    common_info->set_user_ip_v6(aspreq_data.user_ipv6_str);

    // set default use hash
    common_info->set_redis_hash_format(true);

    // set cuid
    if (g_switches_on(enable_add_cuid_to_rta_common_info)) {
        common_info->set_cuid(aspreq_data.mob_cuid);
        CDEBUG_LOG("add cuid:%s to rta_common_info", aspreq_data.mob_cuid);
    }

    CDEBUG_LOG("FeedRtaUtils make_rtaserver_common_info add rtaserver common_info[%s]", common_info->DebugString().c_str());
    return 0;
}

int FeedRtaUtils::make_rtaserver_interact_info(
        im::remix::QueryContext* q_ctx,
        feed::rtaserver::RtaServerRequest* rtaserver_request,
        const FeedRtaSetting& custom_setting) {

    CHECK_WARNING_RETURN(NULL != q_ctx && NULL != rtaserver_request);
    ThreadData& td = TD(q_ctx);
    const aspreq_data_t& aspreq_data = td.aspreq_data;
 
    std::unordered_map<std::string, FeedRtaUserInfo>::iterator iter = td.feed_rta_user_info_map.begin();
    for (; iter != td.feed_rta_user_info_map.end(); ++iter) {
        const FeedRtaUserInfo& user_info = iter->second;
        if (custom_setting.is_pre_only && (user_info.need_pre_fetch == 0)) {
            CWARNING_LOG("not pre fetch token, skip fill request");
            continue;
        }
        if (user_info.token == "" || user_info.api_url == "") {
            CWARNING_LOG("lack of api_url or token");
            continue;
        }
        if (!should_interact_rta_server(q_ctx, user_info)) {
            CDEBUG_LOG("token[%s] skip interact rtaserver", user_info.token.c_str());
            continue;
        }
        feed::rtaserver::InteractInfo* interact_info = rtaserver_request->add_interact_info();
        if (interact_info == NULL) {
            CWARNING_LOG("get interact_info point failed");
            continue;
        }

        interact_info->set_rta_url(user_info.api_url);
        interact_info->set_token(user_info.token);
        if (user_info.rta_custom_token != "" && user_info.rta_custom_token.c_str()[0] != '\0') {
            interact_info->set_rta_custom_token(user_info.rta_custom_token);
        }
        interact_info->set_timeout(user_info.timeout);
        interact_info->set_cache_time(user_info.rta_cache_time);
        if (!g_switches_on(feed_rta_close_send_rtaid)) {
            auto rtaid_iter = user_info.rtaid_set.begin();
            for (; rtaid_iter != user_info.rtaid_set.end(); ++rtaid_iter) {
                interact_info->add_rta_ids(*rtaid_iter);
            }
        }
        interact_info->set_flow_type(feed::rtaserver::SHOUBAI);

        if (user_info.need_device_brand_id != 0) {
            if (aspreq_data.os_id == MOB_OS_ID_ANDROID) {
                const feed::feedas::new_dict::z::DeviceBrandFormatDict::V* device_brand_format_dict_ptr = NULL;
                if ((device_brand_format_dict_ptr = DeviceBrandFormatDict::seek(
                                aspreq_data.mobile_model)) != NULL) {
                    interact_info->set_android_device_brand_type(device_brand_format_dict_ptr->device_brand_id());
                } else {
                    interact_info->set_android_device_brand_type(device_brand_id_default);
                }
            }
        }

        if (user_info.need_os_major_version != 0) {
            interact_info->set_os_major_version(get_os_major_version(aspreq_data.android_version));
        }

        if (user_info.need_cuid != 0 && aspreq_data.mob_cuid[0] != '\0') {
            std::vector<std::string> cuid_split_str;
            split_string_to_vec(aspreq_data.mob_cuid, '|', &cuid_split_str);
            if (cuid_split_str.size() > 0) {
                char cuid_md5_str[MD5_SIZE] = {0};
                std::transform(cuid_split_str[0].begin(), cuid_split_str[0].end(),
                        cuid_split_str[0].begin(), ::toupper);
                char* writable_cuid_split_str = new char[cuid_split_str[0].length() + 1];
                snprintf(writable_cuid_split_str, cuid_split_str[0].length() + 1, "%s", cuid_split_str[0].c_str()); 
                MDString(cuid_md5_str, writable_cuid_split_str);
                interact_info->set_cuid_md5(cuid_md5_str);
                delete[] writable_cuid_split_str;
            }
            interact_info->set_cuid(aspreq_data.mob_cuid);
        }

        if (user_info.need_union_id != 0) {
            interact_info->set_union_id(td.union_id);
        }

        if (user_info.cunstomer_request_format != 0) {
            interact_info->set_cunstomer_request_format(static_cast<feed::rtaserver::CustomerRequestFormat>(user_info.cunstomer_request_format));
            if (g_switches_on(feed_rta_default_accept)) {
                CDEBUG_LOG("FeedRtaUtils make_rtaserver_interact_info set cunstomer_request_format[%llu]", 
                interact_info->cunstomer_request_format());
            }
        }

        if (user_info.need_timestamp != 0) {
            interact_info->set_timestamp(get_timestamp());
        }
        
        if (g_switches_on(feed_rta_default_accept) && user_info.customer_operation != 0) {
            interact_info->set_customer_operation(user_info.customer_operation);
            CDEBUG_LOG("FeedRtaUtils make_rtaserver_interact_info set customer_operation[%llu]", 
            interact_info->customer_operation());
        }
        
        if (g_switches_on(enable_feed_rta_exp_id)) {
            const RtaExpInfo* exp_info = PD()->rta_exp_info_conf->get_feed_rta_exp_by_key(user_info.token);
            if (exp_info != nullptr) { 
                CDEBUG_LOG("FeedRtaUtils make_rtaserver_interact_info: token[%s] has exp_info", user_info.token.c_str());
                if (exp_info->exp_id() != 0) {
                    interact_info->set_exp_id(exp_info->exp_id());
                    CDEBUG_LOG("FeedRtaUtils make_rtaserver_interact_info: set exp_id[%lu]", interact_info->exp_id());
                }
            }
        }
        
        CDEBUG_LOG("FeedRtaUtils make_rtaserver_interact_info add rtaserver interact_info[%s]", interact_info->DebugString().c_str());
    }
    return 0;
}

int FeedRtaUtils::make_rtaserver_request(
    im::remix::QueryContext *q_ctx,
    feed::rtaserver::RtaServerRequest* rtaserver_request,
    const FeedRtaSetting& custom_setting) {
    CHECK_WARNING_RETURN(NULL != q_ctx && NULL != rtaserver_request);
    ThreadData& td = TD(q_ctx);
    const aspreq_data_t& aspreq_data = td.aspreq_data;

    if (make_rtaserver_interact_info(q_ctx, rtaserver_request, custom_setting) < 0) {
        CWARNING_LOG("FeedRtaUtils make rtaserver request interact_info failed");
        return -1;
    }

    if (0 == rtaserver_request->interact_info().size()) {
        CWARNING_LOG("FeedRtaUtils interact_info size is 0, no need interact rtaserver");
        return -1;
    }

    if (make_rtaserver_common_info(q_ctx, rtaserver_request) < 0) {
        CDEBUG_LOG("FeedRtaUtils make rtaserver request common_info failed");
        return -1;
    }
    
    rtaserver_request->set_qid(aspreq_data.qid_64);
    rtaserver_request->set_cmd(custom_setting.rta_cmd);
    rtaserver_request->set_redis_cmd_type(feed::rtaserver::RedisCmdType::HGETALL);
    CDEBUG_LOG("FeedRtaUtils make_rtaserver_request rtaserver_request body[%s]", rtaserver_request->DebugString().c_str());
    return 0;
}

bool FeedRtaUtils::should_interact_rta_server(
        im::remix::QueryContext* q_ctx, const FeedRtaUserInfo& user_info) {
    CHECK_WARNING_RETURN(NULL != q_ctx);
    ThreadData& td = TD(q_ctx);

    float probs = PD()->global_params_conf->interact_rta_default_probability();
    probs = user_info.rta_qps_prob;
    CDEBUG_LOG("set probs[%f]", probs);

    uint32_t rand_num = std::rand() % RAND_MAX;
    CDEBUG_LOG("generate rand num[%u]", rand_num);

    uint32_t interact_prob = (uint32_t)(std::min(probs, 1.0f) * RAND_MAX);
    CDEBUG_LOG("interact_prob num[%u]", interact_prob);
    return rand_num <= interact_prob;
}

bool FeedRtaReadModule::should_ignore(
        im::remix::Environment* env, im::remix::QueryContext* q_ctx) {
    return true;
}



void FeedRtaReadModQueryCtx::record_notice_log(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    if (g_switches_on(feed_rta_write_decouple)) {
        CDEBUG_LOG("FeedRtaReadModule set frta_re=(%u|%u) to notice log", _feed_rta_req_user_size, _feed_rta_res_size);
    } else {
        CDEBUG_LOG("set frta_re=(%u|%u) to notice log", _feed_rta_req_user_size, _feed_rta_res_size);
    }
    return;
}

im::remix::remix_ret_t FeedRtaReadModule::handle_data(
        im::remix::Environment *env, im::remix::QueryContext *q_ctx) {
    CHECK_WARNING_RETURN_REMIX(NULL != env && NULL != q_ctx);

    ThreadData& td = TD(q_ctx);
    feed::rtaserverclient::RtaserverClient& feed_rta_client = td.rta_client;
    feed_rta_client.clear();
    feed::rtaserver::RtaServerRequest* rtaserver_request = feed_rta_client.get_rtaserver_request();
    CHECK_WARNING_RETURN_REMIX(rtaserver_request != NULL);
    FeedRtaSetting custom_setting;
    custom_setting.is_pre_only = false;
    custom_setting.rta_cmd = feed::rtaserver::READ_ONLY;

    if (FeedRtaUtils::make_rtaserver_request(q_ctx, rtaserver_request, custom_setting) < 0) {
        CDEBUG_LOG("FeedRtaReadModule make rtaserver request failed");
        return im::remix::REMIX_GO_ON;
    }

    if (g_switches_on(update_rta_client_send)) {
        uint32_t key_id = feed::rtaserver::generate_balance_keyid(td.aspreq_data.device_id);
        if (g_switches_on(update_rta_client_ovlexp)) {
            char condition[NORMAL_BUFFER_LEN];
            const char* ovlexp_route = get_exp_route(TD(q_ctx).ovlexp_info, "feedas2feedrtaserver");
            if (ovlexp_route != NULL) {
                snprintf(condition, sizeof(condition), "%s:%s",
                        "exp_platform", ovlexp_route);
            } else {
                snprintf(condition, sizeof(condition), "%s:%s",
                        "exp_platform", "n");
            }
            if (feed_rta_client.send(key_id, TD(q_ctx).ovlexp_info, condition) != 0) {
                CWARNING_LOG("UnionidProcessModule send rtaserver request failed");
                return im::remix::REMIX_ERROR;
            }
        } else {
            if (feed_rta_client.send(key_id) != 0) {
                CWARNING_LOG("FeedRtaReadModule send rtaserver request failed");
                return im::remix::REMIX_ERROR;
            }
        }
    } else {
        if (g_switches_on(update_rta_client_ovlexp)) {
            char condition[NORMAL_BUFFER_LEN];
            const char* ovlexp_route = get_exp_route(TD(q_ctx).ovlexp_info, "feedas2feedrtaserver");
            if (ovlexp_route != NULL) {
                snprintf(condition, sizeof(condition), "%s:%s",
                        "exp_platform", ovlexp_route);
            } else {
                snprintf(condition, sizeof(condition), "%s:%s",
                        "exp_platform", "n");
            }
            if (feed_rta_client.send(TD(q_ctx).ovlexp_info, condition) != 0) {
                CWARNING_LOG("UnionidProcessModule send rtaserver request failed");
                return im::remix::REMIX_ERROR;
            }
        } else {
            if (feed_rta_client.send() != 0) {
                CWARNING_LOG("FeedRtaReadModule send rtaserver request failed");
                return im::remix::REMIX_ERROR;
            }
        }
    }

    if (feed_rta_client.receive() != 0) {
        CWARNING_LOG("FeedRtaReadModule receive rtaserver response failed");
        return im::remix::REMIX_ERROR;
    }
    feed::rtaserver::RtaServerResponse* rtaserver_response = feed_rta_client.get_rtaserver_response();
    if (rtaserver_response == NULL) {
        CWARNING_LOG("FeedRtaReadModule get rtaserver response failed");
        return im::remix::REMIX_ERROR;
    }

    get_self_context(q_ctx)->_feed_rta_req_user_size = (uint32_t)rtaserver_request->interact_info_size();
    get_self_context(q_ctx)->_feed_rta_res_size = (uint32_t)rtaserver_response->interact_res_size();
    get_self_context(q_ctx)->_is_rtaserver_valid = true;
    get_self_context(q_ctx)->_rtaserver_res = rtaserver_response;
    
    if (g_switches_on(feed_rta_write_decouple)) {
        CDEBUG_LOG("FeedRtaReadModule update request_size[%zu] response_size[%zu] valid[%u]", 
        get_self_context(q_ctx)->_feed_rta_req_user_size, 
        get_self_context(q_ctx)->_feed_rta_res_size,
        get_self_context(q_ctx)->_is_rtaserver_valid);
    }
    return im::remix::REMIX_GO_ON;
}

} // namespace feedas
} // namespace feed

#undef MOD_NAME
