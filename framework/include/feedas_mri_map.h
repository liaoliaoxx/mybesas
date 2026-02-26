#ifndef APP_ECOM_FEED_FEEDAS_MRI_MAP_H
#define APP_ECOM_FEED_FEEDAS_MRI_MAP_H

#include "mri/trace.h"
#include "mri/key_message.pb.h"
#include "remix_pub.h"
#include "common_data_struct.h"
#include "feedas_adv_data.h"
#include "feedas_mri_trace.h"
namespace feed {
namespace feedas {

#define DIM_TYPE_FOR_BID(x) ((x) + 10000)

class MriMap {
public:
    using CheckPointType = const im::mri::CheckPointBase*;
    using DimMapType = std::unordered_map<uint32_t, uint32_t>; // <dim, value>
    using PairType = std::map<std::pair<uint32_t, uint32_t>, uint32_t>;
    using CheckPointDataMapType = std::unordered_map<CheckPointType, DimMapType>; // <checkpoint, <dim, value> >
    using CheckPointTotalDataMapType = std::unordered_map<CheckPointType, uint32_t>; // <checkpoint, value>
    using CheckPointPairDataMapType = std::unordered_map<CheckPointType, PairType>;
    void add_item(im::remix::QueryContext* q_ctx, 
            const im::mri::CheckPointBase* checkpoint, const advt_data_t* adv, bool bidmri);
    void clear();

    const CheckPointTotalDataMapType& get_total_data() const { return _total_data; }
    const CheckPointTotalDataMapType& get_total_bid_data() const { return _total_bid_data; }
    const CheckPointDataMapType& get_mining_type_data() const { return _mining_type_data; }
    const CheckPointDataMapType& get_mining_type_bid_data() const { return _mining_type_bid_data; }
    const CheckPointDataMapType& get_bstype_data() const { return _bstype_data; }
    const CheckPointDataMapType& get_bstype_bid_data() const { return _bstype_bid_data; }
    const CheckPointDataMapType& get_bid_type_data() const { return _bid_type_data; }
    const CheckPointDataMapType& get_bid_type_bid_data() const { return _bid_type_bid_data; }
    const CheckPointPairDataMapType& get_pair_data() const { return _pair_data; }
    const CheckPointPairDataMapType& get_bid_bstype_pair_data() const { return _bid_bstype_pair_data; }
    const CheckPointPairDataMapType& get_bid_mining_pair_data() const { return _bid_mining_pair_data; }
    const CheckPointPairDataMapType& get_bid_bstype_shadow_pair_data() const { return _bid_bstype_shadow_pair_data; }
    const CheckPointPairDataMapType& get_bid_mining_shadow_pair_data() const { return _bid_mining_shadow_pair_data; }
protected:
    CheckPointTotalDataMapType _total_data;
    CheckPointTotalDataMapType _total_bid_data;
    CheckPointDataMapType _mining_type_data;
    CheckPointDataMapType _bstype_data;
    CheckPointDataMapType _mining_type_bid_data;
    CheckPointDataMapType _bstype_bid_data;
    CheckPointDataMapType _bid_type_data;
    CheckPointDataMapType _bid_type_bid_data;
    CheckPointPairDataMapType _pair_data;
    CheckPointPairDataMapType _bid_bstype_pair_data;
    CheckPointPairDataMapType _bid_mining_pair_data;
    CheckPointPairDataMapType _bid_bstype_shadow_pair_data;
    CheckPointPairDataMapType _bid_mining_shadow_pair_data;
};

class MriAdvMonitor {
public:
    using TagMriMap = std::unordered_map<int, MriMap>; // <tagid, mri_map>
    MriAdvMonitor(): _original_advlist("original_advlist") {};
    ~MriAdvMonitor() {clear(); }
    void add_item(im::remix::QueryContext* q_ctx, const im::mri::CheckPointBase* checkpoint,
            int tag_id, const advt_data_t* adv, bool bidmri = false);

    void clear() {
        _tag_mri_map.clear();
        _original_advlist.clear();
    }
    void record_filter(im::remix::QueryContext* q_ctx);
    void trace(im::remix::QueryContext* q_ctx);
    adv_list_t _original_advlist;
protected:
    TagMriMap _tag_mri_map;
};
}
}
#endif  //APP_ECOM_FEED_FEEDAS_MRI_MAP_H
