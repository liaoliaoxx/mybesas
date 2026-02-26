#include <utility>
#include "pa_bdrp_session.h"
#include "pa_pre_process_module.h"
#include "pa_bdrp_process_module.h"
#include "upin_process_module.h"
#include "intentservice_process_module.h"
#include "data_manager_module.h"
#include <json_to_pb.h>
#include <time.h>
#include "feedas_gflags.h"
#include "feedas_defines.h"
#include "mt_random.h"
#include "feed_service.pb.h"
#include "common_data_struct.h"
#include "pa_dict.pb.h"
#include "pa_bdrp_context.h"
#include "pa_exrt_bvar.h"
#include "pa_exrt_info.h"

namespace feed {
namespace feedas {

void ExRtSession::init(ExRtContext *context, uint32_t ctx_idx) {
    _context = context;
    _ctx_idx = ctx_idx;
    srand((unsigned)time(NULL));
    if (FLAGS_enable_pa_bdrp) {
        if (FLAGS_enable_pa_bdrp_split) {
            for (uint32_t i = 0; i < FLAGS_pa_max_bdrp_cluster_num && i < MAX_RTA_CLUSTER_NUM; ++i) {
                std::string client_name;
                base::string_printf(&client_name, "bdrp_%u", i);
                if (!_bdrp_client[i].init(client_name, PD()->pa_client_option_conf->client_option())) {
                    CFATAL_LOG("Init pa bdrp client[%s] failed", client_name.c_str());
                    return;
                }
                CDEBUG_LOG("Init pa rta bdrp client[%s] succecc.", client_name.c_str());
            }
        } else {
            if (!_bdrp_client[0].init("bdrp", PD()->pa_client_option_conf->client_option())) {
                CFATAL_LOG("Init pa bdrp client failed");
                return;
            }
        }
    }
    CDEBUG_LOG("Init ExRtSession succ");
}

void ExRtSession::reset() {
    _bdrp_ctl.Reset();
    //PROTOBUF_CLEAR(baidu::rpc::RedisRequest, _bdrp_request);
    _bdrp_request.Clear();
    PROTOBUF_CLEAR(baidu::rpc::RedisResponse, _bdrp_response);
    _bdrp_cid.value = 0;
    _bdrp_done = false;
    _need_update = false;
    _need_rta_update = false;
    _need_ad_rta_update = false;
    _invalid_time = 0;
    _expired_time = 0;
    _bes_uv_percent = 0;
    _shoubai_uv_percent = 0;
    _bdrp_status = pa::dsp::interface::JdrtInfo_BdrpStatus_IDLE;
    _last_update_time = 0;
    _update_dt = 0;
    _feature_binding_size = 0;
    _bdrp_resp.clear();
    _jdm_recommend_set.clear();
    _bdrp_split = 0;
}

int ExRtSession::start_request() {
    eval_yacl_params();
    if (should_ignore()) {
        set_bdrp_status(pa::dsp::interface::JdrtInfo_BdrpStatus_IGNORE);
        return 0;
    }
    make_bdrp_request();
    return 0;
}

void ExRtSession::wait_for_response() {
    if (_bdrp_cid.value == 0) {
        return;
    }

    {
        ::im::gst::QueryEnvCaptureGuard query_env;
        baidu::rpc::Join(_bdrp_cid);
    }
    // 异步rpc发起request与callback不在同一个线程，当压力很大时，竞争有限线程池发生死锁。
    // 解决方案是将rpc callback置空不申请新线程，而在此处（session所在线程）手动调用回调，
    // 带来的主要缺点是没法统计bdrp lantency。
    // 将来等yacl、rtlib支持bthread，baidurpc改为bthread模式后，
    // 支持很大并发，几乎不可能发生死锁，届时可以将此开关关闭。
    Run();
}

void ExRtSession::cancel_request() {
    if (_bdrp_cid.value == 0) {
        return;
    }
    // 取消一个已经结束的rpc理论上不会发生什么
    // 这里bdrp_done的作用只是尽量避免这种情况发生，让逻辑更清晰
    if (!_bdrp_done) {
        baidu::rpc::StartCancel(_bdrp_cid);
    }
    {
        ::im::gst::QueryEnvCaptureGuard query_env;
        baidu::rpc::Join(_bdrp_cid);
    }
    Run();
}

int ExRtSession::eval_yacl_params() {
    auto &cust_conf = PD()->pa_ex_rt_conf->cust_conf(_ctx_idx);
    _custid = cust_conf.exrt_custid();
    _invalid_time = cust_conf.invalid_time();
    _expired_time = cust_conf.expired_time();
    _did_type = cust_conf.did_type();
    _bes_uv_percent = cust_conf.bes_uv_percent();
    _shoubai_uv_percent = cust_conf.shoubai_uv_percent();
    _iadmask = cust_conf.iadmask();
    _is_activate = cust_conf.is_activate();

    const PaAdSlotItem* pa_adslot_item = nullptr;
    PA_CONTEXT_ASSIGN(pa_adslot_item);
    if (pa_adslot_item == nullptr) {
        CFATAL_LOG("pa_adslot_item is nullptr");
        return -1;
    }
    _cmatch_id = static_cast<pa::dsp::utility::FeedCMatch>(pa_adslot_item->cmatch_id());

    return 0;
}

int ExRtSession::get_did(std::string& did) {
    if (_did_type == DID_TYPE_IDFA_IMEI) {
        std::string normalized_device_id;
        PA_CONTEXT_ASSIGN(normalized_device_id);
        did.assign(normalized_device_id);
    } else if (_did_type == DID_TYPE_MD5) {
        std::string md5_device_id;
        PA_CONTEXT_ASSIGN(md5_device_id);
        did.assign(md5_device_id);
    } else if (_did_type == DID_TYPE_BASE64) {
        std::string base64_device_id;
        PA_CONTEXT_ASSIGN(base64_device_id);
        did.assign(base64_device_id);
    } else {
        return -1;
    }
    CDEBUG_LOG("succ get_did[%s]", did.c_str());
    return 0;
}

void ExRtSession::get_did_flow_key(const std::string &did, std::string* key) {
    if (!key) {
        CFATAL_LOG("key ptr should not be NULL");
        return;
    }
    // 若流量类型为手百，则延续之前的方案，直接以did为key，实现平滑过度
    if (_custid != static_cast<uint32_t>(pa::dsp::interface::EXRT_CUST_JD)) {
        base::string_printf(key, "%llu", create_sign_fs64(did,
                    (uint64_t) _context->get_exrt_resp().jd_flow_type,
                    (uint64_t) _custid));
    } else {
        if (_context->get_exrt_resp().jd_flow_type != pa::dsp::interface::JDFLOWTYPE_UNKNOWN &&
                _context->get_exrt_resp().jd_flow_type != pa::dsp::interface::JDFLOWTYPE_SHOUBAI) {
            base::string_printf(key, "%llu", create_sign_fs64(did, (uint64_t) _context->get_exrt_resp().jd_flow_type));
        } else {
            *key = did;
        }
    }
    CDEBUG_LOG("_custid[%lu] did[%s] key[%s]", (uint64_t)_custid, did.c_str(), key->c_str());
}

int ExRtSession::make_bdrp_request() {
    std::string did;
    get_did(did);
    std::string key;
    get_did_flow_key(did, &key);
    if (!_bdrp_request.AddCommand("GET %s", key.c_str())) {
        CFATAL_LOG("add cmd failed: GET %s", key.c_str());
        return -1;
    }
    _bdrp_timer.start();
    _bdrp_cid = _bdrp_ctl.call_id();
    baidu::rpc::Channel* channel = nullptr;
    if (FLAGS_enable_pa_bdrp_split && g_switches_on(enable_pa_bdrp_split)) {
        // 为满足大促需求，暂时按照cust维度对缓存进行拆分
        // todo: 各客户请求合并(HGETALL), 按设备维度拆分缓存
        uint32_t bdrp_split = PD()->pa_ex_rt_conf->cust_conf(_ctx_idx).rta_bdrp_split();
        if (bdrp_split >= FLAGS_pa_max_bdrp_cluster_num || bdrp_split >= MAX_RTA_CLUSTER_NUM) {
            CWARNING_LOG("bdrp_split[%u] exceed limit[%u][%lu].",
                    bdrp_split, FLAGS_pa_max_bdrp_cluster_num, MAX_RTA_CLUSTER_NUM);
        } else {
            channel = _bdrp_client[bdrp_split].get_default_channel();
            _bdrp_split = bdrp_split;
        }
        CDEBUG_LOG("pa rta cust[%u] select bdrp split[%u].", _ctx_idx, _bdrp_split);
    } else {
        channel = _bdrp_client[0].get_default_channel();
    }
    if (g_switches_on(fix_pointer_problem)) {
        if (channel == NULL) {
            CFATAL_LOG("create channel failed");
            return -1;
        }
    }

    {
        ::im::gst::QueryEnvCaptureGuard query_env;
        channel->CallMethod(NULL, &_bdrp_ctl, &_bdrp_request, &_bdrp_response, baidu::rpc::DoNothing());
    }
    CDEBUG_LOG("_custid[%lu] send key[%s] to bdrp succ", (uint64_t)_custid, key.c_str());
    return 0;
}

void ExRtSession::bdrp_callback() {
    if (parse_bdrp_response() != 0) {
        return;
    }
    // RTA客户在拿到bs结果后请求jdproxy
    if (_is_rta_session) {
        CDEBUG_LOG("rta cust[%u] skip original update_device.", _custid);
        return;
    }
    if (_need_update) {
        update_device();
    }
}

int ExRtSession::parse_bdrp_response() {
    // 异常
    if (_bdrp_ctl.Failed()) {
        if (_bdrp_ctl.ErrorCode() == ECANCELED) {
            set_bdrp_status(pa::dsp::interface::JdrtInfo_BdrpStatus_CANCEL);
            CDEBUG_LOG("bdrp canceled");
        } else if (_bdrp_ctl.ErrorCode() == baidu::rpc::ERPCTIMEDOUT) {
            set_bdrp_status(pa::dsp::interface::JdrtInfo_BdrpStatus_TIMEOUT);
            CWARNING_LOG("call bdrp timeout");
        } else {
            set_bdrp_status(pa::dsp::interface::JdrtInfo_BdrpStatus_FAILED);
            CWARNING_LOG("call bdrp failed: %s", _bdrp_ctl.ErrorText().c_str());
        }
        return -1;
    }
    if (_bdrp_response.reply_size() != 1 || _bdrp_response.reply(0).is_error()) {
        set_bdrp_status(pa::dsp::interface::JdrtInfo_BdrpStatus_FAILED);
        CWARNING_LOG("bdrp reply error");
        return -1;
    }
    set_bdrp_status(pa::dsp::interface::JdrtInfo_BdrpStatus_SUCCESS);
    // 没有数据
    if (_bdrp_response.reply(0).is_nil()) {
        set_bdrp_no_data_bvar();
        _need_update = true;
        _need_rta_update = true;
        return 0;
    }
    // 数据类型错误
    if (!_bdrp_response.reply(0).is_string()) {
        CWARNING_LOG("bdrp reply bad response");
        // 错误的数据也认为是bdrp没有数据
        set_bdrp_no_data_bvar();
        _need_update = true;
        _need_rta_update = true;
        return 0;
    }
    // 解析数据
    _bdrp_resp = _bdrp_response.reply(0).data().as_string();
    return parse_cust_resp();
}

int ExRtSession::update_device() {
    if (!FLAGS_enable_pa_jd_updater) {
        return 0;
    }
    DeviceInfo di;
    if (update_device_core(di) != 0) {
        return -1;
    }
    ExrtDevUpdater::get_instance()->push(di);
    return 0;
}

int ExRtSession::update_rta_device(const pa::pdr::interface::RecProdList& rec_prod) {
    if (!FLAGS_enable_pa_jd_updater) {
        return 0;
    }
    DeviceInfo di;
    if (update_device_core(di) != 0) {
        return -1;
    }
    di.rec_prod_num = 0;
    int max_rec_prod = PD()->pa_ex_rt_conf->cust_conf(_ctx_idx).rta_rec_max_prod_num();
    for (int i = 0; i < rec_prod.outerids().size() && i < max_rec_prod && i < DeviceInfo::MAX_REC_PROD_NUM; ++i) {
        di.rec_prods[i] = rec_prod.outerids(i);
        ++di.rec_prod_num;
    }
    ExrtDevUpdater::get_instance()->push(di);
    return 0;
}

int ExRtSession::update_device_core(DeviceInfo& di) {
    std::string did;
    get_did(did);
    std::string key;
    get_did_flow_key(did, &key);
    if (g_switches_on(pa_rta_collect_ori_deviceid)) {
        std::string normalized_device_id;
        PA_CONTEXT_ASSIGN(normalized_device_id);
        snprintf(di.ori_id, DeviceInfo::MAX_ORI_ID_LEN, "%s", normalized_device_id.c_str());
        CDEBUG_LOG("pa set original deviceid[%s].", di.ori_id);
    }
    // id类型
    if (TD(_context->get_context()).aspreq_data.os_id == MOB_OS_ID_IPHONE) {
        switch (_did_type) {
            case DID_TYPE_IDFA_IMEI:
                di.type = pa::dsp::interface::IDFA;
                break;
            case DID_TYPE_MD5:
                di.type = pa::dsp::interface::IDFA_MD5;
                break;
            case DID_TYPE_BASE64:
                di.type = pa::dsp::interface::IDFA_MD5_B64;
                break;
            default:
                CFATAL_LOG("unsupport did type");
                return -1;
        }
    } else if (TD(_context->get_context()).aspreq_data.os_id == MOB_OS_ID_ANDROID) {
        switch (_did_type) {
            case DID_TYPE_IDFA_IMEI:
                if (g_switches_on(fix_dpa_deviceid_android)) {
                    if (TD(_context->get_context()).pa_is_use_oaid) {
                        di.type = pa::dsp::interface::OAID;
                        CDEBUG_LOG("update device id[%s] use oaid type[%lu]", did.c_str(), di.type);
                    } else {
                        di.type = pa::dsp::interface::IMEI;
                        CDEBUG_LOG("update device id[%s] use imei type[%lu]", did.c_str(), di.type);
                    }
                } else {
                    if (g_switches_on(dpa_support_oaid) && TD(_context->get_context()).pa_is_only_oaid) {
                        di.type = pa::dsp::interface::OAID;
                        CDEBUG_LOG("update device id[%s] only oaid type[%lu]", did.c_str(), di.type);
                    } else {
                        di.type = pa::dsp::interface::IMEI;
                        CDEBUG_LOG("update device id[%s] only imei type[%lu]", did.c_str(), di.type);
                    }
                }
                break;
            case DID_TYPE_MD5:
                if (g_switches_on(fix_dpa_deviceid_android)) {
                    if (TD(_context->get_context()).pa_is_use_oaid) {
                        di.type = pa::dsp::interface::OAID_MD5;
                        CDEBUG_LOG("update device id[%s] use oaid_md5 type[%lu]", did.c_str(), di.type);
                    } else {
                        di.type = pa::dsp::interface::IMEI_MD5;
                        CDEBUG_LOG("update device id[%s] use imei_md5 type[%lu]", did.c_str(), di.type);
                    }
                } else {
                    if (g_switches_on(dpa_support_oaid) && TD(_context->get_context()).pa_is_only_oaid) {
                        di.type = pa::dsp::interface::OAID_MD5;
                        CDEBUG_LOG("update device id[%s] only oaid_md5 type[%lu]", did.c_str(), di.type);
                    } else {
                        di.type = pa::dsp::interface::IMEI_MD5;
                        CDEBUG_LOG("update device id[%s] only imei_md5 type[%lu]", did.c_str(), di.type);
                    }
                }
                break;
            case DID_TYPE_BASE64:
                if (g_switches_on(fix_dpa_deviceid_android)) {
                    if (TD(_context->get_context()).pa_is_use_oaid) {
                        di.type = pa::dsp::interface::OAID_MD5_B64;
                        CDEBUG_LOG("update device id[%s] use oaid_md5_b64 type[%lu]", did.c_str(), di.type);
                    } else {
                        di.type = pa::dsp::interface::IMEI_MD5_B64;
                        CDEBUG_LOG("update device id[%s] use imei_md5_b64 type[%lu]", did.c_str(), di.type);
                    }
                } else {
                    if (g_switches_on(dpa_support_oaid) && TD(_context->get_context()).pa_is_only_oaid) {
                        di.type = pa::dsp::interface::OAID_MD5_B64;
                        CDEBUG_LOG("update device id[%s] only oaid_md5_b64 type[%lu]", did.c_str(), di.type);
                    } else {
                        di.type = pa::dsp::interface::IMEI_MD5_B64;
                        CDEBUG_LOG("update device id[%s] only imei_md5_b64 type[%lu]", did.c_str(), di.type);
                    }
                }
                break;
            default:
                CFATAL_LOG("unsupport did type");
                return -1;
        }
    } else {
        CWARNING_LOG("unsupport device type");
        return -1;
    }
    CDEBUG_LOG("update device id[%s] type[%lu]", did.c_str(), di.type);
    strncpy(di.id, did.c_str(), DeviceInfo::MAX_ID_LEN);
    strncpy(di.key, key.c_str(), DeviceInfo::MAX_ID_LEN);
    di.sign = create_sign_fs64(did);
    di.jd_flow_type = _context->get_exrt_resp().jd_flow_type;
    di.last_update_time = _last_update_time;
    di.idea_binding_size = _feature_binding_size;
    // 加入设备号预测所需特征
    di.install_jd = 0;
    di.gs_activity = 0;
    di.exp_id = 0;
    di.cust_id = _custid;

    const aspreq_data_t& aspreq = TD(_context->get_context()).aspreq_data;
    // 京东广告部请求中添加ip信息
    if (g_switches_on(enable_pa_bdrp_jd_new_interface) && 
            PD()->pa_ex_rt_conf->cust_conf(_ctx_idx).enable_ip_transfer() > 0) {
        if (strlen(aspreq.user_ip_str) != 0) {
            snprintf(di.ip, INET_ADDRSTRLEN, "%s", aspreq.user_ip_str);
            CDEBUG_LOG("update user ipv4[%s].", di.ip);
        } else if (strlen(aspreq.user_ipv6_str) != 0) {
            snprintf(di.ip, INET6_ADDRSTRLEN, "%s", aspreq.user_ipv6_str);
            CDEBUG_LOG("update user ipv6[%s].", di.ip);
        }
    }
    if (g_switches_on(enable_pa_rta_support_sid)) {
        di.sid = aspreq.qid_64;
        CDEBUG_LOG("rta di add sid[%lu].", di.sid);
    }

    if (g_switches_on(enable_exrt_pass_extra_info) && 
        PD()->pa_ex_rt_conf->cust_conf(_ctx_idx).exrt_custid() 
            == static_cast<uint32_t>(pa::dsp::interface::EXRT_CUST_JD)) {
        di.media_id = aspreq.media_id;
        di.src_id = aspreq.src_id[0];
        if (g_switches_on(bundle_id_use_plaintext)) {
            snprintf(di.app_identifier_md5, NORMAL_BUFFER_LEN, "%s", aspreq.bundle_id);
            CDEBUG_LOG("di set bundle_id[%s]", di.app_identifier_md5);
        } else {
            snprintf(di.app_identifier_md5, NORMAL_BUFFER_LEN, "%s", aspreq.app_identifier_md5);
        }
        CDEBUG_LOG("di set media_id[%lu], src_id[%lu], bundleid_md5[%s].", 
            di.media_id, di.src_id, di.app_identifier_md5);
        
        const std::string& encourage_srcids = PD()->global_params_conf->encourage_video_inside_srcids();
        if (is_src_in_config(encourage_srcids, aspreq.src_id[0])) {
            snprintf(di.tu, DeviceInfo::MAX_ID_LEN, "%s", aspreq.tu);
            CDEBUG_LOG("di.tu[%s] from aspreq.tu", di.tu);
        } else {
            snprintf(di.tu, DeviceInfo::MAX_ID_LEN, "%s", aspreq.chargelog[0].tu);
            CDEBUG_LOG("di.tu[%s] from aspreq.chargelog[0].tu", di.tu);
        }
        
        for (int i = 0; i < aspreq.iad_ex_list.size() && i < DeviceInfo::MAX_IAD_LEN; ++i) {
            di.installed_app_list[i] = aspreq.iad_ex_list[i];
            ++di.app_num;
            CDEBUG_LOG("di.installed_app_list[%d] add [%lu].", i, di.installed_app_list[i]);
        }
    }

    if (g_switches_on(pa_exrt_trans_oaid)) {
        if (aspreq.oaid[0] != '\0') {
            snprintf(di.oaid, DeviceInfo::MAX_ORI_ID_LEN, "%s", aspreq.oaid);
            CDEBUG_LOG("di.oaid[%s] from aspreq.oaid", di.oaid);
        }
        if (aspreq.oaid_md5[0] != '\0') {
            snprintf(di.oaid_md5, DeviceInfo::MAX_ID_LEN, "%s", aspreq.oaid_md5);
            CDEBUG_LOG("di.oaid_md5[%s] from aspreq.oaid_md5", di.oaid_md5);
        }
    }

    if (FLAGS_enable_pa_bdrp_split && g_switches_on(enable_pa_bdrp_split)) {
        di.bdrp_split = _bdrp_split;
        CDEBUG_LOG("rta cust[%lu] set bdrp split part[%lu].", _custid, _bdrp_split);
    }

    return 0;
}

bool ExRtSession::should_ignore() {
    if (!_is_activate) {
        CDEBUG_LOG("exrt ignore no activate");
        return true;
    }
    // 忽略空设备号
    std::string did;
    if (get_did(did) != 0 || did.empty()) {
        CDEBUG_LOG("exrt ignore no did");
        return true;
    }
    
    const PaAdSlotItem* pa_adslot_item = nullptr;
    PA_CONTEXT_ASSIGN(pa_adslot_item);
    if (pa_adslot_item == nullptr) {
        CFATAL_LOG("pa_adslot_item is nullptr");
        return true;
    }

    uint64_t did_sign = create_sign64(did);
    // 手百和联盟流量互斥
    if (pa_adslot_item->flow_type() == pa::dsp::interface::BES) {
        CDEBUG_LOG("custid:[%lu], flow_type[%u], did_sign[%lu], uv_percent[%u]", 
            _custid, (uint32_t) pa_adslot_item->flow_type(), did_sign, _bes_uv_percent);
        // bes
        if (did_sign % 100 >= _bes_uv_percent) {
            CDEBUG_LOG("exrt ignore bes uv[%s]", did.c_str());
            return true;
        }
    } else if (pa_adslot_item->flow_type() != pa::dsp::interface::BES) {
        CDEBUG_LOG("custid:[%lu], flow_type[%u], did_sign[%lu], uv_percent[%u]", 
            _custid, (uint32_t) pa_adslot_item->flow_type(), did_sign, _shoubai_uv_percent);
        // not bes
        if (did_sign % 100 >= _shoubai_uv_percent) {
            CDEBUG_LOG("exrt ignore shoubai uv[%s]", did.c_str());
            return true;
        }
    }

    CDEBUG_LOG("did[%s] not skip bdrp", did.c_str());
    return false;
}

void ExRtSession::set_bdrp_status(uint32_t status) {
    _bdrp_status = status;
    switch (status) {
        case pa::dsp::interface::JdrtInfo_BdrpStatus_SUCCESS:
            WINDOW_AVG_BVAR(bdrp_fail_times_of_1000, _cmatch_id) << 0;
            WINDOW_AVG_BVAR(bdrp_cancel_times_of_1000, _cmatch_id) << 0;
            WINDOW_AVG_BVAR(bdrp_timeout_times_of_1000, _cmatch_id) << 0;
            break;
        case pa::dsp::interface::JdrtInfo_BdrpStatus_CANCEL:
            // 用户取消，不算fail
            WINDOW_ADDER_BVAR(bdrp_cancel_times, _cmatch_id) << 1;
            WINDOW_AVG_BVAR(bdrp_cancel_times_of_1000, _cmatch_id) << 1000;
            WINDOW_AVG_BVAR(bdrp_fail_times_of_1000, _cmatch_id) << 0;
            WINDOW_AVG_BVAR(bdrp_timeout_times_of_1000, _cmatch_id) << 0;
            break;
        case pa::dsp::interface::JdrtInfo_BdrpStatus_TIMEOUT:
            // 超时，属于fail
            WINDOW_ADDER_BVAR(bdrp_timeout_times, _cmatch_id) << 1;
            WINDOW_AVG_BVAR(bdrp_timeout_times_of_1000, _cmatch_id) << 1000;
            WINDOW_AVG_BVAR(bdrp_cancel_times_of_1000, _cmatch_id) << 0;
            WINDOW_ADDER_BVAR(bdrp_fail_times, _cmatch_id) << 1;
            WINDOW_AVG_BVAR(bdrp_fail_times_of_1000, _cmatch_id) << 1000;
            break;
        case pa::dsp::interface::JdrtInfo_BdrpStatus_FAILED:
            // 超时以外的fail
            WINDOW_ADDER_BVAR(bdrp_fail_times, _cmatch_id) << 1;
            WINDOW_AVG_BVAR(bdrp_fail_times_of_1000, _cmatch_id) << 1000;
            WINDOW_AVG_BVAR(bdrp_timeout_times_of_1000, _cmatch_id) << 0;
            WINDOW_AVG_BVAR(bdrp_cancel_times_of_1000, _cmatch_id) << 0;
            break;
        default:
            break;
    }
}

void ExRtSession::set_bdrp_no_data_bvar() {
    WINDOW_EXRT_AVG_BVAR(_custid, bdrp_no_data_of_100, _cmatch_id) << 100;
    WINDOW_EXRT_AVG_BVAR(_custid, bdrp_data_updated_of_100, _cmatch_id) << 0;
    WINDOW_EXRT_AVG_BVAR(_custid, bdrp_data_expired_of_100, _cmatch_id) << 0;
    WINDOW_EXRT_AVG_BVAR(_custid, bdrp_data_invalid_of_100, _cmatch_id) << 0;
}

void ExRtSession::set_bdrp_data_updated_bvar() {
    WINDOW_EXRT_AVG_BVAR(_custid, bdrp_no_data_of_100, _cmatch_id) << 0;
    WINDOW_EXRT_AVG_BVAR(_custid, bdrp_data_updated_of_100, _cmatch_id) << 100;
    WINDOW_EXRT_AVG_BVAR(_custid, bdrp_data_expired_of_100, _cmatch_id) << 0;
    WINDOW_EXRT_AVG_BVAR(_custid, bdrp_data_invalid_of_100, _cmatch_id) << 0;
}

void ExRtSession::set_bdrp_data_expired_fail_bvar() {
    WINDOW_EXRT_AVG_BVAR(_custid, bdrp_no_data_of_100, _cmatch_id) << 0;
    WINDOW_EXRT_AVG_BVAR(_custid, bdrp_data_updated_of_100, _cmatch_id) << 0;
    WINDOW_EXRT_AVG_BVAR(_custid, bdrp_data_expired_of_100, _cmatch_id) << 100;
    WINDOW_EXRT_AVG_BVAR(_custid, bdrp_data_invalid_of_100, _cmatch_id) << 0;
}

void ExRtSession::set_bdrp_data_invalid_bvar() {
    WINDOW_EXRT_AVG_BVAR(_custid, bdrp_no_data_of_100, _cmatch_id) << 0;
    WINDOW_EXRT_AVG_BVAR(_custid, bdrp_data_updated_of_100, _cmatch_id) << 0;
    WINDOW_EXRT_AVG_BVAR(_custid, bdrp_data_expired_of_100, _cmatch_id) << 0;
    WINDOW_EXRT_AVG_BVAR(_custid, bdrp_data_invalid_of_100, _cmatch_id) << 100;
}

char* ExRtSession::get_log(char *logbuf) {
    std::string did;
    if (get_did(did) != 0 || did.empty()) {
        logbuf += snprintf(logbuf, MAX_DEBUG_LEN, "");
    } else {
        // [ did | bdrp_status | dt | idea_size ]
        logbuf += snprintf(logbuf, MAX_DEBUG_LEN, "%s|%u|%lu|%u",
                        did.c_str(),
                        _bdrp_status,
                        _update_dt,
                        _feature_binding_size);
    }
    return logbuf;
}

void ExRtSession::Run() {
    _bdrp_done = true;
    _bdrp_timer.stop();
    LATENCY_BVAR(bdrp, _cmatch_id) << _bdrp_timer.u_elapsed();
    return bdrp_callback();
}

int ExRtSessionJD::parse_cust_resp() {
    feed::JdRtInfo& info = _context->get_exrt_resp().jdrt_info;
    if (!info.ParseFromArray(_bdrp_resp.c_str(), _bdrp_resp.size())) {
        // 数据解析失败
        CWARNING_LOG("bdrp reply parse message failed");
        set_bdrp_no_data_bvar();
        _need_update = true;
        return 0;
    }
    if (com_log_enabled(COMLOG_DEBUG)) {
        CDEBUG_LOG("bdrp reply parse message success[%s]", info.ShortDebugString().c_str());
    }

    _last_update_time = info.last_update_time();
    _update_dt = ::time(NULL) - _last_update_time;
    _feature_binding_size = info.idea_list().size();

    WINDOW_EXRT_AVG_BVAR(_custid, bdrp_data_dt, _cmatch_id) << _update_dt;
    if (_update_dt >= _expired_time) {
        _need_update = true;
        if (_update_dt <= _invalid_time) {
            set_bdrp_data_expired_fail_bvar();
        }
    } else {
        set_bdrp_data_updated_bvar();
    }
    if (_update_dt <= _invalid_time) {
        WINDOW_EXRT_AVG_BVAR(_custid, bdrp_fea_list_size, _cmatch_id) << _feature_binding_size;
        _context->get_exrt_resp().jdrt_status = PA_BDRP_SUCC;
    } else {
        _context->get_exrt_resp().jdrt_status = PA_BDRP_TIMEOUT;
        set_bdrp_data_invalid_bvar();
    }
    return 0;
}

int ExRtSessionJDM::parse_cust_resp() {
    feed::OuteridJDMResp& resp = _context->get_exrt_resp().jdm_resp;
    if (!resp.ParseFromArray(_bdrp_resp.c_str(), _bdrp_resp.size())) {
        // 数据解析失败
        CWARNING_LOG("bdrp reply parse message failed");
        set_bdrp_no_data_bvar();
        _need_update = true;
        return 0;
    }
    if (resp.has_product_bid_ratio()) {
        _context->get_exrt_resp().jdm_crowd_bid_ratio = resp.product_bid_ratio();
        CDEBUG_LOG("set jdm bid ratio[%f]", _context->get_exrt_resp().jdm_crowd_bid_ratio);
    }

    if (com_log_enabled(COMLOG_DEBUG)) {
        CDEBUG_LOG("bdrp reply parse message success[%s]", resp.ShortDebugString().c_str());
    }

    _last_update_time = resp.last_update_time();
    _update_dt = ::time(NULL) - _last_update_time;
    _feature_binding_size = resp.outerid_list().size();
    if (_update_dt >= _expired_time) {
        _need_update = true;
        if (_update_dt <= _invalid_time) {
            set_bdrp_data_expired_fail_bvar();
        }
    } else {
        set_bdrp_data_updated_bvar();
    }
    
    WINDOW_EXRT_AVG_BVAR(_custid, bdrp_data_dt, _cmatch_id) << _update_dt;
    if (_update_dt <= _invalid_time) {
        WINDOW_EXRT_AVG_BVAR(_custid, bdrp_fea_list_size, _cmatch_id) << _feature_binding_size;
        _context->get_exrt_resp().jdm_status = PA_BDRP_SUCC;
        parse_recommend_resp(resp);
    } else {
        _context->get_exrt_resp().jdm_status = PA_BDRP_TIMEOUT;
        set_bdrp_data_invalid_bvar();
    }
    return 0;
}

int ExRtSessionJDM::parse_recommend_resp(const feed::OuteridJDMResp& resp) {
    // 有商品返回，不走推荐逻辑
    if (_feature_binding_size > 0) {
        if (resp.has_crowd_id()) {
            _context->get_exrt_resp().jdm_crowd_tag = resp.crowd_id();
            CDEBUG_LOG("parse targeting crowd tag[%llu] from jdm response.", resp.crowd_id());
        } else {
            _context->get_exrt_resp().jdm_crowd_tag = PD()->pa_ex_rt_conf->virtual_crowd_of_jdm();
            CDEBUG_LOG("use default tag[%llu] as targeting crowd.", _context->get_exrt_resp().jdm_crowd_tag);
        }
    }
    return 0;
}

int ExRtSessionAli1688::parse_cust_resp() {
    feed::Tag1688Resp& tags = _context->get_exrt_resp().bdrp_1688_tags;
    if (!tags.ParseFromArray(_bdrp_resp.c_str(), _bdrp_resp.size())) {
        // 数据解析失败
        CWARNING_LOG("bdrp reply parse message failed");
        set_bdrp_no_data_bvar();
        _need_update = true;
        return 0;
    }
    if (com_log_enabled(COMLOG_DEBUG)) {
        CDEBUG_LOG("bdrp reply parse message success[%s]", tags.ShortDebugString().c_str());
    }

    _last_update_time = tags.last_update_time();
    _update_dt = ::time(NULL) - _last_update_time;
    _feature_binding_size = tags.tag_list().size();
    if (_update_dt >= _expired_time) {
        _need_update = true;
        if (_update_dt <= _invalid_time) {
            set_bdrp_data_expired_fail_bvar();
        }
    } else {
        set_bdrp_data_updated_bvar();
    }
    WINDOW_EXRT_AVG_BVAR(_custid, bdrp_data_dt, _cmatch_id) << _update_dt;
    if (_update_dt <= _invalid_time) {
        WINDOW_EXRT_AVG_BVAR(_custid, bdrp_fea_list_size, _cmatch_id) << _feature_binding_size;
        _context->get_exrt_resp().bdrp_1688_status = PA_BDRP_SUCC;
    } else {
        _context->get_exrt_resp().bdrp_1688_status = PA_BDRP_TIMEOUT;
        set_bdrp_data_invalid_bvar();
    }
    return 0;
}

void RTASession::init(ExRtContext *context, uint32_t ctx_idx) {
    ExRtSession::init(context, ctx_idx);
    _is_rta_session = true;
}

int RTASession::parse_cust_resp() {
    if (!g_switches_on(enable_pa_rta_trigger)) {
        return 0;
    }
    if (_custid < EXRT_CUST_NUM || _custid >= EXRT_CUST_NUM + MAX_RTA_CUST_NUM) {
        CFATAL_LOG("illegal rta custid[%d][%u][%u]", _custid, EXRT_CUST_NUM, MAX_RTA_CUST_NUM);
        return -1;
    }
    RtaResponse& rta_resp = _context->get_exrt_resp().rta_resp_vec[_custid - EXRT_CUST_NUM].first;
    feed::RTAResp& info = rta_resp.info;
    if (!info.ParseFromArray(_bdrp_resp.c_str(), _bdrp_resp.size())) {
        // 数据解析失败
        CWARNING_LOG("bdrp reply parse message failed");
        set_bdrp_no_data_bvar();
        _need_rta_update = true;
        return 0;
    }
    info.set_cust_id(_custid);
    parse_res(rta_resp);
    if (com_log_enabled(COMLOG_DEBUG)) {
        CDEBUG_LOG("bdrp reply parse message success[%s]", info.ShortDebugString().c_str());
    }

    _last_update_time = info.last_update_time();
    _update_dt = ::time(NULL) - _last_update_time;
    if (_update_dt >= _expired_time) {
        _need_rta_update = true;
        if (_update_dt <= _invalid_time) {
            set_bdrp_data_expired_fail_bvar();
        }
    } else {
        set_bdrp_data_updated_bvar();
    }
    if (_update_dt <= _invalid_time) {
        _context->get_exrt_resp().rta_resp_vec[_custid - EXRT_CUST_NUM].second = PA_BDRP_SUCC;
    } else {
        _context->get_exrt_resp().rta_resp_vec[_custid - EXRT_CUST_NUM].second = PA_BDRP_TIMEOUT;
        set_bdrp_data_invalid_bvar();
    }
    info.set_need_rta_update(_need_rta_update);
    return 0;
}

void RTASession::parse_res(RtaResponse& rta_resp) {
    auto& info = rta_resp.info;
    auto& rta_outerids = rta_resp.rta_outerids;
    int pid_lists_size = info.pid_lists().size();
    CDEBUG_LOG("cust[%u], total[%d] pid lists.", _custid, pid_lists_size);
        
    int cust_outerid_cnt = 0;
    // 填充客户商品
    for (int idx = 0; idx < pid_lists_size; ++idx) {
        cust_outerid_cnt += info.pid_lists(idx).pid_list().size();
        for (const auto& prod : info.pid_lists(idx).pid_list()) {
            int priority = info.pid_lists(idx).has_priority() ? info.pid_lists(idx).priority() : 0;
            RTAOuterid outerid(prod.id(), prod.score(), priority);
            rta_outerids.insert(outerid);
            CDEBUG_LOG("cust[%u], add cust outerid[%lu] prority[%d].", _custid, prod.id(), priority);
        }
    }
    // 填充推荐商品
    int rec_outerid_cnt = info.rec_prod().size();
    for (const auto& prod : info.rec_prod()) {
        RTAOuterid outerid(prod.id());
        rta_outerids.insert(outerid);
        CDEBUG_LOG("cust[%u], add rec outerid[%lu].", _custid, prod.id());
    }
    CDEBUG_LOG("cust[%u] total [%d]outerids [%d]rec outerids.", _custid, cust_outerid_cnt, rec_outerid_cnt);
    // 解析广告RTA相关信息
    // TODO 暂时没用到，先不迁移 by zhongxiaocheng
}

} // namespace feed
} // namespace feedas
