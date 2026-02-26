#pragma once

#include <openssl/evp.h>
#include "remix_pub.h"
#include "upstream_base_module.h"
#include "data_manager_module.h"
#include "feedas_process_data.h"
#include "feedas_defines.h"
#include "feedas_gflags.h"
#include "pa_bdrp_context.h"
#include "pa_predictor_guard.h"
#include "tear_predictor.h"
#include "pa_rt_tag_channel.h"
#include "feedpat_common.pb.h"
#include "pa_common_types.pb.h"
#include "pds_common.pb.h"
#include "pa_dict.pb.h"

namespace feed {
namespace feedas {

typedef uap::proto::dmp::UserFeature::UserProfile::
            ProfileTag::OpenidProperty OpenidProperty;

void add_user_intention_to_pat_request(const std::vector<UserIntentionItem>& user_intention_list, 
    im::feedpat::interface::AsTransData* trans_data, const std::string& type_info);

#define ADD_USER_PROFILE_TO_SESSION(q_ctx, userProfile) \
    if (!userProfile.has_tag_id() || userProfile.tag_id() == 0) { \
        continue; \
    } \
    if (black_rt_tag.seek(userProfile.tag_id())) { \
        continue; \
    } \
    do { \
        rt_tag_chans.add_rt_tag(q_ctx, userProfile); \
    } while (0);

class PaRequestCtx {
public:
    bool is_valid_pa_flow;
    bool is_valid_store_flow;
    uint64_t src_id;
    uint64_t cmatch_id;
    pa::dsp::interface::AdType ad_type;
    uint32_t external_flow_type;
    uint32_t flow_type;
    uint32_t app_type;
   
    uint64_t curr_time_hour;
    uint64_t curr_timestamp;

    bool enable_pds_random_comp;
    bool enable_content_product_filter;

    std::set<uint32_t> enable_inner_matchtype_set;

    void clear();
};

class PaPreProcessProcData : public im::remix::ModBaseProcData {
public:
    virtual int initialize(const im::remix::RemixConfUnit* module_conf_unit) {
        CTRACE_LOG("pa_pre_process proc data initialize");
        return 0;
    }

}; // class PaPreProcessProcData

class PaPreProcessQueryCtx : public im::remix::ModBaseQueryContext {
    const static size_t MAX_BLACK_RT_CAPACITY = 1024;

public:
    virtual int init_context() {
        if (FLAGS_enable_pa_pre_process) {
            ex_rt.init();
            evp_ctx = EVP_MD_CTX_create();
            black_rt_tag.init(MAX_BLACK_RT_CAPACITY);
            rt_tag_chans.init(this);
            clear();
        }

        CDEBUG_LOG("pa_pre_process query ctx init context succ");
        return 0;
    }

    virtual int clear();
    
    void record_notice_log(im::remix::QueryContext* q_ctx);
    // 添加监控项
    void record_monitor_items(im::remix::QueryContext* qctx);

    bool is_valid_pa_flow() const {
        return pa_adslot_item != NULL && request_ctx.is_valid_pa_flow;
    }
    
    bool is_valid_store_flow() const {
        return store_adslot_item != NULL && request_ctx.is_valid_store_flow;
    }
public:
    int build_request_ctx(im::remix::QueryContext* q_ctx);

    int parse_pre_dmp_info(im::remix::QueryContext* q_ctx);

    int parse_freq_ctl_product(im::remix::QueryContext* q_ctx);
    int kt_fea_sort(im::remix::QueryContext* q_ctx);
    int parse_post_dmp_info(im::remix::QueryContext* q_ctx);

    void insert_tag_stra(const uint64_t tagid, const uint64_t straid) {
        auto iter = tag_source_map.find(tagid);
        if (iter == tag_source_map.end()) {
            tag_source_map[tagid] = straid;
        } else {
            tag_source_map[tagid] = tag_source_map[tagid] | straid;
        }
    };

    void insert_rt_feature(pa::dsp::interface::Feature* feature);

    const PaAdSlotItem* pa_adslot_item = nullptr;
    const PaAdSlotItem* store_adslot_item = nullptr;

    PaRequestCtx request_ctx;

    // bdrp 相关
    ExRtContext ex_rt;
    EVP_MD_CTX* evp_ctx = nullptr; // 加密用
    std::string normalized_device_id;
    std::string md5_device_id;
    std::string base64_device_id;
    // pdsq相关
    bool is_request_pdsuserq;
    PredictorGuard predictor_guard;
    std::vector<float> pdsq_user_vector;
   
    // 用户特征
    // dmp获取的keyword特征
    std::vector<pa::dsp::interface::KtFeature*> keyword_feature_list;
    // 下发给pafeedbs的keyword特征，采样
    std::vector<pa::dsp::interface::KtFeature*> epvr_keyword_feature_list;
    // intent package 特征，feedas 从 feedcsng 获取并透传
    std::vector<pa::dsp::interface::IntentPackageInfo*> intent_package_list;
    // intent keyword 特征，feedas 从 xbox 获取并透传
    std::vector<pa::dsp::interface::IntentPackageInfo*> intent_keyword_list;
    // 历史搜索词特征
    std::vector<pa::dsp::interface::IntentInfo*> search_keyword_list;
    // oris 兴趣特征
    std::vector<pa::dsp::interface::InterestInfo*> ori_interests_list;
    // dmp获取的it特征
    std::vector<pa::dsp::interface::Feature*> it_feature_list;
    // dmp获取的eris兴趣特征
    std::vector<uint64_t> eris_it_list;
    // rt
    std::vector<pa::dsp::interface::Feature*> rt_feature_list;
    // crowd
    std::vector<pa::pds::interface::Feature*> crowd_feature_list;

    // // tagid -> 人群来源
    std::unordered_map<uint64_t, uint64_t> tag_source_map;
    // 只有RT商品定向广告会使用该数据
    // value为timestamp 和 weight, key 是人群tag
    std::map<uint64_t, std::pair<uint32_t, uint64_t> > crowd_tag_time_weight_map;

    std::map<uint64_t, const OpenidProperty*> rt_feas_map;
    
    // 用于携程at_rt 人群id一致判断，可能会下移，暂时无用
    std::unordered_map<uint64_t, std::unordered_set<uint64_t>> goodid_tagids_map;
    
    // 去重 rtid
    std::unordered_set<uint64_t> dedup_rt_ids;
    // rt tag去重，并记录tag在_rt_feature_list中对应的位置
    std::unordered_map<uint64_t, size_t> rt_tag_idx_map;
    // 重定向过滤tag
    base::FlatSet<uint64_t> black_rt_tag;

    RtTagChannels<PaPreProcessQueryCtx> rt_tag_chans;
private:
    void get_curr_time();

    int parse_rt_filter(im::remix::QueryContext* q_ctx,
            const std::vector<kaiwu::kaiwu4nad::UserProfile>& pa_user_profile);
    bool enable_inner_matchtype(uint32_t inner_matchtype);
    int trigger_rt_feature(im::remix::QueryContext* q_ctx,
            const std::vector<kaiwu::kaiwu4nad::UserProfile>& pa_user_profile);
}; // class PaPreProcessQueryCtx

class PaPreProcessModule : public im::remix::UpstreamBaseModule {
public:
    PaPreProcessModule(const std::string& identifier): UpstreamBaseModule(identifier) {}

    DECLEAR_MODULE_PROC_DATA(PaPreProcessProcData)
    DECLEAR_MODULE_QUERY_CONTEXT(PaPreProcessQueryCtx)

    virtual im::remix::remix_ret_t register_conf();
    virtual im::remix::remix_ret_t register_dict();
    virtual im::remix::remix_ret_t init_monitor_item();
    virtual im::remix::remix_ret_t record_debugpf_info(
            im::remix::Environment* env, im::remix::QueryContext* q_ctx);

public:
    virtual im::remix::remix_ret_t prepare_request(im::remix::Environment* env, im::remix::QueryContext* q_ctx);
    virtual im::remix::remix_ret_t handle_response(im::remix::Environment* env, im::remix::QueryContext* q_ctx);
    virtual bool should_ignore(im::remix::Environment* env, im::remix::QueryContext* ctx);
    virtual int expect_run_time();

// not use
public:
    virtual im::remix::remix_ret_t create_rpc_channel(im::remix::Environment *env, im::remix::QueryContext *q_ctx) {
        return im::remix::REMIX_GO_ON;
    }
    virtual im::remix::remix_ret_t send_request(im::remix::QueryContext *q_ctx) {
        return im::remix::REMIX_GO_ON;
    }
    virtual im::remix::remix_ret_t wait_response(im::remix::QueryContext *q_ctx) {
        return im::remix::REMIX_GO_ON;
    }
    virtual void close_rpc_channel(im::remix::QueryContext *q_ctx) {}

private:
    int _encrypt_device_id(im::remix::QueryContext* q_ctx);
    void _normalize_device_id(im::remix::QueryContext* q_ctx);
    bool _parse_bes_device_id_type(im::remix::QueryContext* q_ctx);
    void _parse_device_id(im::remix::QueryContext* q_ctx);
    int _parse_md5_str_to_uint8(const std::string& device_id, int buf_len, unsigned char* buf);
}; 

} // namespace feedas
} // namespace feed
