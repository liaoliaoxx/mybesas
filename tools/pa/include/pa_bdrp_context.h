#pragma once

#include "remix_pub.h"
#include "pa_bdrp_session.h"
#include "pa_exrt_info.h"

/**
 * 关于ExRT如何新增一个广告主（与对应API）
 * (to be continue)
**/

namespace feed {
namespace feedas {

class ExrtResponse {
public:
    int init();
    void reset();

public:
    pa::dsp::interface::JdFlowType jd_flow_type;      // ExRT拆流量
    feed::JdRtInfo jdrt_info;
    PaBdrpStatus jdrt_status;
    feed::OuteridJDMResp jdm_resp;
    uint64_t jdm_crowd_tag = 0;
    float jdm_crowd_bid_ratio = 0.0;
    std::vector<feed::OuteridJDMResp_OuteridJDM> jdm_outerids;
    PaBdrpStatus jdm_status;
    feed::Tag1688Resp bdrp_1688_tags;
    PaBdrpStatus bdrp_1688_status;
    // rta
    std::vector<std::pair<RtaResponse, PaBdrpStatus>> rta_resp_vec;
};

class ExRtContext {
public:
    ExRtContext() {
        // 初始化session
        _vir_sess[static_cast<uint32_t>(pa::dsp::interface::EXRT_CUST_JD)] = &_sess_jd;
        _vir_sess[static_cast<uint32_t>(pa::dsp::interface::EXRT_CUST_1688)] = &_sess_ali1688;
        _vir_sess[static_cast<uint32_t>(pa::dsp::interface::EXRT_CUST_JDM)] = &_sess_jdm;
        for (int i = 0; i < MAX_RTA_CUST_NUM; ++i) {
            _vir_sess[EXRT_CUST_NUM + i] = &_rta_session[i];
        }
        _exrt_cust_num = 0;
    }
    virtual ~ExRtContext() {}
    int init();
    int reset();

public:
    int start_request();
    void wait_for_response();
    void cancel_request();
    const char* get_log();

    // 作为所有session结果的汇总，推荐使用每一个session的结果
    //uint32_t get_bdrp_status();
    uint32_t get_bdrp_status(pa::dsp::interface::ExrtCust custid);

public:
    inline ExRtSession *get_session(uint32_t custid) {
        if (custid < EXRT_CUST_NUM + MAX_RTA_CUST_NUM) {
            return _vir_sess[custid];
        }
        return NULL;
    }
    inline ExRtSession *get_session(pa::dsp::interface::ExrtCust custid) {
        return get_session(static_cast<uint32_t>(custid));
    }

    void set_context(im::remix::QueryContext* q_ctx) {
        _context = q_ctx;
    }

    im::remix::QueryContext* get_context() {
        return _context;
    }

    ExRtSession *get_vir_session(uint32_t custid) {
        if (custid < EXRT_CUST_NUM + MAX_RTA_CUST_NUM) {
            return _vir_sess[custid];
        }
        return nullptr;
    }

    ExrtResponse& get_exrt_resp() {
        return _exrt_resp;
    }
    
    const ExrtResponse& get_const_exrt_resp() const {
        return _exrt_resp;
    }
    
    int get_exrt_cust_num() const {
        return _exrt_cust_num;
    }
    
private:
    im::remix::QueryContext* _context = nullptr;

private:
    ExRtSession*                _vir_sess[EXRT_CUST_NUM + MAX_RTA_CUST_NUM];
    char                        _pft_log[ExRtSession::MAX_DEBUG_LEN * (EXRT_CUST_NUM + MAX_RTA_CUST_NUM)];
    ExrtResponse                _exrt_resp;

private:
    // session implement put here
    // implement
    ExRtSessionJD               _sess_jd;
    ExRtSessionAli1688          _sess_ali1688;
    ExRtSessionJDM              _sess_jdm;
    // 后续接口统一为RTA
    RTASession                  _rta_session[MAX_RTA_CUST_NUM];
    int _exrt_cust_num;
};

} // namespace feedas
} // namespace feed
