/***************************************************************************
 * 
 * Copyright (c) 2020 Baidu.com, Inc. All Rights Reserved
 * 
 **************************************************************************/
 
 
/**
 * @file tools/src/smallapp_judge_client.cpp
 * @author zhangshijing01@baidu.com
 * @date 2020/05/26 17:00:00
 * @brief 
 *  
 **/

#include "el_common.h"
#include "data_manager_module.h"
#include "feedas_defines.h"
#include "feedas_utils.h"
#include "data_prepare.h"
#include "feedas_ubmonitor.h"
#include "smallapp_judge_client.h"
#include "time.h"
#include "sp_common/common.pb.h"
#include "sp_ssproxy/ssproxy.pb.h"
#include "sp_pms_meta_server/meta_server.pb.h"
namespace feed {
namespace feedas {

using baidu::rpc::ovlexp_param_t;
using baidu::rpc::module_param_t;

im::gst::GSTransportManager SmallappJudgeClient::_gst_mgr;

int SmallappJudgeClient::proc_init(const char* gst_file) {
    CHECK_STAT_FATAL(nullptr != gst_file, -1, "SmallappJudgeClient gst_file null");
    CHECK_STAT_FATAL(0 == _gst_mgr.register_transport("SmallappJudge"), -1,
            "SmallappJudgeClient register_transport fail");
    CHECK_STAT_FATAL(0 == _gst_mgr.initialize_manager(gst_file), -1,
            "SmallappJudgeClient proc_init fail");
    im::gst::GSTransport* gst = _gst_mgr.get_transport("SmallappJudge");
    CHECK_STAT_FATAL(nullptr != gst && 0 == gst->enable(), -1, "enable_transport[SmallappJudge] error");
    _gst_mgr.start_healthy_check();
    _gst_mgr.start_reload_thread();
    return 0;
}

int SmallappJudgeClient::proc_finalize() {
    _gst_mgr.finalize();
    return 0;
}

int SmallappJudgeClient::init(im::remix::RemixComMempool* mempool){
    CHECK_STAT_FATAL(mempool != NULL, -1, "SmallappJudgeClient mempool is null");
    CDEBUG_LOG("SmallappJudgeClient init start");
    _status = -1;
    im::gst::GSTransport* gst = _gst_mgr.get_transport("SmallappJudge");
    CHECK_STAT_FATAL(gst != NULL, -1, "SmallappJudge get transport fail");
    CHECK_STAT_FATAL(gst->enable() == 0, -1, "SmallappJudge enable transport fail");
    _channel = new(std::nothrow) im::rpc::GSTRpcChannel(gst, im::GlobalMempool::instance());
    _controller = new(std::nothrow)  im::rpc::GSTRpcController;
    CHECK_STAT_FATAL(_channel != NULL && _controller != NULL, -1, "SmallappJudge channel failed");
    _request = new(std::nothrow) sp::pkg::ssproxy::SsproxyMetaRequest;
    _response = new(std::nothrow) sp::pkg::ssproxy::SsproxyMetaResponse;
    CHECK_STAT_FATAL(_request != NULL && _response != NULL, -1, "SmallappJudge request or response failed!!");
    _status = 0;
    CDEBUG_LOG("SmallappJudge init sucess");
    return 0;
}

int SmallappJudgeClient::finalize() {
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
int SmallappJudgeClient::send(im::remix::QueryContext* q_ctx, adv_list_t* advlist, const PluginParams* params) {
    CHECK_STAT_FATAL(q_ctx != NULL && advlist != NULL && params != NULL, -1,
            "q_ctx or advlist or params is null for SmallappJudge");
    CHECK_STAT(_status == 0, -1, "SmallappJudge init fail");
    // 记录请求时间，接受时间和交互时间
    BEGIN_FUNC_TIME_TRACKER(q_ctx, "SmallappJudge_interact_time");
    BEGIN_FUNC_TIME_TRACKER(q_ctx, "SmallappJudge_send_time");
    CDEBUG_LOG("SmallappJudge send start");
    _status = make_request(q_ctx, advlist, params);
    CHECK_STAT(_status == 0, -1, "SmallappJudge make_request fail");
    _status = _channel->create_channel();
    CHECK_STAT(_status == 0, -1, "SmallappJudge create_channel fail");
    /*
	// 获取实验参数
    _status = set_ovlexp(q_ctx);
    CHECK_STAT(_status == 0, -1, "SmallappJudge set_ovlexp fail");
    */
	sp::pkg::ssproxy::SsproxyMetaService_Stub stub(_channel);
    stub.valid(_controller, _request, _response, NULL);
    CDEBUG_LOG("SmallappJudge send sucess");
    END_FUNC_TIME_TRACKER(q_ctx, "SmallappJudge_send_time");
    return 0;
}
    
// 接收返回结果
int SmallappJudgeClient::recv(im::remix::QueryContext* q_ctx, adv_list_t* advlist, const PluginParams* params) {
    CHECK_STAT_FATAL(q_ctx != NULL && advlist != NULL, -1, "q_ctx or advlist is null for SmallappJudge");
    CHECK_STAT(_status == 0, -1, "SmallappJudge send fail");
    BEGIN_FUNC_TIME_TRACKER(q_ctx, "SmallappJudge_recv_time");
    CDEBUG_LOG("SmallappJudge recv start");
    {
        ::im::gst::QueryEnvCaptureGuard query_env;
        _channel->WaitMethodDone();
    }
    CDEBUG_LOG("SmallappJudge ip[%s]", _controller->get_downstream_peer_ip());
    _status = _controller->Failed() ? -1 : 0;
    CHECK_STAT(_status == 0, -1, "get SmallappJudge response fail");
    _status = parse_response(q_ctx, advlist, params);
    CHECK_STAT(_status == 0, -1, "SmallappJudge parse_response fail");
    CDEBUG_LOG("SmallappJudge recv sucess");
    END_FUNC_TIME_TRACKER(q_ctx, "SmallappJudge_recv_time");
    END_FUNC_TIME_TRACKER(q_ctx, "SmallappJudge_interact_time");
    return 0;
}

// 解析返回结果
int SmallappJudgeClient::parse_response(im::remix::QueryContext* q_ctx, adv_list_t* advlist, const PluginParams* params) {
    CHECK_STAT_FATAL(q_ctx != NULL && advlist != NULL &&  _response != NULL, -1, "q_ctx or advlist is null for SmallappJudge");
    ThreadData& td = TD(q_ctx);
    CDEBUG_LOG("SmallappJudge response[%s]", _response->DebugString().c_str());
    int err_no = _response->err_no();
    if (err_no != 0) {
        std::string err_msg = _response->err_msg();
        CWARNING_LOG("SmallappJudgeClient failed err_msg[%s]", err_msg.c_str());
        return -1;
    }
    uint32_t resp_size = _response->valid_resp_size();
    ubmonitor::monitor_record_general_value(q_ctx, resp_size * 1.0, "smallapp_judge_resp_size", "smallapp");
    CDEBUG_LOG("SmallappJudgeClient get valid_resp_size is[%u]", resp_size);
    for (uint32_t idx = 0; idx < resp_size; ++idx) {
        const sp::pkg::pms_meta_server::ValidResponse& resp = _response->valid_resp(idx);
        if (!resp.has_retrieve_key() || !resp.has_err_no()) {
            CWARNING_LOG("SmallappJudgeClient resp wrong");
            continue;
        }
        td.smallapp_judge_status_map[resp.retrieve_key()] = resp.err_no();
        CDEBUG_LOG("smallapp_judge_status_map add[%s][%d]", resp.retrieve_key().c_str(), resp.err_no());
    }
    
    int smallapp_delete_num = 0;
    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
        advt_data_t* adv = *iter;
        if (!adv->has_smallapp) {
            CDEBUG_LOG("this adv[%lu] doesnt have smallapp", adv->idea_id);
            //没小程序直接跳过
            continue;
        }
        std::vector<adrest_newstyle_info_t>& adrest_newstyle_list = adv->adrest_newstyle_list;
        std::vector<adrest_newstyle_info_t>::iterator newstyle_it = adv->adrest_newstyle_list.begin();
        for (; newstyle_it != adv->adrest_newstyle_list.end();) {
            if (newstyle_it->newstyle_id != 16533) {
                CDEBUG_LOG("this newstyle_id[%u] is not smallapp", newstyle_it->newstyle_id);
                //不是小程序组件样式直接跳过
                newstyle_it++;
                continue;
            }
            //如果是小程序组件样式，却没有appkey，就删掉这个组件
            if (adv->smallapp_key.length() == 0) {
                CDEBUG_LOG("this adv[%lu] smallapp_key length is 0, delete smallapp", adv->idea_id);
                newstyle_it = adv->adrest_newstyle_list.erase(newstyle_it);
                smallapp_delete_num++;
                continue;
            }
            //返回值里没这个appkey，放过这个小程序，不过滤
            if (td.smallapp_judge_status_map.find(adv->smallapp_key.c_str()) == td.smallapp_judge_status_map.end()) {
                CDEBUG_LOG("this adv[%lu] smallapp_key[%s] not in map go on", adv->idea_id, adv->smallapp_key.c_str());
                newstyle_it++;
                continue;
            }
            int tmp_err_no = td.smallapp_judge_status_map[adv->smallapp_key.c_str()];
            if (tmp_err_no != sp::pkg::pms_meta_server::ERR_SUCCESS &&
                    tmp_err_no != sp::pkg::pms_meta_server::ERR_NEEDUPGRADESDK &&
                    tmp_err_no != sp::pkg::pms_meta_server::ERR_FRAMEWORKNOTAVAILABLE &&
                    tmp_err_no != sp::pkg::pms_meta_server::ERR_INVALIDCOMMONPARAM) {
                //need to delete this
                CDEBUG_LOG("this adv[%lu] smallapp_key[%s] judge error, delete!", adv->idea_id, adv->smallapp_key.c_str());
                newstyle_it = adv->adrest_newstyle_list.erase(newstyle_it);
                smallapp_delete_num++;
                continue;
            }
            CDEBUG_LOG("this adv[%lu] smallapp_key[%s] judge ok!", adv->idea_id, adv->smallapp_key.c_str());
            newstyle_it++;
        }
    }
    ubmonitor::monitor_record_general_value(q_ctx, smallapp_delete_num * 1.0, "smallapp_delete_num", "smallapp");
    return 0;
}


// 构造请求
int SmallappJudgeClient::make_request(im::remix::QueryContext* q_ctx,
        adv_list_t* advlist, const PluginParams* params) {
    CHECK_STAT_FATAL(q_ctx != NULL && advlist != NULL && params != NULL, -1,
            "q_ctx or advlist or params is null for SmallappJudge");
    ThreadData& td = TD(q_ctx);

    //需要遍历广告队列，设置appkey等信息
    int request_app_num = 0;
    std::map<std::string, int>::iterator iter;
    for (std::map<std::string, int>::iterator iter = TD(q_ctx).smallapp_judge_status_map.begin(); 
            iter != TD(q_ctx).smallapp_judge_status_map.end(); ++iter) {
        sp::pkg::pms_meta_server::RetrieveParams* retrieve_params = _request->add_retrieve_params();
        CHECK_STAT(retrieve_params != NULL, -1, "SmallappJudge retrieve_params is null");
        retrieve_params->set_retrieve_type(sp::pkg::pms_meta_server::RETRI_FUZZY_PKGNAME);
        retrieve_params->set_retrieve_key(iter->first.c_str());
        retrieve_params->set_pkg_type(sp::pkg::pkginfo::TYPE_MAIN);
        sp::pkg::common::VersionInfo* version = retrieve_params->mutable_version();
        CHECK_STAT(version != NULL, -1, "SmallappJudge version is null");
        version->set_version(0);
        sp::pkg::appinfo::AppUid* app_uid = retrieve_params->mutable_app_uid();
        CHECK_STAT(app_uid != NULL, -1, "SmallappJudge app_uid is null");
        app_uid->set_app_key(iter->first.c_str());
        request_app_num++;
    }
    CDEBUG_LOG("SmallappJudgeClient request_adv_num is[%d]", request_app_num);
    ubmonitor::monitor_record_general_value(q_ctx, request_app_num * 1.0, "smallapp_judge_req_size", "smallapp");
    if (request_app_num == 0) {
        return -1;
    }

    // set source
    _request->set_source("business_feed");
    //UNKNOWN 手机厂商 cannot get
    //_request->set_manu(0);
    //_request->set_phase("0");//流程控制字段，0表示unknown
    sp::pkg::common::CommonParams* comm_params = _request->mutable_comm_params();
    CHECK_STAT(comm_params != NULL, -1, "SmallappJudge comm_params is null");
    //cuid
    comm_params->set_uuid(td.aspreq_data.mob_cuid);
    //ua
    comm_params->set_ua(td.aspreq_data.encoded_ua_new);
    //os
    if (td.aspreq_data.os_id == MOB_OS_ID_IPHONE) {
        comm_params->set_host_os("ios");
    } else if (td.aspreq_data.os_id == MOB_OS_ID_ANDROID) {
        comm_params->set_host_os("android");
    }
    // ip
    sp::pkg::common::IpAddr* user_ip = comm_params->mutable_user_ip();
    CHECK_STAT(user_ip != NULL, -1, "SmallappJudge user_ip is null");
    user_ip->set_ip_str(td.aspreq_data.user_ipv6_str);
    // 操作系统版本号
    sp::pkg::common::VersionInfo* host_os_ver = comm_params->mutable_host_os_ver();
    CHECK_STAT(host_os_ver != NULL, -1, "SmallappJudge host_os_ver is null");
    host_os_ver->set_ver_str(td.aspreq_data.os_version);
    // 宿主APP名称 : 手百 
    comm_params->set_host_app("baiduboxapp");
    // 宿主版本 : 手百版本
    sp::pkg::common::VersionInfo* host_app_ver = comm_params->mutable_host_app_ver();
    CHECK_STAT(host_app_ver != NULL, -1, "SmallappJudge host_app_ver is null");
    host_app_ver->set_ver_str(td.aspreq_data.app_version);
    //sdk ver
    sp::pkg::common::VersionInfo* sdk_ver = comm_params->mutable_sdk_ver();
    CHECK_STAT(sdk_ver != NULL, -1, "SmallappJudge sdk_ver is null");
    sdk_ver->set_ver_str(td.aspreq_data.sdk_ver.c_str());
    //framework_ver
    sp::pkg::common::VersionInfo* framework_ver = comm_params->mutable_framework_ver();
    CHECK_STAT(framework_ver != NULL, -1, "SmallappJudge framework_ver is null");
    framework_ver->set_ver_str(td.aspreq_data.framework_ver);
    //swan_game_ver
    sp::pkg::common::VersionInfo* swan_game_ver = comm_params->mutable_swan_game_ver();
    CHECK_STAT(swan_game_ver != NULL, -1, "SmallappJudge swan_game_ver is null");
    swan_game_ver->set_ver_str(td.aspreq_data.swan_game_ver);

    CDEBUG_LOG("SmallappJudge request[%s]", _request->DebugString().c_str());
    return 0;
}

// 清理线程数据
void SmallappJudgeClient::clear() {
    PROTOBUF_CLEAR_PTR(sp::pkg::ssproxy::SsproxyMetaRequest, _request);
    PROTOBUF_CLEAR_PTR(sp::pkg::ssproxy::SsproxyMetaResponse, _response);
    _channel->close_channel();
    _controller->Reset();
    _status = 0;
}

}
}

/* vim: set expandtab ts=4 sw=4 sts=4 tw=100: */
