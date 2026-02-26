#include "strategy_xbox.h"
#include "strategy_xbox.pb.h"
#include "req_process_module.h"
#include "data_manager_module.h"
#include "kaiwu_process_module.h"
#include "intentservice_process_module.h"
#include "feedas_ubmonitor.h"
#include "advector_innerproc.pb.h"
#include "advector_cos.pb.h"
#include "data_prepare.h"
#include "xbox_cuid_refresh.pb.h"
#include "user_ads_vector_xbox.pb.h"
#include "xbox_cuid_churn_ratio.pb.h"
#include "feedas_dict.h"
#include "user_level.pb.h"
#include "richq_adv.pb.h"
#include "title2vec.pb.h"
#include "ad_historical_info_xbox.pb.h"
#include "xbox_personal_richq_ratio.pb.h"
#include "bes_aigc_title.pb.h"
#include "pa_product_material.pb.h"
#include "nad_liveroom.pb.h"
#include "xbox_id_mapping.pb.h"
#include "feedas_utils.h"
#include "bsl/var/GbkJsonDeserializer.h"
#include <base/base64.h>
#include "base/string_printf.h"
#include "feedas_lib_md5.h"

namespace feed {
namespace feedas {
const char* UID_EMB_SEP = ",";
const char* LIVEROOM_TAG = "room_id=";
const char* LIVEROOM_TAGV2 = "roomid=";
const char* LIVEROOM_SEP_TAG = "&";
const uint32_t LIVEROOM_MAX_TITLE_LEN = 4096;
using im::remix::QueryContext;


bool is_hit_click_pattern(uint64_t ideaid, im::remix::QueryContext* q_ctx) {
    std::set<uint32_t> &trade2_is_click =
        TD(q_ctx)._trade2_is_click;
    std::map<uint64_t, uint32_t> &ideaid_trade2_map = TD(q_ctx)._ideaid_trade2_map;
    uint32_t this_trade2 = 0;
    if (ideaid_trade2_map.find(ideaid) != ideaid_trade2_map.end()) {
        this_trade2 = ideaid_trade2_map[ideaid];
    }
    if (trade2_is_click.find(this_trade2) != trade2_is_click.end()) {
        return true;
    }
    return false;
}

int filter_advs_multiaspect_is_click(im::remix::QueryContext* q_ctx) {
    std::vector<HistoryAdvData> &history_adv_list
        = TD(q_ctx)._histroy_adv_data_list2;
    CDEBUG_LOG("histroy_adv_data_list2 size is [%u]", history_adv_list.size());
    for (std::vector<HistoryAdvData>::iterator it = history_adv_list.begin();
        it != history_adv_list.end();) {
        uint64_t ideaid = it->ideaid;
        CDEBUG_LOG("HistoryAdvData adv ideaid[%lu]", ideaid);
        if (is_hit_click_pattern(ideaid, q_ctx)) {
            it = history_adv_list.erase(it);
            CDEBUG_LOG("filter advs_is_click ideaid[%lu]", ideaid);
        } else {
            it++;
            CDEBUG_LOG("do not filter advs_is_click ideaid[%lu]", ideaid);
        }
    }
    return 0;
}

uint32_t convert_showq(double showq, float nl_showq_a_value, float nl_showq_b_value, float nl_showq_t_value) {
    uint64_t new_showq = static_cast<uint64_t>(nl_showq_a_value * pow(showq, nl_showq_t_value) + nl_showq_b_value);
    int32_t uint32_t_max_value = 0xffffffff; 
    if (new_showq > uint32_t_max_value) {
        new_showq = uint32_t_max_value;
    }
     return new_showq;
}

// richq v5 adv vector
int prepare_adv_vector_map(adv_list_t* advlist, im::remix::QueryContext* q_ctx) {
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    std::map<uint64_t, std::vector<double> > &adv_vector_map
        = TD(q_ctx)._adv_vector_map;
    for (iterator it = advlist->begin(); it != advlist->end(); ++it) {
        advt_data_t* adv = *it;
        if (adv->idea_id == 0) {
            continue;
        }   
        adv_vector_map[adv->idea_id] = std::vector<double>();
        CDEBUG_LOG("adv[%lu]", adv->idea_id);
    }
    std::vector<HistoryAdvData> &history_adv_list 
        = TD(q_ctx)._histroy_adv_data_list2;
    for (std::vector<HistoryAdvData>::iterator it 
            = history_adv_list.begin(); it != history_adv_list.end(); ++it) {
        adv_vector_map[it->ideaid] = std::vector<double>();
        CDEBUG_LOG("history adv[%lu]", it->ideaid);
    }
    for (std::map<uint64_t, std::vector<double> >::iterator it 
            = adv_vector_map.begin(); it != adv_vector_map.end(); ++it) {
        CDEBUG_LOG("adv vector map adv[%lu]", it->first);
    }
    return 0;
}

int fill_adv_vector_map(adv_list_t* advlist, im::remix::QueryContext* q_ctx) {
    CHECK_STAT((advlist != NULL), -1, "advlist is null");
    std::map<uint64_t, std::vector<double> > &adv_vector_map
        = TD(q_ctx)._adv_vector_map;
    for (iterator it = advlist->begin(); it != advlist->end(); ++it) {
        advt_data_t* adv = *it;
        if (adv_vector_map.find(adv->idea_id) != adv_vector_map.end()) {
            adv->adv_vector = &(adv_vector_map[adv->idea_id]);
            const vector<double>& adv_vector = *(adv->adv_vector);
            CDEBUG_LOG("adv[%lu] find vector size[%u]", adv->idea_id,
                adv_vector.size());
            for (uint32_t x = 0; x < adv_vector.size(); x++) {
                CDEBUG_LOG("adv[%lu] vector[%u] [%lf]", adv->idea_id,
                    x, adv_vector[x]);
            }
        } else {
            adv->adv_vector = NULL;
            CDEBUG_LOG("adv[%lu] vector not found", adv->idea_id);
        }
    }
    std::vector<HistoryAdvData> &history_adv_list 
        = TD(q_ctx)._histroy_adv_data_list2;
    for (std::vector<HistoryAdvData>::iterator it = history_adv_list.begin(); 
            it != history_adv_list.end(); ++it) {
        if (adv_vector_map.find(it->ideaid) != adv_vector_map.end()) {
            it->adv_vector = &(adv_vector_map[it->ideaid]);
            const vector<double>& adv_vector = *(it->adv_vector);
            CDEBUG_LOG("history adv[%lu] find vector size[%u]", it->ideaid, 
                adv_vector.size());
            for (uint32_t x = 0; x < adv_vector.size(); x++) {
                CDEBUG_LOG("history adv[%lu] vector[%u] [%lf]", it->ideaid,
                    x, adv_vector[x]);
            }
        } else {
            it->adv_vector = NULL;
            CDEBUG_LOG("adv[%lu] vector not found", it->ideaid);
        }
    }

    return 0;
}

int calc_q_quality_key_and_priority(advt_data_t* adv, const dynamic_material_info & mat,
    bsl::string& key, uint32_t& priority, int xbox_version) {
    if (adv == NULL) {
        CWARNING_LOG("adv is NULL");
        return -1;
    }

    calc_q_key_and_priority(adv, mat, key, priority, xbox_version);
    key.append("#cvr");

    return 0;
}


bool is_need_imageq_quality(advt_data_t* adv) {
    if (adv == NULL) {
        return false;
    }

    CDEBUG_LOG("adv[%lu] msize[%u] bid_type[%u]", adv->idea_id, \
            adv->dynamic_ads_list.size(), adv->bid_type);
    if ((adv->dynamic_ads_list.size() > 0) && (adv->bid_type == OCPC_BID_TYPE)) {
        return true;
    }

    return false;
}


bool is_need_imageq(advt_data_t* adv) {
    if (adv == NULL) {
        return false;
    }

    if (g_switches_on(no_need_request_mtq)) {
        if (adv->is_get_bs_mtq) {
            CDEBUG_LOG("adv[%lu] has get bs mtq, fill_request continue", adv->idea_id);
            return false;
        }
    }

    // decide select material for ee ad or not
    if (g_switches_on(program_select_material)
            && (!g_switches_on(enable_eeadv_program_select_material))
            && adv->is_program_idea_based_on_ee) {
        CDEBUG_LOG("the material of adv[%lu] is get based on ee", adv->idea_id);
        return false;
    }
    return adv->dynamic_ads_list.size() > 0;
}
int calc_q_key_and_priority(advt_data_t* adv, const dynamic_material_info & mat,
    bsl::string& key, uint32_t& priority, int xbox_version) {
    if (adv == NULL) {
        CWARNING_LOG("adv is NULL");
        return -1;
    }

    if (g_switches_on(program_select_material) && mat.prog_adv) {
        if (g_switches_on(program_select_material_video) && (mat.videosign > 0)) {
            if (g_switches_on(program_idea_support_frame) && 
                    g_switches_on(multi_frame_for_program) && !mat.csid.empty()) {
                key.appendf("%lu#%s#%lu#%lu", adv->idea_id, mat.csid.c_str(), mat.videosign, mat.titlesign);
                CDEBUG_LOG("set program adv[%lu] key with videosign %lu titlesign %lu csid %s", \
                    adv->idea_id, mat.videosign, mat.titlesign, mat.csid.c_str());
            } else {
                key.appendf("%lu#%lu#%lu", adv->idea_id, mat.videosign, mat.titlesign);
                CDEBUG_LOG("set program adv[%lu] key with videosign %lu titlesign %lu", \
                    adv->idea_id, mat.videosign, mat.titlesign);
            }
        } else {
            key.appendf("%lu#%s#%lu", adv->idea_id, mat.csid.c_str(),
                mat.titlesign);
            CDEBUG_LOG("set program adv[%lu] key with titlesign %lu", adv->idea_id, \
                mat.titlesign);
        }

        if (mat.pic_type == VIDEO_NORMAL
            || mat.pic_type == VIDEO_ERECT
            || mat.pic_type == BIG_PIC) {
            priority = IMAGEQ_PRIORITY_VERY_HIGH;
        } else if (mat.pic_type == PIC_SET) {
            priority = IMAGEQ_PRIORITY_HIGH;
        } else if (mat.pic_type == MULTI_PIC) {
            priority = IMAGEQ_PRIORITY_NORMAL;
        } else {
            priority = IMAGEQ_PRIORITY_LOW;
        }
    } else {
        key.appendf("%lu#%s", adv->idea_id, mat.csid.c_str());
        priority = IMAGEQ_PRIORITY_NORMAL;
    }

    return 0;
}

int CookieBrandParallelRequest::set_data(im::remix::QueryContext* ctx, adv_list_t* adv_list, const PluginParams* params) {
    if (ctx == NULL || adv_list == NULL || params == NULL) {
        CWARNING_LOG("ctx or adv_list or params is null");
        return -1;
    }
    _q_ctx = ctx;
    _adv_list = adv_list;
    _params = params;
    return 0;
}

int CookieBrandParallelRequest::fill_request(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("cookie_brand_parallel_request handler is null");
        return -1;
    }
    ThreadData& td = TD(_q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    uint32_t cookie_brand_ctrq_mode = _params->cookie_brand_ctrq_mode();
    if (cookie_brand_ctrq_mode != 0) {
        string id_key;
        switch (cookie_brand_ctrq_mode) {
        case 1:
            id_key = aspreq_data.mob_cuid;
            break;
        case 2:
            id_key = aspreq_data.baidu_id;
            break;
        default:
            break;
        }
        CDEBUG_LOG("id_key is [%s].", id_key.c_str());
        for (iterator iter = _adv_list->begin(); iter != _adv_list->end(); ++iter) {
            advt_data_t* adv = *iter;
            uint32_t brand_sign_tmp[2];
            creat_sign_fs64(const_cast<char*>(adv->brand.c_str()), strlen(adv->brand.c_str()),
                    &brand_sign_tmp[0], &brand_sign_tmp[1]);
            if (handler->add_key("%u:%s:%u:%u", cookie_brand_ctrq_mode, id_key.c_str(),
                    brand_sign_tmp[0], brand_sign_tmp[1]) >= 0) {
                _key_size++;
            } else {
                CWARNING_LOG("add id_key error");
                if (_key_size < 1) {
                    return -1;
                } else {
                    return handler->key_count();
                }
            }
            CDEBUG_LOG("xbox add_key mode[%u] id_key[%s] brand_sign_tmp_1[%u] brand_sign_tmp_2[%u]", 
                    cookie_brand_ctrq_mode, id_key.c_str(), brand_sign_tmp[0], brand_sign_tmp[1]);
        }
    }
    return handler->key_count();
}

int CookieBrandParallelRequest::parse_response(xbox::XboxHandle* handler)
{
    if (handler == NULL) {
        CFATAL_LOG("cookie_brand_parallel_request handler is null");
        return -1;
    }
    xbox::RawResultSet result;
    CHECK_STAT((handler->get_result(&result) >= 0), -1, "xbox seek failed");
    uint32_t i = 0;
    for (iterator iter = _adv_list->begin(); iter != _adv_list->end(), i < _key_size; ++iter, ++i) {
        advt_data_t* adv = *iter;
        strategyxbox::CookieBrandCtrq cookie_brand_ctrq;
        xbox::xbox_result_status_t status = strategyxbox::CookieBrandCtrq::extract(result, i, &cookie_brand_ctrq);
        if (status != xbox::XBOX_RESULT_OK) {
            CDEBUG_LOG("idea_id[%lu] ctrq_ratio extract xbox result failed", adv->idea_id);
            continue;
        }
        CDEBUG_LOG("idea_id[%lu] ctrq_correc_ratio[%f] extract cookie_brand_ctrq xbox", 
                adv->idea_id, cookie_brand_ctrq.ctrq_ratio());
        if (cookie_brand_ctrq.ctrq_ratio() * _params->cookie_brand_conf_ctrq_ratio() >= 0) {
            adv->ctrq_correc_ratio_vec.push_back(cookie_brand_ctrq.ctrq_ratio() * _params->cookie_brand_conf_ctrq_ratio());
        }
    }
    return 0;
}

int ImageqParallelRequest::set_data(im::remix::QueryContext* ctx,
        adv_list_t* adv_list, const PluginParams* params, int req_part) {
    if (ctx == NULL || adv_list == NULL || params == NULL) {
        CFATAL_LOG("ctx or adv_list or params is null");
            return -1;
    }
    _q_ctx = ctx;
    _params = params;
    _adv_list = adv_list;
    _req_part = req_part;
    return 0;
}

int ImageqParallelRequest::fill_request(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("imageq_xbox handler is null");
        return -1;
    }
    CDEBUG_LOG("imageq_xbox request start");

    iterator it = _adv_list->begin();
    uint32_t max_imageq_truncate_num = _params->imageq_req_truncate_num();

    std::map<std::string, int> key_to_idx_map;
    std::vector<std::string> key_vec;
    std::vector<uint32_t> key_priority_vec;

    const uint32_t MAX_IMAGEQ_KEY_NUM = 10000;

    bool hit_max_imageq_truncate_num = false;

    for (; it != _adv_list->end(); ++it) {

        // extract original conditions to function with nodiff
        if (!is_need_imageq(*it)) {
            continue;
        }

        // judge if q_quality is needed for materials
        // if split_tower is on, instead of ImageqParallelRequest,
        // imageq quality is fetched in ImageqQualityParallelRequest
        bool need_imageq_quality = (!g_switches_on(enable_imageuserq_split_tower))
                && is_need_imageq_quality(*it);

        uint32_t dynamic_ads_list_size = (*it)->dynamic_ads_list.size();
        for (uint32_t i = 0; i < dynamic_ads_list_size; ++i) {
            dynamic_material_info & mat = (*it)->dynamic_ads_list[i];

            if (FLAGS_enable_mtq_mvq_asyn && g_switches_on(enable_mtq_mvq_asyn)) {
                if (_params->mtq_request_part_num() != 0
                    && i % _params->mtq_request_part_num() != _req_part) {
                    continue;
                }
            }

            // in case of extreme situation
            if (key_vec.size() >= MAX_IMAGEQ_KEY_NUM) {
                CDEBUG_LOG("keysize %u beyond max num[%u]", key_vec.size(), MAX_IMAGEQ_KEY_NUM);
                break;
            }

            if (!g_switches_on(imageq_key_select)) {
                if (key_vec.size() >= max_imageq_truncate_num) {
                    CDEBUG_LOG("key_size[%u] is out of max_imageq_truncate_num[%u]",\
                            key_vec.size(), max_imageq_truncate_num);
                    if (g_switches_on(imageq_truncate_req_num_monitor)) {
                        hit_max_imageq_truncate_num = true;
                    }
                    break;
                }
            }
            
            int mtq_xbox_version = _params->mtq_xbox_version();
            bsl::string key = "";
            uint32_t priority = IMAGEQ_PRIORITY_NORMAL;
            calc_q_key_and_priority(*it, mat, key, priority, mtq_xbox_version);

            std::string q_key = key.c_str();
            mat.q_key = q_key;
            if (g_switches_on(enable_imageq_key_cache)) {
                if (key_to_idx_map.find(q_key) == key_to_idx_map.end()) {
                    key_vec.push_back(q_key);
                    key_priority_vec.push_back(priority);
                    key_to_idx_map[q_key] = key_vec.size() - 1;
                    CDEBUG_LOG("add imageq_xbox key: %s to dedup set", q_key.c_str());
                } else {
                    CDEBUG_LOG("set imageq_xbox key: %s to use cache", q_key.c_str());
                }
                mat.q_res_idx = key_to_idx_map[q_key];
            } else { // cache is not on, don't need to insert key_to_idx_map
                key_vec.push_back(q_key);
                key_priority_vec.push_back(priority);
                mat.q_res_idx = key_vec.size() - 1;
            }

            // add extra key for quality caculation
            if (g_switches_on(enable_imageq_quality) && need_imageq_quality) {
                key = "";
                priority = IMAGEQ_PRIORITY_NORMAL;
                calc_q_quality_key_and_priority(*it, mat, key, priority, mtq_xbox_version);

                CDEBUG_LOG("adv[%lu] add quality key[%s]", (*it)->idea_id, key.c_str());

                q_key = key.c_str();
                if (g_switches_on(enable_imageq_key_cache)) {
                    if (key_to_idx_map.find(q_key) == key_to_idx_map.end()) {
                        key_vec.push_back(q_key);
                        key_priority_vec.push_back(priority);
                        key_to_idx_map[q_key] = key_vec.size() - 1;
                    }
                    mat.q_quality_res_idx = key_to_idx_map[q_key];
                } else { // cache is not on, don't need to insert key_to_idx_map
                    key_vec.push_back(q_key);
                    key_priority_vec.push_back(priority);
                    mat.q_quality_res_idx = key_vec.size() - 1;
                }
            }
        } // end of dynamic_ads_list loop
    } // end of _adv_list loop

    std::vector<std::string> * xbox_key_vec = &key_vec;

    std::vector<std::string> selected_key_vec;
    _key_select_idx_map.clear();
    if (g_switches_on(imageq_key_select)
        && (key_vec.size() >= max_imageq_truncate_num)) {
        _trigger_key_select = true;
        uint32_t cnt = 0;
        CDEBUG_LOG("try to select imageq, ori size %u", key_vec.size());
        for (uint32_t i = IMAGEQ_PRIORITY_MAX; i >= IMAGEQ_PRIORITY_MIN; --i) {
            for (uint32_t j = 0; j < key_vec.size() && j < key_priority_vec.size(); ++j) {
                if (cnt >= max_imageq_truncate_num) {
                    CDEBUG_LOG("select imageq hit max %u", max_imageq_truncate_num);
                    if (g_switches_on(imageq_truncate_req_num_monitor)) {
                        hit_max_imageq_truncate_num = true;
                    }
                    break;
                }
                if (key_priority_vec[j] == i) {
                    selected_key_vec.push_back(key_vec[j]);
                    _key_select_idx_map[j] = selected_key_vec.size() - 1;
                    ++cnt;
                }
            }
        }
        xbox_key_vec = &selected_key_vec;
    } else {
        _trigger_key_select = false;
    }

    if (g_switches_on(imageq_truncate_req_num_monitor)) {
        if (hit_max_imageq_truncate_num) {
            ubmonitor::monitor_record_general_value(_q_ctx, 1.0, "hit_max_imageq_truncate_req_num", "mtq");
        } else {
            ubmonitor::monitor_record_general_value(_q_ctx, 0.0, "hit_max_imageq_truncate_req_num", "mtq");
        }
    }


    for (uint32_t k = 0; k < (*xbox_key_vec).size(); ++k) {
        // add key for every csid
        if (handler->add_key("%s", (*xbox_key_vec)[k].c_str()) < 0) {
            CWARNING_LOG("add imageq_xbox key failed");
            _status.push_back(1);
        } else {
            CDEBUG_LOG("add imageq_xbox key: %s", (*xbox_key_vec)[k].c_str());
            _key_size++;
            _status.push_back(0);
        }
    }

    if (_key_size < 1) {
        return -1;
    }

    // set mapper_user_data
    ThreadData& td = TD(_q_ctx);
    char serialize_buf[1024 * 64] = {0};

    uint32_t vec_len = 0;
    if(g_switches_on(enable_set_uservec_len) && td._imageuserq_res.vec_len() > 0) { 
        if (g_switches_on(enable_set_primary_mtq_uservec_len) 
            && td._imageuserq_res.vec_len() < td.primary_mtq_uservec_len * 2) {
            CFATAL_LOG("uservec len [%u] is less than [%u]", td._imageuserq_res.vec_len(),
                         td.primary_mtq_uservec_len);
            return -1;
        } else if (td._imageuserq_res.vec_len() < PD()->global_params_conf->mtq_uservec_len()) {
            CFATAL_LOG("uservec len [%u] is less than [%u]", td._imageuserq_res.vec_len(),
                         PD()->global_params_conf->mtq_uservec_len());
            return -1;
        }
    }
    if (FLAGS_enable_mtq_mvq_asyn && g_switches_on(enable_mtq_mvq_asyn)) {
        if(g_switches_on(enable_set_uservec_len) && td._imageuserq_res.vec_len() > 0) {
            if (g_switches_on(enable_set_primary_mtq_uservec_len)) {
                vec_len = td.primary_mtq_uservec_len * 2;
            } else {
                vec_len = PD()->global_params_conf->mtq_uservec_len();
            }
        } else {
            vec_len = td._imageuserq_res.vec_len();
        }
    } else {
        if(g_switches_on(enable_set_uservec_len) && td._imageuserq_res.vec_len() > 0) {
            if (g_switches_on(enable_set_primary_mtq_uservec_len)) {
                vec_len = td.primary_mtq_uservec_len;
            } else {
                vec_len = PD()->global_params_conf->mtq_uservec_len() / 2;
            }
        } else {
            vec_len = td._imageuserq_res.vec_len() / 2;
        }
    }
    feeduserq_if::FeedUserqRes user_first_tower;
    user_first_tower.set_vec_len(vec_len);
    for (uint32_t i = 0; i < vec_len; ++i) {
        feeduserq_if::UserVector* p_user_vector = user_first_tower.add_user_vector();
        if (p_user_vector == NULL) {
            CFATAL_LOG("p_user_vector is null");
            return -1;
        }

        p_user_vector->set_idx(i);
        p_user_vector->set_weight(td._imageuserq_res.user_vector(i).weight());
    }

    if (!user_first_tower.SerializeToArray(serialize_buf, sizeof(serialize_buf))) {
        CFATAL_LOG("serialize imageuserq_res to array failed");
        return -1;
    }
    handler->set_mapper_user_data(serialize_buf, user_first_tower.ByteSize());
    CDEBUG_LOG("add imageq uservec for ctr, size %u", vec_len);

    return handler->key_count();
}

int ImageqParallelRequest::parse_response(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("handler is null");
        return -1;
    }

    xbox::RawResultSet result;
    if (handler->get_result(&result) < 0) {
        CWARNING_LOG("xbox get_result failed in ImageqParallelRequest");
        return -1;
    }

    advector_inner_xbox::AdVectorInnerProc inner_proc;
    advector_cos_xbox::AdVectorCos cos;
    xbox::xbox_result_status_t status;
    uint32_t request_idx = 0;
    uint32_t response_idx = 0;
    uint32_t parse_succ = 0;
    uint32_t max_imageq_truncate_num = _params->imageq_req_truncate_num();

    std::vector<float> inner_ctr_vec;
    std::vector<float> inner_cvr_vec;
    std::vector<float> cos_res_vec;
    std::vector<int> status_res_vec;
    for (request_idx = 0; request_idx < _status.size(); ++request_idx) {
        if (FLAGS_enable_mtq_mvq_asyn && g_switches_on(enable_mtq_mvq_asyn)) {
            if (_status[request_idx] != 0) {
                status_res_vec.push_back(-1);
                inner_ctr_vec.push_back(0.0f);
                inner_cvr_vec.push_back(0.0f);
                continue;
            }
            status = advector_inner_xbox::AdVectorInnerProc::extract(result, response_idx, &inner_proc);
            ++response_idx;
            if (status != xbox::XBOX_RESULT_OK) {
                CDEBUG_LOG("imageq idx[%u] extract result failed", request_idx);
                status_res_vec.push_back(-1);
                inner_ctr_vec.push_back(0.0f);
                inner_cvr_vec.push_back(0.0f);
                continue;
             }
             status_res_vec.push_back(0);
             inner_ctr_vec.push_back(inner_proc.ctr_innerproc());
             inner_cvr_vec.push_back(inner_proc.cvr_innerproc());
        } else {
            if (_status[request_idx] != 0) {
                status_res_vec.push_back(-1);
                cos_res_vec.push_back(0.0f);
                continue;
            }
            status = advector_cos_xbox::AdVectorCos::extract(result, response_idx, &cos);
            ++response_idx;
            if (status != xbox::XBOX_RESULT_OK) {
                CDEBUG_LOG("imageq idx[%u] extract result failed", request_idx);
                status_res_vec.push_back(-1);
                cos_res_vec.push_back(0.0f);
                continue;
             }
             status_res_vec.push_back(0);
             cos_res_vec.push_back(cos.cos());
         }
    }

    // record q value list for monitor
    std::vector<uint32_t> imageq_vec;
    std::vector<uint32_t> imageq_quality_vec;
    // record the num of q
    uint32_t imageq_req_num = 0;
    uint32_t imageq_quality_req_num = 0;

    for (adv_list_t::iterator it = _adv_list->begin(); it != _adv_list->end(); ++it) {
        // extract original conditions to function with nodiff
        if (!is_need_imageq(*it)) {
            continue;
        }

        uint32_t dynamic_ads_list_size = (*it)->dynamic_ads_list.size();
        for (uint32_t i = 0; i < dynamic_ads_list_size; ++i) {
            dynamic_material_info & mat = (*it)->dynamic_ads_list[i];

            if (FLAGS_enable_mtq_mvq_asyn && g_switches_on(enable_mtq_mvq_asyn)) {
                if (_params->mtq_request_part_num() != 0
                    && i % _params->mtq_request_part_num() != _req_part) {
                        continue;
                }
            }

            bool need_imageq_quality = is_need_imageq_quality(*it);

            // recover q_res_idx
            if (g_switches_on(imageq_key_select) && _trigger_key_select) {
                if (mat.q_res_idx >= 0) {
                    if (_key_select_idx_map.find(mat.q_res_idx) != _key_select_idx_map.end()) {
                        mat.q_res_idx = _key_select_idx_map[mat.q_res_idx];
                    } else {
                        mat.q_res_idx = -1;
                    }
                }
            }

            if (g_switches_on(enable_imageq_monitor)) {
                if (mat.q_res_idx >= 0) {
                    imageq_req_num += 1;
                    if (need_imageq_quality) {
                        imageq_quality_req_num += 1;
                    }
                }
            }

            // extrat q
            if (mat.q_res_idx >= 0 && mat.q_res_idx < status_res_vec.size()
                && (status_res_vec[mat.q_res_idx] == 0)) {
                if (FLAGS_enable_mtq_mvq_asyn && g_switches_on(enable_mtq_mvq_asyn)
                    && mat.q_res_idx < inner_ctr_vec.size()) {
                    float inner_ctr_res = inner_ctr_vec[mat.q_res_idx];
                    inner_ctr_res = 1.0 / (1.0 + exp(-1 * inner_ctr_res));
                    mat.q = static_cast<uint32_t>(inner_ctr_res * Q_FACTOR);
                    imageq_vec.push_back(mat.q);

                    if (need_imageq_quality && mat.q_res_idx < inner_cvr_vec.size()) {
                        float inner_cvr_res = inner_cvr_vec[mat.q_res_idx];
                        inner_cvr_res = 1.0 / (1.0 + exp(-1 * inner_cvr_res));
                        mat.q_quality = static_cast<uint32_t>(inner_cvr_res * Q_FACTOR);
                        imageq_quality_vec.push_back(mat.q_quality);
                    }

                    CDEBUG_LOG("ideaid[%lu], csid[%s], imageq[%u], imageq quality[%u]", (*it)->idea_id,
                            mat.csid.c_str(), mat.q, mat.q_quality);
                    mat.q_after_calib = mat.q;
                    ++parse_succ;
                } else if (mat.q_res_idx < cos_res_vec.size()) {
                    float cos_res = cos_res_vec[mat.q_res_idx];

                    if (g_switches_on(imageq_revise_factor)) {
                        cos_res *= _params->imageq_revise_factor();
                        CDEBUG_LOG("load imageq_revise_factor[%.2f]", _params->imageq_revise_factor());
                    }

                    cos_res = 1.0 / (1.0 + exp(-1 * cos_res));
                    mat.q = static_cast<uint32_t>(cos_res * Q_FACTOR);

                    CDEBUG_LOG("ideaid[%lu], csid[%s], imageq[%u]", (*it)->idea_id,
                             mat.csid.c_str(), mat.q);
                    if (g_switches_on(enable_imageq_monitor)) {
                        imageq_vec.push_back(mat.q);
                    }
                    mat.q_after_calib = mat.q;
                    ++parse_succ;
                }
            }

            // update q and q_after_calib with q_quality
            if (need_imageq_quality && mat.q > 0 && mat.q_quality > 0) {
                CDEBUG_LOG("before imageqmerge key:%s, q:%u, q_calib:%u, q_quality:%u", \
                    mat.q_key.c_str(), mat.q, mat.q_after_calib, mat.q_quality);
                int ret = merge_imageq_quality(*it, mat, _params);
                if (ret != 0) {
                    CDEBUG_LOG("ideaid[%lu] key[%s] merge_imageq_quality failed", \
                        (*it)->idea_id, mat.q_key.c_str());
                }
                CDEBUG_LOG("after imageqmerge key:%s, q:%u, q_calib:%u, q_quality:%u", \
                    mat.q_key.c_str(), mat.q, mat.q_after_calib, mat.q_quality);
            }
        } // end of dynamic_ads_list loop
    } // end of adv list loop

    ThreadData& td = TD(_q_ctx);
    if (g_switches_on(enable_imageq_monitor)) {
        if (FLAGS_enable_mtq_mvq_asyn && g_switches_on(enable_mtq_mvq_asyn) && imageq_req_num > 0) {
            if (imageq_req_num > 0) {
                if (td.q_value_monitor.find("mtqctr") == td.q_value_monitor.end()
                    || td.q_value_monitor["mtqctr"].size() == 0) {
                    imageq_vec.insert(imageq_vec.begin(), imageq_req_num);
                    td.q_value_monitor["mtqctr"] = imageq_vec;
                 } else {
                    td.q_value_monitor["mtqctr"][0] += imageq_req_num;
                    td.q_value_monitor["mtqctr"].insert(td.q_value_monitor["mtqctr"].end(), imageq_vec.begin(), imageq_vec.end());
                    imageq_vec.insert(imageq_vec.begin(), imageq_req_num);
                }
                CDEBUG_LOG("add imageq monitor req %u, res %u", \
                    imageq_req_num, imageq_vec.size() - 1);
            }
            if (imageq_quality_req_num > 0) {
                if (td.q_value_monitor.find("mtqcvr") == td.q_value_monitor.end()
                    || td.q_value_monitor["mtqcvr"].size() == 0) {
                    imageq_quality_vec.insert(imageq_quality_vec.begin(), imageq_quality_req_num);
                    td.q_value_monitor["mtqcvr"] = imageq_quality_vec;
                } else {
                    td.q_value_monitor["mtqcvr"][0] += imageq_quality_req_num;
                    td.q_value_monitor["mtqcvr"].insert(td.q_value_monitor["mtqcvr"].end(), \
                        imageq_quality_vec.begin(), imageq_quality_vec.end());
                    imageq_quality_vec.insert(imageq_quality_vec.begin(), imageq_quality_req_num);
                }
                CDEBUG_LOG("add imageq quality monitor req %u, res %u", \
                    imageq_quality_req_num, imageq_quality_vec.size() - 1);
            }

        } else {
            if (imageq_req_num > 0) {
                imageq_vec.insert(imageq_vec.begin(), imageq_req_num);
                td.q_value_monitor["mtqctr"] = imageq_vec;
                CDEBUG_LOG("add imageq monitor req %u, res %u", \
                    imageq_req_num, imageq_vec.size() - 1);
            }
            if (imageq_quality_req_num > 0) {
                imageq_quality_vec.insert(imageq_quality_vec.begin(), imageq_quality_req_num);
                td.q_value_monitor["mtqcvr"] = imageq_quality_vec;
                CDEBUG_LOG("add imageq quality monitor req %u, res %u", \
                    imageq_quality_req_num, imageq_quality_vec.size() - 1);
            }
        }
    }

    bsl::string& notice_log = td.notice_log_buffer;
    CDEBUG_LOG("imageq parse %u/%u", parse_succ, request_idx);
    return 0;
}

int ImageqQualityParallelRequest::set_data(im::remix::QueryContext* ctx,
        adv_list_t* adv_list, const PluginParams* params) {
    if (ctx == NULL || adv_list == NULL || params == NULL) {
        CFATAL_LOG("ctx or adv_list or params is null");
            return -1;
    }
    _q_ctx = ctx;
    _params = params;
    _adv_list = adv_list;
    return 0;
}

int ImageqQualityParallelRequest::fill_request(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("imageq_xbox handler is null");
        return -1;
    }
    CDEBUG_LOG("inq imageq_xbox request start");

    iterator it = _adv_list->begin();
    uint32_t max_imageq_truncate_num = _params->imageq_req_truncate_num();

    std::map<std::string, int> key_to_idx_map;
    std::vector<std::string> key_vec;
    std::vector<uint32_t> key_priority_vec;

    const uint32_t MAX_IMAGEQ_KEY_NUM = 10000;
    for (; it != _adv_list->end(); ++it) {
        // extract original conditions to function with nodiff
        if (!is_need_imageq(*it)) {
            continue;
        }

        // judge if q_quality is needed for materials
        bool need_imageq_quality = is_need_imageq_quality(*it);

        uint32_t dynamic_ads_list_size = (*it)->dynamic_ads_list.size();
        for (uint32_t i = 0; i < dynamic_ads_list_size; ++i) {
            dynamic_material_info & mat = (*it)->dynamic_ads_list[i];

            // in case of extreme situation
            if (key_vec.size() >= MAX_IMAGEQ_KEY_NUM) {
                CDEBUG_LOG("keysize %u beyond max num[%u]", key_vec.size(), MAX_IMAGEQ_KEY_NUM);
                break;
            }

            if (!g_switches_on(imageq_key_select)) {
                if (key_vec.size() >= max_imageq_truncate_num) {
                    CDEBUG_LOG("key_size[%u] is out of max_imageq_truncate_num[%u]",\
                            key_vec.size(), max_imageq_truncate_num);
                    break;
                }
            }

            // add extra key for quality caculation
            if (g_switches_on(enable_imageq_quality) && need_imageq_quality) {
                int mtq_xbox_version = _params->mtq_xbox_version();
                bsl::string key = "";
                uint32_t priority = IMAGEQ_PRIORITY_NORMAL;
                calc_q_quality_key_and_priority(*it, mat, key, priority, mtq_xbox_version);
                std::string q_key = key.c_str();

                CDEBUG_LOG("adv[%lu] add quality key[%s] in second tower", \
                    (*it)->idea_id, key.c_str());

                if (g_switches_on(enable_imageq_key_cache)) {
                    if (key_to_idx_map.find(q_key) == key_to_idx_map.end()) {
                        key_vec.push_back(q_key);
                        key_priority_vec.push_back(priority);
                        key_to_idx_map[q_key] = key_vec.size() - 1;
                    }
                    mat.q_quality_res_idx = key_to_idx_map[q_key];
                } else { // cache is not on, don't need to insert key_to_idx_map
                    key_vec.push_back(q_key);
                    key_priority_vec.push_back(priority);
                    mat.q_quality_res_idx = key_vec.size() - 1;
                }
            }
        } // end of dynamic_ads_list loop
    } // end of _adv_list loop

    std::vector<std::string> * xbox_key_vec = &key_vec;

    std::vector<std::string> selected_key_vec;
    _key_select_idx_map.clear();
    if (g_switches_on(imageq_key_select)
        && (key_vec.size() >= max_imageq_truncate_num)) {
        _trigger_key_select = true;
        uint32_t cnt = 0;
        CDEBUG_LOG("try to select imageq, ori size %u", key_vec.size());
        for (uint32_t i = IMAGEQ_PRIORITY_MAX; i >= IMAGEQ_PRIORITY_MIN; --i) {
            for (uint32_t j = 0; j < key_vec.size() && j < key_priority_vec.size(); ++j) {
                if (cnt >= max_imageq_truncate_num) {
                    CDEBUG_LOG("select imageq hit max %u", max_imageq_truncate_num);
                    break;
                }
                if (key_priority_vec[j] == i) {
                    selected_key_vec.push_back(key_vec[j]);
                    _key_select_idx_map[j] = selected_key_vec.size() - 1;
                    ++cnt;
                }
            }
        }
        xbox_key_vec = &selected_key_vec;
    } else {
        _trigger_key_select = false;
    }

    for (uint32_t k = 0; k < (*xbox_key_vec).size(); ++k) {
        // add key for every csid
        if (handler->add_key("%s", (*xbox_key_vec)[k].c_str()) < 0) {
            CWARNING_LOG("add imageq_xbox key failed");
            _status.push_back(1);
        } else {
            CDEBUG_LOG("add imageq_xbox key: %s", (*xbox_key_vec)[k].c_str());
            _key_size++;
            _status.push_back(0);
        }
    }

    if (_key_size < 1) {
        return -1;
    }

    // set mapper_user_data
    ThreadData& td = TD(_q_ctx);
    char serialize_buf[1024 * 64] = {0};

    // In this case, total _imageuserq_res.vec_len is expected to be 128
    // but we do not do the length check here, leave it to Predictor
    // extract user[64...127] as user_data in ImageqQualityParallelRequest
    feeduserq_if::FeedUserqRes user_second_tower;
    uint32_t vec_len = 0;
    uint32_t imageuserq_res_len = 0;
    if(g_switches_on(enable_set_uservec_len) && td._imageuserq_res.vec_len() > 0) {
        if(g_switches_on(enable_set_primary_mtq_uservec_len)) {
            if(td._imageuserq_res.vec_len() < td.primary_mtq_uservec_len * 2) {
                CFATAL_LOG("uservec len [%u] is less than [%u]", td._imageuserq_res.vec_len(),
                             td.primary_mtq_uservec_len);
                return -1;
            }
            vec_len = td.primary_mtq_uservec_len;
            imageuserq_res_len = td.primary_mtq_uservec_len * 2;
        } else {
            if(td._imageuserq_res.vec_len() < PD()->global_params_conf->mtq_uservec_len()) {
                CFATAL_LOG("uservec len [%u] is less than [%u]", td._imageuserq_res.vec_len(),
                             PD()->global_params_conf->mtq_uservec_len());
                return -1;
            }
            vec_len = PD()->global_params_conf->mtq_uservec_len() / 2;
            imageuserq_res_len = PD()->global_params_conf->mtq_uservec_len();
        }
    } else {
        vec_len = td._imageuserq_res.vec_len() / 2;
        imageuserq_res_len = td._imageuserq_res.vec_len();
    }
    user_second_tower.set_vec_len(vec_len);
    for (uint32_t i = vec_len; i < imageuserq_res_len; ++i) {
        feeduserq_if::UserVector* p_user_vector = user_second_tower.add_user_vector();
        if (p_user_vector == NULL) {
            CFATAL_LOG("p_user_vector is null");
            return -1;
        }
        // idx is expected to be [0...63]
        p_user_vector->set_idx(i - vec_len);
        p_user_vector->set_weight(td._imageuserq_res.user_vector(i).weight());
        CDEBUG_LOG("add imageq uservec for quality, size %u", vec_len);
    }

    if (!user_second_tower.SerializeToArray(serialize_buf, sizeof(serialize_buf))) {
        CFATAL_LOG("serialize imageuserq_res to array failed");
        return -1;
    }
    handler->set_mapper_user_data(serialize_buf, user_second_tower.ByteSize());

    return handler->key_count();
}

int ImageqQualityParallelRequest::parse_response(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("handler is null");
        return -1;
    }

    xbox::RawResultSet result;
    if (handler->get_result(&result) < 0) {
        CWARNING_LOG("xbox get_result failed in ImageqParallelRequest");
        return -1;
    }
    advector_cos_xbox::AdVectorCos cos;
    xbox::xbox_result_status_t status;
    uint32_t request_idx = 0;
    uint32_t response_idx = 0;
    uint32_t parse_succ = 0;
    uint32_t max_imageq_truncate_num = _params->imageq_req_truncate_num();

    std::vector<float> cos_res_vec;
    std::vector<int> status_res_vec;
    for (request_idx = 0; request_idx < _status.size(); ++request_idx) {
        if (_status[request_idx] != 0) {
            status_res_vec.push_back(-1);
            cos_res_vec.push_back(0.0f);
            continue;
        }
        status = advector_cos_xbox::AdVectorCos::extract(result, response_idx, &cos);
        ++response_idx;
        if (status != xbox::XBOX_RESULT_OK) {
            CDEBUG_LOG("imageq idx[%u] extract result failed", request_idx);
            status_res_vec.push_back(-1);
            cos_res_vec.push_back(0.0f);
            continue;
        }
        status_res_vec.push_back(0);
        cos_res_vec.push_back(cos.cos());
    }

    // record value list of q for monitor
    std::vector<uint32_t> imageq_quality_vec;
    uint32_t imageq_quality_req_num = 0;
    for (adv_list_t::iterator it = _adv_list->begin(); it != _adv_list->end(); ++it) {
        // extract original conditions to function with nodiff
        if (!is_need_imageq(*it)) {
            continue;
        }

        uint32_t dynamic_ads_list_size = (*it)->dynamic_ads_list.size();
        for (uint32_t i = 0; i < dynamic_ads_list_size; ++i) {
            dynamic_material_info & mat = (*it)->dynamic_ads_list[i];

            // recover q_quality_res_idx
            if (g_switches_on(imageq_key_select) && _trigger_key_select) {
                if (mat.q_quality_res_idx >= 0) {
                    if (_key_select_idx_map.find(mat.q_quality_res_idx)
                            != _key_select_idx_map.end()) {
                        mat.q_quality_res_idx = _key_select_idx_map[mat.q_quality_res_idx];
                    } else {
                        mat.q_quality_res_idx = -1;
                    }
                }
            }

            if (g_switches_on(enable_imageq_monitor)
                    && g_switches_on(enable_imageq_quality)
                    && mat.q_quality_res_idx >= 0) {
                imageq_quality_req_num += 1;
            }

            // extract q quality
            if (g_switches_on(enable_imageq_quality) && mat.q_quality_res_idx >= 0
                && mat.q_quality_res_idx < cos_res_vec.size()
                && mat.q_quality_res_idx < status_res_vec.size()
                && (status_res_vec[mat.q_quality_res_idx] == 0)) {
                float cos_res = cos_res_vec[mat.q_quality_res_idx];

                if (g_switches_on(imageq_quality_revise_factor)) {
                    cos_res *= _params->imageq_quality_revise_factor();
                    CDEBUG_LOG("load imageq_quality_revise_factor[%.2f]", \
                        _params->imageq_quality_revise_factor());
                }

                cos_res = 1.0 / (1.0 + exp(-1 * cos_res));
                mat.q_quality = static_cast<uint32_t>(cos_res * Q_FACTOR);
                CDEBUG_LOG("ideaid:%lu key:%s, q:%u, q_calib:%u, q_quality:%u", \
                    (*it)->idea_id, mat.q_key.c_str(), mat.q, mat.q_after_calib, mat.q_quality);

                // new imageq quality strategy
                if (g_switches_on(enable_imageq_monitor)) {
                    imageq_quality_vec.push_back(mat.q_quality);
                }

                CDEBUG_LOG("ideaid[%lu], csid[%s], imageq quality[%u]", (*it)->idea_id,
                         mat.csid.c_str(), mat.q_quality);
                ++parse_succ;
            }

            // update q and q_after_calib with q_quality
            if (g_switches_on(enable_imageq_quality) && mat.q > 0 && mat.q_quality > 0) {
                CDEBUG_LOG("inq before imageqmerge key:%s, q:%u, q_calib:%u, q_quality:%u", \
                    mat.q_key.c_str(), mat.q, mat.q_after_calib, mat.q_quality);
                int ret = merge_imageq_quality(*it, mat, _params);
                if (ret != 0) {
                    CDEBUG_LOG("ideaid[%lu] key[%s] merge_imageq_quality failed", \
                        (*it)->idea_id, mat.q_key.c_str());
                }
                CDEBUG_LOG("inq after imageqmerge key:%s, q:%u, q_calib:%u, q_quality:%u", \
                    mat.q_key.c_str(), mat.q, mat.q_after_calib, mat.q_quality);
            }
        } // end of dynamic_ads_list loop
    } // end of adv list loop

    ThreadData& td = TD(_q_ctx);

    if (g_switches_on(enable_imageq_monitor)) {
        if (imageq_quality_req_num > 0) {
            imageq_quality_vec.insert(imageq_quality_vec.begin(), imageq_quality_req_num);
            td.q_value_monitor["mtqcvr"] = imageq_quality_vec;
            CDEBUG_LOG("add imageq quality monitor req %u, res %u", \
                imageq_quality_req_num, imageq_quality_vec.size() - 1);
        }
    }

    CDEBUG_LOG("imageq parse %u/%u", parse_succ, request_idx);
    return 0;
}

int CuidRefreshParallelRequest::set_data(im::remix::QueryContext* ctx,
        adv_list_t* adv_list,
        const PluginParams* params) {
    if (ctx == NULL || adv_list == NULL || params == NULL) {
        CWARNING_LOG("ctx or adv_list or params is null");
        return -1;
    }
    _q_ctx = ctx;
    _adv_list = adv_list;
    _params = params;
    return 0;
}

int CuidRefreshParallelRequest::fill_request(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("cuid_refresh_parallel_request handler is null");
        return -1;
    }
    ThreadData& td = TD(_q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    string cuid = aspreq_data.mob_cuid;

    time_t t;
    struct tm _tm;
    struct tm * timeinfo;
    time(&t);
    timeinfo = (g_switches_on(use_localtime_r) ? localtime_r(&t, &_tm) : localtime(&t));
    uint32_t hour = timeinfo->tm_hour;

    if (!cuid.empty()){
        if (g_switches_on(enable_cuid_refresh_num_day_pred)) {
            if ( handler->add_key("%s", cuid.c_str())) {
                CWARNING_LOG("add cuid error to user preference xbox");
                return -1;
            }
            CDEBUG_LOG("cuidRefresh xbox add_key cuid[%s]", cuid.c_str());
        } else {
            if ( handler->add_key("%s_%u", cuid.c_str(), hour)) {
                CWARNING_LOG("add cuid error to user preference xbox");
                return -1;
            }
            CDEBUG_LOG("cuidRefresh xbox add_key mcuid[%s_%u]", cuid.c_str(), hour);
        }
        _key_size++;
    }
    return handler->key_count();
}

int CuidRefreshParallelRequest::parse_response(xbox::XboxHandle* handler)
{
    if (handler == NULL) {
        CFATAL_LOG("cuid_refresh_parallel_request handler is null");
        return -1;
    }
    ThreadData& td = TD(_q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    xbox::RawResultSet result;
    CHECK_STAT((handler->get_result(&result) >= 0), -1, "xbox seek failed");
    cuid2refresh::CuidRefreshPred cuid_refresh_pred;
    uint32_t i = 0;
    xbox::xbox_result_status_t status = cuid2refresh::CuidRefreshPred::extract(result, i, &cuid_refresh_pred);
    if (status != xbox::XBOX_RESULT_OK) {
        CDEBUG_LOG("cuid_refresh_next_num info estract xbox result failed.");
        return -1;
    }
    td.hour_refresh_num_pred = cuid_refresh_pred.pred();
    CDEBUG_LOG("cuid_refresh_next_num result [%u]", td.hour_refresh_num_pred); 
    return 0;
}


int RigqParallelRequest::set_data(im::remix::QueryContext* ctx, 
        adv_list_t* adv_list, const PluginParams* params) {
    if (ctx == NULL || adv_list == NULL || params == NULL) {
        CWARNING_LOG("ctx or adv_list or params is null");
        return -1;
    }
    _q_ctx = ctx;
    _adv_list = adv_list;
    _params = params;
    return 0;
}


int RigqParallelRequest::add_attention_to_xbox_req(xbox::XboxHandle* handler, 
    const vector<ums_common_item> & ums_attention_list, uint32_t attention_key)
{
    try {
        size_t list_size = ums_attention_list.size();
        for (size_t i = 0; i < list_size; i++) {
            ums_common_item curr_item = ums_attention_list[i];
            if (curr_item.term[0] == '\0') {
                continue;
            }
            if (handler->add_key("%s_%u", curr_item.term, attention_key) >= 0) {
                _key_size++;
                _attention_key_size++;
            } else {
                CWARNING_LOG("add page key error");
                return -1;
            }
            CDEBUG_LOG("xbox add_key attention_key[%s_%u]", curr_item.term, attention_key);
        }
    } catch(...) {
        CWARNING_LOG("add attention key to rigq xbox req fail");
        return -1;
    }
    return 0;
}



int RigqParallelRequest::fill_request(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("rigq_parallel_request handler is null");
        return -1;
    }
    ThreadData& td = TD(_q_ctx);
    aspreq_data_t& aspreq_data = TD(_q_ctx).aspreq_data;
    uint32_t page_key = _params->page_key_type();
    uint32_t adv_key = _params->adv_key_type();

    CDEBUG_LOG("page key is [%u], adv key is [%u].", page_key, adv_key);
    
    // for tag request
    for (std::vector<news_attention_item>::iterator vec_it =
            aspreq_data.news_attention_list.begin();
            vec_it !=  aspreq_data.news_attention_list.end(); vec_it++) {       
        if (handler->add_key("%s_%u", vec_it->item, page_key) >= 0) {
            _key_size++;
            _tag_key_size++;
        } else {
            CWARNING_LOG("add page key error");
            if (_key_size < 1) {
                return -1;
            } else {
                return handler->key_count();
            }
        }
        CDEBUG_LOG("xbox add_key page_key[%s_%u]", vec_it->item, page_key);
    }
    
    if (g_switches_on(rigq_add_ums_attention) && 
            _params->use_attention_for_rigq()) {
        UmsProcessQueryCtx* ums_ctx = dynamic_cast<UmsProcessQueryCtx*>(
                GET_MODULE_CONTEXT(_q_ctx, UmsProcessModule));
        if (ums_ctx == NULL) {
            CWARNING_LOG( "UmsProcessQueryCtx is null");
            return handler->key_count();
        }
        const ums_attr_t& ums_attr = ums_ctx->get_ums_attr_t();
        
        uint32_t attention_key = _params->attention_key_type();
        
        if (g_switches_on(rigq_short_attentions)) {
            if (add_attention_to_xbox_req(handler, ums_attr.ums_attention_short_attentions_list, attention_key) == -1) {
                CWARNING_LOG("add attention key error");
                if (_key_size < 1) {
                    return -1;
                } else {
                    return handler->key_count();
                }
            }
        }

        if (g_switches_on(rigq_clk_show_attentions)) {
            if (add_attention_to_xbox_req(handler, ums_attr.ums_attention_statics_click_show_list, attention_key) == -1) {
                CWARNING_LOG("add attention key error");
                if (_key_size < 1) {
                    return -1;
                } else {
                    return handler->key_count();
                }
            }
        }
        
        if (g_switches_on(rigq_primary_category_attentions)) {
            if (add_attention_to_xbox_req(handler, ums_attr.ums_primary_category_list, attention_key) == -1) {
                CWARNING_LOG("add attention key error");
                if (_key_size < 1) {
                    return -1;
                } else {
                    return handler->key_count();
                }
            }
        }

        if (g_switches_on(rigq_second_category_attentions)) {
            if (add_attention_to_xbox_req(handler, ums_attr.ums_secondary_category_list, attention_key) == -1) {
                CWARNING_LOG("add attention key error");
                if (_key_size < 1) {
                    return -1;
                } else {
                    return handler->key_count();
                }
            }
        }

        if (g_switches_on(rigq_news_style_attentions)) {
            if (add_attention_to_xbox_req(handler, ums_attr.ums_news_style_super_list, attention_key) == -1) {
                CWARNING_LOG("add attention key error");
                if (_key_size < 1) {
                    return -1;
                } else {
                    return handler->key_count();
                }
            }
        }

        if (g_switches_on(rigq_dislike_attentions)) {
            if (add_attention_to_xbox_req(handler, ums_attr.ums_attention_dislike_list, attention_key) == -1) {
                CWARNING_LOG("add attention key error");
                if (_key_size < 1) {
                    return -1;
                } else {
                    return handler->key_count();
                }
            }
        }

        if (g_switches_on(rigq_video_attentions)) {
            if (add_attention_to_xbox_req(handler, ums_attr.ums_attention_video_list, attention_key) == -1) {
                CWARNING_LOG("add attention key error");
                if (_key_size < 1) {
                    return -1;
                } else {
                    return handler->key_count();
                }
            }
        }

        if (g_switches_on(rigq_video_category_attentions)) {
            if (add_attention_to_xbox_req(handler, ums_attr.ums_video_category_list, attention_key) == -1) {
                CWARNING_LOG("add attention key error");
                if (_key_size < 1) {
                    return -1;
                } else {
                    return handler->key_count();
                }
            }
        }

        if (g_switches_on(rigq_video_sub_category_attentions)) {
            if (add_attention_to_xbox_req(handler, ums_attr.ums_video_sub_category_list, attention_key) == -1) {
                CWARNING_LOG("add attention key error");
                if (_key_size < 1) {
                    return -1;
                } else {
                    return handler->key_count();
                }
            }
        }
    }

    
    // for adv request    
    for (iterator iter = _adv_list->begin(); iter != _adv_list->end(); ++iter) {
        if (handler->add_key("%lu_%u", (*iter)->idea_id, adv_key) >= 0) {
            _key_size++;
        } else {
            CWARNING_LOG("add adv key error");
            if (_key_size < 1) {
                return -1;
            } else {
                return handler->key_count();
            }
        }
        CDEBUG_LOG("xbox add_key ad_key[%lu_%u]", (*iter)->idea_id, adv_key);
    }

    return handler->key_count();
}
int RigqParallelRequest::parse_xbox_attention_res(xbox::XboxHandle* handler, xbox::RawResultSet& result, 
    const vector<ums_common_item> & ums_attention_list, size_t curr_result_idx)
{
    std::vector<float> attention_vec;
    size_t list_size = ums_attention_list.size();

    for (size_t i = 0; i < list_size && i < _attention_key_size; i++) {
        user_ads_vector_xbox::UserAdsVector embedding_vector;
        xbox::xbox_result_status_t status = 
                user_ads_vector_xbox::UserAdsVector::extract(result, 
                                                             curr_result_idx++, &embedding_vector);
        if (status != xbox::XBOX_RESULT_OK) {
            CDEBUG_LOG("attention[%s] num[%u] term_vector extract xbox result failed.",
                       ums_attention_list[i].term, i);
            continue;
        }
        
        attention_vec.clear();
        for (uint32_t idx = 0; idx < embedding_vector.score_size(); idx++) {
            attention_vec.push_back(embedding_vector.score(idx));
            CDEBUG_LOG("attention_vec idx[%u] value[%f].", idx, attention_vec[idx]);
        }
        TD(_q_ctx)._tag_vec_list.push_back(attention_vec);
        CDEBUG_LOG("attention[%s] vector save done.", ums_attention_list[i].term);
    }

    return curr_result_idx;
}



int RigqParallelRequest::parse_response(xbox::XboxHandle* handler)
{
    if (handler == NULL) {
        CFATAL_LOG("rigq_parallel_request handler is null");
        return -1;
    }
 
    xbox::RawResultSet result;
    CHECK_STAT((handler->get_result(&result) >= 0), -1, "xbox seek failed");
    uint32_t result_num = 0;
    ThreadData& td = TD(_q_ctx);
    aspreq_data_t& aspreq_data = TD(_q_ctx).aspreq_data;
    
    // parse tag vector
    std::vector<float> tag_vec;
    // news_attention has weith and item two members, get it's item value
    for (std::vector<news_attention_item>::iterator vec_it = 
            aspreq_data.news_attention_list.begin();
            vec_it != aspreq_data.news_attention_list.end() && result_num < _tag_key_size; 
            vec_it++, result_num++) {
        user_ads_vector_xbox::UserAdsVector embedding_vector;
        xbox::xbox_result_status_t status = 
                user_ads_vector_xbox::UserAdsVector::extract(result, 
                                                             result_num, &embedding_vector);
        if (status != xbox::XBOX_RESULT_OK) {
            CDEBUG_LOG("tag[%s] num[%u] term_vector extract xbox result failed.",
                       vec_it->item, result_num);
            continue;
        }
        
        tag_vec.clear();
        for (uint32_t idx = 0; idx < embedding_vector.score_size(); idx++) {
            tag_vec.push_back(embedding_vector.score(idx));
            CDEBUG_LOG("tag_vec idx[%u] value[%f].", idx, tag_vec[idx]);
            
        }
        TD(_q_ctx)._tag_vec_list.push_back(tag_vec);
        CDEBUG_LOG("tag[%s] vector save done.", vec_it->item);
    }
    
    if (g_switches_on(rigq_add_ums_attention) &&
            _params->use_attention_for_rigq()) {
        UmsProcessQueryCtx* ums_ctx = dynamic_cast<UmsProcessQueryCtx*>(
                GET_MODULE_CONTEXT(_q_ctx, UmsProcessModule));
        if (ums_ctx == NULL) {
            CWARNING_LOG( "UmsProcessQueryCtx is null");
            return 0;
        }
        const ums_attr_t& ums_attr = ums_ctx->get_ums_attr_t();
        
        if (g_switches_on(rigq_short_attentions)) {
            result_num = parse_xbox_attention_res(handler, result, ums_attr.ums_attention_short_attentions_list, result_num);
        }

        if (g_switches_on(rigq_clk_show_attentions)) {
            result_num = parse_xbox_attention_res(handler, result, ums_attr.ums_attention_statics_click_show_list, result_num);
        }
        
        if (g_switches_on(rigq_primary_category_attentions)) {
            result_num = parse_xbox_attention_res(handler, result, ums_attr.ums_primary_category_list, result_num);
        }

        if (g_switches_on(rigq_second_category_attentions)) {
            result_num = parse_xbox_attention_res(handler, result, ums_attr.ums_secondary_category_list, result_num);
        }

        if (g_switches_on(rigq_news_style_attentions)) {
            result_num = parse_xbox_attention_res(handler, result, ums_attr.ums_news_style_super_list, result_num);
        }

        if (g_switches_on(rigq_dislike_attentions)) {
            result_num = parse_xbox_attention_res(handler, result, ums_attr.ums_attention_dislike_list, result_num);
        }

        if (g_switches_on(rigq_video_attentions)) {
            result_num = parse_xbox_attention_res(handler, result, ums_attr.ums_attention_video_list, result_num);
        }

        if (g_switches_on(rigq_video_category_attentions)) {
            result_num = parse_xbox_attention_res(handler, result, ums_attr.ums_video_category_list, result_num);
        }

        if (g_switches_on(rigq_video_sub_category_attentions)) {
            result_num = parse_xbox_attention_res(handler, result, ums_attr.ums_video_sub_category_list, result_num);
        }
    }
        

    // parse adv vector
    for (iterator iter = _adv_list->begin(); 
            iter != _adv_list->end() && result_num < _key_size; 
            iter++, result_num++) {
        user_ads_vector_xbox::UserAdsVector embedding_vector;
        xbox::xbox_result_status_t status = 
                user_ads_vector_xbox::UserAdsVector::extract(result, 
                                                             result_num, &embedding_vector);
        if (status != xbox::XBOX_RESULT_OK) {
            CDEBUG_LOG("ideaid[%lu] num[%u] ads_vector extract xbox result failed.",
                       (*iter)->idea_id, result_num);
            continue;
        }
        //save page ads vector
        for (uint32_t idx = 0; idx < embedding_vector.score_size(); idx++) {
            ((*iter)->page_ad_vec).push_back(embedding_vector.score(idx));        
            CDEBUG_LOG("adv idea[%lu] idx[%u] , vector value[%f].", 
                       (*iter)->idea_id, idx, ((*iter)->page_ad_vec)[idx]);
        }
    }

    return 0;
}


int CuidChurnRatioParallelRequest::set_data(im::remix::QueryContext* ctx,
        adv_list_t* adv_list,
        const PluginParams* params) {
    if (ctx == NULL || adv_list == NULL || params == NULL) {
        CWARNING_LOG("ctx or adv_list or params is null");
        return -1;
    }
    _q_ctx = ctx;
    _adv_list = adv_list;
    _params = params;
    return 0;
}

int CuidChurnRatioParallelRequest::fill_request(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("cuid_churn_ratio_parallel_request handler is null");
        return -1;
    }
    ThreadData& td = TD(_q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    uint32_t cuid_churn_ratio_mode = _params->cuid_churn_ratio_mode();
    CDEBUG_LOG("cuid churn ratio mode[%u]", _params->cuid_churn_ratio_mode());
    if (cuid_churn_ratio_mode != 0) {
        string id_key;
        switch (cuid_churn_ratio_mode) {
        case 1:
            id_key = aspreq_data.mob_cuid;
            break;
        case 2:
            id_key = aspreq_data.baidu_id;
            break;
        default:
            break;
        }
        CDEBUG_LOG("id_key is [%s].", id_key.c_str());
        if ( handler->add_key("%u:%s", cuid_churn_ratio_mode, id_key.c_str())) {
            CWARNING_LOG("add id_key error");
            return -1;
        }
    CDEBUG_LOG("xbox add_key mode[%u] id_key[%s]", cuid_churn_ratio_mode, id_key.c_str());
        _key_size++;
    }
    return handler->key_count();
}

int CuidChurnRatioParallelRequest::parse_response(xbox::XboxHandle* handler)
{
    if (handler == NULL) {
        CFATAL_LOG("cookie_brand_parallel_request handler is null");
        return -1;
    }
    xbox::RawResultSet result;
    CHECK_STAT((handler->get_result(&result) >= 0), -1, "xbox seek failed");
    uint32_t i = 0;
    cuidchurnratio::CuidChurnRatio cuid_churn_ratio;
    xbox::xbox_result_status_t status = cuidchurnratio::CuidChurnRatio::extract(result, i, &cuid_churn_ratio);
    if (status != xbox::XBOX_RESULT_OK) {
        CDEBUG_LOG("extract xbox result failed");
        return -1;
    }
    CDEBUG_LOG("churn ratio[%.2f] extract cuid_churn_ratio xbox", cuid_churn_ratio.churn_ratio());
    TD(_q_ctx).cuid_churn_ratio = cuid_churn_ratio.churn_ratio();
    return 0;
}

int EmbVectorParallelRequest::set_data(im::remix::QueryContext* ctx, adv_list_t* adv_list, const PluginParams* params) {
    if (ctx == NULL || adv_list == NULL || params == NULL) {
        CWARNING_LOG("ctx or adv_list or params is null");
        return -1;
    }
    _q_ctx = ctx;
    _adv_list = adv_list;
    _params = params;
    return 0;
}

int EmbVectorParallelRequest::fill_request(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("emb_vector_parallel_request handler is null");
        return -1;
    }
    ThreadData& td = TD(_q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    CDEBUG_LOG("fill embvector request. video_vid[%s]", aspreq_data.video_vid);
    
    if (handler->add_key("%s_v_brands", aspreq_data.video_vid) < 0) {
        CWARNING_LOG("add video_vid_key error");
        return -1;
    }
    _key_size++;

    if (handler->add_key("%s_v", aspreq_data.video_vid) < 0) {
        CWARNING_LOG("add video_vid_key error");
        return -1;
    }
    _key_size++;
    for (iterator iter = _adv_list->begin(); iter != _adv_list->end(); ++iter) {
        advt_data_t* adv = *iter;
        CDEBUG_LOG("fill embvector request. idea_id[%u]", adv->idea_id);
        if (g_switches_on(pa_sim_filter) && adv->product_list.size() > 0
                && (adv->ad_type == PA_CAMPAIGN_AD_TYPE || adv->ad_type == PA_PRODUCT_AD_TYPE)) {
            if (handler->add_key("%lu_%lu_a", adv->idea_id, adv->product_list[0]) >= 0) {
                _key_size++;
            } else {
                CWARNING_LOG("add pa idea_id_key error");
            }
        } else {
            if (handler->add_key("%lu_a", adv->idea_id) >= 0) {
                _key_size++;
            } else {
                CWARNING_LOG("add idea_id_key error");
            }
        }
    }
    return handler->key_count();
}

int EmbVectorParallelRequest::parse_response(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("emb_vector_parallel_request handler is null");
        return -1;
    }
    xbox::RawResultSet result;
    CHECK_STAT((handler->get_result(&result) >= 0), -1, "xbox seek failed");
    uint32_t i = 0;
    
    strategyxbox::VideoAdSemVec brands_from_title;
    xbox::xbox_result_status_t status = strategyxbox::VideoAdSemVec::extract(result, i, &brands_from_title);
    if (status != xbox::XBOX_RESULT_OK) {
        CDEBUG_LOG("video_vid[%s] brands from title extraction failed", TD(_q_ctx).aspreq_data.video_vid);
        TD(_q_ctx)._brands_from_video_title = "";
    } else {
        if (brands_from_title.sem_vecs_size() > 0) {
            TD(_q_ctx)._brands_from_video_title = brands_from_title.sem_vecs(0).c_str();
        } else {
            TD(_q_ctx)._brands_from_video_title = "";
        }
    }
    CDEBUG_LOG("brands_from_video_time is %s", TD(_q_ctx)._brands_from_video_title.c_str());
    i++;

    strategyxbox::VideoAdSemVec videoVec;
    status = strategyxbox::VideoAdSemVec::extract(result, i, &videoVec);
    if (status != xbox::XBOX_RESULT_OK) {
        CDEBUG_LOG("video_vid[%s] semvec extract xbox result failed", TD(_q_ctx).aspreq_data.video_vid);
        return -1;
    }
    str_to_float_vector(videoVec.sem_vecs(0).c_str(), ' ', TD(_q_ctx)._video_title_vec);
    if (videoVec.sem_vecs_size() > 1) {
        str_to_float_vector(videoVec.sem_vecs(1).c_str(), ' ', TD(_q_ctx)._video_tag_vec);
    }
    i++;
    for (iterator iter = _adv_list->begin(); iter != _adv_list->end(), i < _key_size; ++iter, ++i) {
        advt_data_t* adv = *iter;
        strategyxbox::VideoAdSemVec ideaVec;
        status = strategyxbox::VideoAdSemVec::extract(result, i, &ideaVec);
        if (status != xbox::XBOX_RESULT_OK) {
            CDEBUG_LOG("idea_id[%lu] semvec  extract xbox result failed", adv->idea_id);
            continue;
        }
        CDEBUG_LOG("idea_id[%lu] semvec[%s] extract idea sem vec xbox", 
                adv->idea_id, ideaVec.sem_vecs(0).c_str());

        str_to_float_vector(ideaVec.sem_vecs(0).c_str(), ' ', adv->sem_vec);
    }

    return 0;
}

int UserLevelSearchParllelRequest::set_data(im::remix::QueryContext* ctx,
        adv_list_t* adv_list, const PluginParams* params) {
    if (ctx == NULL || adv_list == NULL || params == NULL) {
        CFATAL_LOG("ctx or adv_list or params is null");
        return -1;
    }
    _q_ctx = ctx;
    _params = params;
    _adv_list = adv_list;
    return 0;
}

int UserLevelSearchParllelRequest::fill_request(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("user_level_search handler is null");
        return -1;
    }
    CDEBUG_LOG("user_level_xbox fill_request");
    ThreadData& td = TD(_q_ctx);

    // add cuid
    if (td.aspreq_data.mob_cuid[0] != '\0') {
        if (handler->add_key("%s", td.aspreq_data.mob_cuid) < 0) {
            _status.push_back(-1);
            CDEBUG_LOG("user_level_request add cuid key error");
        } else {
            _status.push_back(0);
            _key_size++;
            CDEBUG_LOG("user_level_request add cuid key [%s]", td.aspreq_data.mob_cuid);
        }
    }

    // add baidu_id
    if (td.aspreq_data.baidu_id[0] != '\0') {
        if (handler->add_key("%s", td.aspreq_data.baidu_id) < 0) {
            _status.push_back(-1);
            CDEBUG_LOG("user_level_request add baidu_id key error");
        } else {
            _status.push_back(0);
            _key_size++;
            CDEBUG_LOG("user_level_request add baidu_id key [%s]", td.aspreq_data.baidu_id);
        }
    }

    if (_key_size < 1) {
        return -1;
    }
    CDEBUG_LOG("the key size is [%u]", _key_size);
    return handler->key_count();
}

int UserLevelSearchParllelRequest::parse_response(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("user_level handler is null");
        return -1;
    }
    xbox::RawResultSet result;
    if (handler->get_result(&result) < 0) {
        CWARNING_LOG("xbox get_result failed in UserLevelSearchParllelRequest");
        return -1;
    }
    ThreadData& td = TD(_q_ctx);
    user_level::UserLevel user_level_result;

    // 脠莽鹿没虏茅虏禄碌陆xbox拢卢脛脟脙麓掳麓脮脮脰脨露脠脙么赂脨脠脣脠潞陆酶脨脨麓貌脩鹿
    TD(_q_ctx)._user_level = USER_LEVEL_MEDIUM_SENSITIVE;

    for (uint32_t i = 0; i < _status.size(); i++) {
        if (_status[i] < 0) {
            continue;
        }
        xbox::xbox_result_status_t status = user_level::UserLevel::extract(result, i, &user_level_result);
        if (status != xbox::XBOX_RESULT_OK) {
            CDEBUG_LOG("extract xbox result failed");
            continue;
        } else {
            TD(_q_ctx)._user_level = user_level_result.level();
            CDEBUG_LOG("parse user_level[%u] from xbox", TD(_q_ctx)._user_level);
            break;
        }
    }

    return 0;
}


// richq v5 adv vector
int RichqAdvVectorSearchParllelRequest::set_data(im::remix::QueryContext* ctx,
        adv_list_t* adv_list, const PluginParams* params) {
    if (ctx == NULL || adv_list == NULL || params == NULL) {
        CFATAL_LOG("ctx or adv_list or params is null");
        return -1;
    }
    _q_ctx = ctx;
    _params = params;
    _adv_list = adv_list;
    return 0;
}

int RichqAdvVectorSearchParllelRequest::fill_request(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("richq_adv_vector_search handler is null");
        return -1;
    }
    CDEBUG_LOG("richq_v5_adv_vector_xbox fill_request");
    prepare_adv_vector_map(_adv_list, _q_ctx);
    std::map<uint64_t, std::vector<double> > &adv_vector_map
            = TD(_q_ctx)._adv_vector_map;
    std::map<uint64_t, std::vector<double> >::iterator iter 
            = adv_vector_map.begin();
    while (iter != adv_vector_map.end()) {
        uint64_t ideaid = iter->first;
        if (handler->add_key("%lu", ideaid) < 0) {
            CWARNING_LOG("add adv key error");
            _status.emplace_back(-1);
        } else {
            CDEBUG_LOG("adv_key is [%lu].", ideaid);
            _key_size++;
            _status.emplace_back(0);
        }
        ++iter;
    }
    if (_key_size < 1) {
        return -1;
    }
    return handler->key_count();
}

int RichqAdvVectorSearchParllelRequest::parse_response(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("handler is null");
        return -1;
    }
    xbox::RawResultSet result;
    if (handler->get_result(&result) < 0) {
        CWARNING_LOG("xbox get_result failed in RichqAdvVectorSearchParllelRequest");
        return -1;
    }
    CDEBUG_LOG("richq_v5_adv_xbox parse_response");
    uint32_t i = 0;
    uint32_t k = 0;
    uint32_t length = _status.size();
    std::map<uint64_t, std::vector<double> > &adv_vector_map
            = TD(_q_ctx)._adv_vector_map;
    std::map<uint64_t, std::vector<double> >::iterator iter 
            = adv_vector_map.begin();
    for (; (iter != adv_vector_map.end()) && (k < length); ++k, ++iter) {
        CDEBUG_LOG("status[%d]", _status[k]);
        if (_status[k] < 0) {
            continue;
        }
        richq::FeedAdvSign richq_adv_sign;
        if (i > _key_size - 1) {
            continue;
        }
        xbox::xbox_result_status_t status = richq::FeedAdvSign::extract(
            result, i, &richq_adv_sign);
        ++i;
        if (status != xbox::XBOX_RESULT_OK) {
            CDEBUG_LOG("richq adv sign estract xbox result failed.");
            continue;
        }
        CDEBUG_LOG("adv[%lu] adv_vector_size[%u] extract richq_adv_sign xbox",
            iter->first, richq_adv_sign.adv_vector_size());
        for (int x = 0; x < richq_adv_sign.adv_vector_size(); x++) {
            iter->second.push_back(richq_adv_sign.adv_vector(x));
            CDEBUG_LOG("adv[%lu] vector[%d] [%lf]", iter->first, 
                x, richq_adv_sign.adv_vector(x));
        }
    }
    fill_adv_vector_map(_adv_list, _q_ctx);
    CDEBUG_LOG("welcome advs_multiaspect_is_click");
    filter_advs_multiaspect_is_click(_q_ctx);
    return 0;
}

int LastClkTitleVecParallelRequest::set_data(im::remix::QueryContext* ctx, 
        adv_list_t* adv_list, const PluginParams* params) {
    if (ctx == NULL || adv_list == NULL || params == NULL) {
        CFATAL_LOG("ctx or adv_list or params is null");
        return -1;
    }
    _q_ctx = ctx;
    _params = params;
    _adv_list = adv_list;
    return 0;
}

int LastClkTitleVecParallelRequest::fill_request(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("last_clk_title handler is null");
        return -1;
    }
    CDEBUG_LOG("last_clk_title_vec fill_request");
    prepare_adv_title_vec_map(_adv_list, _q_ctx, content_title_sign, video_title_sign);
    std::map<uint64_t, std::vector<double> > &adv_title_vec_map 
            = TD(_q_ctx)._adv_title_vec_map;
    std::map<uint64_t, std::vector<double> >::iterator iter 
            = adv_title_vec_map.begin();
    const std::string& tag = PD()->global_params_conf->title2vec_tag();
    while (iter != adv_title_vec_map.end()) {
        const std::string& key = std::to_string(iter->first) + "___" + tag; 
        if (handler->add_key("%s", key.c_str()) < 0) {
            CWARNING_LOG("last_clk_title key error");
            _status.push_back(-1);
        } else {
            CDEBUG_LOG("adv_title is [%s]", key.c_str()); 
            _key_size++;
            _status.push_back(0);
        }
        ++iter;
    }
    if (_key_size < 1) {
        return -1;
    }
    return handler->key_count();
}
char NEWS_CATEGORY_ADV_TRADE_DICT[] = "news_category_trade_dict";
int LastClkTitleVecParallelRequest::parse_response(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("handler is null");
        return -1;
    }
    xbox::RawResultSet result;
    if (handler->get_result(&result) < 0) {
        CWARNING_LOG("xbox get_result failed in LastClkTitleVecParallelRequest");
        return -1;
    }
    CDEBUG_LOG("last_clk_title_xbox parse_response");
    uint32_t i = 0;
    uint32_t k = 0;
    uint32_t length = _status.size();
    std::map<uint64_t, std::vector<double> > &adv_title_vec_map 
            = TD(_q_ctx)._adv_title_vec_map;
    std::map<uint64_t, std::vector<double> >::iterator iter 
            = adv_title_vec_map.begin();
    for (; (iter != adv_title_vec_map.end()) && (k < length); ++k, ++iter) {
        CDEBUG_LOG("status[%d]", _status[k]);
        if (_status[k] < 0) {
            continue;
        }
        if (i > _key_size - 1) {
            continue;
        }
        title2vec::Title2Vec title_vec_sign;             
        xbox::xbox_result_status_t status = title2vec::Title2Vec::extract(
            result, i, &title_vec_sign);
        ++i;
        if (status != xbox::XBOX_RESULT_OK) {
            CDEBUG_LOG("last_clk_title extract xbox result failed");
            continue;
        }

        if (TD(_q_ctx).aspreq_data.content_title[0] !='\0' && 
            iter->first == content_title_sign && 
            last_title_vec.size() == 0) {
            for (int j = 0; j < title_vec_sign.score_size(); j++) {
                last_title_vec.push_back(title_vec_sign.score(j));
                CDEBUG_LOG("title_vec index[%u] value[%lf]", j, title_vec_sign.score(j));
            }
            CDEBUG_LOG("last_clk_title find title_vec_size[%u]", last_title_vec.size());
        }


        if (TD(_q_ctx).aspreq_data.video_title[0] != '\0' && 
            iter->first == video_title_sign && 
            last_video_vec.size() == 0) {
            for (int j = 0; j < title_vec_sign.score_size(); j++) {
                last_video_vec.push_back(title_vec_sign.score(j));
                CDEBUG_LOG("video_title_vec index[%u] value[%lf]", j, title_vec_sign.score(j));
            }
            CDEBUG_LOG("last_clk_title find video_vec_size[%u]", last_video_vec.size());
        }

        for (int j = 0; j < title_vec_sign.score_size(); j++) {
            iter->second.push_back(title_vec_sign.score(j));
            CDEBUG_LOG("last_clk_title index[%u] vector_value[%lf]", j, title_vec_sign.score(j));
        }
        
    }    
    CDEBUG_LOG("before last_clk_adv filter, adv_size[%u]", _adv_list->size());
    if (g_switches_on(enable_last_clk_no_title_vector_trade_filter) &&
        last_video_vec.size() == 0 &&
        last_title_vec.size() == 0) {
        const feed::feedas::new_dict::z::LastClkNewsTradeDict::V* ecom3_trade1_ptr = NULL;
        std::vector<uint64_t> trade1_white_vector;
        if ((ecom3_trade1_ptr = LastClkNewsTradeDict::seek(TD(_q_ctx).aspreq_data.news_category)) != NULL) {
            for (int i = 0; i < ecom3_trade1_ptr->trade1_size(); i++) {
                trade1_white_vector.push_back(ecom3_trade1_ptr->trade1(i));
                CDEBUG_LOG("push trade1[%u] into white list", ecom3_trade1_ptr->trade1(i));
            }
        }
        if ((ecom3_trade1_ptr = LastClkNewsTradeDict::seek(TD(_q_ctx).aspreq_data.video_first_level_trade)) != NULL) {
            for (int i = 0; i < ecom3_trade1_ptr->trade1_size(); i++) {
                trade1_white_vector.push_back(ecom3_trade1_ptr->trade1(i));
                CDEBUG_LOG("push trade1[%u] into white list", ecom3_trade1_ptr->trade1(i));
            }
        }
        if (trade1_white_vector.size() == 0) {
            const std::string& trade1_white_list = PD()->global_params_conf->last_clk_not_title_vector_trade1_list();
            for (iterator it = _adv_list->begin(); it != _adv_list->end();) {
                advt_data_t* adv = *it;
                CDEBUG_LOG("meg_trade1[%u]", adv->meg_trade1);
                if (!is_intvalue_in_config(trade1_white_list, adv->meg_trade1)) {
                    CDEBUG_LOG("trade1[%u] not in default_trade1_list[%s], remove adv[%lu]", adv->meg_trade1, trade1_white_list.c_str(), adv->idea_id);
                    RECORD_ADV_MONITOR(_q_ctx, *it, LK_NOT_TITLE_VEC_DEFAULT_TRADE1_FLT_NUM, -1);
                    DEBUG_RECORD_DELETED_ADV(adv, "trade1 filter");
                    it = _adv_list->delete_adv(it, LK_NOT_TITLE_VEC_DEFAULT_TRADE1_FLT_NUM);
                } else {
                    it++;
                }
            }
        } else {
            for (iterator it = _adv_list->begin(); it != _adv_list->end();) {
                advt_data_t* adv = *it;
                CDEBUG_LOG("meg_trade1[%u]", adv->meg_trade1);
                if (std::find(trade1_white_vector.begin(), trade1_white_vector.end(), adv->meg_trade1) == 
                    trade1_white_vector.end()) {
                    CDEBUG_LOG("trade1[%u] not in white_trade1_list, remove adv[%lu]", adv->meg_trade1, adv->idea_id);
                    RECORD_ADV_MONITOR(_q_ctx, *it, LK_NOT_TITLE_VEC_TRADE1_FLT_NUM, -1);
                    DEBUG_RECORD_DELETED_ADV(adv, "trade1 filter");
                    it = _adv_list->delete_adv(it, LK_NOT_TITLE_VEC_TRADE1_FLT_NUM);
                } else {
                    it++;
                }
            }
        }
    } else {
        uint32_t before_filter_num = _adv_list->size();
        int ret = filter_last_clk_adv_candidate(_q_ctx, _adv_list, &last_title_vec, &last_video_vec);
        if (ret < 0) {
            CDEBUG_LOG("filter_last_clk_adv_candidate return non-zero");
        }
        uint32_t after_filter_num = _adv_list->size();
    }
    CDEBUG_LOG("after last_clk_adv filter, adv_size[%u]", _adv_list->size());
    return 0;
}


int MaterialSelectParallelRequest::set_data(
        im::remix::QueryContext* ctx,
        adv_list_t* adv_list, 
        const PluginParams* params) {
    if (ctx == NULL || adv_list == NULL || params == NULL) {
        CWARNING_LOG("ctx or adv_list or params is null");
        return -1;
    }
    _q_ctx = ctx;
    _adv_list = adv_list;
    _params = params;
    return 0;
}

int MaterialSelectParallelRequest::fill_request(
        xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("MaterialSelectParllelRequest handler is null");
        return -1;
    }
    
    if (_params == NULL) {
        CDEBUG_LOG("_params is null");
        return -1;
    }

    uint32_t image_type= 0;
    uint32_t src_image_type = 0;
    uint32_t adv_image_type= 0;
    int src_id = 0;
    ThreadData& td = TD(_q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    const ImageParams* image_params = NULL;

    for (uint32_t src_idx = 0; src_idx < aspreq_data.src_num; ++src_idx) {
        src_id = aspreq_data.src_id[src_idx];
        image_params = get_img_params_by_src_id(_params, src_id);
        if (image_params != NULL) {
            CDEBUG_LOG("get the legel image_params");
            break;
        }
    }

    if (image_params != NULL) {
        src_image_type = image_params->image_type();
        CDEBUG_LOG("get image_type[%u] for src_id[%d]", 
                src_image_type, src_id);
    } else {
        CDEBUG_LOG("no image_params");
        return -1;
    }
    for (iterator iter = _adv_list->begin(); iter != _adv_list->end(); ++iter) {
        
        adv_image_type = (*iter)->image_type;
        if (adv_image_type != 0) {
            image_type = adv_image_type; 
            CDEBUG_LOG("get adv image_type[%u] for ideaid[%lu]", 
                    image_type, (*iter)->idea_id);
        } else {
            image_type = src_image_type;
            CDEBUG_LOG("get src image_type[%u] for ideaid[%lu]", 
                    image_type, (*iter)->idea_id);
        }

        if (handler->add_key("%lu-%u", (*iter)->idea_id, image_type) >= 0) {
            _key_size++;
        } else {
            CWARNING_LOG("add key error");
            if (_key_size < 1) {
                return -1;
            } else {
                return handler->key_count();
            }
        }
        CDEBUG_LOG("xbox add_key[%lu-%u]", (*iter)->idea_id, image_type);
    }
    return handler->key_count();
}

int MaterialSelectParallelRequest::parse_response(
        xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("material_select_parallel_request handler is null");
        return -1;
    }
 
    xbox::RawResultSet result;
    CHECK_STAT((handler->get_result(&result) >= 0), -1, "xbox seek failed");
    uint32_t result_num = 0;
    aspreq_data_t& aspreq_data = TD(_q_ctx).aspreq_data;
 
    for (iterator iter = _adv_list->begin(); 
            iter != _adv_list->end() && result_num < _key_size; 
            ++iter, ++result_num) {
        strategyxbox::IdeaidMaterial ideaid_material;
        xbox::xbox_result_status_t status =
            strategyxbox::IdeaidMaterial::extract(result,
                    result_num, &ideaid_material);
        if (status != xbox::XBOX_RESULT_OK) {
            CDEBUG_LOG("ideaid[%lu] num[%u] ads_material_vector extract xbox result failed!",
                    (*iter)->idea_id, result_num);
            continue;
        }
        for (uint32_t i = 0; i < ideaid_material.material_size(); i++) {
            (*iter)->material_vec.push_back(ideaid_material.material(i));
            CDEBUG_LOG("adv[%lu] [%u]th material val [%s]", 
                    (*iter)->idea_id, i, ideaid_material.material(i).c_str());
        }
        if (!g_switches_on(bes_mt_transform_xbox)) {
            //??脢卤????,脰禄???脙碌?脪禄?????脭潞????脺虏?xbox?脪碌?????
            bes_mt_transform_candidate_t bes_mt_transform_element;
            bes_mt_transform_element.image_type = (*iter)->image_type;
            bes_mt_transform_element.mt_id = get_mt_id_by_image_type((*iter)->image_type);
            for (uint32_t i = 0; i < ideaid_material.material_size(); i++) {
                bes_mt_transform_element.urls.push_back(ideaid_material.material(i));
                CDEBUG_LOG("bes_mt_transform_element adv[%lu] [%u]th material val [%s]",
                        (*iter)->idea_id, i, ideaid_material.material(i).c_str());
            }
            (*iter)->bes_mt_transform_material.push_back(bes_mt_transform_element);
            CDEBUG_LOG("bes_mt_transform_material push image_type[%u] mt_id[%u] urlsize[%u]",
                    bes_mt_transform_element.image_type, bes_mt_transform_element.mt_id,
                    bes_mt_transform_element.urls.size());
        }
        (*iter)->material_status = 1;
        (*iter)->pic3_pic_big_status = 1;
    }
    return 0;
}

int BesTuAdSessionParallelRequest::set_data(
        im::remix::QueryContext* ctx,
        adv_list_t* adv_list, 
        const PluginParams* params) {
    if (ctx == NULL || adv_list == NULL || params == NULL) {
        CWARNING_LOG("ctx or adv_list or params is null");
        return -1;
    }
    _q_ctx = ctx;
    _adv_list = adv_list;
    _params = params;
    _status.reserve((*_adv_list).size());
    return 0;
}

int BesTuAdSessionParallelRequest::fill_request(
        xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("BesTuAdSessionParallelRequest handler is null");
        return -1;
    }
      
    ThreadData& td = TD(_q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    CDEBUG_LOG("BesTuAdSession sbox request start");
    for (iterator iter = _adv_list->begin(); iter != _adv_list->end(); ++iter) {
        advt_data_t* adv = *iter;
        if (adv == NULL) {
            CFATAL_LOG("adv_list iterator is null");
            return -1;
        }
        if (handler->add_key("%s_%u", td.aspreq_data.chargelog[0].tu, adv->user_id) >= 0) {
            _status.push_back(0);
            CDEBUG_LOG("BesTuAdSession add sbox: key[%s|%u]", td.aspreq_data.chargelog[0].tu, adv->user_id);
        } else {
            _status.push_back(1);
            CDEBUG_LOG("BesTuAdSession sbox request error: key[%s|%u]", td.aspreq_data.chargelog[0].tu, adv->user_id);
        }

        if (handler->add_key("%s_%lu", td.aspreq_data.chargelog[0].tu, adv->unit_id) >= 0) {
            _status.push_back(0);
            CDEBUG_LOG("BesTuAdSession add sbox: key[%s|%lu]", td.aspreq_data.chargelog[0].tu, adv->unit_id);
        } else {
            _status.push_back(1);
            CDEBUG_LOG("BesTuAdSession sbox request error: key[%s|%lu]", td.aspreq_data.chargelog[0].tu, adv->unit_id);
        }
    }
    return handler->key_count();
}
void set_tu_userid_profile_schema_new(const tu_adv_profile_info & input, std::string & output) {
    if (input.eshow > 0){
        float pcoc = input.click == 0 ? 0 : input.qleft * 1.0 / Q_FACTOR / input.click - 1;
        output = std::to_string(input.eshow) + '#' + std::to_string(input.click) + '#' + std::to_string(pcoc);
        CDEBUG_LOG("output is %s", output.c_str());
    }
}

int BesTuAdSessionParallelRequest::parse_response(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("handler is null");
        return -1;
    }
    xbox::RawResultSet result;
    CHECK_STAT((handler->get_result(&result) >= 0), -1, "xbox seek failed");
    xbox::xbox_result_status_t status;
    uint32_t request_idx = 0;
    uint32_t res_index = 0;

    uint64_t cur_timestamp = get_us_time() / 1000 / 1000;
    if (FLAGS_bda_test) {
        cur_timestamp = 1693281600; // 2023-08-29 12:00:00
    }
    uint32_t sec_one_bucket = PD()->global_params_conf->sec_one_bucket();
    CDEBUG_LOG("cur timestamp[%lu]", cur_timestamp);

    for (iterator adv_iter = _adv_list->begin(); adv_iter != _adv_list->end(); ++adv_iter) {
        advt_data_t* adv = *adv_iter;
        if (adv == NULL) {
            CFATAL_LOG("adv_list iterator is null");
            return -1;
        }
        if (request_idx < _status.size() && _status[request_idx] == 0) {
            strategyxbox::BesTuCustEshowClickData conv_list;
            xbox::xbox_result_status_t status = strategyxbox::BesTuCustEshowClickData::extract(result, res_index, &conv_list);
            tu_adv_profile_info tu_userid_profile_info_8hours;
            tu_adv_profile_info tu_userid_profile_info_4hours;
            tu_adv_profile_info tu_userid_profile_info_2hours;
            tu_adv_profile_info tu_userid_profile_info_1hours;
            for(int i = 0; i < conv_list.bes_tu_cust_eshow_click_list_size(); i++){
                const strategyxbox::BesTuCustEshowClickItem & conv_item = conv_list.bes_tu_cust_eshow_click_list(i);
                uint64_t timestamp = conv_item.timestamp();
                CDEBUG_LOG("conv_item timestamp[%lu]", timestamp);
                if (timestamp * sec_one_bucket + ONE_HOUR_SEC > cur_timestamp){
                    tu_userid_profile_info_1hours.eshow += conv_item.eshow();
                    tu_userid_profile_info_1hours.click += conv_item.click();
                    tu_userid_profile_info_1hours.qleft += conv_item.qleft();
                }
                if (timestamp * sec_one_bucket + ONE_HOUR_SEC * 2 > cur_timestamp){
                    tu_userid_profile_info_2hours.eshow += conv_item.eshow();
                    tu_userid_profile_info_2hours.click += conv_item.click();
                    tu_userid_profile_info_2hours.qleft += conv_item.qleft();
                }
                if (timestamp * sec_one_bucket + ONE_HOUR_SEC * 4 > cur_timestamp){
                    tu_userid_profile_info_4hours.eshow += conv_item.eshow();
                    tu_userid_profile_info_4hours.click += conv_item.click();
                    tu_userid_profile_info_4hours.qleft += conv_item.qleft();
                }
                if (timestamp * sec_one_bucket + ONE_HOUR_SEC * 8 > cur_timestamp){
                    tu_userid_profile_info_8hours.eshow += conv_item.eshow();
                    tu_userid_profile_info_8hours.click += conv_item.click();
                    tu_userid_profile_info_8hours.qleft += conv_item.qleft();
                }
            }
            set_tu_userid_profile_schema_new(tu_userid_profile_info_8hours, adv->tu_userid_8h_profile_schema);
            set_tu_userid_profile_schema_new(tu_userid_profile_info_4hours, adv->tu_userid_4h_profile_schema);
            set_tu_userid_profile_schema_new(tu_userid_profile_info_2hours, adv->tu_userid_2h_profile_schema);
            set_tu_userid_profile_schema_new(tu_userid_profile_info_1hours, adv->tu_userid_1h_profile_schema);
            res_index++;
        }
        request_idx++;

        if (request_idx < _status.size() && _status[request_idx] == 0) {
            strategyxbox::BesTuCustEshowClickData conv_list;
            xbox::xbox_result_status_t status = strategyxbox::BesTuCustEshowClickData::extract(result, res_index, &conv_list);
            tu_adv_profile_info tu_unitid_profile_info_8hours;
            tu_adv_profile_info tu_unitid_profile_info_4hours;
            tu_adv_profile_info tu_unitid_profile_info_2hours;
            tu_adv_profile_info tu_unitid_profile_info_1hours;
            for(int i = 0; i < conv_list.bes_tu_cust_eshow_click_list_size(); i++){
                const strategyxbox::BesTuCustEshowClickItem & conv_item = conv_list.bes_tu_cust_eshow_click_list(i);
                uint64_t timestamp = conv_item.timestamp();
                CDEBUG_LOG("conv_item timestamp[%lu]", timestamp);
                if (timestamp * sec_one_bucket + ONE_HOUR_SEC > cur_timestamp){
                    tu_unitid_profile_info_1hours.eshow += conv_item.eshow();
                    tu_unitid_profile_info_1hours.click += conv_item.click();
                    tu_unitid_profile_info_1hours.qleft += conv_item.qleft();
                }
                if (timestamp * sec_one_bucket + ONE_HOUR_SEC * 2 > cur_timestamp){
                    tu_unitid_profile_info_2hours.eshow += conv_item.eshow();
                    tu_unitid_profile_info_2hours.click += conv_item.click();
                    tu_unitid_profile_info_2hours.qleft += conv_item.qleft();
                }
                if (timestamp * sec_one_bucket + ONE_HOUR_SEC * 4 > cur_timestamp){
                    tu_unitid_profile_info_4hours.eshow += conv_item.eshow();
                    tu_unitid_profile_info_4hours.click += conv_item.click();
                    tu_unitid_profile_info_4hours.qleft += conv_item.qleft();
                }
                if (timestamp * sec_one_bucket + ONE_HOUR_SEC * 8 > cur_timestamp){
                    tu_unitid_profile_info_8hours.eshow += conv_item.eshow();
                    tu_unitid_profile_info_8hours.click += conv_item.click();
                    tu_unitid_profile_info_8hours.qleft += conv_item.qleft();
                }
            }
            set_tu_userid_profile_schema_new(tu_unitid_profile_info_8hours, adv->tu_unitid_8h_profile_schema);
            set_tu_userid_profile_schema_new(tu_unitid_profile_info_4hours, adv->tu_unitid_4h_profile_schema);
            set_tu_userid_profile_schema_new(tu_unitid_profile_info_2hours, adv->tu_unitid_2h_profile_schema);
            set_tu_userid_profile_schema_new(tu_unitid_profile_info_1hours, adv->tu_unitid_1h_profile_schema);
            res_index++;
        }
        request_idx++;
    }
    return 0;

}

int GameInterestQueryParallelRequest::set_data(
        im::remix::QueryContext* ctx,
        adv_list_t* adv_list,
        const PluginParams* params) {
    if (ctx == NULL || adv_list == NULL || params == NULL) {
        CWARNING_LOG("ctx or adv_list or params is null");
        return -1;
    }
    _q_ctx = ctx;
    _adv_list = adv_list;
    _params = params;
    return 0;
}

int GameInterestQueryParallelRequest::fill_request(
        xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("game_interest_query_parallel_request");
        return -1;
    }
    if (_q_ctx == NULL) {
        CWARNING_LOG("_q_ctx is null");
        return -1;
    }
    CDEBUG_LOG("start game interest query parallel request");
    KaiwuProcessQueryCtx* kaiwu_ctx =
        dynamic_cast<KaiwuProcessQueryCtx*>(GET_MODULE_CONTEXT(_q_ctx, KaiwuProcessModule));
    CHECK_STAT(kaiwu_ctx != NULL, -1, "kaiwu_ctx is NULL");
    
    IntentServiceProcessQueryCtx* intent_ctx = 
        dynamic_cast<IntentServiceProcessQueryCtx*>(GET_MODULE_CONTEXT(_q_ctx, IntentServiceProcessModule));
    CHECK_STAT(intent_ctx != NULL, -1, "intent_ctx is NULL");
    const kaiwu_attr_t* kaiwu_attr;
    if (TD(_q_ctx)._is_req_intent) {
        kaiwu_attr = &intent_ctx->_kaiwu_attr;
    } else {
        kaiwu_attr = &kaiwu_ctx->get_kaiwu_attr_t();
    } 
    CHECK_STAT(kaiwu_attr != NULL, -1, "kaiwu_attr is NULL");

    for (size_t i = 0; i < kaiwu_attr->kaiwu_30day_wise_query_list.size(); ++i) {
        std::string query = kaiwu_attr->kaiwu_30day_wise_query_list[i].query;
        if (handler->add_key("%s", query.c_str()) >= 0) {
            _key_size++;
            CDEBUG_LOG("game interest query parallel request add key[%s]", query.c_str());
        } else {
            CWARNING_LOG("add key error");
            if (_key_size < 1) {
                return -1;
            } else {
                return handler->key_count();
            } 
        }
    }
    CDEBUG_LOG("game interest request num [%d]", _key_size);

    //add attention
    if (g_switches_on(add_attention_to_trade_support)) {
        CDEBUG_LOG("add attention to trade support");
        UmsProcessQueryCtx* ums_ctx =
            dynamic_cast<UmsProcessQueryCtx*>(GET_MODULE_CONTEXT(_q_ctx, UmsProcessModule));
        if (ums_ctx == NULL) {
            return -1;
        }
        const ums_attr_t& ums_attr = ums_ctx->get_ums_attr_t();
        uint32_t attention_size = PD()->global_params_conf->attention_to_trade1_support_size();

        CDEBUG_LOG("add attention to trade support and ums by old model");
        //attention video
        int attention_video_num = 0;
        for (size_t i = 0; i < attention_size && i < ums_attr.ums_attention_video_list.size(); i++) {
            if (ums_attr.ums_attention_video_list[i].term[0] == '\0') {
                continue;
            }
            if (handler->add_key("a_%s", ums_attr.ums_attention_video_list[i].term) >= 0) {
                _key_size++;
                attention_video_num++;
                CDEBUG_LOG("ums attention video list term[%s]", ums_attr.ums_attention_video_list[i].term);
            } else {
                CWARNING_LOG("add key error");
                if (_key_size < 1) {
                    return -1;
                } else {
                    return handler->key_count();
                }
            }
        }
        CDEBUG_LOG("ums attention video size[%d]", attention_video_num);

        //short attentions
        int short_attentions_num = 0;
        for (size_t i = 0; i < attention_size && i < ums_attr.ums_attention_short_attentions_list.size(); i++) {
            if (ums_attr.ums_attention_short_attentions_list[i].term[0] == '\0') {
                continue;
            }
            if (handler->add_key("a_%s", ums_attr.ums_attention_short_attentions_list[i].term) >= 0) {
                _key_size++;
                short_attentions_num++;
                CDEBUG_LOG("ums attention short attentions list term[%s]", ums_attr.ums_attention_short_attentions_list[i].term);
            } else {
                CWARNING_LOG("add key error");
                if (_key_size < 1) {
                    return -1;
                } else {
                    return handler->key_count();
                }
            }
        }
        CDEBUG_LOG("ums attention short attentions list size[%d]", short_attentions_num);

        //attention statics
        int statics_click_show_num = 0;
        for (size_t i = 0; i < attention_size && i < ums_attr.ums_attention_statics_click_show_list.size(); i++) {
            if (ums_attr.ums_attention_statics_click_show_list[i].term[0] == '\0') {
                continue;
            }
            if (handler->add_key("a_%s", ums_attr.ums_attention_statics_click_show_list[i].term) >= 0) {
                _key_size++;
                statics_click_show_num++;
                CDEBUG_LOG("ums attention statics click show list term[%s]", ums_attr.ums_attention_statics_click_show_list[i].term);
            } else {
                CWARNING_LOG("add key error");
                if (_key_size < 1) {
                    return -1;
                } else {
                    return handler->key_count();
                }
            }
        }
        CDEBUG_LOG("ums attention statics click show list size[%d]", statics_click_show_num);

    }
    CDEBUG_LOG("final trade1 support xbox request num [%d]", _key_size);
    return handler->key_count();
}

int GameInterestQueryParallelRequest::parse_response(
    xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("game_interest_query_parallel_request parse_response handler is null");
        return -1;
    }
    if (_q_ctx == NULL) {
        CWARNING_LOG("_q_ctx is null");
        return -1;
    }
    CDEBUG_LOG("start game interest query result response");
    xbox::RawResultSet result;
    CHECK_STAT((handler->get_result(&result) >= 0), -1, "xbox seek failed");

    int success_num = 0;
    CDEBUG_LOG("response _key_size[%d]", _key_size);
    for (uint32_t key_idx = 0; key_idx < _key_size; ++key_idx) {
        CDEBUG_LOG("parse xbox response index[%d]", key_idx);
        strategyxbox::GameInterestQueryDict xbox_game_interst_query;
        xbox::xbox_result_status_t status = strategyxbox::GameInterestQueryDict::extract(
            result, key_idx, &xbox_game_interst_query);
        if (status != xbox::XBOX_RESULT_OK) {
            CDEBUG_LOG("index[%d] extract a xbox ProgramNewParllelRequest result failed!", key_idx);
            continue;
        }
        if (g_switches_on(distinct_attention_and_search_word)) {
            const char * return_query = xbox_game_interst_query.query().c_str();
            CHECK_STAT(return_query, -1, "return_query null");
            if (strncmp(return_query, "a_", 2) == 0) {
                TD(_q_ctx).attention_word_num += 1;
                CDEBUG_LOG("attention word num is [%d]", TD(_q_ctx).attention_word_num);
            } else {
                TD(_q_ctx).search_game_time += 1;
                CDEBUG_LOG("search game time is [%d]", TD(_q_ctx).search_game_time);
            }

        }
        CDEBUG_LOG("query[%s]", xbox_game_interst_query.query().c_str());
        success_num++;
    }
    CDEBUG_LOG("current cuid search game times[%d]", success_num);
    if (success_num != 0 && !g_switches_on(distinct_attention_and_search_word)) {
        TD(_q_ctx).search_game_time = success_num;
        TD(_q_ctx).interest_in_game = true;
    }
    if (g_switches_on(distinct_attention_and_search_word) 
        && (TD(_q_ctx).attention_word_num != 0 || TD(_q_ctx).search_game_time != 0)) {
        TD(_q_ctx).interest_in_game = true;
    }
    return 0;
}

int QuitSupportCuidWhitelistParallelRequest::set_data(
        im::remix::QueryContext* ctx,
        adv_list_t* adv_list,
        const PluginParams* params) {
    if (ctx == NULL || adv_list == NULL || params == NULL) {
        CWARNING_LOG("ctx or adv_list or params is null");
        return -1;
    }
    _q_ctx = ctx;
    _adv_list = adv_list;
    _params = params;
    return 0;
}

int QuitSupportCuidWhitelistParallelRequest::fill_request(
        xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("QuitSupportCuidWhitelistParallelRequest handler is null");
        return -1;
    }
    if (_q_ctx == NULL) {
        CWARNING_LOG("_q_ctx is null");
        return -1;
    }
    CDEBUG_LOG("quit support whitelist parallel request");
    std::string cuid = TD(_q_ctx).aspreq_data.mob_cuid;

   if (!cuid.empty()){
        if (handler->add_key("%s", cuid.c_str())) {
            CWARNING_LOG("add key error");
            return -1;
        }
        CDEBUG_LOG("quit support whitelist parallel request cuid[%s]", cuid.c_str());
        _key_size++;
    }
    return handler->key_count(); 
}

int QuitSupportCuidWhitelistParallelRequest::parse_response(
    xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("quit support whitelist parallel parse_response handler is null");
        return -1;
    }
    if (_q_ctx == NULL) {
        CWARNING_LOG("_q_ctx is null");
        return -1;
    }
   
    CDEBUG_LOG("start quit support whitelist result response");

    xbox::RawResultSet result;
    CHECK_STAT((handler->get_result(&result) >= 0), -1, "xbox seek failed");

    uint32_t result_num = 0;
    strategyxbox::QuitSupportCuidDict quit_support_cuid_dict;
    xbox::xbox_result_status_t status = strategyxbox::QuitSupportCuidDict::extract(
        result, result_num, &quit_support_cuid_dict);
    result_num += 1;
    if (status != xbox::XBOX_RESULT_OK) {
        CDEBUG_LOG("extract a xbox QuitSupportCuidWhitelistParallelRequest result failed!");
            return 0;
    }
    CDEBUG_LOG("extract a xbox QuitSupportCuidWhitelistParallelRequest result success");
    return 0;
}


int BesMtTransformParallelRequest::set_data(
        im::remix::QueryContext* ctx,
        adv_list_t* adv_list, 
        const PluginParams* params) {
    if (ctx == NULL || adv_list == NULL || params == NULL) {
        CWARNING_LOG("ctx or adv_list or params is null");
        return -1;
    }
    _q_ctx = ctx;
    _adv_list = adv_list;
    _params = params;
    return 0;
}

char OPEN_SCREEN_PROG_TRANSFORM_WHITE_DICT[] = "open_screen_prog_transform_white_dict";
int BesMtTransformParallelRequest::fill_request(
        xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("BesMtTransformParallelRequest handler is null");
        return -1;
    }
    
    if (_params == NULL) {
        CDEBUG_LOG("_params is null");
        return -1;
    }

    std::vector<uint32_t> candidate_tpl_vec;
    const std::string& trans_tpl_list = _params->trans_tpl_list(); // 包含新增的模板
    if (!trans_tpl_list.empty()) {
        parse_string_into_int_vector(trans_tpl_list, candidate_tpl_vec);

        // 不同流量旧模板不一样，所以分别添加
        if (!TD(_q_ctx).skip_splice_open_screen) {
            if (g_switches_on(open_screen_add_old_tpl)) {
                candidate_tpl_vec.emplace_back(BES_MT_TRANSFORM_IMAGE_TYPE_OPEN_SCREEN1);
                candidate_tpl_vec.emplace_back(BES_MT_TRANSFORM_IMAGE_TYPE_OPEN_SCREEN2);
                CDEBUG_LOG("open_screen_add_old_tpl");
            }
        } else {
            if (g_switches_on(vivo_open_screen_add_old_tpl)) {
                candidate_tpl_vec.emplace_back(BES_MT_TRANSFORM_IMAGE_TYPE_FOR_VIVO_1080_1920);
                CDEBUG_LOG("vivo_open_screen_add_old_tpl");
            }
        }
    }

    uint32_t candidate_tpl_vec_size = candidate_tpl_vec.size();
    uint32_t pv_trans_tpl = 0;
    if (g_switches_on(set_trans_tpl_by_pv) && candidate_tpl_vec_size > 0) {
        pv_trans_tpl = candidate_tpl_vec[get_random_index(candidate_tpl_vec_size)];
        CDEBUG_LOG("pv use pv_trans_tpl[%u]", pv_trans_tpl);
    }

    ThreadData& td = TD(_q_ctx);
    for (iterator iter = _adv_list->begin(); iter != _adv_list->end(); ++iter) {
        if (g_switches_on(bes_mt_transform_xbox_fix)) {
            if ((*iter)->pic_transform_with_xbox == 0) {
                CDEBUG_LOG("skip xbox request for pic_transform_with_xbox[%u]", (*iter)->pic_transform_with_xbox);
                continue;
            }
        }

        if (g_switches_on(bes_open_screen_size_adapt_v2) && !TD(_q_ctx).skip_splice_open_screen) {
            // original open screen adv request xbox for size adapt
            if ((*iter)->mt_id == BES_OPEN_SCREEN || (*iter)->mt_id == BES_OPEN_SCREEN_DOWNLOAD) {
                std::string xbox_key;
                if (g_switches_on(bes_mt_trans_exp) && _params->has_bes_mt_trans_table_prefix()) {
                    std::string table_prefix = _params->bes_mt_trans_table_prefix();
                    base::string_appendf(&xbox_key, "%s-", table_prefix.c_str());
                }
                if (g_switches_on(support_prog_open)) {
                    // 支持开屏场景投放程序化创意物料，使用com_idea_id查询裁剪物料
                    base::string_appendf(&xbox_key, "%lu-%u", (*iter)->com_idea_id, (*iter)->size_id);
                    CDEBUG_LOG("open screen use com_idea_id[%lu]", (*iter)->com_idea_id);
                } else {
                    base::string_appendf(&xbox_key, "%lu-%u", (*iter)->idea_id, (*iter)->size_id);
                }

                if (handler->add_key("%s", xbox_key.c_str()) < 0) {
                    CWARNING_LOG("add BesMtTransform xbox key error");
                    if (_key_size < 1) {
                        return -1;
                    } else {
                        return handler->key_count();
                    }
                }
                _key_size++;
                CDEBUG_LOG("xbox add_key[%s]", xbox_key.c_str());
                continue;
            }
        }

        // 因为程序化创意展开数太多，转置xbox中只保存了近期有展现的创意，存在查不到的情况
        // 用一个本地词表来同步更新xbox存在的com_idea_id，对于程序化创意，如果本地词表中查到，则使用com_idea_id，否则使用idea_id
        uint64_t xbox_key_ad_id = (*iter)->idea_id;
        CDEBUG_LOG("adv[%lu] is_prog[%d] com_idea_id[%lu]", 
            (*iter)->idea_id, (*iter)->is_prog_adv, (*iter)->com_idea_id);
        if (_params->transform_use_com_idea_id() && (*iter)->is_prog_adv 
                && OpenScreenProgTransformWhiteDict::seek((*iter)->com_idea_id) != NULL) {
            xbox_key_ad_id = (*iter)->com_idea_id;
            CDEBUG_LOG("adv[%lu] xbox_key_ad_id use com_idea_id[%lu]", (*iter)->idea_id, xbox_key_ad_id);
        }

        if (g_switches_on(set_trans_tpl_by_ad) && candidate_tpl_vec_size > 0) {
            (*iter)->trans_tpl = candidate_tpl_vec[get_random_index(candidate_tpl_vec_size)];
        } else {
            (*iter)->trans_tpl = pv_trans_tpl;
        }
        CDEBUG_LOG("idea_id[%lu] use trans_tpl[%u]", (*iter)->idea_id, (*iter)->trans_tpl);

        for (int i = 0; i < td.bes_pic_image_type_list.size(); ++i) {
            if (g_switches_on(bes_open_screen_size_adapt_v2) && !TD(_q_ctx).skip_splice_open_screen) {
                // new code: bes_mt_transform and bes_open_screen_size_adapt
                std::string xbox_key;
                if (g_switches_on(bes_mt_trans_exp) && _params->has_bes_mt_trans_table_prefix()) {
                    const std::string& table_prefix = _params->bes_mt_trans_table_prefix();
                    base::string_appendf(&xbox_key, "%s-", table_prefix.c_str());
                }

                uint32_t req_image_type = td.bes_pic_image_type_list[i];
                // 开屏转置物料替换使用新的模板替换原来根据是否全屏可点选择的模板
                if (g_switches_on(open_screen_use_trans_tpl) && (*iter)->trans_tpl != 0
                        && (req_image_type == BES_MT_TRANSFORM_IMAGE_TYPE_OPEN_SCREEN1 
                            || req_image_type == BES_MT_TRANSFORM_IMAGE_TYPE_OPEN_SCREEN2)) {
                    req_image_type = (*iter)->trans_tpl;
                    CDEBUG_LOG("open_screen req_image_type use trans_tpl[%u]", (*iter)->trans_tpl);
                }

                if ((*iter)->size_id != 0) {
                    base::string_appendf(&xbox_key, "%lu-%u-%u", xbox_key_ad_id, req_image_type, (*iter)->size_id);
                } else {
                    base::string_appendf(&xbox_key, "%lu-%u", xbox_key_ad_id, req_image_type);
                }
                if (handler->add_key("%s", xbox_key.c_str()) < 0) {
                    CWARNING_LOG("add BesMtTransform xbox key error");
                    if (_key_size < 1) {
                        return -1;
                    } else {
                        return handler->key_count();
                    }
                }
                _key_size++;
                CDEBUG_LOG("xbox add_key[%s]", xbox_key.c_str());
            } else {
                bsl::string xbox_key;
                if (g_switches_on(bes_mt_trans_exp) && _params->has_bes_mt_trans_table_prefix()) {
                    const std::string& table_prefix = _params->bes_mt_trans_table_prefix();
                    xbox_key.appendf("%s-", table_prefix.c_str());
                }

                uint32_t req_image_type = td.bes_pic_image_type_list[i];
                // 开屏转置物料替换使用新的模板替换原来根据是否全屏可点选择的模板
                if (g_switches_on(vivo_open_screen_use_trans_tpl) && (*iter)->trans_tpl != 0
                        && req_image_type == BES_MT_TRANSFORM_IMAGE_TYPE_FOR_VIVO_1080_1920) {
                    req_image_type = (*iter)->trans_tpl;
                    CDEBUG_LOG("vivo_open_screen req_image_type use trans_tpl[%u]", (*iter)->trans_tpl);
                }

                xbox_key.appendf("%lu-%u", xbox_key_ad_id, req_image_type);
                if (handler->add_key("%s", xbox_key.c_str()) < 0) {
                    CWARNING_LOG("add BesMtTransform xbox key[%s] error", xbox_key.c_str());
                    if (_key_size < 1) {
                        return -1;
                    } else {
                        return handler->key_count();
                    }
                }

                _key_size++;
                CDEBUG_LOG("BesMtTransform xbox add_key[%s]", xbox_key.c_str());
            }
        }
    }
    return handler->key_count();
}

int BesMtTransformParallelRequest::parse_response(
        xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("material_select_parallel_request handler is null");
        return -1;
    }
 
    xbox::RawResultSet result;
    CHECK_STAT((handler->get_result(&result) >= 0), -1, "BesMtTransform xbox seek failed");
    uint32_t result_num = 0;
    ThreadData& td = TD(_q_ctx);

    for (iterator iter = _adv_list->begin(); iter != _adv_list->end(); ++iter) {
        if (g_switches_on(bes_mt_transform_xbox_fix)) {
            if ((*iter)->pic_transform_with_xbox == 0) {
                CDEBUG_LOG("skip xbox parse for pic_transform_with_xbox[%u]", (*iter)->pic_transform_with_xbox);
                continue;
            }
        }

        if (g_switches_on(bes_open_screen_size_adapt_v2) && !TD(_q_ctx).skip_splice_open_screen) {
            // original open screen adv request xbox for size adapt
            if ((*iter)->mt_id == BES_OPEN_SCREEN || (*iter)->mt_id == BES_OPEN_SCREEN_DOWNLOAD) {
                strategyxbox::BesMtTransformMaterial res_material;
                xbox::xbox_result_status_t status =
                    strategyxbox::BesMtTransformMaterial::extract(result, result_num, &res_material);
                if (status != xbox::XBOX_RESULT_OK) {
                    CDEBUG_LOG("ideaid[%lu] num[%u] ads_material_vector extract BesMtTransformMaterial xbox result failed!",
                                (*iter)->idea_id, result_num);
                    ++result_num;
                    continue;
                }

                bes_mt_transform_candidate_t bes_mt_transform_element;
                if (g_switches_on(bes_pic_size_fix)) {
                    std::vector<uint32_t> res;
                    std::string pic_size_info = res_material.posterior_info();
                    if (parse_string_to_list(pic_size_info, res)) {
                        if (res.size() >= 2) {
                            (*iter)->change_pic_size_need = true;
                            bes_mt_transform_element.pic_width = res[0];
                            bes_mt_transform_element.pic_height = res[1];
                        }
                    }
                }

                bes_mt_transform_element.image_type = res_material.image_type();
                bes_mt_transform_element.mt_id = res_material.mt_id();

                if (g_switches_on(rand_pic_exp)) {
                    if (res_material.url_size() > 0) {
                        uint32_t url_index;
                        if (FLAGS_bda_test) {
                            url_index = 0;
                        } else {
                            url_index = rand_r(&(td.rand_seed)) % (res_material.url_size());
                        }
                        bes_mt_transform_element.urls.emplace_back(res_material.url(url_index));
                        CDEBUG_LOG("bes_mt_transform_element adv[%lu] [%u]th material val [%s]",
                                        (*iter)->idea_id, url_index, res_material.url(url_index).c_str());
                    }
                } else {
                    for (uint32_t i = 0; i < res_material.url_size(); i++) {
                        bes_mt_transform_element.urls.emplace_back(res_material.url(i));
                        CDEBUG_LOG("bes_mt_transform_element adv[%lu] [%u]th material val [%s]",
                                (*iter)->idea_id, i, res_material.url(i).c_str());
                    }
                }

                (*iter)->bes_mt_transform_material.emplace_back(bes_mt_transform_element);
                CDEBUG_LOG("bes_mt_transform_material push image_type[%u] mt_id[%u] urlsize[%u]",
                        bes_mt_transform_element.image_type, bes_mt_transform_element.mt_id,
                        bes_mt_transform_element.urls.size());
                ++result_num;
                continue;
            }
        }

        for (int idx = 0; idx < td.bes_pic_image_type_list.size() && result_num < _key_size; ++idx, ++result_num) {
            strategyxbox::BesMtTransformMaterial res_material;
            xbox::xbox_result_status_t status =
                strategyxbox::BesMtTransformMaterial::extract(result,
                        result_num, &res_material);
            if (status != xbox::XBOX_RESULT_OK) {
                CDEBUG_LOG("ideaid[%lu] num[%u] ads_material_vector extract BesMtTransformMaterial xbox result failed!",
                        (*iter)->idea_id, result_num);
                continue;
            }
            bes_mt_transform_candidate_t bes_mt_transform_element;
            if (g_switches_on(bes_pic_size_fix)) {
                std::vector<uint32_t> res;
                std::string pic_size_info = res_material.posterior_info();
                if (parse_string_to_list(pic_size_info, res)) {
                    if (res.size() >= 2) {
                        (*iter)->change_pic_size_need = true;
                        bes_mt_transform_element.pic_width = res[0];
                        bes_mt_transform_element.pic_height = res[1];
                    }
                }
            }
            if (g_switches_on(bes_mt_trans_update)) {
                bes_mt_transform_element.image_type = res_material.image_type();
                bes_mt_transform_element.mt_id = res_material.mt_id();
            } else {
                bes_mt_transform_element.image_type = td.bes_pic_image_type_list[idx];//can also use xbox result
                bes_mt_transform_element.mt_id = get_mt_id_by_image_type(td.bes_pic_image_type_list[idx]);//can also use xbox result
            }
            if (g_switches_on(rand_pic_exp)) {
                if (res_material.url_size() > 0) {
                    uint32_t url_index;
                    if (FLAGS_bda_test) {
                        url_index = 0;
                    } else {
                        url_index = rand_r(&(td.rand_seed)) % (res_material.url_size());
                    }
                    bes_mt_transform_element.urls.emplace_back(res_material.url(url_index));
                    CDEBUG_LOG("bes_mt_transform_element adv[%lu] [%u]th material val [%s]",
                                    (*iter)->idea_id, url_index, res_material.url(url_index).c_str());
                }
            } else {
                for (uint32_t i = 0; i < res_material.url_size(); i++) {
                    bes_mt_transform_element.urls.emplace_back(res_material.url(i));
                    CDEBUG_LOG("bes_mt_transform_element adv[%lu] [%u]th material val [%s]",
                            (*iter)->idea_id, i, res_material.url(i).c_str());
                }
            }
            (*iter)->bes_mt_transform_material.push_back(bes_mt_transform_element);
            CDEBUG_LOG("bes_mt_transform_material push image_type[%u] mt_id[%u] urlsize[%u]",
                    bes_mt_transform_element.image_type, bes_mt_transform_element.mt_id,
                    bes_mt_transform_element.urls.size());
        }
    }
    return 0;
}

int OpenscreenMtTransformParallelRequest::set_data(
        im::remix::QueryContext* ctx,
        adv_list_t* adv_list, 
        const PluginParams* params) {
    if (ctx == NULL || adv_list == NULL || params == NULL) {
        CWARNING_LOG("ctx or adv_list or params is null");
        return -1;
    }
    _q_ctx = ctx;
    _adv_list = adv_list;
    _params = params;
    return 0;
}

int OpenscreenMtTransformParallelRequest::fill_request(
        xbox::XboxHandle* handler) {
    
    CHECK_STAT(handler != NULL, -1, "OpenscreenMtTransformParallelRequest handler is null");
    CHECK_STAT(_params != NULL, -1, "_params is null");
    const std::string& tag_list = _params->openscreen_mt_trans_xbox_postfix();

    for (iterator iter = _adv_list->begin(); iter != _adv_list->end(); ++iter) {
        if ((*iter)->openscreen_mt_transform_flag == 0) {
            continue;
        }
        std::string temp_key = "";
        if (is_mt_in_config(PD()->global_params_conf->all_video_mts(), (*iter)->ori_mt_id)) {
            temp_key = std::string((*iter)->videoid.c_str());
        } else {
            std::vector<std::string> csidlist;
            csidlist.reserve(8);
            for (size_t idx = 0; idx < (*iter)->pic_csid.size(); idx++) {
                std::vector<std::string> csidlist_vec;
                csidlist_vec.reserve(8);
                string_split(csidlist_vec, (*iter)->pic_csid[idx].c_str(), ',');
                csidlist.push_back(boost::join(csidlist_vec, "#"));
            }
            temp_key = boost::join(csidlist, "__");
        }
        if (g_switches_on(openscreen_mt_trans_xbox_key_add_postfix) && !tag_list.empty()) {
            if (handler->add_key("%s__%u__%s", temp_key.c_str(), (*iter)->ori_mt_id, tag_list.c_str()) >= 0) {
                _key_size++;
                CDEBUG_LOG("OpenscreenMtTransform xbox add_key[%s__%u__%s]", temp_key.c_str(), 
                    (*iter)->ori_mt_id, tag_list.c_str());
            } else {
                CWARNING_LOG("add OpenscreenMtTransform xbox key error");
                if (_key_size < 1) {
                    return -1;
                } else {
                    return handler->key_count();
                }
            }
        }  else {
            if (handler->add_key("%s__%u", temp_key.c_str(), (*iter)->ori_mt_id) >= 0) {
                _key_size++;
                CDEBUG_LOG("OpenscreenMtTransform xbox add_key[%s__%u]", temp_key.c_str(), (*iter)->ori_mt_id);
            } else {
                CWARNING_LOG("add OpenscreenMtTransform xbox key error");
                if (_key_size < 1) {
                    return -1;
                } else {
                    return handler->key_count();
                }
            }
        }
    }
    return handler->key_count();
}

int OpenscreenMtTransformParallelRequest::parse_response(
        xbox::XboxHandle* handler) {
    
    CHECK_STAT(handler != NULL, -1, "OpenscreenMtTransformParallelRequest handler is null");
 
    xbox::RawResultSet result;
    CHECK_STAT((handler->get_result(&result) >= 0), -1, "OpenscreenMtTransform xbox seek failed");
    uint32_t result_num = 0;

    for (iterator iter = _adv_list->begin(); iter != _adv_list->end(); ++iter) {
        if ((*iter)->openscreen_mt_transform_flag == 0) {
            CDEBUG_LOG("adv[%lu] openscreen_mt_transform_flag=0, result_num[%u] can't increase",
                    (*iter)->idea_id, result_num);
            continue;
        }
        strategyxbox::OpenscreenMtTransformMaterial res_material;
        xbox::xbox_result_status_t status =
            strategyxbox::OpenscreenMtTransformMaterial::extract(result, result_num, &res_material);
        
        if (status != xbox::XBOX_RESULT_OK) {
            CDEBUG_LOG("ideaid[%lu] num[%u] ads_material_vector "\
                "extract OpenscreenMtTransformMaterial xbox result failed!",
                    (*iter)->idea_id, result_num);
            result_num++;
            continue;
        }
        result_num++;
        openscreen_mt_transform_candidate_t& openscreen_mt_transform_element 
                = (*iter)->openscreen_mt_transform_candidate;
        // update transformed mt_id
        openscreen_mt_transform_element.mt_id = res_material.mt_id();
        openscreen_mt_transform_element.pic_width = res_material.width();
        openscreen_mt_transform_element.pic_height = res_material.height();
        openscreen_mt_transform_element.pic_url = res_material.pic_url();
        openscreen_mt_transform_element.video_url = res_material.video_url();
        if (is_mt_in_config(PD()->global_params_conf->openscreen_allow_pic_mtids(), 
                openscreen_mt_transform_element.mt_id)){
            openscreen_mt_transform_element.openscreen_mt_type = OPENSCREEN_PIC_TYPE;
            CDEBUG_LOG("openscreen_mt_transform_element adv[%lu] picurl [%s]",
                    (*iter)->idea_id, res_material.pic_url().c_str());
        } else if (is_mt_in_config(PD()->global_params_conf->openscreen_allow_video_mtids(), 
                openscreen_mt_transform_element.mt_id)){
            openscreen_mt_transform_element.openscreen_mt_type = OPENSCREEN_VIDEO_TYPE;
            CDEBUG_LOG("openscreen_mt_transform_element adv[%lu] videourl [%s]",
                    (*iter)->idea_id, res_material.video_url().c_str());
        } else {
            continue;
        }
        CDEBUG_LOG("openscreen_mt_transform_material push mt_id[%u] size[%u][%u] material to adv[%lu]",
                openscreen_mt_transform_element.mt_id, openscreen_mt_transform_element.pic_width, 
                openscreen_mt_transform_element.pic_height, (*iter)->idea_id);
    }
    return 0;
}

int NovelDynamicIntervalParallelRequest::set_data(
        im::remix::QueryContext* ctx,
        adv_list_t* adv_list,
        const PluginParams* params) {
    if (ctx == NULL || params == NULL || adv_list == NULL) {
        CWARNING_LOG("novel dynamic interval ctx or params or adv_list is null");
        return -1;
        }
        _q_ctx = ctx;
        _adv_list = adv_list;
        _params = params;
        return 0;
}

int NovelDynamicIntervalParallelRequest::fill_request(xbox::XboxHandle* handler){
    if (handler == NULL){
        CWARNING_LOG("novel dynamic interval request handler is null");
        return -1;
    }
    ThreadData& td = TD(_q_ctx);
    std::string suffix = "";
    if (g_switches_on(novel_dynamic_interval_v2)) {
        for (iterator iter = _adv_list->begin(); iter != _adv_list->end(); ++iter) {
            advt_data_t* adv = *iter;
            if (adv == NULL) {
                CWARNING_LOG("adv is null");
                continue;
            }
            if (td.aspreq_data.os_id == MOB_OS_ID_ANDROID) {
                adv->novel_adv_page_interval = _params->android_interval_default();
                adv->novel_adv_time_interval = _params->android_time_default();
            } else if (td.aspreq_data.os_id == MOB_OS_ID_IPHONE) {
                adv->novel_adv_page_interval = _params->ios_interval_default();
                adv->novel_adv_time_interval = _params->ios_time_default();
            } else {
                adv->novel_adv_page_interval = _params->other_interval_default();
                adv->novel_adv_time_interval = _params->other_time_default();
            }
        }
    }
    if (g_switches_on(novel_dynamic_interval_v4) && _params->is_drl_adjust()) {
        suffix = _params->novel_drl_interval_suffix();
        std::string pagespeed_default = _params->pagespeed_default();
        std::string max_pagespeed = _params->max_pagespeed();
        std::string android_fontsize_default = _params->android_fontsize_default();
        std::string ios_fontsize_default = _params->ios_fontsize_default();
        std::string other_fontsize_default = _params->other_fontsize_default();
        std::string Os = "";
        std::string curTime = "";
        std::string fontSize = "";
        std::string pageSpeed = "";
        std::string screenWidth = "";
        std::string screenHeight = "";
        std::string age = "";
        std::string gender = "";
        std::string educationLevel = "";
        uint32_t SIZESCALE = _params->size_scale();
        time_t t;
        struct tm _tm;
        struct tm * timeinfo;
        time(&t);
        timeinfo = (g_switches_on(use_localtime_r) ? localtime_r(&t, &_tm) : localtime(&t));
        uint32_t hour = timeinfo->tm_hour;
        Os = (_params->is_need_os() != 0) ? (std::to_string(td.aspreq_data.os_id)) : ("");
        curTime = (_params->is_need_time() != 0) ? (std::to_string(hour)) : ("");
        if (_params->is_need_fontsize() != 0) {
            if (atoi(td.aspreq_data.chapter_info.fontsize) <= 0) {
                if (td.aspreq_data.os_id == MOB_OS_ID_ANDROID) {
                    fontSize = android_fontsize_default;    
                } else if (td.aspreq_data.os_id == MOB_OS_ID_IPHONE) {
                    fontSize = ios_fontsize_default;
                } else {
                    fontSize = other_fontsize_default;
                }
            } else {
                fontSize = td.aspreq_data.chapter_info.fontsize;    
            }
        }
        if (_params->is_need_pagespeed() != 0) {
            if (atoi(td.aspreq_data.chapter_info.pagespeed) <= 0) {
                pageSpeed = pagespeed_default;
            } else if (atoi(td.aspreq_data.chapter_info.pagespeed) > atoi(max_pagespeed.c_str())) {
                pageSpeed = max_pagespeed;
            } else {
                pageSpeed = td.aspreq_data.chapter_info.pagespeed;
            }
        } 
        if (_params->is_need_screenwidth() != 0) {
            if (SIZESCALE != 0) {
                screenWidth = std::to_string(td.aspreq_data.screen_width / SIZESCALE);
            } else {
                screenWidth = std::to_string(td.aspreq_data.screen_width);
            }
        }
        if (_params->is_need_screenheight() != 0) {
            if (SIZESCALE != 0) { 
                screenHeight = std::to_string(td.aspreq_data.screen_height / SIZESCALE);
            } else {
                screenHeight = std::to_string(td.aspreq_data.screen_height);
            }
        }
        UpinProcessQueryCtx* upin_ctx = dynamic_cast<UpinProcessQueryCtx*>(
            GET_MODULE_CONTEXT(_q_ctx, UpinProcessModule));
        if (upin_ctx != NULL) {
            const wise_dt_attr_info_t& wise_dt_attr_info = upin_ctx->get_wise_dt_attr_info();
            if (_params->is_need_age() != 0) {
                if (td.new_age_id != 0) {
                    age = std::to_string(td.new_age_id);
                } else {
                    age = std::to_string(wise_dt_attr_info.age_id);
                }
            }
            gender = (_params->is_need_gender() != 0) ? (std::to_string(wise_dt_attr_info.gender_id)) : ("");
            educationLevel = (_params->is_need_educationlevel() != 0) ? (std::to_string(wise_dt_attr_info.educational_level_id)) : ("");
        }
        
        CDEBUG_LOG("after conv, os is %s, curTime is %s, pageSpeed is %s, fontSize is %s, screenWidth is %s,"
                "screenHeight is %s, age is %s, gender is %s, educationLevel is %s", Os.c_str(), curTime.c_str(), pageSpeed.c_str(),
                fontSize.c_str(), screenWidth.c_str(), screenHeight.c_str(), age.c_str(), gender.c_str(), educationLevel.c_str());
        std::string true_key = ""; 
        if (g_switches_on(novel_dynamic_interval_v5)) {
            std::string curInterval = (_params->is_need_interval() != 0) ? (td.aspreq_data.chapter_info.cno) : ("");
            true_key = curInterval + '#' + Os + '#' + curTime + '#' + pageSpeed + '#' + fontSize + '#' + screenWidth + '#' + screenHeight
                + '#' + age + '#' + gender + '#' + educationLevel;
            CDEBUG_LOG("after add interval,true key is [%s]", true_key.c_str());
        } else {
            true_key = Os + '#' + curTime + '#' + pageSpeed + '#' + fontSize + '#' + screenWidth + '#' + screenHeight
                + '#' + age + '#' + gender + '#' + educationLevel;
        }
        CDEBUG_LOG("true key is [%s]", true_key.c_str());
        std::string key = (suffix != "") ? (true_key + "____" + suffix) : (true_key);
        CDEBUG_LOG("key is [%s]", key.c_str());
        if (handler->add_key("%s", key.c_str()) < 0) {
            CDEBUG_LOG("novel drl interval key not find");
        } else {
            CDEBUG_LOG("novel drl interval cur_interval [%s]", td.aspreq_data.chapter_info.cno);
            _key_size++;
        }
    } else if (g_switches_on(novel_dynamic_interval_v3) && _params->is_scene_adjust()) {
        CDEBUG_LOG("novel dynamic come here");
        if (td.aspreq_data.os_id == MOB_OS_ID_ANDROID) {
            suffix = _params->novel_and_dynamic_suffix();
        } else if (td.aspreq_data.os_id == MOB_OS_ID_IPHONE) {
            suffix = _params->novel_ios_dynamic_suffix();
        } else {
            suffix = _params->novel_other_dynamic_suffix();
        }
        std::string noveltitle = td.aspreq_data.content_title;
        std::string key = (suffix != "") ? (noveltitle + "____" + suffix) : (noveltitle);
        if (handler->add_key("%s", key.c_str()) < 0) {
            CDEBUG_LOG("novel dynamic interval key not find");
        } else {
            CDEBUG_LOG("novel dynamic interval title %s", td.aspreq_data.content_title);
            _key_size++;
        }
    } else if ((!g_switches_on(novel_dynamic_interval_v2) && td.aspreq_data.mob_cuid[0] != '\0') ||
                   (g_switches_on(novel_dynamic_interval_v2) &&
                   (is_src_in_config(_params->novel_dynamic_page_srcids(), td.aspreq_data.src_id[0]) ||
                   is_src_in_config(_params->novel_dynamic_time_srcids(), td.aspreq_data.src_id[0])) &&
                   td.aspreq_data.mob_cuid[0] != '\0')) {
        if (is_src_in_config(_params->novel_dynamic_page_srcids(), td.aspreq_data.src_id[0])) {
            suffix = _params->novel_dynamic_page_suffix();
        } else if (is_src_in_config(_params->novel_dynamic_time_srcids(), td.aspreq_data.src_id[0])) {
            suffix = _params->novel_dynamic_time_suffix();
        }
        std::string cuid = td.aspreq_data.mob_cuid;
        std::string key = (suffix != "") ? (cuid + "____" + suffix) : (cuid);
        if (handler->add_key("%s", key.c_str()) < 0) {
            CDEBUG_LOG("novel dynamic interval key not find");
        } else {
            CDEBUG_LOG("novel dynamic interval cuid %s", td.aspreq_data.mob_cuid);
            _key_size++;
        }
    } else if (g_switches_on(novel_dynamic_interval_v2) &&
                  is_src_in_config(_params->novel_dynamic_wise_time_srcids(), td.aspreq_data.src_id[0]) &&
                  td.aspreq_data.baidu_id[0] != '\0') {
        suffix = _params->novel_dynamic_time_suffix();
        std::string baiduid = td.aspreq_data.baidu_id;
        std::string key = (suffix != "") ? (baiduid + "____" + suffix) : (baiduid);
        if (handler->add_key("%s", key.c_str()) < 0) {
            CDEBUG_LOG("novel dynamic interval key not find");
        } else {
            CDEBUG_LOG("novel dynamic interval baiduid %s", td.aspreq_data.baidu_id);
            _key_size++;
        }
    }
    return handler->key_count();
}

int NovelDynamicIntervalParallelRequest::parse_response(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CWARNING_LOG("novel dynamic interval response handler is null");
        return -1;
    }

    xbox::RawResultSet result;
    CHECK_STAT((handler->get_result(&result)) >=0, -1, "novel dynamic interval response xbox seek failed.");
    ThreadData& td = TD(_q_ctx);
    for (int i = 0; i < _key_size; i++) {
        strategyxbox::NovelDynamicInterval novel_dynamic_interval;
        xbox::xbox_result_status_t status = strategyxbox::NovelDynamicInterval::extract(result,i,&novel_dynamic_interval);
        if (status != xbox::XBOX_RESULT_OK) {
            CDEBUG_LOG("xbox novel dynamic interval extract xbox result failed.");
            continue;
        }
        for (iterator iter = _adv_list->begin(); iter != _adv_list->end(); ++iter) {
            advt_data_t* adv = *iter;
            if (adv == NULL) {
                CWARNING_LOG("adv is null");
                continue;
            }
            if (novel_dynamic_interval.interval().size() != 0) {
                std::string interval = novel_dynamic_interval.interval(0);
                if (is_src_in_config(_params->novel_dynamic_page_srcids(), td.aspreq_data.src_id[0])) {
                    if (g_switches_on(novel_dynamic_interval_v4)) {
                        uint32_t novel_max_interval = 0;
                        uint32_t novel_min_interval = 0;
                        uint32_t OFFSET = -1;
                        uint32_t new_interval = atoi(interval.c_str()) + atoi(td.aspreq_data.chapter_info.cno) + OFFSET;
                        CDEBUG_LOG("novel drl interval new_interval %d", new_interval);
                        if (td.aspreq_data.os_id == MOB_OS_ID_ANDROID) {
                            novel_max_interval = _params->android_max_interval();
                            novel_min_interval = _params->android_min_interval();
                        } else if (td.aspreq_data.os_id == MOB_OS_ID_IPHONE) {
                            novel_max_interval = _params->ios_max_interval();
                            novel_min_interval = _params->ios_min_interval();
                        } else {
                            novel_max_interval = _params->other_max_interval();
                            novel_min_interval = _params->other_min_interval();
                        }
                        if (new_interval < novel_min_interval) {
                            adv->novel_adv_page_interval = novel_min_interval;
                        } else if (new_interval > novel_max_interval) {
                            adv->novel_adv_page_interval = novel_max_interval;
                        } else {
                            adv->novel_adv_page_interval = new_interval;
                        } 
                    } else {
                        adv->novel_adv_page_interval = atoi(interval.c_str());
                    }
                    CDEBUG_LOG("novel drl interval final_interval %d", adv->novel_adv_page_interval);
                } else if (is_src_in_config(_params->novel_dynamic_time_srcids(), td.aspreq_data.src_id[0]) ||
                      (g_switches_on(novel_dynamic_interval_v2) && 
                      is_src_in_config(_params->novel_dynamic_wise_time_srcids(), td.aspreq_data.src_id[0]))) {
                    adv->novel_adv_time_interval = atoi(interval.c_str());
                }
            }
        }
    }
    return 0;
}

// HistoryClickedAdSimilarityParllelRequest
int HistoryClickedAdSimilarityParllelRequest::set_data(im::remix::QueryContext* ctx,
        adv_list_t* adv_list, const PluginParams* params) {
    if (ctx == NULL || adv_list == NULL || params == NULL) {
        CFATAL_LOG("ctx or adv_list or params is null");
        return -1;
    }
    _q_ctx = ctx;
    _params = params;
    _adv_list = adv_list;
    return 0;
}

int HistoryClickedAdSimilarityParllelRequest::fill_request(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("history_click_planid handler is null");
        return -1;
    }

    ThreadData& td = TD(_q_ctx);
    if (td._history_click_planid_set.empty()) {
        CDEBUG_LOG("history_click_planid_set is empty, no similar planid");
        return 0;
    }
    
    iterator iter = _adv_list->begin();
    for (; iter != _adv_list->end(); ++iter) {
        advt_data_t* adv = *iter;
        if (adv == NULL) {
            CFATAL_LOG("adv_list iterator is null");
            return -1;
        }
        std::set<uint64_t>::iterator it = td._history_click_planid_set.begin();
        for (; it != td._history_click_planid_set.end(); ++it) {
            uint64_t plan_id = *it;
            if (g_switches_on(plan_id_pair_update64)){
                bsl::string planid_str;
                if (adv->plan_id < plan_id) {
                    planid_str.appendf("%lu_%lu", adv->plan_id, plan_id);
                } else {
                    planid_str.appendf("%lu_%lu", plan_id, adv->plan_id);
                }

                if (handler->add_key("%s", planid_str.c_str()) >= 0 ) {
                    _status.push_back(0);
                } else {
                    _status.push_back(1);
                    CWARNING_LOG("fill history_click_planid's request error! planid pair: [%lu-%lu]",
                            adv->plan_id, plan_id);
                }
            } else{
                uint64_t planid_pair = 0;
                if (adv->plan_id < plan_id) {
                    planid_pair = (static_cast<uint64_t>(adv->plan_id) << 32) | static_cast<uint64_t>(plan_id);
                } else {
                    planid_pair = (static_cast<uint64_t>(plan_id) << 32) | static_cast<uint64_t>(adv->plan_id);
                }
                if (handler->add_key("%lu", planid_pair) >= 0 ) {
                    _status.push_back(0);
                } else {
                    _status.push_back(1);
                    CWARNING_LOG("fill history_click_planid's request error! planid pair: [%lu-%lu]",
                            adv->plan_id, plan_id);
                }
            }
        }
    }
    return handler->key_count();
}

int HistoryClickedAdSimilarityParllelRequest::parse_response(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("history_click_planid handler is null");
        return -1;
    }
    xbox::RawResultSet result;
    CHECK_STAT((handler->get_result(&result) >= 0), -1, "xbox seek failed");

    ThreadData& td = TD(_q_ctx);
    if (td._history_click_planid_set.empty()) {
        CDEBUG_LOG("history_click_planid_set is empty, no similar planid");
        return 0;
    }

    strategyxbox::HistoryClickedAdSimilarity history_clicked_ad_similarity;
    uint32_t request_idx = 0;
    uint32_t response_idx = 0;
    for (iterator iter = _adv_list->begin(); iter != _adv_list->end(); ++iter) {
        float max_jaccard_score = -1;
        float avg_jaccard_score = 0;
        float max_simq_score = -1;
        float avg_simq_score = 0;
        advt_data_t* adv = *iter;
        std::set<uint64_t>::iterator it = td._history_click_planid_set.begin();
        uint32_t valid_request_num = 0;
        for (; it != td._history_click_planid_set.end(); ++it, ++request_idx) {
            if (request_idx >= _status.size()) {
                CWARNING_LOG("HistoryClickedAdSimilarity xbox idx [%u] out of request size [%u].", 
                        request_idx, _status.size());
                break;
            }
            if (_status[request_idx] != 0) {
                continue;
            }
            xbox::xbox_result_status_t status = strategyxbox::HistoryClickedAdSimilarity::extract(
                    result, response_idx, &history_clicked_ad_similarity);
            response_idx++;
            if (status != xbox::XBOX_RESULT_OK) {
                CDEBUG_LOG("HistoryClickedAdSimilarity planid_pair [%lu-%lu] extract xbox result failed",
                        adv->plan_id, *it);
                continue;
            }

            if (history_clicked_ad_similarity.similarity_scores_size() < 2) {
                 continue;
            }

            valid_request_num++;
            float jaccard_score = history_clicked_ad_similarity.similarity_scores(0);
            float simq_score = history_clicked_ad_similarity.similarity_scores(1);
            max_jaccard_score = max_jaccard_score < jaccard_score ?  jaccard_score : max_jaccard_score;
            avg_jaccard_score += jaccard_score;

            max_simq_score = max_simq_score < simq_score ? simq_score : max_simq_score;
            avg_simq_score += simq_score;
        }
        adv->max_jaccard_score = max_jaccard_score;
        adv->avg_jaccard_score = (0 == valid_request_num) ? -1 : avg_jaccard_score / valid_request_num;
        adv->max_simq_score = max_simq_score;
        adv->avg_simq_score = (0 == valid_request_num) ? -1 : avg_simq_score / valid_request_num;
    }
    return 0;
}

int UIDEmbedParallelRequest::set_data(im::remix::QueryContext* ctx,
        adv_list_t* adv_list, const PluginParams* params) {
    if (ctx == NULL || params == NULL) {
        CWARNING_LOG("ctx or params is null");
        return -1;
    }
    _q_ctx = ctx;
    return 0;
}

int UIDEmbedParallelRequest::fill_request(xbox::XboxHandle* handler) {
    _key_size = 0;
    if (handler == NULL || _q_ctx == NULL) {
        CFATAL_LOG("uid_embed handler is null");
        return -1;
    }
    ThreadData& td = TD(_q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    if (aspreq_data.mob_cuid[0] != '\0') {
        if (handler->add_key("%s", aspreq_data.mob_cuid)) {
            CWARNING_LOG("add cuid to uid_embed failed. ");
            return -1;
        }
        CDEBUG_LOG("uid_embed xbox add_key mcuid[%s]", aspreq_data.mob_cuid);
        _key_size++;
    }
    return handler->key_count();
}

int UIDEmbedParallelRequest::parse_response(xbox::XboxHandle* handler) {
    if (handler == NULL || _q_ctx == NULL) {
        CFATAL_LOG("uid_embed handler is null");
        return -1;
    }
    if (_key_size == 0) {
        return 0;
    }

    ThreadData& td = TD(_q_ctx);
    UIDEmbedding emb;
    xbox::RawResultSet result;
    CHECK_STAT((handler->get_result(&result) >= 0), -1, "xbox seek failed");
    auto status = UIDEmbedding::extract(result, 0, &emb);
    if (status != xbox::XBOX_RESULT_OK) {
        CDEBUG_LOG("uid_embed estract xbox result failed. status[%d]. ", 
                status);
        return 0;
    }

    std::vector<std::string> vec;
    boost::split(vec, emb.uid_embed(), boost::is_any_of(" "));
    if (vec.size() != PD()->global_params_conf->uid_embed_dim()) {
        CDEBUG_LOG("uid_embed. dim miss-consistent[%d|%d]. ",
                vec.size(), PD()->global_params_conf->uid_embed_dim());
        return 0;
    }
   
    UIDVecEmbedding vec_emb;
    td.uid_embed_vec.clear();
    for (size_t j = 0; j < vec.size(); ++j) {
        try {
            auto f = boost::lexical_cast<float>(vec.at(j).c_str());
            vec_emb.add_emb(f);
            td.uid_embed_vec.push_back(f);
        } catch (...) {
            return 0;
        }
    }
    
    if (g_switches_on(enable_uid_emb_update_asp_format)) {
        td.uid_embed = emb.uid_embed();
        CDEBUG_LOG("td.uid_embed[%s]. ", td.uid_embed.data());
    } else {
        std::string str;
        if (!vec_emb.SerializeToString(&str)) {
            str = "";
        }
           
        base::Base64Encode(str, &td.uid_embed);
    }

    CDEBUG_LOG("uid_embed. vec[%s]. base64_str[%s]. ",
            emb.uid_embed().data(), td.uid_embed.data());
    return 0;
}

// LiveRoomParllelRequest
int LiveRoomParllelRequest::set_data(im::remix::QueryContext* ctx,
        adv_list_t* adv_list, const PluginParams* params) {
    if (ctx == NULL || adv_list == NULL || params == NULL) {
        CFATAL_LOG("ctx or adv_list or params is null");
        return -1;
    }
    _q_ctx = ctx;
    _params = params;
    _adv_list = adv_list;
    _src_id = TD(_q_ctx).aspreq_data.src_id[0];
    return 0;
}

int LiveRoomParllelRequest::fill_request(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("image info handler is null");
        return -1;
    }

    std::string livevideo_transtype_str = PD()->global_params_conf->unified_feedroiq_livevideo_transtype_list();
    std::string livevideo_srcid_str = PD()->global_params_conf->unified_feedroiq_livevideo_srcids();
    std::string livevideo_mtid_str = "";
    if (g_switches_on(enable_liveroom_to_new_style)){
        const SrcInfoDesc* src_info = PD()->get_src_info_conf(_src_id);
        CHECK_STAT(src_info != NULL, -1, "src_info is NULL");
        if (src_info->live_ads_valid_attached_mtid_list() != "") {
            livevideo_mtid_str = src_info->live_ads_valid_attached_mtid_list().c_str();
        } 
    }

    uint32_t adv_num = 0;
    uint32_t room_num = 0;
    uint32_t valid_num = 0;
    uint32_t total_num = 0;
    iterator iter = _adv_list->begin();
    for (; iter != _adv_list->end(); ++iter) {
        advt_data_t* adv = *iter;
        int flag = 1;
        ++total_num;
        uint32_t bid_type = 0;
        uint32_t trans_type = 0;
        if (adv != NULL && adv->bid_type == OCPC_BID_TYPE && 
                is_src_in_config(livevideo_srcid_str, _src_id) && 
                is_src_in_config(livevideo_transtype_str, adv->trans_type)) {
            if (g_switches_on(enable_liveroom_sep_set)) {
                adv->is_live_room_ad = true;
                CDEBUG_LOG("adv set liveroom ad. sep. ");
            }
            if (g_switches_on(enable_unified_feedroiq_liveroom_filter)) {
                adv->is_live_room_ad = true;
                CDEBUG_LOG("adv is liveroom ad");
            }
        if (g_switches_on(enable_liveroom_to_new_style) && 
                    is_src_in_config(livevideo_mtid_str, adv->mt_id)){
                adv->is_liveroom_to_new_style =true;
                CDEBUG_LOG("liveroom mt is in new style mtid[%u]", adv->mt_id);  
        }
            ++valid_num;
            bid_type = adv->bid_type;
            trans_type = adv->trans_type;
            std::string target_url(adv->target_url);
            std::string tag = LIVEROOM_TAG;
            size_t pos = target_url.find(LIVEROOM_TAG);
            if (pos == std::string::npos 
                    && g_switches_on(enable_liveroom_add_alias)) {
                pos = target_url.find(LIVEROOM_TAGV2);
                tag = LIVEROOM_TAGV2;
                CDEBUG_LOG("use liveroom tagv2. pos[%d]. ", pos);
            }

            if (pos != std::string::npos) {
                ++room_num;
                target_url = target_url.substr(
                        pos + tag.size(), 
                        target_url.size() - pos - tag.size());
                pos = target_url.find(LIVEROOM_SEP_TAG);
                if (pos != std::string::npos) {
                    target_url = target_url.substr(0, pos);
                }

                if (handler->add_key("%s", target_url.data()) >= 0) {
                    flag = 0;
                    CDEBUG_LOG("liveroom add xbox key [%s]", target_url.data());
                }
            }
        }

        CDEBUG_LOG("liveroom. bid_type[%d]. src_id[%d|%d]. trans_type[%d|%d]. ",
                bid_type, _src_id, is_src_in_config(livevideo_srcid_str, _src_id),
                trans_type, is_src_in_config(livevideo_transtype_str, trans_type));
        _status.emplace_back(flag);
    }

    CDEBUG_LOG("liveroom. adv_size[%u]. room_size[%u|%u]. ", 
            total_num, valid_num, room_num);
    return handler->key_count();
}

int LiveRoomParllelRequest::parse_response(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("image info handler is null");
        return -1;
    }
    xbox::RawResultSet result;
    CHECK_STAT((handler->get_result(&result) >= 0), -1, "xbox seek failed");

    LiveRoom live_room;
    uint32_t request_idx = 0;
    uint32_t response_idx = 0;
    
    uint32_t total_num = 0;
    uint32_t room_num = 0;
    uint32_t ready_num = 0;
    uint32_t liveroom_good_num = PD()->global_params_conf->liveroom_good_num();
    for (iterator iter = _adv_list->begin(); iter != _adv_list->end(); ++iter) {
        ++total_num;
        advt_data_t* adv = *iter;
        if (adv != NULL) {
            adv->live_room.clear();
            if (request_idx < _status.size() && _status[request_idx] == 0) {
                ++room_num;
                xbox::xbox_result_status_t status = LiveRoom::extract(
                        result, response_idx, &live_room);
                if (status == xbox::XBOX_RESULT_OK) {
                    ++ready_num;
                    auto& room = adv->live_room;
                    room.live_room_id = live_room.live_room_id();
                    room.live_room_anchor_id = strtol(
                            live_room.live_room_anchor_id().data(), NULL, 10);
                    room.live_room_start_time = live_room.live_room_start_time();
                    if (g_switches_on(enable_liveroom_utf2gbk)) {
                        char trans_buf[LIVEROOM_MAX_TITLE_LEN] = {0};
                        char trans_value[LIVEROOM_MAX_TITLE_LEN] = {0};
                        int ret = snprintf(trans_value, sizeof(trans_value), "%s", 
                                live_room.live_room_title().data());
                        if (ret <= 0 || ret >= sizeof(trans_value)) {
                            room.live_room_title = "-";
                            CWARNING_LOG("liveroom. title utf2gbk. invalid title[%s]. ",
                                    live_room.live_room_title().data());
                        } else {
                            TRANS_STR_TO_GBK(trans_buf, trans_value);
                            room.live_room_title = trans_value;
                        }
                        CDEBUG_LOG("liveroom. title utf2gbk. title[%s][%s]. ", 
                                trans_value, live_room.live_room_title().data());
                    } else {
                        room.live_room_title = live_room.live_room_title();
                    }
                    room.live_room_watch_num = live_room.live_room_watch_num();
                    room.live_room_living_time = live_room.live_room_living_time();
                    room.live_room_max_watch_num = live_room.live_room_max_watch_num();
                    room.live_room_cmt_num = live_room.live_room_cmt_num();
                    room.live_room_like_num = live_room.live_room_like_num();
                    room.live_room_tbean_num = live_room.live_room_tbean_num();
                    room.live_room_order_num = live_room.live_room_order_num();
                    room.live_room_pay_num = live_room.live_room_pay_num();
                    room.live_room_order_gmv = live_room.live_room_order_gmv();
                    room.live_room_pay_gmv = live_room.live_room_pay_gmv();
                    room.live_room_share_num = live_room.live_room_share_num();
                    room.live_room_collect_num = live_room.live_room_collect_num();
                    room.live_room_show = live_room.live_room_show();
                    room.live_room_click = live_room.live_room_click();
                    if (g_switches_on(enable_unified_feedroiq_liveroom_filter)) {
                        room.live_status = live_room.live_status();
                        CDEBUG_LOG("room live status[%d]", room.live_status);
                    }

                    if (g_switches_on(enable_liveroom_sep_set)) {
                        room.room_pb.CopyFrom(live_room);
                        CDEBUG_LOG("copy liveroom pb. ");
                    }
                    
                    if (g_switches_on(enable_liveroom_style_filter)) {
                       if (live_room.has_live_nid_id()
                               && live_room.has_live_type()
                               && live_room.has_live_room_id()
                               && live_room.has_live_status()
                               && live_room.has_live_cover_high()
                               && live_room.has_author_display_name()
                               && live_room.has_author_sign()
                               && live_room.has_author_icon()
                               && live_room.has_live_room_watch_num()
                               && live_room.has_live_tag()) {
                           room.pass_field_check = 1;
                       }

                       CDEBUG_LOG("liveroom. pass_field_check[%d]. ", 
                               room.pass_field_check);
                    }
                    uint32_t good_num = live_room.goods_info_list_size();
                    if (good_num > liveroom_good_num) {
                        std::vector<LiveGoodsInfo> goods_info_list;
                        goods_info_list.reserve(1);
                        for (size_t ii = 0; ii < liveroom_good_num; ++ii) {
                            goods_info_list.emplace_back(live_room.goods_info_list(ii));
                        }

                        live_room.clear_goods_info_list();
                        for (size_t ii = 0; ii < liveroom_good_num; ++ii) {
                            live_room.add_goods_info_list()->CopyFrom(goods_info_list.at(ii));
                        }
                    }

                    std::string str;
                    if (!live_room.SerializeToString(&str)) {
                        str = "";
                    }
                   
                    std::string base64_str;
                    base::Base64Encode(str, &base64_str);
                    room.encode_str = base64_str;
                    CDEBUG_LOG("liveroom[%s]. good_num[%u|%u|%u]. encode_str[%s]. ", 
                            live_room.ShortDebugString().data(), good_num, 
                            live_room.goods_info_list_size(), liveroom_good_num,
                            base64_str.data());
                }
                ++response_idx;
            }
        }

        ++request_idx;
    }

    CDEBUG_LOG("liveroom. response[%u|%u|%u]. ", total_num, room_num, ready_num);
    return 0;
}
// videoq mmdict
int VideoqMmdictParllelRequest::set_data(im::remix::QueryContext* ctx,
        adv_list_t* adv_list, const PluginParams* params) {
    if (ctx == NULL || adv_list == NULL || params == NULL) {
        CFATAL_LOG("ctx or adv_list or params is null");
        return -1;
    }
    _q_ctx = ctx;
    _params = params;
    _adv_list = adv_list;
    return 0;
}
int VideoqMmdictParllelRequest::fill_request(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("videoqmmdict info handler is null");
        return -1;
    }
    ThreadData& td = TD(_q_ctx);
    uint32_t videoq_mmdict_max_adnums = PD()->global_params_conf->videoq_mmdict_max_adnums();
    _clk_nums = std::min(videoq_mmdict_max_adnums, (uint32_t)td._videoq_clk_advs.size());
    _eplay_nums = std::min(videoq_mmdict_max_adnums, (uint32_t)td._videoq_eplay_advs.size());
    for (uint32_t i = 0; i < _clk_nums; ++i) {
        uint64_t ideaid = td._videoq_clk_advs[i].ideaid;
        if(i == 0) {
            td.mmidct_clkads.appendf("%lu", ideaid);
        } else {
            td.mmidct_clkads.appendf(",%lu", ideaid);
        }
        if (handler->add_key("%lu", ideaid) >= 0 ) {
            _status.push_back(0);
            CDEBUG_LOG("videoq mmdict add clk_ads xbox key [%lu] sucess", ideaid);
        } else {
            _status.push_back(1);
            CWARNING_LOG("videoq mmdict add clk_ads xbox key [%lu] failed", ideaid);
        }
    }
    for (uint32_t i = 0; i < _eplay_nums; ++i) {
        uint64_t ideaid = td._videoq_eplay_advs[i].ideaid;
        if(i == 0) {
            td.mmdict_eplayads.appendf("%lu", ideaid);
        } else {
            td.mmdict_eplayads.appendf(",%lu", ideaid);
        }
        if (handler->add_key("%lu", ideaid) >= 0 ) {
            _status.push_back(0);
            CDEBUG_LOG("videoq mmdict add eplay_ads xbox key [%lu] sucess", ideaid);
        } else {
            _status.push_back(1);
            CWARNING_LOG("videoq mmdict add eplay_ads xbox key [%lu] failed", ideaid);
        }
    }


    iterator iter = _adv_list->begin();
    for (; iter != _adv_list->end(); ++iter) {
        advt_data_t* adv = *iter;
        if (adv == NULL) {
            CFATAL_LOG("adv_list iterator is null");
            return -1;
        }
        if (handler->add_key("%lu", adv->idea_id) >= 0 ) {
            _status.push_back(0);
            CDEBUG_LOG("videoq mmdict add ad xbox key [%lu] sucess", adv->idea_id);
        } else {
            _status.push_back(1);
            CWARNING_LOG("videoq mmdict add ad xbox key [%lu] failed", adv->idea_id);
        }
        
    }
    return handler->key_count();
}

int VideoqMmdictParllelRequest::parse_response(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("videoqmmdict handler is null");
        return -1;
    }
    ThreadData& td = TD(_q_ctx);
    xbox::RawResultSet result;
    CHECK_STAT((handler->get_result(&result) >= 0), -1, "videoqmmdict xbox seek failed");
    uint32_t res_index = 0;
    int clk_mmdict_feas = 0;
    int eplay_mmdict_feas = 0;
    uint32_t videoq_mmdict_max_aspnums = PD()->global_params_conf->videoq_mmdict_max_aspnums();
    std::set<std::string> mmdict_deup_set;
    for (uint32_t i = 0; i < _clk_nums; ++i, ++res_index) {
        if (clk_mmdict_feas >= videoq_mmdict_max_aspnums || res_index >= _status.size()) {
            break;
        }
        if (_status[res_index] != 0) {
            continue;
        }
        strategyxbox::VideoMmdict video_mmdict;
        xbox::xbox_result_status_t status = strategyxbox::VideoMmdict::extract(result, res_index, &video_mmdict);
        if (status != xbox::XBOX_RESULT_OK) {
            CDEBUG_LOG("videoq_mmdict ideaid[%lu] extract xbox result fail", td._videoq_clk_advs[i].ideaid);
            continue;
        }
        if (video_mmdict.has_video_mmdict()){
            std::string mmdict_item = video_mmdict.video_mmdict();
            if (mmdict_item == "-" or mmdict_item.empty()) {
                continue;
            }
            std::vector<std::string> mmdict_vector;
            if (parse_string_into_string_vector(mmdict_item, mmdict_vector) == false) {
                CWARNING_LOG("videoq split clk_mmdict  [%s] gets exception", mmdict_item.c_str());
            } else {
                for (uint32_t index = 0; index < mmdict_vector.size(); ++index) {
                    if (mmdict_deup_set.find(mmdict_vector[index]) == mmdict_deup_set.end()) {
                        if (clk_mmdict_feas == 0) {
                            td.mmdict_clkfeas.appendf("%s", mmdict_vector[index].c_str());
                        } else {
                            td.mmdict_clkfeas.appendf(",%s", mmdict_vector[index].c_str());
                        }
                        ++clk_mmdict_feas;
                        mmdict_deup_set.insert(mmdict_vector[index]);
                        CDEBUG_LOG("videoq mmdict add mmdict[%s] to mmdict_clkfeas", mmdict_vector[index].c_str());
                    }
                }
            }

        }
    }
    res_index = _clk_nums;
    mmdict_deup_set.clear();
    for (uint32_t i = 0; i < _eplay_nums; ++i, ++res_index) {
        if (eplay_mmdict_feas >= videoq_mmdict_max_aspnums || res_index >= _status.size()) {
            break;
        }
        if (_status[res_index] != 0) {
            continue;
        }
        strategyxbox::VideoMmdict video_mmdict;
        xbox::xbox_result_status_t status = strategyxbox::VideoMmdict::extract(result, res_index, &video_mmdict);
        if (status != xbox::XBOX_RESULT_OK) {
            CDEBUG_LOG("videoq_mmdict ideaid[%lu] extract xbox result fail", td._videoq_eplay_advs[i].ideaid);
            continue;
        }
        if (video_mmdict.has_video_mmdict()){
            std::string mmdict_item = video_mmdict.video_mmdict();
            std::vector<std::string> mmdict_vector;
            if (mmdict_item == "-" or mmdict_item.empty()) {
                continue;
            }
            if (parse_string_into_string_vector(mmdict_item, mmdict_vector) == false) {
                CWARNING_LOG("videoq split eplay_mmdict  [%s] gets exception", mmdict_item.c_str());
            } else {
                for (uint32_t index = 0; index < mmdict_vector.size(); ++index) {
                    if (mmdict_deup_set.find(mmdict_vector[index]) == mmdict_deup_set.end()) {
                        if (eplay_mmdict_feas == 0) {
                            td.mmdict_eplayfeas.appendf("%s", mmdict_vector[index].c_str());
                        } else {
                            td.mmdict_eplayfeas.appendf(",%s", mmdict_vector[index].c_str());
                        }
                        ++eplay_mmdict_feas;
                        mmdict_deup_set.insert(mmdict_vector[index]);
                        CDEBUG_LOG("videoq mmdict add mmdict[%s] to mmdict_eplayfeas", mmdict_vector[index].c_str());
                    }
                }
            }

        }
    }
    res_index = _clk_nums + _eplay_nums;
    for (iterator iter = _adv_list->begin(); iter != _adv_list->end(); ++iter, ++res_index) {
        if (_status[res_index] != 0) {
            continue;
        }        
        advt_data_t* adv = *iter;
        strategyxbox::VideoMmdict videoq_mmdict;
        xbox::xbox_result_status_t status = strategyxbox::VideoMmdict::extract(result, res_index, &videoq_mmdict);
        if (status != xbox::XBOX_RESULT_OK) {
            CDEBUG_LOG("videoq_mmdict ideaid[%lu] extract xbox result fail", adv->idea_id);
            continue;
        }
        if (videoq_mmdict.has_title_mmdict()) {
            adv->title_mmdict = videoq_mmdict.title_mmdict();
            CDEBUG_LOG("videoq_mmdict ideaid[%lu] extract title_mmdict result[%s] sucess", adv->idea_id, adv->title_mmdict.c_str());
        }
        if (videoq_mmdict.has_video_mmdict()) {
            adv->video_mmdict = videoq_mmdict.video_mmdict();
            CDEBUG_LOG("videoq_mmdict ideaid[%lu] extract video_mmdict result[%s] sucess", adv->idea_id, adv->video_mmdict.c_str());
        }
    }
    return 0;
}
// ImageInfoFeaParllelRequest
int ImageInfoFeaParllelRequest::set_data(im::remix::QueryContext* ctx,
        adv_list_t* adv_list, const PluginParams* params) {
    if (ctx == NULL || adv_list == NULL || params == NULL) {
        CFATAL_LOG("ctx or adv_list or params is null");
        return -1;
    }
    _q_ctx = ctx;
    _params = params;
    _adv_list = adv_list;
    return 0;
}

int ImageInfoFeaParllelRequest::fill_request(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("image info handler is null");
        return -1;
    }

    iterator iter = _adv_list->begin();
    for (; iter != _adv_list->end(); ++iter) {
        advt_data_t* adv = *iter;
        if (adv == NULL) {
            CFATAL_LOG("adv_list iterator is null");
            return -1;
        }


        for (uint32_t idx = 0; idx < adv->pic_csid64.size(); ++idx) {
            if (handler->add_key("%lu", adv->pic_csid64[idx]) >= 0 ) {
                _status.push_back(0);
                CDEBUG_LOG("image info add xbox key [%lu]", adv->pic_csid64[idx]);
            } else {
                _status.push_back(1);
                CWARNING_LOG("fill image_info's request error! csid: [%lu]",adv->pic_csid64[idx]);
            }
        }
    }
    return handler->key_count();
}

int ImageInfoFeaParllelRequest::parse_response(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("image info handler is null");
        return -1;
    }
    xbox::RawResultSet result;
    CHECK_STAT((handler->get_result(&result) >= 0), -1, "xbox seek failed");

    strategyxbox::ImageInfoFea image_info;
    uint32_t request_idx = 0;
    uint32_t response_idx = 0;
    for (iterator iter = _adv_list->begin(); iter != _adv_list->end(); ++iter) {
        advt_data_t* adv = *iter;
        adv->text_score.clear();
        adv->table_score.clear();
        adv->screen_score.clear();
        adv->card_score.clear();
        adv->doctor_score.clear();
        adv->board_score.clear();
        adv->disgust_score.clear();
        adv->qr_score.clear();
        adv->pure_score.clear();
        adv->college_score.clear();
        adv->face_number.clear();
        adv->ocr_content.clear();
        adv->ocr_ratio.clear();
        adv->ocr_filter.clear();
        adv->aesthetic_score.clear();
        adv->sharpness_score.clear();
        adv->class_4wtop1.clear();
        adv->class_4wtop2.clear();
        adv->class_4wtop3.clear();
        adv->class_970top1.clear();
        adv->class_970top2.clear();
        adv->class_970top3.clear();
        adv->class_4wtop1_id.clear();
        adv->class_4wtop2_id.clear();
        adv->class_4wtop3_id.clear();
        adv->class_970top1_id.clear();
        adv->class_970top2_id.clear();
        adv->class_970top3_id.clear();
        uint32_t valid_request_num = 0;
        for (uint32_t idx = 0; idx < adv->pic_csid64.size(); ++idx, ++request_idx) {
            if (request_idx >= _status.size()) {
                CWARNING_LOG("ImageInfo xbox idx [%u] out of request size [%u].", request_idx, _status.size());
                break;
            }
            if (_status[request_idx] != 0) {
                continue;
            }
            xbox::xbox_result_status_t status = strategyxbox::ImageInfoFea::extract(
                    result, response_idx, &image_info);
            response_idx++;
            if (status != xbox::XBOX_RESULT_OK) {
                CDEBUG_LOG("ImageInfo csid [%lu] extract xbox result failed",adv->pic_csid64[idx]);
                continue;
            }
            if (image_info.image_fea_size() < 28) {
                continue;
            }
            valid_request_num++;
            if (valid_request_num == 1) {
                adv->text_score.appendf("%s", image_info.image_fea(0).c_str());
                adv->table_score.appendf("%s", image_info.image_fea(1).c_str());
                adv->screen_score.appendf("%s", image_info.image_fea(2).c_str());
                adv->card_score.appendf("%s", image_info.image_fea(3).c_str());
                adv->doctor_score.appendf("%s", image_info.image_fea(4).c_str());
                adv->board_score.appendf("%s", image_info.image_fea(5).c_str());
                adv->disgust_score.appendf("%s", image_info.image_fea(6).c_str());
                adv->qr_score.appendf("%s", image_info.image_fea(7).c_str());
                adv->pure_score.appendf("%s", image_info.image_fea(8).c_str());
                adv->college_score.appendf("%s", image_info.image_fea(9).c_str());
                adv->face_number.appendf("%s", image_info.image_fea(10).c_str());
                adv->ocr_content.appendf("%s", image_info.image_fea(11).c_str());
                adv->ocr_ratio.appendf("%s", image_info.image_fea(12).c_str());
                adv->ocr_filter.appendf("%s", image_info.image_fea(13).c_str());
                adv->aesthetic_score.appendf("%s", image_info.image_fea(14).c_str());
                adv->sharpness_score.appendf("%s", image_info.image_fea(15).c_str());
                adv->class_4wtop1.appendf("%s", image_info.image_fea(16).c_str());
                adv->class_4wtop2.appendf("%s", image_info.image_fea(17).c_str());
                adv->class_4wtop3.appendf("%s", image_info.image_fea(18).c_str());
                adv->class_970top1.appendf("%s", image_info.image_fea(19).c_str());
                adv->class_970top2.appendf("%s", image_info.image_fea(20).c_str());
                adv->class_970top3.appendf("%s", image_info.image_fea(21).c_str());
                adv->class_4wtop1_id.appendf("%s", image_info.image_fea(22).c_str());
                adv->class_4wtop2_id.appendf("%s", image_info.image_fea(23).c_str());
                adv->class_4wtop3_id.appendf("%s", image_info.image_fea(24).c_str());
                adv->class_970top1_id.appendf("%s", image_info.image_fea(25).c_str());
                adv->class_970top2_id.appendf("%s", image_info.image_fea(26).c_str());
                adv->class_970top3_id.appendf("%s", image_info.image_fea(27).c_str());
            } else {
                adv->text_score.appendf("#%s", image_info.image_fea(0).c_str());
                adv->table_score.appendf("#%s", image_info.image_fea(1).c_str());
                adv->screen_score.appendf("#%s", image_info.image_fea(2).c_str());
                adv->card_score.appendf("#%s", image_info.image_fea(3).c_str());
                adv->doctor_score.appendf("#%s", image_info.image_fea(4).c_str());
                adv->board_score.appendf("#%s", image_info.image_fea(5).c_str());
                adv->disgust_score.appendf("#%s", image_info.image_fea(6).c_str());
                adv->qr_score.appendf("#%s", image_info.image_fea(7).c_str());
                adv->pure_score.appendf("#%s", image_info.image_fea(8).c_str());
                adv->college_score.appendf("#%s", image_info.image_fea(9).c_str());
                adv->face_number.appendf("#%s", image_info.image_fea(10).c_str());
                adv->ocr_content.appendf("#%s", image_info.image_fea(11).c_str());
                adv->ocr_ratio.appendf("#%s", image_info.image_fea(12).c_str());
                adv->ocr_filter.appendf("#%s", image_info.image_fea(13).c_str());
                adv->aesthetic_score.appendf("#%s", image_info.image_fea(14).c_str());
                adv->sharpness_score.appendf("#%s", image_info.image_fea(15).c_str());
                adv->class_4wtop1.appendf("#%s", image_info.image_fea(16).c_str());
                adv->class_4wtop2.appendf("#%s", image_info.image_fea(17).c_str());
                adv->class_4wtop3.appendf("#%s", image_info.image_fea(18).c_str());
                adv->class_970top1.appendf("#%s", image_info.image_fea(19).c_str());
                adv->class_970top2.appendf("#%s", image_info.image_fea(20).c_str());
                adv->class_970top3.appendf("#%s", image_info.image_fea(21).c_str());
                adv->class_4wtop1_id.appendf("#%s", image_info.image_fea(22).c_str());
                adv->class_4wtop2_id.appendf("#%s", image_info.image_fea(23).c_str());
                adv->class_4wtop3_id.appendf("#%s", image_info.image_fea(24).c_str());
                adv->class_970top1_id.appendf("#%s", image_info.image_fea(25).c_str());
                adv->class_970top2_id.appendf("#%s", image_info.image_fea(26).c_str());
                adv->class_970top3_id.appendf("#%s", image_info.image_fea(27).c_str());
            }
        }
        if (valid_request_num == 0) {
            adv->text_score = "-";
            adv->table_score = "-";
            adv->screen_score = "-";
            adv->card_score = "-";
            adv->doctor_score = "-";
            adv->board_score = "-";
            adv->disgust_score = "-";
            adv->qr_score = "-";
            adv->pure_score = "-";
            adv->college_score = "-";
            adv->face_number = "-";
            adv->ocr_content = "-";
            adv->ocr_ratio = "-";
            adv->ocr_filter = "-";
            adv->aesthetic_score = "-";
            adv->sharpness_score = "-";
            adv->class_4wtop1 = "-";
            adv->class_4wtop2 = "-";
            adv->class_4wtop3 = "-";
            adv->class_970top1 = "-";
            adv->class_970top2 = "-";
            adv->class_970top3 = "-";
            adv->class_4wtop1_id = "-";
            adv->class_4wtop2_id = "-";
            adv->class_4wtop3_id = "-";
            adv->class_970top1_id = "-";
            adv->class_970top2_id = "-";
            adv->class_970top3_id = "-";
        }
        CDEBUG_LOG("set_adv idea_id [%lu] extract from xbox, text_score is [%s]",
                adv->idea_id, adv->text_score.c_str());
        CDEBUG_LOG("set_adv idea_id [%lu] extract from xbox, table_score is [%s]",
                adv->idea_id, adv->table_score.c_str());
        CDEBUG_LOG("set_adv idea_id [%lu] extract from xbox, screen_score is [%s]",
                adv->idea_id, adv->screen_score.c_str());
        CDEBUG_LOG("set_adv idea_id [%lu] extract from xbox, card_score is [%s]",
                adv->idea_id, adv->card_score.c_str());
        CDEBUG_LOG("set_adv idea_id [%lu] extract from xbox, doctor_score is [%s]",
                adv->idea_id, adv->doctor_score.c_str());
        CDEBUG_LOG("set_adv idea_id [%lu] extract from xbox, board_score is [%s]",
                adv->idea_id, adv->board_score.c_str());
        CDEBUG_LOG("set_adv idea_id [%lu] extract from xbox, disgust_score is [%s]",
                adv->idea_id, adv->disgust_score.c_str());
        CDEBUG_LOG("set_adv idea_id [%lu] extract from xbox, qr_score is [%s]",
                adv->idea_id, adv->qr_score.c_str());
        CDEBUG_LOG("set_adv idea_id [%lu] extract from xbox, pure_score is [%s]",
                adv->idea_id, adv->pure_score.c_str());
        CDEBUG_LOG("set_adv idea_id [%lu] extract from xbox, college_score is [%s]",
                adv->idea_id, adv->college_score.c_str());
        CDEBUG_LOG("set_adv idea_id [%lu] extract from xbox, face_number is [%s]",
                adv->idea_id, adv->face_number.c_str());
        CDEBUG_LOG("set_adv idea_id [%lu] extract from xbox, ocr_content is [%s]",
                adv->idea_id, adv->ocr_content.c_str());
        CDEBUG_LOG("set_adv idea_id [%lu] extract from xbox, ocr_ratio is [%s]",
                adv->idea_id, adv->ocr_ratio.c_str());
        CDEBUG_LOG("set_adv idea_id [%lu] extract from xbox, ocr_filter is [%s]",
                adv->idea_id, adv->ocr_filter.c_str());
        CDEBUG_LOG("set_adv idea_id [%lu] extract from xbox, aesthetic_score is [%s]",
                adv->idea_id, adv->aesthetic_score.c_str());
        CDEBUG_LOG("set_adv idea_id [%lu] extract from xbox, sharpness_score is [%s]",
                adv->idea_id, adv->sharpness_score.c_str());
        CDEBUG_LOG("set_adv idea_id [%lu] extract from xbox, class_4wtop1 is [%s]",
                adv->idea_id, adv->class_4wtop1.c_str());
        CDEBUG_LOG("set_adv idea_id [%lu] extract from xbox, class_4wtop2 is [%s]",
                adv->idea_id, adv->class_4wtop2.c_str());
        CDEBUG_LOG("set_adv idea_id [%lu] extract from xbox, class_4wtop3 is [%s]",
                adv->idea_id, adv->class_4wtop3.c_str());
        CDEBUG_LOG("set_adv idea_id [%lu] extract from xbox, class_970top1 is [%s]",
                adv->idea_id, adv->class_970top1.c_str());
        CDEBUG_LOG("set_adv idea_id [%lu] extract from xbox, class_970top2 is [%s]",
                adv->idea_id, adv->class_970top2.c_str());
        CDEBUG_LOG("set_adv idea_id [%lu] extract from xbox, class_970top3 is [%s]",
                adv->idea_id, adv->class_970top3.c_str());
        CDEBUG_LOG("set_adv idea_id [%lu] extract from xbox, class_4wtop1_id is [%s]",
                adv->idea_id, adv->class_4wtop1_id.c_str());
        CDEBUG_LOG("set_adv idea_id [%lu] extract from xbox, class_4wtop2_id is [%s]",
                adv->idea_id, adv->class_4wtop2_id.c_str());
        CDEBUG_LOG("set_adv idea_id [%lu] extract from xbox, class_4wtop3_id is [%s]",
                adv->idea_id, adv->class_4wtop3_id.c_str());
        CDEBUG_LOG("set_adv idea_id [%lu] extract from xbox, class_970top1_id is [%s]",
                adv->idea_id, adv->class_970top1_id.c_str());
        CDEBUG_LOG("set_adv idea_id [%lu] extract from xbox, class_970top2_id is [%s]",
                adv->idea_id, adv->class_970top2_id.c_str());
        CDEBUG_LOG("set_adv idea_id [%lu] extract from xbox, class_970top3_id is [%s]",
                adv->idea_id, adv->class_970top3_id.c_str());
    }
    return 0;
}

// ImageInfoFeaWithMtqParllelRequest
int ImageInfoFeaWithMtqParllelRequest::set_data(im::remix::QueryContext* ctx,
        adv_list_t* adv_list, const PluginParams* params) {
    if (ctx == NULL || adv_list == NULL || params == NULL) {
        CFATAL_LOG("ctx or adv_list or params is null");
        return -1;
    }
    _q_ctx = ctx;
    _params = params;
    _adv_list = adv_list;
    return 0;
}
int ImageInfoFeaWithMtqParllelRequest::fill_request(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("image info handler is null");
        return -1;
    }
    iterator iter = _adv_list->begin();
    _key_to_idx_map.clear();
    std::vector<bsl::string> key_vec;
    for (; iter != _adv_list->end(); ++iter) {
        advt_data_t* adv = *iter;
        if (adv == NULL) {
            CFATAL_LOG("adv_list iterator is null");
            return -1;
        }
        for (uint32_t idx = 0; idx < adv->pic_csid64.size(); ++idx) {
            bsl::string key = "";
            key.appendf("%lu", adv->pic_csid64[idx]);
            if (_key_to_idx_map.find(key) == _key_to_idx_map.end()) {
                key_vec.push_back(key);
                _key_to_idx_map[key] = key_vec.size() - 1;
                CDEBUG_LOG("add image_info_xbox key: %s to dedup set", key.c_str());
            } else {
                CDEBUG_LOG("set image_info_xbox key: %s to use cache", key.c_str());
            }
        }  // end of csid64_list loop
        uint32_t dynamic_ads_list_size = adv->dynamic_ads_list.size();
        if (dynamic_ads_list_size <= 0) {
            continue;
        }
        for (uint32_t i = 0; i < dynamic_ads_list_size; ++i) {
            dynamic_material_info & mat = adv->dynamic_ads_list[i];
            if (!mat.csid.empty()) {
                for (base::StringSplitter s(mat.csid.c_str(), '#'); s; ++s) {
                    std::string tmpcsid(s.field(), s.length());
                    bsl::string key = "";
                    uint64_t csid64 = csid_to_uint64(tmpcsid);
                    key.appendf("%lu", csid64);
                    if (_key_to_idx_map.find(key) == _key_to_idx_map.end()) {
                        key_vec.push_back(key);
                        _key_to_idx_map[key] = key_vec.size() - 1;
                        CDEBUG_LOG("add image_info_xbox key: %s to dedup set", key.c_str());
                    } else {
                        CDEBUG_LOG("set image_info_xbox key: %s to use cache", key.c_str());
                    }
                }
            }
        } // end of dynamic_ads_list loop
    } // end of _adv_list loop
    //std::vector<bsl::string> * xbox_key_vec = &key_vec;
    for (uint32_t k = 0; k < key_vec.size(); ++k) {
        // add key for every csid
        if (handler->add_key("%s", key_vec[k].c_str()) < 0) {
            CWARNING_LOG("add image_info_xbox key failed");
            _status.push_back(1);
        } else {
            CDEBUG_LOG("add image_info_xbox key: %s", key_vec[k].c_str());
            _key_size++;
            _status.push_back(0);
        }
    }
    if (_key_size < 1) {
        return -1;
    }
    return handler->key_count();
}
int ImageInfoFeaWithMtqParllelRequest::parse_response(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("image info handler is null");
        return -1;
    }
    xbox::RawResultSet result;
    CHECK_STAT((handler->get_result(&result) >= 0), -1, "xbox seek failed");
    strategyxbox::ImageInfoFea image_info;
    xbox::xbox_result_status_t status;
    uint32_t request_idx = 0;
    uint32_t response_idx = 0;
    std::vector<std::vector<bsl::string> > imageinfo_res_vec;
    std::vector<int> status_res_vec;
    for (request_idx = 0; request_idx < _status.size(); ++request_idx) {
        std::vector<bsl::string> richmedia_info;
        richmedia_info.clear();
        if (_status[request_idx] != 0) {
            status_res_vec.push_back(-1);
            imageinfo_res_vec.push_back(richmedia_info);
            continue;
        }
        status = strategyxbox::ImageInfoFea::extract(result, response_idx, &image_info);
        ++response_idx;
        if (status != xbox::XBOX_RESULT_OK) {
            CDEBUG_LOG("image_info idx[%u] extract result failed", request_idx);
            status_res_vec.push_back(-1);
            imageinfo_res_vec.push_back(richmedia_info);
            continue;
        }
        for (uint32_t i = 0; i < image_info.image_fea_size(); i++) {
            richmedia_info.push_back(image_info.image_fea(i).c_str());
        }
        status_res_vec.push_back(0);
        imageinfo_res_vec.push_back(richmedia_info);
    }
    // record image fea for every adv
    for (iterator iter = _adv_list->begin(); iter != _adv_list->end(); ++iter) {
        advt_data_t* adv = *iter;
        for (uint32_t idx = 0; idx < adv->pic_csid64.size(); ++idx) {
            int csid_idx = -1;
            bsl::string key = "";
            key.appendf("%lu", adv->pic_csid64[idx]);
            if (_key_to_idx_map.find(key) != _key_to_idx_map.end()) {
                csid_idx = _key_to_idx_map[key];
            }
            if (csid_idx >= 0 && csid_idx < status_res_vec.size() && status_res_vec[csid_idx] == 0) {
                if (csid_idx < imageinfo_res_vec.size()
                    && adv->csid64_richmedia_info_map.find(adv->pic_csid64[idx]) == adv->csid64_richmedia_info_map.end()) {
                    adv->csid64_richmedia_info_map[adv->pic_csid64[idx]] = imageinfo_res_vec[csid_idx];
                    CDEBUG_LOG("adv idea_id [%lu] add csid64 key [%lu]", adv->idea_id, adv->pic_csid64[idx]);
                }
            }
        } // end of pic_csid64 list loop
        uint32_t dynamic_ads_list_size = adv->dynamic_ads_list.size();
        if (dynamic_ads_list_size <= 0) {
            continue;
        }
        for (uint32_t i = 0; i < dynamic_ads_list_size; ++i) {
            dynamic_material_info & mat = adv->dynamic_ads_list[i];
            if (!mat.csid.empty()) {
                for (base::StringSplitter s(mat.csid.c_str(), '#'); s; ++s) {
                    std::string tmpcsid(s.field(), s.length());
                    uint64_t csid64 = csid_to_uint64(tmpcsid);
                    int csid_idx = -1;
                    bsl::string key = "";
                    key.appendf("%lu", csid64);
                    if (_key_to_idx_map.find(key) != _key_to_idx_map.end()) {
                        csid_idx = _key_to_idx_map[key];
                    }
                    if (csid_idx >= 0 && csid_idx < status_res_vec.size() && status_res_vec[csid_idx] == 0) {
                        if (csid_idx < imageinfo_res_vec.size()
                            && adv->csid64_richmedia_info_map.find(csid64) == adv->csid64_richmedia_info_map.end()) {
                            adv->csid64_richmedia_info_map[csid64] = imageinfo_res_vec[csid_idx];
                            CDEBUG_LOG("adv idea_id [%lu] add csid64 key [%lu]", adv->idea_id, csid64);
                        }
                    }
                }
            }
        } // end of dynamic_ads_list loop
    } // end of adv list loop
    return 0;
}

int DuxiaodianOrderOptimizeRequest::set_data(im::remix::QueryContext* ctx,
        adv_list_t* adv_list, const PluginParams* params) {
    if (ctx == NULL || adv_list == NULL || params == NULL) {
        CFATAL_LOG("ctx or adv_list or params is null");
        return -1;
    }
    _q_ctx = ctx;
    _params = params;
    _adv_list = adv_list;
    return 0;
}

int DuxiaodianOrderOptimizeRequest::fill_request(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("DuxiaodianOrderOptimizeRequest info handler is null");
        return -1;
    }

    iterator iter = _adv_list->begin();
    for (; iter != _adv_list->end(); ++iter) {
        advt_data_t* adv = *iter;
        if (adv == NULL) {
            CFATAL_LOG("adv_list iterator is null in DuxiaodianOrderOptimizeRequest");
            return -1;
        }

        if (!adv->dxd_product_id.empty()) {
            if (handler->add_key("%s", adv->dxd_product_id.c_str()) >= 0 ) {
                _status.emplace_back(0);
                CDEBUG_LOG("DuxiaodianOrderOptimizeRequest info add key[%s] success!", adv->dxd_product_id.c_str());
            } else {
                _status.emplace_back(1);
                CWARNING_LOG("DuxiaodianOrderOptimizeRequest info add key[%s]% error!", adv->dxd_product_id.c_str());
            }
        } else {
            _status.emplace_back(1);
            CDEBUG_LOG("DuxiaodianOrderOptimizeRequest doesn't have product_id, idea[%lu]!", adv->idea_id);
        }
    }
    return handler->key_count();
}

int DuxiaodianOrderOptimizeRequest::parse_shantou_info_new(
            const feed::feedas::pa_material::ShantouPaadrestNew& shantou_info_new,
            advt_data_t* adv, 
            xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("info handler is null");
        return -1;
    }

    ThreadData& td = TD(_q_ctx);
    if (shantou_info_new.key_name_size() == 0 || 
            shantou_info_new.key_name_size() != shantou_info_new.value_index_size()) {
        CWARNING_LOG("shantou_info_new[%lu] kv size error[%u][%u]",
                adv->idea_id, shantou_info_new.key_name_size(), shantou_info_new.value_index_size());
        return -1;
    }
    try {
        for (int i = 0; i < shantou_info_new.key_name_size(); ++i) {
            int value_idx = shantou_info_new.value_index(i);
            if (value_idx >= shantou_info_new.values_size() || value_idx < 0) {
                CFATAL_LOG("shantou_info_new[%lu] value idx[%d] exceed limit[%lu].", 
                    adv->idea_id, value_idx, shantou_info_new.values_size());
                return -1;
            }
            std::string key = shantou_info_new.key_name(i);
            std::string value_str = shantou_info_new.values(value_idx);
            const char* p_key = key.c_str();
            const char* p_value = value_str.c_str();
            if (is_src_in_config(PD()->global_params_conf->duxiaodian_order_optimize_srcids(),
                    td.aspreq_data.src_id[0])) {
                if (strcmp(p_key, "price") == 0) {
                    adv->dxd_floating_price = atof(p_value);
                    CDEBUG_LOG("DuxiaodianOrderOptimize[%lu] get dxd_floating_price[%f]",
                            adv->idea_id, adv->dxd_floating_price);
                }
                if (strcmp(p_key, "image") == 0) {
                    adv->dxd_floating_icon = p_value;
                    CDEBUG_LOG("DuxiaodianOrderOptimize[%lu] get dxd_floating_icon[%s]",
                            adv->idea_id, adv->dxd_floating_icon.c_str());
                }
                if (strcmp(p_key, "name") == 0) {
                    adv->dxd_floating_title = p_value;
                    CDEBUG_LOG("DuxiaodianOrderOptimize[%lu] get dxd_floating_title[%s]",
                            adv->idea_id, adv->dxd_floating_title.c_str());
                }
                if (strcmp(p_key, "spuSpecificationUrl") == 0) {
                    adv->dxd_floating_button_url = p_value;
                    CDEBUG_LOG("DuxiaodianOrderOptimize[%lu] get dxd_floating_button_url[%s]",
                            adv->idea_id, adv->dxd_floating_button_url.c_str());
                }
                if (strcmp(p_key, "spuDetailUrl") == 0) {
                    adv->dxd_floating_detail_url = p_value;
                    CDEBUG_LOG("DuxiaodianOrderOptimize[%lu] get dxd_floating_detail_url[%s]",
                            adv->idea_id, adv->dxd_floating_detail_url.c_str());
                }
                if (strcmp(p_key, "value") == 0) {
                    adv->dxd_floating_origin_price = atof(p_value);
                    CDEBUG_LOG("DuxiaodianOrderOptimize[%lu] get dxd_floating_origin_price[%f]",
                            adv->idea_id, adv->dxd_floating_origin_price);
                }
                if (strcmp(p_key, "optimizer.couponsDesc") == 0) {
                    adv->dxd_floating_subtitle = p_value;
                    CDEBUG_LOG("DuxiaodianOrderOptimize[%lu] get dxd_floating_subtitle[%s]",
                            adv->idea_id, adv->dxd_floating_subtitle.c_str());
                }
                if (strcmp(p_key, "tags") == 0) {
                    adv->dxd_floating_taglist = p_value;
                    CDEBUG_LOG("DuxiaodianOrderOptimize[%lu] get dxd_floating_taglist[%s]",
                            adv->idea_id, adv->dxd_floating_taglist.c_str());
                }
            }

            // 落地页前端 优化需要的相关字段解析
            if (g_switches_on(enable_dxd_style_info_conv)) {
                std::string outerid = "outerID";
                if (key == outerid) {
                    adv->dxd_spuid = p_value;
                    CDEBUG_LOG("DuxiaodianOrderOptimize[%lu] get dxd_spuid[%s]",
                            adv->idea_id, adv->dxd_spuid.c_str());
                }
            }

            if (strcmp(p_key, "supportPayType") == 0) {
                adv->dxd_support_pay_type = p_value;
                CDEBUG_LOG("DuxiaodianOrderOptimize[%lu] get dxd_support_pay_type[%s]",
                        adv->idea_id, adv->dxd_support_pay_type.c_str());
                if (g_switches_on(enable_dxd_pay_type_to_eshop_type) && std::stoi(adv->eshop_type) > 0) {
                    std::string pre_pay_type = "1-";
                    adv->eshop_type = pre_pay_type + p_value;
                    CDEBUG_LOG("DuxiaodianOrderOptimize[%lu] use dxd_pay_type[%s] replace eshop_type",
                            adv->idea_id, adv->eshop_type.c_str());
                }
            }
        }
    } catch (const bsl::Exception &cre) {
        CFATAL_LOG("bsl except msg:%s", cre.what());
        CFATAL_LOG("bsl except stack:%s", cre.stack());
        return -1;
    } catch (...) {
        CFATAL_LOG("parse pa product info error!");
        return -1;
    }
    if (is_src_in_config(PD()->global_params_conf->duxiaodian_order_optimize_srcids(),
            td.aspreq_data.src_id[0])) {
        if (!(adv->dxd_floating_price < EPS)
                && !adv->dxd_floating_icon.empty()
                && !adv->dxd_floating_title.empty()) {
            adv->is_hit_dxd_order_opt = true;
        } else {
            adv->is_hit_dxd_order_opt = false;
            return -1;
        }
    }
    return 0;
}

int DuxiaodianOrderOptimizeRequest::parse_response(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("image info handler is null");
        return -1;
    }

    ThreadData& td = TD(_q_ctx);
    xbox::RawResultSet result;
    CHECK_STAT((handler->get_result(&result) >= 0), -1, "DuxiaodianOrderOptimizeRequest xbox seek failed");
    
    pa_product_material::XboxPaProductDetailResponse shantou_info;
    feed::feedas::pa_material::ShantouPaadrestNew shantou_info_new;
    xbox::xbox_result_status_t status;
    uint32_t request_idx = 0;
    uint32_t response_idx = 0;

    for (iterator iter = _adv_list->begin(); iter != _adv_list->end(); ++iter, ++request_idx) {
        advt_data_t* adv = *iter;
        if (adv == NULL) {
            CFATAL_LOG("adv_list iterator is null in DuxiaodianOrderOptimizeRequest");
            return -1;
        }

        if (request_idx >= _status.size()) {
            CWARNING_LOG("DuxiaodianOrderOptimizeRequest xbox idx [%u] out of request size [%u].", 
                    request_idx, _status.size());
            break;
        }
        // didn't request out of some reason.
        if (_status[request_idx] != 0) {
            continue;
        }

        shantou_info.Clear();
        shantou_info_new.Clear();
        if (g_switches_on(enable_new_xbox_get_dxd_pay_type)) {
            status = feed::feedas::pa_material::ShantouPaadrestNew::extract(
                    result, response_idx, &shantou_info_new);
            CDEBUG_LOG("DuxiaodianOrderOptimize[%lu] extract XboxDxdProductInfoNew", adv->idea_id);
        } else {
            status = pa_product_material::XboxPaProductDetailResponse::extract(
                    result, response_idx, &shantou_info);
        }
        ++response_idx;

        if (status != xbox::XBOX_RESULT_OK) {
            CDEBUG_LOG("DuxiaodianOrderOptimize idx[%u] extract result failed.", request_idx);
            continue;
        } else {
            // 必须字段一定需要，如果没有则跳过其他步骤
            if (g_switches_on(enable_new_xbox_get_dxd_pay_type)) {
                if (parse_shantou_info_new(shantou_info_new, adv, handler) != 0) {
                    CDEBUG_LOG("DuxiaodianOrderOptimize[%lu] parse shantou_info_new failed", adv->idea_id);
                    continue;
                }
            } else {
                if (shantou_info.has_content()) {
                    try {
                        bsl::ResourcePool* p_resource_pool = REQ_RP(_q_ctx);;
                        bsl::var::GBKJsonDeserializer jd(*p_resource_pool);
                        bsl::var::IVar& content = jd.deserialize(shantou_info.content().c_str());

                        const char* FIELDS_KEY = "fields";
                        if (!content.is_dict() || content.get(FIELDS_KEY).is_null()
                                || !content.get(FIELDS_KEY).is_array()) {
                            CWARNING_LOG("content meta error");
                            continue;
                        }
                        // 找出需要的字段
                        const bsl::var::IVar& fields_var = content[FIELDS_KEY];
                        for (size_t i = 0; i < fields_var.size(); ++i) {
                            const bsl::var::IVar& field_var = fields_var[i];
                            if (!field_var.is_dict()) {
                                continue;
                            }
                            const bsl::var::IVar* var = &field_var.get("text");
                            if (var->is_null()) {
                                var = &field_var.get("image");
                            }
                            if (!var->is_null() && var->is_dict()
                                    && !var->get("key").is_null() && !var->get("value").is_null()) {
                                const bsl::var::IVar& key = var->get("key");
                                const bsl::var::IVar& value = var->get("value");
                                const char* p_key = key.c_str();
                                const char* p_value = value.c_str();

                                if (strcmp(p_key, "price") == 0) {
                                    adv->dxd_floating_price = atof(p_value);
                                    CDEBUG_LOG("DuxiaodianOrderOptimize[%lu] get dxd_floating_price[%f]",
                                            adv->idea_id, adv->dxd_floating_price);
                                }
                                if (strcmp(p_key, "image") == 0) {
                                    adv->dxd_floating_icon = p_value;
                                    CDEBUG_LOG("DuxiaodianOrderOptimize[%lu] get dxd_floating_icon[%s]",
                                            adv->idea_id, adv->dxd_floating_icon.c_str());
                                }
                                if (strcmp(p_key, "name") == 0) {
                                    adv->dxd_floating_title = p_value;
                                    CDEBUG_LOG("DuxiaodianOrderOptimize[%lu] get dxd_floating_title[%s]",
                                            adv->idea_id, adv->dxd_floating_title.c_str());
                                }
                                if (strcmp(p_key, "attributes.spuSpecificationUrl") == 0) {
                                    adv->dxd_floating_button_url = p_value;
                                    CDEBUG_LOG("DuxiaodianOrderOptimize[%lu] get dxd_floating_button_url[%s]",
                                            adv->idea_id, adv->dxd_floating_button_url.c_str());
                                }
                                if (strcmp(p_key, "attributes.spuDetailUrl") == 0) {
                                    adv->dxd_floating_detail_url = p_value;
                                    CDEBUG_LOG("DuxiaodianOrderOptimize[%lu] get dxd_floating_detail_url[%s]",
                                            adv->idea_id, adv->dxd_floating_detail_url.c_str());
                                }
                                if (strcmp(p_key, "value") == 0) {
                                    adv->dxd_floating_origin_price = atof(p_value);
                                    CDEBUG_LOG("DuxiaodianOrderOptimize[%lu] get dxd_floating_origin_price[%f]",
                                            adv->idea_id, adv->dxd_floating_origin_price);
                                }
                                if (strcmp(p_key, "optimizer.couponsDesc") == 0) {
                                    adv->dxd_floating_subtitle = p_value;
                                    CDEBUG_LOG("DuxiaodianOrderOptimize[%lu] get dxd_floating_subtitle[%s]",
                                            adv->idea_id, adv->dxd_floating_subtitle.c_str());
                                }
                                if (strcmp(p_key, "tags") == 0) {
                                    adv->dxd_floating_taglist = p_value;
                                    CDEBUG_LOG("DuxiaodianOrderOptimize[%lu] get dxd_floating_taglist[%s]",
                                            adv->idea_id, adv->dxd_floating_taglist.c_str());
                                }
                            }
                        }
                    } catch (const bsl::Exception &cre) {
                        CWARNING_LOG("bsl except msg:%s", cre.what());
                        CWARNING_LOG("bsl except stack:%s", cre.stack());
                        break;
                    } catch (const std::exception &cre) {
                        CWARNING_LOG("std except msg:%s", cre.what());
                        break;
                    } catch (...) {
                        CWARNING_LOG("other except");
                        break;
                    } 
                    // 必需字段齐全的情况下下一步，否则退出
                    if (!(adv->dxd_floating_price < EPS)
                            && !adv->dxd_floating_icon.empty()
                            && !adv->dxd_floating_title.empty()) {
                        adv->is_hit_dxd_order_opt = true;
                    } else {
                        adv->is_hit_dxd_order_opt = false;
                        continue;
                    }
                }
            }

            // 若target_url 为空，替换为 floating_detail_url
            std::string target_url(adv->target_url);
            if (target_url.compare(BLANK_DXD_TARGET_URL) == 0 &&
                        (!g_switches_on(enable_new_xbox_get_dxd_pay_type) ||
                        is_src_in_config(PD()->global_params_conf->duxiaodian_order_optimize_srcids(),
                        td.aspreq_data.src_id[0]))) {
                replace_target_url(*adv, adv->dxd_floating_detail_url.c_str());
            }
            CDEBUG_LOG("get idea[%lu], dxd_floating_price[%f], "\
                            "dxd_floating_icon[%s], "\
                            "dxd_floating_origin_price[%f], "\
                            "dxd_floating_title[%s], "\
                            "dxd_floating_button_url[%s], "\
                            "dxd_floating_detail_url[%s], "\
                            "dxd_floating_subtitle[%s], "\
                            "dxd_floating_taglist[%s]",
                            adv->idea_id, adv->dxd_floating_price, adv->dxd_floating_icon.c_str(),
                            adv->dxd_floating_origin_price, adv->dxd_floating_title.c_str(),
                            adv->dxd_floating_button_url.c_str(), adv->dxd_floating_detail_url.c_str(),
                            adv->dxd_floating_subtitle.c_str(), adv->dxd_floating_taglist.c_str());
        }
        // 对于双URL不为空的广告，设置is_dxd_order_opt_whitelist为true
        if (g_switches_on(duxiaodian_url_upgrade)
                && !adv->dxd_floating_button_url.empty()
                && !adv->dxd_floating_detail_url.empty()
                && (!g_switches_on(enable_new_xbox_get_dxd_pay_type)
                || is_src_in_config(PD()->global_params_conf->duxiaodian_order_optimize_srcids(),
                    td.aspreq_data.src_id[0]))) {
            adv->is_dxd_order_opt_whitelist = true;
            CDEBUG_LOG("adv[%lu] is_dxd_order_opt_whitelist is true because two urls are not empty", 
                    adv->idea_id);
        }
    }

    return 0;
}

int AdvAttentionParllelRequest::set_data(im::remix::QueryContext* ctx,
                                         adv_list_t* adv_list, const PluginParams* params) {
    if (ctx == NULL || adv_list == NULL || params == NULL) {
        CFATAL_LOG("ctx or adv_list or params is null");
        return -1;
    }
    _q_ctx = ctx;
    _params = params;
    _adv_list = adv_list;
    return 0;
}
int AdvAttentionParllelRequest::fill_request(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("adv_attention handler is null");
        return -1;
    }
    for (iterator iter = _adv_list->begin(); iter != _adv_list->end(); ++iter) {
        advt_data_t* adv = *iter;
        if (adv == NULL) {
            CFATAL_LOG("adv_list iterator is null");
            return -1;
        }
        if (handler->add_key("%lu", adv->idea_id) >= 0 ) {
            _status.push_back(0);
            CDEBUG_LOG("adv_attention add xbox key [%lu]", adv->idea_id);
        } else {
            _status.push_back(1);
            CWARNING_LOG("fill adv_attention request error! idea_id: [%lu]", adv->idea_id);
        }
    }
    return handler->key_count();
}
int AdvAttentionParllelRequest::parse_response(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("adv_attention handler is null");
        return -1;
    }
    xbox::RawResultSet result;
    CHECK_STAT((handler->get_result(&result) >= 0), -1, "xbox seek failed");
    uint32_t res_index = 0;
    for (iterator iter = _adv_list->begin(); iter != _adv_list->end(); ++iter, ++res_index) {
        advt_data_t* adv = *iter;
        strategyxbox::AdvAttention adv_attention;
        xbox::xbox_result_status_t status = strategyxbox::AdvAttention::extract(result, res_index, &adv_attention);
        if (status != xbox::XBOX_RESULT_OK) {
            CDEBUG_LOG("adv_attention idea_id [%lu] extract xbox result failed", adv->idea_id);
            continue;
        }
        adv->adv_attention = adv_attention.adv_attention();
        CDEBUG_LOG("adv_attention idea_id [%lu] extract from xbox, adv_attention is [%s]",
                         adv->idea_id, adv->adv_attention.c_str());
    }
    return 0;
}

int UserPreferenceParallelRequest::set_data(im::remix::QueryContext* ctx,
        const PluginParams* params) {
    if (ctx == NULL || params == NULL) {
        CWARNING_LOG("ctx or params is null");
        return -1;
    }
    _q_ctx = ctx;
    _params = params;
    return 0;
}

int UserPreferenceParallelRequest::fill_request(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("user_preference_ctrl_parallel_request handler is null");
        return -1;
    }
    ThreadData& td = TD(_q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    string cuid = aspreq_data.mob_cuid;
    if (!cuid.empty()){
        if ( handler->add_key("%s", cuid.c_str())) {
            CWARNING_LOG("add cuid error to user preference xbox");
            return -1;
        }
        CDEBUG_LOG("user preference xbox add_key mcuid[%s]", cuid.c_str());
        _key_size++;
    }
    return handler->key_count();
}

int UserPreferenceParallelRequest::parse_response(xbox::XboxHandle* handler)
{
    if (handler == NULL) {
        CFATAL_LOG("user_preference_parallel_request handler is null");
        return -1;
    }
    xbox::RawResultSet result;
    CHECK_STAT((handler->get_result(&result) >= 0), -1, "xbox seek failed");

    ThreadData& td = TD(_q_ctx);
    uint32_t count = 0;
    for (int i = 0; i < _key_size; i++) {
        strategyxbox::UserPreferenceAdInfoDict user_exit_ads;
        xbox::xbox_result_status_t status = strategyxbox::UserPreferenceAdInfoDict::extract(result, i, &user_exit_ads);
        if (status != xbox::XBOX_RESULT_OK) {
            CDEBUG_LOG("cuid exit ads estract xbox result failed.");
            continue;
        }
        for (int j = 0; j < user_exit_ads.exit_ad_info().size(); j++) {
            std::string id = user_exit_ads.exit_ad_info(j).id();
            uint32_t id_type = user_exit_ads.exit_ad_info(j).id_type();
            char key[256] = {0};
            int ret_value = 0;
            if (id_type == EXIT_AD_ID_TYPE_BRAND) {
                uint32_t sign1 = 0;
                uint32_t sign2 = 0;
                creat_sign_fs64(const_cast<char*>(id.c_str()), id.length(), &sign1, &sign2);
                uint64_t sign = sign1;
                sign = ((sign << 32) | sign2);
                ret_value = snprintf(key, sizeof(key), "%u_%lu", id_type, sign);
                if (ret_value >= sizeof(key) || ret_value < 0){
                    CWARNING_LOG("xbox key size is more than [%d]", sizeof(key));
                    continue; 
                }
                CDEBUG_LOG("cuid get item id[%lu] id_type[%u]", sign,
                        user_exit_ads.exit_ad_info(j).id_type());
            } else {
                ret_value = snprintf(key, sizeof(key), "%u_%s", id_type, id.c_str());
                if (ret_value >= sizeof(key) || ret_value < 0){
                    CWARNING_LOG("xbox key size is more than [%d]", sizeof(key));
                    continue; 
                }
                CDEBUG_LOG("cuid get item id[%s] id_type[%u]", id.c_str(),
                        user_exit_ads.exit_ad_info(j).id_type());
            }
            CDEBUG_LOG("exit add key %s", key);
            td.user_preference_ctrl_ad_map[key] = true;
            count++;
        }
    }
    CDEBUG_LOG("user preference exit ads added from xbox %u", count);
    return 0;
}

int AdClkSeqParallelRequest::set_data(im::remix::QueryContext* ctx,
        adv_list_t* adv_list, const PluginParams* params) {
    if (ctx == NULL || adv_list == NULL || params == NULL) {
        CFATAL_LOG("ctx or adv_list or params is null");
        return -1;
    }
    _q_ctx = ctx;
    _params = params;
    _adv_list = adv_list;
    return 0;
}

int AdClkSeqParallelRequest::fill_request(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("ad_clk_seq_xbox handler is null");
        return -1;
    }
    CDEBUG_LOG("ad_clk_seq_xbox request start");

    ThreadData& td = TD(_q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    string cuid = aspreq_data.mob_cuid;
    uint32_t cmatch = aspreq_data.cmatch[0];
    if (!cuid.empty()){
        if (handler->add_key("%u#%s", cmatch, cuid.c_str())) {
            CWARNING_LOG("add cuid error to ad_clk_seq_xbox");
            return -1;
        }
        CDEBUG_LOG("ad_clk_seq_xbox add_key cuid[%u#%s]", cmatch, cuid.c_str());
        _key_size++;
    }
    return handler->key_count();
}

int AdClkSeqParallelRequest::parse_response(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("handler is null");
        return -1;
    }
    xbox::RawResultSet result;
    CHECK_STAT((handler->get_result(&result) >= 0), -1, "xbox seek failed");
    strategyxbox::AdClkSeq ad_clk_seq_xbox;
    xbox::xbox_result_status_t status = strategyxbox::AdClkSeq::extract(result, 0, &ad_clk_seq_xbox);
    if (status != xbox::XBOX_RESULT_OK) {
        CDEBUG_LOG("ad_clk_seq_xbox extract xbox result failed");
        return -1;
    }

    ThreadData& td = TD(_q_ctx);
    td.trade2_clk_seq = ad_clk_seq_xbox.trade2_clk_seq();
    td.brand_clk_seq = ad_clk_seq_xbox.brand_clk_seq();
    td.word_clk_seq = ad_clk_seq_xbox.word_clk_seq();

    CDEBUG_LOG("parse_response: trade2_clk_seq[%s], brand_clk_seq[%s], word_clk_seq[%s]", 
            td.trade2_clk_seq.c_str(), td.brand_clk_seq.c_str(), td.word_clk_seq.c_str());
    return 0;
}

    
int OcpcGameFavorCuidParallelRequest::set_data(im::remix::QueryContext* ctx,
        adv_list_t* adv_list,
        const PluginParams* params) {
    CHECK_STAT((adv_list != NULL), -1, "advlist is null");
    if (ctx == NULL || params == NULL) {
        CWARNING_LOG("ctx or params is null");
        return -1;
    }
    _q_ctx = ctx;
    _params = params;
    _adv_list = adv_list;
    return 0;
}

int OcpcGameFavorCuidParallelRequest::fill_request(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("ocpc_game_favor_cuid handler is null");
        return -1;
    }
    ThreadData& td = TD(_q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    string cuid = aspreq_data.mob_cuid;
    if (!cuid.empty()){
        if ( handler->add_key("%s", cuid.c_str())) {
            CWARNING_LOG("add cuid error to ocpc game favor cuid xbox");
            return -1;
        }
        CDEBUG_LOG("ocpc game favor cuid xbox add_key mcuid[%s]", cuid.c_str());
        _key_size++;
    }
    return handler->key_count();
}

int OcpcGameFavorCuidParallelRequest::parse_response(xbox::XboxHandle* handler)
{
    if (handler == NULL) {
        CFATAL_LOG("ocpc_game_favor_cuid_request handler is null");
        return -1;
    }
    xbox::RawResultSet result;
    CHECK_STAT((handler->get_result(&result) >= 0), -1, "xbox seek failed");

    ThreadData& td = TD(_q_ctx);
    for (int i = 0; i < _key_size; i++) {
        strategyxbox::OcpcGameFavorCuidInfo ocpc_game_favor_cuid_info;
        xbox::xbox_result_status_t status = strategyxbox::OcpcGameFavorCuidInfo::extract(result, i, &ocpc_game_favor_cuid_info);
        if (status != xbox::XBOX_RESULT_OK) {
            CDEBUG_LOG("ocpc game favor cuid info estract xbox result failed.");
            continue;
        }
        std::map<uint32_t, float> ocpc_game_favor_map;
        ocpc_game_favor_map.clear();
        for (int j = 0; j < ocpc_game_favor_cuid_info.ocpc_favor_info().size(); j++) {
            uint32_t cuid_tag_id = ocpc_game_favor_cuid_info.ocpc_favor_info(j).cuid_tag_id();
            float favor_bid_ratio = ocpc_game_favor_cuid_info.ocpc_favor_info(j).favor_bid_ratio();
            ocpc_game_favor_map[cuid_tag_id] = favor_bid_ratio;
            CDEBUG_LOG("ocpc game favor cuid:[%d]th tagid[%u], bidratio[%f]", j, cuid_tag_id, favor_bid_ratio);
        }
        for (iterator iter = _adv_list->begin(); iter != _adv_list->end(); ++iter) {
            advt_data_t* adv = *iter;
            if (adv == NULL) {
                CWARNING_LOG("adv is null");
                continue;
            }
            int exp_flag = 0;
            if (g_switches_on(enable_ocpc_game_trade_info)) {
                uint32_t game_trade1 = PD()->global_params_conf->ocpc_game_trade1();
                get_adv_user_trade(_q_ctx, adv);
                if (adv->trade1 == game_trade1
                        && adv->bid_type == OCPC_BID_TYPE
                        && adv->ocpc_level == OCPC_SECOND_LEVEL) {
                    exp_flag = 1;
                }
                CDEBUG_LOG("adv[%lu] hit trade condition and parse xbox response, trade[%u], exp_flag[%u]", 
                        adv->idea_id, adv->trade1, exp_flag);
            }
            if (adv->mining_type == MINING_TYPE_GAME_SP || exp_flag == 1) {
                std::string game_favor_tag_list = PD()->global_params_conf->game_favor_tag_list(); 
                std::vector<std::string> tag_vector;
                const char* the_string_to_split = game_favor_tag_list.c_str();
                for (base::StringSplitter s(the_string_to_split, ','); s; ++s) {
                        std::string tag_id(s.field(), s.length());
                        tag_vector.push_back(tag_id);
                }
                for (size_t i = 0; i < tag_vector.size(); ++i) {
                    CDEBUG_LOG("index[%d], element[%s]", (int)i, tag_vector[i].c_str());
                    uint32_t favor_tag = 0;
                    try {
                        favor_tag = boost::lexical_cast<uint32_t>(tag_vector[i].c_str());
                    } catch(...) {
                        CWARNING_LOG("adv[%lu] favor_tag to uint32_t error!", adv->idea_id);
                        continue;
                    }
                    if (ocpc_game_favor_map.find(favor_tag) != ocpc_game_favor_map.end()) {
                        adv->favor_tag = favor_tag;
                        adv->favor_bidratio = ocpc_game_favor_map[favor_tag];
                        CDEBUG_LOG("adv[%lu] get favor[%u] bid ratio[%f]", adv->idea_id, adv->favor_tag, adv->favor_bidratio);
                        continue;
                    }
                }
            }
        }
    }
    return 0;
}



int AdcpmFeaWParallelRequest::set_data(im::remix::QueryContext* ctx,
        std::map<int, uint64_t> fea_key_sign, advt_data_t* adv_data, 
        const PluginParams* params) {
    if (ctx == NULL || params == NULL) {
        CFATAL_LOG("ctx or adv_list or params is null");
        return -1;
    }
    _q_ctx = ctx;
    _params = params;
    _adv_data = adv_data;
    _fea_key_sign = fea_key_sign;
    return 0;
}

int AdcpmFeaWParallelRequest::fill_request(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("AdcpmFeaW xbox_handler is null");
        return -1;
    }
    CDEBUG_LOG("AdcpmFeaW xbox request start");
    
    for (map<int, uint64_t>::iterator iter = _fea_key_sign.begin(); iter != _fea_key_sign.end(); iter++) {
        CDEBUG_LOG("AdcpmFeaW fill request key[%d_%lu]", iter->first, iter->second);
        if (handler->add_key("%d:%lu", iter->first, iter->second) >= 0) {
            _status.push_back(0);
            CDEBUG_LOG("AdcpmFeaW add xbox: key[%d:%lu]", 
                    iter->first, iter->second);
        } else {
            _status.push_back(1);
            CWARNING_LOG("AdcpmFeaW xbox request error: key[%d:%lu]", 
                    iter->first, iter->second);
        }

    }
    return handler->key_count();
}

int AdcpmFeaWParallelRequest::parse_response(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("handler is null");
        return -1;
    }
    xbox::RawResultSet result;
    CHECK_STAT((handler->get_result(&result) >= 0), -1, "xbox seek failed");
    xbox::xbox_result_status_t status;
    uint32_t res_index = 0;

    for (map<int, uint64_t>::iterator iter = _fea_key_sign.begin(); iter != _fea_key_sign.end(); iter++, ++res_index) {
        CDEBUG_LOG("AdcpmFeaW parse response key[%d_%lu]", iter->first, iter->second);
        strategyxbox::AdcpmFeaInfo adcpm_fea_info;
        xbox::xbox_result_status_t status = strategyxbox::AdcpmFeaInfo::extract(result, res_index, &adcpm_fea_info);
        if (status != xbox::XBOX_RESULT_OK) {
            if (status == xbox::XBOX_RESULT_NOT_FOUND)
                CDEBUG_LOG("adcpm_fea_info key[%d_%lu] extract xbox key not found!", iter->first, iter->second);
            else
                CDEBUG_LOG("adcpm_fea_info key[%d_%lu] extract xbox result fail", iter->first, iter->second);
            continue;
        }
        CDEBUG_LOG("adcpm_fea_info key[%d_%lu] extract xbox result find val[%f]", iter->first, iter->second, adcpm_fea_info.fea_ratio());
        _adv_data->fea_ratio_sum += adcpm_fea_info.fea_ratio();
    }

    return 0;
}

int RoiqFeaIdMappingRequest::set_data(im::remix::QueryContext* ctx,
        adv_list_t* adv_list, const PluginParams* params) {
    if (ctx == NULL || adv_list == NULL || params == NULL) {
        CFATAL_LOG("ctx or adv_list or params is null");
        return -1;
    }
    _q_ctx = ctx;
    _params = params;
    _adv_list = adv_list;
    return 0;
}

int RoiqFeaIdMappingRequest::fill_request(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("roiq_fea_id_mapping_xbox handler is null");
        return -1;
    }
    CDEBUG_LOG("roiq_fea_id_mapping_xbox request start");
    
    const std::string& cold_play_as_model_black_transtypes = PD()->global_params_conf->cold_play_as_model_black_transtypes(); 
    iterator iter = _adv_list->begin();
    for (; iter != _adv_list->end(); ++iter) {
        advt_data_t* adv = *iter;
        if (adv == NULL) {
            CFATAL_LOG("adv_list iterator is null");
            return -1;
        }
 
        if (adv->roiq_idmapping_tag == HIT_DICT_MAPPING_ADV || !adv->new_adv_flag 
                || is_src_in_config(cold_play_as_model_black_transtypes, adv->trans_type)) {
            continue;
        }

        if (handler->add_key("%s", adv->title.c_str()) >= 0 ) {
            _status.emplace_back(0);
            CDEBUG_LOG("roiq id mapping add xbox key [%s]", adv->title.c_str());
        } else {
            _status.emplace_back(1);
            CWARNING_LOG("fill roiq xbox id mapping's request error! key: [%s]", adv->title.c_str());
        }
        if (handler->add_key("%s_%s", adv->brand.c_str(), adv->title.c_str()) >= 0 ) {
            _status.emplace_back(0);
            CDEBUG_LOG("roiq id mapping add xbox key [%s_%s]", adv->brand.c_str(), adv->title.c_str());
        } else {
            _status.emplace_back(1);
            CWARNING_LOG("fill roiq xbox id mapping's request error! key: [%s_%s]", adv->brand.c_str(), adv->title.c_str());
        }
        
    }
    return handler->key_count();
}

int RoiqFeaIdMappingRequest::parse_response(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("roiq fea id mapping handler is null");
        return -1;
    }
    ThreadData& td = TD(_q_ctx);
    xbox::RawResultSet result;
    CHECK_STAT((handler->get_result(&result) >= 0), -1, "xbox seek failed");
    const std::string& cold_play_as_model_black_transtypes = PD()->global_params_conf->cold_play_as_model_black_transtypes();

    uint32_t request_idx = 0;
    uint32_t response_idx = 0;
    for (iterator iter = _adv_list->begin(); iter != _adv_list->end(); ++iter) {
        advt_data_t* adv = *iter;
        if (adv == NULL) {
            CFATAL_LOG("adv_list iterator is null");
            return -1;
        }

        if(g_switches_on(id_mapping_info_stat)){
            td.adv_num ++;
            if (adv->new_adv_flag) {
                td.new_adv_num ++;
            }
        }

        if (adv->roiq_idmapping_tag == HIT_DICT_MAPPING_ADV || !adv->new_adv_flag 
                || is_src_in_config(cold_play_as_model_black_transtypes, adv->trans_type)) {
            continue;
        }

        feedas::RoiqFeaIdMapping  roiq_fea_id_mapping_xbox_title;
        feedas::RoiqFeaIdMapping  roiq_fea_id_mapping_xbox_brand_title;
        feedas::RoiqFeaIdMapping* roiq_fea_id_mapping_xbox;
        bool title_xbox_ok = false;
        bool brand_title_xbox_ok = false;
        if (request_idx >= _status.size()) {
            CWARNING_LOG("RoiqFeaIdMappingRequest xbox idx [%u] out of request size [%u].", request_idx, _status.size());
            break;
        }
        if (_status[request_idx] == 0) {
            if (xbox::XBOX_RESULT_OK ==  feedas::RoiqFeaIdMapping::extract(result, response_idx, &roiq_fea_id_mapping_xbox_title)) {
                title_xbox_ok = true;
            }
            ++response_idx;
        }
  
        ++request_idx;
        if (request_idx >= _status.size()) {
            CWARNING_LOG("RoiqFeaIdMappingRequest xbox idx [%u] out of request size [%u].", request_idx, _status.size());
            break;
        }
        
        if (_status[request_idx] == 0) {
            if (xbox::XBOX_RESULT_OK == feedas::RoiqFeaIdMapping::extract(result, response_idx, &roiq_fea_id_mapping_xbox_brand_title)) {
                brand_title_xbox_ok = true; 
            }
            ++response_idx;
        }
        ++request_idx;
        if (!brand_title_xbox_ok && !title_xbox_ok) {
            CDEBUG_LOG("roiq fea id mapping extract xbox result failed");
            continue;
        }
        
        //prefer brand_title result
        if (brand_title_xbox_ok) { 
            roiq_fea_id_mapping_xbox = &roiq_fea_id_mapping_xbox_brand_title;
            adv->roiq_idmapping_tag = HIT_XBOX_MAPPING_BRAND_TITLE_ADV;
            if(g_switches_on(id_mapping_info_stat)){ 
                td.brand_title_mapping_adv_num ++;
            }
        } else if (title_xbox_ok) {
            roiq_fea_id_mapping_xbox = &roiq_fea_id_mapping_xbox_title;
            adv->roiq_idmapping_tag = HIT_XBOX_MAPPING_TITLE_ADV;
            if(g_switches_on(id_mapping_info_stat)){ 
                td.title_mapping_adv_num ++;
            }
        }
        if (roiq_fea_id_mapping_xbox->has_mp_userid() && roiq_fea_id_mapping_xbox->mp_userid() != 0) {
            adv->mp_userid = roiq_fea_id_mapping_xbox->mp_userid();
        }

        if (roiq_fea_id_mapping_xbox->has_mp_planid() && roiq_fea_id_mapping_xbox->mp_planid() != 0) {
            adv->mp_planid = roiq_fea_id_mapping_xbox->mp_planid();
        }
        if (roiq_fea_id_mapping_xbox->has_mp_unitid() && roiq_fea_id_mapping_xbox->mp_unitid() != 0) {
            adv->mp_unitid = roiq_fea_id_mapping_xbox->mp_unitid();
        }
        if (roiq_fea_id_mapping_xbox->has_mp_ideaid() && roiq_fea_id_mapping_xbox->mp_ideaid() != 0) {
            adv->mp_ideaid = roiq_fea_id_mapping_xbox->mp_ideaid();
        }
        if (roiq_fea_id_mapping_xbox->has_mp_transid() && roiq_fea_id_mapping_xbox->mp_transid() != 0) {
            adv->mp_transid = roiq_fea_id_mapping_xbox->mp_transid();
        }
        if (roiq_fea_id_mapping_xbox->has_mp_mtid() && roiq_fea_id_mapping_xbox->mp_mtid() != 0) {
            adv->mp_mtid = roiq_fea_id_mapping_xbox->mp_mtid();
        }
        if (roiq_fea_id_mapping_xbox->has_mp_brand() && roiq_fea_id_mapping_xbox->mp_brand() != "-") {
            adv->mp_brand = roiq_fea_id_mapping_xbox->mp_brand();
        }
        if (roiq_fea_id_mapping_xbox->has_mp_title() && roiq_fea_id_mapping_xbox->mp_title() !=  "-") {
            adv->mp_title = roiq_fea_id_mapping_xbox->mp_title();
        }
        CDEBUG_LOG("ideaid[%lu] mapping ok", adv->idea_id); 
        CDEBUG_LOG("xbox mapping: userid[%u] planid[%lu] unitid[%lu] ideaid[%lu] transid[%u] mtid[%u] " \
             "brand[%s] title[%s]: mp_userid[%u] mp_planid[%lu] mp_unitid[%lu] " \
             "mp_ideaid[%lu] mp_transid[%u] mp_mtid[%u] mp_brand[%s] mp_title[%s]", 
             adv->user_id, adv->plan_id, adv->unit_id, adv->idea_id, adv->trans_id,
             adv->mt_id, adv->brand.c_str(), adv->title.c_str(), adv->mp_userid, 
             adv->mp_planid, adv->mp_unitid, adv->mp_ideaid, adv->mp_transid, 
             adv->mp_mtid, adv->mp_brand.c_str(), adv->mp_title.c_str());
    }
    return 0;
}

int V2hMaterialParallelRequest::set_data(im::remix::QueryContext* ctx,
        adv_list_t* adv_list, const PluginParams* params) {
    if (ctx == NULL || adv_list == NULL || params == NULL) {
        CFATAL_LOG("ctx or adv_list or params is null");
            return -1;
    }
    _q_ctx = ctx;
    _params = params;
    _adv_list = adv_list;
    return 0;
}

int V2hMaterialParallelRequest::fill_request(xbox::XboxHandle* handler) {
    CHECK_FATAL_RETURN(handler != NULL);
    ThreadData& td = TD(_q_ctx);
    uint32_t verti_video_frame_trans_dict_version = _params->verti_video_frame_trans_dict_version();
    for (iterator iter = _adv_list->begin(); iter != _adv_list->end(); ++iter) {
        advt_data_t* adv = *iter;
        if (!is_vertical_video_mt(adv->mt_id)){
            continue;
        }
        if (handler->add_key("%u:%lu", verti_video_frame_trans_dict_version, adv->com_idea_id)) {
            CWARNING_LOG("version[%u] idea[%lu] add key to search his info fail", verti_video_frame_trans_dict_version, adv->com_idea_id);
            continue;
        }
        ++_key_size;
    }
    if (_key_size < 1) {
        return -1;
    }
    return handler->key_count();    
}

int V2hMaterialParallelRequest::parse_response(xbox::XboxHandle* handler) {
    CHECK_FATAL_RETURN(handler != NULL);
    xbox::RawResultSet result;
    if (handler->get_result(&result) < 0) {
        CWARNING_LOG("get result failed in v2h material xbox");
        return -1;
    }
    ThreadData& td = TD(_q_ctx);
    int key_idx = 0;
    for (iterator iter = _adv_list->begin(); iter != _adv_list->end(); ++iter) {
        if (key_idx >= handler->key_count()) {
            break;
        }
        advt_data_t* adv = *iter;
        if (!is_vertical_video_mt(adv->mt_id)){
            continue;
        }
        strategyxbox::V2hMaterial v2h_material;
        xbox::xbox_result_status_t status =
                strategyxbox::V2hMaterial::extract(result, key_idx, &v2h_material);
        ++key_idx;
        if (status != xbox::XBOX_RESULT_OK) {
            if (status == xbox::XBOX_RESULT_NOT_FOUND) {
                CDEBUG_LOG("comideaid[%lu] get v2h material key not found!",  adv->com_idea_id);
            } else {
                CDEBUG_LOG("comideaid[%lu] get v2h material result fail", adv->com_idea_id);
            }
            continue;
        } else {
            CDEBUG_LOG("comideaid[%lu] get v2h material result success!", adv->com_idea_id);
            if (is_pass_poster_csid_check(adv->ad_type)
                || (adv->pic_csid64.size() > 0 && adv->pic_csid64[0] == v2h_material.csid())) {
                adv->poster_ext_url = v2h_material.poster_ext();
                adv->poster_ext_csid = v2h_material.csid_ext();
                adv->bottom_pic = v2h_material.bottom_pic();
                adv->cover_tag = v2h_material.cover_tag();
                adv->width_heigth_ratio = v2h_material.width_heigth_ratio();
                adv->right_margin_ratio = v2h_material.right_margin_ratio();
                adv->start_clip_ratio = v2h_material.start_clip_ratio();
                adv->end_clip_ratio = v2h_material.end_clip_ratio();
                CDEBUG_LOG("comideaid[%lu], with v2h material ext_url[%s] ext_csid[%lu]"
                       " bottom_pic[%s] cover_tag[%u] width_heigth_ratio[%f]"
                       " right_margin_ratio[%f] start_clip_ratio[%f] end_clip_ratio[%f]"
                       " req_xbox_success",
                        adv->com_idea_id, adv->poster_ext_url.c_str(), adv->poster_ext_csid,
                        adv->bottom_pic.c_str(), adv->cover_tag, adv->width_heigth_ratio,
                        adv->right_margin_ratio, adv->start_clip_ratio, adv->end_clip_ratio);
            }
        }
    }
    return 0;
}

int VideoIdeaidQuantMmdictParllelRequest::set_data(im::remix::QueryContext* ctx,
        adv_list_t* adv_list, const PluginParams* params) {
    if (ctx == NULL || adv_list == NULL || params == NULL) {
        CFATAL_LOG("video_quant set_data ctx or adv_list or params is null");
        return -1;
    }
    _q_ctx = ctx;
    _params = params;
    _adv_list = adv_list;
    _24h_eplay_nums = 0;
    _30days_eplay_num = 0;
    _succ_add_key_index = 0;
    return 0;
}

int VideoIdeaidQuantMmdictParllelRequest::fill_request(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("last 30 days eplay handler is null");
        return -1;
    }
    ThreadData& td = TD(_q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    const uint32_t videoq_mmdict_max_adnums = PD()->global_params_conf->videoq_mmdict_max_adnums();
    _24h_eplay_nums = std::min(videoq_mmdict_max_adnums, (uint32_t)td._videoq_eplay_advs.size());
    CDEBUG_LOG("td _videoq_eplay_advs size is  [%lu].", (uint32_t)td._videoq_eplay_advs.size());
    for (uint32_t i = 0; i < _24h_eplay_nums; ++i) {
        uint64_t ideaid = td._videoq_eplay_advs[i].ideaid;
        if (handler->add_key("%lu", ideaid) >= 0) {
            // 因为 24h 有效播放是 ideaid，为了复用现有的，这里使用ideaid。
            _total_com_idea_id_lists.emplace_back(ideaid);
            _status.emplace_back(0);
            CDEBUG_LOG("add 24h_eplay xbox key from _videoq_eplay_advs. ideaid [%lu]", ideaid);
        } else {
            _status.emplace_back(1);
            CWARNING_LOG("videoq mmdict add eplay_ads xbox key [%lu] failed", ideaid);
        }
    }

    _30days_eplay_num = td.eplay_30days_ideaid.size();
    CDEBUG_LOG("_30days_eplay_num is [%u].", _30days_eplay_num);
    // 这里的最大长度已经在xboxcenter模块接收返回的时候截断了。
    for (int i = 0; i < _30days_eplay_num; i++) {
        uint64_t tmp_com_idea_id = td.eplay_30days_ideaid[i];
        if (handler->add_key("%lu", tmp_com_idea_id) >= 0) {
            _total_com_idea_id_lists.emplace_back(tmp_com_idea_id);
            _status.emplace_back(0);
            CDEBUG_LOG("add VideoIdeaidQuantMmdictParllelRequest xbox key from profile. ideaid [%lu]", tmp_com_idea_id);
        } else {
            _status.emplace_back(1);
            CWARNING_LOG("Fail to add video_quant fill request xbox key from profile. ideaid [%lu]", tmp_com_idea_id);
        }
    }

    for (iterator iter = _adv_list->begin(); iter != _adv_list->end(); ++iter) {
        advt_data_t* adv = *iter;
        if (handler->add_key("%lu", adv->com_idea_id) >= 0) {
            _total_com_idea_id_lists.emplace_back(adv->com_idea_id);
            _status.emplace_back(0);
            CDEBUG_LOG("add VideoIdeaidQuantMmdictParllelRequest xbox key from adv_list. com_idea_id [%lu]", adv->com_idea_id);
        } else {
            _status.emplace_back(1);
            CWARNING_LOG("Fail to add video_quant fill request xbox key from adv_list. com_idea_id [%lu]", adv->com_idea_id);
        }
    }
    CDEBUG_LOG("finally fill request all ideaid num is [%u]", _total_com_idea_id_lists.size());
    return handler->key_count();
}

int VideoIdeaidQuantMmdictParllelRequest::quantid_sort_trunc(std::vector<std::string> &input_vec, uint32_t trunc_num){
    if (input_vec.size() == 0) {
        return 0;
    }
    CDEBUG_LOG("in quantid_sort_trunc.");
    if (g_switches_on(enable_quant_sort)) {
        std::sort(input_vec.begin(), input_vec.end(), std::less<std::string>());
        input_vec.erase(std::unique(input_vec.begin(), input_vec.end()), input_vec.end());
    }
    if (input_vec.size() > trunc_num) {
        input_vec.erase(input_vec.begin() + trunc_num, input_vec.end());
    }
    return 0;
}

size_t VideoIdeaidQuantMmdictParllelRequest::mmdictid_sort_map_trunc_assign(bsl::string &mmdictid, bsl::string &wcnt_mmdictid,
        const std::unordered_map<std::string, uint32_t> &input_map,
        uint32_t trunc_num){
    if (g_switches_on(enable_quant_sort)) {
        std::vector<std::pair<std::string, uint32_t> > sorted_vec;
        for (auto iter = input_map.begin(); iter != input_map.end(); iter++) {
            sorted_vec.emplace_back(std::pair<std::string, uint32_t>(iter->first.c_str(), iter->second));
        }
        std::sort(sorted_vec.begin(), sorted_vec.end(),
            [=](std::pair<std::string, uint32_t>& a, std::pair<std::string, uint32_t>& b) 
            { if (a.second == b.second) {return a.first < b.first;} else {return a.second < b.second;} });
        
        if (sorted_vec.size() > trunc_num) {
            sorted_vec.erase(sorted_vec.begin() + trunc_num, sorted_vec.end());
        }

        for (auto iter = sorted_vec.begin(); iter != sorted_vec.end(); iter++) {
            if (mmdictid.empty()) {
                mmdictid.appendf("%s", (*iter).first.c_str());
            } else {
                mmdictid.appendf(",%s", (*iter).first.c_str());
            }
            
            if (wcnt_mmdictid.empty()) {
                wcnt_mmdictid.appendf("%s-%u", (*iter).first.c_str(), (*iter).second);
            } else {
                wcnt_mmdictid.appendf(",%s-%u",(*iter).first.c_str(), (*iter).second);
            }
        }
        return sorted_vec.size();
    } else {
        size_t length = 0;
        for (auto iter = input_map.begin(); iter != input_map.end(); iter++) {
            if (mmdictid.empty()) {
                mmdictid.appendf("%s", iter->first.c_str());
            } else {
                mmdictid.appendf(",%s", iter->first.c_str());
            }
            
            if (wcnt_mmdictid.empty()) {
                wcnt_mmdictid.appendf("%s-%u", iter->first.c_str(), iter->second);
            } else {
                wcnt_mmdictid.appendf(",%s-%u",iter->first.c_str(), iter->second);
            }
            ++ length;
            if (length >= trunc_num) {
                break;
            }
        }
        return length;
    }
    
}

int VideoIdeaidQuantMmdictParllelRequest::fill_24h_eplay_quantid(xbox::XboxHandle* handler, xbox::RawResultSet &result) {
    ThreadData& td = TD(_q_ctx);
    const uint32_t videoq_max_quantid_num = PD()->global_params_conf->videoq_max_quantid_num();

    strategyxbox::VideoIdeaidQuantMmdict ideaid_quant_mmdict;
    std::string str_ernie_quant_id;
    uint64_t all_requested_ideaid_num = _total_com_idea_id_lists.size();
    std::vector<std::string> vec_rec24h_quant_cluster_list;
    std::vector<std::vector<std::string>> vec_category_cluster = {{}, {}, {}, {}, {}};
    std::vector<std::string> splited_segment;
    std::string str_cluster;
    std::string quant_category;

    size_t request_idx = 0;
    for (; request_idx < _24h_eplay_nums && request_idx < _status.size(); request_idx++) {
        if (_status[request_idx] == 0 && _succ_add_key_index < all_requested_ideaid_num) {
            xbox::xbox_result_status_t status = strategyxbox::VideoIdeaidQuantMmdict::extract(
                result, _succ_add_key_index, &ideaid_quant_mmdict);
            if (status == xbox::XBOX_RESULT_OK) {
                quant_category = ideaid_quant_mmdict.quant_category();
                str_ernie_quant_id = ideaid_quant_mmdict.recent24h_quantid();
                CDEBUG_LOG("video_quant parse_response result, ideaid [%u], str_ernie_quant_id [%s]", 
                    _total_com_idea_id_lists[_succ_add_key_index], str_ernie_quant_id.c_str());
                
                // 按照不同粒度的量化结果分别放到一起。
                splited_segment.clear();
                string_split(splited_segment, str_ernie_quant_id.c_str(), ',', false);
                
                if (splited_segment.size() == _expect_cluster_split_num) {
                    // 存储category
                    vec_category_cluster[0].emplace_back(quant_category);
                    for (int k = 0; k < splited_segment.size(); k++) {
                        vec_category_cluster[k + 1].emplace_back(splited_segment[k]);
                        // 所有广告的cluster数据放到一起。
                        vec_rec24h_quant_cluster_list.emplace_back(splited_segment[k]);
                    }
                } else {
                    CWARNING_LOG("split str_ernie_quant_id result failed, expect length is 5, actually is [%lu]", 
                        splited_segment.size());
                }
            } else {
                CDEBUG_LOG("strategyxbox VideoIdeaidQuantMmdict extract failed.");
            }
            ++ _succ_add_key_index;
        }
    }

    // 24h cluster list的拼接
    quantid_sort_trunc(vec_rec24h_quant_cluster_list, videoq_max_quantid_num);
    td.rec24h_quant_cluster_list = boost::join(vec_rec24h_quant_cluster_list, ",");

    CDEBUG_LOG("in parse_response, vec_rec24h_quant_cluster_list.size is [%lu]",  vec_rec24h_quant_cluster_list.size());
    CDEBUG_LOG("td rec24h_quant_cluster_list is [%s]", td.rec24h_quant_cluster_list.c_str());
    
    // 24h category cluster1,2,3,4的拼接
    std::vector<std::string> concat_str_vec;
    // 有内容了，再进行填充，如果返回值是空的，就不走填充逻辑。
    if (vec_category_cluster[0].size() > 0) {
        for (size_t k = 0; k < vec_category_cluster.size(); k++) {
            splited_segment.clear();
            splited_segment.assign(vec_category_cluster[k].begin(), vec_category_cluster[k].end());
            quantid_sort_trunc(splited_segment, videoq_max_quantid_num);
            concat_str_vec.emplace_back(boost::join(splited_segment, ","));
        }
        CDEBUG_LOG("in parse_response,vec_category_cluster.size is [%u], concat_str_vec.size() is [%u]", 
                    vec_category_cluster.size(), concat_str_vec.size());
        if (concat_str_vec.size() == _category_cluster_num) {
            td.rec24h_quant_category.assign(concat_str_vec[0]);
            td.rec24h_quant_cluster1.assign(concat_str_vec[1]);
            td.rec24h_quant_cluster2.assign(concat_str_vec[2]);
            td.rec24h_quant_cluster3.assign(concat_str_vec[3]);
            td.rec24h_quant_cluster4.assign(concat_str_vec[4]);
            CDEBUG_LOG("rec24h_quant id result, rec24h_quant_category [%s], rec24h_quant_cluster1 [%s], "
                        "rec24h_quant_cluster2 [%s], rec24h_quant_cluster3 [%s], rec24h_quant_cluster4 [%s]", 
                        td.rec24h_quant_category.c_str(), td.rec24h_quant_cluster1.c_str(), td.rec24h_quant_cluster2.c_str(),
                        td.rec24h_quant_cluster3.c_str(), td.rec24h_quant_cluster4.c_str());
        } else {
            CDEBUG_LOG("rec24h_quant id result is null");
        }
    }
    
    return 0;
}

int VideoIdeaidQuantMmdictParllelRequest::fill_30days_eplay_mmdictid(xbox::XboxHandle* handler, xbox::RawResultSet &result) {
    ThreadData& td = TD(_q_ctx);
    const uint32_t videoq_max_quantid_num = PD()->global_params_conf->videoq_max_quantid_num();
    
    strategyxbox::VideoIdeaidQuantMmdict ideaid_quant_mmdict;
    uint32_t all_requested_ideaid_num = _total_com_idea_id_lists.size();
    std::vector<std::string> splited_segment;
    double segment_size = 0.0;
    std::string str_title_mmdict;
    std::string str_url_mmdict;
    std::string str_cluster;
    std::string title_category;
    std::string url_category;

    std::unordered_map<std::string, uint32_t> eplay_30d_title_coa_mmdict_map;
    std::unordered_map<std::string, uint32_t> eplay_30d_title_fine_mmdict_map;

    std::unordered_map<std::string, uint32_t> eplay_30d_url_coa_mmdict_map;
    std::unordered_map<std::string, uint32_t> eplay_30d_url_fine_mmdict_map;

    uint32_t request_idx = _24h_eplay_nums;
    uint32_t sum_24h_and_30days_num = _24h_eplay_nums + _30days_eplay_num;
    for (; request_idx < sum_24h_and_30days_num && request_idx < _status.size(); request_idx++) {
        if (_status[request_idx] == 0 && _succ_add_key_index < all_requested_ideaid_num) {
            xbox::xbox_result_status_t status = strategyxbox::VideoIdeaidQuantMmdict::extract(
                        result, _succ_add_key_index, &ideaid_quant_mmdict);
            if (status == xbox::XBOX_RESULT_OK) {
                title_category = ideaid_quant_mmdict.title_category();
                str_title_mmdict = ideaid_quant_mmdict.recent30d_title_mmdict();
                url_category = ideaid_quant_mmdict.url_category();
                str_url_mmdict = ideaid_quant_mmdict.recent30d_url_mmdict();
                CDEBUG_LOG("video_quant parse_response result, ideaid [%lu], "
                        "str_title_mmdict [%s], str_url_mmdict [%s]", 
                        _total_com_idea_id_lists[_succ_add_key_index], str_title_mmdict.c_str(), str_url_mmdict.c_str());
                
                // title coa 粒度统计个数
                ++ eplay_30d_title_coa_mmdict_map[title_category];
                // 按照不同粒度的量化结果分别放到一起。
                splited_segment.clear();
                string_split(splited_segment, str_title_mmdict.c_str(), ',', false);
                if (splited_segment.size() == _expect_cluster_split_num) {
                    // title fine 细粒度统计个数
                    for (int i = 0; i < splited_segment.size(); i++) {
                        ++ eplay_30d_title_fine_mmdict_map[splited_segment[i]];
                    }
                } else {
                    CWARNING_LOG("split str_title_mmdict result, expect length is 4, actually is [%lu]", 
                        splited_segment.size());
                }

                 // url coa 粒度统计个数 
                ++ eplay_30d_url_coa_mmdict_map[url_category];
                splited_segment.clear();
                string_split(splited_segment, str_url_mmdict.c_str(), ',', false);
                if (splited_segment.size() == _expect_cluster_split_num) {
                    // url fine 细粒度统计个数
                    for (int i = 0; i < splited_segment.size(); i++) {
                        ++ eplay_30d_url_fine_mmdict_map[splited_segment[i]];
                    }
                } else {
                    CWARNING_LOG("split str_url_mmdict result, expect length is 4, actually is [%lu]", 
                        splited_segment.size());
                }
            }
            ++ _succ_add_key_index;
        } else {
            CDEBUG_LOG("parse 30days mmdictid failed, _status is [%d]", _status[request_idx]);
        }
    }

    size_t stat_length = 0;
    // 处理 title 粗粒度的mmdictid
    stat_length = mmdictid_sort_map_trunc_assign(td.eplay_30d_title_coa_mmdict, td.eplay_30d_title_coa_wcnt_mmdict, 
    eplay_30d_title_coa_mmdict_map, videoq_max_quantid_num);
    
    CDEBUG_LOG("td eplay_30d_title_coa_mmdict is [%s]", td.eplay_30d_title_coa_mmdict.c_str());
    CDEBUG_LOG("td eplay_30d_title_coa_wcnt_mmdict is [%s]", td.eplay_30d_title_coa_wcnt_mmdict.c_str());
    ubmonitor::monitor_record_general_value(_q_ctx, stat_length * 1.0, "e30days_title_coa_wt_mmdict_len", "quant_mmdict_len");


    // 处理 title 细粒度的mmdictid 
    stat_length = mmdictid_sort_map_trunc_assign(td.eplay_30d_title_fine_mmdict, td.eplay_30d_title_fine_wcnt_mmdict, 
        eplay_30d_title_fine_mmdict_map, videoq_max_quantid_num);
    CDEBUG_LOG("td eplay_30d_title_fine_mmdict is [%s]", td.eplay_30d_title_fine_mmdict.c_str());
    CDEBUG_LOG("td eplay_30d_title_fine_wcnt_mmdict is [%s]", td.eplay_30d_title_fine_wcnt_mmdict.c_str());
    ubmonitor::monitor_record_general_value(_q_ctx, stat_length * 1.0, "e30days_title_fine_wt_mmdict_len", "quant_mmdict_len");

    // 处理 url 粗粒度的mmdictid
    stat_length = mmdictid_sort_map_trunc_assign(td.eplay_30d_url_coa_mmdict, td.eplay_30d_url_coa_wcnt_mmdict, 
        eplay_30d_url_coa_mmdict_map, videoq_max_quantid_num);
    CDEBUG_LOG("td eplay_30d_url_coa_mmdict is [%s]", td.eplay_30d_url_coa_mmdict.c_str());
    CDEBUG_LOG("td eplay_30d_url_coa_wcnt_mmdict is [%s]", td.eplay_30d_url_coa_wcnt_mmdict.c_str());
    ubmonitor::monitor_record_general_value(_q_ctx, stat_length * 1.0, "e30days_url_coa_wt_mmdict_len", "quant_mmdict_len");


    // 处理 url 细粒度的mmdictid
    stat_length = mmdictid_sort_map_trunc_assign(td.eplay_30d_url_fine_mmdict, td.eplay_30d_url_fine_wcnt_mmdict, 
        eplay_30d_url_fine_mmdict_map, videoq_max_quantid_num);
    CDEBUG_LOG("td eplay_30d_url_fine_mmdict is [%s]", td.eplay_30d_url_fine_mmdict.c_str());
    CDEBUG_LOG("td eplay_30d_url_fine_wcnt_mmdict is [%s]", td.eplay_30d_url_fine_wcnt_mmdict.c_str());
    ubmonitor::monitor_record_general_value(_q_ctx, stat_length * 1.0, "e30days_url_fine_wt_mmdict_len", "quant_mmdict_len");

    return 0;
}


int VideoIdeaidQuantMmdictParllelRequest::fill_adv_list_quantid(xbox::XboxHandle* handler, xbox::RawResultSet &result) {
    
    strategyxbox::VideoIdeaidQuantMmdict ideaid_quant_mmdict;
    std::string str_ernie_quant_id;

    // 对于adv_list 解析 current title得到的量化id list
    size_t request_idx = _24h_eplay_nums + _30days_eplay_num;
    CDEBUG_LOG("request_idx is [%u], _status size is [%u]", request_idx, _status.size());
    std::vector<std::string> sub_cluster;
    ThreadData& td = TD(_q_ctx);
    std::string title_url;
    // title_url字符串最长为9
    const int max_title_url_size = 9;
    title_url.reserve(max_title_url_size);
    for (iterator iter = _adv_list->begin(); iter != _adv_list->end(); ++iter) {
        advt_data_t* adv = *iter;
        if (adv == NULL) {
            CFATAL_LOG("video_quant parse_response adv_list iterator is null");
            return -1;
        }
        if (request_idx < _status.size() && _status[request_idx] == 0 && _succ_add_key_index < _total_com_idea_id_lists.size()) {
            xbox::xbox_result_status_t status = strategyxbox::VideoIdeaidQuantMmdict::extract(
                        result, _succ_add_key_index, &ideaid_quant_mmdict);
            if (status == xbox::XBOX_RESULT_OK) {

                str_ernie_quant_id = ideaid_quant_mmdict.recent24h_quantid();

                if (adv->com_idea_id == _total_com_idea_id_lists[_succ_add_key_index]) {
                    CDEBUG_LOG("VideoIdeaidQuantMmdictParllelRequest adv_list result, adv com_idea_id [%lu], request com_idea_id "
                        "[%lu] title_quant_cluster_list [%s]", adv->com_idea_id, 
                        _total_com_idea_id_lists[_succ_add_key_index], adv->title_quant_cluster_list.c_str());
                    
                    adv->title_quant_cluster_list = str_ernie_quant_id;
                    
                    CDEBUG_LOG("video_quant parse_response adv_list result, com_idea_id [%lu], title_quant_cluster_list [%s]", 
                        _total_com_idea_id_lists[_succ_add_key_index], adv->title_quant_cluster_list.c_str());
                    if (g_switches_on(mmdict_cluster)) {
                        adv->title_mmdict_cluster = ideaid_quant_mmdict.recent30d_title_mmdict();
                        adv->url_mmdict_cluster = ideaid_quant_mmdict.recent30d_url_mmdict();
                        CDEBUG_LOG("video_quant parse_response adv_list result, com_idea_id [%lu], title_mmdict_cluster [%s], url_mmdict_cluster [%s]",
                            adv->com_idea_id, adv->title_mmdict_cluster.c_str(), adv->url_mmdict_cluster.c_str());
                        if (g_switches_on(enable_video_mmdict_profile) && td.is_need_video_mmdict_profile) {
                            // mmdict固定有4个聚类子中心
                            const int mmdict_size = 4;
                            std::unordered_map<std::string, std::string>::iterator it;
                            string_split(sub_cluster, adv->title_mmdict_cluster.c_str(), ',', false);
                            if (sub_cluster.size() == mmdict_size) {
                                it = td.video_mmdict_profile.title_mmdict_first_cluster_map.find(sub_cluster[0]);
                                if (it != td.video_mmdict_profile.title_mmdict_first_cluster_map.end()) {
                                    adv->title_mmdict_first_cluster_stat = it->second;
                                }
                                it = td.video_mmdict_profile.title_mmdict_second_cluster_map.find(sub_cluster[1]);
                                if (it != td.video_mmdict_profile.title_mmdict_second_cluster_map.end()) {
                                    adv->title_mmdict_second_cluster_stat = it->second;
                                }
                                it = td.video_mmdict_profile.title_mmdict_third_cluster_map.find(sub_cluster[2]);
                                if (it != td.video_mmdict_profile.title_mmdict_third_cluster_map.end()) {
                                    adv->title_mmdict_third_cluster_stat = it->second;
                                }
                                it = td.video_mmdict_profile.title_mmdict_fourth_cluster_map.find(sub_cluster[3]);
                                if (it != td.video_mmdict_profile.title_mmdict_fourth_cluster_map.end()) {
                                    adv->title_mmdict_fourth_cluster_stat = it->second;
                                }
                            }
                            sub_cluster.clear();
                            it = td.video_mmdict_profile.title_mmdict_cluster_map.find(ideaid_quant_mmdict.title_category());
                            if (it != td.video_mmdict_profile.title_mmdict_cluster_map.end()) {
                                adv->title_mmdict_cluster_stat = it->second;
                            }
                            string_split(sub_cluster, adv->url_mmdict_cluster.c_str(), ',', false);
                            if (sub_cluster.size() == mmdict_size) {
                                it = td.video_mmdict_profile.url_mmdict_first_cluster_map.find(sub_cluster[0]);
                                if (it != td.video_mmdict_profile.url_mmdict_first_cluster_map.end()) {
                                    adv->url_mmdict_first_cluster_stat = it->second;
                                }
                                it = td.video_mmdict_profile.url_mmdict_second_cluster_map.find(sub_cluster[1]);
                                if (it != td.video_mmdict_profile.url_mmdict_second_cluster_map.end()) {
                                    adv->url_mmdict_second_cluster_stat = it->second;
                                }
                                it = td.video_mmdict_profile.url_mmdict_third_cluster_map.find(sub_cluster[2]);
                                if (it != td.video_mmdict_profile.url_mmdict_third_cluster_map.end()) {
                                    adv->url_mmdict_third_cluster_stat = it->second;
                                }
                                it = td.video_mmdict_profile.url_mmdict_fourth_cluster_map.find(sub_cluster[3]);
                                if (it != td.video_mmdict_profile.url_mmdict_fourth_cluster_map.end()) {
                                    adv->url_mmdict_fourth_cluster_stat = it->second;
                                }
                            }
                            sub_cluster.clear();
                            it = td.video_mmdict_profile.url_mmdict_cluster_map.find(ideaid_quant_mmdict.url_category());
                            if (it != td.video_mmdict_profile.url_mmdict_cluster_map.end()) {
                                adv->url_mmdict_cluster_stat = it->second;
                            }
                            title_url.append(ideaid_quant_mmdict.title_category());
                            title_url.append("_");
                            title_url.append(ideaid_quant_mmdict.url_category());
                            it = td.video_mmdict_profile.title_url_mmdict_cluster_map.find(title_url);
                            if (it != td.video_mmdict_profile.title_url_mmdict_cluster_map.end()) {
                                adv->title_url_mmdict_cluster_stat = it->second;
                            }
                            title_url.clear();
                            CDEBUG_LOG("title: main [%s], first [%s], second [%s], third [%s], fourth [%s]. url: main [%s], first [%s], second [%s], third [%s], fourth [%s]. comb [%s]",
                                adv->title_mmdict_cluster_stat.c_str(), adv->title_mmdict_first_cluster_stat.c_str(), adv->title_mmdict_second_cluster_stat.c_str(), 
                                adv->title_mmdict_third_cluster_stat.c_str(), adv->title_mmdict_fourth_cluster_stat.c_str(),
                                adv->url_mmdict_cluster_stat.c_str(), adv->url_mmdict_first_cluster_stat.c_str(), adv->url_mmdict_second_cluster_stat.c_str(), 
                                adv->url_mmdict_third_cluster_stat.c_str(), adv->url_mmdict_cluster_stat.c_str(), adv->title_url_mmdict_cluster_stat.c_str());
                        }
                    }
                } else {
                    CWARNING_LOG("video_quant parse_response, The returned result is not aligned with adv_list");
                    CDEBUG_LOG("in parse_response, adv->com_idea_id is [%lu],  _total_com_idea_id_lists[_succ_add_key_index] is [%lu]", 
                        adv->com_idea_id, _total_com_idea_id_lists[_succ_add_key_index]);
                }
            }
            ++ _succ_add_key_index;
        }
        ++ request_idx;
    }
    return 0;

}

int VideoIdeaidQuantMmdictParllelRequest::parse_response(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("video_quant parse_response handler is null");
        return -1;
    }
    xbox::RawResultSet result;
    CHECK_STAT((handler->get_result(&result) >= 0), -1, "xbox seek failed");
    int ret = 0;
    _succ_add_key_index = 0;

    ret = fill_24h_eplay_quantid(handler, result);
    if (ret != 0){
        CDEBUG_LOG("video_quant parse_response, fill_24h_eplay_quantid func failed");
    }

    ret = fill_30days_eplay_mmdictid(handler, result);
    if (ret != 0){
        CDEBUG_LOG("video_quant parse_response, fill_30days_eplay_mmdictid func failed");
    }

    ret = fill_adv_list_quantid(handler, result);
    if (ret != 0){
        CDEBUG_LOG("video_quant parse_response, fill_adv_list_quantid func failed");
    }
    
    return 0;
}

// CuidSequentialEventParllelRequest
int CuidSequentialEventParllelRequest::set_data(im::remix::QueryContext* ctx,
        adv_list_t* adv_list, const PluginParams* params) {
    if (ctx == NULL || adv_list == NULL || params == NULL) {
        CFATAL_LOG("ctx or adv_list or params is null");
        return -1;
    }
    _q_ctx = ctx;
    _params = params;
    _adv_list = adv_list;
    return 0;
}

int CuidSequentialEventParllelRequest::fill_request(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("sequential event handler is null");
        return -1;
    }
    ThreadData& td = TD(_q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    string cuid = aspreq_data.mob_cuid;
    
    for (iterator iter = _adv_list->begin(); iter != _adv_list->end(); ++iter) {
        advt_data_t* adv = *iter;
        if (handler->add_key("%s_%s", cuid.c_str(), adv->subject.c_str()) >= 0 ) {
            _status.emplace_back(0);
            CDEBUG_LOG("sequential event add xbox key. cuid [%s], subject [%s]", 
                cuid.c_str(), adv->subject.c_str());
        } else {
            _status.emplace_back(1);
            CWARNING_LOG("Fail to sequential event add xbox key. cuid [%s], subject [%s]", 
                cuid.c_str(), adv->subject.c_str());
        }
        if (g_switches_on(enable_cuid_sequential_event_entity)) {
            if (adv->entity_item_list.size() > 0) {
                uint64_t entity_sign = adv->entity_item_list[0].entity_sign;
                if (handler->add_key("%s_entity_%lu", cuid.c_str(), entity_sign) >= 0 ) {
                    _status_entity.emplace_back(0);
                    CDEBUG_LOG("sequential event add xbox key. cuid [%s], entity_sign [%lu]", 
                        cuid.c_str(), entity_sign);
                } else {
                    _status_entity.emplace_back(1);
                    CWARNING_LOG("Fail to sequential event add xbox key. cuid [%s], entity_sign [%lu]", 
                        cuid.c_str(), entity_sign);
                }
            } else {
                CDEBUG_LOG("ideaid [%lu] is without entity, skip request", adv->idea_id);
                _status_entity.emplace_back(2);
            }
        }
        if (g_switches_on(enable_cuid_sequential_event_brand)) {
            const char* brand = adv->brand.c_str();
            uint32_t brand_sign_tmp[2];
            creat_sign_fs64((char*)brand, strlen(brand), &brand_sign_tmp[0], &brand_sign_tmp[1]);
            uint64_t brand_sign = ((uint64_t)(brand_sign_tmp[0]) << 32) | brand_sign_tmp[1];
            if (handler->add_key("%s_brand_%lu", cuid.c_str(), brand_sign) >= 0) {
                _status_brand.emplace_back(0);
                CDEBUG_LOG("sequential event add xbox key. cuid [%s], brand_sign [%lu]", 
                    cuid.c_str(), brand_sign);
            } else {
                _status_brand.emplace_back(1);
                CWARNING_LOG("Fail to sequential event add xbox key. cuid [%s], brand_sign [%lu]", 
                    cuid.c_str(), brand_sign);
            }
        }
    }

    return handler->key_count();
}

int CuidSequentialEventParllelRequest::parse_response(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("sequential event handler is null");
        return -1;
    }
    xbox::RawResultSet result;
    CHECK_STAT((handler->get_result(&result) >= 0), -1, "xbox seek failed");

    size_t result_num = 0;
    size_t request_idx = 0;
    size_t result_num_entity = 0;
    size_t request_idx_entity = 0;
    size_t result_num_brand = 0;
    size_t request_idx_brand = 0;
    size_t cur_idx = 0;

    strategyxbox::CuidSequentialEvent cuid_sequential_event;
    for (iterator iter = _adv_list->begin(); iter != _adv_list->end(); ++iter) {
        advt_data_t* adv = *iter;
        if (adv == NULL) {
            CFATAL_LOG("adv_list iterator is null");
            return -1;
        }
        if (request_idx < _status.size() && _status[request_idx] == 0) {
            xbox::xbox_result_status_t status = strategyxbox::CuidSequentialEvent::extract(
                        result, cur_idx, &cuid_sequential_event);
            if (status == xbox::XBOX_RESULT_OK) {
                adv->show_sequence = cuid_sequential_event.show_list();
                adv->click_sequence = cuid_sequential_event.click_list();
                adv->conv_sequence = cuid_sequential_event.conv_list();
                CDEBUG_LOG("sequential event result, ideaid [%lu], show_sequence [%u], click_sequence [%u], conv_sequence [%u]", 
                    adv->idea_id, adv->show_sequence, adv->click_sequence, adv->conv_sequence);
                ++ result_num;
            }
            ++cur_idx;
        }
        ++ request_idx;
        if (g_switches_on(enable_cuid_sequential_event_entity)) {
            if (request_idx_entity < _status_entity.size() && _status_entity[request_idx_entity] == 0) {
                xbox::xbox_result_status_t status = strategyxbox::CuidSequentialEvent::extract(
                            result, cur_idx, &cuid_sequential_event);
                if (status == xbox::XBOX_RESULT_OK) {
                    adv->entity_eshow_sequence = cuid_sequential_event.show_list();
                    adv->entity_click_sequence = cuid_sequential_event.click_list();
                    adv->entity_conv_sequence = cuid_sequential_event.conv_list();
                    CDEBUG_LOG("sequential event result, ideaid [%lu], entity_eshow_sequence [%u], entity_click_sequence [%u], entity_conv_sequence [%u]", 
                        adv->idea_id, adv->entity_eshow_sequence, adv->entity_click_sequence, adv->entity_conv_sequence);
                    ++ result_num_entity;
                }
                ++cur_idx;
            }
            ++ request_idx_entity;
        }
        if (g_switches_on(enable_cuid_sequential_event_brand)) {
            if (request_idx_brand < _status_brand.size() && _status_brand[request_idx_brand] == 0) {
                xbox::xbox_result_status_t status = strategyxbox::CuidSequentialEvent::extract(
                            result, cur_idx, &cuid_sequential_event);
                if (status == xbox::XBOX_RESULT_OK) {
                    adv->brand_eshow_sequence = cuid_sequential_event.show_list();
                    adv->brand_click_sequence = cuid_sequential_event.click_list();
                    adv->brand_conv_sequence = cuid_sequential_event.conv_list();
                    CDEBUG_LOG("sequential event result, ideaid [%lu], brand_eshow_sequence [%u], brand_click_sequence [%u], brand_conv_sequence [%u]", 
                        adv->idea_id, adv->brand_eshow_sequence, adv->brand_click_sequence, adv->brand_conv_sequence);
                    ++ result_num_brand;
                }
                ++cur_idx;
            }
            ++ request_idx_brand;
        }
    }
    CDEBUG_LOG("add cuid_sequential_event__subject_len monitor: [%u]", result_num);
    ubmonitor::monitor_record_general_value(_q_ctx, result_num * 1.0, "subject_len", "cuid_sequential_event");
    if (g_switches_on(enable_cuid_sequential_event_entity)) {
        CDEBUG_LOG("add cuid_sequential_event__entity_len monitor: [%u]", result_num_entity);
        ubmonitor::monitor_record_general_value(_q_ctx, result_num_entity * 1.0, "entity_len", "cuid_sequential_event");
    }
    if (g_switches_on(enable_cuid_sequential_event_brand)) {
        CDEBUG_LOG("add cuid_sequential_event__brand_len monitor: [%lu]", result_num_brand);
        ubmonitor::monitor_record_general_value(_q_ctx, result_num_brand * 1.0, "brand_len", "cuid_sequential_event");
    }

    return 0;
}

// AdDevIdMatchedTermParllelRequest
int AdDevIdMatchedTermParllelRequest::set_data(im::remix::QueryContext* ctx,
        adv_list_t* adv_list, const PluginParams* params) {
    if (ctx == NULL || adv_list == NULL || params == NULL) {
        CFATAL_LOG("ctx or adv_list or params is null");
        return -1;
    }
    _q_ctx = ctx;
    _params = params;
    _adv_list = adv_list;
    return 0;
}

int AdDevIdMatchedTermParllelRequest::fill_request(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("ad devid matched term handler is null");
        return -1;
    }
    ThreadData& td = TD(_q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    
    for (iterator iter = _adv_list->begin(); iter != _adv_list->end(); ++iter) {
        advt_data_t* adv = *iter;
        if (aspreq_data.idfa[0] != '\0') {
            char idfa_md5[NORMAL_BUFFER_LEN];
            MDString(idfa_md5, aspreq_data.idfa);
            if (handler->add_key("%s__%s", adv->title.c_str(), idfa_md5) >= 0 ) {
                _status.emplace_back(0);
                CDEBUG_LOG("ad devid matched term add xbox key. title [%s], idfa [%s], idfa_md5 [%s]", 
                    adv->title.c_str(), aspreq_data.idfa, idfa_md5);
            } else {
                _status.emplace_back(1);
                CWARNING_LOG("Fail to ad devid matched term add xbox key. title [%s], idfa [%s], idfa_md5 [%s]", 
                    adv->title.c_str(), aspreq_data.idfa, idfa_md5);
            }
        } else if (aspreq_data.imei_md5[0] != '\0') {
            if (handler->add_key("%s__%s", adv->title.c_str(), aspreq_data.imei_md5) >= 0 ) {
                _status.emplace_back(0);
                CDEBUG_LOG("ad devid matched term add xbox key. title [%s], imei_md5 [%s]", 
                    adv->title.c_str(), aspreq_data.imei_md5);
            } else {
                _status.emplace_back(1);
                CWARNING_LOG("Fail to ad devid matched term add xbox key. title [%s], imei_md5 [%s]", 
                    adv->title.c_str(), aspreq_data.imei_md5);
            }
        } else if (aspreq_data.mob_ecrypted_cuid[0] != '\0') {
            if (handler->add_key("%s__%s", adv->title.c_str(), aspreq_data.mob_ecrypted_cuid) >= 0 ) {
                _status.emplace_back(0);
                CDEBUG_LOG("ad devid matched term add xbox key. title [%s], mob_ecrypted_cuid [%s]", 
                    adv->title.c_str(), aspreq_data.mob_ecrypted_cuid);
            } else {
                _status.emplace_back(1);
                CWARNING_LOG("Fail to ad devid matched term add xbox key. title [%s], mob_ecrypted_cuid [%s]", 
                    adv->title.c_str(), aspreq_data.mob_ecrypted_cuid);
            }
        }
    }
    return handler->key_count();
}

int AdDevIdMatchedTermParllelRequest::parse_response(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("ad devid matched term handler is null");
        return -1;
    }
    xbox::RawResultSet result;
    CHECK_STAT((handler->get_result(&result) >= 0), -1, "xbox seek failed");

    size_t result_num = 0;
    size_t request_idx = 0;
    size_t cur_idx = 0;

    strategyxbox::AdDevIdMatchedTerm ad_devid_matched_term;
    for (iterator iter = _adv_list->begin(); iter != _adv_list->end(); ++iter) {
        advt_data_t* adv = *iter;
        if (adv == NULL) {
            CFATAL_LOG("adv_list iterator is null");
            return -1;
        }
        if (request_idx < _status.size() && _status[request_idx] == 0) {
            xbox::xbox_result_status_t status = strategyxbox::AdDevIdMatchedTerm::extract(
                        result, cur_idx, &ad_devid_matched_term);
            if (status == xbox::XBOX_RESULT_OK) {
                adv->matched_term_2day_bes = ad_devid_matched_term.matched_term_2day_bes();
                adv->matched_term_7day_bes = ad_devid_matched_term.matched_term_7day_bes();
                adv->matched_term_14day_bes = ad_devid_matched_term.matched_term_14day_bes();
                adv->matched_term_30day_bes = ad_devid_matched_term.matched_term_30day_bes();
                adv->matched_term_2day_mtj = ad_devid_matched_term.matched_term_2day_mtj();
                adv->matched_term_7day_mtj = ad_devid_matched_term.matched_term_7day_mtj();
                adv->matched_term_14day_mtj = ad_devid_matched_term.matched_term_14day_mtj();
                adv->matched_term_30day_mtj = ad_devid_matched_term.matched_term_30day_mtj();
                CDEBUG_LOG("ad devid matched term result, title [%s], matched_term_2day_bes [%s], matched_term_7day_bes [%s], "
                        "matched_term_14day_bes [%s], matched_term_30day_bes [%s], matched_term_2day_mtj [%s], matched_term_7day_mtj [%s], " 
                        "matched_term_14day_mtj [%s], matched_term_30day_mtj [%s]", 
                    adv->title.c_str(), adv->matched_term_2day_bes.c_str(), adv->matched_term_7day_bes.c_str(), adv->matched_term_14day_bes.c_str(), adv->matched_term_30day_bes.c_str(), adv->matched_term_2day_mtj.c_str(), adv->matched_term_7day_mtj.c_str(), adv->matched_term_14day_mtj.c_str(), adv->matched_term_30day_mtj.c_str());
                ++ result_num;
            }
            ++cur_idx;
        }
    }
    CDEBUG_LOG("add ad_devid_matched_term_len monitor: [%u]", result_num);
    return 0;
}

int BesWinqAwareParallelRequest::set_data(im::remix::QueryContext* ctx, adv_list_t* adv_list,
        const PluginParams* params) {
    if (ctx == NULL || params == NULL) {
        CFATAL_LOG("ctx or adv_list or params is null");
        return -1;
    }
    _q_ctx = ctx;
    _params = params;
    _adv_list = adv_list;
    return 0;
}

int BesWinqAwareParallelRequest::fill_request(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("BesWinqAware xbox_handler is null");
        return -1;
    }
    ThreadData& td = TD(_q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    CDEBUG_LOG("BesWinqAware xbox request start"); 
    for(const auto &pair : aspreq_data.bes_winq_feature_item_map){
        int bucket_id = pair.first;
        CDEBUG_LOG("start deal with bucket[%d]", bucket_id);

        for(auto feasign : pair.second.feasign){
            if (handler->add_seek(feasign) >= 0) {
                _status.emplace_back(0);
                CDEBUG_LOG("BesWinqAware add xbox: key[%lu]", feasign);
            } else {
                _status.emplace_back(1);
                CDEBUG_LOG("BesWinqAware xbox request error: key[%lu]", feasign);
            }
        }
    }
    return handler->key_count();
}

int BesWinqAwareParallelRequest::parse_response(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("handler is null");
        return -1;
    }
    xbox::RawResultSet result;
    CHECK_STAT((handler->get_result(&result) >= 0), -1, "xbox seek failed");
    xbox::xbox_result_status_t status;
    ThreadData& td = TD(_q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    CDEBUG_LOG("BesWinqAware xbox parse_response start"); 

    uint32_t request_idx = 0;
    uint32_t res_index = 0;

    float last_weight = 0.0;

    for(auto &pair : aspreq_data.bes_winq_feature_item_map){
        int bucket_id = pair.first;
        CDEBUG_LOG("start deal with bucket[%d]", bucket_id);
        float weight = 0.0;
        for(auto feasign : pair.second.feasign){
            if (request_idx < _status.size() && _status[request_idx] == 0) {
                CDEBUG_LOG("BesWinqAware parse response key query[%lu]", feasign);
                strategyxbox::BesWinqAwareXbox winq_aware_fea_info;
                xbox::xbox_result_status_t status = strategyxbox::BesWinqAwareXbox::extract(result, res_index, &winq_aware_fea_info);
                if (status != xbox::XBOX_RESULT_OK) {
                    if (status == xbox::XBOX_RESULT_NOT_FOUND){
                        CDEBUG_LOG("winq_aware_fea_info key[%lu] extract xbox key not found!", feasign);
                    }else{
                        CDEBUG_LOG("winq_aware_fea_info key[%lu] extract xbox result fail", feasign);
                    }
                }else{
                    CDEBUG_LOG("winq_aware_fea_info key[%lu] extract xbox result find val[%d]", feasign, winq_aware_fea_info.weight_lr_person());
                    weight += winq_aware_fea_info.weight_lr_person() * 1.0 / 1024;
                }
                res_index++;
            }
            request_idx++;
        }
        if (g_switches_on(enable_bes_winq_sdk_cdf_weight)){
            pair.second.weight = weight + last_weight;
            last_weight = pair.second.weight;
            CDEBUG_LOG("cur weight is [%.2f], weight sum is [%.2f]", weight, last_weight);
        }else{
            pair.second.weight = weight;
            CDEBUG_LOG("weight sum is [%.2f]", weight);
        }
    }
    return 0;
}

int BesWinqAwareAdxParallelRequest::set_data(im::remix::QueryContext* ctx, adv_list_t* adv_list,
        const PluginParams* params) {
    if (ctx == NULL || params == NULL) {
        CFATAL_LOG("ctx or adv_list or params is null");
        return -1;
    }
    _q_ctx = ctx;
    _params = params;
    _adv_list = adv_list;
    return 0;
}

int BesWinqAwareAdxParallelRequest::fill_request(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("BesWinqAware xbox_handler is null");
        return -1;
    }
    ThreadData& td = TD(_q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    CDEBUG_LOG("BesWinqAwareAdx xbox request start"); 
    for(const auto &pair : aspreq_data.bes_winq_feature_item_map){
        int bucket_id = pair.first;
        CDEBUG_LOG("start deal with bucket[%d]", bucket_id);

        for(auto feasign : pair.second.feasign){
            if (handler->add_seek(feasign) >= 0) {
                _status.emplace_back(0);
                CDEBUG_LOG("BesWinqAwareAdx add xbox: key[%lu]", feasign);
            } else {
                _status.emplace_back(1);
                CDEBUG_LOG("BesWinqAwareAdx xbox request error: key[%lu]", feasign);
            }
        }
    }
    return handler->key_count();
}

int BesWinqAwareAdxParallelRequest::parse_response(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("handler is null");
        return -1;
    }
    xbox::RawResultSet result;
    CHECK_STAT((handler->get_result(&result) >= 0), -1, "xbox seek failed");
    xbox::xbox_result_status_t status;
    ThreadData& td = TD(_q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    CDEBUG_LOG("BesWinqAwareAdx xbox parse_response start"); 

    uint32_t request_idx = 0;
    uint32_t res_index = 0;

    float last_weight = 0.0;

    for(auto &pair : aspreq_data.bes_winq_feature_item_map){
        int bucket_id = pair.first;
        CDEBUG_LOG("start deal with bucket[%d]", bucket_id);
        float weight = 0.0;
        for(auto feasign : pair.second.feasign){
            if (request_idx < _status.size() && _status[request_idx] == 0) {
                CDEBUG_LOG("BesWinqAwareAdx parse response key query[%lu]", feasign);
                strategyxbox::BesWinqAwareXbox winq_aware_fea_info;
                xbox::xbox_result_status_t status = strategyxbox::BesWinqAwareXbox::extract(result, res_index, &winq_aware_fea_info);
                if (status != xbox::XBOX_RESULT_OK) {
                    if (status == xbox::XBOX_RESULT_NOT_FOUND){
                        CDEBUG_LOG("winq_aware_fea_info key[%lu] extract xbox key not found!", feasign);
                    }else{
                        CDEBUG_LOG("winq_aware_fea_info key[%lu] extract xbox result fail", feasign);
                    }
                }else{
                    CDEBUG_LOG("winq_aware_fea_info key[%lu] extract xbox result find val[%d]", feasign, winq_aware_fea_info.weight_lr_person());
                    weight += winq_aware_fea_info.weight_lr_person() * 1.0 / 1024;
                }
                res_index++;
            }
            request_idx++;
        }
        if (g_switches_on(enable_bes_winq_adx_cdf_weight)){
            pair.second.weight = weight + last_weight;
            last_weight = pair.second.weight;
            CDEBUG_LOG("cur weight is [%.2f], weight sum is [%.2f]", weight, last_weight);
        }else{
            pair.second.weight = weight;
            CDEBUG_LOG("weight sum is [%.2f]", weight);
        }
    }
    return 0;
}

int BesCompLevelAwareParallelRequest::set_data(im::remix::QueryContext* ctx, adv_list_t* adv_list,
        const PluginParams* params) {
    if (ctx == NULL || params == NULL) {
        CFATAL_LOG("ctx or adv_list or params is null");
        return -1;
    }
    _q_ctx = ctx;
    _params = params;
    _adv_list = adv_list;
    return 0;
}

int BesCompLevelAwareParallelRequest::fill_request(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("BesCompLevelAware xbox_handler is null");
        return -1;
    }
    ThreadData& td = TD(_q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    CDEBUG_LOG("BesCompLevelAware xbox request start");
    for (auto iter = aspreq_data.fea_sign_list_query_new.begin(); iter != aspreq_data.fea_sign_list_query_new.end(); iter++) {
        CDEBUG_LOG("BesCompLevelAware fill request key query[%lu]", *iter);
        // query
        if (handler->add_seek(*iter) >= 0) {
            _status.push_back(0);
            CDEBUG_LOG("BesCompLevelAware add xbox: key[%lu]", *iter);
        } else {
            _status.push_back(1);
            CDEBUG_LOG("BesCompLevelAware xbox request error: key[%lu]", *iter);
        }
    }
    // pair
    for (iterator iter = _adv_list->begin(); iter != _adv_list->end(); ++iter) {
        advt_data_t* adv = *iter;
        if (adv == NULL) {
            CFATAL_LOG("adv_list iterator is null");
            return -1;
        }
        for (auto iter = adv->fea_sign_list_pair_new.begin(); iter != adv->fea_sign_list_pair_new.end(); iter++) {
            CDEBUG_LOG("BesCompLevelAware fill request key pair[%lu]", *iter);
            if (handler->add_seek(*iter) >= 0) {
                _status.push_back(0);
                CDEBUG_LOG("BesCompLevelAware add xbox: key[%lu]", *iter);
            } else {
                _status.push_back(1);
                CDEBUG_LOG("BesCompLevelAware xbox request error: key[%lu]", *iter);
            }
        }
    } 
    return handler->key_count();
}

int BesCompLevelAwareParallelRequest::parse_response(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("handler is null");
        return -1;
    }
    xbox::RawResultSet result;
    CHECK_STAT((handler->get_result(&result) >= 0), -1, "xbox seek failed");
    xbox::xbox_result_status_t status;
    ThreadData& td = TD(_q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;

    uint32_t request_idx = 0;
    uint32_t res_index = 0;
    int32_t default_val = 0;
    if (g_switches_on(enable_comp_level_aware_v2)){
        float comp_level_weight_sum = 0.0;
        int count = 0;
        for (auto iter = aspreq_data.fea_sign_list_query_new.begin(); iter != aspreq_data.fea_sign_list_query_new.end(); iter++) {
            if (request_idx < _status.size() && _status[request_idx] == 0) {
                CDEBUG_LOG("BesCompLevelAware parse response key query[%lu]", *iter);
                strategyxbox::BesCtrqCompLevelAwareXbox comp_level_aware_fea_info;
                xbox::xbox_result_status_t status = strategyxbox::BesCtrqCompLevelAwareXbox::extract(result, res_index, &comp_level_aware_fea_info);
                if (status != xbox::XBOX_RESULT_OK) {
                    if (status == xbox::XBOX_RESULT_NOT_FOUND){
                        CDEBUG_LOG("comp_level_aware_fea_info key[%lu] extract xbox key not found!", *iter);
                    }else{
                        CDEBUG_LOG("comp_level_aware_fea_info key[%lu] extract xbox result fail", *iter);
                    }
                }else{
                    CDEBUG_LOG("comp_level_aware_fea_info key[%lu] extract xbox result find val[%d]", *iter, comp_level_aware_fea_info.weight_lr_person());
                    comp_level_weight_sum += comp_level_aware_fea_info.weight_lr_person() * 1.0 / 1024;
                }
                res_index++;
            }
            request_idx++;
            count++;
            if(count % QUERY_SLOT_NUMS == 0){
                aspreq_data.ctrq_cal_comp_level_weight_vec.emplace_back(comp_level_weight_sum);
                comp_level_weight_sum = 0.0;
                count = 0;
            }
        }
        for (iterator adv_iter = _adv_list->begin(); adv_iter != _adv_list->end(); ++adv_iter) {
            advt_data_t* adv = *adv_iter;
            if (adv == NULL) {
                CFATAL_LOG("adv_list iterator is null");
                return -1;
            }
            if(aspreq_data.ctrq_cal_comp_level_weight_vec.size() == aspreq_data.ctrq_cal_comp_level_vec.size()){
                for(int i = 0; i < aspreq_data.ctrq_cal_comp_level_vec.size(); i++){
                    adv->ctrq_cal_comp_level_weight_map[aspreq_data.ctrq_cal_comp_level_vec[i]] =  aspreq_data.ctrq_cal_comp_level_weight_vec[i];
                    CDEBUG_LOG("adv [%lu], comp_level [%s], wight_sum [%f]", 
                        adv->idea_id, aspreq_data.ctrq_cal_comp_level_vec[i].c_str(), adv->ctrq_cal_comp_level_weight_map[aspreq_data.ctrq_cal_comp_level_vec[i]]);
                }
            }
        }
    }else{
        for (auto iter = aspreq_data.fea_sign_list_query_new.begin(); iter != aspreq_data.fea_sign_list_query_new.end(); iter++) {
            if (request_idx < _status.size() && _status[request_idx] == 0) {
                CDEBUG_LOG("BesCompLevelAware parse response key query[%lu]", *iter);
                strategyxbox::BesCtrqCompLevelAwareXbox comp_level_aware_fea_info;
                xbox::xbox_result_status_t status = strategyxbox::BesCtrqCompLevelAwareXbox::extract(result, res_index, &comp_level_aware_fea_info);
                if (status != xbox::XBOX_RESULT_OK) {
                    if (status == xbox::XBOX_RESULT_NOT_FOUND){
                        CDEBUG_LOG("comp_level_aware_fea_info key[%lu] extract xbox key not found!", *iter);
                    }else{
                        CDEBUG_LOG("comp_level_aware_fea_info key[%lu] extract xbox result fail", *iter);
                    }
                    aspreq_data.ctrq_cal_comp_level_weight_vec.emplace_back(default_val);
                }else{
                    CDEBUG_LOG("comp_level_aware_fea_info key[%lu] extract xbox result find val[%d]", *iter, comp_level_aware_fea_info.weight_lr_person());
                    aspreq_data.ctrq_cal_comp_level_weight_vec.emplace_back(comp_level_aware_fea_info.weight_lr_person() * 1.0 / 1024);
                }
                res_index++;
            }
            request_idx++;
        }

        for (iterator adv_iter = _adv_list->begin(); adv_iter != _adv_list->end(); ++adv_iter) {
            advt_data_t* adv = *adv_iter;
            if (adv == NULL) {
                CFATAL_LOG("adv_list iterator is null");
                return -1;
            }
            float comp_level_weight_sum_pair = 0.0;
            int count = 0;
            int success_count = 0;
            std::vector<float> comp_level_success_rate_vec;
            comp_level_success_rate_vec.reserve(3);
            for (auto iter = adv->fea_sign_list_pair_new.begin(); iter != adv->fea_sign_list_pair_new.end(); iter++) {
                if (request_idx < _status.size() && _status[request_idx] == 0) {
                    CDEBUG_LOG("BesCompLevelAware parse response key pair[%lu]", *iter);
                    strategyxbox::BesCtrqCompLevelAwareXbox comp_level_aware_fea_info;
                    xbox::xbox_result_status_t status = strategyxbox::BesCtrqCompLevelAwareXbox::extract(result, res_index, &comp_level_aware_fea_info);
                    if (status != xbox::XBOX_RESULT_OK) {
                        if (status == xbox::XBOX_RESULT_NOT_FOUND){
                            CDEBUG_LOG("comp_level_aware_fea_info key[%lu] extract xbox key not found!", *iter);
                        }else{
                            CDEBUG_LOG("comp_level_aware_fea_info key[%lu] extract xbox result fail", *iter);
                        }
                        comp_level_weight_sum_pair += default_val;
                    }else{
                        CDEBUG_LOG("comp_level_aware_fea_info key[%lu] extract xbox result find val[%d]", *iter, comp_level_aware_fea_info.weight_lr_person());
                        comp_level_weight_sum_pair += comp_level_aware_fea_info.weight_lr_person() * 1.0 / 1024;
                        if (g_switches_on(enable_bes_comp_level_aware_down_level)){
                            success_count++;
                            CDEBUG_LOG("success_count[%d]", success_count);
                        }
                    }
                    res_index ++;
                }
                request_idx++;
                count++;
                if(g_switches_on(enable_bes_comp_level_aware_down_level) && count > 0 && PD()->global_params_conf->complevelaware_pair_slot_nums() > 0 &&
                        (count % PD()->global_params_conf->complevelaware_pair_slot_nums() == 0)){
                    adv->comp_level_weight_sum_pair_vec.emplace_back(comp_level_weight_sum_pair);
                    comp_level_success_rate_vec.emplace_back(success_count * 1.0 / count);
                    CDEBUG_LOG("success_count[%d], total_count[%d]", success_count, count);
                    comp_level_weight_sum_pair = 0.0;
                    success_count = 0;
                    count = 0;
                }else if(count % PAIR_SLOT_NUMS == 0){
                    adv->comp_level_weight_sum_pair_vec.emplace_back(comp_level_weight_sum_pair);
                    comp_level_weight_sum_pair = 0.0;
                }
            }
            if(aspreq_data.ctrq_cal_comp_level_weight_vec.size() == aspreq_data.ctrq_cal_comp_level_vec.size() && 
                    aspreq_data.ctrq_cal_comp_level_vec.size() == adv->comp_level_weight_sum_pair_vec.size()){
                float last_weight_sum = 0.0;
                for(int i = 0; i < aspreq_data.ctrq_cal_comp_level_vec.size(); i++){
                    adv->ctrq_cal_comp_level_weight_map[aspreq_data.ctrq_cal_comp_level_vec[i]] =  aspreq_data.ctrq_cal_comp_level_weight_vec[i] + adv->comp_level_weight_sum_pair_vec[i];
                    CDEBUG_LOG("adv [%lu], comp_level [%s], wight_sum [%f]", adv->idea_id, aspreq_data.ctrq_cal_comp_level_vec[i].c_str(), adv->ctrq_cal_comp_level_weight_map[aspreq_data.ctrq_cal_comp_level_vec[i]]);
                    if (g_switches_on(enable_bes_comp_level_aware_down_level) && i < comp_level_success_rate_vec.size()){
                        if (comp_level_success_rate_vec[i] < PD()->global_params_conf->complevelaware_success_rate_threshold()){
                            adv->ctrq_cal_comp_level_weight_map[aspreq_data.ctrq_cal_comp_level_vec[i]] = last_weight_sum;
                            CDEBUG_LOG("complevelaware_success_rate[%f] less than threshold[%f], weight_sum [%f]",
                                    comp_level_success_rate_vec[i], PD()->global_params_conf->complevelaware_success_rate_threshold(),
                                    adv->ctrq_cal_comp_level_weight_map[aspreq_data.ctrq_cal_comp_level_vec[i]]);
                        }else{
                            last_weight_sum = adv->ctrq_cal_comp_level_weight_map[aspreq_data.ctrq_cal_comp_level_vec[i]];
                            CDEBUG_LOG("complevelaware_success_rate[%f] over than threshold[%f], weight_sum [%f]",
                                    comp_level_success_rate_vec[i], PD()->global_params_conf->complevelaware_success_rate_threshold(),
                                    adv->ctrq_cal_comp_level_weight_map[aspreq_data.ctrq_cal_comp_level_vec[i]]);
                        }
                    }
                }
            }
        }
    }
    return 0;
}

int BesCacheAwareParallelRequest::set_data(im::remix::QueryContext* ctx, adv_list_t* adv_list,
        const PluginParams* params) {
    if (ctx == NULL || params == NULL) {
        CFATAL_LOG("ctx or adv_list or params is null");
        return -1;
    }
    _q_ctx = ctx;
    _params = params;
    _adv_list = adv_list;
    return 0;
}

int BesCacheAwareParallelRequest::fill_request(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("BesCacheAware xbox_handler is null");
        return -1;
    }
    ThreadData& td = TD(_q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    CDEBUG_LOG("BesCacheAware xbox request start");

    for (auto iter = aspreq_data.fea_sign_list_query.begin(); iter != aspreq_data.fea_sign_list_query.end(); iter++) {
        CDEBUG_LOG("BesCacheAware fill request key query[%lu]", *iter);
        if (handler->add_seek(*iter) >= 0) {
            _status.push_back(0);
            CDEBUG_LOG("BesCacheAware add xbox: key[%lu]", *iter);
        } else {
            _status.push_back(1);
            CWARNING_LOG("BesCacheAware xbox request error: key[%lu]", *iter);
        }
    }
    for (iterator iter = _adv_list->begin(); iter != _adv_list->end(); ++iter) {
        advt_data_t* adv = *iter;
        if (adv == NULL) {
            CFATAL_LOG("adv_list iterator is null");
            return -1;
        }
        for (auto iter = adv->fea_sign_list_pair.begin(); iter != adv->fea_sign_list_pair.end(); iter++) {
            CDEBUG_LOG("BesCacheAware fill request key pair[%lu]", *iter);
            if (handler->add_seek(*iter) >= 0) {
                _status.push_back(0);
                CDEBUG_LOG("BesCacheAware add xbox: key[%lu]", *iter);
            } else {
                _status.push_back(1);
                CWARNING_LOG("BesCacheAware xbox request error: key[%lu]", *iter);
            }
        }
    }
    return handler->key_count();
}

int BesCacheAwareParallelRequest::parse_response(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("handler is null");
        return -1;
    }
    xbox::RawResultSet result;
    CHECK_STAT((handler->get_result(&result) >= 0), -1, "xbox seek failed");
    xbox::xbox_result_status_t status;
    ThreadData& td = TD(_q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;

    uint32_t request_idx = 0;
    uint32_t res_index = 0;
    int32_t default_val = 0;

    for (auto iter = aspreq_data.fea_sign_list_query.begin(); iter != aspreq_data.fea_sign_list_query.end(); iter++) {
        if (request_idx < _status.size() && _status[request_idx] == 0) {
            CDEBUG_LOG("BesCacheAware parse response key query[%lu]", *iter);
            strategyxbox::BesCtrqCacheAwareXbox cache_aware_fea_info;
            xbox::xbox_result_status_t status = strategyxbox::BesCtrqCacheAwareXbox::extract(result, res_index, &cache_aware_fea_info);
            if (status != xbox::XBOX_RESULT_OK) {
                if (status == xbox::XBOX_RESULT_NOT_FOUND){
                    CDEBUG_LOG("cache_aware_fea_info key[%lu] extract xbox key not found!", *iter);
                    aspreq_data.cache_aware_weight_sum_query += default_val;
                }else{
                    CDEBUG_LOG("cache_aware_fea_info key[%lu] extract xbox result fail", *iter);
                    continue;
                }
            }else{
                CDEBUG_LOG("cache_aware_fea_info key[%lu] extract xbox result find val[%d]", *iter, cache_aware_fea_info.weight_lr_person());
                aspreq_data.cache_aware_weight_sum_query += cache_aware_fea_info.weight_lr_person() * 1.0 / 1024;
            }
            res_index++;
        }
        request_idx++;
    }

    for (iterator adv_iter = _adv_list->begin(); adv_iter != _adv_list->end(); ++adv_iter) {
        advt_data_t* adv = *adv_iter;
        if (adv == NULL) {
            CFATAL_LOG("adv_list iterator is null");
            return -1;
        }
        adv->cache_aware_weight_sum_pair += aspreq_data.cache_aware_weight_sum_query;
        for (auto iter = adv->fea_sign_list_pair.begin(); iter != adv->fea_sign_list_pair.end(); iter++) {
            if (request_idx < _status.size()) {
                if (_status[request_idx] == 0){
                    CDEBUG_LOG("BesCacheAware parse response key pair[%lu]", *iter);
                    strategyxbox::BesCtrqCacheAwareXbox cache_aware_fea_info;
                    xbox::xbox_result_status_t status = strategyxbox::BesCtrqCacheAwareXbox::extract(result, res_index, &cache_aware_fea_info);
                    if (status != xbox::XBOX_RESULT_OK) {
                        if (status == xbox::XBOX_RESULT_NOT_FOUND){
                            CDEBUG_LOG("cache_aware_fea_info key[%lu] extract xbox key not found!", *iter);
                            adv->cache_aware_weight_sum_pair += default_val;
                        }else{
                            CDEBUG_LOG("cache_aware_fea_info key[%lu] extract xbox result fail", *iter);
                            continue;
                        }
                    }else{
                        CDEBUG_LOG("cache_aware_fea_info key[%lu] extract xbox result find val[%d]", *iter, cache_aware_fea_info.weight_lr_person());
                        adv->cache_aware_weight_sum_pair += cache_aware_fea_info.weight_lr_person() * 1.0 / 1024;
                    }
                    res_index ++;
                }
            }
            request_idx++;
        }
        CDEBUG_LOG("adv[%lu], cache_aware_weight_sum_pair[%f]", adv->idea_id, adv->cache_aware_weight_sum_pair);
    }

    return 0;
}

int BesShopParallelRequest::set_data(im::remix::QueryContext* ctx, adv_list_t* adv_list,
        const PluginParams* params) {
    if (ctx == NULL || adv_list == NULL || params == NULL) {
        CFATAL_LOG("ctx or adv_list or params is null");
        return -1;
    }
    _q_ctx = ctx;
    _params = params;
    _adv_list = adv_list;
    _status.reserve((*_adv_list).size());
    return 0;
}

int BesShopParallelRequest::fill_request(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("BesShop xbox_handler is null");
        return -1;
    }
    ThreadData& td = TD(_q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    CDEBUG_LOG("BesShop xbox request start");

    for (iterator iter = _adv_list->begin(); iter != _adv_list->end(); ++iter) {
        advt_data_t* adv = *iter;
        if (adv == NULL) {
            CFATAL_LOG("adv_list iterator is null");
            return -1;
        }
        if (handler->add_key("%s|%s", adv->apkname_from_json.c_str(), aspreq_data.chargelog[0].app_sid) >= 0) {
            _status.push_back(0);
            CDEBUG_LOG("BesShop add xbox: key[%s|%s]", adv->apkname_from_json.c_str(), aspreq_data.chargelog[0].app_sid);
        } else {
            _status.push_back(1);
            CWARNING_LOG("BesShop xbox request error: key[%s|%s]", adv->apkname_from_json.c_str(), aspreq_data.chargelog[0].app_sid);
        }
    }
    return handler->key_count();
}


int BesShopParallelRequest::parse_response(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("handler is null");
        return -1;
    }
    xbox::RawResultSet result;
    CHECK_STAT((handler->get_result(&result) >= 0), -1, "xbox seek failed");
    xbox::xbox_result_status_t status;
    uint32_t request_idx = 0;
    uint32_t res_index = 0;

    for (iterator adv_iter = _adv_list->begin(); adv_iter != _adv_list->end(); ++adv_iter) {
        advt_data_t* adv = *adv_iter;
        if (adv == NULL) {
            CFATAL_LOG("adv_list iterator is null");
            return -1;
        }
        if (request_idx < _status.size() && _status[request_idx] == 0) {
            strategyxbox::BesShopXbox bes_shop_fea;
            xbox::xbox_result_status_t status = strategyxbox::BesShopXbox::extract(result, res_index, &bes_shop_fea);
            if (status == xbox::XBOX_RESULT_OK) {
                adv->bes_shop_bundle_id = bes_shop_fea.bes_shop_bundle_id();
                adv->bes_shop_market_id = bes_shop_fea.bes_shop_market_id();
                adv->bes_shop_app_name = bes_shop_fea.bes_shop_app_name();
                adv->bes_shop_app_base_category = bes_shop_fea.bes_shop_app_base_category();
                adv->bes_shop_app_download_num = bes_shop_fea.bes_shop_app_download_num();
                adv->bes_shop_app_comment_score = bes_shop_fea.bes_shop_app_comment_score();
                adv->bes_shop_app_comment_count = bes_shop_fea.bes_shop_app_comment_count();
                adv->bes_shop_app_dev_name = bes_shop_fea.bes_shop_app_dev_name();
                adv->bes_shop_app_size = bes_shop_fea.bes_shop_app_size();
                adv->bes_shop_is_sale = bes_shop_fea.bes_shop_is_sale();
                CDEBUG_LOG("bes_shop_bundle_id result[%s]", adv->bes_shop_bundle_id.c_str());
            }
            res_index++;
        }
        request_idx++;
    }
    return 0;
}

// ad entity category request
int AdEntityCategoryParllelRequest::set_data(im::remix::QueryContext* ctx,
        adv_list_t* adv_list, const PluginParams* params) {
    if (ctx == NULL || adv_list == NULL || params == NULL) {
        CFATAL_LOG("ctx or adv_list or params is null");
        return -1;
    }
    _q_ctx = ctx;
    _params = params;
    _adv_list = adv_list;
    return 0;
}

int AdEntityCategoryParllelRequest::fill_request(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("ad entity category handler is null");
        return -1;
    }
    ThreadData& td = TD(_q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    
    for (iterator iter = _adv_list->begin(); iter != _adv_list->end(); ++iter) {
        advt_data_t* adv = *iter;
        if (handler->add_key("entity_%lu", adv->idea_id) >= 0 ) {
            _status.emplace_back(0);
            CDEBUG_LOG("AdEntityCategory add xbox key succ. [entity_%lu]", adv->idea_id);
        } else {
            _status.emplace_back(1);
            CDEBUG_LOG("AdEntityCategory add xbox key err. [entity_%lu]", adv->idea_id);
        }
    }
    return handler->key_count();
}

int AdEntityCategoryParllelRequest::parse_response(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("ad entity category handler is null");
        return -1;
    }
    xbox::RawResultSet result;
    CHECK_STAT((handler->get_result(&result) >= 0), -1, "xbox seek failed");

    size_t result_num = 0;
    size_t request_idx = 0;
    size_t res_idx = 0;

    bes_ad_entity::BesAdEntity bes_ad_entity_fea;
    for (iterator iter = _adv_list->begin(); iter != _adv_list->end(); ++iter) {
        advt_data_t* adv = *iter;
        if (adv == NULL) {
            CFATAL_LOG("adv_list iterator is null");
            return -1;
        }
        if (request_idx < _status.size() && _status[request_idx] == 0) {
            xbox::xbox_result_status_t status = bes_ad_entity::BesAdEntity::extract(
                        result, res_idx, &bes_ad_entity_fea);
            if (status == xbox::XBOX_RESULT_OK) {
                // ad_entity_category filled in [deeproiq xbox completition].
                // adv->ad_entity_category = bes_ad_entity_fea.ad_entity_category().c_str();
                adv->ads_entity = bes_ad_entity_fea.ads_entity().c_str();
                adv->ads_cate = bes_ad_entity_fea.ads_cate().c_str();
                CDEBUG_LOG("AdEntityCategory result [%s]", adv->ad_entity_category.c_str());
                CDEBUG_LOG("AdEntityResult, ads_entity[%s], ads_cate[%s]", adv->ads_entity.c_str(), 
                                 adv->ads_cate.c_str());
                if(g_switches_on(enable_bes_ocr_log)){
                    adv->image_entity = bes_ad_entity_fea.image_entity();
                    adv->image_category_2rd = bes_ad_entity_fea.image_category_2rd();
                    adv->image_category_3rd = bes_ad_entity_fea.image_category_3rd();
                    adv->ocr_filter_text = bes_ad_entity_fea.ocr_filter_text();
                    adv->ocr_raw_text = bes_ad_entity_fea.ocr_raw_text();
                    CDEBUG_LOG("succ parse, image_entity:[%s],image_category_2rd:[%s], image_category_3rd:[%s], "
                                    "ocr_filter_text:[%s], ocr_raw_text:[%s]",
                                    bes_ad_entity_fea.image_entity().c_str(), bes_ad_entity_fea.image_category_2rd().c_str(), 
                                    bes_ad_entity_fea.image_category_3rd().c_str(), bes_ad_entity_fea.ocr_filter_text().c_str(),
                                    bes_ad_entity_fea.ocr_raw_text().c_str());
                }
                ++ result_num;
            }
            res_idx++;
        }
        request_idx++;
    }
    CDEBUG_LOG("add ad_entity_category_len monitor: [%zu]", result_num);
    return 0;
}

// ad dxd prod request 
int AdDxdProdParllelRequest::set_data(im::remix::QueryContext* ctx,
        adv_list_t* adv_list, const PluginParams* params) {
    if (ctx == NULL || adv_list == NULL || params == NULL) {
        CFATAL_LOG("ctx or adv_list or params is null");
        return -1;
    }
    _q_ctx = ctx;
    _params = params;
    _adv_list = adv_list;
    return 0;
}

int AdDxdProdParllelRequest::fill_request(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("ad dxd prod handler is null");
        return -1;
    }
    ThreadData& td = TD(_q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    
    for (iterator iter = _adv_list->begin(); iter != _adv_list->end(); ++iter) {
        advt_data_t* adv = *iter;
        if (adv == NULL) {
            CFATAL_LOG("adv_list iterator is null");
            return -1;
        }
        char key[NORMAL_BUFFER_LEN];
        key[0] = '\0';
        if (adv->trans_type == 90) {
            snprintf(key, NORMAL_BUFFER_LEN, "%s", adv->dxd_ori_product_id.c_str());
        } else if (adv->product_list.size() > 0){
            snprintf(key, NORMAL_BUFFER_LEN, "%lu", adv->product_list[0]);
        }

        if (key[0] == '\0') {
            continue;
        }

        if (handler->add_key("prodId_%s", key) >= 0 ) {
            _status.emplace_back(0);
            CDEBUG_LOG("prod add xbox key succ. [prod_id_%s]", key);
        } else {
            _status.emplace_back(1);
            CDEBUG_LOG("prod add xbox key err. [prod_id_%s]", key);
        }
    }
    return handler->key_count();
}

int AdDxdProdParllelRequest::parse_response(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("ad dxd prod handler is null");
        return -1;
    }
    xbox::RawResultSet result;
    CHECK_STAT((handler->get_result(&result) >= 0), -1, "xbox seek failed");

    size_t result_num = 0;
    size_t request_idx = 0;
    size_t res_idx = 0;

    bes_ad_entity::BesAdEntity bes_ad_entity_fea;
    for (iterator iter = _adv_list->begin(); iter != _adv_list->end(); ++iter) {
        advt_data_t* adv = *iter;
        if (adv == NULL) {
            CFATAL_LOG("adv_list iterator is null");
            return -1;
        }
        char key[NORMAL_BUFFER_LEN];
        key[0] = '\0';
        if (adv->trans_type == 90) {
            snprintf(key, NORMAL_BUFFER_LEN, "%s", adv->dxd_ori_product_id.c_str());
        } else if (adv->product_list.size() > 0){
            snprintf(key, NORMAL_BUFFER_LEN, "%lu", adv->product_list[0]);
        }

        if (key[0] == '\0') {
            continue;
        }


        if (request_idx < _status.size() && _status[request_idx] == 0) {
            xbox::xbox_result_status_t status = bes_ad_entity::BesAdEntity::extract(
                        result, res_idx, &bes_ad_entity_fea);
            if (status == xbox::XBOX_RESULT_OK) {
                adv->dxd_prod_cate1 = bes_ad_entity_fea.dxd_prod_cate1().c_str();
                adv->dxd_prod_cate2 = bes_ad_entity_fea.dxd_prod_cate2().c_str();
                adv->dxd_prod_name = bes_ad_entity_fea.dxd_prod_name().c_str();
                adv->dxd_has_discounts = bes_ad_entity_fea.dxd_has_discounts().c_str();
                adv->dxd_prod_price = bes_ad_entity_fea.dxd_prod_price().c_str();
                adv->seller_name = bes_ad_entity_fea.seller_name().c_str();
                adv->shop_name = bes_ad_entity_fea.shop_name().c_str();
                adv->prod_brand = bes_ad_entity_fea.prod_brand().c_str();

                CDEBUG_LOG("AdProd result prod_id:[%s], cate1:[%s], cate2:[%s], name:[%s], "
                                 "discounts:[%s], price:[%s], seller_name: [%s], shop_name: [%s], "
                                 "prod_brand: [%s]", key, 
                                 adv->dxd_prod_cate1.c_str(),
                                 adv->dxd_prod_cate2.c_str(), adv->dxd_prod_name.c_str(), 
                                 adv->dxd_has_discounts.c_str(), adv->dxd_prod_price.c_str(),
                                 adv->seller_name.c_str(), adv->shop_name.c_str(),
                                 adv->prod_brand.c_str());
                ++ result_num;
            }
            res_idx++;
        }
        request_idx++;
    }
    CDEBUG_LOG("add ad_dxd_prod_len monitor: [%zu]", result_num);
    return 0;
}

// ad entity category request
int AigcTitleParllelRequest::set_data(im::remix::QueryContext* ctx,
        adv_list_t* adv_list, const PluginParams* params) {
    if (ctx == NULL || adv_list == NULL || params == NULL) {
        CFATAL_LOG("ctx or adv_list or params is null");
        return -1;
    }
    _q_ctx = ctx;
    _params = params;
    _adv_list = adv_list;
    return 0;
}

int AigcTitleParllelRequest::fill_request(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("AigcTitleParllelRequest handler is null");
        return -1;
    }
    ThreadData& td = TD(_q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;

    for (iterator iter = _adv_list->begin(); iter != _adv_list->end(); ++iter) {
        advt_data_t* adv = *iter;
        if (adv == NULL) {
            CFATAL_LOG("adv_list iterator is null");
            return -1;
        }

        if (handler->add_key("%lu_%s", adv->com_idea_id, aspreq_data.aigc_style.c_str()) >= 0) {
            _status.emplace_back(0);
            CDEBUG_LOG("AigcTitleParllelRequest add xbox key[%lu_%s] succ", adv->com_idea_id, aspreq_data.aigc_style.c_str());
        } else {
            _status.emplace_back(1);
        }
    }
    return handler->key_count();
}

int AigcTitleParllelRequest::parse_response(xbox::XboxHandle* handler) {
    if (handler == NULL) {
        CFATAL_LOG("AigcTitleParllelRequest handler is null");
        return -1;
    }
    xbox::RawResultSet result;
    CHECK_STAT((handler->get_result(&result) >= 0), -1, "xbox seek failed");

    size_t result_num = 0;
    size_t request_idx = 0;
    size_t res_idx = 0;

    bes_aigc_title::BesAigcTitle bes_aigc_title;
    for (iterator iter = _adv_list->begin(); iter != _adv_list->end(); ++iter) {
        advt_data_t* adv = *iter;
        if (adv == NULL) {
            CFATAL_LOG("adv_list iterator is null");
            return -1;
        }
        if (request_idx < _status.size() && _status[request_idx] == 0) {
            xbox::xbox_result_status_t status = bes_aigc_title::BesAigcTitle::extract(
                        result, res_idx, &bes_aigc_title);
            if (status == xbox::XBOX_RESULT_OK && bes_aigc_title.title_list_size() > 0) {
                adv->aigc_title = bes_aigc_title.title_list(0).c_str(); // aigc产出的title本身没有评分，多个title使用第一个
                CDEBUG_LOG("adv[%lu] aigc_title[%s]", adv->com_idea_id, adv->aigc_title.c_str());
                ++result_num;
            }
            res_idx++;
        }
        request_idx++;
    }
    CDEBUG_LOG("add aigc_title_len monitor: [%zu]", result_num);
    return 0;
}

}
}
