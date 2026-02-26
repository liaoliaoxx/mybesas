#include "pa_bdrp_context.h"
#include "pa_pre_process_module.h"
#include "pa_bdrp_process_module.h"
#include <json_to_pb.h>
#include <time.h>
#include "jd_rt.pb.h"
#include "pa_bdrp_device_updater.h"
#include "pa_dict.pb.h"

namespace feed {
namespace feedas {

int ExrtResponse::init() {
    rta_resp_vec.clear();
    for (auto idx = 0; idx < MAX_RTA_CUST_NUM; idx++) {
        RtaResponse rta_resp; // deep copy
        rta_resp_vec.push_back(std::make_pair(rta_resp, PA_BDRP_MISS));
        CDEBUG_LOG("add %u rta_resp succ", idx);
    }
    
    return 0;
}

void ExrtResponse::reset() {

    jd_flow_type = (pa::dsp::interface::JdFlowType)0;
    PROTOBUF_CLEAR(feed::JdRtInfo, jdrt_info);
    jdrt_status = PA_BDRP_MISS;
    PROTOBUF_CLEAR(feed::OuteridJDMResp, jdm_resp);
    jdm_crowd_tag = 0;
    jdm_crowd_bid_ratio = 0.0;
    jdm_outerids.clear();
    jdm_status = PA_BDRP_MISS;
    PROTOBUF_CLEAR(feed::Tag1688Resp, bdrp_1688_tags);
    bdrp_1688_status = PA_BDRP_MISS;
    for(auto idx = 0; idx < rta_resp_vec.size(); idx++) {
        if (rta_resp_vec[idx].second != PA_BDRP_MISS) {
            rta_resp_vec[idx].first.clear();
            rta_resp_vec[idx].second = PA_BDRP_MISS;
        }
    }

}

int ExRtContext::init() {
    // session init
    _sess_jd.init(this, static_cast<uint32_t>(pa::dsp::interface::EXRT_CUST_JD));
    _sess_ali1688.init(this, static_cast<uint32_t>(pa::dsp::interface::EXRT_CUST_1688));
    _sess_jdm.init(this, static_cast<uint32_t>(pa::dsp::interface::EXRT_CUST_JDM));
    
    // rta session init
    for (int i = 0 ; i < MAX_RTA_CUST_NUM; ++i) {
        _rta_session[i].init(this, EXRT_CUST_NUM + i);
    }

    if (_exrt_resp.init() != 0) {
        CWARNING_LOG("init exrt_response failed");
        return -1;
    }
    
    // data init

    CDEBUG_LOG("ExRtContext init succ");

    return 0;
}

int ExRtContext::reset() {
    // session reset
    _sess_jd.reset();
    _sess_ali1688.reset();
    _sess_jdm.reset();
    _context = nullptr;
    _exrt_cust_num = 0;
    for (int i = 0; i < EXRT_CUST_NUM + MAX_RTA_CUST_NUM; ++i) {
        _vir_sess[i]->reset();
    }

    _exrt_resp.reset();

    return 0;
}

int ExRtContext::start_request() {
    _exrt_cust_num = PD()->pa_ex_rt_conf->cust_conf_size();
    if (_exrt_cust_num > EXRT_CUST_NUM + MAX_RTA_CUST_NUM) {
        CFATAL_LOG("exrt conf cust num[%d][%u] exceed max limit", _exrt_cust_num, EXRT_CUST_NUM + MAX_RTA_CUST_NUM);
        return -1;
    }
    for (uint32_t i = 0; i < _exrt_cust_num; ++i) {
        auto &sess = *_vir_sess[i];
        if (sess.start_request() != 0) {
            return -1;
        }
    }
    return 0;
}

void ExRtContext::wait_for_response() {
    for (uint32_t i = 0; i < _exrt_cust_num; ++i) {
        auto &sess = *_vir_sess[i];
        sess.wait_for_response();
    }
}

void ExRtContext::cancel_request() {
    for (uint32_t i = 0; i < _exrt_cust_num; ++i) {
        auto &sess = *_vir_sess[i];
        sess.cancel_request();
    }
}

const char* ExRtContext::get_log() {
    char *logbuf = _pft_log;
    for (uint32_t i = 0; i < _exrt_cust_num; ++i) {
        auto &sess = *_vir_sess[i];
        if (logbuf != _pft_log) {
            *logbuf = '|';
            ++logbuf;
        }
        logbuf = sess.get_log(logbuf);
    }
    return _pft_log;
}

uint32_t ExRtContext::get_bdrp_status(pa::dsp::interface::ExrtCust custid) {
    if (custid >= EXRT_CUST_NUM + MAX_RTA_CUST_NUM) {
        CFATAL_LOG("custid[%u] exceed max cust num[%u].", custid, EXRT_CUST_NUM + MAX_RTA_CUST_NUM);
        return 0;
    }
    return _vir_sess[static_cast<uint32_t>(custid)]->get_bdrp_status();
}

} // namespace feed
} // namespace feedas
