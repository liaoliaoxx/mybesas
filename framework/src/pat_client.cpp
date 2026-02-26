#include "pat_client.h"
#include "pat_module.h"
#include "data_manager_module.h"
#include "device_brand_format.pb.h"
#include "strategy_plugin_dict.pb.h"
#include "bes_package_name_appid_dict.pb.h"
#include "ocpc_api_dict.pb.h"
#include "feedas_gflags.h"
#include "pb_to_json.h"
#include "pa_pre_process_module.h"
#include "pa_bdrp_process_module.h"
#include "usercenter_process_module.h"
#include "kaiwu_process_module.h"
#include "uas_process_module.h"
#include "intentservice_process_module.h"
#include "bsl/var/GbkJsonDeserializer.h"
#include "feedas_process_data.h"
#include "feedas_ubmonitor.h"
#include "feedproxy_interface.pb.h"

namespace feed{
namespace feedas{

static const char* DEFAULT_PLATFORM_NAME = "n";
static const int MAX_PASSPORT_SIZE = 64;

PatClientCtx::PatClientCtx() {
    init_context();
}

int PatClientCtx::init_context() {
    clear();
    return 0;
}

int PatClientCtx::clear() {
    _pat_ip_list.clear();
    for (uint32_t idx = 0; idx < shard_num && idx < MAX_PAT_SHARD_NUM; ++idx) {
        talks[idx].clear();
    }
    pat_send_status = 0;
    pat_recv_status = 0;
    shard_num = 0;
    return 0;
}

// 添加监控项
void PatClientCtx::record_monitor_items(im::remix::QueryContext* q_ctx,
        const im::remix::timer_t& mod_query_time){
    CHECK_NULL_VOID(q_ctx);

    ThreadData& td = TD(q_ctx);
    //整体处理耗时, 等于notice中的tm
    FEEDAS_ADD_MONITOR(ubmonitor::PAT_PROCESS_TIME, mod_query_time.usec_elapsed());

}

// 打印notice日志
void PatClientCtx::record_notice_log(im::remix::QueryContext* q_ctx){
    CHECK_NULL_VOID(q_ctx);

    ThreadData& td = TD(q_ctx);
    bsl::string& notice_log = td.notice_log_buffer;
    notice_log.appendf("pat=(%u,%u) ", pat_send_status, pat_recv_status);

    notice_log.appendf("pat_ip=(");
    for (uint32_t i = 0; i < _pat_ip_list.size(); ++i){
        if (i == _pat_ip_list.size() - 1){
            notice_log.appendf("%s", _pat_ip_list[i].c_str());
        } else {
            notice_log.appendf("%s,", _pat_ip_list[i].c_str());
        }
    }
    notice_log.appendf(") ");
}
void PatClient::set_device_info(
        im::remix::QueryContext* q_ctx,
        im::feedpat::interface::DeviceInfo* device_info) {
    if (q_ctx == NULL || device_info == NULL) {\
        CFATAL_LOG("q_ctx[%p] or device_info[%s] is null", q_ctx, device_info);
        return;
    }
    ThreadData& td = TD(q_ctx);
    device_info->set_device_id(td.aspreq_data.device_id);
    device_info->set_cuid(td.aspreq_data.mob_cuid);
    device_info->set_baidu_id(td.aspreq_data.baidu_id);
    device_info->set_android_id(td.aspreq_data.android_id);
    device_info->set_os_type(static_cast<int>(im::feedpat::interface::DEVICE_PHONE));
    device_info->set_mac(td.aspreq_data.mac);
    device_info->set_screen_height(td.aspreq_data.screen_height);
    device_info->set_screen_width(td.aspreq_data.screen_width);
}

void PatClient::set_user_info(
        im::remix::QueryContext* q_ctx,
        UpinProcessQueryCtx* upin_ctx,
        im::feedpat::interface::UserInfo* user_info) {
    CDEBUG_LOG("set user info start");
    if (q_ctx == NULL || user_info == NULL) {\
        CFATAL_LOG("q_ctx[%p] or user_info[%s] is null", q_ctx, user_info);
        return;
    }
    ThreadData& td = TD(q_ctx);
    char passport[MAX_PASSPORT_SIZE] = {'\0'};
    snprintf(passport, sizeof(passport), "%lu", td.aspreq_data.passport_user_id);
    user_info->set_passport_id(passport);
    user_info->set_coord_type(td.aspreq_data.coordinate_type);
    user_info->set_longitude(td.aspreq_data.shoubai_longitude);
    user_info->set_latitude(td.aspreq_data.shoubai_latitude);
    if (td.new_age_v2_id != 0) {
        user_info->set_age(td.new_age_v2_id);
        CDEBUG_LOG("proxy use new_age_v2_id = [%u]", td.new_age_v2_id);
    } else {
        user_info->set_age(td.age_v2_id);
        CDEBUG_LOG("proxy use age_v2_id = [%u]", td.age_v2_id);
    }
    const wise_dt_attr_info_t& wise_dt_attr_info = upin_ctx->get_wise_dt_attr_info();
    user_info->set_gender(wise_dt_attr_info.gender_id);
    CDEBUG_LOG("set user info end");
}

void PatClient::set_network_info(
        im::remix::QueryContext* q_ctx,
        im::feedpat::interface::NetworkInfo* network_info) {
    CDEBUG_LOG("set network info start");
    if (q_ctx == NULL || network_info == NULL) {
        CFATAL_LOG("q_ctx or network_info is null");
        return;
    }
    ThreadData& td = TD(q_ctx);
    network_info->set_ip(td.aspreq_data.user_ip_str);
    if (td.aspreq_data.user_ip == 0) { 
        network_info->set_ip(td.aspreq_data.user_ipv6_str);
        CDEBUG_LOG("set pat_request asp_request.user_ipv6:[%s]", 
                network_info->ip().c_str());
    }
    network_info->set_province_id(td.aspreq_data.region_idx[0]);
    network_info->set_city_id(td.aspreq_data.region_idx[1]);
    network_info->set_net_work_type(td.aspreq_data.nettype);
    if (td.aspreq_data.operator_type[0] != '\0') {
        uint32_t operator_type = 0;
        if (0 == convert_to_uint32(td.aspreq_data.operator_type, &operator_type)) {
            network_info->set_operator_type(operator_type);
        }
    }
    CDEBUG_LOG("set network info end");
}

void PatClient::set_ad_filter(
    im::remix::QueryContext* q_ctx,
    im::feedpat::interface::FeedpatRequest* pat_request) {
    CDEBUG_LOG("set ad filter start");
    if (q_ctx == NULL || pat_request == NULL) {
        CFATAL_LOG("q_ctx or pat_request is null");
        return;
    }
    pa::dsp::interface::AdFilter* ad_filter = TD(q_ctx).ad_filter;
    if (ad_filter == NULL) {
        CWARNING_LOG("ad_filter is null");
        return;
    }

    add_ad_filter(q_ctx);
    add_shown_adinfo(q_ctx);
    CDEBUG_LOG("ad_filter:%s", ad_filter->DebugString().c_str());
    std::string ad_filter_buffer;
    ad_filter->SerializeToString(&ad_filter_buffer);
    pat_request->set_ad_filter(ad_filter_buffer);
    CDEBUG_LOG("set ad filter end");
}

void PatClient::add_ad_filter(
    im::remix::QueryContext* q_ctx) {
    // 下发数据，闪投有自己的策略做展现控制
    // 下发所有用户点了不喜欢的idea_id，包括闪投和FeedBs的
    if (q_ctx == NULL) {
        CFATAL_LOG("q_ctx is null");
        return;
    }
    const aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    pa::dsp::interface::AdFilter* ad_filter = TD(q_ctx).ad_filter;
    if (ad_filter == NULL) {
        CWARNING_LOG("ad_filter is null");
        return;
    }
    if (ad_filter->has_user_dislike_filter()) {
        CDEBUG_LOG("already set dislike filter ad");
        return;
    }
    ReqProcessQueryCtx* req_process_q_ctx =
        dynamic_cast<ReqProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, ReqProcessModule));
    if (req_process_q_ctx && !aspreq_data.user_dislike_ad.empty()) {
        bsl::ResourcePool* p_resource_pool = req_process_q_ctx->get_p_resource_pool();
        try {
            bsl::var::GBKJsonDeserializer jd(*p_resource_pool);
            bsl::var::IVar& ivar = jd.deserialize(aspreq_data.user_dislike_ad.c_str());
            if (ivar.is_null() || ivar["ad"].is_null()) {
                CWARNING_LOG("process user_dislike_ad json[%s] fail for null json or null ad",
                        aspreq_data.user_dislike_ad.c_str());
            } else {
                bsl::var::IVar& ad_ivar = ivar["ad"];
                for (uint32_t ad_index = 0; ad_index < ad_ivar.size(); ++ad_index) {
                    bsl::var::IVar& ad = ad_ivar[ad_index];
                    if (ad["idid"].is_null() || ad["uid"].is_null()) {
                        CDEBUG_LOG("No idid or uid found in json[%s]", aspreq_data.user_dislike_ad.c_str());
                        continue;
                    }
                    pa::dsp::interface::AdFilter_UserDislikeFilter* user_dislike_filter
                        = ad_filter->mutable_user_dislike_filter();
                    pa::dsp::interface::AdFilter_UserDislikeFilter_UserDislikeData* data
                        = user_dislike_filter->add_user_dislike_list();
                    data->set_idea_id(ad["idid"].to_uint64());
                    data->set_user_id(ad["uid"].to_uint64());
                    CDEBUG_LOG("send user dislike idea %llu, user %llu",
                        (unsigned long long)data->idea_id(), (unsigned long long)data->user_id());
                }
            }
        }  catch (const bsl::Exception& cre) {
            CWARNING_LOG("except:%s", cre.what());
            CWARNING_LOG("except:%s", cre.stack());
        } catch (...) {
            CWARNING_LOG("process user_dislike_ad json[%s] fail for sth except happened",
                aspreq_data.user_dislike_ad.c_str());
        }
    }
}

void PatClient::add_shown_adinfo(
    im::remix::QueryContext* q_ctx) {
    if (q_ctx == NULL) {
        CFATAL_LOG("q_ctx is null");
        return;
    }
    pa::dsp::interface::AdFilter* ad_filter = TD(q_ctx).ad_filter;
    if (ad_filter == NULL) {
        CWARNING_LOG("ad_filter is null");
        return;
    }
    if (ad_filter->has_shown_ad_filter()) {
        CDEBUG_LOG("already has shown filter ad");
        return;
    }
    pa::dsp::interface::AdFilter_ShownAdFilter* shown_ad_filter
        = ad_filter->mutable_shown_ad_filter();
    ReqProcessQueryCtx* req_q_ctx =
        dynamic_cast<ReqProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, ReqProcessModule));
    if (req_q_ctx == NULL) {
        CFATAL_LOG("req_q_ctx is null");
        return;
    }
    std::vector<ShownAdInfo>& asp_list = req_q_ctx->get_shown_adinfo_list();
    for (std::vector<ShownAdInfo>::iterator it = asp_list.begin();
                it != asp_list.end(); it++) {
        pa::dsp::interface::AdFilter_ShownAdFilter_ShownAd* ad
            = shown_ad_filter->add_aspreq_showninfo_list();
        set_shown_adinfo(ad, *it);
    }

    if (TD(q_ctx).is_uc_freq_succ) {
        UserCenterProcessQueryCtx* uc_ctx =
            dynamic_cast<UserCenterProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, UserCenterProcessModule));
        if (uc_ctx == NULL) {
            CFATAL_LOG("upin_q_ctx or uc_ctx is null");
            return;
        }
        std::vector<ShownAdInfo>& upin_list = uc_ctx->get_shown_adinfo_list();
        for (std::vector<ShownAdInfo>::iterator it = upin_list.begin();
                    it != upin_list.end(); it++) {
            pa::dsp::interface::AdFilter_ShownAdFilter_ShownAd* ad
                = shown_ad_filter->add_upin_asplog_list();
            set_shown_adinfo(ad, *it);
        }
    }
}

void PatClient::set_shown_adinfo(
    pa::dsp::interface::AdFilter_ShownAdFilter_ShownAd* ad, ShownAdInfo& adinfo) {
    if (ad == NULL) {
        return;
    }
    if (adinfo.user_id != 0) {
        ad->set_user_id(adinfo.user_id);
    }
    if (adinfo.plan_id != 0) {
        ad->set_plan_id(adinfo.plan_id);
    }
    if (adinfo.winfo_id != 0) {
        ad->set_winfo_id(adinfo.winfo_id);
    }
    if (adinfo.idea_id != 0) {
        ad->set_idea_id(adinfo.idea_id);
    }
    for (size_t i = 0; i < adinfo.product_list.size(); i++) {
        ad->add_product_id(adinfo.product_list[i]);
    }
    if (adinfo.time != 0) {
        ad->set_time(adinfo.time);
    }
    if (g_switches_on(enable_pat_clk_product)) {
        ad->set_is_click(adinfo.is_click);
        CDEBUG_LOG("feedpat pat_client add shown_adinfo: user[%lu], winfo[%lu], idea[%lu],\
            product_list[%lu], time[%u], is_click[%d], plan[%lu]", adinfo.user_id, adinfo.winfo_id,
            adinfo.idea_id, adinfo.product_list.size(), adinfo.time, adinfo.is_click, adinfo.plan_id);
    }
    CDEBUG_LOG("feedpat add shown_adinfo: user[%lu], plan[%lu], winfo[%lu], idea[%lu],\
        product_list[%lu], time[%u]", adinfo.user_id, adinfo.plan_id, adinfo.winfo_id,
        adinfo.idea_id, adinfo.product_list.size(), adinfo.time);
}

im::remix::remix_ret_t PatClient::make_pat_request(
            im::feedpat::interface::FeedpatRequest* pat_request, im::remix::QueryContext *q_ctx) {

    CDEBUG_LOG("make pat request start");
    CHECK_FATAL_RETURN_REMIX(pat_request != NULL);
    CHECK_FATAL_RETURN_REMIX(q_ctx != NULL);
    im::feedpat::interface::DeviceInfo* device_info = pat_request->mutable_device_info();
    im::feedpat::interface::UserInfo* user_info = pat_request->mutable_user_info();
    im::feedpat::interface::NetworkInfo* network_info = pat_request->mutable_network_info();
    im::feedpat::interface::ContentInfo* content_info = pat_request->mutable_content_info();
    CHECK_FATAL_RETURN_REMIX(device_info != NULL);
    CHECK_FATAL_RETURN_REMIX(user_info != NULL);
    CHECK_FATAL_RETURN_REMIX(network_info != NULL);
    CHECK_FATAL_RETURN_REMIX(content_info != NULL);

    UpinProcessQueryCtx* upin_ctx = 
        dynamic_cast<UpinProcessQueryCtx*>(
            GET_MODULE_CONTEXT(q_ctx, UpinProcessModule));
    UserCenterProcessQueryCtx* uc_ctx = 
        dynamic_cast<UserCenterProcessQueryCtx*>(
        GET_MODULE_CONTEXT(q_ctx, UserCenterProcessModule));
    
            GET_MODULE_CONTEXT(q_ctx, KaiwuProcessModule);
    UasProcessQueryCtx* uas_ctx =
        dynamic_cast<UasProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, UasProcessModule));
    IntentServiceProcessQueryCtx* intent_ctx = dynamic_cast<IntentServiceProcessQueryCtx*>
        (GET_MODULE_CONTEXT(q_ctx, IntentServiceProcessModule));
    KaiwuProcessQueryCtx* kaiwu_ctx = dynamic_cast<KaiwuProcessQueryCtx*>(
            GET_MODULE_CONTEXT(q_ctx, KaiwuProcessModule));

    PaPreProcessQueryCtx* pa_ctx = dynamic_cast<PaPreProcessQueryCtx*>
        (GET_MODULE_CONTEXT(q_ctx, PaPreProcessModule));
    if (pa_ctx == nullptr) {
        CFATAL_LOG("pa_ctx is null");
        return im::remix::REMIX_ERROR;
    }
    CHECK_FATAL_RETURN_REMIX(intent_ctx != NULL);
    CHECK_FATAL_RETURN_REMIX(upin_ctx != NULL);
    CHECK_FATAL_RETURN_REMIX(uc_ctx != NULL);
    CHECK_FATAL_RETURN_REMIX(uas_ctx != NULL);
    CHECK_FATAL_RETURN_REMIX(kaiwu_ctx != NULL);
    CHECK_FATAL_RETURN_REMIX(pa_ctx != NULL);

    ThreadData& td = TD(q_ctx);
    const aspreq_data_t& aspreq = td.aspreq_data;
   
    //common info
    std::string* mutable_search_id = pat_request->mutable_search_id();
    unsigned long long search_id = aspreq.qid_64;
    base::string_printf(mutable_search_id, "%016llx", search_id);
    pat_request->set_request_type(im::feedpat::interface::ProductFreFetch);
    for (int i = 0; i < td.aspreq_data.src_num; i++) {
        pat_request->add_request_src(td.aspreq_data.src_id[i]); // src list
    }
    
    if (g_switches_on(send_epvq_to_dpa)) {
        //传递上游afd计算的曝光率模型q值给feedproxy
        pat_request->set_epvq(td.aspreq_data.epvq);
        CDEBUG_LOG("pat_req epvq is:[%.6f]", td.aspreq_data.epvq);
        pat_request->set_epvq_level(td.aspreq_data.epvq_level);
        CDEBUG_LOG("pat_req epvq_level is:[%d]", td.aspreq_data.epvq_level);
    }
    
    set_device_info(q_ctx, device_info);
    set_user_info(q_ctx, upin_ctx, user_info);
    set_network_info(q_ctx, network_info);

    CDEBUG_LOG("uas info start");
    // 设置uas_info
    if (uas_ctx->get_uas_res() != NULL && uas_ctx->is_uas_valid()) {
        baidu::uas::service::UasResponse* uas_info = pat_request->mutable_uas_info();
        (*uas_info) = *(uas_ctx->get_uas_res());
    }
    CDEBUG_LOG("uas info end");

    CDEBUG_LOG("dmp info start");
    // 设置dmp_info
    if (td._is_req_intent) {
        CDEBUG_LOG("intent dmp info start");
        if (intent_ctx->_intent_dmp_info != NULL) {
            CDEBUG_LOG("intent dmp info not null");
            im::goldengate::intent::DMPResponse* intent_dmp_info = pat_request->mutable_dmp_info();
            if (g_switches_on(clear_unused_field)) {
                intent_ctx->_intent_dmp_info->clear_user_location();
                intent_ctx->_intent_dmp_info->clear_user_app();
                intent_ctx->_intent_dmp_info->clear_user_business_tag();
                CDEBUG_LOG("clear intentservice response[%s]", intent_ctx->_intent_dmp_info->ShortDebugString().c_str());
            } 
            (*intent_dmp_info) = *(intent_ctx->_intent_dmp_info);
        }
        CDEBUG_LOG("intent dmp info end");
    } 
    CDEBUG_LOG("dmp info end");

    // 设置金门精选推词KT
    set_kt_keywords(q_ctx, pat_request);
    // 设置rt， it
    set_trans_data(q_ctx, pat_request);

    // 设置用户侧pdsq
    for (auto idx = 0; idx < pa_ctx->pdsq_user_vector.size(); ++idx) {
        pat_request->add_pdsq_user_vector(pa_ctx->pdsq_user_vector[idx]);
    }
    // 频控过滤
    set_ad_filter(q_ctx, pat_request);
    CDEBUG_LOG("make pat request end");
    return im::remix::REMIX_GO_ON;
}

void PatClient::set_kt_keywords(
        im::remix::QueryContext* q_ctx,
        im::feedpat::interface::FeedpatRequest* pat_request) {
    CDEBUG_LOG("start set kt keywords");
    if (pat_request == NULL || q_ctx == NULL) {
        CFATAL_LOG("pat request[%p] or q_ctx[%p] is NULL",
                pat_request, q_ctx);
        return;
    }

    uint64_t sign;
    uint32_t sign1;
    uint32_t sign2;
    ThreadData& td = TD(q_ctx);
    const aspreq_data_t& aspreq = td.aspreq_data;
    uint32_t kt_feas_truncate_num = PD()->feedpat_conf->kt_feature_limit();
    if (kt_feas_truncate_num == 0) {
        CWARNING_LOG("kt fea truncate num is zero");
        return;
    }

    base::FlatSet<uint64_t> kt_dedup_set;
    kt_dedup_set.init(kt_feas_truncate_num);

    // query
    im::feedpat::interface::Feature* fea = pat_request->add_word_feature_list();
    if (!fea) {
        CFATAL_LOG("fea is null");
        return;
    }
    fea->set_content(aspreq.original_query);
    creat_sign_fs64(
        const_cast<char*>(aspreq.original_query), fea->content().size(), &sign1, &sign2);
    sign = ((static_cast<uint64_t>(sign1)) << 32) + sign2;
    fea->set_sign(sign);
    fea->set_kt_type(im::feedpat::interface::GOLDENGATE_KEYWORD);
    kt_dedup_set.insert(sign);

    CDEBUG_LOG("start kt search keywords");
    if (g_switches_on(enable_kt_search_keywords)) {
        std::vector<IntentInfoAs>::const_iterator it = td.search_keyword_list.begin();
        for (; it != td.search_keyword_list.end(); it++) {
            if (kt_dedup_set.size() >= kt_feas_truncate_num) {
                CDEBUG_LOG("kt feas truncate by [%llu]",
                        kt_dedup_set.size());
                break;
            }
            if (it->query_sign == 0 || kt_dedup_set.seek(it->query_sign)) {
                CDEBUG_LOG("keyword[%llu] duplicated", it->query_sign);
                continue;
            }
            im::feedpat::interface::Feature* fea = pat_request->add_word_feature_list();
            if (fea == NULL) {
                CFATAL_LOG("fea is null");
                return;
            }
            kt_dedup_set.insert(it->query_sign);
            fea->set_kt_type(im::feedpat::interface::GOLDENGATE_KEYWORD);
            fea->set_content(it->query.c_str());
            fea->set_sign(it->query_sign);
            CDEBUG_LOG("set multi query %s sign %llu", fea->content().c_str(),
                static_cast<unsigned long long>(fea->sign()));
        }
    }
    CDEBUG_LOG("end search kt keywords");
    return;
}

#define SET_ATTR_IF_EXISTS(A, B, attr)                      \
   do {                                                     \
        if (A.has_##attr()) {                               \
            B->set_##attr(A.attr());                        \
        }                                                   \
   } while (0)

void PatClient::set_trans_data(
            im::remix::QueryContext* q_ctx,
            im::feedpat::interface::FeedpatRequest* pat_request) {
    CDEBUG_LOG("start set pat trans data"); 
    PaPreProcessQueryCtx* pa_ctx = 
        dynamic_cast<PaPreProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, PaPreProcessModule));
    if (pa_ctx == NULL) {
        CWARNING_LOG("pa preprocess ctx is NULL");
        return;
    }

    im::feedpat::interface::AsTransData trans_data;
    uint32_t rt_feature_limit = PD()->feedpat_conf->rt_feature_limit();
    // 有商品行为的人群tag及其商品行为相关数据
    const auto& struct_rt_map = pa_ctx->rt_feas_map;
    const auto& crowd_tag_time_weight_map = 
        pa_ctx->crowd_tag_time_weight_map;
    std::unordered_set<uint64_t> dedup_rt_fea;

    for (auto ite = crowd_tag_time_weight_map.begin(); 
            ite != crowd_tag_time_weight_map.end(); ++ite) {
        if (trans_data.rt_feature_list_size() >= rt_feature_limit) {
            CDEBUG_LOG("rt feature size exceed limit [%u]", rt_feature_limit);
            break;
        }
        // id and sign 填充的是相同的值
        uint64_t crowd_tag_id = ite->first;
        auto& time_weight_pair = ite->second;
        CDEBUG_LOG("try proceess rt tag[%llu]", crowd_tag_id);
        
        auto struct_rt_ite = struct_rt_map.find(crowd_tag_id);
        if (struct_rt_ite != struct_rt_map.end()) {
            auto* rt_fea = trans_data.add_rt_feature_list();
            CHECK_WARNING_CONTINUE(rt_fea);
            if (dedup_rt_fea.find(crowd_tag_id) != dedup_rt_fea.end()) {
                CDEBUG_LOG("rt[%llu] already add", crowd_tag_id);
                continue;
            }

            rt_fea->set_sign(crowd_tag_id);
            rt_fea->set_timestamp(time_weight_pair.first);
            rt_fea->set_weight(time_weight_pair.second);
            dedup_rt_fea.insert(crowd_tag_id);
            CDEBUG_LOG("add struct rt[%llu] time[%lu] weight[%u]",
                    rt_fea->sign(), rt_fea->timestamp(), rt_fea->weight());

            // fill good info
            auto* openid_property = struct_rt_ite->second;
            if (openid_property->has_has_good() && openid_property->has_good()) {
                for (const auto& src : openid_property->pa_property_list()) {
                    CDEBUG_LOG("pa property list src: %s", src.ShortDebugString().c_str());

                    auto* dest = rt_fea->add_rt_feas();
                    CHECK_WARNING_CONTINUE(dest);

                    SET_ATTR_IF_EXISTS(src, dest, trade_id);
                    SET_ATTR_IF_EXISTS(src, dest, timestamp);
                    SET_ATTR_IF_EXISTS(src, dest, good_id);
                    SET_ATTR_IF_EXISTS(src, dest, brand_id);
                    SET_ATTR_IF_EXISTS(src, dest, city_id);
                    SET_ATTR_IF_EXISTS(src, dest, region_id);
                    SET_ATTR_IF_EXISTS(src, dest, category_id);
                    SET_ATTR_IF_EXISTS(src, dest, user_class);
                    SET_ATTR_IF_EXISTS(src, dest, bhv_type);
                    SET_ATTR_IF_EXISTS(src, dest, good_weight);
                    SET_ATTR_IF_EXISTS(src, dest, price);
                    SET_ATTR_IF_EXISTS(src, dest, depart_id);
                    SET_ATTR_IF_EXISTS(src, dest, dest_id);

                    if (src.has_good_id()) {
                        CDEBUG_LOG("has goodid[%llu]", src.good_id());
                        auto iter = pa_ctx->goodid_tagids_map.find(src.good_id());
                        if (iter != pa_ctx->goodid_tagids_map.end()) {
                            CDEBUG_LOG("already has goodid key, insert goodid[%lu] crowd_tag_id[%lu]", 
                                    src.good_id(), crowd_tag_id);
                            auto& tagid_list = iter->second;
                            tagid_list.insert(crowd_tag_id);
                        } else {
                            pa_ctx->goodid_tagids_map[src.good_id()] = { crowd_tag_id };
                        }
                        CDEBUG_LOG("insert goodid[%lu] crowd_tag_id[%lu]", src.good_id(), crowd_tag_id);
                    }
                }
            }
        } else {
            CDEBUG_LOG("tag has no good info: %llu", crowd_tag_id);
        }
    } // end for crowd_tag_time

    set_exrt_to_pat(q_ctx, &trans_data, rt_feature_limit);

    IntentServiceProcessQueryCtx* intent_ctx = dynamic_cast<IntentServiceProcessQueryCtx*>
        (GET_MODULE_CONTEXT(q_ctx, IntentServiceProcessModule));
    UpinProcessQueryCtx* upin_ctx =
        dynamic_cast<UpinProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, UpinProcessModule));
    if (intent_ctx == NULL) {
        CWARNING_LOG("intent_ctx is NULL");
        return;
    }
    if (upin_ctx == NULL) {
        CWARNING_LOG("upin_ctx is NULL");
        return;
    }

    // 填充rt特征
    const auto& looklike_crowds = intent_ctx->_looklike_crowds;
    for (auto &looklike_crowd : looklike_crowds) {
        if (trans_data.rt_feature_list_size() >= rt_feature_limit) {
            CDEBUG_LOG("rt feature size exceed limit [%u]", rt_feature_limit);
            break;
        }
        if (dedup_rt_fea.find(looklike_crowd.tag_id()) != dedup_rt_fea.end()) {
            CDEBUG_LOG("rt[%llu] already add", looklike_crowd.tag_id());
            continue;
        }
        auto* rt_fea = trans_data.add_rt_feature_list();
        CHECK_WARNING_CONTINUE(rt_fea);

        rt_fea->set_sign(looklike_crowd.tag_id());
        rt_fea->set_weight(looklike_crowd.weight());
        dedup_rt_fea.insert(looklike_crowd.tag_id());
        CDEBUG_LOG("add rt[%llu] weight[%u]",
                rt_fea->sign(), rt_fea->weight());
    }

    // 填充it特征
    uint32_t it_feature_limit = PD()->feedpat_conf->it_feature_limit();
    std::unordered_set<uint64_t> dedup_it_fea;
    const std::vector<haokan_interest_t>& feed_interest_vec = upin_ctx->get_feed_interest_feature();
    for (const auto& feed_interest : feed_interest_vec) {
        if (dedup_it_fea.size() >= it_feature_limit) {
            break;
        }
        if (dedup_it_fea.find(feed_interest.id) != dedup_it_fea.end()) {
            CDEBUG_LOG("it[%llu] already add", feed_interest.id);
            continue;
        }
        auto* it_fea = trans_data.add_it_feature_list();
        CHECK_WARNING_CONTINUE(it_fea);

        it_fea->set_sign(feed_interest.id);
        it_fea->set_weight(feed_interest.weight);
        dedup_it_fea.insert(feed_interest.id);
        CDEBUG_LOG("add feed_interest[%llu] weight[%u]",
                it_fea->sign(), it_fea->weight());
    }
    const auto& wise_dt_interest_info = upin_ctx->get_wise_dt_attr_info().dt_interest_vector;
    for (const auto& wise_dt_interest : wise_dt_interest_info) {
        if (dedup_it_fea.size() >= it_feature_limit) {
            break;
        }
        if (dedup_it_fea.find(wise_dt_interest.id) != dedup_it_fea.end()) {
            CDEBUG_LOG("it[%llu] already add", wise_dt_interest.id);
            continue;
        }
        auto* it_fea = trans_data.add_it_feature_list();
        CHECK_WARNING_CONTINUE(it_fea);

        it_fea->set_sign(wise_dt_interest.id);
        it_fea->set_weight(wise_dt_interest.weight);
        dedup_it_fea.insert(wise_dt_interest.id);
        CDEBUG_LOG("add wise_dt_interest[%llu] weight[%u]",
                it_fea->sign(), it_fea->weight());
    }

    // 点击unit
    if (g_switches_on(enable_pat_clk_unit)) {
        ThreadData& td = TD(q_ctx);
        for (std::set<std::string>::iterator it = td.clk_unitid_set.begin(); it != td.clk_unitid_set.end(); it++) {
            trans_data.add_clk_unit_list((*it).c_str());
            CDEBUG_LOG("realtime clk_unitid[%s] from usercenter in pat_client feedpat", (*it).c_str());
        }    
    }
    std::string trans_data_bytes = "";
    if (trans_data.SerializeToString(&trans_data_bytes)) {
        pat_request->set_as_trans_data(trans_data_bytes);
    } else {
        CWARNING_LOG("failed to serialize trans data");
    }

    CDEBUG_LOG("pat trans data: %s", trans_data.ShortDebugString().c_str());
    return;
}

#undef SET_ATTR_IF_EXISTS

void PatClient::set_exrt_to_pat(im::remix::QueryContext* q_ctx,
        im::feedpat::interface::AsTransData* trans_data, uint32_t rt_feature_limit) {
    if (q_ctx == NULL || trans_data == NULL) {
        CWARNING_LOG("q_ctx[%p] or trans_data[%p]is null", q_ctx, trans_data);
        return;
    }
    PaBdrpProcessQueryCtx* pa_bdrp_ctx = 
        dynamic_cast<PaBdrpProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, PaBdrpProcessModule));
    if (pa_bdrp_ctx == NULL) {
        CWARNING_LOG("pa bdrp ctx is NULL");
        return;
    }
    const ExrtResponse& exrt_resp = pa_bdrp_ctx->ex_rt.get_exrt_resp();
    uint32_t timestamp = get_timestamp();
    
    // parse 1688 request
    do {
        if (trans_data->rt_feature_list_size() >= rt_feature_limit) {
            CDEBUG_LOG("rt feature size exceed limit [%u]", rt_feature_limit);
            break;
        }
        if (exrt_resp.bdrp_1688_status != PA_BDRP_SUCC) {
            break;
        }
        const feed::Tag1688Resp& info = exrt_resp.bdrp_1688_tags;
        if (info.tag_list_size() > 0) {
            auto* rt_fea = trans_data->add_rt_feature_list();
            rt_fea->set_sign(PD()->pa_ex_rt_conf->virtual_crowd_of_1688());
            rt_fea->set_timestamp(timestamp);
            rt_fea->set_weight(PD()->pa_ex_rt_conf->virutal_crowd_of_1688_weight());
            CDEBUG_LOG("add 1688 rt feature[%llu] time[%lu] weight[%u]", rt_fea->sign(), rt_fea->timestamp(), rt_fea->weight());

            uint32_t tag_limit = PD()->pa_ex_rt_conf->cust_conf(pa::dsp::interface::EXRT_CUST_1688).fea_truncate_num();
            uint32_t count = 0;
            for (size_t idx = 0; idx < info.tag_list_size(); idx++) {
                const auto& fea = info.tag_list(idx);
                auto* dest = rt_fea->add_rt_feas();
                dest->set_good_id(fea.tag());
                dest->set_tag_type(pa::pdr::interface::RT_TAG_EXRT_ALI1688);
                dest->set_good_weight(fea.score());
                if (++count >= tag_limit) {
                    break;
                }
            }
            CDEBUG_LOG("insert %u goods to rt fea list", count);
        }
    } while(false);
    
    // parse jdm request
    do {
        if (trans_data->rt_feature_list_size() >= rt_feature_limit) {
            CDEBUG_LOG("rt feature size exceed limit [%u]", rt_feature_limit);
            break;
        }
        if (exrt_resp.jdm_status != PA_BDRP_SUCC) {
            break;
        }
        // ExRT新增广告主的开关为ExRtCustConf::is_activate，没有打开的情况下，outerids为空
        const feed::OuteridJDMResp& jdm_resp = exrt_resp.jdm_resp; 
        const std::vector<feed::OuteridJDMResp_OuteridJDM>& jdm_outerids = exrt_resp.jdm_outerids;
        if (jdm_resp.outerid_list_size() > 0 || jdm_outerids.size() > 0) {
            auto* rt_fea = trans_data->add_rt_feature_list();
            if (exrt_resp.jdm_crowd_tag != 0) {
                rt_fea->set_sign(exrt_resp.jdm_crowd_tag);
                CDEBUG_LOG("set jdm pdr exrt crowd tag[%llu].", exrt_resp.jdm_crowd_tag);
            } else {
                rt_fea->set_sign(PD()->pa_ex_rt_conf->virtual_crowd_of_jdm());
            }
            rt_fea->set_timestamp(timestamp);
            rt_fea->set_weight(PD()->pa_ex_rt_conf->virutal_crowd_of_jdm_weight());
            CDEBUG_LOG("add jdm rt feature[%llu] time[%lu] weight[%u]", rt_fea->sign(), rt_fea->timestamp(), rt_fea->weight());

            uint32_t tag_limit = PD()->pa_ex_rt_conf->cust_conf(pa::dsp::interface::EXRT_CUST_JDM).fea_truncate_num();
            uint32_t count = 0;
            auto add_rt_fea = [rt_fea, tag_limit, &count] (const feed::OuteridJDMResp_OuteridJDM& outerid, float ratio) -> int {
                if (count >= tag_limit) {
                    return -1;
                }
                auto *dest = rt_fea->add_rt_feas();
                dest->set_good_id(outerid.outerid());
                dest->set_tag_type(pa::pdr::interface::RT_TAG_EXRT_JDM);
                dest->set_good_weight(outerid.score());
                dest->set_crowd_bid_ratio(ratio);
                CDEBUG_LOG("set crowd_bid_ratio[%f] for pdr request.", ratio);
                count++;
                return 0;
            };
            for (size_t idx = 0; idx < jdm_resp.outerid_list_size(); idx++) {
                if (add_rt_fea(jdm_resp.outerid_list(idx), exrt_resp.jdm_crowd_bid_ratio) != 0) {
                    break;
                }
            }   
            for (const feed::OuteridJDMResp_OuteridJDM& item: jdm_outerids) {
                if (add_rt_fea(item, exrt_resp.jdm_crowd_bid_ratio) != 0) {
                    break;
                }
            }
            CDEBUG_LOG("insert %u goods to rt fea list", count);
        }
    } while (false);

    // parse rta request
    int rta_cust_num = pa_bdrp_ctx->ex_rt.get_exrt_cust_num() - EXRT_CUST_NUM;
    for (int idx = 0; idx < rta_cust_num; ++idx) {
        if (trans_data->rt_feature_list_size() >= rt_feature_limit) {
            CDEBUG_LOG("rt feature size exceed limit [%u]", rt_feature_limit);
            break;
        }
        if (idx >= exrt_resp.rta_resp_vec.size()) {
            CFATAL_LOG("error rta_cust[%d] while rta_resp_vec size[%u]", idx, exrt_resp.rta_resp_vec.size());
            break;
        }
        const auto& rta_pair = exrt_resp.rta_resp_vec[idx];
        if (rta_pair.second != PA_BDRP_SUCC) {
            continue;
        }
        const auto& rta_resp = rta_pair.first;
        if (rta_resp.rta_outerids.size() == 0) {
            continue;
        }

        auto* rt_fea = trans_data->add_rt_feature_list();
        rt_fea->set_sign(PD()->pa_ex_rt_conf->cust_conf(idx + EXRT_CUST_NUM).virtual_crowd_id());
        rt_fea->set_timestamp(timestamp);
        rt_fea->set_weight(PD()->pa_ex_rt_conf->cust_conf(idx + EXRT_CUST_NUM).virutal_crowd_weight());
        CDEBUG_LOG("cust[%u] add rta rt feature[%llu] time[%lu] weight[%u]",
            idx + EXRT_CUST_NUM, rt_fea->sign(), rt_fea->timestamp(), rt_fea->weight());

        uint32_t tag_limit = PD()->pa_ex_rt_conf->cust_conf(idx + EXRT_CUST_NUM).fea_truncate_num();
        uint32_t count = 0;
        for (const auto& outerid : rta_resp.rta_outerids) {
            auto *dest = rt_fea->add_rt_feas();
            dest->set_good_id(outerid.outerid);
            dest->set_tag_type(idx + pa::pdr::interface::RTA_TAG_BASE);
            dest->set_good_weight(outerid.score);
            if (++count >= tag_limit) {
                break;
            }
        }
        CDEBUG_LOG("cust[%u], insert[%u] goods to rt fea list.", idx + EXRT_CUST_NUM, count);
    }
}

im::remix::remix_ret_t PatClient::prepare_request(
            im::remix::Environment *env,
            im::remix::QueryContext *q_ctx,
            im::remix::PbrpcModQueryContext* curr_ctx,
            const std::string& request_message_name,
            const std::string& response_message_name) {
    CDEBUG_LOG("prepare pat request start");
    CHECK_FATAL_RETURN_REMIX(env != NULL);
    CHECK_FATAL_RETURN_REMIX(q_ctx != NULL);
    CHECK_FATAL_RETURN_REMIX(curr_ctx != NULL);
    CHECK_FATAL_RETURN_REMIX(curr_ctx->_rpc_channel != NULL);
    PatClientCtx* pat_ctx = get_self_context();
    CHECK_FATAL_RETURN_REMIX(pat_ctx != NULL);
    CDEBUG_LOG("pat partition count is %d", pat_ctx->shard_num);
    control_header::ovlexp_t * ovlexp_info = TD(q_ctx).ovlexp_info;
    size_t actual_size = 0;
    if (ovlexp_info != NULL){
        actual_size = ovlexp_info->save(TD(q_ctx).feedproxy_ovlexp_buff, sizeof(TD(q_ctx).feedproxy_ovlexp_buff));
    }
    //填充请求
    PatProcessQueryCtx* pat_process_ctx = dynamic_cast<PatProcessQueryCtx*>(curr_ctx);
    im::feedpat::interface::FeedpatRequest* pat_request = nullptr;
    if (FLAGS_besas_enable_main_sf) {
        if (pat_process_ctx->_pat_request == nullptr) {
            pat_request = new (std::nothrow) im::feedpat::interface::FeedpatRequest();
            pat_process_ctx->_pat_request = pat_request;
        } else {
            pat_request = pat_process_ctx->_pat_request;
        }
    } else {
        pat_request = dynamic_cast<im::feedpat::interface::FeedpatRequest*>(
                        q_ctx->alloc_message(request_message_name.c_str()));
    }

    if(pat_request == NULL) {
        CFATAL_LOG("pat_request is null, alloc pat_request failed.");
        return im::remix::REMIX_ERROR;
    }
    
    if (make_pat_request(pat_request, q_ctx) != im::remix::REMIX_GO_ON) {
        CWARNING_LOG("make pat request error, request=[%s]", pat_request->DebugString().c_str());
        return im::remix::REMIX_ERROR; 
    }

    for (int part_idx = 0; part_idx < pat_ctx->shard_num; ++part_idx) {
        im::rpc::GSTRpcController* cntl = nullptr;
        if (FLAGS_besas_enable_main_sf) {
            cntl = new (std::nothrow) im::rpc::GSTRpcController();
            pat_process_ctx->_pat_cntl[part_idx] = cntl;
        } else {
            cntl = q_ctx->alloc_rpc_controller();
        }
        if (cntl == NULL) {
            CFATAL_LOG("cntl is null, alloc rpc controller failed");
            continue;
        }
        if (ovlexp_info != NULL){
            cntl->set_ovlexp_binary((void*)(TD(q_ctx).feedproxy_ovlexp_buff), actual_size);
        }
        cntl->set_partition(part_idx);
        cntl->set_qid(TD(q_ctx).aspreq_data.qid_64);
        if (add_request(q_ctx, cntl, pat_request, curr_ctx, response_message_name, part_idx)) {
            pat_ctx->pat_send_status |= ((1 << part_idx));
            pat_ctx->talks[part_idx].is_use = true;
            CDEBUG_LOG("shard[%d] add request succ", part_idx);
        }
    }
    CDEBUG_LOG("prepare pat request end");
    return im::remix::REMIX_GO_ON;
}

im::remix::remix_ret_t PatClient::handle_response(
            im::remix::Environment *env,
            im::remix::QueryContext *q_ctx,
            im::remix::PbrpcModQueryContext* curr_ctx) {
    CDEBUG_LOG("handle pat response start");
    im::mri::Timer mri_timer;
    mri_timer.begin();

    CHECK_WARNING_RETURN_REMIX(env != NULL);
    CHECK_WARNING_RETURN_REMIX(q_ctx != NULL);
    PatClientCtx* pat_ctx = get_self_context(); 
    CHECK_FATAL_RETURN_REMIX(curr_ctx != NULL);
    CHECK_FATAL_RETURN_REMIX(pat_ctx != NULL);
    CHECK_FATAL_RETURN_REMIX(curr_ctx->_rpc_channel != NULL);
    
    ThreadData& td = TD(q_ctx); 
    uint32_t src_id = TD(q_ctx).aspreq_data.src_id[0];
    
    //后处理
    size_t send_idx = 0;
    size_t response_count = curr_ctx->get_message_count();
    for (int idx = 0; idx < pat_ctx->shard_num; ++idx) {
        if (!pat_ctx->talks[idx].is_use) {
            CDEBUG_LOG("pat idx[%d] not in use", idx);
            pat_ctx->pat_recv_status &= (~(1 << idx));
            continue;
        }

        ::google::protobuf::RpcController* rpc_cntl = NULL;
        im::feedpat::interface::FeedpatResponse* response =  dynamic_cast<im::feedpat::interface::FeedpatResponse*>(
                get_response(idx, &rpc_cntl, curr_ctx));
        im::rpc::GSTRpcController* cntl = dynamic_cast<im::rpc::GSTRpcController*>(rpc_cntl);
        if (response == NULL || cntl == NULL) {
            CDEBUG_LOG("feedpat_response or cntl is null src[%u], shard_index[%u]", 
                    src_id, idx);
            //记录失败分库
            pat_ctx->pat_recv_status &= (~(1 << idx));
            continue;
        }
        pat_ctx->_pat_ip_list.emplace_back(STR_DEFAULT(cntl->get_downstream_peer_ip(), ""));

        if (cntl->Failed()) {
            CDEBUG_LOG("feedpat response failed, msg[%s] src[%u] shard_idx[%u]",
                        cntl->ErrorText().c_str(), src_id, idx);
            //TODO记录分库失败
            pat_ctx->pat_recv_status &= (~(1 << idx));
            continue;
        }
        if (send_idx > response_count) {
            CWARNING_LOG("send_idx[%zu] max than add message[%zu]", send_idx, response_count);
            pat_ctx->pat_recv_status &= (~(1 << idx));
            continue;
        }
        CDEBUG_LOG("pat shard_index[%d] and pat_response[%s]", idx, response->DebugString().c_str());
        if (parse_pat_response(response) != 0) {
            pat_ctx->pat_recv_status &= (~(1 << idx));
        } else {
            pat_ctx->pat_recv_status |= ((1 << idx));
        }
        ++send_idx;
    }

    mri_timer.end();
    if (FLAGS_feedas_mri_log && g_switches_on(feedas_mri_log)) {
        im::mri::trace_latency(PAT_PARSE, im::mri::LATENCY_US, mri_timer);
    }
    CDEBUG_LOG("end handle pat response.");
    return im::remix::REMIX_GO_ON;
}

int PatClient::parse_pat_response(
        im::feedpat::interface::FeedpatResponse* response) {
    CDEBUG_LOG("start parse pat response");
    CHECK_WARNING_RETURN(response != NULL);
    if (!response->has_status_code()) {
        CDEBUG_LOG("pat do not has status code");
        return -1;
    }
    if (response->status_code() != 0) {
        CDEBUG_LOG("pat status no ok");
        return -1;
    }
    CDEBUG_LOG("pat status ok");
    return 0;
}

im::remix::remix_ret_t PatClient::create_rpc_channel(
        im::remix::Environment *env,
        im::remix::QueryContext *q_ctx,
        im::remix::PbrpcModQueryContext* module_ctx,
        const std::string& service_name) {
    CHECK_WARNING_RETURN_REMIX(env);
    CHECK_WARNING_RETURN_REMIX(q_ctx);

    im::gst::GSTransport* module_transport =
        im::remix::RemixTransport::instance().get_transport(service_name.c_str());
    if (module_transport == NULL){
        CFATAL_LOG("transport is NULL");
        return im::remix::REMIX_ERROR;
    }

    if (FLAGS_besas_enable_main_sf) {
        module_ctx->_rpc_channel = new im::rpc::GSTRpcChannel(module_transport, im::GlobalMempool::instance());
    } else {
        module_ctx->_rpc_channel = new im::rpc::GSTRpcChannel(module_transport, q_ctx->get_mem_pool());
    }

    if (module_ctx->_rpc_channel == NULL) {
        CFATAL_LOG("_rpc_channel[%s] not exist", service_name.c_str());
        return im::remix::REMIX_ERROR;
    }
    PatClientCtx* pat_ctx = get_self_context();
    if (pat_ctx == NULL) {
        CFATAL_LOG("pat_ctx is NULL");
        return im::remix::REMIX_ERROR;
    }
    int create_result = -1;
    char condition[NORMAL_BUFFER_LEN];
    const char* plat_tag = PD()->process_data_conf->pat_platform_tag().c_str();
    const char* ovlexp_route = NULL;
    CDEBUG_LOG("pat set exp route[%s]", PD()->global_params_conf->feedas2pat_ovlexp_route().c_str());
    ovlexp_route = get_exp_route(TD(q_ctx).ovlexp_info, PD()->global_params_conf->feedas2pat_ovlexp_route().c_str());
    if (ovlexp_route != NULL){
        snprintf(condition, sizeof(condition), "%s:%s", plat_tag, ovlexp_route);
        create_result = module_ctx->_rpc_channel->create_channel(condition);
        if (create_result != 0) {
            snprintf(condition, sizeof(condition), "%s:%s", plat_tag, DEFAULT_PLATFORM_NAME);
            create_result = module_ctx->_rpc_channel->create_channel(condition);
        }
    } else {
        snprintf(condition, sizeof(condition), "%s:%s", plat_tag, DEFAULT_PLATFORM_NAME);
        create_result = module_ctx->_rpc_channel->create_channel(condition);
    }
    if (create_result != 0) {
        CFATAL_LOG("gst rpc channel failed to create channel, %s", service_name.c_str());
        return im::remix::REMIX_ERROR;
    }
    if (module_ctx->_rpc_channel->get_handler()->get_partition_count() > MAX_PAT_SHARD_NUM) {
        CFATAL_LOG("pat shard num[%s] max than max size[%d].", 
                module_ctx->_rpc_channel->get_handler()->get_partition_count(),
                MAX_PAT_SHARD_NUM);
        return im::remix::REMIX_ERROR;
    }
    pat_ctx->shard_num = module_ctx->_rpc_channel->get_handler()->get_partition_count();
    CDEBUG_LOG("gst rpc channel create channel succ, %s", service_name.c_str());

    
    if (FLAGS_besas_trochi_framework && g_switches_on(trochi_framework)
            && TD(q_ctx).trochi_index_conf && TD(q_ctx).trochi_index_conf->downstream_param().feedpat_tmo()) {

        uint32_t limit_time = TD(q_ctx).trochi_index_conf->downstream_param().feedpat_tmo();
        im::gst::GSHandler* handler = module_ctx->_rpc_channel->get_handler();
        CHECK_FATAL_RETURN_REMIX(handler != NULL);
        handler->set_read_tmo_ms(limit_time);
        handler->set_hedge_tmo_ms(limit_time);
        CDEBUG_LOG("trochi[%u] set feedpat timeout[%u]", TD(q_ctx).aspreq_data.bes_stra.trochi_index, limit_time);

    } else {

    if (g_switches_on(elastic_framework) && TD(q_ctx).elastic_manager.elastic_id()) {
        uint32_t limit_time = TD(q_ctx).elastic_manager.calc_limit_time(ELASTIC_CONTROL_MODULE::FEEDPAT_MODULE);
        CDEBUG_LOG("elastic[%u] get feedpat timeout[%u]", TD(q_ctx).elastic_manager.elastic_id(), limit_time);

        if (limit_time && g_switches_on(elastic_framework_use_feedpat_timeout)) {
            im::gst::GSHandler* handler = module_ctx->_rpc_channel->get_handler();
            CHECK_FATAL_RETURN_REMIX(handler != NULL);
            handler->set_read_tmo_ms(limit_time);
            if (g_switches_on(fixed_elastic_hedge)) {
                handler->set_hedge_tmo_ms(limit_time);
            }
            CDEBUG_LOG("elastic[%u] set feedpat timeout[%u]", TD(q_ctx).elastic_manager.elastic_id(), limit_time);
        }
    }

    }
    return im::remix::REMIX_GO_ON;
}

PatClientCtx* PatClient::get_self_context(){
    return &_pat_client_ctx;
}

void PatClient::clear() {
    _pat_client_ctx.clear();
}

bool PatClient::should_ignore(im::remix::Environment* env,
        im::remix::QueryContext* q_ctx) {
    if (env == NULL || q_ctx == NULL) {
        CFATAL_LOG("env[%p] or q_ctx[%p] is NULL", env, q_ctx);
        return true;
    }
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq = td.aspreq_data;
    if (g_switches_on(tu_ignore_feedas_module)) {
        if (g_switches_on(pa_flow_control_fix)) {
            if (aspreq.bes_stra.ignore_proxy_module & feed::feedproxy::IGNORE_MODULE_PAMIXER) {
                CDEBUG_LOG("ignore_feedas_module is [%u], ignore feedpat_process_module",
                        aspreq.bes_stra.ignore_feedas_module);
                return true;
            }
            if ((FLAGS_enable_cache_pa && g_switches_on(enable_cache_pa)) || 
                    (FLAGS_enable_cache_pa_common && g_switches_on(enable_cache_pa_common))) {
                if (aspreq.bes_stra.ignore_proxy_module & feed::feedproxy::IGNORE_MODULE_FEEDPAT) {
                    CDEBUG_LOG("ignore_feedas_module is [%u], ignore feedpat_process_module",
                            aspreq.bes_stra.ignore_feedas_module);
                    return true;
                }
            }
        }
    }
    int src_id = TD(q_ctx).aspreq_data.src_id[0];

    if (g_switches_on(elastic_framework) && td.elastic_manager.elastic_id()) {
        if (td.elastic_manager.skip_module(feedas_feed::IGNORE_PA)) {
            CDEBUG_LOG("elastic_ignore_downstream is [%lu], ignore pat module",
                    td.elastic_manager.elastic_ignore_downstream());
            return true;
        }
    }
    if (!g_switches_on(fix_feedpat_prefetch)) {
        if (FLAGS_enable_request_pat && g_switches_on(enable_request_pat)) {
            CDEBUG_LOG("enable pat flag open");
            ProcessData*pd = PD();
            if (pd != NULL) {
                std::string litegoldengate_src_list = pd->global_params_conf->litegoldengate_src_list();
                if (is_src_in_config(litegoldengate_src_list, src_id)) {
                    CDEBUG_LOG("src_id[%d] in new litegoldengate_src_list[%s], request pat", src_id, litegoldengate_src_list.c_str());
                    return false;
                }
            }
            CDEBUG_LOG("src_id[%d] not in litegoldengate_src_list, no request pat", src_id);
            return true;
        }
    } else {
        if (g_switches_on(reject_src_to_pat) && td.not_request_feedpat) {
            CDEBUG_LOG("src_id[%d] is rejected to pat ", src_id);
            return true;  
        }
        if (td.aspreq_data.is_pa_req) {
            return false;
        } 
        CDEBUG_LOG("src_id[%d] not a pa request", src_id);
    }
    return true;
}

int PatClient::expect_run_time(const std::string& service_name){
    uint32_t pat_expect_run_time = PD()->global_params_conf->pat_expect_run_time();
    CDEBUG_LOG("get pat expect_run_time: %u ms", pat_expect_run_time);
    if (pat_expect_run_time > 0) {
        CDEBUG_LOG("return pat expect_run_time[%u] by setting", pat_expect_run_time);
        return pat_expect_run_time;
    } else {
        CDEBUG_LOG("return pat expect_run_time by transport get_read_timeout");
        im::gst::GSTransport* module_transport = im::remix::RemixTransport::instance().get_transport(service_name.c_str());
        if (module_transport == NULL) {
            WRITE_LOG(UL_LOG_FATAL, "failed to get transport, service[%s]", service_name);
            return -1;
        }
        return module_transport->get_read_timeout();
    }
    return 0;
}

im::remix::remix_ret_t PatClient::init_monitor_item(){
    CHECK_FUNC(ubmonitor::pat_process_register_monitor(),
            im::remix::REMIX_ERROR,
            "failed to register monitor for pat_process");
    return im::remix::REMIX_GO_ON;
}
 
 ::google::protobuf::Message* PatClient::get_response(
        size_t idx,
        ::google::protobuf::RpcController** cntl,
        im::remix::PbrpcModQueryContext* curr_ctx) {
    if (curr_ctx == NULL) {
        return NULL;
    }

    return curr_ctx->get_response(idx, cntl);
}

bool PatClient::add_request(im::remix::QueryContext *q_ctx, 
        ::google::protobuf::RpcController* cntl,
        ::google::protobuf::Message* request,
        im::remix::PbrpcModQueryContext* curr_ctx,
        const std::string& response_message_name,
        const int part_idx) {
    if (curr_ctx == NULL) {
        return false;
    }
    ThreadData& td = TD(q_ctx);
    const aspreq_data_t& aspreq = td.aspreq_data;
    im::rpc::GSTRpcController* controller = dynamic_cast<im::rpc::GSTRpcController*>(cntl);
    if (controller == NULL) {
        CWARNING_LOG("get request controller null");
        return false;
    }
    im::gst::GSTController * gst_ctrl = controller->get_transport_controller();
    if (gst_ctrl == NULL) {
        CWARNING_LOG("get gst controller null");
        return false;
    }
    gst_ctrl->set_request_code(aspreq.qid_64);
    if (g_switches_on(enable_balance_key)) {
        int balance_key = static_cast<int>(aspreq.qid_64 >> 33);
        gst_ctrl->set_balance_key(balance_key);
    }
    PatProcessQueryCtx* pat_process_ctx = dynamic_cast<PatProcessQueryCtx*>(curr_ctx);
    im::feedpat::interface::FeedpatResponse* response = nullptr;
    if (FLAGS_besas_enable_main_sf) {
        if (pat_process_ctx->_pat_response[part_idx] == nullptr) {
            response = new (std::nothrow) im::feedpat::interface::FeedpatResponse();
            pat_process_ctx->_pat_response[part_idx] = response;
        } else {
            response = pat_process_ctx->_pat_response[part_idx];
        }
    } else {
        response = q_ctx->alloc_message(response_message_name.c_str());
    }

    if (response == nullptr || request == nullptr) {
        CFATAL_LOG("request or response is null");
        return false;
    }
    
    curr_ctx->add_request(cntl, request, response);
    return true;
}

}
}



/* vim: set expandtab ts=4 sw=4 sts=4 tw=100: */
