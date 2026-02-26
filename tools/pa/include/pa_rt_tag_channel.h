#pragma once

#include <set>
#include <unordered_set>
#include <dmp_service.pb.h>
#include <baidu/rpc/controller.h>
#include <base/containers/flat_map.h>
// #include <ei_transform_to_word.h>
#include <base/rand_util.h>
#include <math.h>
#include <base/strings/string_number_conversions.h>
#include <xbuiltin/DictV2.h>
#include "query_context.h"
#include "req_process_module.h"
#include "feedas_defines.h"
#include "feedas_utils.h"
#include "pa_constants.h"
#include "kaiwu4nad_service.pb.h"
#include "pa_common_types.pb.h"
#include "pa_dict.pb.h"

namespace feed {
namespace feedas {

typedef uap::proto::dmp::UserFeature::UserProfile::
            ProfileTag::OpenidProperty OpenidProperty;

/**
 * 用于分source控制下发给pafeedbs的rt tag的数量
 * 背景是上游dmp looklike tag过多，导致唯品会的自定义人群tag经常无法触发广告
 * 然而looklike tag每天贡献的收入与tag总量无性价比
 *
 * 结构：
 * RtTagChannels为入口，通过add_rt_tag和get_rt_tags对外暴露功能
 *
 * RtTagChannel是针对每一个source的tag队列，由RtTagChannels::_channels管理
 * RtTagChannel分低优和高优两个通道，目前通过RtTagCpmDict词表区分优先级
 * 高优的tag必然会被下发给pafeedbs，低优的tag下发的数量=当前通道配置的下发上限-高优的tag数量
 */

#define RT_CHANNEL_NUM (kaiwu::kaiwu4nad::UserProfile_OpenIDSource_OMNI + 1)

class SeekXbuiltinHelper {
public:
    static SeekXbuiltinHelper& instance() {
        static SeekXbuiltinHelper helper;
        return helper;
    }

    bool seek_rt_tag_cpm(uint32_t version, uint64_t fea_id, 
            feed::feedas::dict::RtTagCpmDict& tag_item);
    bool seek_rt_tag_cmatch_cpm(uint32_t version, uint64_t fea_id, uint32_t cmatch_id, 
            feed::feedas::dict::RtTagCmatchCpmDict& tag_item);
    bool seek_dmpid_to_it(uint64_t rt_fea_id,
            feed::feedas::dict::DmpidToIt& dmpid_to_it);
    bool seek_dmpid_to_eris_it(uint64_t rt_fea_id,
            feed::feedas::dict::DmpidToErisIt& dmpid_to_eris_it);
    bool seek_dmpid_map(uint64_t tag_id,
            feed::feedas::dict::DmpidMapDict& dmpid_map); 
};

template <typename T>
class RtTagChannels;

template <typename T>
class RtTagChannel {
private:
    typedef std::vector<pa::dsp::interface::Feature*> fea_list;
public:
    RtTagChannel() : _session(NULL), _chans(NULL) {}
    ~RtTagChannel() {
        _chans = NULL;
        _session = NULL;
    }
    void init(RtTagChannels<T> * chans, T * session) {
        _chans = chans;
        _session = session;
    }
    void reset() {
        _high_pri_list.clear();
        _low_pri_list.clear();
    }

public:
    int add_rt_tag(im::remix::QueryContext* q_ctx,
            uint64_t tag_id, uint32_t weight, uint64_t timestamp, 
            const ::google::protobuf::RepeatedPtrField< 
            OpenidProperty::PaProperty >* property = nullptr) {
        RESOURCE_POOL_CREATE_RETURN(q_ctx, p_rt_feature, pa::dsp::interface::Feature);
        p_rt_feature->set_id(tag_id);
        p_rt_feature->set_sign(tag_id);
        p_rt_feature->set_weight(weight);
        p_rt_feature->set_timestamp(timestamp);
        // 发送rt行为给bs
        if (nullptr != property) {
            for (const auto& item : *property) {
                p_rt_feature->add_bhv_type(item.bhv_type());
                CDEBUG_LOG("crowd[%llu] add rt bhv[%llu]", tag_id, item.bhv_type());
            }
        } else {
            CDEBUG_LOG("property is nullptr");
        }

        if (seek_cpm(p_rt_feature)) {
            _high_pri_list.push_back(p_rt_feature);
        } else {
            _low_pri_list.push_back(p_rt_feature);
        }

        return 0;
    }
    void add_rt_tag(im::remix::QueryContext* q_ctx, 
            uint64_t tag_id, uint32_t weight, uint64_t timestamp, uint64_t straid,
            const ::google::protobuf::RepeatedPtrField< 
            OpenidProperty::PaProperty >* property) {
        _session->insert_tag_stra(tag_id, straid);
        _session->crowd_tag_time_weight_map[tag_id] = std::make_pair(timestamp, weight);
        add_rt_tag(q_ctx, tag_id, weight, timestamp, property);
    }

    void collect_rt_tags(uint32_t num_limit) {
        sort(_high_pri_list.begin(), _high_pri_list.end(), 
            [=](pa::dsp::interface::Feature* x, pa::dsp::interface::Feature* y) -> bool{
                return x->weight() > y->weight();
            });
        insert_tag_to_session(_high_pri_list, _high_pri_list.size());
        int32_t low_pri_margin = num_limit - _high_pri_list.size();
        if (low_pri_margin > 0) {
            if (_low_pri_list.size() > static_cast<size_t>(low_pri_margin)) {
                CDEBUG_LOG("low pri margin: %d is smaller than low pri tags num: %zd",
                        low_pri_margin, _low_pri_list.size());
            }
            insert_tag_to_session(_low_pri_list, low_pri_margin);
        }
        CDEBUG_LOG("low pri margin: %d, high pri num: %zd, low pri num: %zd",
             low_pri_margin, _high_pri_list.size(), _low_pri_list.size());
    }

    void trigger_crowd_it_from_rttags(
            im::remix::QueryContext* q_ctx,
            std::unordered_set<uint64_t> &eris_it_dedup, 
            std::unordered_set<uint64_t> &it_dedup) {
        for (auto &p_rt_feature : _high_pri_list) {
            _session->trigger_crowd_it_from_rttags(
                    q_ctx, p_rt_feature->id(), eris_it_dedup, it_dedup);
        }
        for (auto &p_rt_feature : _low_pri_list) {
            _session->trigger_crowd_it_from_rttags(
                    q_ctx, p_rt_feature->id(), eris_it_dedup, it_dedup);
        }
    }
private:
    bool seek_cpm(pa::dsp::interface::Feature *fea) {
        // RT tag 按 cpm 进行排序
        // 查询tag的cpm 
        // 分cmatch查询tag的cpm
        feed::feedas::dict::RtTagCmatchCpmDict tag_item;
        if (SeekXbuiltinHelper::instance().
                seek_rt_tag_cmatch_cpm(_chans->_cpm_dict_version, 
                    fea->id(), _session->request_ctx.cmatch_id, tag_item)
                        == xbuiltin::RESULT_FOUND) {
            CDEBUG_LOG("version[%u] tag_id[%u] cmatch[%u] seek_cmatch_cpm[%u] succeed", 
                       _chans->_cpm_dict_version, fea->id(), _session->request_ctx.cmatch_id, 
                       tag_item.cpm());
            fea->set_cpm_weight(tag_item.cpm());
            return true;
        } else if (SeekXbuiltinHelper::instance().
                seek_rt_tag_cmatch_cpm(_chans->_cpm_dict_version, 
                    RT_DEFAULT_TAG, _session->request_ctx.cmatch_id, tag_item)
                        == xbuiltin::RESULT_FOUND) {
            CDEBUG_LOG("version[%u] tag_id[%u] cmatch[%u] seek_cmatch_default_cpm[%u] succeed", 
                       _chans->_cpm_dict_version, fea->id(), _session->request_ctx.cmatch_id, 
                       tag_item.cpm());
            fea->set_cpm_weight(tag_item.cpm());
            return false;
        } else {
            CDEBUG_LOG("version[%u] tag_id[%u] cmatch[%u] seek_default_cpm[%u] failed", 
                       _chans->_cpm_dict_version, fea->id(), _session->request_ctx.cmatch_id, 
                       _chans->_rt_default_cpm);
            fea->set_cpm_weight(_chans->_rt_default_cpm);
            return false;
        }

        return false;
    }
    void insert_tag_to_session(fea_list &list, int32_t margin_num) {
        for (int32_t i = 0; i < list.size() && i < margin_num; ++i) {
            _session->insert_rt_feature(list[i]);
        }
    }

    int trigger_crowd_it_from_rttags(
            im::remix::QueryContext* q_ctx, uint64_t rt_fea_id,
            std::unordered_set<uint64_t> &eris_it_dedup, 
            std::unordered_set<uint64_t> &it_dedup) {
        feed::feedas::dict::DmpidToIt dmpid_to_it;
        feed::feedas::dict::DmpidToErisIt dmpid_to_eris_it;
        if (SeekXbuiltinHelper::instance().seek_dmpid_to_eris_it(rt_fea_id, dmpid_to_eris_it)) {
            uint64_t blackid = dmpid_to_eris_it.blackid();
            if (_session->crowd_tag_time_weight_map.find(blackid) 
                    != _session->crowd_tag_time_weight_map.end()) {
                return -1;
            }
            for (auto& eris_it_id: dmpid_to_eris_it.eris_it_ids()) {
                if (eris_it_dedup.find(eris_it_id) == eris_it_dedup.end()) {
                    _session->_eris_it_list.push_back(eris_it_id);
                    eris_it_dedup.insert(eris_it_id);
                }
            }
        } else if (SeekXbuiltinHelper::instance().seek_dmpid_to_it(rt_fea_id, dmpid_to_it)) {
            uint64_t blackid = dmpid_to_it.blackid();
            // 去除人群 id, 控制 it 流量为差集部分
            if (_session->crowd_tag_time_weight_map.find(blackid) 
                    != _session->crowd_tag_time_weight_map.end()) {
                return -1;
            }
            for (auto& it_id: dmpid_to_it.it_ids()) {
                if (it_dedup.find(it_id) == it_dedup.end()) {
                    RESOURCE_POOL_CREATE_RETURN(q_ctx, p_feature, pa::dsp::interface::Feature);
                    p_feature->set_id(it_id);
                    p_feature->set_sign(it_id);
                    p_feature->set_weight(RT_LOOKALIKE_FEATURE_WEIGHT);
                    _session->insert_it_feature(p_feature);
                    it_dedup.insert(it_id);
                }
            }
        }
        return 0; 
    }
private:
    RtTagChannels<T> * _chans;
    T * _session;
    fea_list _high_pri_list;
    fea_list _low_pri_list;
};

template <typename T>
class RtTagChannels {
private:
    typedef kaiwu::kaiwu4nad::UserProfile_OpenIDSource OpenIDSource;

public:
    RtTagChannels() : _session(NULL) {}
    ~RtTagChannels() {
        _session = NULL;
    }
    void init(T * session) {
        _session = session;
        _cmatch_cpm_dict_version = 0;
        for (int i = 0; i < RT_CHANNEL_NUM; ++i) {
            _channels[i].init(this, session);
        }
    }
    void reset() {
        _cmatch_cpm_dict_version = 0;
        for (int i = 0; i < RT_CHANNEL_NUM; ++i) {
            _channels[i].reset();
        }
    }

    void update_exp() {
        for (int i = 0; i < RT_CHANNEL_NUM; ++i) {
            _tag_limit[i] = std::numeric_limits<int32_t>::max();
        }
        for (int i = 0; i < PD()->pa_rt_conf->rt_tag_num_limit_size(); ++i) {
            const feed::feedas::PaRtTagNumLimit * limit = &PD()->pa_rt_conf->rt_tag_num_limit(i);
            if (0 <= limit->source() && limit->source() < RT_CHANNEL_NUM) {
                int32_t tag_limit = limit->tag_num() >= 0 ? limit->tag_num() : std::numeric_limits<int32_t>::max();
                _tag_limit[limit->source()] = tag_limit;
                CDEBUG_LOG("rt source: %llu, rt limit: %d", limit->source(), tag_limit);
            }
        }

        // init default cpm
        // 读取默认cpm配置
        _rt_default_cpm = PD()->pa_rt_conf->default_cpm();
        // 使用词表版本
        _cpm_dict_version = PD()->pa_rt_conf->cpm_dict_version();
        // 先查中位数，查到了更新 default 值
        // 分cmatch查询tag的cpm
        _cmatch_cpm_dict_version = PD()->pa_rt_conf->cmatch_cpm_dict_version();
        feed::feedas::dict::RtTagCmatchCpmDict tag_item;
        if (SeekXbuiltinHelper::instance().
                seek_rt_tag_cmatch_cpm(_cmatch_cpm_dict_version, 
                    RT_DEFAULT_TAG, 0, tag_item)
                        == xbuiltin::RESULT_FOUND) {
            _rt_default_cpm = tag_item.cpm();
        }
    }

public:
    void add_rt_tag(im::remix::QueryContext* q_ctx,
            const kaiwu::kaiwu4nad::UserProfile &userProfile) {
        add_rt_tag(q_ctx, userProfile.tag_id(), userProfile.weight(), 
                userProfile.timestamp(), userProfile.source(), 0, 
                &userProfile.openid_property().pa_property_list());

        feed::feedas::dict::DmpidMapDict dmpid_map;
        if (SeekXbuiltinHelper::instance().seek_dmpid_map(userProfile.tag_id(), dmpid_map)) {
            for (int dmp_idx = 0; dmp_idx < dmpid_map.bs_dmpids_size(); ++dmp_idx) {
                uint64_t new_tag_id = dmpid_map.bs_dmpids(dmp_idx);
                add_rt_tag(q_ctx, new_tag_id, userProfile.weight(), userProfile.timestamp(),
                    kaiwu::kaiwu4nad::UserProfile_OpenIDSource_KAIWU, dmpid_map.bs_dmpid(),
                    &userProfile.openid_property().pa_property_list());
            }
        } 
    }
    void add_rt_tag(im::remix::QueryContext* q_ctx, uint64_t tag_id, uint32_t weight, uint64_t timestamp, 
            const ::google::protobuf::RepeatedPtrField< 
                OpenidProperty::PaProperty >* property) {
        add_rt_tag(q_ctx, tag_id, weight, timestamp, 
                kaiwu::kaiwu4nad::UserProfile_OpenIDSource_KAIWU, property); 
    }
    void add_rt_tag(im::remix::QueryContext* q_ctx, 
            uint64_t tag_id, uint32_t weight, uint64_t timestamp, OpenIDSource source,
            const ::google::protobuf::RepeatedPtrField< 
                OpenidProperty::PaProperty >* property) {
        if (static_cast<uint32_t>(source) < RT_CHANNEL_NUM) {
            _channels[static_cast<uint32_t>(source)].
                add_rt_tag(q_ctx, tag_id, weight, timestamp, property);
        }
    }

    void collect_rt_tags() {
        for (int i = 0; i < RT_CHANNEL_NUM; ++i) {
            CDEBUG_LOG("collect source: %d", i);
            _channels[i].collect_rt_tags(get_source_limit(i));
        }
        CDEBUG_LOG("total rt tag num: %zd", _session->rt_feature_list.size());
    }
    int trigger_crowd_it_from_rttags(im::remix::QueryContext* q_ctx) {
        std::unordered_set<uint64_t> it_dedup;
        std::unordered_set<uint64_t> eris_it_dedup;
        for (auto& p_it_feature: _session->it_feature_list()) {
            it_dedup.insert(p_it_feature->id());
        }
        for (auto eris_it_id: _session->_eris_it_list) {
            eris_it_dedup.insert(eris_it_id);
        }
        CDEBUG_LOG("it feature pre size=[%d], dmpid to eris it list pre size=[%d]", 
                _session->it_feature_list().size(), _session->eris_it_list.size());
        for (auto &chan : _channels) {
            chan.trigger_crowd_it_from_rttags(q_ctx, eris_it_dedup, it_dedup);
        }
        CDEBUG_LOG("it feature after size=[%d], dmpid to eris it list after size=[%d]", 
                _session->it_feature_list().size(), _session->eris_it_list.size());
        return 0;
    }

private:
    void add_rt_tag(im::remix::QueryContext* q_ctx, 
            uint64_t tag_id, uint32_t weight, uint64_t timestamp,
            OpenIDSource source, uint64_t straid,
            const ::google::protobuf::RepeatedPtrField< OpenidProperty::PaProperty >* property) {
        if (static_cast<uint32_t>(source) < RT_CHANNEL_NUM) {
            _channels[static_cast<uint32_t>(source)].add_rt_tag(
                    q_ctx, tag_id, weight, timestamp, straid, property);
            CDEBUG_LOG("source %u add rt tag %lu", static_cast<uint32_t>(source), tag_id);
        }
    }
        int32_t get_source_limit(int source_id) {
        if (0 <= source_id && source_id < RT_CHANNEL_NUM) {
           return _tag_limit[source_id];
        }
        return std::numeric_limits<int32_t>::max();
    }

private:
    T * _session;
    RtTagChannel<T> _channels[RT_CHANNEL_NUM];

    int32_t _tag_limit[RT_CHANNEL_NUM];

public:
    uint32_t _rt_default_cpm;
    uint32_t _cpm_dict_version;
    uint32_t _cmatch_cpm_dict_version;
};

} // namespace feedas
} // namespace feed
