#pragma once

#include <baidu/rpc/channel.h>
#include <baidu/rpc/redis.h>
#include <set>
#include <stdlib.h>
#include <xbuiltin/DictV2.h>
#include "jd_rt.pb.h"
#include "pa_dict.pb.h"
#include "json_to_pb.h"
#include "feedas_utils.h"
#include "common.pb.h"
#include "pa_common_types.pb.h"
#include "pdr_common.pb.h"
#include "pa_bdrp_device_updater.h"
#include "pa_constants.h"
#include "feed_traffic.pb.h"
#include "pa_exrt_info.h"

namespace feed {
namespace feedas {

extern char EXRT_REC_OUTERID_DICT[];

#define AS_DEFINE_REF_ATTR(type, name) \
    public: \
        type& get_##name() { \
            return _##name; \
        } \
    private: \
        type _##name; \

#define AS_DEFINE_RDONLY_ATTR(type, name) \
    public: \
        const type& get_##name() const { \
            return _##name; \
        } \
    private: \
        type _##name; \

#define PA_CONTEXT_ASSIGN(item) \
    if (FLAGS_move_pa_bdrp_to_upin_phase && g_switches_on(move_pa_bdrp_to_upin_phase)) { \
        PaBdrpProcessQueryCtx* pa_bdrp_ctx = dynamic_cast<PaBdrpProcessQueryCtx*>( \
                GET_MODULE_CONTEXT(_context->get_context(), PaBdrpProcessModule)); \
        if (pa_bdrp_ctx == nullptr) { \
            CFATAL_LOG("pa_bdrp_ctx is nullptr"); \
        } else { \
            item = pa_bdrp_ctx->item; \
        } \
    } else { \
        PaPreProcessQueryCtx* pa_pre_ctx = dynamic_cast<PaPreProcessQueryCtx*>( \
                GET_MODULE_CONTEXT(_context->get_context(), PaPreProcessModule)); \
        if (pa_pre_ctx == nullptr) { \
            CFATAL_LOG("pa_pre_ctx is nullptr"); \
        } else { \
            item = pa_pre_ctx->item; \
        } \
    } \

class ExRtContext;

// 请求bdrp获取设备号绑定的创意列表，若数据过期则发起update
class ExRtSession : public google::protobuf::Closure {
public:
    ExRtSession() : _iadmask(0), _is_rta_session(false) {}
    virtual ~ExRtSession() {}
    virtual void init(ExRtContext *context, uint32_t ctx_idx);
    void reset();

    AS_DEFINE_RDONLY_ATTR(uint32_t, bdrp_status);
    // 客户返回的推荐tag列表，从中选取一个作为最终tag
    AS_DEFINE_REF_ATTR(std::set<uint64_t>, jdm_recommend_set);

public:
    // bdrp异步rpc callback
    virtual void Run();

public:
    // 由RequestMod发起请求
    int start_request();
    // 由FeedBsMod等待响应或取消请求
    void wait_for_response();
    void cancel_request();
    // 打印设备号绑定信息
    char* get_log(char *logbuf);
    bool need_rta_update() {
        return _need_rta_update;
    }
    bool need_ad_rta_update() {
        return _need_ad_rta_update;
    }
    void set_need_ad_rta_update(bool need_update) {
        _need_ad_rta_update = need_update;
    }
    // 陈旧的设备号（>4h）需要更新数据
    int update_device();
    // 更新RTA设备号(附带推荐商品)
    int update_rta_device(const pa::pdr::interface::RecProdList& rec_prod);
    int update_device_core(DeviceInfo& di);

protected:
    int make_bdrp_request();
    int parse_bdrp_response();
    void bdrp_callback();
    // 实验参数只在session thread内生效，异步rpc callback所在thread不能直接访问
    int eval_yacl_params();
    // 获取请求设备号
    int get_did(std::string& did);
    // 获取设备号与流量类型的键值
    void get_did_flow_key(const std::string& did, std::string* key);
    // 是否忽略该流量
    bool should_ignore();
    // 设置状态和bvar
    void set_bdrp_status(uint32_t status);
    // data统计是在success基础上，以下4种情况互斥
    void set_bdrp_no_data_bvar(); // 没有数据（也可能是bdrp自动清理了无效数据）
    void set_bdrp_data_updated_bvar(); // 数据最新（<4h）
    void set_bdrp_data_expired_fail_bvar(); // 数据过期 （>4h, <24h）
    void set_bdrp_data_invalid_bvar(); // 数据无效（>24h）

public:
    virtual int parse_cust_resp() {return 0;}

public:
    uint32_t get_feature_binding_size() {
        return _feature_binding_size;
    }

private:
    BaiduRpcClient _bdrp_client[MAX_RTA_CLUSTER_NUM];

protected:
    ExRtContext*                _context;
    bool                        _bdrp_done;
    baidu::rpc::CallId          _bdrp_cid;
    baidu::rpc::Controller      _bdrp_ctl;
    baidu::rpc::RedisRequest    _bdrp_request;
    baidu::rpc::RedisResponse   _bdrp_response;
    base::Timer                 _bdrp_timer;
    bool                        _need_update;
    // 是否需要针对商品rta更新
    bool                        _need_rta_update;
    // 是否需要针对广告rta更新
    bool                        _need_ad_rta_update;
    /** yacl params begin **/
    uint32_t                    _invalid_time;
    uint32_t                    _expired_time;
    uint32_t                    _did_type;
    uint32_t                    _bes_uv_percent;
    uint32_t                    _shoubai_uv_percent;
    /** yacl params end **/
    // 设备号关联信息
    uint64_t                    _last_update_time;
    uint64_t                    _update_dt;
    uint32_t                    _feature_binding_size;

    uint32_t                    _custid;
    uint32_t                    _ctx_idx;
    uint64_t                    _iadmask;
    uint32_t                    _is_activate;
    std::string                 _bdrp_resp;
    bool                        _is_rta_session;
    pa::dsp::utility::FeedCMatch _cmatch_id;
    uint32_t                    _bdrp_split;

public:
    inline std::string &bdrp_resp() {
        return _bdrp_resp;
    }

public:
    static const size_t         MAX_DEBUG_LEN = 4096;
};

class ExRtSessionJD : public ExRtSession {
public:
    virtual int parse_cust_resp();
};

class ExRtSessionAli1688 : public ExRtSession {
public:
    virtual int parse_cust_resp();
};

class ExRtSessionJDM : public ExRtSession {
public:
    virtual int parse_cust_resp();
private:
    int parse_recommend_resp(const feed::OuteridJDMResp& resp);
};

struct RtaResponse {
    feed::RTAResp info;
    std::set<RTAOuterid> rta_outerids;
public:
    void clear() {
        PROTOBUF_CLEAR(feed::RTAResp, info);
        rta_outerids.clear();
    }
};

class RTASession : public ExRtSession {
public:
    virtual void init(ExRtContext *context, uint32_t ctx_idx);
    virtual int parse_cust_resp();
private:
    void parse_res(RtaResponse& rta_res);
};

} // namespace feed
} // namespace feedas
