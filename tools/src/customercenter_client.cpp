/***************************************************************************
 * 
 * Copyright (c) 2019 Baidu.com, Inc. All Rights Reserved
 * 
 **************************************************************************/
 
 
 
/**
 * @file tools/src/customercenter_client.cpp
 * @author menjunyi(com@baidu.com)
 * @date 2019/07/17 18:22:00
 * @brief 
 *  
 **/

#include "el_common.h"
#include "data_manager_module.h"
#include "feedas_defines.h"
#include "feedas_utils.h"
#include "data_prepare.h"
#include "feedas_ubmonitor.h"
#include "customercenter_client.h"
#include "time.h"
#include "feedas_dict.h"

namespace feed {
namespace feedas {

using baidu::rpc::ovlexp_param_t;
using baidu::rpc::module_param_t;

im::gst::GSTransportManager CustomerCenterClient::_gst_mgr;

int CustomerCenterClient::proc_init(const char* gst_file) {
    CHECK_STAT_FATAL(nullptr != gst_file, -1, "CustomerCenterClient gst_file null");
    CHECK_STAT_FATAL(0 == _gst_mgr.register_transport("CustomerCenter"), -1,
            "CustomerCenterClient register_transport fail");
    CHECK_STAT_FATAL(0 == _gst_mgr.initialize_manager(gst_file), -1,
            "CustomerCenterClient proc_init fail");
    im::gst::GSTransport* gst = _gst_mgr.get_transport("CustomerCenter");
    CHECK_STAT_FATAL(nullptr != gst && 0 == gst->enable(), -1, "enable_transport[CustomerCenter] error");
    _gst_mgr.start_healthy_check();
    _gst_mgr.start_reload_thread();
    return 0;
}

int CustomerCenterClient::proc_finalize() {
    _gst_mgr.finalize();
    return 0;
}

int CustomerCenterClient::init(im::remix::RemixComMempool* mempool){
    CHECK_STAT_FATAL(mempool != NULL, -1, "customercenter mempool is null");
    CDEBUG_LOG("customercenter init start");
    _status = -1;
    im::gst::GSTransport* gst = _gst_mgr.get_transport("CustomerCenter");
    CHECK_STAT_FATAL(gst != NULL, -1, "customercenter get transport fail");
    CHECK_STAT_FATAL(gst->enable() == 0, -1, "customercenter enable transport fail");
    _channel = new(std::nothrow) im::rpc::GSTRpcChannel(gst, im::GlobalMempool::instance());
    _controller = new(std::nothrow)  im::rpc::GSTRpcController;
    CHECK_STAT_FATAL(_channel != NULL && _controller != NULL, -1, "customercenter channel failed");
    _request = new(std::nothrow) feed::customercenter::CustomerCenterRequest;
    _response = new(std::nothrow) feed::customercenter::CustomerCenterResponse;
    CHECK_STAT_FATAL(_request != NULL && _response != NULL, -1, "customercenter request or response failed!!");
    _status = 0;
    CDEBUG_LOG("customercenter init sucess");
    return 0;
}

int CustomerCenterClient::finalize() {
    if (_response != NULL) {
        delete _response;
        _response = NULL;
    }
    if (_request != NULL) {
        delete _request;
        _request = NULL;
    }
    if (_controller != NULL) {
        delete _controller;
        _controller = NULL;
    }
    if (_channel != NULL) {
        delete _channel;
        _channel = NULL;
    }
    return 0;
}

// 发送请求
int CustomerCenterClient::send(im::remix::QueryContext* q_ctx, adv_list_t* advlist, const PluginParams* params) {
    CHECK_STAT_FATAL(q_ctx != NULL && advlist != NULL && params != NULL, -1,
            "q_ctx or advlist or params is null for customercenter");
    CHECK_STAT(_status == 0, -1, "customercenter init fail");
    // 记录请求时间，接受时间和交互时间
    BEGIN_FUNC_TIME_TRACKER(q_ctx, "customercenter_interact_time");
    BEGIN_FUNC_TIME_TRACKER(q_ctx, "customercenter_send_time");
    CDEBUG_LOG("customercenter send start");
    _status = make_request(q_ctx, advlist, params);
    CHECK_STAT(_status == 0, -1, "customercenter make_request fail");
    // 获取实验参数
    _status = set_ovlexp(q_ctx);
    CHECK_STAT(_status == 0, -1, "customercenter set_ovlexp fail");
    feed::customercenter::CustomerCenterService_Stub stub(_channel);
    stub.CustomerCenterRpc(_controller, _request, _response, NULL);
    CDEBUG_LOG("customercenter send sucess");
    END_FUNC_TIME_TRACKER(q_ctx, "customercenter_send_time");
    return 0;
}
    
// 接收返回结果
int CustomerCenterClient::recv(im::remix::QueryContext* q_ctx, adv_list_t* advlist, const PluginParams* params) {
    CHECK_STAT_FATAL(q_ctx != NULL && advlist != NULL, -1, "q_ctx or advlist is null for customercenter");
    CHECK_STAT(_status == 0, -1, "customercenter send fail");
    BEGIN_FUNC_TIME_TRACKER(q_ctx, "customercenter_recv_time");
    CDEBUG_LOG("customercenter recv start");
    {
        ::im::gst::QueryEnvCaptureGuard query_env;
        _channel->WaitMethodDone();
    }
    CDEBUG_LOG("customercenter ip[%s]", _controller->get_downstream_peer_ip());
    _status = _controller->Failed() ? -1 : 0;
    CHECK_STAT(_status == 0, -1, "get customercenter response fail");
    _status = parse_response(q_ctx, advlist, params);
    CHECK_STAT(_status == 0, -1, "customercenter parse_response fail");
    CDEBUG_LOG("customercenter recv sucess");
    END_FUNC_TIME_TRACKER(q_ctx, "customercenter_recv_time");
    END_FUNC_TIME_TRACKER(q_ctx, "customercenter_interact_time");
    return 0;
}

// 解析返回结果
int CustomerCenterClient::parse_response(im::remix::QueryContext* q_ctx, adv_list_t* advlist, const PluginParams* params) {
    CHECK_STAT_FATAL(q_ctx != NULL && advlist != NULL &&  _response != NULL, -1, "q_ctx or advlist is null for customercenter");
    ThreadData& td = TD(q_ctx);
    CDEBUG_LOG("customercenter response[%s]", _response->DebugString().c_str());
    if (g_switches_on(customer_center_feedback)) { 
        uint32_t status = _response->status();
        CHECK_STAT(status == 0, -1, "the resonse of customercenter is error");
        td.customer_center_status = true;
        uint32_t response_size = _response->charge_trans_size();
        std::map<uint64_t, feed::customercenter::UnitChargeTrans> response_map;
        std::map<uint64_t, feed::customercenter::UnitChargeTrans>::iterator response_map_it;
        CDEBUG_LOG("customer_center response_size is [%u]", response_size);
        for (int i = 0; i < response_size; i++) {
            feed::customercenter::UnitChargeTrans unit_charge_trans = _response->charge_trans(i);
            uint64_t unit_id = unit_charge_trans.unit();
            CDEBUG_LOG("customer_center response_map unit_id[%lu]", unit_id);
            response_map[unit_id] =  _response->charge_trans(i);
        }
        CDEBUG_LOG("response_map_size is [%u]", response_map.size());
        for (adv_list_t::iterator it = advlist->begin(); it != advlist->end(); ++it) {
            feed::customercenter::UnitChargeTrans unit_charge_trans;
            CDEBUG_LOG("begin to calc reach_coe_[%lu]", (*it)->unit_id);
            response_map_it = response_map.find((*it)->unit_id);
            //if (bsl::HASH_EXIST == response_map.get((*it)->unit_id, &unit_charge_trans)) {
            bool change_to_defult_feedback_type = true;
            if (response_map_it != response_map.end()) {
                unit_charge_trans = response_map_it->second;
                CDEBUG_LOG("get the response of unit_id[%lu] from customer_center", (*it)->unit_id);
                feed::customercenter::ChargeTransInfo time_res = unit_charge_trans.charge();
                uint64_t recent_eshow = 0;
                uint64_t recent_clk = time_res.recent_clk();
                uint32_t recent_convert_num = time_res.recent_convert_num();
                float recent_cpa = time_res.recent_cpa();
                float recent_ocpc_bid_avg = time_res.recent_ocpc_bid_avg();
                CDEBUG_LOG("unit_id:[%lu], recent_clk[%lu], recent_convert_num[%u], "
                        "recent_cpa[%f], recent_ocpc_bid_avg[%f]",
                        (*it)->unit_id, recent_clk, recent_convert_num,
                        recent_cpa, recent_ocpc_bid_avg);
            }
            if (change_to_defult_feedback_type) {
                (*it)->ocpc_feedback_type = DEFAULT_TYPE_LOCAL_DICT; 
                CDEBUG_LOG("unit_id[%lu] has no customer_center response, "
                        "use default way to calc reach_coe.", (*it)->unit_id);
            }
            CDEBUG_LOG("unid_id[%lu], customer_center_reach_adjust_coe[%f]", 
                    (*it)->unit_id, (*it)->customer_center_reach_adjust_coe);
        }
    }
    
    //feedback online
    if (g_switches_on(enable_feedback_online)) {
        uint32_t status = _response->status();
        CHECK_STAT(status == 0, -1, "the resonse of customer_center is error");
        uint32_t response_size = _response->feed_back_info_size();
        std::map<uint64_t, feed::customercenter::UnitFeedBackInfo> response_map;
        std::map<uint64_t, feed::customercenter::UnitFeedBackInfo>::iterator response_map_it;
        CDEBUG_LOG("customer_center feed_back_info response_size is [%u]", response_size);
        for (int i = 0; i < response_size; i++) {
            const feed::customercenter::UnitFeedBackInfo& unit_feed_back_info = _response->feed_back_info(i);
            uint64_t unit_id = unit_feed_back_info.unit();
            CDEBUG_LOG("customer_center feedback online response_map unit_id[%lu]", unit_id);
            response_map[unit_id] = unit_feed_back_info;
        }

        for (adv_list_t::iterator it = advlist->begin(); it != advlist->end(); ++it) {
            response_map_it = response_map.find((*it)->unit_id);
            if (response_map_it != response_map.end()) {
                feed::customercenter::UnitFeedBackInfo& feed_back_info = response_map_it->second;
                (*it)->reach_adjust_coe = feed_back_info.adjust_coe();
                (*it)->ocpm_reach_adjust_coe = feed_back_info.adjust_coe();
                (*it)->feedback_strategy_tag = feed_back_info.strategy_tag();
                CDEBUG_LOG("unit_id[%lu] update reach_adjust_coe[%f] feedback_strategy_tag[%d] from cc", 
                       (*it)->unit_id, (*it)->reach_adjust_coe, (*it)->feedback_strategy_tag);
            }
        }
    }

    if (g_switches_on(customer_center_cold_boot_exit) || g_switches_on(recv_unit_eshow)) { 
        uint32_t status = _response->status();
        CHECK_STAT(status == 0, -1, "the resonse of customer_center is error");
        td.customer_center_status = true;
        uint32_t response_size = _response->shows_size();
        std::map<uint64_t, feed::customercenter::UnitShows> response_map;
        std::map<uint64_t, feed::customercenter::UnitShows>::iterator response_map_it;
        CDEBUG_LOG("customer_center unit_shows response_size is [%u]", response_size);
        for (int i = 0; i < response_size; i++) {
            feed::customercenter::UnitShows unit_shows = _response->shows(i);
            uint64_t unit_id = unit_shows.unit();
            CDEBUG_LOG("customer_center response_map unit_id[%lu]", unit_id);
            response_map[unit_id] =  _response->shows(i);
        }
        CDEBUG_LOG("customer_center response_map_size is [%u]", response_map.size());
        for (adv_list_t::iterator it = advlist->begin(); it != advlist->end(); ++it) {
            feed::customercenter::UnitShows unit_shows;
            CDEBUG_LOG("unit[%lu] begin to get unit_shows", (*it)->unit_id);
            response_map_it = response_map.find((*it)->unit_id);
            if (response_map_it != response_map.end()) {
                unit_shows = response_map_it->second;
                CDEBUG_LOG("unit_id[%lu] get unit_shows from customer_center", (*it)->unit_id);
                uint32_t unit_total_shows = 0;
                uint32_t unit_total_clicks = 0;
                uint32_t unit_total_convs = 0; 
                unit_total_shows = unit_shows.shows();
                (*it)->unit_total_shows = unit_total_shows;
                if (g_switches_on(get_click_conv_from_cc)) {
                    unit_total_clicks = unit_shows.clicks();
                    unit_total_convs = unit_shows.convs();
                    (*it)->unit_total_clicks = unit_total_clicks;
                    (*it)->unit_total_convs = unit_total_convs;
                    CDEBUG_LOG("unit_id[%lu] update unit_clicks[%u] unit_convs[%u] into adv_data", 
                        (*it)->unit_id, unit_total_clicks, unit_total_convs);
                }
                CDEBUG_LOG("unit_id[%lu] update unit_shows[%u] into adv_data", (*it)->unit_id, unit_total_shows);
            }
        }
    }

    if (g_switches_on(bes_coldboot_ads_quit) || g_switches_on(enable_rta_obid_value)) {
        uint32_t status = _response->status();
        CHECK_STAT(status == 0, -1, "the resonse of customer_center is error");
        td.customer_center_status = true;
        uint32_t response_size = _response->shows_size();
        std::map<uint64_t, feed::customercenter::UnitShows> response_map;
        std::map<uint64_t, feed::customercenter::UnitShows>::iterator response_map_it;
        CDEBUG_LOG("customer_center unit_shows response_size is [%u]", response_size);
        for (int i = 0; i < response_size; i++) {
            feed::customercenter::UnitShows unit_shows = _response->shows(i);
            uint64_t unit_id = unit_shows.unit();
            if (g_switches_on(bes_boost_support_split)) {
                uint32_t trans = unit_shows.trans();
                if (trans != 0) {
                    CDEBUG_LOG("customer_center response_map trans[%lu] != 0, not coldboost", trans);
                    continue;
                }
            }
            CDEBUG_LOG("customer_center response_map unit_id[%lu]", unit_id);
            response_map[unit_id] =  _response->shows(i);
        }
        CDEBUG_LOG("customer_center response_map_size is [%u]", response_map.size());
        uint32_t bes_use_rta_obid_conv_thr = PD()->global_params_conf->bes_use_rta_obid_conv_thr();
        for (adv_list_t::iterator it = advlist->begin(); it != advlist->end(); ++it) {
            feed::customercenter::UnitShows unit_shows;
            CDEBUG_LOG("unit[%lu] begin to get unit_shows", (*it)->unit_id);
            response_map_it = response_map.find((*it)->unit_id);
            if (response_map_it != response_map.end()) {
                unit_shows = response_map_it->second;
                CDEBUG_LOG("unit_id[%lu] get unit_shows from customer_center", (*it)->unit_id);
                //新接口 获取单元当天点击数 转化数
                uint32_t unit_day_shows = 0;
                uint32_t unit_day_clicks = 0;
                uint32_t unit_day_convs = 0;
                unit_day_shows = unit_shows.day_shows();
                unit_day_clicks = unit_shows.day_clicks(); 
                unit_day_convs = unit_shows.day_convs();
                (*it)->unit_day_shows = unit_day_shows; 
                (*it)->unit_day_clicks = unit_day_clicks;
                (*it)->unit_day_convs = unit_day_convs;
                CDEBUG_LOG("unit_id[%lu] update today clicks[%u] convs[%u] into adv_data", 
                        (*it)->unit_id, unit_day_clicks, unit_day_convs);

                if (g_switches_on(bes_coldboot_ads_quit_by_cpm)) {
                    uint64_t unit_cold_boot_cpm_decay = 0;
                    uint64_t unit_day_cold_boot_cpm_decay = 0;
                    unit_cold_boot_cpm_decay = unit_shows.cold_boot_cpm_decay();
                    unit_day_cold_boot_cpm_decay = unit_shows.day_cold_boot_cpm_decay();
                    (*it)->unit_cold_boot_cpm_decay = unit_cold_boot_cpm_decay;
                    (*it)->unit_day_cold_boot_cpm_decay = unit_day_cold_boot_cpm_decay;
                    CDEBUG_LOG("unit_id[%lu] update unit_cold_boot_cpm_decay[%lu], "
                            "unit_day_cold_boot_cpm_decay[%lu]",
                            (*it)->unit_id, unit_cold_boot_cpm_decay, unit_day_cold_boot_cpm_decay);
                }
                
                //历史点击+转化
                if (g_switches_on(bes_coldboot_quit_total) || g_switches_on(enable_rta_obid_value)) {
                    uint32_t unit_total_shows = 0;
                    uint32_t unit_total_clicks = 0;
                    uint32_t unit_total_convs = 0; 
                    unit_total_shows = unit_shows.shows();
                    unit_total_clicks = unit_shows.clicks();
                    unit_total_convs = unit_shows.convs();
                    (*it)->unit_total_shows = unit_total_shows;
                    (*it)->unit_total_clicks = unit_total_clicks;
                    (*it)->unit_total_convs = unit_total_convs;
                    CDEBUG_LOG("unit_id[%lu] update total shows[%u] clicks[%u] convs[%u] into adv_data", 
                        (*it)->unit_id, unit_total_shows, unit_total_clicks, unit_total_convs);
                    if (g_switches_on(enable_rta_obid_value)
                        && (*it)->rta_bid_type == RTA_BID 
                        && (*it)->unit_total_convs < bes_use_rta_obid_conv_thr // 单个单元历史积累够30个浅层转化后，才支持使用直接出价功能，30个转化前，默认使用平台出价
                        && (*it)->ori_ocpc_bid > 0) {
                        (*it)->ocpc_bid = (*it)->ori_ocpc_bid;
                        CDEBUG_LOG("besrtabs adv[%lu] convs not enough[%u]", (*it)->user_id, bes_use_rta_obid_conv_thr);
                        if (g_switches_on(url_wildcard_rta_convs_control)) {
                            (*it)->rta_convs_control = true;
                            CDEBUG_LOG("besrtabs adv[%lu] rta_convs_control", (*it)->user_id);
                        }
                    }
                }
            }
        }
    }

    if (g_switches_on(bes_boost_support_split)) {
        uint32_t status = _response->status();
        CHECK_STAT(status == 0, -1, "the resonse of customer_center is error");
        td.customer_center_status = true;
        uint32_t response_size = _response->shows_size();
        // bes_boost_id_h 为key的map
        std::unordered_map<uint64_t, feed::customercenter::UnitShows> bes_boost_h_response_map;
        CDEBUG_LOG("customer_center unit_shows response_size is [%u]", response_size);
        for (int i = 0; i < response_size; i++) {
            const feed::customercenter::UnitShows& unit_shows = _response->shows(i);
            uint64_t unit_id = unit_shows.unit();
            uint32_t trans = unit_shows.trans();
            // bes_boost_id_h
            if (trans == 1) {
                bes_boost_h_response_map[unit_id] = unit_shows;
                CDEBUG_LOG("customer_center bes_boost_h_response_map bes_boost_id_h[%lu]", unit_id);
            }
        }

        CDEBUG_LOG("customer_center bes_boost_h_response_map.size() is [%u]", bes_boost_h_response_map.size());
        for (adv_list_t::iterator it = advlist->begin(); it != advlist->end(); ++it) {

            if ((!g_switches_on(bes_boost_change_cc)) && (*it)->bes_boost_info.is_bes_boost_adv) {
                uint64_t bes_boost_id_h = (*it)->bes_boost_info.bes_boost_id >> 8;
                uint64_t bes_boost_id_l = (*it)->bes_boost_info.bes_boost_id & 0xFF;

                // 查询bes_boost_id_h
                std::unordered_map<uint64_t, feed::customercenter::UnitShows>::iterator bes_boost_h_response_map_it
                    = bes_boost_h_response_map.find(bes_boost_id_h);
                if (bes_boost_h_response_map_it != bes_boost_h_response_map.end()) {
                    const feed::customercenter::UnitShows& bes_boost_h_unit_shows = 
                        bes_boost_h_response_map_it->second;
                    CDEBUG_LOG("bes_boost_id_h[%lu] get unit_shows from customer_center", bes_boost_id_h);

                    (*it)->bes_boost_info.bes_boost_spend_budget = bes_boost_h_unit_shows.day_cold_boot_cpm_decay();
                    CDEBUG_LOG("adv[%llu] bes_boost_id_h[%lu] update bes_boost_spend_budget[%lu]",
                            (*it)->idea_id, bes_boost_id_h, (*it)->bes_boost_info.bes_boost_spend_budget);
                }
            }

            if (g_switches_on(bes_boost_change_cc) && (*it)->bes_boost_info.bes_boost_need_cc) {
                uint64_t bes_boost_id_h = (*it)->bes_boost_info.bes_boost_id >> 8;
                uint64_t bes_boost_id_l = (*it)->bes_boost_info.bes_boost_id & 0xFF;
                
                // 查询bes_boost_id_h
                std::unordered_map<uint64_t, feed::customercenter::UnitShows>::iterator bes_boost_h_response_map_it 
                    = bes_boost_h_response_map.find(bes_boost_id_h);
                if (bes_boost_h_response_map_it != bes_boost_h_response_map.end()) {
                    const feed::customercenter::UnitShows& bes_boost_h_unit_shows = bes_boost_h_response_map_it->second;
                    CDEBUG_LOG("bes_boost_new: bes_boost_id_h[%lu] get unit_shows from customer_center", bes_boost_id_h);

                    (*it)->bes_boost_info.bes_boost_spend_budget = bes_boost_h_unit_shows.day_cold_boot_cpm_decay();
                    CDEBUG_LOG("bes_boost_new: adv[%llu] bes_boost_id_h[%lu] update bes_boost_spend_budget[%lu]", 
                            (*it)->idea_id, bes_boost_id_h, (*it)->bes_boost_info.bes_boost_spend_budget);

                    (*it)->bes_boost_info.bes_boost_eshow = bes_boost_h_unit_shows.day_shows();
                    (*it)->bes_boost_info.bes_boost_click = bes_boost_h_unit_shows.day_clicks();

                    CDEBUG_LOG("bes_boost_new: adv[%llu] bes_boost_id_h[%lu] "
                            "update bes_boost_eshow[%llu] bes_boost_click[%llu]",
                            (*it)->idea_id, bes_boost_id_h, 
                            (*it)->bes_boost_info.bes_boost_eshow,
                            (*it)->bes_boost_info.bes_boost_click);
                }
            }
        }

        //按照全天整体cpm退场
        if (g_switches_on(bes_support_quit_total) && td.has_bes_coldboot_support_adv) {
            uint64_t bes_coldboot_id = BES_COLDBOOT_ID;
            std::unordered_map<uint64_t, feed::customercenter::UnitShows>::iterator bes_boost_h_response_map_it
                    = bes_boost_h_response_map.find(bes_coldboot_id);
            if (bes_boost_h_response_map_it != bes_boost_h_response_map.end()) {
                const feed::customercenter::UnitShows& bes_boost_h_unit_shows = 
                        bes_boost_h_response_map_it->second;
                CDEBUG_LOG("bes_coldboot_id[%lu] get unit_shows from customer_center", bes_coldboot_id);
                td._bes_coldboot_total_cpm = bes_boost_h_unit_shows.day_cold_boot_cpm_decay();
                CDEBUG_LOG("get bes_coldboot_id[%lu] total support cpm[%lu]",
                        bes_coldboot_id, td._bes_coldboot_total_cpm);
            }
        }
    }
    return 0;
}

char SKIP_ONLINE_FEEDBACK_LIST[] = "skip_online_feedback_list";
char ONLINE_FEEDBACK_CONTROL_SWITCHES[] = "online_feedback_control_switches";
// 构造请求
int CustomerCenterClient::make_request(im::remix::QueryContext* q_ctx,
        adv_list_t* advlist, const PluginParams* params) {
    CHECK_STAT_FATAL(q_ctx != NULL && advlist != NULL && params != NULL, -1,
            "q_ctx or advlist or params is null for customercenter");
    ThreadData& td = TD(q_ctx);
    aspreq_data_t* asp_req = &(td.aspreq_data);
    uint32_t src_id = asp_req->src_id[0];
    CHECK_STAT((PD() != NULL), -1, "PD is null");
    const SrcInfoDesc* src_info = PD()->get_src_info_conf(src_id);
    CHECK_STAT(src_info != NULL, -1, "src_info is null");
    // set sid
    _request->set_sid(asp_req->qid_64);
    // set cmd
    _request->set_cmd(src_info->usercenter_cmd());
    // set flow_type
    _request->set_flow_type(src_info->flow_type());
    // set src_list
    int src_num = std::min(asp_req->src_num, MAX_SRC_NUM);
    for (int i = 0; i < src_num; ++i) {
        _request->add_src_list(asp_req->src_id[i]);
    }
    // set custom_type
    _request->set_custom_type(params->customercenter_custom_type());
    // set unit_info
    std::set<uint64_t> unitid_set;
    // bes boost扶持
    std::unordered_set<uint64_t> bes_boost_id_h_set;
    for (adv_list_t::iterator it = advlist->begin(); it != advlist->end(); ++it) {
        if (g_switches_on(cc_all_flow) && !(td._cold_boot_info.cold_boot_tag() == IS_COLD_BOOT_PV)) {
            if ((*it)->boost_info.boost_id != 0 && (*it)->boost_info.boost_type == BOOST_COLD_BOOT) {
                unitid_set.insert((uint64_t)(*it)->unit_id);
                CDEBUG_LOG("unit_id[%lu] boost_id[%u], boost_type[%u] need insert unitid_set",
                        (*it)->unit_id, (*it)->boost_info.boost_id, (*it)->boost_info.boost_type);
            }
        } else {
            // 冷启动扶持单元
            if ((*it)->is_bes_cold_boot || (*it)->is_bes_cpmdelta_support) {
                unitid_set.insert((uint64_t)(*it)->unit_id);
                CDEBUG_LOG("unit_id[%lu] is_bes_cold_boot[%d] is_bes_cpmdelta_support[%d]",
                        (*it)->unit_id, (*it)->is_bes_cold_boot, (*it)->is_bes_cpmdelta_support);
            }   
        }
        
        //rta bidtype unit
        if (g_switches_on(enable_rta_obid_value)) {
            if ((*it)->rta_bid_type == RTA_BID) {
                unitid_set.insert((uint64_t)(*it)->unit_id);
                CDEBUG_LOG("unit_id[%lu] is rta_bid_type[%d]",
                        (*it)->unit_id, (*it)->rta_bid_type);
            }
        }

        // bes boost
        if ((!g_switches_on(bes_boost_change_cc))
                && g_switches_on(bes_boost_support_split) 
                && (*it)->bes_boost_info.is_bes_boost_adv) {
            uint64_t bes_boost_id = (*it)->bes_boost_info.bes_boost_id;
            // 目前bes没有使用bes_boost_id_l, 后续使用时需要新加set
            uint64_t bes_boost_id_l = (*it)->bes_boost_info.bes_boost_id & 0xFF;
            uint64_t bes_boost_id_h = (*it)->bes_boost_info.bes_boost_id >> 8;
            CDEBUG_LOG("get boost_id_l[%lu] boost_id_h[%lu] from boost_id[%lu]",
                    bes_boost_id_l, bes_boost_id_h, bes_boost_id);
            if (bes_boost_id_h != 0) {
                bes_boost_id_h_set.insert(bes_boost_id_h);
                CDEBUG_LOG("insert bes_boost_id_h[%lu] into bes_boost_id_h_set", bes_boost_id_h);
            }
        }

        // bes boost new
        if (g_switches_on(bes_boost_change_cc)
            && (*it)->bes_boost_info.bes_boost_need_cc) {
            uint64_t bes_boost_id = (*it)->bes_boost_info.bes_boost_id;
            // 目前bes没有使用bes_boost_id_l, 后续使用时需要新加set
            uint64_t bes_boost_id_l = (*it)->bes_boost_info.bes_boost_id & 0xFF;
            uint64_t bes_boost_id_h = (*it)->bes_boost_info.bes_boost_id >> 8;
            CDEBUG_LOG("bes_boost_new: get boost_id_l[%lu] boost_id_h[%lu] from boost_id[%lu]", 
                    bes_boost_id_l, bes_boost_id_h, bes_boost_id);
            if (bes_boost_id_h != 0) {
                bes_boost_id_h_set.insert(bes_boost_id_h);
                CDEBUG_LOG("bes_boost_new: insert bes_boost_id_h[%lu] into bes_boost_id_h_set", bes_boost_id_h);
            }
        }
    }

    if (g_switches_on(bes_support_quit_total) && td.has_bes_coldboot_support_adv) {
        uint64_t bes_coldboot_id = BES_COLDBOOT_ID;
        if (bes_coldboot_id != 0) {
            bes_boost_id_h_set.insert(bes_coldboot_id);
            CDEBUG_LOG("insert bes_coldboot_id[%lu] into bes_boost_id_h_set", bes_coldboot_id);
        } 
    }

    if (g_switches_on(bes_boost_support_split)) {
        for (std::set<uint64_t>::iterator it = unitid_set.begin(); 
                it != unitid_set.end(); ++it) {
            feed::customercenter::UnitInfo* unit_info = _request->add_unit_info();
            CHECK_STAT_FATAL(unit_info != NULL, -1, "customercenter unit_info is null");
            unit_info->set_unit(*it);
            unit_info->set_trans(0);
        }
        // bes_boost_id_h
        for (std::unordered_set<uint64_t>::iterator it = bes_boost_id_h_set.begin(); 
                it != bes_boost_id_h_set.end(); ++it) {
            feed::customercenter::UnitInfo* unit_info = _request->add_unit_info();
            CHECK_STAT_FATAL(unit_info != NULL, -1, "customercenter unit_info is null");
            unit_info->set_unit(*it);
            unit_info->set_trans(1);
        }
    }

    //online feedback switches
    const int online_feedback_switches = 1;
    const int skip_online_feedback_cmatch = 1;
    const std::string& online_feedback_whilelist_cmatch_list = PD()->global_params_conf->online_feedback_whilelist_cmatch_list();
    if (g_switches_on(enable_feedback_online) && 
            NewOnlineFeedbackControlSwitches::seek(online_feedback_switches) != NULL &&
            (NewSkipOnlineFeedbackList::seek(skip_online_feedback_cmatch, src_id) == NULL ||
                is_src_in_config(online_feedback_whilelist_cmatch_list, src_id))) {
        CDEBUG_LOG("welcome to feedback online!!!");
        const int skip_online_feedback_trans_type = 2;
        const int skip_online_feedback_trans_form = 3;
        const std::string& ocpm_m_pricing_type_srcids = PD()->global_params_conf->ocpm_m_pricing_type_srcids();
        int cmatch_level = 10; //默认cmtach_level为其他分类,该分组标签为10
        auto* ocpx_feedback_cmatch_level_dict_ptr = OcpxFeedbackCmatchLevelDict::seek(src_id);
        if (ocpx_feedback_cmatch_level_dict_ptr != NULL) {
            cmatch_level = ocpx_feedback_cmatch_level_dict_ptr->level();
        }
        
        //select unit feedback online
        std::set<int> feedback_online_mod_set;
        if (g_switches_on(enable_select_unit_feedback_online)) {
            std::string para_str = PD()->global_params_conf->online_feedback_unitid_mod_list();
            parse_string_into_int_set(para_str, feedback_online_mod_set);
            CDEBUG_LOG("feedback_unitid_mod_list is %s", para_str.c_str());
        }             

        for (adv_list_t::iterator it = advlist->begin(); it != advlist->end(); ++it) {
            //selected unit online feedback
            int unitid_mod = (*it)->unit_id % FEEDBACK_UNITID_ALL_BUDGET;
            int pricing_type = 0; //默认为c计费
            if (g_switches_on(enable_select_unit_feedback_online) && 
                    feedback_online_mod_set.find(unitid_mod) == feedback_online_mod_set.end()) {
                CDEBUG_LOG("unit[%lu] not selected , skip online feedback", (*it)->unit_id);
                continue;
            }

            if (NewSkipOnlineFeedbackList::seek(skip_online_feedback_trans_form, (*it)->trans_form) != NULL ||
                    NewSkipOnlineFeedbackList::seek(skip_online_feedback_trans_type, (*it)->trans_type) != NULL) {
                CDEBUG_LOG("unit[%lu] trans_form[%d] trans_type[%d] skip online feedback",
                        (*it)->unit_id, (*it)->trans_form, (*it)->trans_type);    
                continue;
            }
                
            feed::customercenter::FeedBackUnitInfo* feedback_unit_info = _request->add_feedback_unit_info();
            CHECK_STAT_FATAL(feedback_unit_info != NULL, -1, "customercenter unit_info is null");
            if ((*it)->pay_type == OCPM_PAY_TYPE && is_src_in_config(ocpm_m_pricing_type_srcids, src_id)) {
                pricing_type = 1;
            }
            feedback_unit_info->set_unit((*it)->unit_id);
            feedback_unit_info->set_cmatch_level(cmatch_level);
            feedback_unit_info->set_pricing_type(pricing_type);
            feedback_unit_info->set_userid((*it)->user_id);
            feedback_unit_info->set_brand_sign((*it)->brand_sign);
            feedback_unit_info->set_target_url_sign((*it)->target_url_sign);
            (*it)->is_feedback_online = true;
            CDEBUG_LOG("unit[%lu] feedback online make cc request success", (*it)->unit_id);
        }
    }

    // set fengsui
    if (td.asp_req_idl->has_from_router() && td.asp_req_idl->m_from_router()->has_router_fengsui_info()) {
        uint32_t fengsui_info_size = 0;
        const void* fengsui_info = td.asp_req_idl->m_from_router()->router_fengsui_info(&fengsui_info_size);
        if (fengsui_info) {
            _request->set_fengsui_info((const char*)fengsui_info);
            _request->set_fengsui_info_size(fengsui_info_size);
            CDEBUG_LOG("customercenter fengsui_info[%s] fengsui_info_size[%u]",
                    (const char*)fengsui_info, fengsui_info_size);
        }
    }
    CDEBUG_LOG("customercenter_request[%s]", _request->DebugString().c_str());
    return 0;
}

// 清理线程数据
void CustomerCenterClient::clear() {
    PROTOBUF_CLEAR_PTR(feed::customercenter::CustomerCenterRequest, _request);
    PROTOBUF_CLEAR_PTR(feed::customercenter::CustomerCenterResponse, _response);
    _channel->close_channel();
    _controller->Reset();
    _status = 0;
}

int CustomerCenterClient::set_ovlexp(im::remix::QueryContext* q_ctx) {
    CHECK_STAT_FATAL(q_ctx != NULL, -1, "q_ctx is null for customercenter");
    const char* plat_tag = PD()->process_data_conf->customercenter_platform_tag().c_str();
    int create_result = -1;
    char condition[NORMAL_BUFFER_LEN];

    // 1. try to fetch specified platform
    const char* exp_route = get_exp_route(TD(q_ctx).ovlexp_info, "customercenter");
    if (exp_route != NULL) {
        snprintf(condition, sizeof(condition), "%s:%s", plat_tag, exp_route);
        create_result = _channel->create_channel(condition);
    }
    if (create_result != 0 && (exp_route = get_exp_route(TD(q_ctx).lvlexp_info, "customercenter")) != NULL) {
        snprintf(condition, sizeof(condition), "%s:%s", plat_tag, exp_route);
        create_result = _channel->create_channel(condition);
    }

    // 2. try to fetch default ps-platform
    if (create_result != 0) {
        snprintf(condition, sizeof(condition), "%s:%s", plat_tag, "n");
        create_result = _channel->create_channel(condition);
    }
    CDEBUG_LOG("customercenter platform is [%s]", condition);

    // set customercenter ovlexp
    control_header::ovlexp_t* ovlexp_info = TD(q_ctx).ovlexp_info;
    CHECK_STAT(ovlexp_info != NULL, -1, " ovlexp_info is null");
    size_t actual_size = ovlexp_info->save(TD(q_ctx).customercenter_ovlexp_buff,
            sizeof(TD(q_ctx).customercenter_ovlexp_buff));
    _controller->set_ovlexp_binary((void*)(TD(q_ctx).customercenter_ovlexp_buff), actual_size);
    if (0 < ovlexp_info->module_params_size() && 0 < ovlexp_info->module_params(0).params_size()) {
        CDEBUG_LOG("ovlexp params[0]: name[%s], value[%s], customercenter_ovlexp[%s]",
                ovlexp_info->module_params(0).params(0).name(),
                ovlexp_info->module_params(0).params(0).value(),
                TD(q_ctx).customercenter_ovlexp_buff);
    }
    return create_result != 0 ? -1 : 0;
}


}
}

/* vim: set expandtab ts=4 sw=4 sts=4 tw=100: */
