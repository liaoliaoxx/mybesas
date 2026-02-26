#include "feedas_mri_map.h"
#include "feedas_thread_data.h"
#include "feedas_gflags.h"
#include "data_manager_module.h"

namespace feed {
namespace feedas {

void MriMap::clear() { 
    _total_data.clear();
    _total_bid_data.clear();
    _mining_type_data.clear();
    _bstype_data.clear();
    _mining_type_bid_data.clear();
    _bstype_bid_data.clear();
    _bid_type_data.clear();
    _bid_type_bid_data.clear();
    _pair_data.clear();
    _bid_bstype_pair_data.clear();
    _bid_mining_pair_data.clear();
    _bid_bstype_shadow_pair_data.clear();
    _bid_mining_shadow_pair_data.clear();
} // clear all map data

void MriMap::add_item(im::remix::QueryContext* q_ctx, 
        const im::mri::CheckPointBase* checkpoint, const advt_data_t* adv, bool bidmri) {
    if (q_ctx == NULL || checkpoint == NULL || adv == NULL) {
        return;
    }

    _total_data[checkpoint] += 1;
    _mining_type_data[checkpoint][adv->mining_type] += 1;
    _bstype_data[checkpoint][adv->bstype] += 1;
    auto& online_list = TD(q_ctx).online_list_set;
    uint32_t mining_value = 0;
    uint32_t bstype_value = 0;
    if (online_list.find(adv->mining_type) != online_list.end()) {
        mining_value = ONLINE_MINING_TYPE;
    } else {
        mining_value = OFFLINE_MINING_TYPE;
    }
    if (g_switches_on(add_user_open_flag) && adv->is_rta) {
        bstype_value = RTA_BSTYPE;
        CDEBUG_LOG("adv[%llu] record as rta type", adv->unit_id);
    } else if (!g_switches_on(add_user_open_flag) && adv->bstype == RTA_BS_TYPE) {
        bstype_value = RTA_BSTYPE;
    } else {
        bstype_value = NOT_RTA_BSTYPE;
    }
    _mining_type_data[checkpoint][mining_value] += 1;
    _bstype_data[checkpoint][bstype_value] += 1;
    _pair_data[checkpoint][std::make_pair(bstype_value, mining_value)] +=1;
    if (bidmri && g_switches_on(enable_bid_mri)) {
        _total_bid_data[checkpoint] += uint32_t(adv->bid);
        _mining_type_bid_data[checkpoint][DIM_TYPE_FOR_BID(adv->mining_type)] += uint32_t(adv->bid);
        _mining_type_bid_data[checkpoint][DIM_TYPE_FOR_BID(mining_value)] += uint32_t(adv->bid);
        _bstype_bid_data[checkpoint][DIM_TYPE_FOR_BID(adv->bstype)] += uint32_t(adv->bid);
        _bstype_bid_data[checkpoint][DIM_TYPE_FOR_BID(bstype_value)] += uint32_t(adv->bid);
        _bid_type_data[checkpoint][adv->bid_type] += 1;
        _bid_type_bid_data[checkpoint][DIM_TYPE_FOR_BID(adv->bid_type)] += uint32_t(adv->bid);
        _bid_bstype_pair_data[checkpoint][std::make_pair(adv->bid_type, adv->bstype)] += 1;
        _bid_mining_pair_data[checkpoint][std::make_pair(adv->bid_type, adv->mining_type)] += 1;
        _bid_bstype_pair_data[checkpoint][std::make_pair(adv->bid_type, bstype_value)] += 1;
        _bid_mining_pair_data[checkpoint][std::make_pair(adv->bid_type, mining_value)] += 1;
        _bid_bstype_shadow_pair_data[checkpoint][std::make_pair(DIM_TYPE_FOR_BID(adv->bid_type), DIM_TYPE_FOR_BID(adv->bstype))] += uint32_t(adv->bid);
        _bid_mining_shadow_pair_data[checkpoint][std::make_pair(DIM_TYPE_FOR_BID(adv->bid_type), DIM_TYPE_FOR_BID(adv->mining_type))] += uint32_t(adv->bid);
        _bid_bstype_shadow_pair_data[checkpoint][std::make_pair(DIM_TYPE_FOR_BID(adv->bid_type), DIM_TYPE_FOR_BID(bstype_value))] += uint32_t(adv->bid);
        _bid_mining_shadow_pair_data[checkpoint][std::make_pair(DIM_TYPE_FOR_BID(adv->bid_type), DIM_TYPE_FOR_BID(mining_value))] += uint32_t(adv->bid);
    }
}

void MriAdvMonitor::add_item(im::remix::QueryContext* q_ctx, const im::mri::CheckPointBase* checkpoint,
        int tag_id, const advt_data_t* adv, bool bidmri) {
    if (!q_ctx) {
        return;
    }
    
    if (checkpoint == NULL || adv == NULL) {
        return;
    }
    if (!im::mri::is_trace(im::mri::FieldGroup::BUSINESS) || TD(q_ctx).mri_need_trace == 0) {
        return;
    }
    _tag_mri_map[tag_id].add_item(q_ctx, checkpoint, adv, bidmri);
}

void MriAdvMonitor::record_filter(im::remix::QueryContext* q_ctx) {
    if (!q_ctx) {
        return;
    }
    for (auto iter = _original_advlist.begin();iter != _original_advlist.end(); iter++) {
        const advt_data_t* adv = *iter;
        if (0 == adv->filter_id) {
            continue;
        }
        const im::mri::CheckPointBase* cp = im::mri::get_checkpoint_by_id(adv->filter_id + BEGIN_POINT);
        if (cp == NULL) {
            CWARNING_LOG("[MRI] MriAdvMonitor CheckPoint_Id[%d] hasn't been monitored, please define it's checkpoint", 
                    adv->filter_id + BEGIN_POINT);
            continue;
        }
        TD(q_ctx).mri_adv_monitor.add_item(q_ctx, cp, tag_id_type::ADV_FILTER, adv);
    }
    if(g_switches_on(enable_bid_mri)) {
        adv_list_t* advlist = &(TD(q_ctx).bid_advlist);
            for (auto iter = advlist->begin(); iter != advlist->end(); ++iter) {
            const advt_data_t* adv = *iter;
            if (!adv) {
                continue;
            }
            const im::mri::CheckPointBase* cpbef = &MRI_BID_BEF_STRA;
            TD(q_ctx).mri_adv_monitor.add_item(q_ctx, cpbef, tag_id_type::ADV_FILTER, adv, true);
            if ((*iter)->filter_id == 0) {
                const im::mri::CheckPointBase* cpaft = &MRI_BID_AFT_STRA;
                TD(q_ctx).mri_adv_monitor.add_item(q_ctx, cpaft, tag_id_type::ADV_FILTER, adv, true);
            }
        }
    }
}

void MriAdvMonitor::trace(im::remix::QueryContext* q_ctx) {
    if (!q_ctx) {
        return;
    }

    if (!im::mri::is_trace(im::mri::FieldGroup::BUSINESS) || TD(q_ctx).mri_need_trace == 0) {
        return;
    }
    im::mri::trace(MRI_PV, im::mri::PV, 1);

    record_filter(q_ctx);
    for (auto it = _tag_mri_map.begin(); it != _tag_mri_map.end(); ++it) {
        im::mri::Tracer tracer;
        int tag_id = it->first;
        adv_mri_key key(tag_id);
        tracer.activate(&key, set_adv_pv_key);
        // 整体计数
        for (auto total = it->second.get_total_data().begin(); total != it->second.get_total_data().end(); ++total) {
            tracer.trace(*(total->first), im::mri::ADV_COUNT, total->second);
        }
        // 分维度计数
        for (auto it_miningtype = it->second.get_mining_type_data().begin();
                it_miningtype != it->second.get_mining_type_data().end(); ++it_miningtype) {
            for (auto dim_it = it_miningtype->second.begin(); dim_it != it_miningtype->second.end(); ++dim_it) {
                im::mri::Tracer tracer;
                adv_mri_key key(tag_id, MRI_DEFAULT_UNSET, MRI_DEFAULT_UNSET, dim_it->first);
                tracer.activate(&key, set_adv_pv_key);
                tracer.trace(*(it_miningtype->first), im::mri::ADV_COUNT, dim_it->second);
            }
        }

        for (auto it_bstype = it->second.get_bstype_data().begin();
                it_bstype != it->second.get_bstype_data().end(); ++it_bstype) {
            for (auto dim_it = it_bstype->second.begin(); dim_it != it_bstype->second.end(); ++dim_it) {
                im::mri::Tracer tracer;
                adv_mri_key key(tag_id, MRI_DEFAULT_UNSET, dim_it->first, MRI_DEFAULT_UNSET);
                tracer.activate(&key, set_adv_pv_key);
                tracer.trace(*(it_bstype->first), im::mri::ADV_COUNT, dim_it->second);
            }
        }
        for (auto it_pair = it->second.get_pair_data().begin();
                it_pair != it->second.get_pair_data().end(); ++it_pair) {
            for (auto dim_it = it_pair->second.begin(); dim_it != it_pair->second.end(); ++dim_it) {
                im::mri::Tracer tracer;
                adv_mri_key key(tag_id, MRI_DEFAULT_UNSET, dim_it->first.first, dim_it->first.second);
                tracer.activate(&key, set_adv_pv_key);
                tracer.trace(*(it_pair->first), im::mri::ADV_COUNT, dim_it->second);
            }
        }
        if (g_switches_on(enable_bid_mri)) {
            CDEBUG_LOG("mri capture bid success");
            for (auto total = it->second.get_total_bid_data().begin(); total != it->second.get_total_bid_data().end(); ++total) {
                tracer.trace(*(total->first), im::mri::BID, total->second);
            }
            for (auto it_bidtype = it->second.get_bid_type_data().begin();
                    it_bidtype != it->second.get_bid_type_data().end(); ++it_bidtype) {
                for (auto dim_it = it_bidtype->second.begin(); dim_it != it_bidtype->second.end(); ++dim_it) {
                    im::mri::Tracer tracer;
                    adv_mri_key key(tag_id, dim_it->first, MRI_DEFAULT_UNSET, MRI_DEFAULT_UNSET);
                    tracer.activate(&key, set_adv_pv_key);
                    tracer.trace(*(it_bidtype->first), im::mri::ADV_COUNT, dim_it->second);
                }
            }
            for (auto it_bidtype = it->second.get_bid_type_bid_data().begin();
                    it_bidtype != it->second.get_bid_type_bid_data().end(); ++it_bidtype) {
                for (auto dim_it = it_bidtype->second.begin(); dim_it != it_bidtype->second.end(); ++dim_it) {
                    im::mri::Tracer tracer;
                    adv_mri_key key(tag_id, dim_it->first, MRI_DEFAULT_UNSET, MRI_DEFAULT_UNSET);
                    tracer.activate(&key, set_adv_pv_key);
                    tracer.trace(*(it_bidtype->first), im::mri::BID, dim_it->second);
                }
            }
            for (auto it_pair = it->second.get_bid_bstype_pair_data().begin();
                    it_pair != it->second.get_bid_bstype_pair_data().end(); ++it_pair) {
                for (auto dim_it = it_pair->second.begin(); dim_it != it_pair->second.end(); ++dim_it) {
                    im::mri::Tracer tracer;
                    adv_mri_key key(tag_id, dim_it->first.first, dim_it->first.second, MRI_DEFAULT_UNSET);
                    tracer.activate(&key, set_adv_pv_key);
                    tracer.trace(*(it_pair->first), im::mri::ADV_COUNT, dim_it->second);
                }
            }
            for (auto it_pair = it->second.get_bid_mining_pair_data().begin();
                    it_pair != it->second.get_bid_mining_pair_data().end(); ++it_pair) {
                for (auto dim_it = it_pair->second.begin(); dim_it != it_pair->second.end(); ++dim_it) {
                    im::mri::Tracer tracer;
                    adv_mri_key key(tag_id, dim_it->first.first, MRI_DEFAULT_UNSET, dim_it->first.second);
                    tracer.activate(&key, set_adv_pv_key);
                    tracer.trace(*(it_pair->first), im::mri::ADV_COUNT, dim_it->second);
                }
            }
            for (auto it_pair = it->second.get_bid_bstype_shadow_pair_data().begin();
                    it_pair != it->second.get_bid_bstype_shadow_pair_data().end(); ++it_pair) {
                for (auto dim_it = it_pair->second.begin(); dim_it != it_pair->second.end(); ++dim_it) {
                    im::mri::Tracer tracer;
                    adv_mri_key key(tag_id, dim_it->first.first, dim_it->first.second, MRI_DEFAULT_UNSET);
                    tracer.activate(&key, set_adv_pv_key);
                    tracer.trace(*(it_pair->first), im::mri::BID, dim_it->second);
                }
            }
            for (auto it_pair = it->second.get_bid_mining_shadow_pair_data().begin();
                    it_pair != it->second.get_bid_mining_shadow_pair_data().end(); ++it_pair) {
                for (auto dim_it = it_pair->second.begin(); dim_it != it_pair->second.end(); ++dim_it) {
                    im::mri::Tracer tracer;
                    adv_mri_key key(tag_id, dim_it->first.first, MRI_DEFAULT_UNSET, dim_it->first.second);
                    tracer.activate(&key, set_adv_pv_key);
                    tracer.trace(*(it_pair->first), im::mri::BID, dim_it->second);
                }
            }
        }
    }
}

}
}