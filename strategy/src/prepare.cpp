#include "prepare.h"
#include "feedas_defines.h"
#include "data_manager_module.h"
#include "strategy_plugin_manager.h"
#include "req_process_module.h"
#include "upin_process_module.h"
#include "strategy_process_module.h"
#include "time.h"
#include "upin_data.h"
#include "feedas_gflags.h"
#include "feedas_dict.h"
#include "predictor_api.h"
#include "feedas_debugpf_api.h"
#include "feedas_ubmonitor.h"
#include <math.h>
#include <xbuiltin/DictV2.h>
#include "data_prepare.h"
#include <sys/time.h>
#include "feedproxy_process_module.h"
#include "kaiwu_process_module.h"
#include "intentservice_process_module.h"
#include "fea_util.h"

namespace feed {
namespace feedas {
using im::remix::QueryContext;

int random_w(int upper_bound, int adjust) {
    return rand() % (upper_bound + 1) + adjust;
}

uint64_t convert_q(double ctrq, double q_t_value) {
    if (ctrq < 10.0) { ctrq = 10.0; }
    ctrq /= 10.0;
    return static_cast<uint64_t>(pow(ctrq, q_t_value));
}

char ELE_QUALITY[] = "ele_quality";
uint32_t get_adv_ele_quality_level(uint64_t ele_id) {
    
    const feed::feedas::new_dict::z::EleQuality::V* ele_quality_ptr = NULL;
    if ((ele_quality_ptr = EleQuality::seek(ele_id)) != NULL) {
        CDEBUG_LOG("ele_id[%lu] get quality level[%u]", ele_id, ele_quality_ptr->ele_quality_level());
        return ele_quality_ptr->ele_quality_level();
    }
    
    CDEBUG_LOG("ele_id[%lu] not get quality level", ele_id);
    return ADV_QUALITY_NORMAL; 
}

uint32_t get_adv_quality_level(advt_data_t* adv) {
    
    uint32_t title_quality_level = get_adv_ele_quality_level(adv->title_sign);

    uint32_t min_pic_quality_level = ADV_QUALITY_NORMAL;
    
    for (uint32_t i = 0; i < adv->pic_csid64.size(); ++i) {
        uint32_t cur_pic_quality_level = get_adv_ele_quality_level(adv->pic_csid64[i]); 
        min_pic_quality_level = std::min(min_pic_quality_level, cur_pic_quality_level);
    }

    uint32_t adv_quality_level = std::min(title_quality_level, min_pic_quality_level);
    CDEBUG_LOG("adv[%lu] get quality level[%u]", adv->idea_id, adv_quality_level);

    uint32_t landing_page_quality_level = ADV_QUALITY_NORMAL; 
    if (g_switches_on(add_url_adv_quality)) {
        landing_page_quality_level = get_adv_ele_quality_level(adv->target_url_sign);
        adv_quality_level = std::min(adv_quality_level, landing_page_quality_level);
        CDEBUG_LOG("adv[%lu] get quality level with targe_url[%u]", adv->idea_id, adv_quality_level);
    }
    
    return adv_quality_level;
}

float get_adv_quality_ue_loss(advt_data_t* adv, 
        const PluginParams* params) {

    uint32_t adv_quality_level = get_adv_quality_level(adv);
    adv->adv_quality_level = adv_quality_level;
    
    if (adv_quality_level < params->adv_quality_ue_loss_size()) {
        CDEBUG_LOG("adv[%lu] get quality loss[%f]", adv->idea_id, params->adv_quality_ue_loss(adv_quality_level));
        return params->adv_quality_ue_loss(adv_quality_level);
    }

    return 0;
}

char LOW_ELE_QUALITY[] = "low_ele_quality";
uint32_t get_adv_low_ele_quality_level(uint64_t ele_id) {
    
    const feed::feedas::new_dict::z::EleQuality::V* low_ele_quality_ptr = NULL;
    if ((low_ele_quality_ptr = LowEleQuality::seek(ele_id)) != NULL) {
        CDEBUG_LOG("ele_id[%lu] get quality level[%u]", ele_id, low_ele_quality_ptr->ele_quality_level());
        return low_ele_quality_ptr->ele_quality_level();
    }
    
    CDEBUG_LOG("ele_id[%lu] not get quality level", ele_id);

    return ADV_QUALITY_NONE;
}

uint32_t get_adv_low_quality_level(advt_data_t* adv) {
    
    uint32_t title_quality_level = get_adv_low_ele_quality_level(adv->title_sign);

    uint32_t min_pic_quality_level = ADV_QUALITY_NONE;
    
    for (uint32_t i = 0; i < adv->pic_csid64.size(); ++i) {
        uint32_t cur_pic_quality_level = get_adv_low_ele_quality_level(adv->pic_csid64[i]);
        min_pic_quality_level = std::min(min_pic_quality_level, cur_pic_quality_level);
    }

    uint32_t adv_quality_level = std::min(title_quality_level, min_pic_quality_level);
    CDEBUG_LOG("adv[%lu] get quality level[%u]", adv->idea_id, adv_quality_level);

    uint32_t landing_page_quality_level = ADV_QUALITY_NONE; 
    if (g_switches_on(add_url_adv_quality2)) {
        landing_page_quality_level = get_adv_low_ele_quality_level(adv->target_url_sign);
        adv_quality_level = std::min(adv_quality_level, landing_page_quality_level);
        CDEBUG_LOG("adv[%lu] get quality level with targe_url[%u]", adv->idea_id, adv_quality_level);
    }

    return adv_quality_level;
}

float get_adv_quality_ue_loss_by_user_level(advt_data_t* adv, 
        const PluginParams* params,
        uint32_t user_level) {

    uint32_t adv_quality_level = get_adv_low_quality_level(adv);
    adv->adv_quality_level = adv_quality_level;
    
    if (user_level < params->adv_quality_ue_loss_info_size()) {
        if (adv_quality_level < params->adv_quality_ue_loss_info(user_level).adv_quality_ue_loss().size()) {
            CDEBUG_LOG("adv[%lu] get quality loss[%f]", adv->idea_id,
                params->adv_quality_ue_loss_info(user_level).adv_quality_ue_loss(adv_quality_level));

            return params->adv_quality_ue_loss_info(user_level).adv_quality_ue_loss(adv_quality_level);
        }
    }

    return 0;
}

float get_repeated_entity_eshowed_ue_loss(QueryContext* q_ctx,
        advt_data_t* adv,
        const PluginParams* params) {
    float w = params->eshowed_ue_loss_w();
    float t = params->eshowed_ue_loss_t();
    uint32_t entity_eshow_to_ueloss_thr = params->entity_eshow_to_ueloss_thr();
    if (TD(q_ctx).entity_sign_eshow_times.find(adv->feed_ad_entity_sign) == TD(q_ctx).entity_sign_eshow_times.end()) {
        return 0;
    }

    uint32_t eshows = TD(q_ctx).entity_sign_eshow_times[adv->feed_ad_entity_sign];

    if (g_switches_on(using_entity_eshow_to_ueloss_thr) 
        && eshows < entity_eshow_to_ueloss_thr) {
        CDEBUG_LOG("adv[%lu] eshows[%u] lower than entity_eshow_to_ueloss_thr[%u]",
                    adv->idea_id, eshows, entity_eshow_to_ueloss_thr);
        return 0;
    }

    float eshowed_ue_loss = w * pow(eshows, t);

    CDEBUG_LOG("adv[%lu] get eshows[%u], eshowed_ue_loss_w[%f], eshowed_ue_loss_t[%f], eshowed_ue_loss[%f]",
                     adv->idea_id, eshows, w, t, eshowed_ue_loss);
    return eshowed_ue_loss;
}

int is_long_tail_flow(QueryContext* q_ctx,
        const PluginParams* params) {
    //璇诲彇闀垮熬娴侀噺refresh_count闃堝€?
    uint32_t long_tail_refresh_count = params->long_tail_refresh_count();
    uint32_t refresh_count_num = 0;
    sscanf(TD(q_ctx).aspreq_data.refresh_count, "%u", &refresh_count_num);
    //闀垮熬娴侀噺鍒ゆ柇
    if (g_switches_on(mark_async_refresh_count) 
            && TD(q_ctx).aspreq_data.is_feed_async_ad) {
        CDEBUG_LOG("refresh_count_num[%u] is async_refresh_count, not long tail", 
                refresh_count_num);
        return 0;
    }
    if (refresh_count_num >= long_tail_refresh_count) {
        CDEBUG_LOG("refresh_count_num[%u] is no less than long_tail_refresh_count[%u]", 
                refresh_count_num, long_tail_refresh_count);
        return 1;
    }
    return 0;
}

char MAX_CTRQ_DICT[] = "max_ctrq_control";
static void check_on_abnormal_ctrq(uint32_t src_id, advt_data_t* adv, float coef) {
    if (coef < 0) {
        return;
    }
    const feed::feedas::new_dict::z::MaxCtrqDict::V* max_ctrq_ptr = NULL;
    if ((max_ctrq_ptr = MaxCtrqDict::seek("ctrq", adv->unit_id)) != NULL) {
        adv->max_ctrq = max_ctrq_ptr->q();
    }
    adv->max_ctrq *= coef;
    if (adv->max_ctrq != 0 && adv->orig_ctrq > adv->max_ctrq) {
        CDEBUG_LOG("adv[%lu] orig_ctrq[%u] over max_ctrq[%u]", 
                          adv->idea_id, adv->orig_ctrq, adv->max_ctrq);
        adv->ctrq = adv->max_ctrq;
    }
}

// 鎻掑叆title淇℃伅
int program_idea_assign_title_info(
        advt_data_t* new_adv,
        uint64_t title_sign) {
    if (new_adv == NULL) {
        return -1;
    }
    if (new_adv->program_title_map.find(title_sign) == 
            new_adv->program_title_map.end()) {
        return -1;
    }
    adrest_program_info_t& program_info = new_adv->program_title_map[title_sign];
    if (program_info.content.empty()) {
        return -1;
    }
    new_adv->title = program_info.content[0].c_str();
    CDEBUG_LOG("ideaid[%lu] title_sign[%lu] before replace", new_adv->idea_id, new_adv->title_sign);
    new_adv->title_sign = title_sign;
    CDEBUG_LOG("ideaid[%lu] title_sign[%lu] after replace", new_adv->idea_id, new_adv->title_sign);
    CDEBUG_LOG("ideaid[%lu] title_id[%lu] before replace", new_adv->idea_id, new_adv->program_title_id);
    new_adv->program_title_id = program_info.element_id;
    CDEBUG_LOG("ideaid[%lu] title_id[%lu] after replace", new_adv->idea_id, new_adv->program_title_id);
    
    return 0;
}

// 鎻掑叆瑙嗛淇℃伅
int program_idea_assign_video_info(
        advt_data_t* adv_data,
        uint64_t video_sign,
        uint32_t mt_id) {
    CHECK_STAT(adv_data != NULL, -1, "adv is null");

    if (adv_data->program_video_map.find(video_sign) ==
            adv_data->program_video_map.end()) {
        return -1;
    }
    adrest_program_info_t& program_info =
        adv_data->program_video_map[video_sign];
    try {
        uint32_t content_size = program_info.content.size();
        if (content_size != 4) {
            CWARNING_LOG("adv[%lu] video material[%u] size error!", adv_data->idea_id, content_size);
            return -1;
        }

        adv_data->program_video_id = program_info.element_id;
        CDEBUG_LOG("select video success, video_id[%lu]",
                program_info.element_id);

        adv_data->pro_pic.clear();
        adv_data->pro_pic.push_back(program_info.content[2]);
        adv_data->program_video_sign = video_sign;
        adv_data->video_sign = video_sign;
            
        if (g_switches_on(prog_idea_fix_video_frame_csid64)) {
            // 瑙嗛灏侀潰甯sid64淇锛堢▼搴忓寲鍒涙剰涓€闃舵灏侀潰甯т负棣栧紶鍥撅級
            if (program_info.frame_csid.size() > 0) {
                adv_data->pic_csid64.clear();
                uint64_t frame_csid = csid_to_uint64(program_info.frame_csid[0]);
                adv_data->pic_csid64.push_back(frame_csid);
                CDEBUG_LOG("prog adv[%lu] assign video frame_csid[%lu]", adv_data->idea_id, frame_csid);
            }
        }

        adv_data->pro_video.clear();
        adv_data->pro_video.push_back(program_info.content[0]);
        adv_data->pro_video.push_back(program_info.content[1]);
        adv_data->pro_video.push_back(program_info.content[2]);
        adv_data->pro_video.push_back(program_info.content[3]);
        CDEBUG_LOG("ideaid[%lu] select video success, video_url[%s] video_id[%s] poster_url[%s] duration[%s]",
                adv_data->idea_id, program_info.content[0].c_str(), program_info.content[1].c_str(),
                program_info.content[2].c_str(), program_info.content[3].c_str());
        adv_data->mt_id = mt_id;

        // archi_tag
        if (g_switches_on(program_architecture_master_base)) {
            adv_data->archi_tag = program_info.archi_tag;
            CDEBUG_LOG("adv[%lu] set archi_tag[%d] by ee", adv_data->idea_id, adv_data->archi_tag);
        }
    } catch (...) {
        return -1;
    }

    return 0;
}

// 鑾峰彇鍗曞浘鐨剈rl锛岀敤浜庢瀯閫犵殑涓夊浘
std::string program_idea_get_sig_pic_url(
        advt_data_t* adv_data,
        std::string pic_sign) {
    CHECK_STAT(adv_data != NULL, "", "adv is NULL!");
    
    if (adv_data->program_csid_map.find(pic_sign) == 
        adv_data->program_csid_map.end()) {
        return "";
    }
    adrest_program_info_t& program_info = adv_data->program_csid_map[pic_sign];
    CHECK_STAT(program_info.content.size() == 1, "", "content size error");
    
    return program_info.content[0];
}

// 鑾峰彇鍗曞浘鐨別lement_id锛岀敤浜庢瀯閫犵殑涓夊浘
uint64_t program_idea_get_sig_pic_id(
        advt_data_t* adv_data,
        std::string pic_sign) {
    CHECK_STAT(adv_data != NULL, 0, "adv is NULL!");

    if (adv_data->program_csid_map.find(pic_sign) == 
        adv_data->program_csid_map.end()) {
        return 0;
    }
    adrest_program_info_t& program_info = adv_data->program_csid_map[pic_sign];
    
    return program_info.element_id;
}

// 鎻掑叆鍥剧墖淇℃伅
int program_idea_assign_pic_info(
        advt_data_t* adv_data,
        std::string pic_sign,
        uint32_t mt_id) {
    CHECK_STAT(adv_data != NULL, -1, "adv is NULL!");

    if (adv_data->program_csid_map.find(pic_sign) ==
        adv_data->program_csid_map.end()) {
        return -1;
    }
    adrest_program_info_t& program_info = adv_data->program_csid_map[pic_sign];
    try {
        if (program_info.content.empty()) {
            return -1;
        }

        // content
        adv_data->program_pic_id.clear();
        if (program_info.etype != MULTI_PIC){
            adv_data->pro_pic.assign(
                    program_info.content.begin(), program_info.content.end());
            adv_data->program_pic_id.push_back(program_info.element_id);
            CDEBUG_LOG("adv[%lu] insert elementid[%lu]",
                    adv_data->idea_id, program_info.element_id);
        }

        // pic_csid64
        adv_data->pic_csid64.clear();
        if (program_info.etype == MULTI_PIC) {
            adv_data->pro_pic.clear();
        }
        uint32_t csid_size = program_info.pic_csid.size();
        for (uint32_t csid_idx = 0; csid_idx < csid_size; ++csid_idx) {
            uint64_t csid = csid_to_uint64(program_info.pic_csid[csid_idx]);
            adv_data->pic_csid64.push_back(csid);
            CDEBUG_LOG("ideaid[%lu] insert csid64[%lu]", adv_data->idea_id, csid);
            // 鐢卞崟鍥炬嫾鎴愮殑涓夊浘
            if (program_info.etype == MULTI_PIC) {
                std::string url = program_idea_get_sig_pic_url(adv_data, program_info.pic_csid[csid_idx]);
                uint64_t pic_id = program_idea_get_sig_pic_id(adv_data, program_info.pic_csid[csid_idx]);
                if (url.compare("") == 0) {
                    return -1;
                }
                adv_data->pro_pic.push_back(url);
                adv_data->program_pic_id.push_back(pic_id);
            }
        }

        // mt_id
        adv_data->mt_id = mt_id;
        adv_data->prog_csid = pic_sign;
        CDEBUG_LOG("adv[%lu] mt_id[%u]", adv_data->idea_id, adv_data->mt_id);

        if (g_switches_on(add_picset_info_ee) && program_info.etype == PIC_SET) {
            adv_data->is_picture_set = true;
            CDEBUG_LOG("adv[%lu] is a set pic and etype[%u]",
                adv_data->idea_id, program_info.etype);
        } else if (program_info.etype != PIC_SET) {
            adv_data->is_picture_set = false;
            CDEBUG_LOG("adv[%lu] is not a set pic and etype[%u]",
                adv_data->idea_id, program_info.etype);
        }

        // archi_tag
        if (g_switches_on(program_architecture_master_base)) {
            adv_data->archi_tag = program_info.archi_tag;
            CDEBUG_LOG("adv[%lu] set archi_tag[%d] by ee", adv_data->idea_id, adv_data->archi_tag);
        }
    } catch (...) {
        return -1;
    }

    return 0;
}

// 绋嬪簭鍖栧垱鎰忓～鍏呯墿鏂?
int program_idea_assign_material_info(
        QueryContext* q_ctx, 
        advt_data_t* adv_data, 
        prog_material_comb_t& comb_info, 
        uint32_t src_id,
        uint32_t prog_strategy_flag) {
    CHECK_STAT(q_ctx != NULL && adv_data != NULL, -1, "q_ctx or adv id null");
    
    if (program_idea_assign_title_info(adv_data, comb_info.title_sign) == -1) {
        CDEBUG_LOG("adv[%lu] assign title info error!", adv_data->idea_id);
        return -1;
    }

    CDEBUG_LOG("adv[%lu] ori_program_strategy[%u]", adv_data->idea_id, adv_data->program_strategy);
    adv_data->program_strategy = prog_strategy_flag;
    CDEBUG_LOG("adv[%lu] program_strategy[%u]", adv_data->idea_id, adv_data->program_strategy);
    
    if (is_video_mtid(comb_info.mt_id)) {
        if (program_idea_assign_video_info(adv_data, comb_info.video_sign, comb_info.mt_id) == -1) {
            CDEBUG_LOG("adv[%lu] assign video info error!", adv_data->idea_id);
            return -1;
        }
    } else {
        if (program_idea_assign_pic_info(adv_data, comb_info.csid, comb_info.mt_id) == -1) {
            CDEBUG_LOG("adv[%lu] assign csid info error!", adv_data->idea_id);
            return -1;
        }
    }

    CDEBUG_LOG("srcid[%u] adv[%lu] assign material success!", src_id, adv_data->idea_id);
    return 0;
}
//鍒ゆ柇鏄笉鏄▼搴忓寲闈炴硶杞疆鏍峰紡
char PROG_PIC3_NOT_SET_ELEMENTID_DICT[] = "prog_pic3_not_set_elementid_dict";
bool is_prog_illegal_trans(
        QueryContext* q_ctx,
        uint32_t src_id, 
        advt_data_t* adv) {
    CHECK_STAT(q_ctx != NULL && adv != NULL, -1, "q_ctx or adv id null");
    //鍒ゆ柇鏄笉鏄▼搴忓寲澶ц浆灏弒rc涓嬩笉鑳借浆鐨?(鏈夋枃瀛楃湅涓嶆竻绛夋儏鍐?)
    const std::string& prog_pic_big_to_small_srcids = PD()->global_params_conf->prog_pic_big_to_small_srcids();
    if (is_src_in_config(prog_pic_big_to_small_srcids, src_id)
            && (adv->mt_id == APP_DOWNLOAD_LARGE_PIC_STYLENO || adv->mt_id == SB_WAP_BIG_PIC_STYLENO)) {
        if (adv->program_pic_id.size() == 1) {
            uint64_t element_id = adv->program_pic_id[0];
            if (ProgPic3NotSetElementidDict::seek(element_id) == NULL) {
                CDEBUG_LOG("ideaid[%lu] src_id[%u] mt[%u] element_id[%lu] is illegal prog_pic_big_to_small",
                    adv->idea_id, src_id, adv->mt_id, element_id);
                return true;
            }
        }
    }
    CDEBUG_LOG("ideaid[%lu] src_id[%u] mt[%u] is not illegal prog_trans",
        adv->idea_id, src_id, adv->mt_id);
    return false;
}

int prog_idea_mutl_srcid_mt_revise(
        QueryContext* q_ctx,
        uint32_t src_id, 
        advt_data_t* adv) {
    CHECK_STAT(q_ctx != NULL && adv != NULL, -1, "q_ctx or adv id null");
    
    // 鑾峰彇绋嬪簭鍖栧垎srcid鐨刴tid鏀寔鍒楄〃
    std::set<uint32_t> mt_set;
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    CHECK_STAT((PD() != NULL), -1, "PD is null");
    {
        //bes娴侀噺浣跨敤鐧藉悕鍗曡繘琛屽厹搴?
        PD()->get_show_mt_bes(src_id, mt_set, aspreq_data.mt_whitelist);
        CDEBUG_LOG("is bes req use mt_whitelist fill mt_set");
    }
    // 鍒ゆ柇褰撳墠绋嬪簭鍖栧垱鎰忓箍鍛婄殑mtid鏄惁鏄湁鏁坢tid
    if (mt_set.find(adv->mt_id) != mt_set.end() 
            //鍦ㄤ笁杞崟src涓婏紝涓嶆槸绋嬪簭鍖栧鍥?
            && !is_prog_illegal_trans(q_ctx, src_id, adv)) {
        CDEBUG_LOG("srcid[%u] ideaid[%lu] mtid[%u] valid", 
                src_id, adv->idea_id, adv->mt_id);
        return 0;
    }
    
    CDEBUG_LOG("mt replace before, srcid[%u] ideaid[%lu] mt_id[%u]",
            src_id, adv->idea_id, adv->mt_id);
    if (adv->prog_go_fir_stage) {
        // 涓€闃舵闅忔満
        uint32_t comb_len = adv->comb_vec_fir_stage.size();
        for (uint32_t idx = 0; idx < comb_len; ++idx) {
            prog_material_comb_t& comb_info = adv->comb_vec_fir_stage[idx];
            if (mt_set.find(comb_info.mt_id) != mt_set.end()
               && program_idea_assign_material_info(q_ctx, adv, comb_info, 
                   src_id, MULTI_SRC_MT_RESET_STAGE_ONE) == 0) {
                CDEBUG_LOG("random srcid[%u] ideaid[%lu] strategy[%u] mt_id[%u] reset material succeed!",
                        src_id, adv->idea_id, MULTI_SRC_MT_RESET_STAGE_ONE, adv->mt_id);
                //鍦ㄤ笁杞崟src涓婂鏋滃洖鎹炵殑鏄▼搴忓寲濂楀浘璺宠繃
                if (is_prog_illegal_trans(q_ctx, src_id, adv)) {
                    adv->mt_id = adv->ori_mt_id;
                    CDEBUG_LOG("ideaid[%lu] src_id[%u] mt[%u] is_prog_illegal_trans, continue",
                        adv->idea_id, src_id, adv->mt_id);
                    continue;
                }
                if (g_switches_on(add_prog_stage_comb_fix)) {
                    adv->prog_stage_comb = comb_info.stage; 
                }
                if (adv->mt_id == adv->ori_mt_id) {
                    ubmonitor::monitor_record_general_value(q_ctx, 1.0, 
                            "pic_set_revise_fail_num", "program_idea");    
                } else {
                    ubmonitor::monitor_record_general_value(q_ctx, 0.0, 
                            "pic_set_revise_fail_num", "program_idea");
                }
                return 0;
            }
        }
        comb_len = adv->comb_vec_sec_stage.size();
        for (uint32_t idx = 0; idx < comb_len; ++idx) {
            prog_material_comb_t& comb_info = adv->comb_vec_sec_stage[idx];
            if (mt_set.find(comb_info.mt_id) != mt_set.end()
               && program_idea_assign_material_info(q_ctx, adv, comb_info, 
                   src_id, MULTI_SRC_MT_RESET_STAGE_TWO) == 0) {
                CDEBUG_LOG("random srcid[%u] ideaid[%lu] strategy[%u] mt_id[%u] reset material succeed!",
                        src_id, adv->idea_id, MULTI_SRC_MT_RESET_STAGE_TWO, adv->mt_id);
                //鍦ㄤ笁杞崟src涓婂鏋滃洖鎹炵殑鏄▼搴忓寲濂楀浘璺宠繃
                if (is_prog_illegal_trans(q_ctx, src_id, adv)) {
                    adv->mt_id = adv->ori_mt_id;
                    CDEBUG_LOG("ideaid[%lu] src_id[%u] mt[%u] is_prog_illegal_trans, continue",
                        adv->idea_id, src_id, adv->mt_id);
                    continue;
                }
                if (g_switches_on(add_prog_stage_comb_fix)) {
                    adv->prog_stage_comb = comb_info.stage;
                }
                if (adv->mt_id == adv->ori_mt_id) {
                    ubmonitor::monitor_record_general_value(q_ctx, 1.0, 
                            "pic_set_revise_fail_num", "program_idea");    
                } else {
                    ubmonitor::monitor_record_general_value(q_ctx, 0.0, 
                            "pic_set_revise_fail_num", "program_idea");
                }
                return 0;
            }
        }
    } else {
        // 浜岄樁娈典紭閫?
        uint32_t comb_len = adv->comb_vec_sec_stage.size();
        for (uint32_t idx = 0; idx < comb_len; ++idx) {
            prog_material_comb_t& comb_info = adv->comb_vec_sec_stage[idx];
            if (mt_set.find(comb_info.mt_id) != mt_set.end()
               && program_idea_assign_material_info(q_ctx, adv, comb_info, 
                   src_id, MULTI_SRC_MT_RESET_STAGE_TWO) == 0) {
                CDEBUG_LOG("opt srcid[%u] ideaid[%lu] strategy[%u] mt_id[%u] reset material succeed!",
                        src_id, adv->idea_id, MULTI_SRC_MT_RESET_STAGE_TWO, adv->mt_id);
                //鍦ㄤ笁杞崟src涓婂鏋滃洖鎹炵殑鏄▼搴忓寲濂楀浘璺宠繃
                if (is_prog_illegal_trans(q_ctx, src_id, adv)) {
                    adv->mt_id = adv->ori_mt_id;
                    CDEBUG_LOG("ideaid[%lu] src_id[%u] mt[%u] is_prog_illegal_trans, continue",
                        adv->idea_id, src_id, adv->mt_id);
                    continue;
                }
                if (g_switches_on(add_prog_stage_comb_fix)) {
                    adv->prog_stage_comb = comb_info.stage; 
                }
                if (adv->mt_id == adv->ori_mt_id) {
                    ubmonitor::monitor_record_general_value(q_ctx, 1.0, 
                            "pic_set_revise_fail_num", "program_idea");    
                } else {
                    ubmonitor::monitor_record_general_value(q_ctx, 0.0, 
                            "pic_set_revise_fail_num", "program_idea");
                }
                return 0;
            }
        }
        comb_len = adv->comb_vec_fir_stage.size();
        for (uint32_t idx = 0; idx < comb_len; ++idx) {
            prog_material_comb_t& comb_info = adv->comb_vec_fir_stage[idx];
            if (mt_set.find(comb_info.mt_id) != mt_set.end()
               && program_idea_assign_material_info(q_ctx, adv, comb_info, 
                   src_id, MULTI_SRC_MT_RESET_STAGE_ONE) == 0) {
                CDEBUG_LOG("opt srcid[%u] ideaid[%lu] strategy[%u] mt_id[%u] reset material succeed!",
                        src_id, adv->idea_id, MULTI_SRC_MT_RESET_STAGE_ONE, adv->mt_id);
                //鍦ㄤ笁杞崟src涓婂鏋滃洖鎹炵殑鏄▼搴忓寲濂楀浘璺宠繃
                if (is_prog_illegal_trans(q_ctx, src_id, adv)) {
                    adv->mt_id = adv->ori_mt_id;
                    CDEBUG_LOG("ideaid[%lu] src_id[%u] mt[%u] is_prog_illegal_trans, continue", 
                        adv->idea_id, src_id, adv->mt_id);
                    continue;
                }
                if (g_switches_on(add_prog_stage_comb_fix)) {
                    adv->prog_stage_comb = comb_info.stage; 
                }
                if (adv->mt_id == adv->ori_mt_id) {
                    ubmonitor::monitor_record_general_value(q_ctx, 1.0, 
                            "pic_set_revise_fail_num", "program_idea");    
                } else {
                    ubmonitor::monitor_record_general_value(q_ctx, 0.0, 
                            "pic_set_revise_fail_num", "program_idea");
                }
                return 0;
            }
        }
    }
    
    if (adv->mt_id == adv->ori_mt_id) {
        ubmonitor::monitor_record_general_value(q_ctx, 1.0, 
                "pic_set_revise_fail_num", "program_idea");    
    } else {
        ubmonitor::monitor_record_general_value(q_ctx, 0.0, 
                "pic_set_revise_fail_num", "program_idea");
    }
    return 0;
}

// 澶氭暟鎹簮鐗╂枡鏍峰紡淇
// this plugin cannot be use in prog_super_framework
int mt_revise_multi_src(QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
            void* extra_params, int run_level) {
    CHECK_STAT((advlist != NULL && params != NULL),
            -1, "advlist or params is null");

    // seek src_id
    uint32_t src_id = 0;
    //浣跨敤run_level鏉ヨ幏鍙杝rcid,鎻掍欢鑳藉湪gid鍜屽骞垮憡浣嶉槦鍒椾袱绉嶇骇鍒嚜閫傚簲
    src_id = get_src_by_run_level(q_ctx, gid, run_level);

    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
        advt_data_t* adv = *iter;
        CDEBUG_LOG("process srcid[%u] ideaid[%lu] mtid[%u]", 
                src_id, adv->idea_id, adv->mt_id);
        if (g_switches_on(prog_idea_mutl_srcid_mt_revise)
           && adv->is_program_idea
           && TD(q_ctx).program_idea_mt_revise_valid_srcid_set.find(src_id) 
                != TD(q_ctx).program_idea_mt_revise_valid_srcid_set.end()) {
            // 绋嬪簭鍖栧垱鎰忓鏁版嵁婧愮墿鏂欐牱寮忎慨姝ｏ紝鏍峰紡銆佺墿鏂欑浉鍏砪trq璋冩暣鍦ㄦ涔嬪悗
            prog_idea_mutl_srcid_mt_revise(q_ctx, src_id, adv);
        }
    }

    return 0;
}

float set_video_adjust_ratio(const PluginParams* params, 
        float union_video_adjust_ratio) {

    // 鍒嗕笁妗ｇ郴鏁拌绠?
    float video_support_ratio_use_thr = 1.0;
    if (union_video_adjust_ratio < params->video_adjust_low_thr()) {
        video_support_ratio_use_thr = params->video_adjust_low_rate();
    } else if (union_video_adjust_ratio < params->video_adjust_high_thr()) {
        video_support_ratio_use_thr = params->video_adjust_mid_rate();
    } else {
        video_support_ratio_use_thr = params->video_adjust_high_rate();
    }
    video_support_ratio_use_thr = (video_support_ratio_use_thr > 1e-6) ? 
            video_support_ratio_use_thr : 1.0;
    CDEBUG_LOG("set_video_adjust_ratio, union_video_adjust_ratio[%f] video_support_ratio_use_thr[%f]",
            union_video_adjust_ratio, video_support_ratio_use_thr);

    return video_support_ratio_use_thr;
}

char BES_CTRQ_CALIBRATE_DICT[] = "bes_ctrq_calibrate_dict";
int adj_search(const uint32_t cmatch, const uint64_t key,
    const uint64_t level, const std::string& tu, const uint32_t cache_adv_flag, float* x) {
    CDEBUG_LOG("run adj_search");
    const feed::feedas::new_dict::z::BesCtrqCalibrateDict::V* dict_obj_ptr = NULL;
    if ((dict_obj_ptr = BesCtrqCalibrateDict::seek(cmatch, key, level, tu.c_str(), cache_adv_flag)) == NULL) {
        CDEBUG_LOG("Dict bes_ctrq_calibrate_dict cannot find "
            "cmatch[%u], key[%lu], level[%u], tu[%s], cache_adv_flag[%u], x[%f]",
            cmatch, key, level, tu.c_str(), cache_adv_flag, *x);
        return 1;
    }
    uint32_t bin_num = dict_obj_ptr->bucket_item_size();
    
    for (uint32_t i = 0; i < bin_num; ++i) {
        const auto& bucket = dict_obj_ptr->bucket_item(i);
        if (*x < bucket.left()) {
            CDEBUG_LOG("Dict bes_ctrq_calibrate_dict "
                "cmatch[%u], key[%lu], level[%u], tu[%s], cache_adv_flag[%u], bin_idx[%u], x[%f],"
                " x less than inner lowest bound:%f",
                cmatch, key, level, tu.c_str(), cache_adv_flag, i, *x, bucket.left());
            return -1;
        }
        if (*x < bucket.right()) {
            float cali_x = bucket.a() * (*x) + bucket.b();
            CDEBUG_LOG("Dict bes_ctrq_calibrate_dict "
                "cmatch[%u], key[%lu], level[%u], tu[%s], cache_adv_flag[%u], bin_idx[%u], x[%f],"
                " x range found, a[%f], b[%f], cali_x[%f]",
                cmatch, key, level, tu.c_str(), cache_adv_flag, i, *x, 
                bucket.a(), bucket.b(), cali_x);
            *x = cali_x;
            return 0;
        }
    }
    CDEBUG_LOG("Dict bes_ctrq_calibrate_dict "
                     "cmatch[%u], key[%lu], level[%u], tu[%s], x[%f], cache_adv_flag[%u]"
                     " not in range bound",
                     cmatch, key, level, tu.c_str(), cache_adv_flag, *x);
    return -1;
}

int besctrq_calibrate(QueryContext* q_ctx, advt_data_t* adv) {
    CHECK_STAT((adv != NULL && q_ctx != NULL),
            -1, "adv or q_ctx is null");
    
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    uint32_t cmatch = aspreq_data.cmatch[0];
    std::string tu_id = aspreq_data.chargelog[0].tu;
    
    uint32_t userid = adv->user_id;
    uint64_t planid = adv->plan_id;
    uint64_t unitid = adv->unit_id;
    uint32_t cache_adv_flag = 0;
    int res = 0;
#define SEARCH(key, level, tu, cache_adv_flag, ctrq) do \
    { \
        res = 0; \
        int ret = adj_search(cmatch, key, level, tu, cache_adv_flag, &ctrq); \
        if (ret == 1) { \
            ret = adj_search(cmatch, key, level, "0", cache_adv_flag, &ctrq); \
        } \
        if (ret == 0) { \
            res = 0; \
            break; \
        } \
        res = 1; \
    } while(0)

#define CHECK_RES \
            if (res == 0) { \
                float truncate_fctrq = min(max(fctrq, float(0.0)), float(1.0)); \
                adv->ctrq = truncate_fctrq * Q_FACTOR; \
                CDEBUG_LOG("after calibration adv[%u], camtch[%u], tu_id[%s], user_id[%lu], unit_id[%lu], fctrq[%f], truncate_fctrq[%f], ctrq[%u], cache_adv_flag[%u]", \
                adv->idea_id, cmatch, tu_id.c_str(), adv->user_id, adv->unit_id, fctrq, truncate_fctrq, adv->ctrq, cache_adv_flag); \
                return 0; \
            }
        
    float fctrq = float(adv->ctrq) / Q_FACTOR;
    
    CDEBUG_LOG("before calibration adv[%u], cmatch[%u], tu_id[%s], user_id[%lu], unit_id[%lu], fctrq[%f], is_bes_cache_adv[%u]",
        adv->idea_id, cmatch, tu_id.c_str(), adv->user_id, adv->unit_id, fctrq, adv->is_bes_cache_adv);
    
    if (adv->is_bes_cache_adv) {
        cache_adv_flag = 1;
    } else {
        cache_adv_flag = 0;
    }

    if (g_switches_on(change_cache_adv_flag_in_low_epvq)
        && g_switches_on(predictor_degraded_by_epvq) 
        && TD(q_ctx).elastic_manager.get_predictor_switch(ELASTIC_CONTROL_PREDICTOR::CTRQ_MODULE) 
                == ELASTIC_CONTROL_PREDICTOR_SWITCH::NOT_REQUEST) {
        cache_adv_flag += 10; 
        CDEBUG_LOG("change cache_adv_flag to [%d]", cache_adv_flag);
    }

    if (g_switches_on(ctrq_calibrate_support_mining_type)){
        uint32_t mining_type = adv->mining_type;
        CDEBUG_LOG("start ctrq calibration support mining_type[%u]", adv->mining_type);
        
        // tu - unitid - mining_type
        SEARCH(unitid, 7, tu_id, mining_type, fctrq);
        CHECK_RES;

        // tu - userid - mining_type
        SEARCH(userid, 6, tu_id, mining_type, fctrq);
        CHECK_RES;

        // tu - mining_type
        SEARCH(0, 5, tu_id, mining_type, fctrq);
        CHECK_RES;
    }

    // unitid is level 4
    SEARCH(unitid, 4, tu_id, cache_adv_flag, fctrq);
    CHECK_RES;

    // planid is level 3
    SEARCH(planid, 3, tu_id, cache_adv_flag, fctrq);
    CHECK_RES;

    // userid is level 2
    SEARCH(userid, 2, tu_id, cache_adv_flag, fctrq);
    CHECK_RES;
    
    // cmatch default value 0
    SEARCH(0, 0, tu_id, cache_adv_flag, fctrq);
    CHECK_RES;

#undef CHECK_RES
#undef SEARCH
    return 0;
}

char BES_EPLAY_CONVQ_CALIBRATE_DICT[] = "bes_eplay_convq_calibrate_dict";
int bes_eplay_convq_adjust_search(uint32_t cmatch, const char* flow_type, 
        uint32_t id_dim, uint64_t ad_id, uint32_t ad_tag, uint32_t* eplay_convq) {
    CDEBUG_LOG("before cmatch[%u] flow_type[%s] id_dim[%u] ad_id[%lu] ad_tag[%u] eplay_convq[%u]",
        cmatch, flow_type, id_dim, ad_id, ad_tag, *eplay_convq);
    const auto* ptr = BesEplayConvqCalibrateDict::seek(cmatch, flow_type, id_dim, ad_id, ad_tag);
    if (ptr == nullptr) {
        CDEBUG_LOG("BesEplayConvqCalibrateDict cannot find "
            "cmatch[%u], flow_type[%s], id_dim[%u], ad_id[%lu], ad_tag[%u]",
            cmatch, flow_type, id_dim, ad_id, ad_tag);
        return -1;
    }

    // 左闭右开的区间，一旦查到该广告，就不应该出现继续向上层查询的情况，
    // 不应该发生unit纬度查到但是没有对应的处理逻辑，在plan维度可以处理的情况，
    // 高层级配置应该下放到低层级，减少查询次数
    uint32_t bin_num = ptr->bucket_item_size();
    for (uint32_t i = 0; i < bin_num; ++i) {
        const auto& bucket = ptr->bucket_item(i);
        if (*eplay_convq < bucket.left()) {
            CDEBUG_LOG("BesEplayConvqCalibrateDict "
                "cmatch[%u], flow_type[%s], id_dim[%u], ad_id[%lu], ad_tag[%u], bin_idx[%u], "
                "eplay_convq[%u] less than left[%u]",
                cmatch, flow_type, id_dim, ad_id, ad_tag, i, *eplay_convq, bucket.left());
            return 0;
        } else if (*eplay_convq >= bucket.right()) {
            CDEBUG_LOG("BesEplayConvqCalibrateDict "
                "cmatch[%u], flow_type[%s], id_dim[%u], ad_id[%lu], ad_tag[%u], bin_idx[%u], "
                "eplay_convq[%u] greater than right[%u]",
                cmatch, flow_type, id_dim, ad_id, ad_tag, i, *eplay_convq, bucket.right());
            continue;
        }

        CDEBUG_LOG("cali a[%f], b[%f]", bucket.a(), bucket.b());
        *eplay_convq = uint32_t(bucket.a() * (*eplay_convq) + bucket.b());
        break;
    }

    CDEBUG_LOG("after cmatch[%u] flow_type[%s] id_dim[%u] ad_id[%lu] ad_tag[%u] eplay_convq[%u]",
        cmatch, flow_type, id_dim, ad_id, ad_tag, *eplay_convq);
 
    return 0;
}

int bes_eplay_convq_calibrate(QueryContext* q_ctx, const char* bes_level, advt_data_t* adv) {
    CHECK_STAT((adv != nullptr && q_ctx != nullptr),
            -1, "adv or q_ctx is null");

    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    uint32_t cmatch = aspreq_data.cmatch[0];
    const char* charge_name = aspreq_data.charge_name;
    const char* tu = aspreq_data.chargelog[0].tu;
    uint32_t userid = adv->user_id;
    uint64_t planid = adv->plan_id;
    uint64_t unitid = adv->unit_id;
    uint32_t ad_tag = 0;
    if (g_switches_on(bes_eplay_convq_calibrate_of_cache) && adv->is_bes_cache_adv) {
        ad_tag = 1;
    }

    if (g_switches_on(bes_eplay_convq_calibrate_by_tu) && 
            (bes_eplay_convq_adjust_search(cmatch, tu, UNITID_DIM_NEW, unitid, ad_tag, &(adv->eplay_convq)) == 0 
            || bes_eplay_convq_adjust_search(cmatch, tu, PLANID_DIM_NEW, planid, ad_tag, &(adv->eplay_convq)) == 0 
            || bes_eplay_convq_adjust_search(cmatch, tu, USERID_DIM_NEW, userid, ad_tag, &(adv->eplay_convq)) == 0 
            || bes_eplay_convq_adjust_search(cmatch, tu, 0, 0, ad_tag, &(adv->eplay_convq)) == 0)) {
        return 0;
    }

    if (g_switches_on(bes_eplay_convq_calibrate_by_charge_name) && 
            (bes_eplay_convq_adjust_search(cmatch, charge_name,  UNITID_DIM_NEW, unitid, ad_tag, &(adv->eplay_convq)) == 0 
            || bes_eplay_convq_adjust_search(cmatch, charge_name, PLANID_DIM_NEW, planid, ad_tag, &(adv->eplay_convq)) == 0 
            || bes_eplay_convq_adjust_search(cmatch, charge_name, USERID_DIM_NEW, userid, ad_tag, &(adv->eplay_convq)) == 0 
            || bes_eplay_convq_adjust_search(cmatch, charge_name, 0, 0, ad_tag, &(adv->eplay_convq)) == 0)) {
        return 0;
    }

    if (g_switches_on(bes_eplay_convq_calibrate_by_bes_level) && 
            (bes_eplay_convq_adjust_search(cmatch, bes_level, UNITID_DIM_NEW, unitid, ad_tag, &(adv->eplay_convq)) == 0 
            || bes_eplay_convq_adjust_search(cmatch, bes_level, PLANID_DIM_NEW, planid, ad_tag, &(adv->eplay_convq)) == 0 
            || bes_eplay_convq_adjust_search(cmatch, bes_level, USERID_DIM_NEW, userid, ad_tag, &(adv->eplay_convq)) == 0 
            || bes_eplay_convq_adjust_search(cmatch, bes_level, 0, 0, ad_tag, &(adv->eplay_convq)) == 0)) {
        return 0;
    }

    return 1;
}

char WIFI_MT_TRADE_ADJUST_CTRQ[] = "wifi_mt_trade_adjust_ctrq";
char PG_CTRQ_CORRECT_RATIO_DICT[] = "pg_ctrq_correct_ratio_dict";
char CTRQ_SUPPORT_DICT[] = "ctrq_support_dict";
char GAME_SUPPORT_ADJUST_CTRQ_DICT[] = "game_support_adjust_ctrq_dict";
char SPECIAL_USERID_INCREASE_PERMEABILITY_DICT[] = "special_userid_increase_permeability_dict";
char CALIBRATE_CTRQ_DICT[] = "calibrate_ctrq_dict";
char BES_FEEDBACK_MAX_CTRQ_DICT[] = "bes_feedback_max_ctrq_dict";
char ECOM_CPC_PRICE_RATIO_DICT_NEW[] = "ecom_cpc_price_ratio_dict_new";
int transfer_ratio(QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
            void* extra_params, int run_level) {

    CHECK_STAT((advlist != NULL && params != NULL),
            -1, "advlist or params is null");

    // seek transfer_ratio
    uint32_t src_id = 0;
    //浣跨敤run_level鏉ヨ幏鍙杝rcid,鎻掍欢鑳藉湪gid鍜屽骞垮憡浣嶉槦鍒椾袱绉嶇骇鍒嚜閫傚簲
    src_id = get_src_by_run_level(q_ctx, gid, run_level);

    float transfer_ratio = params->transfer_ratio();
    if (transfer_ratio < 1e-6) {
        transfer_ratio = 1.0;
    }
    CDEBUG_LOG("src_id[%u] transfer_ratio conf[%f] final[%f]",
        src_id, params->transfer_ratio(), transfer_ratio);
        
    // live ads monitor
    uint32_t live_ads_ctrq_support_adv_num = 0;
    uint32_t live_ads_cpmthr_support_adv_num = 0;
    uint32_t live_ads_ctrthr_support_adv_num = 0;
    uint32_t live_ads_minbid_support_adv_num = 0;
    float live_ads_ctrq_support_ratio_sum = 0.0;
    float live_ads_cpmthr_support_ratio_sum = 0.0;
    float live_ads_ctrthr_support_ratio_sum = 0.0;
    float live_ads_minbid_support_ratio_sum = 0.0;

    // ecom cpc ads monitor
    uint32_t ecom_cpc_ctrq_support_adv_num = 0;
    uint32_t ecom_cpc_cpmthr_support_adv_num = 0;
    uint32_t ecom_cpc_ctrthr_support_adv_num = 0;
    uint32_t ecom_cpc_minbid_support_adv_num = 0;
    float ecom_cpc_ctrq_support_ratio_sum = 0.0;
    float ecom_cpc_cpmthr_support_ratio_sum = 0.0;
    float ecom_cpc_ctrthr_support_ratio_sum = 0.0;
    float ecom_cpc_minbid_support_ratio_sum = 0.0;

    float max_ctrq_adust_ratio = PD()->global_params_conf->max_ctrq_adust_ratio();
    float min_ctrq_adust_ratio = PD()->global_params_conf->min_ctrq_adust_ratio();
    float max_cpm_thr_ratio = PD()->global_params_conf->max_cpm_thr_ratio();
    float min_cpm_thr_ratio = PD()->global_params_conf->min_cpm_thr_ratio();
    float max_minbid_ratio = PD()->global_params_conf->max_minbid_ratio();
    float min_minbid_ratio = PD()->global_params_conf->min_minbid_ratio();
    float max_ctr_thr_ratio = PD()->global_params_conf->max_ctr_thr_ratio();
    float min_ctr_thr_ratio = PD()->global_params_conf->min_ctr_thr_ratio();
    
    const std:: string& livevideo_transtype_list = PD()->global_params_conf->unified_feedroiq_livevideo_transtype_list();
    const std:: string& duxiaodian_ads_transtype_list = PD()->global_params_conf->duxiaodian_ads_transtype_list();

    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    const char* tu = aspreq_data.chargelog[0].tu;
    const uint32_t MAX_BES_LEVEL_LEN = 16;
    char bes_level[MAX_BES_LEVEL_LEN] = {0};
    snprintf(bes_level, MAX_BES_LEVEL_LEN, "%u", aspreq_data.bes_stra.bes_level);

    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
        advt_data_t* adv = *iter;
        if (adv->charge_mode == 4 && g_switches_on(ocpm_check_abnormal_ctrq)) {
            adv->max_ctrq = params->default_max_ctrq();
            check_on_abnormal_ctrq(src_id, adv, params->ocpm_max_ctrq_coef());
        }
        
        uint64_t user_id = adv->user_id;
        CDEBUG_LOG("enable bes feedback max ctrq");
        CDEBUG_LOG("bes feedback ctrq tu[%s] user_id[%u] orig_ctrq[%u] ctrq[%u]",\
                tu, user_id, adv->orig_ctrq, adv->ctrq);
        const feed::feedas::new_dict::z::BesFeedbackMaxCtrqDict::V* bes_feedback_max_ctrq_dict_ptr = NULL;
        if ((bes_feedback_max_ctrq_dict_ptr = BesFeedbackMaxCtrqDict::seek(tu, user_id)) != NULL) {
            adv->max_ctrq = bes_feedback_max_ctrq_dict_ptr->ctrq();
            CDEBUG_LOG("bes feedback max ctrq tu[%s] user_id[%u] max_ctrq[%u]", tu, user_id, adv->max_ctrq);
        } else if ((bes_feedback_max_ctrq_dict_ptr = BesFeedbackMaxCtrqDict::seek(
                    tu, 0)) != NULL) {
            adv->max_ctrq = bes_feedback_max_ctrq_dict_ptr->ctrq();
            CDEBUG_LOG("bes feedback max ctrq tu[%s] user_id[%u] max_ctrq[%u]", tu, 0, adv->max_ctrq);
        }
        if (adv->max_ctrq != 0 && adv->orig_ctrq > adv->max_ctrq) {
            adv->ctrq = adv->max_ctrq;
            CDEBUG_LOG("replace ctrq with max_ctrq tu[%s] user_id[%u] orig_ctrq[%u] ctrq[%u] max_ctrq[%u]",\
                    tu, user_id, adv->orig_ctrq, adv->ctrq, adv->max_ctrq);
        }
        
        adv->transfer_ratio = transfer_ratio;
        float q_value_tmp = (float)adv->orig_ctrq / Q_FACTOR;
        float transfer_q =  
            q_value_tmp / (q_value_tmp + adv->transfer_ratio * (1 - q_value_tmp));
        adv->ctrq = (uint32_t)(transfer_q * Q_FACTOR);
        CDEBUG_LOG("exe simulation update");
        
        // fix abnormal asq value, please not add new change adv->ctrq before these place
        uint32_t abnormal_q_value = PD()->global_params_conf->abnormal_q_value();
        if (g_switches_on(enable_change_abnormal_q) && adv->orig_ctrq >= abnormal_q_value) {
            uint32_t fixed_asq_value = PD()->global_params_conf->fixed_asq_value();
            CDEBUG_LOG("before fixed adv->ctrq:%u fixed_asq_value:%u", adv->ctrq, fixed_asq_value);
            adv->ctrq = fixed_asq_value;
            CDEBUG_LOG("after fixed adv->ctrq:%u fixed_asq_value:%u", adv->ctrq, fixed_asq_value);
        }

        // besctrq calibration
        if (g_switches_on(enable_bes_ctrq_calibrate)) {
            besctrq_calibrate(q_ctx, adv);
        }        
        
        if (adv->bid_type == CPV_BID_TYPE) {
            if (params->is_ctrq_as_eplayq()) {
                adv->ctrq = adv->ctrq * params->ctrq_as_eplayq_ratio();
                CDEBUG_LOG("cpvminbid adv:%lu ctrq_as_eplayq_ratio:%f adv->ctrq:%u orig_ctrq:%u",
                        adv->idea_id, params->ctrq_as_eplayq_ratio(), adv->ctrq, adv->orig_ctrq);
            } else if (params->is_cpv_use_eplayq()) {
                adv->ctrq = adv->eplayq;
                CDEBUG_LOG("cpvminbid adv:%lu is_cpv_use_eplayq:%u adv->ctrq:%u orig_ctrq:%u",
                        adv->idea_id, params->is_cpv_use_eplayq(), adv->ctrq, adv->orig_ctrq);
            }
        }

        if (g_switches_on(enable_adjust_ctrq_by_eplayq_v3) 
                    && !(adv->bid_type == CPV_BID_TYPE)) {
                uint32_t avg_eplayq = params->avg_eplayq(); 
                if (TD(q_ctx).aspreq_data.nettype == MOB_NET_TYPE_WIFI) {
                    avg_eplayq = params->wifi_avg_eplayq();
                }
                float ori_eplayq_ratio = 1.0; 
                if (adv->is_need_eplayq && adv->eplayq > avg_eplayq 
                        && avg_eplayq > 0) {
                    ori_eplayq_ratio += params->eplayq_weight() * pow(float(adv->eplayq) / avg_eplayq, 
                            params->eplayq_weight_t());
                }
                float eplayq_ratio = std::min(std::max(params->eplayq_ratio_min(), ori_eplayq_ratio),
                        params->eplayq_ratio_max());
                CDEBUG_LOG("before adjust adv[%u] ctrq[%u] orig_ctrq[%u]", 
                        adv->idea_id, adv->ctrq, adv->orig_ctrq);
                if (g_switches_on(enable_video_support)
                        && params->enable_video_support_coe()) {
                    adv->union_eplayq_ratio = eplayq_ratio;
                    CDEBUG_LOG("idea_id[%lu] set union_eplayq_ratio[%f]", adv->idea_id, adv->union_eplayq_ratio);
                } else {
                    adv->ctrq = (uint32_t)((float)adv->ctrq * eplayq_ratio);
                }
                CDEBUG_LOG("after adjust adv[%u] eplayq[%u] ctrq[%u] orig_ctrq[%u] avg_eplayq[%u]"
                        "ori_eplayq_ratio[%.4f] eplayq_ratio[%.4f], params[%0.4f, %0.4f, %0.4f, %0.4f]",
                        adv->idea_id, adv->eplayq, adv->ctrq, adv->orig_ctrq, avg_eplayq,
                        ori_eplayq_ratio, eplayq_ratio,
                        params->eplayq_weight(), params->eplayq_ratio_min(), params->eplayq_ratio_max(),
                        params->eplayq_weight_t());
        }

        // 璋冩暣eplay_convq
        if (adv->is_need_eplay_convq) {
            adv->ori_eplay_convq = adv->eplay_convq;
            if (!g_switches_on(bes_eplay_convq_calibrate) || bes_eplay_convq_calibrate(q_ctx, bes_level, adv) != 0) {
                adv->eplay_convq = (uint32_t)(adv->eplay_convq * params->eplay_convq_w() + params->eplay_convq_b());
                adv->eplay_convq = (uint32_t)pow(adv->eplay_convq, params->eplay_convq_t_value());
            }

            if (g_switches_on(eplay_convq_transfer_bucket)) {
                // 分桶调整q
                for (size_t idx = 0; idx < params->eplay_convq_transfer_bucket_size(); ++idx) {
                    const auto& bucket = params->eplay_convq_transfer_bucket(idx);
                    if (adv->eplay_convq > bucket.eplay_convq_thr()) {
                        CDEBUG_LOG("eplay_convq[%u] eplay_convq_thr[%u] eplay_convq_w[%0.4f] max_eplay_convq[%u]",
                            adv->eplay_convq, bucket.eplay_convq_thr(), bucket.eplay_convq_w(), bucket.max_eplay_convq());
                        adv->eplay_convq = (uint32_t)(adv->eplay_convq * bucket.eplay_convq_w());
                        adv->eplay_convq = std::min(adv->eplay_convq, bucket.max_eplay_convq());
                        break;
                    }
                }
            } else {
                adv->eplay_convq = std::min(adv->eplay_convq, params->max_eplay_convq());
            }
            CDEBUG_LOG("after adjust adv[%u] eplay_convq[%u] ori_eplay_convq[%u] "
                        "eplay_convq_w[%0.4f] eplay_convq_b[%0.4f] eplay_convq_t_value[%0.4f] max_eplay_convq[%u]",
                        adv->idea_id, adv->eplay_convq, adv->ori_eplay_convq, params->eplay_convq_w(), \
                        params->eplay_convq_b(), params->eplay_convq_t_value(), params->max_eplay_convq());

            adv->ori_ceplayq = adv->ceplayq;
            if (g_switches_on(enable_adjust_ceplayq_eplay_convq)) {
                adv->ceplayq = (uint32_t)(adv->ceplayq * params->ceplayq_w() + params->ceplayq_b());
                adv->ceplayq = (uint32_t)pow(adv->ceplayq, params->ceplayq_t_value());
                adv->ceplayq = std::min(adv->ceplayq, params->max_ceplayq());
            }
            CDEBUG_LOG("after adjust adv[%u] ceplayq[%u] ori_ceplayq[%u] "
                        "ceplayq_w[%0.4f] ceplayq_b[%0.4f] ceplayq_t_value[%0.4f] max_ceplayq[%u]",
                        adv->idea_id, adv->ceplayq, adv->ori_ceplayq, params->ceplayq_w(), \
                        params->ceplayq_b(), params->ceplayq_t_value(), params->max_ceplayq());
        }
       
        // 调整eshow_convq
        if (g_switches_on(enable_eshow_convq) && adv->is_need_eshow_convq) {
            adv->ori_eshow_convq = adv->eshow_convq;
            adv->eshow_convq = (uint64_t)(adv->eshow_convq * params->eshow_convq_w() + params->eshow_convq_b());
            adv->eshow_convq = (uint64_t)pow(adv->eshow_convq, params->eshow_convq_t_value());
            adv->eshow_convq = std::min(adv->eshow_convq, (uint64_t)params->max_eshow_convq());
            CDEBUG_LOG("after adjust adv[%lu] eshow_convq[%llu] ori_eshow_convq[%llu] "
                    "eshow_convq_w[%0.4f] eshow_convq_b[%0.4f] eshow_convq_t_value[%0.4f] max_eshow_convq[%llu]",
                    adv->idea_id, adv->eshow_convq, adv->ori_eshow_convq, params->eshow_convq_w(), \
                    params->eshow_convq_b(), params->eshow_convq_t_value(), params->max_eshow_convq());
        }

        if (adv->hit_aid_trade_adjust == 1) {
            if (g_switches_on(enable_video_support)
                    && params->enable_video_support_coe()) {
                adv->union_aid_trade_ratio = adv->aid_cpm_w;
                CDEBUG_LOG("idea_id[%lu] set union_aid_trade_ratio[%f]", 
                        adv->idea_id, adv->union_aid_trade_ratio);
            } else {
                adv->ctrq = (uint32_t)(adv->ctrq * adv->aid_cpm_w);
                adv->ctrq = std::min(adv->ctrq, Q_FACTOR);
            }
        }

        //game support by ctrq
        uint32_t unit_level = 1;
        uint32_t user_level = 2;
        float ctrq_adjust_ratio = 1.0;
        const feed::feedas::new_dict::z::GameSupportAdjustCtrqDict::V* game_support_adjust_ctrq_dict_ptr = NULL;
        if (g_switches_on(game_support_by_ctrq)) {
            CDEBUG_LOG("game support by ctrq");
            if ((game_support_adjust_ctrq_dict_ptr = GameSupportAdjustCtrqDict::seek(adv->unit_id, unit_level)) != NULL) {
                ctrq_adjust_ratio = game_support_adjust_ctrq_dict_ptr->ctrq_adjust_ratio();
                adv->ctrq = (uint32_t)(adv->ctrq * ctrq_adjust_ratio);
                CDEBUG_LOG("unit_id[%lu] game support by ctrq_adjust_ratio[%f] on unit_level", 
                    adv->unit_id, ctrq_adjust_ratio);
            } else if ((game_support_adjust_ctrq_dict_ptr = GameSupportAdjustCtrqDict::seek(adv->user_id, user_level)) != NULL) {
                ctrq_adjust_ratio = game_support_adjust_ctrq_dict_ptr->ctrq_adjust_ratio();
                adv->ctrq = (uint32_t)(adv->ctrq * ctrq_adjust_ratio);
                CDEBUG_LOG("user_id[%lu] game support by ctrq_adjust_ratio[%f] on user_level", 
                    adv->user_id, ctrq_adjust_ratio);
            } 
        }

        //鍒唎ri_mt璋冩暣ctrq
        uint32_t hit_ori_mt_conf = 0;
        if (!(adv->hit_aid_trade_adjust)) {
            CDEBUG_LOG("hit_ori_mt_conf");
            const MtInfoDesc* ori_mt_info_desc = PD()->get_src_ori_mt_info_desc(src_id, 
                    adv->ori_mt_id, adv->mt_id);
            float w = 1.0;
            float b = 0.0;
            if (ori_mt_info_desc) {
                w = ori_mt_info_desc->w();
                b = ori_mt_info_desc->b();
                hit_ori_mt_conf = 1;
            }
            CDEBUG_LOG("srcid[%u] idea[%lu] mtid[%u] orimt[%u] w[%f] b[%f] in ori_ctrq suc[%u]",
                    src_id, adv->idea_id, adv->mt_id, adv->ori_mt_id, w, b, hit_ori_mt_conf);
            adv->ctrq = (uint32_t)(adv->ctrq * w + b);
        }

        //鍒嗘牱寮忚皟鏁碿trq
        if ((0 == hit_ori_mt_conf) && !(adv->hit_aid_trade_adjust)) {
            const MtInfoDesc* mt_info_desc = PD()->get_src_mt_info_desc(src_id, adv->mt_id);
            uint32_t hit_mt_conf = 0;
            float w = 1.0;
            float b = 0.0;
            if (mt_info_desc) {
                w = mt_info_desc->w();
                b = mt_info_desc->b();
                hit_mt_conf = 1;
            }
            CDEBUG_LOG("seek src_id[%u] idea_id[%lu] mt_id[%u] w[%f] b[%f] success[%u]",
                    src_id, adv->idea_id, adv->mt_id, w, b, hit_mt_conf);
            adv->ctrq = (uint32_t)(adv->ctrq * w + b);
        }
    
        if (g_switches_on(wifi_adjust_ctrq)) {
            const feed::feedas::new_dict::z::WifiMtTradeAdjustCtrq::V* result_ptr = NULL;
            if ((result_ptr = WifiMtTradeAdjustCtrq::seek(TD(q_ctx).aspreq_data.nettype, adv->mt_id, adv->trade_id))
                    == NULL) {
                CDEBUG_LOG("not found adv idea_id[%lu] mt_id[%u] nettype[%u], trade[%u] MT_TRADE_ADJUST_CTRQ",
                        adv->idea_id, adv->mt_id, TD(q_ctx).aspreq_data.nettype, adv->trade_id);
            } else {
                float ctrq_correct_ratio = result_ptr->ctrq_correct_ratio();
                adv->ctrq = (uint32_t)(adv->ctrq * ctrq_correct_ratio);
                CDEBUG_LOG("seek MT_TRADE_ADJUST_CTRQ idea_id[%lu] mt_id[%u] nettype[%u], trade[%u] ctrq[%u]",
                        adv->idea_id, adv->mt_id, TD(q_ctx).aspreq_data.nettype, adv->trade_id, adv->ctrq);
            }
        }

        //绋嬪簭鍖栧箍鍛婂垱鎰忥紝ctrq 淇
        if (g_switches_on(pg_ctrq_correc) && params->pg_ctrq_correc() == 1 && (adv->is_program_idea ||
                    (g_switches_on(prog_super_framework) && adv->is_prog_adv))) {
            const feed::feedas::new_dict::z::PgCtrqCorrectRatioDict::V* res_ptr = NULL;
            if ((res_ptr = PgCtrqCorrectRatioDict::seek(adv->idea_id)) != NULL){
                float pg_ctrq_ratio = res_ptr->ctrq_correct_ratio();
                adv->ctrq = (uint32_t)(adv->ctrq * pg_ctrq_ratio);
                CDEBUG_LOG("seek PD_CTRQ_CORRECT_RATIO_DICT idea_id[%lu] pg_ctrq_ratio[%f] ctrq[%u]", adv->idea_id, pg_ctrq_ratio, adv->ctrq);
            } else {
                CDEBUG_LOG("not hit dict PD_CTRQ_CORRECT_RATIO_DICT adv[%lu] ctrq[%u]", adv->idea_id, adv->ctrq);
            }
        }

        // Q鎵舵寔锛?1.鏂板鎴锋壎鎸侊紙澶嶅埗new_user_support寮€鍏冲唴閫昏緫锛夈€?2.娓告垙瀹㈡埛鎵舵寔銆備袱鑰卹atio鍙栧叾澶?
        // 3.鐩稿叧鎬ф壎鎸?
        // 姝ゅ紑鍏虫墦寮€鍚巒ew_user_support鍐呴€昏緫鍙垹闄?

        CDEBUG_LOG("adv[%lu] q support ori ctrq[%u]", adv->winfo_id, adv->ctrq);
        float new_user_support_qratio = 0.0;
        // 1.鏂板鎴锋壎鎸?
        if (g_switches_on(new_user_support)) {
            const feed::feedas::new_dict::z::CtrqSupportDict::V* support_dict_ptr = NULL;
            if ((support_dict_ptr = CtrqSupportDict::seek(USER_ID_TYPE,
                        adv->user_id)) != NULL) {
                new_user_support_qratio = support_dict_ptr->ctrq_adust_ratio();

                CDEBUG_LOG("adv[%lu] support_user_ctrq ratio[%f]",
                        adv->winfo_id, new_user_support_qratio);
            } else if ((support_dict_ptr = CtrqSupportDict::seek(PLAN_ID_TYPE,
                        adv->plan_id)) != NULL) {
                new_user_support_qratio = support_dict_ptr->ctrq_adust_ratio();

                CDEBUG_LOG("adv[%lu] support_plan_ctrq ratio[%f]",
                        adv->winfo_id, new_user_support_qratio);
            } else if ((support_dict_ptr = CtrqSupportDict::seek(UNIT_ID_TYPE,
                        adv->unit_id)) != NULL) {
                new_user_support_qratio = support_dict_ptr->ctrq_adust_ratio();

                CDEBUG_LOG("adv[%lu] support_unit_ctrq ratio[%f]",
                        adv->winfo_id, new_user_support_qratio);
            }
        }

        // 2.娓告垙瀹㈡埛鎵舵寔
        float game_user_support_qratio = 0.0;
        const feed::feedas::new_dict::z::GameUserSupportDict::V* game_support_dict_ptr = NULL;
        if ((game_support_dict_ptr = GameUserSupportDict::seek(adv->unit_id)) != NULL) {
            game_user_support_qratio = game_support_dict_ptr->ctrq_support_ratio();

            CDEBUG_LOG("adv[%lu] ctrq_support_ratio ratio[%f]",
                    adv->winfo_id, game_user_support_qratio);
        }

        float final_support_qratio = std::max(new_user_support_qratio, game_user_support_qratio);
        
        if (final_support_qratio > 1e-6) {
            adv->ctrq = (uint32_t)(adv->ctrq * final_support_qratio); 
        }
        CDEBUG_LOG("adv[%lu] final_support_q ratio[%f] ctrq[%u]",
                adv->winfo_id, final_support_qratio, adv->ctrq);
  
        uint32_t ecom_adv_type = 0;
        float ctrq_adust_ratio = 0;
        float cpm_thr_ratio = 0;
        float ctr_thr_ratio = 0;
        float minbid_ratio = 0;
        const uint32_t cmatch = td.aspreq_data.cmatch[0];

        if (g_switches_on(ecom_cpc_price_ratio_limit)) {
            uint32_t exp_id = params->ecom_cpc_price_ratio_expid();
            std::tuple<uint32_t, uint32_t, uint64_t, uint64_t> keys[] = 
            {   
                {exp_id, UNITID_DIM_NEW, adv->unit_id, src_id}, 
                {exp_id, UNITID_DIM_NEW, adv->unit_id, 0},
                {exp_id, USERID_DIM_NEW, adv->user_id, src_id},
                {exp_id, USERID_DIM_NEW, adv->user_id, 0}
            };
            if (EcomCpcPriceRatioDictNew::seek_any(keys, 
                [&](const auto* item){
                    adv->ecom_cpc_need_price_adjust = true;
                    adv->ecom_cpc_price_ratio = item->price_ratio();
                    adv->ecom_cpc_max_price_bid_ratio = item->max_price_bid_ratio();
                    adv->ecom_cpc_min_price_bid_ratio = item->min_price_bid_ratio();
                    if(item->ctrq_adust_ratio() < max_ctrq_adust_ratio 
                        && item->ctrq_adust_ratio() > min_ctrq_adust_ratio){
                        adv->ctrq = adv->ctrq * item->ctrq_adust_ratio();
                        ecom_cpc_ctrq_support_adv_num += 1;
                        ecom_cpc_ctrq_support_ratio_sum += item->ctrq_adust_ratio();
                    }
                    if(item->cpm_thr_ratio() < max_cpm_thr_ratio && item->cpm_thr_ratio() > min_cpm_thr_ratio){
                        adv->hit_ecom_cpc_support_dict = true;
                        adv->ecom_cpc_cpm_thr_ratio = item->cpm_thr_ratio();
                        ecom_cpc_cpmthr_support_adv_num += 1;
                        ecom_cpc_cpmthr_support_ratio_sum += item->cpm_thr_ratio();
                    }
                    if(item->minbid_ratio() < max_minbid_ratio && item->minbid_ratio() > min_minbid_ratio){
                        adv->hit_ecom_cpc_support_dict = true;
                        adv->ecom_cpc_minbid_ratio = item->minbid_ratio();
                        ecom_cpc_minbid_support_adv_num += 1;
                        ecom_cpc_minbid_support_ratio_sum += item->minbid_ratio();
                    }
                    if(item->ctr_thr_ratio() < max_ctr_thr_ratio && item->ctr_thr_ratio() > min_ctr_thr_ratio){
                        adv->hit_ecom_cpc_support_dict = true;
                        adv->ecom_cpc_ctr_thr_ratio = item->ctr_thr_ratio();
                        ecom_cpc_ctrthr_support_adv_num += 1;
                        ecom_cpc_ctrthr_support_ratio_sum += item->ctr_thr_ratio();
                    }
                    return true;
                })) {
                CDEBUG_LOG("user[%lu] unit[%lu] src[%lu] price ratio[%f][%f][%f] support[%u][%f][%f][%f].", 
                    adv->user_id, adv->unit_id, src_id, 
                    adv->ecom_cpc_price_ratio, adv->ecom_cpc_max_price_bid_ratio, adv->ecom_cpc_min_price_bid_ratio,
                    adv->ctrq, adv->ecom_cpc_cpm_thr_ratio, adv->ecom_cpc_minbid_ratio, adv->ecom_cpc_ctr_thr_ratio); 
            } else {
                CDEBUG_LOG("user[%lu] unit[%lu] src[%lu] not in cpc ratio new dict.", 
                    adv->user_id, adv->unit_id, src_id);
            }
        }

        if (params->enable_video_quality_score_ratio()
                && adv->hit_video_quality_score) {
            float vqsr_w = params->video_quality_score_ratio_w();
            if (vqsr_w > 1e-6) {
                if (g_switches_on(enable_video_support)
                        && params->enable_video_support_coe()) {
                    adv->union_video_quality_score_ratio = (vqsr_w
                            * adv->video_quality_score_ratio);
                    CDEBUG_LOG("idea_id[%lu] set union_video_quality_score_ratio[%f]", 
                            adv->idea_id, adv->union_video_quality_score_ratio);
                } else {
                    adv->ctrq = (uint32_t)(adv->ctrq * vqsr_w
                            * adv->video_quality_score_ratio);
                }
            } else {
                CFATAL_LOG("video_quality_score_ratio_w too small");
            }
            CDEBUG_LOG("adv[%u] enable_video_quality_score_ratio_adjust "
                    "vqsr_w[%f] vqsr[%f] ctrq[%u]",
                    adv->user_id, vqsr_w, adv->video_quality_score_ratio, adv->ctrq);
        }

        //鍒哻ookie_brand璋冩暣ctrq
        if (params->cookie_brand_ctrq() == 1) {
            CDEBUG_LOG("seek src_id[%u] idea_id[%lu] cookie_brand_ctrq_ratio[%f]",
                    src_id, adv->idea_id, adv->cookie_brand_ctrq_ratio);
            adv->ctrq = (uint32_t)(adv->ctrq * adv->cookie_brand_ctrq_ratio);
        }
        
        //ctrq_correc_ratio
        if (params->cookie_ctrq_correc() == 1) {
            CDEBUG_LOG("seek src_id[%u] idea_id[%lu] cookie_ctrq_correc_ratio[%f]",
                    src_id, adv->idea_id, adv->ctrq_correc_ratio);
            adv->ctrq = (uint32_t)(adv->ctrq * adv->ctrq_correc_ratio);
        }
        // 瑙嗛骞垮憡瀹㈡埛绮掑害璋冩暣
        if (adv->is_need_user_qratio_adjust
            && params->is_need_user_qratio_adjust()) {
            
            float user_ctrq_adjust_ratio_w = (params->user_ctrq_adjust_ratio_w() > 1e-6) ? \
                (params->user_ctrq_adjust_ratio_w()) : 1.0;

            CDEBUG_LOG("ctrq before user_qratio_adjust, adv[%lu] user_id[%u] ctrq[%u]", 
                adv->idea_id, adv->user_id, adv->ctrq);
            adv->ctrq = (uint32_t)(adv->ctrq * adv->user_ctrq_adjust_ratio * user_ctrq_adjust_ratio_w);
            CDEBUG_LOG("ctrq after user_qratio_adjust, adv[%lu] user_id[%u] ctrq[%u] user_ctrq_adjust_ratio[%f] user_ctrq_adjust_ratio_w[%f]",
                adv->idea_id, adv->user_id, adv->ctrq, adv->user_ctrq_adjust_ratio, user_ctrq_adjust_ratio_w);
        }

        //瑙嗛骞垮憡鎵舵寔
        if (g_switches_on(enable_video_support) 
                && !g_switches_on(skip_prepare_video_support_coe)
                && (adv->is_video)
                && params->enable_video_support_coe() 
                && adv->bid_type != CPM_BID_TYPE) {
            // adv->video_support_coe = params->video_support_coe();

            // 涓存椂鍙橀噺锛屽瓨鍌ㄨ棰戝箍鍛婅仈鍚堣皟鏁寸郴鏁?
            float union_video_adjust_ratio = 1.0;
            float union_video_adjust_ratio_notrade = adv->union_eplayq_ratio *
                        adv->union_video_quality_score_ratio;

            // 1. 璁＄畻ctrq绯绘暟骞剁浉涔橈紝鍙厤缃槸鍚﹀姞涓婂垎琛屼笟绯绘暟
            if (g_switches_on(enable_video_adjust_ratio_split)) {
                if (params->ctrq_use_aid_trade_ratio()) {
                    union_video_adjust_ratio *= adv->union_aid_trade_ratio;
                }
                if (params->ctrq_use_eplayq_ratio()) {
                    union_video_adjust_ratio *= adv->union_eplayq_ratio;
                }
                if (params->ctrq_use_video_quality_ratio()) {
                    union_video_adjust_ratio *= adv->union_video_quality_score_ratio;
                }
                CDEBUG_LOG("enable_video_adjust_ratio_split for ctrq! [%d][%d][%d]-[%f][%f][%f], final[%f]",
                        params->ctrq_use_aid_trade_ratio(),
                        params->ctrq_use_eplayq_ratio(),
                        params->ctrq_use_video_quality_ratio(),
                        adv->union_aid_trade_ratio,
                        adv->union_eplayq_ratio,
                        adv->union_video_quality_score_ratio,
                        union_video_adjust_ratio);
            } else {
                if (params->ctrq_use_aid_trade_ratio()) {
                    union_video_adjust_ratio = union_video_adjust_ratio_notrade * 
                            adv->union_aid_trade_ratio;
                } else {
                    union_video_adjust_ratio = union_video_adjust_ratio_notrade;
                }
            }

            if (params->ctrq_use_video_adjust_ratio_thr()) {
                adv->union_video_adjust_ratio = set_video_adjust_ratio(params, union_video_adjust_ratio);
            } else {
                adv->union_video_adjust_ratio = union_video_adjust_ratio;
            }
            CDEBUG_LOG("adv[%lu] ctrq[%u] before union_adjust", adv->idea_id, adv->ctrq);
            adv->ctrq = (uint32_t)(adv->ctrq * adv->union_video_adjust_ratio);
            adv->ctrq = std::min(adv->ctrq, Q_FACTOR);
            CDEBUG_LOG("adv[%lu] set union_video_adjust_ratio[%f] ctrq[%u]",
                        adv->idea_id, adv->union_video_adjust_ratio, adv->ctrq);

            // 2. 璁＄畻閫忎紶鍊紇ideo_support_coe, 闈?545娴侀噺閫忎紶鍊间繚鎸佽窡union_video_adjust_ratio鐩稿悓
            union_video_adjust_ratio = 1.0;
            if (g_switches_on(enable_video_adjust_ratio_split)) {
                if (params->coe_use_aid_trade_ratio()) {
                    union_video_adjust_ratio *= adv->union_aid_trade_ratio;
                }
                if (params->coe_use_eplayq_ratio()) {
                    union_video_adjust_ratio *= adv->union_eplayq_ratio;
                }
                if (params->coe_use_video_quality_ratio()) {
                    union_video_adjust_ratio *= adv->union_video_quality_score_ratio;
                }
                CDEBUG_LOG("enable_video_adjust_ratio_split for coe! [%d][%d][%d]-[%f][%f][%f], final[%f]",
                        params->coe_use_aid_trade_ratio(),
                        params->coe_use_eplayq_ratio(),
                        params->coe_use_video_quality_ratio(),
                        adv->union_aid_trade_ratio,
                        adv->union_eplayq_ratio,
                        adv->union_video_quality_score_ratio,
                        union_video_adjust_ratio);
            } else {
                if (params->coe_use_aid_trade_ratio()) {
                    union_video_adjust_ratio = union_video_adjust_ratio_notrade *
                            adv->union_aid_trade_ratio;
                } else {
                    union_video_adjust_ratio = union_video_adjust_ratio_notrade;
                }
            }
            
            if (params->coe_ratio_independent()) {
                if (params->coe_use_video_adjust_ratio_thr()) {
                    adv->video_support_coe = set_video_adjust_ratio(params, union_video_adjust_ratio);
                } else {
                    adv->video_support_coe = union_video_adjust_ratio;
                }
            } else {
                adv->video_support_coe = adv->union_video_adjust_ratio;
            }
            CDEBUG_LOG("adv[%lu] set video_support_coe[%f]", adv->idea_id, adv->video_support_coe);
            
            CDEBUG_LOG("adv[%lu] ctrq adjusted by video support coe", adv->idea_id);
        }

        if (g_switches_on(enable_slideq) 
                && params->enable_slideq_ctrq()
                && is_video_mtid(adv->mt_id)
                && adv->slideq > 0
                && adv->ctrq <= params->slideq_exempt_ratio_ctrq()) {
            uint32_t avg_slideq = params->avg_slideq();
            // 閬垮厤闄?0椋庨櫓
            if (avg_slideq == 0) {
                avg_slideq = Q_FACTOR;
            }
            float ori_slideq_ratio = 1 + 
                    params->slideq_weight() * (1 - pow((static_cast<float>(adv->slideq) / avg_slideq),
                    params->slideq_weight_t()));
            adv->slideq_ratio = min(max(ori_slideq_ratio , params->slideq_ratio_min()), params->slideq_ratio_max());
            adv->ctrq *= adv->slideq_ratio;
            CDEBUG_LOG("adv[%u] slideq[%u] ori_slideq_ratio[%f] slideq_ratio[%f] "
                    "slideq_weight[%f] slideq_weight_t[%f] slideq_ratio_min[%f] slideq_ratio_max[%f]", 
                    adv->idea_id, adv->slideq, ori_slideq_ratio, adv->slideq_ratio,
                    params->slideq_weight(), params->slideq_weight_t(), params->slideq_ratio_min(),
                    params->slideq_ratio_max());
        }

        //鑾峰彇鍒唕efresh_state鍙傛暟q_t_value
        const RefreshStateParamDesc* refresh_state_param = 
                PD()->get_refresh_state_param_desc(TD(q_ctx).aspreq_data.refresh_state);
        
        if (adv->bid_type == CPM_BID_TYPE) {
            adv->pricesort_score = static_cast<uint64_t>(adv->bid * (Q_FACTOR / 10000));
            adv->ue_loss = params->cpm_adv_ue_loss();
            adv->multarget_pricesort_score = static_cast<double>(adv->bid * (Q_FACTOR / 10000) 
                    - adv->ue_loss);
            if (params->is_long_tail_q_t_value() && is_long_tail_flow(q_ctx, params)) {
                adv->q_t_value = params->long_tail_q_t_value();
                CDEBUG_LOG("parse q_t_value[%0.1f] from long_tail_q_t_value", adv->q_t_value);
            } else {
                adv->q_t_value = params->q_t_value();
            }
            adv->pricesort_q = convert_q(adv->ctrq, adv->q_t_value);
            CDEBUG_LOG("cpm_adv[%lu] seek orig_ctrq[%u] ,ctrq[%u]"
                    "pricesort_score[%lu],multarget_pricesort_score[%0.1f]"
                    "ue_loss[%0.1f]",
                    adv->idea_id, adv->orig_ctrq, adv->ctrq,
                    adv->pricesort_score, adv->multarget_pricesort_score, adv->ue_loss);
        } else { 
            // T鍙樻崲
            if (params->is_long_tail_q_t_value() && is_long_tail_flow(q_ctx, params)) {
                adv->q_t_value = params->long_tail_q_t_value();
                CDEBUG_LOG("parse q_t_value[%0.1f] from long_tail_q_t_value", adv->q_t_value);
            } else {
                adv->q_t_value = params->q_t_value();
            }
            adv->pricesort_q = convert_q(adv->ctrq, adv->q_t_value);
            adv->pricesort_score = adv->pricesort_q * adv->bid;

            double cpm_ue_thresh = params->cpm_ue_thresh();
            double ue_loss = 0.0;
            double wctr = 0.0;
            double multarget_ctr_ctrq_sort_t = 0.0;
            uint64_t multarget_ctr_pricesort_ctrq = 0;
            double multarget_clkq_ctrq_sort_t = 0.0;
            uint64_t multarget_clkq_pricesort_ctrq = 0;
            double wclkq = 0.0;
            double clkq_sort_t = 0.0;
            double pricesort_clkq = 0.0;

            {
                wctr = params->wctr();
                multarget_ctr_ctrq_sort_t = params->multarget_ctr_ctrq_sort_t() > 0 ? 
                        params->multarget_ctr_ctrq_sort_t() : 1.0;
                multarget_ctr_pricesort_ctrq = convert_q(adv->ctrq, 
                        multarget_ctr_ctrq_sort_t);
                multarget_clkq_ctrq_sort_t = params->multarget_clkq_ctrq_sort_t() > 0 ? 
                        params->multarget_clkq_ctrq_sort_t() : 1.0;
                multarget_clkq_pricesort_ctrq = convert_q(adv->ctrq, 
                                                             multarget_clkq_ctrq_sort_t);
                wclkq = params->wclkq();
                clkq_sort_t = params->clkq_sort_t();
                // clkq T鍙樻崲
                pricesort_clkq = (double)pow(adv->clkq, clkq_sort_t) / Q_FACTOR; 

                ue_loss = cpm_ue_thresh - wctr * multarget_ctr_pricesort_ctrq - 
                    wclkq * pricesort_clkq * multarget_clkq_pricesort_ctrq;

                if (g_switches_on(enable_dislikeq_to_ue_loss)) {
                    uint32_t dislikeq_to_ueloss_thr = params->dislikeq_to_ueloss_thr();
                    double wdislikeq = params->wdislikeq();
                    double dislikeq_sort_t = params->dislikeq_sort_t();
                    double pricesort_dislikeq = 
                        (double)pow(adv->dislikeq, dislikeq_sort_t) / Q_FACTOR;
                
                    if (adv->dislikeq >= dislikeq_to_ueloss_thr) {
                            ue_loss = cpm_ue_thresh - wctr * multarget_ctr_pricesort_ctrq -
                                wclkq * pricesort_clkq * multarget_clkq_pricesort_ctrq -
                                wdislikeq * (1 - pricesort_dislikeq);
                    }
                    CDEBUG_LOG("ideaid[%lu],dislikeq[%lu],wdislikeq[%0.2f],"
                                "pricesort_dislikeq[%0.2f],ue_loss[%0.1f]", 
                            adv->idea_id, adv->dislikeq, wdislikeq, pricesort_dislikeq,
                            ue_loss);
                    adv->wdislikeq = wdislikeq;
                    adv->pricesort_dislikeq = pricesort_dislikeq;
                    adv->dislikeq_sort_t = dislikeq_sort_t;
                }
            }

            if (g_switches_on(enable_slideq) 
                    && params->enable_slideq_ueloss()
                    && is_video_mtid(adv->mt_id)
                    && adv->ctrq <= params->slideq_exempt_ueloss_ctrq()) {
                if (adv->slideq > params->slideq_min_thr()) {
                    double wslideq = params->wslideq();
                    adv->slideq_ueloss = wslideq * 
                            convert_q((adv->slideq - params->slideq_min_thr()),
                                params->slideq_ueloss_t());
                    ue_loss += adv->slideq_ueloss;
                    CDEBUG_LOG("ideaid[%lu], slideq[%u], slideq_min_thr[%u],"
                            "wslideq[%f], slideq_ueloss_t[%f], slideq_ueloss[%f]",
                            adv->idea_id, adv->slideq, params->slideq_min_thr(),
                            wslideq, params->slideq_ueloss_t(), adv->slideq_ueloss);
                }
            }

            if (g_switches_on(enable_adv_quality_to_ue_loss)) {

                if (g_switches_on(enable_adv_quality_by_user_level)) {
                    float adv_quality_ue_loss_by_user_level = 
                        get_adv_quality_ue_loss_by_user_level(adv, params, TD(q_ctx)._user_level);

                    CDEBUG_LOG("adv[%lu] ue_loss[%f]", adv->idea_id, ue_loss);
                    ue_loss += adv_quality_ue_loss_by_user_level;
                    adv->adv_quality_ue_loss = adv_quality_ue_loss_by_user_level;
                    CDEBUG_LOG("adv[%lu] update ue_loss[%f]", adv->idea_id, ue_loss);
                    CDEBUG_LOG("ideaid[%lu] get adv low quality ue_loss[%f]by user_level",
                                adv->idea_id, adv_quality_ue_loss_by_user_level);
                }

                if (g_switches_on(print_all_ue_loss_to_notice)) {
                    float adv_quality_ue_loss = get_adv_quality_ue_loss(adv, params);
                    CDEBUG_LOG("adv[%lu] ue_loss[%f]", adv->idea_id, ue_loss);
                    ue_loss += adv_quality_ue_loss;
                    adv->adv_quality_ue_loss += adv_quality_ue_loss;
                    CDEBUG_LOG("adv[%lu] update ue_loss[%f]", adv->idea_id, ue_loss);
                } else {
                    ue_loss += get_adv_quality_ue_loss(adv, params);
                    CDEBUG_LOG("adv[%lu] update ue_loss[%f]", adv->idea_id, ue_loss);
                }
            }

            if (g_switches_on(reapeated_entity_eshow_to_ue_loss)) {
                ue_loss += get_repeated_entity_eshowed_ue_loss(q_ctx, adv, params);
                CDEBUG_LOG("adv[%lu] update ue_loss by repeated entity eshows[%f]", adv->idea_id, ue_loss);
            }

            adv->cpm_ue_thresh = cpm_ue_thresh;
            adv->wctr = wctr;
            adv->multarget_ctr_ctrq_sort_t = multarget_ctr_ctrq_sort_t;
            adv->multarget_clkq_ctrq_sort_t = multarget_clkq_ctrq_sort_t;
            adv->wclkq = wclkq;

            adv->clkq_sort_t = clkq_sort_t;
            adv->pricesort_clkq = pricesort_clkq;
            adv->ue_loss = (ue_loss < 1e-16) ? 0:ue_loss;
            adv->multarget_pricesort_score = adv->pricesort_q * adv->bid - adv->ue_loss;
            CDEBUG_LOG("ideaid[%lu],cpm_ue_thresh[%0.1f],wctr[%0.1f],"
                "multarget_ctr_ctrq_sort_t[%0.2f],multarget_ctr_pricesort_ctrq[%lu],"
                "multarget_clkq_ctrq_sort_t[%0.2f],"
                "multarget_clkq_pricesort_ctrq[%lu],wclkq[%0.1f],"
                "clkq_sort_t[%0.2f],ue_loss[%0.1f],multarget_pricesort_score[%0.1f]",
                adv->idea_id, cpm_ue_thresh, wctr, multarget_ctr_ctrq_sort_t,
                multarget_ctr_pricesort_ctrq, multarget_clkq_ctrq_sort_t, 
                multarget_clkq_pricesort_ctrq, wclkq, clkq_sort_t,
                adv->ue_loss, adv->multarget_pricesort_score);
            CDEBUG_LOG("adv[%lu] seek orig_ctrq[%u] ,ctrq[%u],q_t[%0.1f],"
                    "pricesort_q[%lu],pricesort_score[%lu]",
                    adv->idea_id, adv->orig_ctrq, adv->ctrq, adv->q_t_value,
                    adv->pricesort_q, adv->pricesort_score);
        }
    }

    if (g_switches_on(ecom_cpc_price_ratio_limit)) {
        ubmonitor::monitor_record_general_value(q_ctx, ecom_cpc_ctrq_support_adv_num, 
                "ecom_cpc_ctrq_support_adv_num", "ecom_cpc");    
        ubmonitor::monitor_record_general_value(q_ctx, ecom_cpc_cpmthr_support_adv_num, 
                "ecom_cpc_cpmthr_support_adv_num", "ecom_cpc");    
        ubmonitor::monitor_record_general_value(q_ctx, ecom_cpc_ctrthr_support_adv_num, 
                "ecom_cpc_ctrthr_support_adv_num", "ecom_cpc");    
        ubmonitor::monitor_record_general_value(q_ctx, ecom_cpc_minbid_support_adv_num, 
                "ecom_cpc_minbid_support_adv_num", "ecom_cpc");    
        ubmonitor::monitor_record_general_value(q_ctx, ecom_cpc_ctrq_support_adv_num > 0 ? 100 : 0, 
                "ecom_cpc_ctrq_support_pv_num", "ecom_cpc");    
        ubmonitor::monitor_record_general_value(q_ctx, ecom_cpc_cpmthr_support_adv_num > 0 ? 100 : 0, 
                "ecom_cpc_cpmthr_support_pv_num", "ecom_cpc");    
        ubmonitor::monitor_record_general_value(q_ctx, ecom_cpc_ctrthr_support_adv_num > 0 ? 100 : 0, 
                "ecom_cpc_ctrthr_support_pv_num", "ecom_cpc");    
        ubmonitor::monitor_record_general_value(q_ctx, ecom_cpc_minbid_support_adv_num > 0 ? 100 : 0, 
                "ecom_cpc_minbid_support_pv_num", "ecom_cpc");    
        ubmonitor::monitor_record_general_value(q_ctx, ecom_cpc_ctrq_support_adv_num > 0 
                ? 1.0 * ecom_cpc_ctrq_support_ratio_sum / ecom_cpc_ctrq_support_adv_num : 0, 
                "ecom_cpc_ctrq_support_ratio_avg", "ecom_cpc");    
        ubmonitor::monitor_record_general_value(q_ctx, ecom_cpc_cpmthr_support_adv_num > 0 
                ? 1.0 * ecom_cpc_cpmthr_support_ratio_sum / ecom_cpc_cpmthr_support_adv_num : 0, 
                "ecom_cpc_cpmthr_support_ratio_avg", "ecom_cpc");    
        ubmonitor::monitor_record_general_value(q_ctx, ecom_cpc_ctrthr_support_adv_num > 0 
                ? 1.0 * ecom_cpc_ctrthr_support_ratio_sum / ecom_cpc_ctrthr_support_adv_num : 0, 
                "ecom_cpc_ctrthr_support_ratio_avg", "ecom_cpc");    
        ubmonitor::monitor_record_general_value(q_ctx, ecom_cpc_minbid_support_adv_num > 0 
                ? 1.0 * ecom_cpc_minbid_support_ratio_sum / ecom_cpc_minbid_support_adv_num : 0, 
                "ecom_cpc_minbid_support_ratio_avg", "ecom_cpc");    
    }
    return 0;
}

int pv_dedup(QueryContext* q_ctx,
            uint64_t gid,
            const PluginParams* params,
            adv_list_t* advlist,
            void* extra_params, int run_level) {

    CHECK_STAT((advlist != NULL && params != NULL),
            -1, "advlist or params is null");
    ThreadData& td = TD(q_ctx);
    adv_list_t& src_show_advlist = td.src_show_advlist;
    std::set<uint32_t> user_dedup_set;
    std::set<uint64_t> plan_dedup_set;
    std::set<uint64_t> unit_dedup_set;
    std::set<std::string> subject_dedup_set;
    std::set<std::string> brand_dedup_set;
    std::set<std::string> title_dedup_set;
    // set pv_dedup_set
    for (adv_list_t::iterator iter = src_show_advlist.begin();
            iter != src_show_advlist.end(); ++iter) {
        advt_data_t* adv = *iter;
        user_dedup_set.insert(adv->user_id);
        plan_dedup_set.insert(adv->plan_id);
        unit_dedup_set.insert(adv->unit_id);
        subject_dedup_set.insert(adv->subject);
        brand_dedup_set.insert(adv->brand);
        title_dedup_set.insert(adv->title);
        CDEBUG_LOG("insert adv[%lu] for user_id[%u], plan_id[%lu], unit_id[%lu], "
            "subject[%s], brand[%s], title[%s] dedup",
            adv->idea_id, adv->user_id, adv->plan_id, adv->unit_id,
            adv->subject.c_str(), adv->brand.c_str(), adv->title.c_str());
    }

    uint32_t dedup_type = 0;
    if (params->has_dedup_type()) {
        dedup_type = params->dedup_type();
    }
    CDEBUG_LOG("place_id:[%lu], plugin_param dedup_type:[%u].", gid, dedup_type);
    // do pv_dedup
    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        advt_data_t* adv = *iter;
        bool is_hit_pv_dedup = false;
        do {
            if (dedup_type & USERID_DEDUP) {
                CDEBUG_LOG("place_id:[%lu], dedup_type:[%u], userid_dedup on.", gid, dedup_type);
                if (user_dedup_set.find(adv->user_id) != user_dedup_set.end()) {
                    CDEBUG_LOG("filter adv[%lu] for user_id[%u] pv_dedup",
                            adv->idea_id, adv->user_id);
                    is_hit_pv_dedup = true;
                    break;
                }
            }
            if (dedup_type & PLANID_DEDUP) {
                CDEBUG_LOG("place_id:[%lu], dedup_type:[%u], planid_dedup on.", gid, dedup_type);
                if (plan_dedup_set.find(adv->plan_id) != plan_dedup_set.end()) {
                    CDEBUG_LOG("filter adv[%lu] for plan_id[%lu] pv_dedup",
                            adv->idea_id, adv->plan_id);
                    is_hit_pv_dedup = true;
                    break;
                }
            }
            if (dedup_type & UNITID_DEDUP) {
                CDEBUG_LOG("place_id:[%lu], dedup_type:[%u], unitid_dedup on.", gid, dedup_type);
                if (unit_dedup_set.find(adv->unit_id) != unit_dedup_set.end()) {
                    CDEBUG_LOG("filter adv[%lu] for unit_id[%lu] pv_dedup",
                            adv->idea_id, adv->unit_id);
                    is_hit_pv_dedup = true;
                    break;
                }
            }
            if (dedup_type & SUBJECT_DEDUP) {
                CDEBUG_LOG("place_id:[%lu], dedup_type:[%u], subject_dedup on.", gid, dedup_type);
                if (subject_dedup_set.find(adv->subject) != subject_dedup_set.end()
                        && !adv->subject.empty()) {
                    CDEBUG_LOG("filter adv idea_id[%lu] for subject[%s] pv_dedup",
                            adv->idea_id, adv->subject.c_str());
                    is_hit_pv_dedup = true;
                    break;
                }
            }
            if (dedup_type & BRAND_DEDUP) {
                CDEBUG_LOG("place_id:[%lu], dedup_type:[%u], brand_dedup on.", gid, dedup_type);
                if (brand_dedup_set.find(adv->brand) != brand_dedup_set.end()
                        && !adv->brand.empty()) {
                    CDEBUG_LOG("filter adv idea_id[%lu] for brand[%s] pv_dedup",
                            adv->idea_id, adv->brand.c_str());
                    is_hit_pv_dedup = true;
                    break;
                }
            }
            if (dedup_type & TITLE_DEDUP) {
                CDEBUG_LOG("place_id:[%lu], dedup_type:[%u], title_dedup on.", gid, dedup_type);
                if (title_dedup_set.find(adv->title) != title_dedup_set.end()
                        && !adv->title.empty()) {
                    CDEBUG_LOG("filter adv idea_id[%lu] for title[%s] pv_dedup",
                            adv->idea_id, adv->title.c_str());
                    is_hit_pv_dedup = true;
                    break;
                }
            }
        } while (0);

        if (is_hit_pv_dedup) {
            CDEBUG_LOG("filter adv idea_id[%lu] for hit pv_dedup", adv->idea_id);
            DEBUG_RECORD_DELETED_ADV(adv, "pv_dedup");
            RECORD_ADV_MONITOR(q_ctx, adv, PV_DEDUP_FLT_NUM, -1);
            iter = advlist->delete_adv(iter, PV_DEDUP_FLT_NUM);
        } else {
            iter++;
        }
    }
    return 0;
}

int set_thr_ratio_cpm_adv(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((q_ctx != NULL && advlist != NULL && params != NULL),
            -1, "q_ctx or advlist or params is null");
    uint32_t src_id = 0;
    //浣跨敤run_level鏉ヨ幏鍙杝rcid,鎻掍欢鑳藉湪gid鍜屽骞垮憡浣嶉槦鍒椾袱绉嶇骇鍒嚜閫傚簲
    src_id = get_src_by_run_level(q_ctx, gid, run_level);
     
    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        advt_data_t* adv = *iter;
        if (adv->bid_type == CPM_BID_TYPE) {
            const MtInfoDesc* mt_info_desc = PD()->get_src_mt_info_desc(src_id, adv->mt_id);
            if (mt_info_desc) {
                if (mt_info_desc->cpm_adv_ctr_thr_ratio() >= 0) {
                    adv->cpm_adv_ctr_thr_ratio = mt_info_desc->cpm_adv_ctr_thr_ratio();
                }    
                if (mt_info_desc->cpm_adv_mincpm_ratio() >= 0) {
                    adv->cpm_adv_mincpm_ratio = mt_info_desc->cpm_adv_mincpm_ratio();
                }    
            }
            CDEBUG_LOG("set_thr_ratio_cpm_adv get cpm_adv[%lu] ctr_thr_ratio[%0.3f] "
                    "mincpm_ratio[%0.3f]", adv->idea_id, adv->cpm_adv_ctr_thr_ratio, 
                    adv->cpm_adv_mincpm_ratio);
        }
        iter++;
    }

    return 0;
}

int set_thr_ratio(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((q_ctx != NULL && advlist != NULL && params != NULL),
            -1, "q_ctx or advlist or params is null");
    uint32_t src_id = 0;
    //浣跨敤run_level鏉ヨ幏鍙杝rcid,鎻掍欢鑳藉湪gid鍜屽骞垮憡浣嶉槦鍒椾袱绉嶇骇鍒嚜閫傚簲
    src_id = get_src_by_run_level(q_ctx, gid, run_level);

    uint32_t minbid_ratio_type = 0;
    uint32_t ctr_thr_ratio_type = 0;
    uint32_t mincpm_ratio_type = 0;

    minbid_ratio_type = params->minbid_ratio_type();
    ctr_thr_ratio_type = params->ctr_thr_ratio_type();
    mincpm_ratio_type = params->mincpm_ratio_type();

    for (iterator iter = advlist->begin(); iter != advlist->end();) {    
        advt_data_t* adv = *iter;
        std::vector<float> minbid_ratio_vec;
        std::vector<float> ctr_thr_ratio_vec;
        std::vector<float> mincpm_ratio_vec;
        std::vector<float> cpm_thr_ratio_vec;

        //src_mt_info
        const MtInfoDesc* mt_info_desc = PD()->get_src_mt_info_desc(src_id, adv->mt_id);
        if (mt_info_desc) {
            if (minbid_ratio_type & SRCMT_MINBID_RATIO && mt_info_desc->minbid_mt_ratio() >= 0) {
                minbid_ratio_vec.push_back(mt_info_desc->minbid_mt_ratio());
                CDEBUG_LOG("adv[%lu] minbid_ratio_vec push_back srcmt_minbid_ratio[%f]", 
                        adv->idea_id, mt_info_desc->minbid_mt_ratio());
            } 
            if (ctr_thr_ratio_type & SRCMT_CTR_THR_RATIO && mt_info_desc->ctr_thr_mt_ratio() >= 0) {
                ctr_thr_ratio_vec.push_back(mt_info_desc->ctr_thr_mt_ratio());
                CDEBUG_LOG("adv[%lu] ctr_thr_ratio_vec push_back srcmt_ctr_thr_ratio[%f]", 
                        adv->idea_id, mt_info_desc->ctr_thr_mt_ratio());
            } 
            if (mincpm_ratio_type & SRCMT_MINCPM_RATIO && mt_info_desc->cpm_thr_mt_ratio() >= 0) {
                mincpm_ratio_vec.push_back(mt_info_desc->cpm_thr_mt_ratio());
                CDEBUG_LOG("adv[%lu] mincpm_ratio_vec push_back srcmt_mincpm_ratio[%f]", 
                        adv->idea_id, mt_info_desc->cpm_thr_mt_ratio());
            } 
        }
        //ocpc_second_level
        CDEBUG_LOG("adv[%lu] bid_type[%u] ocpc_level[%u]", adv->idea_id, adv->bid_type, adv->ocpc_level);
        if (ctr_thr_ratio_type & OCPC_SECOND_LEVEL_CTR_THR_RATIO) {
            if (adv->bid_type == OCPC_BID_TYPE && adv->ocpc_level == OCPC_SECOND_LEVEL 
                    && params->ocpc_second_level_ctr_thr_ratio() >= 0) {
                ctr_thr_ratio_vec.push_back(params->ocpc_second_level_ctr_thr_ratio());
                CDEBUG_LOG("adv[%lu] ctr_thr_ratio_vec push_back ocpc_second_level_ctr_thr_ratio[%f]", 
                        adv->idea_id, params->ocpc_second_level_ctr_thr_ratio());
            }
        }
        
        if (mincpm_ratio_type & OCPC_SECOND_LEVEL_MINCPM_RATIO) {
            if (adv->bid_type == OCPC_BID_TYPE && adv->ocpc_level == OCPC_SECOND_LEVEL 
                    && params->ocpc_second_level_mincpm_ratio() >= 0) {
                mincpm_ratio_vec.push_back(params->ocpc_second_level_mincpm_ratio());
                CDEBUG_LOG("adv[%lu] mincpm_ratio_vec push_back ocpc_second_level_mincpm_ratio[%f]", 
                        adv->idea_id, params->ocpc_second_level_mincpm_ratio());
            }
        } 
        
        //ocpc_first_level
        if (ctr_thr_ratio_type & OCPC_FIRST_LEVEL_CTR_THR_RATIO) {
            if (g_switches_on(ocpc_entrance_thr_add_first) && adv->bid_type == OCPC_BID_TYPE 
                    && adv->ocpc_level == OCPC_FIRST_LEVEL 
                    && params->ocpc_first_level_ctr_thr_ratio() >= 0) {
                ctr_thr_ratio_vec.push_back(params->ocpc_first_level_ctr_thr_ratio());
                CDEBUG_LOG("adv[%lu] ocpc_level[%u] ctr_thr_ratio_vec push_back ocpc_first_level_ctr_thr_ratio[%f]", 
                        adv->idea_id, adv->ocpc_level, params->ocpc_first_level_ctr_thr_ratio());
            }
        }        
        if (mincpm_ratio_type & OCPC_FIRST_LEVEL_MINCPM_RATIO) {
            if (g_switches_on(ocpc_entrance_thr_add_first) && adv->bid_type == OCPC_BID_TYPE 
                    && adv->ocpc_level == OCPC_FIRST_LEVEL 
                    && params->ocpc_first_level_mincpm_ratio() >= 0) {
                mincpm_ratio_vec.push_back(params->ocpc_first_level_mincpm_ratio());
                CDEBUG_LOG("adv[%lu] ocpc_level[%u] mincpm_ratio_vec push_back ocpc_first_level_mincpm_ratio[%f]", 
                        adv->idea_id, adv->ocpc_level, params->ocpc_first_level_mincpm_ratio());
            }
        }        

        int exp_flag = 0;
        if (g_switches_on(enable_ocpc_game_trade_info)) {
            uint32_t game_trade1 = PD()->global_params_conf->ocpc_game_trade1();
            if (adv->trade1 == game_trade1
                    && adv->bid_type == OCPC_BID_TYPE
                    && adv->ocpc_level == OCPC_SECOND_LEVEL) {
                exp_flag = 1;
                CDEBUG_LOG("adv[%lu] hit trade condition and update ocpc_game_ctr_thr, trade[%u], exp_flag[%u]", 
                            adv->idea_id, adv->trade1, exp_flag);
            }
        }
        if (g_switches_on(ocpc_game_mode_ctr_thr_ratio_adjust_by_mining_type)
                && (adv->mining_type == MINING_TYPE_GAME_SP || exp_flag == 1)
                && params->ocpc_game_mode_ctr_thr_mtype_ratio() >= 0) {
            ctr_thr_ratio_vec.push_back(params->ocpc_game_mode_ctr_thr_mtype_ratio());
            CDEBUG_LOG("adv[%lu] ctr_thr_ratio_vec push_back ocpc_game_mode_ctr_thr_mtype_ratio[%f]",
                            adv->idea_id, params->ocpc_game_mode_ctr_thr_mtype_ratio());
        }

        if (g_switches_on(ocpc_game_mode_ctr_thr_ratio_adjust_by_favor_tag)
                && adv->favor_tag != 0
                && params->ocpc_game_mode_ctr_thr_favor_ratio() >= 0) {
            ctr_thr_ratio_vec.push_back(params->ocpc_game_mode_ctr_thr_favor_ratio());
            CDEBUG_LOG("adv[%lu] ctr_thr_ratio_vec push_back ocpc_game_mode_ctr_thr_favor_ratio[%f]",
                            adv->idea_id, params->ocpc_game_mode_ctr_thr_favor_ratio());
        }

        //ocpc minbid
        if (minbid_ratio_type & OCPC_MINBID_RATIO) {
            if (adv->bid_type == OCPC_BID_TYPE && adv->match_type == MATCH_TYPE_OCPC_ANN) {
                //ann_ocpc minbid_ratio
                minbid_ratio_vec.push_back(params->ann_ocpc_minbid_ratio());
                CDEBUG_LOG("adv[%lu] minbid_ratio_vec push_back ann_ocpc_minbid_ratio[%f]", 
                        adv->idea_id, params->ann_ocpc_minbid_ratio());
            } else if (adv->bid_type == OCPC_BID_TYPE){
                //none_ann_ocpc minbid_ratio
                minbid_ratio_vec.push_back(params->ocpc_minbid_ratio());
                CDEBUG_LOG("adv[%lu] minbid_ratio_vec push_back ocpc_minbid_ratio[%f]", 
                        adv->idea_id, params->ocpc_minbid_ratio());
            }
        }

        //ocpc roiq opt
        if (minbid_ratio_type & OCPC_ROIQ_OPT_MINBID_RATIO) {
            if (adv->bid_type == OCPC_BID_TYPE && adv->ocpc_level == OCPC_SECOND_LEVEL 
                    && adv->roiq > params->ocpc_roiq_opt_thr()) {
                if (g_switches_on(reset_roiq_opt_minbid)) {
                    if (adv->bid < adv->minbid) {
                        minbid_ratio_vec.push_back(params->ocpc_roiq_opt_minbid_ratio());
                        CDEBUG_LOG("adv[%lu] minbid_ratio_vec push_back ocpc_roiq_opt_minbid_ratio[%f]", 
                                adv->idea_id, params->ocpc_roiq_opt_minbid_ratio());
                    }
                } else {
                    minbid_ratio_vec.push_back(params->ocpc_roiq_opt_minbid_ratio());
                    CDEBUG_LOG("adv[%lu] minbid_ratio_vec push_back ocpc_roiq_opt_minbid_ratio[%f]", 
                            adv->idea_id, params->ocpc_roiq_opt_minbid_ratio());
                }
            }

        }

        if (ctr_thr_ratio_type & OCPC_ROIQ_OPT_CTR_THR_RATIO) {
            if (adv->bid_type == OCPC_BID_TYPE && adv->ocpc_level == OCPC_SECOND_LEVEL 
                    && adv->roiq > params->ocpc_roiq_opt_thr()) {
                ctr_thr_ratio_vec.push_back(params->ocpc_roiq_opt_ctr_thr_ratio());
                CDEBUG_LOG("adv[%lu] ctr_thr_ratio_vec push_back ocpc_roiq_opt_ctr_thr_ratio[%f]", 
                        adv->idea_id, params->ocpc_roiq_opt_ctr_thr_ratio());
            }
        }

        //pa ad
        CDEBUG_LOG("adv[%lu] ad_type[%u]", adv->idea_id, adv->ad_type);
        if (ctr_thr_ratio_type & PA_CTR_THR_RATIO) {
            if ((adv->ad_type == PA_CAMPAIGN_AD_TYPE || adv->ad_type == PA_PRODUCT_AD_TYPE
                    || (g_switches_on(add_store_product) && (adv->ad_type == STORE_PRODUCT_AD_TYPE
                    || adv->ad_type == PA_ECOMMENCE_STORE_CREATIVE_AD_TYPE
                    || adv->ad_type == PA_ECOMMENCE_STORE_PRODUCT_AD_TYPE))) 
                    && params->pa_ctr_thr_ratio() >= 0) {
                ctr_thr_ratio_vec.push_back(params->pa_ctr_thr_ratio());
                CDEBUG_LOG("adv[%lu] ctr_thr_ratio_vec push_back pa_ctr_thr_ratio[%f]", 
                        adv->idea_id, params->pa_ctr_thr_ratio());
            }
        }        
        if (mincpm_ratio_type & PA_MINCPM_RATIO) {
            if ((adv->ad_type == PA_CAMPAIGN_AD_TYPE || adv->ad_type == PA_PRODUCT_AD_TYPE
                    || (g_switches_on(add_store_product) && (adv->ad_type == STORE_PRODUCT_AD_TYPE
                    || adv->ad_type == PA_ECOMMENCE_STORE_CREATIVE_AD_TYPE
                    || adv->ad_type == PA_ECOMMENCE_STORE_PRODUCT_AD_TYPE))) 
                    && params->pa_mincpm_ratio() >= 0) {
                mincpm_ratio_vec.push_back(params->pa_mincpm_ratio());
                CDEBUG_LOG("adv[%lu] mincpm_ratio_vec push_back pa_mincpm_ratio[%f]", 
                        adv->idea_id, params->pa_mincpm_ratio());
            }
        }

        if (adv->bid_type == OCPC_BID_TYPE &&
                adv->ocpc_level == OCPC_SECOND_LEVEL) {
            uint32_t ocpc_common_tag = adv->ocpc_common_tag;
            if (ocpc_common_tag & OCPC_HOLIDAY_PROMOTE_QUANTITY == OCPC_HOLIDAY_PROMOTE_QUANTITY) {
                float default_ratio = 1.0;
                float promote_quantity_bottom_thr_ratio = params->promote_quantity_bottom_thr_ratio();
                promote_quantity_bottom_thr_ratio = (promote_quantity_bottom_thr_ratio < 1e-6) ? \
                        default_ratio : promote_quantity_bottom_thr_ratio;
                minbid_ratio_vec.push_back(promote_quantity_bottom_thr_ratio);
                ctr_thr_ratio_vec.push_back(promote_quantity_bottom_thr_ratio);
                cpm_thr_ratio_vec.push_back(promote_quantity_bottom_thr_ratio);
                CDEBUG_LOG("adv[%lu] push back promote_quantity_bottom_thr_ratio[%f]",
                                 adv->idea_id, params->promote_quantity_bottom_thr_ratio());
            }
        }

        if (g_switches_on(en_prog_ad_thr_ratio) && (adv->is_program_idea || 
                    (g_switches_on(prog_super_framework) && adv->is_prog_adv))) {
            if (ctr_thr_ratio_type & PROG_CTR_THR_RATIO && params->prog_ctr_thr_ratio() >= 0) {
                ctr_thr_ratio_vec.push_back(params->prog_ctr_thr_ratio());
                CDEBUG_LOG("prog_adv[%lu] push back prog_ctr_thr_ratio[%f]",
                        adv->idea_id, params->prog_ctr_thr_ratio());
            }
            if (mincpm_ratio_type & PROG_MINCPM_RATIO && params->prog_mincpm_ratio() >= 0) {
                mincpm_ratio_vec.push_back(params->prog_mincpm_ratio());
                CDEBUG_LOG("prog_adv[%lu] push back prog_mincpm_ratio[%f]",
                        adv->idea_id, params->prog_mincpm_ratio());
            }
        }

        // 鍐峰惎鍔ㄦ祦閲忎笉鍙備笌鏂板箍鍛婄殑闂ㄦ璋冩暣
        bool cold_boot_pv = false;
        if (g_switches_on(fix_cold_boot_pv_thr_adjust) && (TD(q_ctx)._cold_boot_info.cold_boot_tag() == COLD_BOOT_PV)) {
            cold_boot_pv = true;
            CDEBUG_LOG("cold_boot_tag[%u], ideaid[%lu] hit cold_boot_pv, skip new adv thr ratio adjust",
                             TD(q_ctx)._cold_boot_info.cold_boot_tag(), adv->idea_id);
        }
        // 鏂板箍鍛婂鎴蜂綋楠岀浉鍏崇瓥鐣ラ棬妲涜皟鏁?
        if (g_switches_on(new_adv_thr_ratio_adjust) && adv->new_adv_flag && !cold_boot_pv) {
            int is_hit_whitelist = 0;
            if (!g_switches_on(is_effect_full_flow)) {
                if (NewAdvFlagWhitelistDict::seek(adv->user_id, USERID_TYPE) != NULL || 
                    NewAdvFlagWhitelistDict::seek(adv->plan_id, PLANID_TYPE) != NULL ||  
                    NewAdvFlagWhitelistDict::seek(adv->unit_id, UNITID_TYPE) != NULL || 
                    NewAdvFlagWhitelistDict::seek(adv->idea_id, IDEAID_TYPE) != NULL) {
                    is_hit_whitelist = 1;
                    CDEBUG_LOG("ideaid[%lu] hit new_adv_thr_ratio_adjust_by_whitelist set is_hit_whitelist[%u]",
                                     adv->idea_id, is_hit_whitelist);
                }
            }
            if (g_switches_on(is_effect_full_flow) || is_hit_whitelist == 1) { 
                // 鏂板箍鍛? minbid 闂ㄦ闃堝€肩郴鏁拌皟鏁?
                if (minbid_ratio_type & NEW_ADV_MINBID_RATIO && params->new_adv_minbid_ratio() >= 0) {
                    minbid_ratio_vec.push_back(params->new_adv_minbid_ratio());
                    adv->is_valid_minbid_ratio = 1;
                    CDEBUG_LOG("new adv[%lu] minbid ratio adjust minbid_ratio[%f]",
                                     adv->idea_id, params->new_adv_minbid_ratio());
                }
                // 鏂板箍鍛? mincpm 闂ㄦ闃堝€肩郴鏁拌皟鏁?
                if (mincpm_ratio_type & NEW_ADV_MINCPM_RATIO && params->new_adv_mincpm_ratio() >= 0) {
                    mincpm_ratio_vec.push_back(params->new_adv_mincpm_ratio());
                    adv->is_valid_mincpm_ratio = 1;
                    CDEBUG_LOG("new adv[%lu] mincpm ratio adjust mincpm_ratio[%f]",
                                     adv->idea_id, params->new_adv_mincpm_ratio());
                }
                // 鏂板箍鍛? ctr 闂ㄦ闃堝€肩郴鏁拌皟鏁?
                if (ctr_thr_ratio_type & NEW_ADV_CTR_THR_RATIO && params->new_adv_ctr_ratio() >= 0) {
                    ctr_thr_ratio_vec.push_back(params->new_adv_ctr_ratio());
                    adv->is_valid_minctr_ratio = 1;
                    CDEBUG_LOG("new adv[%lu] ctr_thr ratio adjust ctr_thr_ratio[%f]",
                                     adv->idea_id, params->new_adv_ctr_ratio());
                }
            }
        }

        if (!minbid_ratio_vec.empty()) {
            std::sort(minbid_ratio_vec.begin(), minbid_ratio_vec.end());
            if (g_switches_on(new_adv_minbid_pro_adjust) && 
                    adv->is_valid_minbid_ratio == 1) {
                // minbid 闂ㄦ鍙栨洿灏?
                adv->minbid_ratio = 
                        (*(minbid_ratio_vec.end() - 1) > params->new_adv_minbid_ratio()) ? 
                            params->new_adv_minbid_ratio() : *(minbid_ratio_vec.end() - 1);
                CDEBUG_LOG("new adv compare new_adv_minbid_ratio[%f] and ori_minbid_ratio[%f]", 
                                params->new_adv_minbid_ratio(), *(minbid_ratio_vec.end() - 1));
            } else {
                adv->minbid_ratio = (*(minbid_ratio_vec.end() - 1) >= 0) ? *(minbid_ratio_vec.end() - 1) : 1;
            }
            CDEBUG_LOG("adv[%lu] minbid_ratio is[%f]", adv->idea_id, adv->minbid_ratio);
        }
        if (!ctr_thr_ratio_vec.empty()) {
            std::sort(ctr_thr_ratio_vec.begin(), ctr_thr_ratio_vec.end());
            adv->ctr_thr_ratio = (*ctr_thr_ratio_vec.begin() >= 0)? *ctr_thr_ratio_vec.begin() : 1;
            CDEBUG_LOG("adv[%lu] ctr_thr_ratio is[%f]", adv->idea_id, adv->ctr_thr_ratio);
        }
        if (!mincpm_ratio_vec.empty()) {
            std::sort(mincpm_ratio_vec.begin(), mincpm_ratio_vec.end());
            if (g_switches_on(new_adv_mincpm_pro_adjust) && 
                    adv->is_valid_mincpm_ratio == 1) {
                // mincpm 闂ㄦ鍙栨洿灏?
                adv->mincpm_ratio = 
                        (*(mincpm_ratio_vec.end() - 1) > params->new_adv_mincpm_ratio()) ? 
                            params->new_adv_mincpm_ratio() : *(mincpm_ratio_vec.end() - 1);
                CDEBUG_LOG("new adv compare new_adv_mincpm_ratio[%f] and ori_mincpm_ratio[%f]", 
                                params->new_adv_mincpm_ratio(), *(mincpm_ratio_vec.end() - 1));
            } else {
                adv->mincpm_ratio = (*(mincpm_ratio_vec.end() - 1) >= 0)? *(mincpm_ratio_vec.end() - 1) : 1;
            }
            CDEBUG_LOG("adv[%lu] mincpm_ratio is[%f]", adv->idea_id, adv->mincpm_ratio);
        }
        if (!cpm_thr_ratio_vec.empty()) {
            std::sort(cpm_thr_ratio_vec.begin(), cpm_thr_ratio_vec.end());
            adv->cpm_thr_ratio = (*(cpm_thr_ratio_vec.end() - 1) >= 0)? *(cpm_thr_ratio_vec.end() - 1) : 1;
            CDEBUG_LOG("adv[%lu] cpm_thr_ratio is[%f]", adv->idea_id, adv->cpm_thr_ratio);
        }
        iter++;
    }
    return 0;
}

int andersen_style_transfer(QueryContext* q_ctx,
            uint64_t gid,
            const PluginParams* params,
            adv_list_t* advlist,
            void* extra_params, int run_level) {
    CHECK_STAT((advlist != NULL && params != NULL),
            -1, "advlist or params is null");
    return 0;
}

char BES_OCPC_TO_OCPM_MUL_SRC_DICT[] = "bes_ocpc_to_ocpm_mul_src_dict";
char BES_OCPC_TO_OCPM_MEDIA_DICT[] = "bes_ocpc_to_ocpm_media_dict";
char BES_OCPC_TO_OCPM_BLACK_LIST_DICT[] = "bes_ocpc_to_ocpm_black_list_dict";
int set_ocpc_to_ocpm_mul_src(QueryContext* q_ctx,
            uint64_t gid, 
            const PluginParams* params,
            adv_list_t* advlist,
            void* extra_params, int run_level) {
    CDEBUG_LOG("come into set_ocpc_to_ocpm_mul_src success");
    CHECK_STAT((advlist != NULL && params != NULL),
            -1, "advlist or params is null");
    
    uint32_t src_id = 0;
    src_id = get_src_by_run_level(q_ctx, gid, run_level);

    const uint32_t cmatch = TD(q_ctx).aspreq_data.cmatch[0];
    const char* app_sid = TD(q_ctx).aspreq_data.chargelog[0].app_sid;
    const char* tu = TD(q_ctx).aspreq_data.chargelog[0].tu;

    if (g_switches_on(bes_ocpc_to_ocpm_v2)) {
        if (BesOcpcToOcpmMediaDict::seek(cmatch, app_sid, tu) != NULL) {
            CDEBUG_LOG("ocpc_to_ocpm_media->cmatch[%u] app_sid[%s] tu[%s] seek dict succ !!!", cmatch, app_sid, tu);
        } else if (BesOcpcToOcpmMediaDict::seek(cmatch, app_sid, "*") != NULL) {
            CDEBUG_LOG("ocpc_to_ocpm_media->cmatch[%u] app_sid[%s] tu[*] seek dict succ !!!", cmatch, app_sid);
        } else if (BesOcpcToOcpmMediaDict::seek(cmatch, "*", "*") != NULL) {
            CDEBUG_LOG("ocpc_to_ocpm_media->cmatch[%u] app_sid[*] tu[*] seek dict succ !!!", cmatch);
        } else {
            CDEBUG_LOG("ocpc_to_ocpm_media->cmatch[%u] app_sid[%s] tu[%s] seek dict fail, rerurn ...",
                    cmatch, app_sid, tu);
            return 0;
        }
    }

    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
        advt_data_t* adv = *iter;

        // bes 屏蔽老代码，只保留ocpm 标记功能
        if (g_switches_on(bes_ocpc_to_ocpm_v1)) {

            // 度小店预算先不切OCPM预算
            if (g_switches_on(bes_ocpc_to_ocpm_v6) && adv->etrade == ESHOP_AD_SOURCE) {
                CDEBUG_LOG("ocpc_to_ocpm->unit_id[%llu] etrade[%u] is duxiaodian, continue ...",
                        adv->unit_id, adv->etrade);
                continue;
            }

            //非OCPX的广告(bid_type=3)不切OCPM计费
            if (g_switches_on(bes_ocpc_to_ocpm_v9) && adv->bid_type != OCPC_BID_TYPE) {
                CDEBUG_LOG("ocpc_to_ocpm->unit_id[%llu] is not ocpx_bid_type, continue ...", adv->unit_id);
                continue;
            }

            // 新逻辑 开关开 黑名单  开关关 白名单
            bool dict_seek = false;
            if (g_switches_on(bes_ocpc_to_ocpm_v8)){
                dict_seek = true;
                if (BesOcpcToOcpmBlackListDict::seek(adv->user_id, adv->unit_id) != NULL) {
                    dict_seek = false;
                    CDEBUG_LOG("ocpc_to_ocpm->user_id[%u] unit_id[%llu] seek black list dict succ[%d] !!!", 
                            adv->user_id, adv->unit_id, dict_seek);
                } else if (BesOcpcToOcpmBlackListDict::seek(adv->user_id, 0) != NULL) {
                    dict_seek = false; 
                    CDEBUG_LOG("ocpc_to_ocpm->user_id[%u] unit_id[0] seek black list dict succ[%d] !!!", 
                            adv->user_id, dict_seek);
                }
            } else {
                if (BesOcpcToOcpmMulSrcDict::seek(src_id, adv->unit_id) != NULL) {
                    dict_seek = true;
                    CDEBUG_LOG("ocpc_to_ocpm->srcid[%u] unit_id[%llu] seek dict succ[%d] !!!", 
                            src_id, adv->unit_id, dict_seek);
                } else if (BesOcpcToOcpmMulSrcDict::seek(0, adv->unit_id) != NULL) {
                    dict_seek = true;
                    CDEBUG_LOG("ocpc_to_ocpm->srcid[0] unit_id[%llu] seek dict succ[%d] !!!",
                            adv->unit_id, dict_seek);
                }
            }

            if (dict_seek) {
                adv->ocpm_level = FROM_OCPC_SECOND_LEVEL;
                adv->charge_mode = 4;
                CDEBUG_LOG("ocpc_to_ocpm->unit[%lu] set ocpm_level[%u] charge_mode[%u] ", 
                        adv->unit_id,  adv->ocpm_level, adv->charge_mode);
            }
        }
    }
    return 0;
}

int select_mining_type(QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((advlist != NULL && params != NULL),
            -1, "advlist or params is null");
    
    uint32_t mining_type = params->mining_type();
    CDEBUG_LOG("huichuan src_id mining_type[%u]",mining_type);
    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        advt_data_t* adv = *iter;
        CDEBUG_LOG("huichuan adv mining_type[%u]", adv->mining_type);
        if (adv->mining_type != mining_type) {
            DEBUG_RECORD_DELETED_ADV((*iter), "not match mining_type");
            RECORD_ADV_MONITOR(q_ctx, *iter, MINING_TYPE_FLT_NUM, -1);
            CDEBUG_LOG("filter adv[%lu] for huichuan youxi not match mining_type[%u]",
                                        adv->idea_id, adv->mining_type);
            iter = advlist->delete_adv(iter, MINING_TYPE_FLT_NUM);
        }
        else {
            iter++;
        }
    }

    return 0;
} 

char BES_COLD_BOOT_SUPPORT_DICT[] = "bes_cold_boot_support_dict";
static const uint32_t MIN_ROIQ = 1000;
int bes_search_default_roiq(QueryContext* q_ctx, advt_data_t* adv) {
    CHECK_STAT((q_ctx != NULL && adv != NULL), -1, "q_ctx or adv is null");
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    const char* tu = aspreq_data.chargelog[0].tu;
    uint32_t trans_type = adv->trans_type;
    uint32_t tmp_res = 0;
    const feed::feedas::new_dict::z::BesColdBootSupportDict::V* res_ptr = NULL;
    if ((res_ptr = BesColdBootSupportDict::seek(tu, trans_type)) != NULL) {
        tmp_res = res_ptr->def_roiq();
    } else if ((res_ptr = BesColdBootSupportDict::seek("*", trans_type)) != NULL) {
        tmp_res = res_ptr->def_roiq();
    } else {
        CDEBUG_LOG("do not find adv[%lu] in dict",
                adv->idea_id);
    }
    adv->roiq = max(adv->roiq, tmp_res);
    return 0;
}

//bes鍐峰惎鍔ㄥ箍鍛婇€€鍑烘壎鎸?
char BES_COLDBOOT_QUIT_THR_DICT[] = "bes_coldboot_quit_thr_dict";
char BES_COLDBOOT_QUIT_WHITELIST[] = "bes_coldboot_quit_whitelist";
int bes_coldboot_adv_quit(QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((NULL != advlist && NULL != params),
            -1, "advlist or params is null");
    
    ThreadData& td = TD(q_ctx);
    //鍖呭惈鍐嶈惀閿€骞垮憡
    if (td._bes_pv_need_strong_support) {
        CDEBUG_LOG("bes pv need strong support");
        return 0;
    }      
    if (g_switches_on(bes_support_order_change) && 
            td._bes_pv_need_cpm_support) {
        CDEBUG_LOG("bes pv need cpm support");
        return 0;
    }

    if (g_switches_on(bes_boost_explore_switch) &&
            td._bes_boost_pv_level != BES_BOOST_PV_LEVEL_NO) {
        CDEBUG_LOG("bes_coldboot_adv_quit->hit bes_boost_pv_level[%u], continue ...", td._bes_boost_pv_level);
        return 0;
    }

    //鍒濆鍖?
    td._bes_pv_need_coldboost_support = false;
    const uint32_t bes_support_type_need_tu_quit = PD()->global_params_conf->bes_support_type_need_tu_quit();
    if (g_switches_on(bes_support_tu_blacklist) && 
            td._bes_pv_hit_tu_blacklist &&
            ((bes_support_type_need_tu_quit & BES_SUPPORT_COLDBOOT) > 0)) {
        CDEBUG_LOG("bes coldboot bes_support_type[%d] need tu blacklist quit", BES_SUPPORT_COLDBOOT);
        return 0;
    }
    //杈惧埌鏁翠綋棰勭畻锛岀洿鎺ラ€€鍦?
    if (g_switches_on(bes_support_quit_total)) {
        uint64_t total_cpm_thr = PD()->global_params_conf->bes_coldboot_total_cpm_thr();
        if (td._bes_coldboot_total_cpm >= total_cpm_thr) {
            CDEBUG_LOG("bes coldboot quit: cur total cpm[%llu], total cpm thr[%llu]",
                    td._bes_coldboot_total_cpm, total_cpm_thr);
            return 0;
        } else {
            CDEBUG_LOG("bes coldboot goon: cur total cpm[%llu], total cpm thr[%llu]",
                    td._bes_coldboot_total_cpm, total_cpm_thr);
        }
    }
    
    //鍗曞厓缁村害閫€鍦?
    if (g_switches_on(bes_coldboot_move)) {
        CDEBUG_LOG("bes_coldboot_ads_quit_new is on");
        const feed::feedas::new_dict::z::BesColdbootQuitThrDict::V* result_ptr = NULL;
        //閬嶅巻骞垮憡闃熷垪锛屽垽鏂箍鍛奿s_bes_cold_boot
        for (iterator iter = advlist->begin(); iter != advlist->end(); iter++) {
            advt_data_t* adv = *iter;
            CDEBUG_LOG("adv[%llu] begin", adv->user_id);
            if (adv->is_bes_cold_boot || adv->is_bes_cpmdelta_support) {
                uint64_t cpm_thr = 0;
                uint32_t click_thr = 0;
                uint32_t conv_thr = 0;
                //璇昏瘝鍏稿彇闃堝€?
                if ((result_ptr = BesColdbootQuitThrDict::seek(adv->user_id)) != NULL) {
                    cpm_thr = result_ptr->cpm_thr();
                    click_thr = result_ptr->click_thr();
                    conv_thr = result_ptr->conv_thr();
                    CDEBUG_LOG("find user_id[%llu] cpm_thr[%lu] click_thr[%lu] conv_thr[%lu]", 
                            adv->user_id, cpm_thr, click_thr, conv_thr);
                } else {
                    //璇诲彇global_params涓粯璁ら槇鍊?        
                    cpm_thr = PD()->global_params_conf->bes_coldboot_quit_cpm_thr();
                    click_thr = PD()->global_params_conf->bes_coldboot_quit_click_thr();
                    conv_thr = PD()->global_params_conf->bes_coldboot_quit_conv_thr();
                    CDEBUG_LOG("adv[%llu] use default cpm_thr[%lu] click_thr[%lu] conv_thr[%lu]", 
                            adv->user_id, cpm_thr, click_thr, conv_thr);
                }
                
                //鍒ゆ柇cpm銆佺偣鍑汇€佽浆鍖栨槸鍚︽弧瓒抽€€鍦烘潯浠?
                if (adv->unit_day_cold_boot_cpm_decay >= cpm_thr || 
                        adv->unit_total_clicks >= click_thr ||
                        adv->unit_total_convs >= conv_thr) {
                    adv->is_bes_cold_boot = false;
                    adv->is_bes_cpmdelta_support = false;
                    CDEBUG_LOG("unit_id[%llu] quit coldboot: cpm[%lu], cpm_thr[%lu], "
                            "click[%u], click_thr[%u], conv[%u], conv_thr[%u]", 
                            adv->unit_id, adv->unit_day_cold_boot_cpm_decay, cpm_thr,
                            adv->unit_total_clicks, click_thr, adv->unit_total_convs, conv_thr);
                } else {
                    adv->is_bes_cold_boot = true;                    
                    adv->is_need_cpm_support = true;
                    adv->bes_support_type_new = adv->bes_support_type_new | BES_SUPPORT_COLDBOOT;
                    td._bes_pv_need_coldboost_support = true;
                    CDEBUG_LOG("adv[%lu] need coldboot[%d] support_type[%u] and pv need coldboot[%d]", 
                            adv->unit_id, adv->is_need_cpm_support, 
                            adv->bes_support_type_new, td._bes_pv_need_coldboost_support);    
                }
            } else {
                CDEBUG_LOG("adv[%llu] not bes_cold_boot and pv_need_coldboot[%d]", 
                        adv->unit_id, td._bes_pv_need_coldboost_support);
            }
        }
    } else {
        if (g_switches_on(bes_coldboot_ads_quit)) {
            CDEBUG_LOG("bes_coldboot_ads_quit is on");
            const feed::feedas::new_dict::z::BesColdbootQuitThrDict::V* result_ptr = NULL;
            //閬嶅巻骞垮憡闃熷垪锛屽垽鏂箍鍛奿s_bes_cold_boot
            for (iterator iter = advlist->begin(); iter != advlist->end(); iter++) {
                advt_data_t* adv = *iter;
                CDEBUG_LOG("adv[%llu] begin", adv->user_id);
                //鍛戒腑鐧藉悕鍗曞瓧鍏?,璺宠繃閫€鍑烘壎鎸侀€昏緫    
                if (g_switches_on(bes_coldboot_quit_whitelist)) {
                    CDEBUG_LOG("bes_coldboot_quit_whitelist is on");
                    if (BesColdbootQuitWhitelist::seek(adv->unit_id) != NULL) {
                        CDEBUG_LOG("find unit_id[%llu] in whitelist", adv->unit_id);
                        continue;
                    } else {
                        CDEBUG_LOG("unit_id[%llu] not hit whitelist", adv->unit_id);
                    }
                } 
                if (adv->is_bes_cold_boot) {
                    uint32_t click_thr = 0;
                    uint32_t conv_thr = 0;
                    uint64_t cpm_thr = 0;
                    if (g_switches_on(bes_coldboot_ads_quit_by_cpm)) {
                        if ((result_ptr = BesColdbootQuitThrDict::seek(adv->user_id)) != NULL) {
                            cpm_thr = result_ptr->cpm_thr();
                            CDEBUG_LOG("find user_id[%llu] cpm_thr[%lu]", adv->user_id, cpm_thr);
                        } else {
                            //璇诲彇global_params涓粯璁pm闃堝€?        
                            cpm_thr = PD()->global_params_conf->bes_coldboot_quit_cpm_thr();
                            CDEBUG_LOG("adv[%llu] use default cpm_thr[%lu]", adv->user_id, cpm_thr);
                        }
                        if (adv->unit_day_cold_boot_cpm_decay >= cpm_thr) {
                            adv->is_bes_cold_boot = false;
                            CDEBUG_LOG("unit_id[%llu] quit coldboot: cpm[%lu], cpm_thr[%lu]", 
                                adv->unit_id, adv->unit_day_cold_boot_cpm_decay, cpm_thr);
                            continue;
                        }
                    }
                    //鏌ラ槇鍊煎瓧鍏?
                    if ((result_ptr = BesColdbootQuitThrDict::seek(adv->user_id)) != NULL) {
                        click_thr = result_ptr->click_thr();
                        conv_thr = result_ptr->conv_thr();
                        CDEBUG_LOG("find user_id[%llu] click_thr[%lu] conv_thr[%lu]", 
                                adv->user_id, click_thr, conv_thr);
                    } else {
                        //璇诲彇global_params涓粯璁ょ偣鍑昏浆鍖栭槇鍊?
                        click_thr = PD()->global_params_conf->bes_coldboot_quit_click_thr();
                        conv_thr = PD()->global_params_conf->bes_coldboot_quit_conv_thr();
                        CDEBUG_LOG("adv[%llu] use default click_thr[%lu] conv_thr[%lu]", 
                                adv->user_id, click_thr, conv_thr);
                    }
                    
                    //鍒ゆ柇鐐瑰嚮鍜岃浆鍖栨槸鍚﹀ぇ浜庨槇鍊?
                    if (g_switches_on(bes_coldboot_quit_total)) {
                        //浣跨敤鍘嗗彶鐐瑰嚮銆佽浆鍖栨暟鍋氶€€鍦?
                        if (adv->unit_total_clicks >= click_thr ||
                                adv->unit_total_convs >= conv_thr) {
                            adv->is_bes_cold_boot = false;
                            CDEBUG_LOG("unit_id[%lu] quit coldboot: total_click[%lu], "
                                    "thr[%lu], total_conv[%lu] thr[%lu]", 
                                    adv->unit_id, adv->unit_total_clicks, click_thr, adv->unit_total_convs, conv_thr);
                        }
                    } else {
                        //浣跨敤褰撳ぉ鐐瑰嚮銆佽浆鍖栨暟鍋氶€€鍦?
                        if (adv->unit_day_clicks >= click_thr ||
                                adv->unit_day_convs >= conv_thr) {
                            adv->is_bes_cold_boot = false;
                            CDEBUG_LOG("unit_id[%llu] quit coldboot: click[%lu], thr[%lu], conv[%lu] thr[%lu]", 
                                    adv->unit_id, adv->unit_day_clicks, click_thr, adv->unit_day_convs, conv_thr);
                        }
                    }
                } else {
                    CDEBUG_LOG("adv[%llu] not bes_cold_boot", adv->unit_id);
                }
            }
        }
    }
    return 0;
}

//adjust the pricesort_q to help some cmatch before sort in price module
int bes_adjust_for_sort(
    QueryContext* q_ctx,
    uint64_t gid,
    const PluginParams* params,
    adv_list_t* advlist,
    void* extra_params, int run_level)
{
    CHECK_STAT((q_ctx != NULL && advlist != NULL && params != NULL),
     -1, "q_ctx or advlist or params is null");

    for (iterator it = advlist->begin(); it != advlist->end(); ++it) {
        if ((*it)->is_bes_tag_target_ad) {
            CDEBUG_LOG("bes_tag_to_ad_support is on and adv[%lu] is tag target ad", (*it)->idea_id);
            if (params->has_bes_tag_target_ad_sort_ratio()) {
                uint64_t pricesort_q_before = (*it)->pricesort_q;
                float support_ratio = params->bes_tag_target_ad_sort_ratio();
                (*it)->pricesort_q = static_cast<uint64_t>((*it)->pricesort_q * support_ratio);
                CDEBUG_LOG("adv[%lu] for bes_tag_target_ad support_ratio[%0.1f] pricesort_q_before[%u] and pricesort_q_now[%u]",
                           (*it)->idea_id, support_ratio, pricesort_q_before, (*it)->pricesort_q);
            }
            if (params->has_bes_tag_target_ad_adcpm_ratio()) {
                float ad_cpm_ratio_before = (*it)->ad_cpm_ratio;
                float support_adcpm_ratio = params->bes_tag_target_ad_adcpm_ratio();
                (*it)->ad_cpm_ratio = (*it)->ad_cpm_ratio * support_adcpm_ratio;
                CDEBUG_LOG("adv[%lu] for bes_tag support_adcpm_ratio[%0.1f] ad_cpm_ratio_bef[%0.1f] and ad_cpm_ratio_now[%0.1f]",
                                 (*it)->idea_id, support_adcpm_ratio, ad_cpm_ratio_before, (*it)->ad_cpm_ratio());
            }
        }

        CDEBUG_LOG("adjust pricesort_q using ratio: [%0.1f]", (*it)->adv_sort_ratio);
        //update pricesort_score, multarget_pricesort_score
        uint64_t pricesort_q_before = (*it)->pricesort_q;
        (*it)->pricesort_q = static_cast<uint64_t>((*it)->pricesort_q * (*it)->adv_sort_ratio);
        CDEBUG_LOG("for sort ratio: pricesort_q[%u], pricesort_q_before[%u], adv_sort_ratio[%0.1f]",
        (*it)->pricesort_q, pricesort_q_before, (*it)->adv_sort_ratio);
        (*it)->pricesort_score = (*it)->pricesort_q * (*it)->bid;
        CDEBUG_LOG("for sort pricesort_score: pricesort_score[%u], pricesort_q[%u], bid[%u]",
        (*it)->pricesort_score, (*it)->pricesort_q, (*it)->bid());
        (*it)->multarget_pricesort_score = static_cast<double>((*it)->pricesort_q * (*it)->bid) -(*it)->ue_loss;
        CDEBUG_LOG("for sort pricesort_score: multarget_pricesort_score[%.2f], "
                         "pricesort_q[%u], bid[%u], ue_loss[%.2f]",
        (*it)->multarget_pricesort_score, (*it)->pricesort_q, (*it)->bid(), (*it)->ue_loss);
    }
    return 0;
}

int select_idea_srcid(QueryContext* q_ctx,
                      uint64_t gid,
                      const PluginParams* params,
                      adv_list_t* advlist,
                      void* extra_params, int run_level) {
    CHECK_STAT((NULL != advlist && NULL != params),
                -1, "advlist or params is null");

    if (!g_switches_on(game_midpage_select_idea_srcid)) {
        return 0;
    }

    for (iterator iter = advlist->begin(); iter != advlist->end();) {
        advt_data_t* adv = *iter;
        if (adv->idea_src_id != adv->src_id) {//TODO:杩欓噷鏄笉鏄湁闂?
            DEBUG_RECORD_DELETED_ADV((*iter), "not match src_id");
            RECORD_ADV_MONITOR(q_ctx, *iter, IDEA_SRCID_FLT_NUM, -1);
            CDEBUG_LOG("filter adv[%lu] idea_src_id[%u] for huichuan game not match req src_id[%u]",
                       adv->idea_id, adv->idea_src_id, adv->src_id);
            iter = advlist->delete_adv(iter, IDEA_SRCID_FLT_NUM);
        } else {
            iter++;
        }
    }

    return 0;
}

int set_status_mul_src(QueryContext* q_ctx, 
        uint64_t gid, 
        const PluginParams* params, 
        adv_list_t* advlist, 
        void* extra_params, int run_level) {
    CHECK_STAT((NULL != advlist && NULL != params),
                -1, "advlist or params is null");
    // set mul_src params
    uint32_t src_id = 0;
    //浣跨敤run_level鏉ヨ幏鍙杝rcid,鎻掍欢鑳藉湪gid鍜屽骞垮憡浣嶉槦鍒椾袱绉嶇骇鍒嚜閫傚簲
    src_id = get_src_by_run_level(q_ctx, gid, run_level);
    
    //鍒ゆ柇璇ユ祦閲忔槸鍚︿负鏄庣ず娴侀噺
    if (g_switches_on(src_bid_ratio_update)) {
        TD(q_ctx).aspreq_data.is_mingshi_src_id = 0;
        std::string mingshi_product_type_list = PD()->global_params_conf->mingshi_product_type();
        std::vector<std::string> mingshi_product_type_vector;
        boost::split(mingshi_product_type_vector, mingshi_product_type_list, boost::is_any_of(","));
        char value_buf[NORMAL_BUFFER_LEN] = {'\0'};
        snprintf(value_buf, NORMAL_BUFFER_LEN, "%d", TD(q_ctx).aspreq_data.as_product_type);
        if (std::find(mingshi_product_type_vector.begin(), mingshi_product_type_vector.end(), value_buf) 
                != mingshi_product_type_vector.end()) {
            TD(q_ctx).aspreq_data.is_mingshi_src_id = 1;
            CDEBUG_LOG("set src_id[%u] is_mingshi_src_id[%d]", src_id, TD(q_ctx).aspreq_data.is_mingshi_src_id);
        }
    }
    const SrcParamsDesc* src_params_desc = PD()->get_src_params_desc(src_id);
    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
        advt_data_t* adv = *iter;
        if (src_params_desc) {
            //set minbid
            adv->minbid = src_params_desc->minbid() > 0 ? src_params_desc->minbid() : adv->minbid;
            CDEBUG_LOG("adv[%lu] minbid change to[%u]", adv->idea_id, adv->minbid);
            //璇诲彇璇ュ箍鍛奻type锛屽垽鏂崟閫夈€佸閫夈€佷紭閫?
            if (g_switches_on(src_bid_ratio_update)) {
                uint32_t ftype_num = 0;
                if (g_switches_on(fix_zero_ftype_judge)) {
                    for (uint32_t i = 0, j = 1; i < 32; ++i, j <<= 1) {
                        if ((adv->ad_lib_src & j) != 0) {
                            ftype_num += 1;
                        }
                    }
                } else {
                    for (uint32_t i = 0, j = 1; i < 16; ++i, j <<= 1) {
                        if ((adv->ad_lib_src & j) != 0) {
                            ftype_num += 1;
                        }
                    }
                }
                if (TD(q_ctx).aspreq_data.is_mingshi_src_id) {
                    switch (ftype_num) {
                        case 0:
                            adv->bid_ratio = src_params_desc->src_bid_ratio() > 0 ? 
                                    src_params_desc->src_bid_ratio() : adv->bid_ratio;
                            CDEBUG_LOG("adv[%lu] zero_ftype set src_bid_ratio[%0.3f]", 
                                    adv->idea_id, adv->bid_ratio);
                            break;
                        case 1:
                            adv->bid_ratio = src_params_desc->src_bid_ratio_default() > 0 ? 
                                    src_params_desc->src_bid_ratio_default() : adv->bid_ratio;
                            CDEBUG_LOG("adv[%lu] single_ftype set default_bid_ratio[%0.3f]", 
                                    adv->idea_id, adv->bid_ratio);
                            break;
                        default:
                            adv->bid_ratio = src_params_desc->src_bid_ratio_default() > 0 ? 
                                    src_params_desc->src_bid_ratio_default() : adv->bid_ratio;
                            CDEBUG_LOG("adv[%lu] multi_ftype set default_bid_ratio[%0.3f]", 
                                    adv->idea_id, adv->bid_ratio);
                            break;
                    }
                } else {
                    adv->bid_ratio = src_params_desc->src_bid_ratio() > 0 ? 
                            src_params_desc->src_bid_ratio() : adv->bid_ratio;
                    CDEBUG_LOG("src_id[%u] not mingshi adv[%lu] set src_bid_ratio[%0.3f]", src_id, 
                            adv->idea_id, adv->bid_ratio);
                }
            }
        }
    }
    return 0;
}

char KAN_OCPC_FEEDBACK_CMATCH_DICT[] = "kan_ocpc_feedback_dict_by_cmatch_dict";
char KAN_OCPC_FEEDBACK_CMATCH_LEVEL_DICT[] = "kan_ocpc_feedback_cmatch_level_dict";
 
int kan_ocpcfeedback_reach_adjust_coe(
    QueryContext* q_ctx,
    uint64_t gid,
    const PluginParams* params,
    adv_list_t* advlist,
    void* extra_params, int run_level) {

    CHECK_STAT((NULL != advlist && NULL != params),
                -1, "advlist or params is null");

    uint32_t src_id = 0;
    //浣跨敤run_level鏉ヨ幏鍙杝rcid,鎻掍欢鑳藉湪gid鍜屽骞垮憡浣嶉槦鍒椾袱绉嶇骇鍒嚜閫傚簲
    src_id = get_src_by_run_level(q_ctx, gid, run_level);

    uint32_t kan_get_all_flow_reach_coe = 
        params->kan_get_all_flow_reach_coe();
    uint32_t reach_coe_ftype_control = 
    params->reach_coe_ftype_control();

    const feed::feedas::new_dict::z::OcpcFeedbackSmallFlowDictByCmatchDict::V* kan_ocpc_feedback_small_dict_ptr = NULL;
    const feed::feedas::new_dict::z::OcpcFeedbackCmatchLevelDict::V* kan_ocpc_feedback_cmatch_level_dict_ptr = NULL;

    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
        advt_data_t* adv = *iter;
        if (reach_coe_ftype_control != 0 && (adv->ad_lib_src & reach_coe_ftype_control) == 0) {
            CDEBUG_LOG("kan reach coe ftype control past. ad_unit[%lu],target_ftype[%lu], ad_ftype[%lu]",
                adv->unit_id, reach_coe_ftype_control, adv->ad_lib_src);
            continue;
        }

        int cmatch_level = DEFAULT_FEEDBACK_LEVEL;
        if ((kan_ocpc_feedback_cmatch_level_dict_ptr = OcpcFeedbackCmatchLevelDict::seek(src_id)) != NULL){
            cmatch_level = kan_ocpc_feedback_cmatch_level_dict_ptr->level();
        }
        if (cmatch_level != DEFAULT_FEEDBACK_LEVEL && 
                (kan_ocpc_feedback_small_dict_ptr = OcpcFeedbackSmallFlowDictByCmatchDict::seek(adv->unit_id, cmatch_level)) != NULL) {
            adv->reach_adjust_coe = kan_ocpc_feedback_small_dict_ptr->reach_adjust_coe(); 
            adv->price_adjust_coe = kan_ocpc_feedback_small_dict_ptr->price_adjust_coe(); 
            CDEBUG_LOG("kan read unit_id[%lu] src_id[%u] success adjust_coe:[%f]",
                    adv->unit_id, src_id, adv->reach_adjust_coe);
        }else if (kan_get_all_flow_reach_coe > 0) {
            CDEBUG_LOG("get kan default reach coe from cmatch_reach_dict");
            int default_level = DEFAULT_FEEDBACK_LEVEL; 
            const feed::feedas::new_dict::z::OcpcFeedbackSmallFlowDictByCmatchDict::V* default_level_res_ptr = NULL;
            if ((default_level_res_ptr = OcpcFeedbackSmallFlowDictByCmatchDict::seek(adv->unit_id, default_level)) != NULL) {
                adv->reach_adjust_coe = default_level_res_ptr->reach_adjust_coe();
                adv->price_adjust_coe = default_level_res_ptr->price_adjust_coe();
                CDEBUG_LOG("kan unitid[%lu] get all flow reach[%f] from cmatch_reach_dict", 
                    adv->unit_id, adv->reach_adjust_coe);
            }
        }

    }
    return 0;
}

char BES_RTA_ADJUST_RATIO_DICT[] = "bes_rta_adjust_ratio_dict";
int set_bes_rta_adjust_ratio(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    
    CHECK_STAT((q_ctx != NULL && advlist != NULL && params != NULL), 
            -1, "q_ctx or advlist or params is null");
    
    (void) gid;
    (void) extra_params;
    (void) run_level;
    
    if (advlist->empty()) {
        CDEBUG_LOG("advlist is empty");
        return 0;
    }
    
    ThreadData& td = TD(q_ctx);    
    const char* tu = td.aspreq_data.chargelog[0].tu;
    
    if (g_switches_on(enable_bes_rta_adjust_ratio)) {
        
        CDEBUG_LOG("enable_bes_rta_adjust_ratio");
        for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
            advt_data_t* adv = *iter;
            CHECK_STAT(adv != NULL, -1, "adv is null");
            
            bool hit_flag = false;
            adv->is_need_rta_adjust = false;
            const feed::feedas::new_dict::z::BesRtaAdjustRatioDict::V* result_ptr = NULL;
            //rta_bid_type: RTA_BID=1, RTA_RISE=2
            if ((result_ptr = BesRtaAdjustRatioDict::seek(adv->user_id, tu, adv->rta_bid_type)) != NULL) {
                hit_flag = true;
                CDEBUG_LOG("adv[%llu] rta_bid_type[%u] tu[%s] seek data in bes_rta_adjust_ratio_dict, hit_flag[%d]", 
                        adv->user_id, adv->rta_bid_type, tu, hit_flag);  
            } else if ((result_ptr = BesRtaAdjustRatioDict::seek(adv->user_id, "0", adv->rta_bid_type)) != NULL){
                hit_flag = true;
                CDEBUG_LOG("adv[%llu] rta_bid_type[%u] seek data in bes_rta_adjust_ratio_dict, hit_flag[%d]", 
                        adv->user_id, adv->rta_bid_type, hit_flag);
            } else {
                CDEBUG_LOG("adv[%llu] rta_bid_type[%u] tu[%s] not found in bes_rta_adjust_ratio_dict, hit_flag[%d]", 
                adv->user_id, adv->rta_bid_type, tu, hit_flag);                                   
            }

            if (hit_flag) {
                float rta_thr = result_ptr->rta_thr();
                vector<pair<float, float>> rta_ratio_vec;
                //rta_bid_type=1 use ocpc_bid
                if (adv->rta_bid_type == RTA_BID && adv->ocpc_bid >= rta_thr) {
                    CDEBUG_LOG("rta_key[%u] rta_ratio_vec.size: %d", adv->ocpc_bid, result_ptr->rta_bucket_ratio_size());
                    for (int i = 0; i < result_ptr->rta_bucket_ratio_size(); ++i) {
                        const auto& bucket = result_ptr->rta_bucket_ratio(i);                              
                        CDEBUG_LOG("rta_ratio_vec: i: %d, key: %.2f, value: %.2f", i, bucket.budket(), bucket.ratio());
                        if (adv->ocpc_bid < bucket.budket()) {
                            if (bucket.ratio() > 0) {
                                adv->bes_rta_adjust_ratio = bucket.ratio();
                                adv->is_need_rta_adjust = true;
                            }
                            break;
                        }
                    }
                    CDEBUG_LOG("adv[%llu] get is_need_rta_adjust[%d] bes_rta_adjust_ratio[%.2f] from rta_ratiobucket", 
                            adv->user_id, adv->is_need_rta_adjust, adv->bes_rta_adjust_ratio);
                }
                //rta_bid_type=2 use rta_bid_rise
                if (adv->rta_bid_type == RTA_RISE && adv->rta_bid_rise >= rta_thr) {
                    CDEBUG_LOG("rta_key[%.2f] rta_ratio_vec.size: %d", adv->rta_bid_rise, result_ptr->rta_bucket_ratio_size());
                    for (int i = 0; i < result_ptr->rta_bucket_ratio_size(); ++i) {
                        const auto& bucket = result_ptr->rta_bucket_ratio(i);
                        CDEBUG_LOG("rta_ratio_vec: i: %d, key: %.2f, value: %.2f", i, bucket.budket(), bucket.ratio());
                        if (adv->rta_bid_rise < bucket.budket()) {
                            if (bucket.ratio() > 0) {
                                adv->bes_rta_adjust_ratio = bucket.ratio();
                                adv->is_need_rta_adjust = true;
                            }
                            break;
                        }
                    }
                    CDEBUG_LOG("adv[%llu] get is_need_rta_adjust[%d] bes_rta_adjust_ratio[%.2f] from rta_ratiobucket",
                            adv->user_id, adv->is_need_rta_adjust, adv->bes_rta_adjust_ratio);
                }
                
                CDEBUG_LOG("adv[%llu] tu[%s] rta_bid_type[%d] use ocpc_bid[%u] rta_bid_rise[%.2f] rta_thr[%.2f] "
                        "set is_need_rta_adjust[%d] bes_rta_adjust_ratio[%.2f]", adv->user_id, tu, adv->rta_bid_type, 
                        adv->ocpc_bid, adv->rta_bid_rise, rta_thr, adv->is_need_rta_adjust, adv->bes_rta_adjust_ratio);
            }
        }
    }
    return 0;
}

// 瑙嗛娴侀噺鍐峰惎鍔?
int set_video_coldboot_support(QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((NULL != q_ctx && NULL != params), -1, "q_ctx or params is null");

    uint32_t base_cpm = params->coldboot_base_cpm();
    uint32_t max_cpm = params->coldboot_max_cpm();
    float cpm_w = params->coldboot_cpm_w();

    if ((base_cpm >= max_cpm || 
            cpm_w < 1e-6 || cpm_w < 1e-6 > 1.0)) {
        CDEBUG_LOG("video coldboot support invalid params");
        return 0;
    }

    ThreadData& td = TD(q_ctx);
    td.video_coldboot_max_cpm = max_cpm;
    td.video_coldboot_base_cpm = base_cpm;
    td.video_coldboot_cpm_w = cpm_w;
    td.need_video_coldboot = true;
    CDEBUG_LOG("set video coldboot support params: base_cpm[%lu], max_cpm[%lu], w[%.4f] success",
            td.video_coldboot_base_cpm, td.video_coldboot_max_cpm, td.video_coldboot_cpm_w);

    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
        advt_data_t* adv = *iter;
        const feed::feedas::new_dict::z::VideoColdbootSupportDict::V* video_coldboot_support_dict_ptr = NULL;
        float support_ratio = 0.0;
        uint64_t key = 0;
        if (g_switches_on(enable_material_boost_support) 
                && params->enable_material_boost_support() != 0 
                && adv->boost_info_bundle.is_addition_boost() == 1) {
            support_ratio = adv->boost_info_bundle.addition_boost_ratio();
            CDEBUG_LOG("set material boost support for unit_id[%lu] ratio:[%.4f] sucess",
                    adv->unit_id, support_ratio);
        }else {
            if ((video_coldboot_support_dict_ptr = VideoColdbootSupportDict::seek(adv->user_id)) != NULL) {
                key = adv->user_id;
                support_ratio = video_coldboot_support_dict_ptr->support_ratio();
            } else if ((video_coldboot_support_dict_ptr = VideoColdbootSupportDict::seek(adv->unit_id)) != NULL) {
                key = adv->unit_id;
                support_ratio = video_coldboot_support_dict_ptr->support_ratio();
            }
        }
        if (support_ratio < 1e-6 || support_ratio > 1.0) {
            continue;
        }
        adv->is_hit_video_coldboot_support = true;
        adv->video_coldboot_support_level = support_ratio;

        CDEBUG_LOG("adv[%lu][%lu] hits video coldboot, support_level[%.4f]",
                adv->idea_id, key, adv->video_coldboot_support_level);
    }

    return 0;
}

int set_ad_candidate_info(
         QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    
    CHECK_STAT((q_ctx != NULL && advlist != NULL), -1, "q_ctx or advlist is null");
    int src_id = TD(q_ctx).aspreq_data.src_id[0];
    
    if (advlist->empty()) {
        CDEBUG_LOG("advlist is empty");
        return 0;
    }
    CDEBUG_LOG("step into set_ad_candidate_info strategy");
    if (g_switches_on(ad_candidate_info)) {
        std::map<uint32_t, uint32_t> userid_map;
        std::map<string, uint32_t> brand_map;
        std::map<string, uint32_t> entity_tag_map;

        uint32_t user_id_key = 0;
        string brand_key = "";
        string entity_tag_key = "";

        for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
            advt_data_t* adv = *iter;
            user_id_key = adv->user_id;
            brand_key = adv->brand;
            entity_tag_key = adv->feed_ad_entity_tag;

            if(userid_map.find(user_id_key) == userid_map.end()){
                userid_map[user_id_key] = 0;
                CDEBUG_LOG("advlist insert user_id[%u] into userid_map", user_id_key);
            }
            userid_map[user_id_key] += 1;

            if(brand_map.find(brand_key) == brand_map.end()){
                brand_map[brand_key] = 0;
                CDEBUG_LOG("advlist insert brand_id[%s] into brand_map", brand_key.c_str());
            }
            brand_map[brand_key] += 1;

            if(entity_tag_map.find(entity_tag_key) == entity_tag_map.end()) {
                entity_tag_map[entity_tag_key] = 0;
                CDEBUG_LOG("advlist insert entity_tag_key[%s] into entity_tag_map", entity_tag_key.c_str());
            }
            entity_tag_map[entity_tag_key] += 1;
        }

        // adv candidate list similar brand,user_id, entity num
        CDEBUG_LOG("advlist userid_map.size[%d] brand_map.size[%d] entity_tag_map.size[%d]",
                            userid_map.size(), brand_map.size(), entity_tag_map.size());
        int user_id_sim_num = 0;
        int brand_sim_num = 0;
        int entity_tag_sim_num = 0;
        for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
            advt_data_t* adv = *iter;
            user_id_key = adv->user_id;
            brand_key = adv->brand;
            entity_tag_key = adv->feed_ad_entity_tag;

            user_id_sim_num = 0;
            brand_sim_num = 0;
            entity_tag_sim_num = 0;

            if(userid_map.find(user_id_key) != userid_map.end()){
                user_id_sim_num = userid_map[user_id_key] - 1;
                CDEBUG_LOG("adv ideaid[%u] userid[%u] in userid_map sim_num [%d]",
                                adv->idea_id, user_id_key, user_id_sim_num);
            }
        
            if(brand_map.find(brand_key) != brand_map.end()){
                brand_sim_num = brand_map[brand_key] - 1;
                CDEBUG_LOG("adv ideaid[%u] brand[%s] in brand_map sim_num [%d]",
                                adv->idea_id, brand_key.c_str(), brand_sim_num);
            }

            if(entity_tag_map.find(entity_tag_key) != entity_tag_map.end()){
                entity_tag_sim_num = entity_tag_map[entity_tag_key] - 1;
                CDEBUG_LOG("adv ideaid[%u] entity_tag[%s] in entity_tag_map sim_num [%d]",
                                adv->idea_id, entity_tag_key.c_str(), entity_tag_sim_num);
            }
            adv->ad_candidate_info = std::to_string(user_id_sim_num) + "," 
                                    + std::to_string(brand_sim_num) + "," 
                                    + std::to_string(entity_tag_sim_num);
            CDEBUG_LOG("adv ideaid[%u], user_id[%u], brand[%s], entity_tag_key[%s] ad_candidate_info[%s]", 
                    adv->idea_id, user_id_key, brand_key.c_str(), entity_tag_key.c_str(), adv->ad_candidate_info.c_str());
        }
    }
    return 0;
}

// bes_boost 标记工具
void update_bes_boost_bucket_new(
        advt_data_t& adv_data,
        const uint32_t boost_bit,
        const uint32_t select_qvalue,
        vector<pair<uint32_t, uint32_t>>& bucket_bid_vec,
        vector<pair<uint32_t, uint64_t>>& bucket_cpm_vec) {
    
    // bid_delta
    CDEBUG_LOG("bucket_bid_vec.size: %d", bucket_bid_vec.size());
    for (int i = 0; i < bucket_bid_vec.size(); i++) {
        CDEBUG_LOG("bucket_bid_vec: i: %d, key: %u, value: %u", i, bucket_bid_vec[i].first, bucket_bid_vec[i].second);
        if (select_qvalue < bucket_bid_vec[i].first) {
            adv_data.bes_boost_info.bes_boost_bid_delta_vector[boost_bit] = 
                (bucket_bid_vec[i].second >= 0) ? bucket_bid_vec[i].second : 0;
            break;
        }
    }
    
    // cpm_delta
    CDEBUG_LOG("bucket_cpm_vec.size: %d", bucket_cpm_vec.size());
    for (int i = 0; i < bucket_cpm_vec.size(); i++) {
        CDEBUG_LOG("bucket_cpm_vec: i: %d, key: %u, value: %llu", i, bucket_cpm_vec[i].first, bucket_cpm_vec[i].second);
        if (select_qvalue < bucket_cpm_vec[i].first) {
            adv_data.bes_boost_info.bes_boost_cpm_delta_vector[boost_bit] =
                (bucket_cpm_vec[i].second >= 0) ? bucket_cpm_vec[i].second : 0;
            break;
        }
    }
}

// bes_boost标记插件(新), 将所有boost标记功能迁移到该模块
char BES_COLDBOOT_DICT[] = "bes_coldboot_dict";
char BES_DEVICE_PV_SUPPORT_NEW_DICT[] = "bes_device_pv_support_new_dict";
char BES_MVP_ALLOCATE_DICT[] = "bes_mvp_allocate_dict";
char BES_MVP_ALLOCATE_REMAIN_DICT[] = "bes_mvp_allocate_remain_dict";
char BES_DIANSHANG_RTA_ADJUST_DICT[] = "bes_dianshang_rta_adjust_dict";
char BES_REMARK_ADJUST_RATIO_DICT[] = "bes_remark_adjust_ratio_dict";
char QIMAO_BOOST_RATIO[] = "qimao_boost_ratio";
char COMPET_MEDIA_DICT[] = "compet_media_dict";
char COMPET_CUST_DICT[] = "compet_cust_dict";
char COMPET_MEDIA_NEW_DICT[] = "compet_media_new_dict";
char COMPET_CUST_NEW_DICT[] = "compet_cust_new_dict";
char COMPET_MEDIA_NEW_DICT_V2[] = "compet_media_new_dict_v2";
char WEAK_SUPPORT_BID_RATIO_DICT[] = "weak_support_bid_ratio_dict";
char WEAK_SUPPORT_BID_DELTA_DICT[] = "weak_support_bid_delta_dict";
char BES_COMPET_WINSERVER_DICT[] = "bes_compet_winserver_dict";
char WIN_LOSS_BOOST[] = "win_loss_boost";
char NEW_TRADE_CROWD_SUPPORT_DICT[] = "new_trade_crowd_support_dict";
char BES_TCHARGE_SPACE_SUPPORT_DICT[] = "bes_tcharge_space_support_dict";
char DEVICE_ARRIVE_BOOST[] = "device_arrive_boost";
int bes_boost_set_status_new(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    
    CHECK_STAT((q_ctx != NULL && advlist != NULL && params != NULL), 
            -1, "q_ctx or advlist or params is null");
    
    (void) gid;
    (void) extra_params;
    (void) run_level;
    
    if (advlist->empty()) {
        CDEBUG_LOG("advlist is empty");
        return 0;
    }
    
    ThreadData& td = TD(q_ctx);

    // 通用字段
    aspreq_data_t& aspreq_data = td.aspreq_data;

    uint32_t src_id = aspreq_data.src_id[0];
    uint32_t cmatch = aspreq_data.cmatch[0];
    uint32_t trochi_index = aspreq_data.bes_stra.trochi_index;
    const char* app_sid = aspreq_data.chargelog[0].app_sid;
    const char* tu = aspreq_data.chargelog[0].tu;
    int32_t pid_cid = td.virtual_pcid;

    // 第一次遍历, 判断pv是否被LEVEL=1的扶持类型命中，强扶持策略(再营销策略)
    if (g_switches_on(bes_boost_strong_move) && td._bes_boost_pv_level == BES_BOOST_PV_LEVEL_NO) {

        td._bes_pv_need_strong_support = false;
        
        // 再营销圈定mining_type
        std::set<uint32_t> bes_strong_support_remark_mining_type_set;
        if (PD()->global_params_conf->has_bes_strong_support_remark_mining_type_list()) {
            const std::string& bes_strong_support_remark_mining_type_list = 
                PD()->global_params_conf->bes_strong_support_remark_mining_type_list();
            bes_strong_support_remark_mining_type_set.clear();
            parse_string_into_uint_set(bes_strong_support_remark_mining_type_list, 
                    bes_strong_support_remark_mining_type_set);
            CDEBUG_LOG("global_params->has_bes_strong_support_remark_mining_type_set size[%u]", 
                    bes_strong_support_remark_mining_type_set.size());
        }
        // 再营销额外的报价系数
        float bes_remark_adcpm_ratio = 1.0;
        float bes_remark_price_ratio = 1.0;
        if (PD()->global_params_conf->has_bes_remark_adcpm_ratio()) {
            bes_remark_adcpm_ratio = PD()->global_params_conf->bes_remark_adcpm_ratio();
            CDEBUG_LOG("global_params->bes_remark_adcpm_ratio[%.2f]", bes_remark_adcpm_ratio);
        }

        for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
            advt_data_t* adv = *iter;
            
            CHECK_STAT(adv != NULL, -1, "adv is null");
            
            bool is_bes_boost_adv = false;
            
            /****** 客户强扶持-再营销 ******/
            if((!adv->is_need_strong_support)
                    && (bes_strong_support_remark_mining_type_set.find(adv->mining_type) 
                        != bes_strong_support_remark_mining_type_set.end())) {

                if (g_switches_on(enable_bes_remark_adjust_ratio)) {
                    const feed::feedas::new_dict::z::BesRemarkAdjustRatioDict::V* result_ptr = NULL;
                    if ((result_ptr = BesRemarkAdjustRatioDict::seek(adv->user_id)) != NULL) {
                        bes_remark_adcpm_ratio = result_ptr->bes_remark_adcpm_ratio();
                        bes_remark_price_ratio = result_ptr->bes_remark_price_ratio();
                        CDEBUG_LOG("hit bes_remark_adjust_ratio_dict, adv[%llu] "
                                "bes_remark_adcpm_ratio[%.2f], bes_remark_price_ratio[%.2f]",
                                adv->user_id, bes_remark_adcpm_ratio, bes_remark_price_ratio);
                    }
                }
                
                td._bes_pv_need_strong_support = true;
                td._bes_pv_support_sort_target = BesSupportCtrMax;
                adv->is_need_strong_support = true;
                
                adv->bes_support_type_new = adv->bes_support_type_new | BES_BOOST_TYPE_BIT(BES_BOOST_REMARK_BIT);
                adv->bes_boost_info.bes_boost_type = adv->bes_boost_info.bes_boost_type | BES_BOOST_TYPE_BIT(BES_BOOST_REMARK_BIT);
                adv->bes_boost_info.is_bes_boost_adv = true;
                is_bes_boost_adv = true;
                adv->bes_boost_info.bes_boost_adcpm_ratio_vector[BES_BOOST_REMARK_BIT] = bes_remark_adcpm_ratio;
                
                if (g_switches_on(enable_bes_remark_adjust_ratio)) {
                    adv->bes_boost_info.bes_boost_price_ratio_vector[BES_BOOST_REMARK_BIT] = bes_remark_price_ratio;
                    CDEBUG_LOG("set_bes_strong_support->remark: adv[%llu] bes_boost_price_ratio[%.2f]",
                            adv->idea_id, adv->bes_boost_info.bes_boost_price_ratio_vector[BES_BOOST_REMARK_BIT]);
                }

                CDEBUG_LOG("set_bes_strong_support->remark: adv[%llu] mining_type[%u]->"
                        "bes_pv_need_strong_support[%u] bes_pv_support_sort_target[%u] "
                        "bes_support_type_new[%u] bes_boost_type[%u] is_bes_boost_adv[%d], "
                        "bes_boost_adcpm_ratio[%.2f]", 
                        adv->idea_id, adv->mining_type, 
                        td._bes_pv_need_strong_support, td._bes_pv_support_sort_target, adv->bes_support_type_new, 
                        adv->bes_boost_info.bes_boost_type, adv->bes_boost_info.is_bes_boost_adv,
                        adv->bes_boost_info.bes_boost_adcpm_ratio_vector[BES_BOOST_REMARK_BIT]);

            }

            /****** pv标记 ******/
            if (is_bes_boost_adv) {
                td._bes_boost_pv_level = BES_BOOST_PV_LEVEL_1;
            }
        }
    }

    // 第三次遍历, 判断pv是否被LEVEL=3的扶持类型命中(大盘推全的扶持策略)
    if (td._bes_boost_pv_level == BES_BOOST_PV_LEVEL_NO) {
        bool is_bes_boost_adv = false;

        for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
            advt_data_t* adv = *iter;

            /****** 客户boost-行业扶持工具 ******/
            if (g_switches_on(bes_boost_coldboot_move)) {

                if (g_switches_on(bes_coldboot_strategy)) {
                    const std::string& unit_id = std::to_string(adv->unit_id);
                    const std::string& mining_type = std::to_string(adv->mining_type);
                    const feed::feedas::new_dict::z::BesColdBootDict::V* result_ptr = NULL;

                    std::string mingtype_unitid_str;
                    base::string_printf(&mingtype_unitid_str, "%s_%s", mining_type.c_str(), unit_id.c_str());
                    CDEBUG_LOG("bes_coldboot mingtype_unitid_str[%s]", mingtype_unitid_str.c_str());
                    
                    bool hit_coldboot_flag = false;

                    if ((result_ptr = BesColdBootDict::seek(MININGTYPE_UNITID_DIM_NEW, mingtype_unitid_str.c_str())) != NULL) {
                        hit_coldboot_flag = true;
                    } else if ((result_ptr = BesColdBootDict::seek(UNITID_DIM_NEW, unit_id.c_str())) != NULL) {
                        hit_coldboot_flag = true;
                    }

                    if (hit_coldboot_flag) {
                        td._bes_pv_need_cpm_support = true;
                        adv->is_need_cpm_support = true;
                        adv->bes_support_type_new = adv->bes_support_type_new | BES_BOOST_TYPE_BIT(BES_BOOST_COLDBOOT_BIT);
                        adv->bes_boost_info.bes_boost_type = 
                            adv->bes_boost_info.bes_boost_type | BES_BOOST_TYPE_BIT(BES_BOOST_COLDBOOT_BIT);
                        adv->bes_boost_info.is_bes_boost_adv = true;
                        is_bes_boost_adv = true;
                
                        adv->bes_boost_info.bes_boost_cpm_delta_vector[BES_BOOST_COLDBOOT_BIT] = result_ptr->delta_cpm();

                        CDEBUG_LOG("bes_boost_coldboot_new: adv[%lu], bes_pv_need_cpm_support[%u] is_need_cpm_support[%d], "
                                "is_bes_boost_adv[%d] bes_support_type[%u] bes_boost_type[%u], "
                                "cpm_delta[%llu] bes_boost_cpm_delta_vector->[%llu]",
                                adv->idea_id, td._bes_pv_need_cpm_support, adv->is_need_cpm_support,
                                adv->bes_boost_info.is_bes_boost_adv, 
                                adv->bes_support_type_new, adv->bes_boost_info.bes_boost_type,
                                result_ptr->delta_cpm(), 
                                adv->bes_boost_info.bes_boost_cpm_delta_vector[BES_BOOST_COLDBOOT_BIT]);
                    }
                } 
            }

            /****** 客户boost-行业扶持工具 ******/
            if (g_switches_on(bes_boost_trade_move) &&
                    adv->bes_boost_info.is_bes_boost_adv && 
                    ((adv->bes_boost_info.bes_boost_type & BES_BOOST_TYPE_BIT(BES_BOOST_TRADE_BIT)) > 0)) {

                // 由于行业扶持是bs透传的，cpm_ratio/cpm_delta/price_ratio/adcpm_ratio已经赋值到boost结构内，在这里不做赋值处理
                // 后续会统一到vector这种逻辑内;
                // 目前boost透传只有行业扶持和助攻扶持，两者当前是互斥，所有将扶持值赋值到相应的位没有问题
                td._bes_pv_need_cpm_support = true;
                adv->is_need_cpm_support = true;
                adv->bes_support_type_new = adv->bes_support_type_new | BES_BOOST_TYPE_BIT(BES_BOOST_TRADE_BIT);
                is_bes_boost_adv = true;

                adv->bes_boost_info.bes_boost_cpm_delta_vector[BES_BOOST_TRADE_BIT] = 
                    adv->bes_boost_info.bes_boost_cpm_delta;
                adv->bes_boost_info.bes_boost_cpm_ratio_vector[BES_BOOST_TRADE_BIT] = 
                    adv->bes_boost_info.bes_boost_cpm_ratio;
                adv->bes_boost_info.bes_boost_price_ratio_vector[BES_BOOST_TRADE_BIT] = 
                    adv->bes_boost_info.bes_boost_price_ratio;
                adv->bes_boost_info.bes_boost_adcpm_ratio_vector[BES_BOOST_TRADE_BIT] = 
                    adv->bes_boost_info.bes_boost_adcpm_ratio;

                // 扶持值后面统一赋值
                CDEBUG_LOG("bes_boost_support: adv[%lu], bes_pv_need_cpm_support[%u] is_need_cpm_support[%d], "
                        "is_bes_boost_adv[%u] bes_boost_type[%u] bes_support_type[%u], "
                        "bes_boost_cpm_delta[%lu] bes_boost_cpm_delta_vector->[%lu], "
                        "bes_boost_cpm_ratio[%0.2f] bes_boost_cpm_ratio_vector->[%0.2f], "
                        "bes_boost_price_ratio[%0.2f] bes_boost_price_ratio_vector->[%0.2f], "
                        "bes_boost_adcpm_ratio[%0.2f] bes_boost_adcpm_ratio_vector->[%0.2f]",
                        adv->idea_id, td._bes_pv_need_cpm_support, adv->is_need_cpm_support, 
                        adv->bes_boost_info.is_bes_boost_adv, adv->bes_boost_info.bes_boost_type, adv->bes_support_type_new,
                        adv->bes_boost_info.bes_boost_cpm_delta, 
                        adv->bes_boost_info.bes_boost_cpm_delta_vector[BES_BOOST_TRADE_BIT],
                        adv->bes_boost_info.bes_boost_cpm_ratio,
                        adv->bes_boost_info.bes_boost_cpm_ratio_vector[BES_BOOST_TRADE_BIT],
                        adv->bes_boost_info.bes_boost_price_ratio,
                        adv->bes_boost_info.bes_boost_price_ratio_vector[BES_BOOST_TRADE_BIT],
                        adv->bes_boost_info.bes_boost_adcpm_ratio,
                        adv->bes_boost_info.bes_boost_adcpm_ratio_vector[BES_BOOST_TRADE_BIT]);

        
            }

            /****** 客户boost-刷次扶持工具 ******/
            if (g_switches_on(bes_boost_device_pv_move)) {

                int deviceid_pv = td.bes_deviceid_pv;
                const uint32_t pv_limit = PD()->global_params_conf->bes_pv_limit();
                const feed::feedas::new_dict::z::BesDevicePvSupportNewDict::V* result_ptr = NULL;
            
                // cts测试
                if (FLAGS_bda_test) {
                    deviceid_pv = 3;
                }

                // 刷次命中
                if ((deviceid_pv > 0) && 
                        (deviceid_pv < pv_limit) && 
                        ((result_ptr = BesDevicePvSupportNewDict::seek(adv->user_id, deviceid_pv)) != NULL)) {
                
                    td._bes_pv_need_cpm_support = true;
                    adv->is_need_cpm_support = true;

                    adv->bes_support_type_new = adv->bes_support_type_new | BES_BOOST_TYPE_BIT(BES_BOOST_DEVICE_PV_BIT);
                    adv->bes_boost_info.bes_boost_type = 
                        adv->bes_boost_info.bes_boost_type | BES_BOOST_TYPE_BIT(BES_BOOST_DEVICE_PV_BIT);
                    adv->bes_boost_info.is_bes_boost_adv = true;
                    is_bes_boost_adv = true;

                    float cpm_ratio = result_ptr->cpm_ratio() < 1.0 ? 1.0 : result_ptr->cpm_ratio();
                    uint64_t cpm_delta = result_ptr->cpm_delta();

                    adv->bes_boost_info.bes_boost_cpm_delta_vector[BES_BOOST_DEVICE_PV_BIT] = cpm_delta;
                    adv->bes_boost_info.bes_boost_cpm_ratio_vector[BES_BOOST_DEVICE_PV_BIT] = cpm_ratio;

                    CDEBUG_LOG("bes_pv_support: adv[%lu] deviceid_pv[%d], "
                            "bes_pv_need_cpm_support[%u] is_need_cpm_support[%d], "
                            "bes_support_type[%u] bes_boost_type[%u], "
                            "cpm_delta[%llu] bes_boost_cpm_delta_vector->[%llu], "
                            "cpm_ratio[%0.2f] bes_boost_cpm_ratio_vector->[%0.2f]",
                            adv->idea_id, deviceid_pv,
                            td._bes_pv_need_cpm_support, adv->is_need_cpm_support, 
                            adv->bes_support_type_new, adv->bes_boost_info.bes_boost_type,
                            cpm_delta, adv->bes_boost_info.bes_boost_cpm_delta_vector[BES_BOOST_DEVICE_PV_BIT],
                            cpm_ratio, adv->bes_boost_info.bes_boost_cpm_ratio_vector[BES_BOOST_DEVICE_PV_BIT]);

                }
            }

            /****** 客户explore-助攻溢价 ******/
            if (g_switches_on(bes_boost_assitq_move) && 
                    adv->bes_boost_info.is_bes_boost_adv && 
                    ((adv->bes_boost_info.bes_boost_type & BES_BOOST_TYPE_BIT(BES_BOOST_ASSISTQ_BIT)) > 0)) {
            
                // 由于行业扶持是bs透传的，cpm_ratio/cpm_delta/price_ratio/adcpm_ratio已经赋值到boost结构内，在这里不做赋值处理
                // 后续会统一到vector这种逻辑内;
                // 目前boost透传只有行业扶持和助攻扶持，两者当前是互斥，所有将扶持值赋值到相应的位没有问题
            
                td._bes_pv_need_cpm_support = true;
                adv->is_need_cpm_support = true;
                adv->bes_support_type_new = adv->bes_support_type_new | BES_BOOST_TYPE_BIT(BES_BOOST_ASSISTQ_BIT);
                is_bes_boost_adv = true;

                adv->bes_boost_info.bes_boost_cpm_delta_vector[BES_BOOST_ASSISTQ_BIT] = 
                    adv->bes_boost_info.bes_boost_cpm_delta;
            
                CDEBUG_LOG("bes_boost_assitq: adv[%lu], bes_pv_need_cpm_support[%u] is_need_cpm_support[%d], "
                        "is_bes_boost_adv[%u] bes_boost_type[%u] bes_support_type[%u], "
                        "bes_boost_cpm_delta[%lu] bes_boost_cpm_delta_vector->[%lu]",
                        adv->idea_id, td._bes_pv_need_cpm_support, adv->is_need_cpm_support,
                        adv->bes_boost_info.is_bes_boost_adv, adv->bes_boost_info.bes_boost_type, adv->bes_support_type_new,
                        adv->bes_boost_info.bes_boost_cpm_delta,
                        adv->bes_boost_info.bes_boost_cpm_delta_vector[BES_BOOST_ASSISTQ_BIT]);
        
            }

            if (g_switches_on(parse_crowd_tags) && g_switches_on(enable_new_trade_crowd_tags_support)) {
                int single_device_pv = 0;
                if (aspreq_data.adx_crowd_tags_info.find(MEDIA_USER_DEVICE_PV) != aspreq_data.adx_crowd_tags_info.end()) {
                    single_device_pv = aspreq_data.adx_crowd_tags_info[MEDIA_USER_DEVICE_PV];
                }
                const feed::feedas::new_dict::z::NewTradeCrowdSupport::V* res_ptr = nullptr;
                std::tuple<uint32_t, uint32_t, const char*, const char*> keys[] = {
                    {adv->user_id, cmatch, app_sid, tu},
                    {adv->user_id, cmatch, app_sid, "*"},
                    {adv->user_id, cmatch, "*", "*"},
                };

                NewTradeCrowdSupport::seek_any(keys, [&](const auto* item) {
                    res_ptr = item;
                    return true;
                });
                CDEBUG_LOG("userid[%u], cmatch[%u] appsid[%s] tu[%s]  hit_new_trade_crowd_support_dict[%u]",
                        adv->user_id, cmatch, app_sid, tu, res_ptr != nullptr);
                if (res_ptr != nullptr) {
                    size_t buckets_len = res_ptr->crowds_tag_buk_size();
                    if(single_device_pv >= res_ptr->pv_thr() && buckets_len > 0) {
                        constexpr static uint32_t MAX_BUK_SIZE = 50; 
                        CDEBUG_LOG("before search, len[%zu] device_pv_value[%d]", buckets_len, single_device_pv); 
                        uint32_t left = 0; 
                        uint32_t right = min(MAX_BUK_SIZE, buckets_len - 1); 
                        while (left < right) { 
                            uint32_t mid = (left + right + 1) / 2; 
                            CDEBUG_LOG("index[%u] thr[%d] device_pv_value[%d]", mid, res_ptr->crowds_tag_buk(mid).thr(), single_device_pv); 
                            if (res_ptr->crowds_tag_buk(mid).thr() <= single_device_pv) { 
                                left = mid; 
                            } else { 
                                right = mid - 1; 
                            } 
                        } 
                        if (buckets_len > 0 && left >=0 && single_device_pv >= res_ptr->crowds_tag_buk(left).thr()) { 
                            adv->bes_support_type_new = adv->bes_support_type_new | BES_BOOST_TYPE_BIT(BES_BOOST_NEW_TRADE_CROWD_TAGS_BID); 
                            adv->bes_boost_info.bes_boost_type = 
                                    adv->bes_boost_info.bes_boost_type | BES_BOOST_TYPE_BIT(BES_BOOST_NEW_TRADE_CROWD_TAGS_BID); 
                            adv->bes_boost_info.is_bes_boost_adv = true; 
                            adv->bes_boost_info.bes_boost_bid_ratio_vector[BES_BOOST_NEW_TRADE_CROWD_TAGS_BID] = res_ptr->crowds_tag_buk(left).bid_info().ratio(); 
                            adv->bes_boost_info.bes_boost_bid_delta_vector[BES_BOOST_NEW_TRADE_CROWD_TAGS_BID] = res_ptr->crowds_tag_buk(left).bid_info().delta(); 
                            CDEBUG_LOG("hit new_trade_crowd_tags_support: user[%u] appsid[%s] tu[%s] single_device_pv[%d] " 
                                            "got biddelta[%u] and bidratio[%f] for supportid[%u], " 
                                            "is_bes_boost_adv[%u] bes_boost_type[%u] bes_support_type[%u], " 
                                            "bes_boost_bid_ratio_vector->[%f] bes_boost_bid_delta_vector->[%u].", 
                                            adv->user_id, app_sid, tu, single_device_pv, res_ptr->crowds_tag_buk(left).bid_info().delta(), 
                                            res_ptr->crowds_tag_buk(left).bid_info().ratio(), BES_BOOST_NEW_TRADE_CROWD_TAGS_BID, 
                                            adv->bes_boost_info.is_bes_boost_adv, adv->bes_boost_info.bes_boost_type, 
                                            adv->bes_support_type_new, 
                                            adv->bes_boost_info.bes_boost_bid_ratio_vector[BES_BOOST_NEW_TRADE_CROWD_TAGS_BID], 
                                            adv->bes_boost_info.bes_boost_bid_delta_vector[BES_BOOST_NEW_TRADE_CROWD_TAGS_BID]); 
                        } else { 
                            CDEBUG_LOG(" miss bucket[%u] pv_value[%d] thr[%u]", 
                                        left, single_device_pv, res_ptr->crowds_tag_buk(left).thr()); 
                        } 
                    }
                    CDEBUG_LOG("userid[%lu] appsid[%s] tu[%s] get_device_pv[%d] from crowd_tags, support_thr[%d].",
                            adv->user_id, app_sid, tu, single_device_pv, res_ptr->pv_thr());              
                }
            }
            
            if (g_switches_on(bes_tcharge_space_support)) {
                std::tuple<uint64_t, uint32_t, const char*, const char*> keys[] = {
                    {adv->user_id, cmatch, app_sid, tu},
                    {adv->user_id, cmatch, app_sid, "*"},
                    {adv->user_id, cmatch, "*", "*"},
                };
                
                float cpa_bid_ratio = 1.0;
                uint32_t cpa_bid_delta = 0.0;
                if (BesTchargeSpaceSupportDict::seek_any(keys, [&](const auto* item) {
                        cpa_bid_ratio = item->ratio();
                        cpa_bid_delta = item->delta();
                        return true;
                })) {
                    adv->bes_support_type_new = 
                        adv->bes_support_type_new | BES_BOOST_TYPE_BIT(BES_BOOST_TCHARGE_SPACE_BIT);
                    adv->bes_boost_info.bes_boost_type = 
                        adv->bes_boost_info.bes_boost_type | BES_BOOST_TYPE_BIT(BES_BOOST_TCHARGE_SPACE_BIT);
                    adv->bes_boost_info.is_bes_boost_adv = true; 
                    adv->bes_boost_info.bes_boost_bid_ratio_vector[BES_BOOST_TCHARGE_SPACE_BIT] = cpa_bid_ratio;
                    adv->bes_boost_info.bes_boost_bid_delta_vector[BES_BOOST_TCHARGE_SPACE_BIT] = cpa_bid_delta;
                    CDEBUG_LOG("hit cpa_space_support_dict: user[%lu] cmatch[%u] appsid[%s] tu[%s] and "
                            "got biddelta[%u] and bidratio[%f] for supportid[%u], "
                            "is_bes_boost_adv[%u] bes_boost_type[%u] bes_support_type[%u], "
                            "bes_boost_bid_ratio_vector->[%f] bes_boost_bid_delta_vector->[%u].",
                            adv->user_id, cmatch, app_sid, tu, cpa_bid_delta, cpa_bid_ratio, 
                            BES_BOOST_TCHARGE_SPACE_BIT,
                            adv->bes_boost_info.is_bes_boost_adv, adv->bes_boost_info.bes_boost_type, 
                            adv->bes_support_type_new,
                            adv->bes_boost_info.bes_boost_bid_ratio_vector[BES_BOOST_TCHARGE_SPACE_BIT],
                            adv->bes_boost_info.bes_boost_bid_delta_vector[BES_BOOST_TCHARGE_SPACE_BIT]);
                } else {
                    CDEBUG_LOG("miss cpa_space_support_dict: user[%lu] cmatch[%u] appsid[%s] tu[%s].",
                            adv->user_id, cmatch, app_sid, tu);
                }
            }

            if (g_switches_on(bes_remarket_week_biddelta)) {
                uint32_t weak_bid_delta = 0;
                float weak_bid_ratio = 1.0;
                std::tuple<uint32_t, uint32_t> keys[] = {
                    {adv->mining_type, adv->user_id},
                    {adv->mining_type, 0},
                };
                
                if (WeakSupportBidDeltaDict::seek_any(keys, [&](const auto* item){
                    weak_bid_delta = item->bid_delta();
                    weak_bid_ratio = item->bid_ratio();
                    return true;
                })) {
                    adv->bes_support_type_new = adv->bes_support_type_new | BES_BOOST_TYPE_BIT(BES_BOOST_REMARK_LOW_BIT);
                    adv->bes_boost_info.bes_boost_type =
                            adv->bes_boost_info.bes_boost_type | BES_BOOST_TYPE_BIT(BES_BOOST_REMARK_LOW_BIT);
                    adv->bes_boost_info.is_bes_boost_adv = true;
                    adv->bes_boost_info.bes_boost_bid_ratio_vector[BES_BOOST_REMARK_LOW_BIT] = weak_bid_ratio;
                    adv->bes_boost_info.bes_boost_bid_delta_vector[BES_BOOST_REMARK_LOW_BIT] = weak_bid_delta;
                    CDEBUG_LOG("hit weak_support_bid_delta_dict: user[%u] mining_type[%u] and "
                            "got biddelta[%u] and bidratio[%f] for supportid[%u], "
                            "is_bes_boost_adv[%u] bes_boost_type[%u] bes_support_type[%u], "
                            "bes_boost_bid_ratio_vector->[%f] bes_boost_bid_delta_vector->[%u].",
                            adv->user_id, adv->mining_type, weak_bid_delta, weak_bid_ratio, BES_BOOST_REMARK_LOW_BIT,
                            adv->bes_boost_info.is_bes_boost_adv, adv->bes_boost_info.bes_boost_type, 
                            adv->bes_support_type_new,
                            adv->bes_boost_info.bes_boost_bid_ratio_vector[BES_BOOST_REMARK_LOW_BIT],
                            adv->bes_boost_info.bes_boost_bid_delta_vector[BES_BOOST_REMARK_LOW_BIT]);
                } else {
                    CDEBUG_LOG("miss weak_support_bid_delta_dict: user[%u] mining_type[%u].",
                            adv->user_id, adv->mining_type);
                }
            } else if (g_switches_on(bes_boost_weak_move)) {
                float weak_bid_ratio = 1.0;
                std::tuple<uint32_t, uint32_t> keys[] = 
                {   
                    {adv->mining_type, adv->user_id}, 
                    {adv->mining_type, 0},
                };
                if (WeakSupportBidRatioDict::seek_any(keys, [&](const auto* item){
                    weak_bid_ratio = item->bid_ratio();
                    return true;
                })) {
                    adv->bes_support_type_new = adv->bes_support_type_new | BES_BOOST_TYPE_BIT(BES_BOOST_REMARK_LOW_BIT);
                    adv->bes_boost_info.bes_boost_type = 
                            adv->bes_boost_info.bes_boost_type | BES_BOOST_TYPE_BIT(BES_BOOST_REMARK_LOW_BIT);
                    adv->bes_boost_info.is_bes_boost_adv = true;
                    is_bes_boost_adv = true;
                    adv->bes_boost_info.bes_boost_bid_ratio_vector[BES_BOOST_REMARK_LOW_BIT] = weak_bid_ratio;
                    CDEBUG_LOG("bes_weak_support_bid_ratio_dict: adv[%lu] hit WeakSupportBidRatioDict, "
                        "_bes_pv_need_cpm_support[%u] is_need_cpm_support[%u]"
                        "is_bes_boost_adv[%u] bes_boost_type[%u] bes_support_type[%u], "
                        "bes_boost_bid_ratio_vector->[%.2f]",
                        adv->idea_id, td._bes_pv_need_cpm_support, adv->is_need_cpm_support,
                        adv->bes_boost_info.is_bes_boost_adv, adv->bes_boost_info.bes_boost_type, adv->bes_support_type_new,
                        adv->bes_boost_info.bes_boost_bid_ratio_vector[BES_BOOST_REMARK_LOW_BIT]);
                } else {
                    CDEBUG_LOG("bes_weak_support_bid_ratio_dict: adv[%lu] not nit WeakSupportBidRatioDict",
                        adv->idea_id);
                }
            }

            /****** 客户MVP-补余策略 ******/
            if (g_switches_on(bes_mvp_backfill_move)) {

                bool hit_flag = false;
                const feed::feedas::new_dict::z::BesMvpAllocateDict::V* result_ptr = NULL;

                const std::string& unit_id = std::to_string(adv->unit_id);
                const std::string& user_id = std::to_string(adv->user_id);
                const std::string& mining_type = std::to_string(adv->mining_type);

                uint32_t adv_dim;
                std::string adv_key;

                std::string unitid_miningtype_str;
                base::string_printf(&unitid_miningtype_str, "%s_%s", unit_id.c_str(), mining_type.c_str());

                std::string userid_miningtype_str;
                base::string_printf(&userid_miningtype_str, "%s_%s", user_id.c_str(), mining_type.c_str());

                if ((result_ptr = BesMvpAllocateDict::seek(
                                BACKFILL_UNITID_MININGTYPE_DIM, unitid_miningtype_str.c_str(), tu)) != NULL) {
                    hit_flag = true;
                    adv_dim = BACKFILL_UNITID_MININGTYPE_DIM;
                    adv_key = unitid_miningtype_str;
                } else if ((result_ptr = BesMvpAllocateDict::seek(
                                BACKFILL_USERID_MININGTYPE_DIM, userid_miningtype_str.c_str(), tu)) != NULL) {
                    hit_flag = true;
                    adv_dim = BACKFILL_USERID_MININGTYPE_DIM;
                    adv_key = userid_miningtype_str;
                } else if ((result_ptr = BesMvpAllocateDict::seek(
                                BACKFILL_UNITID_DIM, unit_id.c_str(), tu)) != NULL) {
                    hit_flag = true;
                    adv_dim = BACKFILL_UNITID_DIM;
                    adv_key = unit_id;
                } else if ((result_ptr = BesMvpAllocateDict::seek(
                                BACKFILL_USERID_DIM, user_id.c_str(), tu)) != NULL) {
                    hit_flag = true;
                    adv_dim = BACKFILL_USERID_DIM;
                    adv_key = user_id;
                }
                
                bool hit_remain_flag = false;

                if (g_switches_on(bes_mvp_add_remain_suppport)) {
                    const feed::feedas::new_dict::z::BesMvpAllocateRemainDict::V* result_remain_ptr = NULL;

                    if ((result_remain_ptr = BesMvpAllocateRemainDict::seek(
                                    BACKFILL_UNITID_MININGTYPE_DIM, unitid_miningtype_str.c_str(), tu)) != NULL) {
                        hit_remain_flag = true;
                        adv_dim = BACKFILL_UNITID_MININGTYPE_DIM;
                        adv_key = unitid_miningtype_str;
                    } else if ((result_remain_ptr = BesMvpAllocateRemainDict::seek(
                                    BACKFILL_USERID_MININGTYPE_DIM, userid_miningtype_str.c_str(), tu)) != NULL) {
                        hit_remain_flag = true;
                        adv_dim = BACKFILL_USERID_MININGTYPE_DIM;
                        adv_key = userid_miningtype_str;
                    } else if ((result_remain_ptr = BesMvpAllocateRemainDict::seek(
                                    BACKFILL_UNITID_DIM, unit_id.c_str(), tu)) != NULL) {
                        hit_remain_flag = true;
                        adv_dim = BACKFILL_UNITID_DIM;
                        adv_key = unit_id;
                    } else if ((result_remain_ptr = BesMvpAllocateRemainDict::seek(
                                    BACKFILL_USERID_DIM, user_id.c_str(), tu)) != NULL) {
                        hit_remain_flag = true;
                        adv_dim = BACKFILL_USERID_DIM;
                        adv_key = user_id;
                    }

                    if (hit_remain_flag) {
                        const uint32_t remainq_thr = result_remain_ptr->remainq_thr();
                        const uint32_t boost_bit = BES_BOOST_BACKFILL_BIT;
                        vector<pair<uint32_t, uint32_t>> bucket_bid_vec;
                        vector<pair<uint32_t, uint64_t>> bucket_cpm_vec;

                        if (adv->remain_deeproiq >= remainq_thr) {
                            const uint32_t select_qvalue = adv->remain_deeproiq;
                            adv->bes_boost_info.mvp_backfill_select_qvalue = adv->remain_deeproiq;
                            adv->bes_boost_info.mvp_backfill_select_qtype = BES_BOOST_SELECT_REMAINQ;
                            
                            bucket_bid_vec.reserve(result_remain_ptr->remainq_bucket_bid_size());
                            for (int i = 0; i < result_remain_ptr->remainq_bucket_bid_size(); ++i) {
                                const auto& bucket = result_remain_ptr->remainq_bucket_bid(i);
                                bucket_bid_vec.emplace_back(bucket.q_budket(), bucket.bid_delta());
                            }
                            bucket_cpm_vec.reserve(result_remain_ptr->remainq_bucket_cpm_size());
                            for (int i = 0; i < result_remain_ptr->remainq_bucket_cpm_size(); ++i) {
                                const auto& bucket = result_remain_ptr->remainq_bucket_cpm(i);
                                bucket_cpm_vec.emplace_back(bucket.q_budket(), bucket.cpm_delta());
                            }
                            update_bes_boost_bucket_new(*adv, boost_bit, select_qvalue, bucket_bid_vec, bucket_cpm_vec);
                            
                            hit_flag = false;
                        } else {
                            hit_remain_flag = false;
                            CDEBUG_LOG("adv idea_id[%llu] seek dict->adv_dim[%u]+adv_key[%s]+tu[%s], "
                                    "remainq[%u] < remainq_thr[%u], pass ...",
                                    adv->idea_id, adv_dim, adv_key.c_str(), tu,
                                    adv->remain_deeproiq, remainq_thr);
                        }
                    }
                }

                if (hit_flag) {

                    assist_q_value_t &assistq_value = adv->assistq_value[0];
                    adv->bes_boost_info.assistq = 
                        (assistq_value.valid && (assistq_value.qvalue > 0)) ? assistq_value.qvalue : 0;

                    const uint32_t deeproiq_thr = result_ptr->deeproiq_thr();
                    const uint32_t assistq_thr = result_ptr->assistq_thr();
                    const uint32_t roiq_thr = result_ptr->roiq_thr();
                    const uint32_t ctrq_thr = result_ptr->ctrq_thr();

                    const uint32_t boost_bit = BES_BOOST_BACKFILL_BIT;
                    vector<pair<uint32_t, uint32_t>> bucket_bid_vec;
                    vector<pair<uint32_t, uint64_t>> bucket_cpm_vec;
                
                    // 使用deeproiq筛选
                    if (adv->deeproiq >= deeproiq_thr) {
                        const uint32_t select_qvalue = adv->deeproiq;
                        adv->bes_boost_info.mvp_backfill_select_qvalue = adv->deeproiq;
                        adv->bes_boost_info.mvp_backfill_select_qtype = BES_BOOST_SELECT_DEEPROIQ;

                        for (int i = 0; i < result_ptr->deeproiq_bucket_bid_size(); ++i) {
                            const auto& bucket = result_ptr->deeproiq_bucket_bid(i);
                            bucket_bid_vec.emplace_back(bucket.q_budket(), bucket.bid_delta());
                        }
                        for (int i = 0; i < result_ptr->deeproiq_bucket_cpm_size(); ++i) {
                            const auto& bucket = result_ptr->deeproiq_bucket_cpm(i);
                            bucket_cpm_vec.emplace_back(bucket.q_budket(), bucket.cpm_delta());
                        }
                        update_bes_boost_bucket_new(*adv, boost_bit, select_qvalue, bucket_bid_vec, bucket_cpm_vec);
                
                    // 使用roiq筛选
                    } else if (adv->roiq >= roiq_thr) {
                        const uint32_t select_qvalue = adv->roiq;
                        adv->bes_boost_info.mvp_backfill_select_qvalue = adv->roiq;
                        adv->bes_boost_info.mvp_backfill_select_qtype = BES_BOOST_SELECT_ROIQ;

                        for (int i = 0; i < result_ptr->roiq_bucket_bid_size(); ++i) {
                            const auto& bucket = result_ptr->roiq_bucket_bid(i);
                            bucket_bid_vec.emplace_back(bucket.q_budket(), bucket.bid_delta());
                        }
                        for (int i = 0; i < result_ptr->roiq_bucket_cpm_size(); ++i) {
                            const auto& bucket = result_ptr->roiq_bucket_cpm(i);
                            bucket_cpm_vec.emplace_back(bucket.q_budket(), bucket.cpm_delta());
                        }
                        update_bes_boost_bucket_new(*adv, boost_bit, select_qvalue, bucket_bid_vec, bucket_cpm_vec);

                    // 使用assistq筛选
                    } else if (adv->bes_boost_info.assistq >= assistq_thr) {
                        const uint32_t select_qvalue = adv->bes_boost_info.assistq;
                        adv->bes_boost_info.mvp_backfill_select_qvalue = adv->bes_boost_info.assistq;
                        adv->bes_boost_info.mvp_backfill_select_qtype = BES_BOOST_SELECT_ASSISTQ;

                        for (int i = 0; i < result_ptr->assistq_bucket_bid_size(); ++i) {
                            const auto& bucket = result_ptr->assistq_bucket_bid(i);
                            bucket_bid_vec.emplace_back(bucket.q_budket(), bucket.bid_delta());
                        }
                        for (int i = 0; i < result_ptr->assistq_bucket_cpm_size(); ++i) {
                            const auto& bucket = result_ptr->assistq_bucket_cpm(i);
                            bucket_cpm_vec.emplace_back(bucket.q_budket(), bucket.cpm_delta());
                        }
                        update_bes_boost_bucket_new(*adv, boost_bit, select_qvalue, bucket_bid_vec, bucket_cpm_vec);

                    // 使用ctrq筛选
                    } else if (adv->ctrq >= ctrq_thr) {
                        const uint32_t select_qvalue = adv->ctrq;
                        adv->bes_boost_info.mvp_backfill_select_qvalue = adv->ctrq;
                        adv->bes_boost_info.mvp_backfill_select_qtype = BES_BOOST_SELECT_CTRQ;
                        
                        for (int i = 0; i < result_ptr->ctrq_bucket_bid_size(); ++i) {
                            const auto& bucket = result_ptr->ctrq_bucket_bid(i);
                            bucket_bid_vec.emplace_back(bucket.q_budket(), bucket.bid_delta());
                        }
                        for (int i = 0; i < result_ptr->ctrq_bucket_cpm_size(); ++i) {
                            const auto& bucket = result_ptr->ctrq_bucket_cpm(i);
                            bucket_cpm_vec.emplace_back(bucket.q_budket(), bucket.cpm_delta());
                        }
                        update_bes_boost_bucket_new(*adv, boost_bit, select_qvalue, bucket_bid_vec, bucket_cpm_vec);
                    } else {
                        hit_flag = false;
                        CDEBUG_LOG("adv idea_id[%llu] seek dict->adv_dim[%u]+adv_key[%s]+tu[%s], "
                                "deeproiq[%u] < deeproiq_thr[%u] AND roiq[%u] < roiq_thr[%u] AND "
                                "assistq[%u] < assistq_thr[%u] AND ctrq[%u] < ctrq_thr[%u], pass ...",
                                adv->idea_id, adv_dim, adv_key.c_str(), tu,
                                adv->deeproiq, deeproiq_thr, adv->roiq, roiq_thr, 
                                adv->bes_boost_info.assistq, assistq_thr, adv->ctrq, ctrq_thr);
                    }
                }

                if (hit_flag || (g_switches_on(bes_mvp_add_remain_suppport) && hit_remain_flag)) {

                    td._bes_pv_need_cpm_support = true;
                    adv->is_need_cpm_support = true;
                    adv->bes_support_type_new = adv->bes_support_type_new | BES_BOOST_TYPE_BIT(BES_BOOST_BACKFILL_BIT);
                    adv->bes_boost_info.bes_boost_type = 
                        adv->bes_boost_info.bes_boost_type | BES_BOOST_TYPE_BIT(BES_BOOST_BACKFILL_BIT);
                    adv->bes_boost_info.is_bes_boost_adv = true;
                    is_bes_boost_adv = true;

                    CDEBUG_LOG("adv[%llu] seek dict->adv_dim[%u]+adv_key[%s]+tu[%s], "
                            "boost_id[%llu] is_bes_boost_adv[%u] bes_boost_type[%u] bes_support_type[%u], "
                            "bes_pv_need_cpm_support[%u] is_need_cpm_support[%u], "
                            "mvp_backfill_select_qvalue[%u] mvp_backfill_select_qtype[%u], "
                            "bes_boost_bid_delta[%u] bes_boost_cpm_delta[%llu]",
                            adv->idea_id, adv_dim, adv_key.c_str(), tu,
                            adv->bes_boost_info.bes_boost_id, adv->bes_boost_info.is_bes_boost_adv,
                            adv->bes_boost_info.bes_boost_type, adv->bes_support_type_new, 
                            td._bes_pv_need_cpm_support, adv->is_need_cpm_support,
                            adv->bes_boost_info.mvp_backfill_select_qvalue, 
                            adv->bes_boost_info.mvp_backfill_select_qtype,
                            adv->bes_boost_info.bes_boost_bid_delta_vector[BES_BOOST_BACKFILL_BIT],
                            adv->bes_boost_info.bes_boost_cpm_delta_vector[BES_BOOST_BACKFILL_BIT]);
                }
            }

            /****** 客户MVP-已填充流量 ******/
            if (g_switches_on(bes_mvp_filled_move)) {

                bool hit_flag = false;
                const feed::feedas::new_dict::z::BesMvpAllocateDict::V* result_ptr = NULL;
            
                const std::string& unit_id = std::to_string(adv->unit_id);
                const std::string& user_id = std::to_string(adv->user_id);
                const std::string& mining_type = std::to_string(adv->mining_type);
            
                uint32_t adv_dim;
                std::string adv_key;
            
                std::string unitid_miningtype_str;
                base::string_printf(&unitid_miningtype_str, "%s_%s", unit_id.c_str(), mining_type.c_str());
            
                std::string userid_miningtype_str;
                base::string_printf(&userid_miningtype_str, "%s_%s", user_id.c_str(), mining_type.c_str());
            
                if ((result_ptr = BesMvpAllocateDict::seek(
                                FILLED_UNITID_MININGTYPE_DIM, unitid_miningtype_str.c_str(), tu)) != NULL) {
                    hit_flag = true;
                    adv_dim = FILLED_UNITID_MININGTYPE_DIM;
                    adv_key = unitid_miningtype_str;
                } else if ((result_ptr = BesMvpAllocateDict::seek(
                                FILLED_USERID_MININGTYPE_DIM, userid_miningtype_str.c_str(), tu)) != NULL) {
                    hit_flag = true;
                    adv_dim = FILLED_USERID_MININGTYPE_DIM;
                    adv_key = userid_miningtype_str;
                } else if ((result_ptr = BesMvpAllocateDict::seek(
                                FILLED_UNITID_DIM, unit_id.c_str(), tu)) != NULL) {
                    hit_flag = true;
                    adv_dim = FILLED_UNITID_DIM;
                    adv_key = unit_id;
                } else if ((result_ptr = BesMvpAllocateDict::seek(
                                FILLED_USERID_DIM, user_id.c_str(), tu)) != NULL) {
                    hit_flag = true;
                    adv_dim = FILLED_USERID_DIM;
                    adv_key = user_id;
                }
                
                bool hit_remain_flag = false;
                if (g_switches_on(bes_mvp_add_remain_suppport)) {
                    const feed::feedas::new_dict::z::BesMvpAllocateRemainDict::V* result_remain_ptr = NULL;
                    
                    if ((result_remain_ptr = BesMvpAllocateRemainDict::seek(
                                    FILLED_UNITID_MININGTYPE_DIM, unitid_miningtype_str.c_str(), tu)) != NULL) {
                        hit_remain_flag = true;
                        adv_dim = FILLED_UNITID_MININGTYPE_DIM;
                        adv_key = unitid_miningtype_str;
                    } else if ((result_remain_ptr = BesMvpAllocateRemainDict::seek(
                                    FILLED_USERID_MININGTYPE_DIM, userid_miningtype_str.c_str(), tu)) != NULL) {
                        hit_remain_flag = true;
                        adv_dim = FILLED_USERID_MININGTYPE_DIM;
                        adv_key = userid_miningtype_str;
                    } else if ((result_remain_ptr = BesMvpAllocateRemainDict::seek(
                                    FILLED_UNITID_DIM, unit_id.c_str(), tu)) != NULL) {
                        hit_remain_flag = true;
                        adv_dim = FILLED_UNITID_DIM;
                        adv_key = unit_id;
                    } else if ((result_remain_ptr = BesMvpAllocateRemainDict::seek(
                                    FILLED_USERID_DIM, user_id.c_str(), tu)) != NULL) {
                        hit_remain_flag = true;
                        adv_dim = FILLED_USERID_DIM;
                        adv_key = user_id;
                    }

                    if (hit_remain_flag) {
                        const uint32_t remainq_thr = result_remain_ptr->remainq_thr();
                        const uint32_t boost_bit = BES_BOOST_FILLED_BIT;
                        vector<pair<uint32_t, uint32_t>> bucket_bid_vec;
                        vector<pair<uint32_t, uint64_t>> bucket_cpm_vec;

                        if (adv->remain_deeproiq >= remainq_thr) {
                            const uint32_t select_qvalue = adv->remain_deeproiq;
                            adv->bes_boost_info.mvp_filled_select_qvalue = adv->remain_deeproiq;
                            adv->bes_boost_info.mvp_filled_select_qtype = BES_BOOST_SELECT_REMAINQ;
                            
                            bucket_bid_vec.reserve(result_remain_ptr->remainq_bucket_bid_size());
                            for (int i = 0; i < result_remain_ptr->remainq_bucket_bid_size(); ++i) {
                                const auto& bucket = result_remain_ptr->remainq_bucket_bid(i);
                                bucket_bid_vec.emplace_back(bucket.q_budket(), bucket.bid_delta());
                            }
                            bucket_cpm_vec.reserve(result_remain_ptr->remainq_bucket_cpm_size());
                            for (int i = 0; i < result_remain_ptr->remainq_bucket_cpm_size(); ++i) {
                                const auto& bucket = result_remain_ptr->remainq_bucket_cpm(i);
                                bucket_cpm_vec.emplace_back(bucket.q_budket(), bucket.cpm_delta());
                            }
                            update_bes_boost_bucket_new(*adv, boost_bit, select_qvalue, bucket_bid_vec, bucket_cpm_vec);
                            
                            hit_flag = false;
                        } else {
                            hit_remain_flag = false;
                            CDEBUG_LOG("adv idea_id[%llu] seek dict->adv_dim[%u]+adv_key[%s]+tu[%s], "
                                    "remainq[%u] < remainq_thr[%u], pass ...",
                                    adv->idea_id, adv_dim, adv_key.c_str(), tu,
                                    adv->remain_deeproiq, remainq_thr);
                        }
                    }
                }

                if (hit_flag) {
                
                    assist_q_value_t &assistq_value = adv->assistq_value[0];
                    adv->bes_boost_info.assistq = 
                        (assistq_value.valid && (assistq_value.qvalue > 0)) ? assistq_value.qvalue : 0;
                
                    const uint32_t deeproiq_thr = result_ptr->deeproiq_thr();
                    const uint32_t assistq_thr = result_ptr->assistq_thr();
                    const uint32_t roiq_thr = result_ptr->roiq_thr();
                    const uint32_t ctrq_thr = result_ptr->ctrq_thr();
                
                    const uint32_t boost_bit = BES_BOOST_FILLED_BIT;
                    vector<pair<uint32_t, uint32_t>> bucket_bid_vec;
                    vector<pair<uint32_t, uint64_t>> bucket_cpm_vec;
    
                    // 使用deeproiq筛选
                    if (adv->deeproiq >= deeproiq_thr) {
                        const uint32_t select_qvalue = adv->deeproiq;
                        adv->bes_boost_info.mvp_filled_select_qvalue = adv->deeproiq;
                        adv->bes_boost_info.mvp_filled_select_qtype = BES_BOOST_SELECT_DEEPROIQ;
                    
                        for (int i = 0; i < result_ptr->deeproiq_bucket_bid_size(); ++i) {
                            const auto& bucket = result_ptr->deeproiq_bucket_bid(i);
                            bucket_bid_vec.emplace_back(bucket.q_budket(), bucket.bid_delta());
                        }
                        for (int i = 0; i < result_ptr->deeproiq_bucket_cpm_size(); ++i) {
                            const auto& bucket = result_ptr->deeproiq_bucket_cpm(i);
                            bucket_cpm_vec.emplace_back(bucket.q_budket(), bucket.cpm_delta());
                        }
                        update_bes_boost_bucket_new(*adv, boost_bit, select_qvalue, bucket_bid_vec, bucket_cpm_vec);

                    // 使用roiq筛选
                    } else if (adv->roiq >= roiq_thr) {
                        const uint32_t select_qvalue = adv->roiq;
                        adv->bes_boost_info.mvp_filled_select_qvalue = adv->roiq;
                        adv->bes_boost_info.mvp_filled_select_qtype = BES_BOOST_SELECT_ROIQ;
                    
                        for (int i = 0; i < result_ptr->roiq_bucket_bid_size(); ++i) {
                            const auto& bucket = result_ptr->roiq_bucket_bid(i);
                            bucket_bid_vec.emplace_back(bucket.q_budket(), bucket.bid_delta());
                        }
                        for (int i = 0; i < result_ptr->roiq_bucket_cpm_size(); ++i) {
                            const auto& bucket = result_ptr->roiq_bucket_cpm(i);
                            bucket_cpm_vec.emplace_back(bucket.q_budket(), bucket.cpm_delta());
                        }
                        update_bes_boost_bucket_new(*adv, boost_bit, select_qvalue, bucket_bid_vec, bucket_cpm_vec);
                    
                    // 使用assistq筛选
                    } else if (adv->bes_boost_info.assistq >= assistq_thr) {
                        const uint32_t select_qvalue = adv->bes_boost_info.assistq;
                        adv->bes_boost_info.mvp_filled_select_qvalue = adv->bes_boost_info.assistq;
                        adv->bes_boost_info.mvp_filled_select_qtype = BES_BOOST_SELECT_ASSISTQ;
                    
                        for (int i = 0; i < result_ptr->assistq_bucket_bid_size(); ++i) {
                            const auto& bucket = result_ptr->assistq_bucket_bid(i);
                            bucket_bid_vec.emplace_back(bucket.q_budket(), bucket.bid_delta());
                        }
                        for (int i = 0; i < result_ptr->assistq_bucket_cpm_size(); ++i) {
                            const auto& bucket = result_ptr->assistq_bucket_cpm(i);
                            bucket_cpm_vec.emplace_back(bucket.q_budket(), bucket.cpm_delta());
                        }
                        update_bes_boost_bucket_new(*adv, boost_bit, select_qvalue, bucket_bid_vec, bucket_cpm_vec);
                    
                    // 使用ctrq筛选
                    } else if (adv->ctrq >= ctrq_thr) {
                        const uint32_t select_qvalue = adv->ctrq;
                        adv->bes_boost_info.mvp_filled_select_qvalue = adv->ctrq;
                        adv->bes_boost_info.mvp_filled_select_qtype = BES_BOOST_SELECT_CTRQ;
                        
                        for (int i = 0; i < result_ptr->ctrq_bucket_bid_size(); ++i) {
                            const auto& bucket = result_ptr->ctrq_bucket_bid(i);
                            bucket_bid_vec.emplace_back(bucket.q_budket(), bucket.bid_delta());
                        }
                        for (int i = 0; i < result_ptr->ctrq_bucket_cpm_size(); ++i) {
                            const auto& bucket = result_ptr->ctrq_bucket_cpm(i);
                            bucket_cpm_vec.emplace_back(bucket.q_budket(), bucket.cpm_delta());
                        }
                        update_bes_boost_bucket_new(*adv, boost_bit, select_qvalue, bucket_bid_vec, bucket_cpm_vec);
                    } else {
                        hit_flag = false;
                        CDEBUG_LOG("adv idea_id[%llu] seek dict->adv_dim[%u]+adv_key[%s]+tu[%s], "
                                "deeproiq[%u] < deeproiq_thr[%u] AND roiq[%u] < roiq_thr[%u] AND "
                                "assistq[%u] < assistq_thr[%u] AND ctrq[%u] < ctrq_thr[%u], pass ...",
                                adv->idea_id, adv_dim, adv_key.c_str(), tu,
                                adv->deeproiq, deeproiq_thr, adv->roiq, roiq_thr,
                                adv->bes_boost_info.assistq, assistq_thr, adv->ctrq, ctrq_thr);
                    }
                }

                if (hit_flag || (g_switches_on(bes_mvp_add_remain_suppport) && hit_remain_flag)) {

                    td._bes_pv_need_cpm_support = true;
                    adv->is_need_cpm_support = true;
                    adv->bes_support_type_new = adv->bes_support_type_new | BES_BOOST_TYPE_BIT(BES_BOOST_FILLED_BIT);
                    adv->bes_boost_info.bes_boost_type = 
                        adv->bes_boost_info.bes_boost_type | BES_BOOST_TYPE_BIT(BES_BOOST_FILLED_BIT);
                    adv->bes_boost_info.is_bes_boost_adv = true;
                    is_bes_boost_adv = true;

                    CDEBUG_LOG("adv[%llu] seek dict->adv_dim[%u]+adv_key[%s]+tu[%s], "
                            "boost_id[%llu] is_bes_boost_adv[%u] bes_boost_type[%u] bes_support_type[%u], "
                            "bes_pv_need_cpm_support[%u] is_need_cpm_support[%u], "
                            "mvp_filled_select_qvalue[%u] mvp_filled_select_qtype[%u], "
                            "bes_boost_bid_delta[%u] bes_boost_cpm_delta[%llu]",
                            adv->idea_id, adv_dim, adv_key.c_str(), tu,
                            adv->bes_boost_info.bes_boost_id, adv->bes_boost_info.is_bes_boost_adv,
                            adv->bes_boost_info.bes_boost_type, adv->bes_support_type_new,
                            td._bes_pv_need_cpm_support, adv->is_need_cpm_support,
                            adv->bes_boost_info.mvp_filled_select_qvalue, adv->bes_boost_info.mvp_filled_select_qtype,
                            adv->bes_boost_info.bes_boost_bid_delta_vector[BES_BOOST_FILLED_BIT],
                            adv->bes_boost_info.bes_boost_cpm_delta_vector[BES_BOOST_FILLED_BIT]);
                }
            }

			/****** break through TOP1 MVP strategy ******/
            if (g_switches_on(bes_mvp_top1_move)) {

                bool hit_flag = false;
                float ad_cpm_top_thr_ratio = 1.0;
                const feed::feedas::new_dict::z::BesMvpAllocateDict::V* result_ptr = NULL;

                const std::string& unit_id = std::to_string(adv->unit_id);
                const std::string& user_id = std::to_string(adv->user_id);
                const std::string& mining_type = std::to_string(adv->mining_type);

                uint32_t adv_dim;
                std::string adv_key;

                std::string unitid_miningtype_str;
                base::string_printf(&unitid_miningtype_str, "%s_%s", unit_id.c_str(), mining_type.c_str());

                std::string userid_miningtype_str;
                base::string_printf(&userid_miningtype_str, "%s_%s", user_id.c_str(), mining_type.c_str());

                if ((result_ptr = BesMvpAllocateDict::seek(
                                TOP_UNITID_MININGTYPE_DIM, unitid_miningtype_str.c_str(), tu)) != NULL) {
                    hit_flag = true;
                    adv_dim = TOP_UNITID_MININGTYPE_DIM;
                    adv_key = unitid_miningtype_str;
                } else if ((result_ptr = BesMvpAllocateDict::seek(
                                TOP_USERID_MININGTYPE_DIM, userid_miningtype_str.c_str(), tu)) != NULL) {
                    hit_flag = true;
                    adv_dim = TOP_USERID_MININGTYPE_DIM;
                    adv_key = userid_miningtype_str;
                } else if ((result_ptr = BesMvpAllocateDict::seek(
                                TOP_UNITID_DIM, unit_id.c_str(), tu)) != NULL) {
                    hit_flag = true;
                    adv_dim = TOP_UNITID_DIM;
                    adv_key = unit_id;
                } else if ((result_ptr = BesMvpAllocateDict::seek(
                                TOP_USERID_DIM, user_id.c_str(), tu)) != NULL) {
                    hit_flag = true;
                    adv_dim = TOP_USERID_DIM;
                    adv_key = user_id;
                }
                
                bool hit_remain_flag = false;

                if (g_switches_on(bes_mvp_add_remain_suppport)) {
                    const feed::feedas::new_dict::z::BesMvpAllocateRemainDict::V* result_remain_ptr = NULL;

                    if ((result_remain_ptr = BesMvpAllocateRemainDict::seek(
                                    TOP_UNITID_MININGTYPE_DIM, unitid_miningtype_str.c_str(), tu)) != NULL) {
                        hit_remain_flag = true;
                        adv_dim = TOP_UNITID_MININGTYPE_DIM;
                        adv_key = unitid_miningtype_str;
                    } else if ((result_remain_ptr = BesMvpAllocateRemainDict::seek(
                                    TOP_USERID_MININGTYPE_DIM, userid_miningtype_str.c_str(), tu)) != NULL) {
                        hit_remain_flag = true;
                        adv_dim = TOP_USERID_MININGTYPE_DIM;
                        adv_key = userid_miningtype_str;
                    } else if ((result_remain_ptr = BesMvpAllocateRemainDict::seek(
                                    TOP_UNITID_DIM, unit_id.c_str(), tu)) != NULL) {
                        hit_remain_flag = true;
                        adv_dim = TOP_UNITID_DIM;
                        adv_key = unit_id;
                    } else if ((result_remain_ptr = BesMvpAllocateRemainDict::seek(
                                    TOP_USERID_DIM, user_id.c_str(), tu)) != NULL) {
                        hit_remain_flag = true;
                        adv_dim = TOP_USERID_DIM;
                        adv_key = user_id;
                    }

                    if (hit_remain_flag) {
                        const uint32_t remainq_thr = result_remain_ptr->remainq_thr();
                        ad_cpm_top_thr_ratio = result_remain_ptr->ad_cpm_top_thr_ratio();
                        const uint32_t boost_bit = BES_BOOST_TOP_BIT;
                        vector<pair<uint32_t, uint32_t>> bucket_bid_vec;
                        vector<pair<uint32_t, uint64_t>> bucket_cpm_vec;

                        if (adv->remain_deeproiq >= remainq_thr) {
                            const uint32_t select_qvalue = adv->remain_deeproiq;
                            adv->bes_boost_info.mvp_filled_select_qvalue = adv->remain_deeproiq;
                            adv->bes_boost_info.mvp_filled_select_qtype = BES_BOOST_SELECT_REMAINQ;
                            
                            bucket_bid_vec.reserve(result_remain_ptr->remainq_bucket_bid_size());
                            for (int i = 0; i < result_remain_ptr->remainq_bucket_bid_size(); ++i) {
                                const auto& bucket = result_remain_ptr->remainq_bucket_bid(i);
                                bucket_bid_vec.emplace_back(bucket.q_budket(), bucket.bid_delta());
                            }
                            bucket_cpm_vec.reserve(result_remain_ptr->remainq_bucket_cpm_size());
                            for (int i = 0; i < result_remain_ptr->remainq_bucket_cpm_size(); ++i) {
                                const auto& bucket = result_remain_ptr->remainq_bucket_cpm(i);
                                bucket_cpm_vec.emplace_back(bucket.q_budket(), bucket.cpm_delta());
                            }
                            update_bes_boost_bucket_new(*adv, boost_bit, select_qvalue, bucket_bid_vec, bucket_cpm_vec);
                            
                            hit_flag = false;
                        } else {
                            hit_remain_flag = false;
                            CDEBUG_LOG("adv idea_id[%llu] seek dict->adv_dim[%u]+adv_key[%s]+tu[%s], "
                                    "remainq[%u] < remainq_thr[%u], pass ...",
                                    adv->idea_id, adv_dim, adv_key.c_str(), tu,
                                    adv->remain_deeproiq, remainq_thr);
                        }
                    }
                }

                if (hit_flag) {

                    assist_q_value_t &assistq_value = adv->assistq_value[0];
                    adv->bes_boost_info.assistq = 
                        (assistq_value.valid && (assistq_value.qvalue > 0)) ? assistq_value.qvalue : 0;

                    const uint32_t deeproiq_thr = result_ptr->deeproiq_thr();
                    const uint32_t assistq_thr = result_ptr->assistq_thr();
                    const uint32_t roiq_thr = result_ptr->roiq_thr();
                    const uint32_t ctrq_thr = result_ptr->ctrq_thr();
                    ad_cpm_top_thr_ratio = result_ptr->ad_cpm_top_thr_ratio();

                    const uint32_t boost_bit = BES_BOOST_TOP_BIT;
                    vector<pair<uint32_t, uint32_t>> bucket_bid_vec;
                    vector<pair<uint32_t, uint64_t>> bucket_cpm_vec;
                
                    // 使用deeproiq筛选
                    if (adv->deeproiq >= deeproiq_thr) {
                        const uint32_t select_qvalue = adv->deeproiq;
                        adv->bes_boost_info.mvp_filled_select_qvalue = adv->deeproiq;
                        adv->bes_boost_info.mvp_filled_select_qtype = BES_BOOST_SELECT_DEEPROIQ;

                        for (int i = 0; i < result_ptr->deeproiq_bucket_bid_size(); ++i) {
                            const auto& bucket = result_ptr->deeproiq_bucket_bid(i);
                            bucket_bid_vec.emplace_back(bucket.q_budket(), bucket.bid_delta());
                        }
                        for (int i = 0; i < result_ptr->deeproiq_bucket_cpm_size(); ++i) {
                            const auto& bucket = result_ptr->deeproiq_bucket_cpm(i);
                            bucket_cpm_vec.emplace_back(bucket.q_budket(), bucket.cpm_delta());
                        }
                        update_bes_boost_bucket_new(*adv, boost_bit, select_qvalue, bucket_bid_vec, bucket_cpm_vec);
                
                    // 使用roiq筛选
                    } else if (adv->roiq >= roiq_thr) {
                        const uint32_t select_qvalue = adv->roiq;
                        adv->bes_boost_info.mvp_filled_select_qvalue = adv->roiq;
                        adv->bes_boost_info.mvp_filled_select_qtype = BES_BOOST_SELECT_ROIQ;

                        for (int i = 0; i < result_ptr->roiq_bucket_bid_size(); ++i) {
                            const auto& bucket = result_ptr->roiq_bucket_bid(i);
                            bucket_bid_vec.emplace_back(bucket.q_budket(), bucket.bid_delta());
                        }
                        for (int i = 0; i < result_ptr->roiq_bucket_cpm_size(); ++i) {
                            const auto& bucket = result_ptr->roiq_bucket_cpm(i);
                            bucket_cpm_vec.emplace_back(bucket.q_budket(), bucket.cpm_delta());
                        }
                        update_bes_boost_bucket_new(*adv, boost_bit, select_qvalue, bucket_bid_vec, bucket_cpm_vec);

                    // 使用assistq筛选
                    } else if (adv->bes_boost_info.assistq >= assistq_thr) {
                        const uint32_t select_qvalue = adv->bes_boost_info.assistq;
                        adv->bes_boost_info.mvp_filled_select_qvalue = adv->bes_boost_info.assistq;
                        adv->bes_boost_info.mvp_filled_select_qtype = BES_BOOST_SELECT_ASSISTQ;

                        for (int i = 0; i < result_ptr->assistq_bucket_bid_size(); ++i) {
                            const auto& bucket = result_ptr->assistq_bucket_bid(i);
                            bucket_bid_vec.emplace_back(bucket.q_budket(), bucket.bid_delta());
                        }
                        for (int i = 0; i < result_ptr->assistq_bucket_cpm_size(); ++i) {
                            const auto& bucket = result_ptr->assistq_bucket_cpm(i);
                            bucket_cpm_vec.emplace_back(bucket.q_budket(), bucket.cpm_delta());
                        }
                        update_bes_boost_bucket_new(*adv, boost_bit, select_qvalue, bucket_bid_vec, bucket_cpm_vec);

                    // 使用ctrq筛选
                    } else if (adv->ctrq >= ctrq_thr) {
                        const uint32_t select_qvalue = adv->ctrq;
                        adv->bes_boost_info.mvp_filled_select_qvalue = adv->ctrq;
                        adv->bes_boost_info.mvp_filled_select_qtype = BES_BOOST_SELECT_CTRQ;
                        
                        for (int i = 0; i < result_ptr->ctrq_bucket_bid_size(); ++i) {
                            const auto& bucket = result_ptr->ctrq_bucket_bid(i);
                            bucket_bid_vec.emplace_back(bucket.q_budket(), bucket.bid_delta());
                        }
                        for (int i = 0; i < result_ptr->ctrq_bucket_cpm_size(); ++i) {
                            const auto& bucket = result_ptr->ctrq_bucket_cpm(i);
                            bucket_cpm_vec.emplace_back(bucket.q_budket(), bucket.cpm_delta());
                        }
                        update_bes_boost_bucket_new(*adv, boost_bit, select_qvalue, bucket_bid_vec, bucket_cpm_vec);
                    } else {
                        hit_flag = false;
                        CDEBUG_LOG("adv idea_id[%llu] seek dict->adv_dim[%u]+adv_key[%s]+tu[%s], "
                                "deeproiq[%u] < deeproiq_thr[%u] AND roiq[%u] < roiq_thr[%u] AND "
                                "assistq[%u] < assistq_thr[%u] AND ctrq[%u] < ctrq_thr[%u], pass ...",
                                adv->idea_id, adv_dim, adv_key.c_str(), tu,
                                adv->deeproiq, deeproiq_thr, adv->roiq, roiq_thr, 
                                adv->bes_boost_info.assistq, assistq_thr, adv->ctrq, ctrq_thr);
                    }
                }

                if (hit_flag || (g_switches_on(bes_mvp_add_remain_suppport) && hit_remain_flag)) {

                    td._bes_pv_need_top_support = true;
                    adv->is_need_cpm_support = true;
                    adv->bes_support_type_new = adv->bes_support_type_new | BES_BOOST_TYPE_BIT(BES_BOOST_TOP_BIT);
                    adv->bes_boost_info.bes_boost_type = 
                        adv->bes_boost_info.bes_boost_type | BES_BOOST_TYPE_BIT(BES_BOOST_TOP_BIT);
                    adv->bes_boost_info.ad_cpm_top_thr_ratio = ad_cpm_top_thr_ratio;
                    adv->bes_boost_info.is_bes_boost_adv = true;
                    is_bes_boost_adv = true;

                    CDEBUG_LOG("adv[%llu] seek dict->adv_dim[%u]+adv_key[%s]+tu[%s], "
                            "boost_id[%llu] is_bes_boost_adv[%u] bes_boost_type[%u] bes_support_type[%u], "
                            "bes_pv_need_top_support[%u] is_need_cpm_support[%u], "
                            "mvp_filled_select_qvalue[%u] mvp_filled_select_qtype[%u], "
                            "bes_boost_bid_delta[%u] bes_boost_cpm_delta[%llu] ad_cpm_top_thr_ratio[%.2f]",
                            adv->idea_id, adv_dim, adv_key.c_str(), tu,
                            adv->bes_boost_info.bes_boost_id, adv->bes_boost_info.is_bes_boost_adv,
                            adv->bes_boost_info.bes_boost_type, adv->bes_support_type_new, 
                            td._bes_pv_need_top_support, adv->is_need_cpm_support,
                            adv->bes_boost_info.mvp_filled_select_qvalue, 
                            adv->bes_boost_info.mvp_filled_select_qtype,
                            adv->bes_boost_info.bes_boost_bid_delta_vector[BES_BOOST_TOP_BIT],
                            adv->bes_boost_info.bes_boost_cpm_delta_vector[BES_BOOST_TOP_BIT],
                            adv->bes_boost_info.ad_cpm_top_thr_ratio);
                }
            }

            /****** new trade boost *******/
            if (g_switches_on(bes_mvp_trade_new)) {
                auto &res_ptr = adv->win_loss_boost_ptr;

                std::tuple<uint32_t, const char*, int32_t, uint32_t> keys[] = {
                    {cmatch, tu, pid_cid, adv->user_id},
                    {cmatch, app_sid, pid_cid, adv->user_id},
                    {cmatch, "*", pid_cid, adv->user_id},
                    {cmatch, tu, -1, adv->user_id},
                    {cmatch, app_sid, -1, adv->user_id},
                    {cmatch, "*", -1, adv->user_id},
                };

                WinLossBoost::seek_any(keys, [&](const auto* item) {
                    res_ptr = item;
                    return true;
                });


                CDEBUG_LOG("cmatch[%u] appsid[%s] tu[%s] pcid[%d] userid[%u] -> hit[%u]",
                        cmatch, app_sid, tu, pid_cid, adv->user_id, res_ptr != nullptr);


#define BINARY_SEARCH(pb_vec, pb_vec_len, comp_value, log) \
    do { \
        constexpr static uint32_t MAX_BUK_SIZE = 20; \
        CDEBUG_LOG("before loop, " #log " len[%u] comp_value[%u]", pb_vec_len, comp_value); \
        uint32_t left = 0; \
        uint32_t right = min(MAX_BUK_SIZE, pb_vec_len); \
        \
        while (left < right) { \
            uint32_t mid = (left + right) / 2; \
            CDEBUG_LOG("index[%u] thr[%u] comp_value[%u]", mid, pb_vec(mid).thr(), comp_value); \
            if (pb_vec(mid).thr() <= comp_value) { \
                left = mid + 1; \
            } else { \
                right = mid; \
            } \
        } \
        if (left > 0) { \
            hit_flag = true; \
            left = left - 1; \
            adv->bes_boost_info.bes_boost_bid_ratio_vector[BES_BOOST_TRADE_WIN_LOSS] = pb_vec(left).bid().ratio(); \
            adv->bes_boost_info.bes_boost_bid_delta_vector[BES_BOOST_TRADE_WIN_LOSS] = pb_vec(left).bid().delta(); \
            adv->bes_boost_info.bes_boost_cpm_ratio_vector[BES_BOOST_TRADE_WIN_LOSS] = pb_vec(left).cpm().ratio(); \
            adv->bes_boost_info.bes_boost_cpm_delta_vector[BES_BOOST_TRADE_WIN_LOSS] = pb_vec(left).cpm().delta() * 1000; \
            CDEBUG_LOG(#log " hit bucket[%u] comp_value[%u] thr[%u]", \
                        left, comp_value, pb_vec(left).thr()); \
            \
            if (g_switches_on(bes_mvp_trade_fix)) { \
                adv->bes_support_type_new |= BES_BOOST_TYPE_BIT(BES_BOOST_TRADE_WIN_LOSS); \
            } \
            adv->bes_boost_info.bes_boost_type = \
                        adv->bes_boost_info.bes_boost_type | BES_BOOST_TYPE_BIT(BES_BOOST_TRADE_WIN_LOSS); \
            adv->bes_boost_info.is_bes_boost_adv = true; \
            is_bes_boost_adv = true; \
            if (pb_vec(left).cpm().ratio() > 1.0f || pb_vec(left).cpm().delta() > 0) { \
                td._bes_pv_need_top_support = true; \
                adv->is_need_cpm_support = true; \
                adv->bes_boost_info.ad_cpm_top_thr_ratio = max(res_ptr->max_adcpm_ratio(), \
                            adv->bes_boost_info.ad_cpm_top_thr_ratio); \
                adv->bes_boost_info.bes_boost_trade_target_cpm = pb_vec(left).limit() * 1000; \
                CDEBUG_LOG("adv[%u] adcpm_limit[%llu] adcpm_ratio_limit[%.2f]", \
                        adv->user_id, adv->bes_boost_info.bes_boost_trade_target_cpm, adv->bes_boost_info.ad_cpm_top_thr_ratio); \
            } \
        } else { \
            CDEBUG_LOG(#log " miss bucket[%u] comp_value[%u] thr[%u]", \
                        left, comp_value, pb_vec(left).thr()); \
        } \
    } while(0)

                if (res_ptr != nullptr) {
                    bool hit_flag = false;
                    adv->bes_boost_info.bes_boost_trade_mode = res_ptr->mode();
                    CDEBUG_LOG("mode[%u] compet_ecpm[%u] compet_second_cpm[%u]",
                            res_ptr->mode(), aspreq_data.compet_ecpm, aspreq_data.compet_second_cpm);
                    // loss notice
                    if (!hit_flag && (adv->bes_boost_info.bes_boost_trade_mode & WIN_LOSS_BOOST_IF_LOSS) > 0 
                            && aspreq_data.compet_ecpm > 0) {
                        BINARY_SEARCH(res_ptr->loss_bucket, res_ptr->loss_bucket_size(), aspreq_data.compet_ecpm, loss);
                    }

                    // win notice
                    if (!hit_flag && (adv->bes_boost_info.bes_boost_trade_mode & WIN_LOSS_BOOST_IF_WIN) > 0 
                            && aspreq_data.compet_second_cpm > 0) {
                        BINARY_SEARCH(res_ptr->win_bucket, res_ptr->win_bucket_size(), aspreq_data.compet_second_cpm, win);
                    }
                }
#undef BINARY_SEARCH
            }

            if (g_switches_on(device_arrive_boost)) {
                uint32_t media_device_status = 0;
                int32_t latest_arrive = -1;
                int32_t longest_arrive = -1;
                int32_t media_device_retent = -1;
                int32_t media_device_pv = -1;
    
                TRAIT_ADX_CROWD_TAGS(latest_arrive, MEDIA_DEVICE_LATEST_ARRIVE);
                TRAIT_ADX_CROWD_TAGS(longest_arrive, MEDIA_DEVICE_LONGEST_ARRIVE);
                TRAIT_ADX_CROWD_TAGS(media_device_pv, MEDIA_USER_DEVICE_PV);
                CDEBUG_LOG("adx_crowd_tags params [%d,%d,%d]", latest_arrive, longest_arrive, media_device_pv);
            
                int32_t compare_value = media_device_pv;
                if (latest_arrive == -1 && longest_arrive == -1) {
                    // new arrive
                    media_device_status = 1;
                } else if (latest_arrive != -1 && longest_arrive != -1) {
                    // old arrive
                    media_device_status = 2;
                    media_device_retent = longest_arrive - latest_arrive;
                    compare_value = media_device_retent;
                }
                CDEBUG_LOG("strategy params [%d,%d,%d,%d]", 
                        media_device_status, media_device_pv, media_device_retent, compare_value);
                if (media_device_status > 0 && compare_value >= 0) {
                    const feed::feedas::new_dict::z::DeviceArriveBoost::V* device_arrive_boost_ptr = nullptr;

                    std::tuple<uint32_t, uint32_t, const char*, uint32_t> keys_1[] = {
                        {adv->user_id, cmatch, tu, media_device_status},
                        {adv->user_id, cmatch, app_sid, media_device_status},
                        {adv->user_id, cmatch, "*", media_device_status},
                    };

                    DeviceArriveBoost::seek_any(keys_1, [&device_arrive_boost_ptr](const auto *item) {
                            device_arrive_boost_ptr = item;
                            return true;
                        });

                    if (device_arrive_boost_ptr == nullptr) {
                        std::tuple<uint32_t, uint32_t, const char*, uint32_t> keys_2[] = {
                            {adv->user_id, cmatch, tu, 0},
                            {adv->user_id, cmatch, app_sid, 0},
                            {adv->user_id, cmatch, "*", 0},
                        };
                        if (DeviceArriveBoost::seek_any(keys_2, [&device_arrive_boost_ptr](const auto *item) {
                                device_arrive_boost_ptr = item;
                                return true;
                            })) {
                            // if key = 0 hit dict, compare with media_device_pv
                            compare_value = media_device_pv;
                        }
                    }
                    
                    if (device_arrive_boost_ptr != nullptr) {
                        constexpr static uint32_t MAX_BUK_SIZE = 50; 
                        uint32_t left = 0;
                        
                        // seek right bound
                        BINARY_SEARCH_PROTOBUF(left, MAX_BUK_SIZE, 
                            device_arrive_boost_ptr->buks, 
                            device_arrive_boost_ptr->buks_size(),
                            thr, compare_value);
                        if (left < device_arrive_boost_ptr->buks_size()) {
                            auto bucket = device_arrive_boost_ptr->buks(left);
                            CDEBUG_LOG("adv[%u] compare value[%u], buk[%u] thr[%u] bid_ratio[%.2f] bid_delta[%u]",
                                        adv->user_id, compare_value, left, bucket.thr(), bucket.ratio(), bucket.delta());
                            adv->bes_boost_info.is_bes_boost_adv = true;
                            adv->bes_support_type_new |= BES_BOOST_TYPE_BIT(BES_BOOST_DEVICE_ARRIVE_BIT);
                            adv->bes_boost_info.bes_boost_bid_ratio_vector[BES_BOOST_DEVICE_ARRIVE_BIT] = bucket.ratio();
                            adv->bes_boost_info.bes_boost_bid_delta_vector[BES_BOOST_DEVICE_ARRIVE_BIT] = bucket.delta();
                            adv->bes_boost_info.bes_boost_type = 
                                    adv->bes_boost_info.bes_boost_type | BES_BOOST_TYPE_BIT(BES_BOOST_DEVICE_ARRIVE_BIT);
                            CDEBUG_LOG("adv[%u] boost_type[%u] bid_ratio[%.2f] bid_delta[%u]",
                                        adv->user_id, BES_BOOST_DEVICE_ARRIVE_BIT, 
                                        adv->bes_boost_info.bes_boost_bid_ratio_vector[BES_BOOST_DEVICE_ARRIVE_BIT],
                                        adv->bes_boost_info.bes_boost_bid_delta_vector[BES_BOOST_DEVICE_ARRIVE_BIT]);
                        }
                    }
                }
            }

            /****** dianshang rta boost ******/
            if (g_switches_on(bes_mvp_trade_dianshang)) {
                bool hit_flag = false;
                const feed::feedas::new_dict::z::BesDianshangRtaAdjustDict::V* result_ptr = NULL;
                //rta_bid_type: RTA_BID=1, RTA_RISE=2
                if ((result_ptr = BesDianshangRtaAdjustDict::seek(adv->user_id, tu, adv->rta_bid_type)) != NULL){
                    hit_flag = true;
                    CDEBUG_LOG("adv[%llu] rta_bid_type[%u] tu[%s] seek data in dianshang_rta_adjust_dict, hit_flag[%d]", 
                            adv->user_id, adv->rta_bid_type, tu, hit_flag);
                } else if ((result_ptr = BesDianshangRtaAdjustDict::seek(adv->user_id, "0", adv->rta_bid_type)) != NULL){
                    hit_flag = true;
                    CDEBUG_LOG("adv[%llu] rta_bid_type[%u] seek data in dianshang_rta_adjust_dict, hit_flag[%d]", 
                            adv->user_id, adv->rta_bid_type, hit_flag);
                } else {
                    CDEBUG_LOG("adv[%llu] rta_bid_type[%u] tu[%s] not found in dianshang_rta_adjust_dict, hit_flag[%d]", 
                            adv->user_id, adv->rta_bid_type, tu, hit_flag);
                }
                
                if (hit_flag) {
                    const uint32_t obid_thr = result_ptr->obid_thr();
                    const uint32_t boost_bit = BES_BOOST_DIANSHANG;
                    vector<pair<uint32_t, uint32_t>> bucket_bid_vec;
                    vector<pair<uint32_t, uint64_t>> bucket_cpm_vec;
                    
                    if (adv->ocpc_bid >= obid_thr) {
                        for (int i = 0; i < result_ptr->rta_bucket_bid_size(); ++i) {
                            const auto& bucket = result_ptr->rta_bucket_bid(i);
                            bucket_bid_vec.emplace_back(bucket.q_budket(), bucket.bid_delta());
                        }
                        for (int i = 0; i < result_ptr->rta_bucket_cpm_size(); ++i) {
                            const auto& bucket = result_ptr->rta_bucket_cpm(i);
                            bucket_cpm_vec.emplace_back(bucket.q_budket(), bucket.cpm_delta());
                        }
                        update_bes_boost_bucket_new(*adv, boost_bit, adv->ocpc_bid, bucket_bid_vec, bucket_cpm_vec);
                        
                        //boost tag
                        td._bes_pv_need_cpm_support = true;
                        adv->is_need_cpm_support = true;
                        adv->bes_support_type_new = adv->bes_support_type_new | BES_BOOST_TYPE_BIT(BES_BOOST_DIANSHANG);
                        adv->bes_boost_info.bes_boost_type = 
                                adv->bes_boost_info.bes_boost_type | BES_BOOST_TYPE_BIT(BES_BOOST_DIANSHANG);
                        adv->bes_boost_info.is_bes_boost_adv = true;
                        is_bes_boost_adv = true;
                    }
                    
                    CDEBUG_LOG("adv[%llu] rta_bid_type[%u] ocpc_bid[%u] obid_thr[%u] seek dianshang_rta_adjust_dict: "
                            "is_bes_boost_adv[%u] bes_boost_type[%u] bes_support_type[%u] "
                            "bes_pv_need_cpm_support[%u] is_need_cpm_support[%u] "
                            "bes_boost_bid_delta[%u] bes_boost_cpm_delta[%llu]",
                            adv->user_id, adv->rta_bid_type, adv->ocpc_bid, obid_thr, adv->bes_boost_info.is_bes_boost_adv,
                            adv->bes_boost_info.bes_boost_type, adv->bes_support_type_new, 
                            td._bes_pv_need_cpm_support, adv->is_need_cpm_support,
                            adv->bes_boost_info.bes_boost_bid_delta_vector[BES_BOOST_DIANSHANG],
                            adv->bes_boost_info.bes_boost_cpm_delta_vector[BES_BOOST_DIANSHANG]);
                }
            }

            /****** 七猫探量扶持 ******/
            if (g_switches_on(bes_qimao_boost)) {
                bool hit_flag = false;
                float ad_cpm_top_thr_ratio = 1.0;

                if (FLAGS_bda_test) {
                    td.aspreq_data.comp_price = 3000;
                }

                const uint32_t& comp_price = td.aspreq_data.comp_price;
                const feed::feedas::new_dict::z::QimaoBoostRatio::V* result_ptr = NULL;
                const uint64_t cust_id = (uint64_t)adv->user_id;
                const uint32_t mining_type = (uint32_t)adv->mining_type;
                CDEBUG_LOG("comp_price: %lu, mining_type: %u", comp_price, mining_type);

                if (comp_price > 0 && ((result_ptr = QimaoBoostRatio::seek(cust_id, mining_type)) != NULL)) {
                    if (result_ptr->ad_cpm_top_thr_ratio() > 1.0) {
                        ad_cpm_top_thr_ratio = result_ptr->ad_cpm_top_thr_ratio();
                        hit_flag = true;
                    }
                }

                if (hit_flag) {
                    td._bes_pv_need_top_support = true;
                    adv->is_need_cpm_support = true;
                    adv->bes_boost_info.bes_boost_type = 
                        adv->bes_boost_info.bes_boost_type | BES_BOOST_TYPE_BIT(BES_BOOST_QIMAO_BIT);
                    adv->bes_boost_info.ad_cpm_top_thr_ratio = max(ad_cpm_top_thr_ratio,
                           adv->bes_boost_info.ad_cpm_top_thr_ratio);
                    adv->bes_boost_info.is_bes_boost_adv = true;
                    is_bes_boost_adv = true;
                    adv->bes_boost_info.bes_boost_cpm_delta_vector[BES_BOOST_QIMAO_BIT] = 0;
                    
                    CDEBUG_LOG("bes_qimao_boost: adv[%llu] seek cust_id[%lu]+mining_type[%u],"
                            "is_bes_boost_adv[%u] bes_boost_type[%u],"
                            "bes_pv_need_top_support[%u] is_need_cpm_support[%u],"
                            "bes_boost_cpm_delta[%llu] ad_cpm_top_thr_ratio[%.2f]",
                            adv->idea_id, adv->user_id, adv->mining_type,
                            adv->bes_boost_info.is_bes_boost_adv, adv->bes_boost_info.bes_boost_type,
                            td._bes_pv_need_top_support, adv->is_need_cpm_support,
                            adv->bes_boost_info.bes_boost_cpm_delta_vector[BES_BOOST_QIMAO_BIT],
                            adv->bes_boost_info.ad_cpm_top_thr_ratio);
                }
            }

            /****** 竞败数据扶持_v1 ******/
            if (!g_switches_on(bes_compet_boost_v3) && g_switches_on(bes_compet_boost)) {
                uint32_t is_type = 0;
                uint32_t is_media = 0;
                // 判断媒体类型是七猫还是其他
                if (td.aspreq_data.comp_price > 0) {
                    td._compet_status = true;
                    td._compet_price = td.aspreq_data.comp_price;
                    is_type = 1;       // qimao
                } else {
                    const uint32_t cmatch = td.aspreq_data.cmatch[0];
                    const char* app_sid = td.aspreq_data.chargelog[0].app_sid;
                    const char* tu = td.aspreq_data.chargelog[0].tu;

                    uint32_t compet_dsp = td.aspreq_data.compet_dsp;
                    uint64_t compet_ecpm = td.aspreq_data.compet_ecpm;
                    uint32_t compet_type = td.aspreq_data.compet_type;
                    uint32_t compet_status = td.aspreq_data.compet_status;

                    if ((compet_dsp != 65535) && (compet_ecpm > 0) && (compet_type != 65535) &&
                            (compet_status == 1)) {
                        is_type = 2;   // ABCS
                    } else if ((compet_dsp != 65535) && (compet_ecpm > 0) && (compet_type != 65535) &&
                            (compet_status == 65535)) {
                        is_type = 3;   // ABC
                    } else if ((compet_dsp != 65535) && (compet_ecpm > 0) && (compet_type == 65535) &&
                            (compet_status == 65535)) {
                        is_type = 4;   // AB
                    } else if ((compet_dsp == 65535) && (compet_ecpm > 0) && (compet_type == 65535) &&
                            (compet_status == 65535)) {
                        is_type = 5;   // B
                    }

                    if (is_type > 0) {
                        if (CompetMediaDict::seek(cmatch, app_sid, tu, compet_dsp, compet_type) != NULL) {
                            is_media = 1;
                            td._compet_status = true;
                            td._compet_price = td.aspreq_data.compet_ecpm;
                            CDEBUG_LOG("hit compet_media_dict: cmatch[%u], app_sid[%s], "
                                    "tu[%s], compet_dsp[%u], compet_type[%u].",
                                    cmatch, app_sid, tu, compet_dsp, compet_type);
                        } else if (CompetMediaDict::seek(cmatch, app_sid, "*", compet_dsp, compet_type) != NULL) {
                            is_media = 2;
                            td._compet_status = true;
                            td._compet_price = td.aspreq_data.compet_ecpm;
                            CDEBUG_LOG("hit compet_media_dict: cmatch[%u], app_sid[%s], "
                                    "tu[%s], compet_dsp[%u], compet_type[%u].",
                                    cmatch, app_sid, tu, compet_dsp, compet_type);
                        }
                    }
                }
                adv->compet_info_simu.appendf("%u_%u", is_type, is_media);

                // 读取溢价上探ratio
                if (td._compet_status && (td._compet_price > 0)) {
                    const uint64_t cust_id = (uint64_t)adv->user_id;
                    const int64_t mining_type = (int64_t)adv->mining_type;

                    float bid_top_thr_ratio = 1.0;
                    uint32_t roiq_thr = 0;
                    uint32_t is_cust = 0;
                    uint32_t is_roiq = 0;
                    std::tuple<uint64_t, int64_t> keys[] = 
                        {
                            {cust_id, mining_type},
                            {cust_id, -1},
                        };

                    if (CompetCustDict::seek_any(keys, [&](const auto* item) {
                                bid_top_thr_ratio = item->bid_top_thr_ratio();
                                roiq_thr = item->roiq_thr();
                                return true;
                                })
                       ) {
                        is_cust = 1;
                        CDEBUG_LOG("hit compet_cust_dict: cust_id[%lu], minging_type[%u], "
                                "bid_top_thr_ratio[%.2f], roiq_thr[%u], adv_roiq[%u].",
                                cust_id, mining_type, bid_top_thr_ratio, roiq_thr, adv->roiq);
                        if (adv->roiq >= roiq_thr) {
                            is_roiq = 1;
                            td._compet_boost_v1 = true;
                            adv->bes_support_type_new = adv->bes_support_type_new | BES_BOOST_TYPE_BIT(BES_BOOST_QIMAO_BIT);
                            adv->bes_boost_info.bes_boost_type = 
                                adv->bes_boost_info.bes_boost_type | BES_BOOST_TYPE_BIT(BES_BOOST_QIMAO_BIT);
                            adv->bes_boost_info.is_bes_boost_adv = true;
                            is_bes_boost_adv = true;
                            adv->bes_boost_info.bes_boost_bid_ratio_vector[BES_BOOST_QIMAO_BIT] = bid_top_thr_ratio;
                        }
                    }
                    adv->compet_info_simu.appendf("_%u_%u", is_cust, is_roiq);
                }
            }
            
            /****** 竞败数据扶持_v2 ******/
            if (!g_switches_on(bes_compet_boost_v3) && g_switches_on(bes_compet_boost_v2) && ( !(td._compet_boost_v1) )) {
                td._compet_status = false;
                td._compet_price = 0;
                adv->compet_info_simu.clear();

                uint32_t is_type = 0;
                uint32_t is_media = 0;
                const uint32_t cmatch = td.aspreq_data.cmatch[0];
                const char* app_sid = td.aspreq_data.chargelog[0].app_sid;
                const char* tu = td.aspreq_data.chargelog[0].tu;

                uint32_t compet_dsp = td.aspreq_data.compet_dsp;
                uint64_t compet_ecpm = td.aspreq_data.compet_ecpm;
                uint32_t compet_type = td.aspreq_data.compet_type;
                uint32_t compet_status = td.aspreq_data.compet_status;

                float bid_top_thr_ratio = 1.0;
                float fencheng_ratio = 0.6;

                if (g_switches_on(bes_compet_boost_abcs)) {
                    if ((compet_dsp != 65535) && (compet_ecpm > 0) && (compet_type != 65535)) {
                        is_type = 2;   // ABCS/ABC
                    } else if ((compet_dsp != 65535) && (compet_ecpm > 0) && (compet_type == 65535) &&
                            (compet_status == 65535)) {
                        is_type = 4;   // AB
                    } else if ((compet_dsp == 65535) && (compet_ecpm > 0) && (compet_type == 65535) &&
                            (compet_status == 65535)) {
                        is_type = 5;   // B
                    }
                } else {
                    if ((compet_dsp != 65535) && (compet_ecpm > 0) && (compet_type != 65535) &&
                            (compet_status == 1)) {
                        is_type = 2;   // ABCS
                    } else if ((compet_dsp != 65535) && (compet_ecpm > 0) && (compet_type != 65535) &&
                            (compet_status == 65535)) {
                        is_type = 3;   // ABC
                    } else if ((compet_dsp != 65535) && (compet_ecpm > 0) && (compet_type == 65535) &&
                            (compet_status == 65535)) {
                        is_type = 4;   // AB
                    } else if ((compet_dsp == 65535) && (compet_ecpm > 0) && (compet_type == 65535) &&
                            (compet_status == 65535)) {
                        is_type = 5;   // B
                    }
                }

                // 有回传
                if (is_type > 0) {
                    if (g_switches_on(bes_compet_boost_shuaci)) {
                        // 将刷次映射的档位字段作为key，加入媒体词表
                        int32_t compet_shuaci_level = td.bes_shuaci_level;
                        std::tuple<uint32_t, const char*, const char*, int32_t, uint32_t, uint32_t> keys[] =
                        {
                            {cmatch, app_sid, tu, compet_shuaci_level, compet_dsp, compet_type},
                            {cmatch, app_sid, "*", compet_shuaci_level, compet_dsp, compet_type},
                            {cmatch, app_sid, tu, -3, compet_dsp, compet_type},
                            {cmatch, app_sid, "*", -3, compet_dsp, compet_type},
                        };

                        if (CompetMediaNewDictV2::seek_any(keys, [&](const auto* item) {
                                    bid_top_thr_ratio = item->bid_top_thr_ratio();
                                    fencheng_ratio = item->compet_fc_ratio();
                                    return true;
                                    })
                           ){
                            is_media = 1;
                            td._compet_status = true;
                            td._compet_price = compet_ecpm;
                            td._compet_fc_ratio = fencheng_ratio;
                            CDEBUG_LOG("hit compet_media_new_dict_v2: cmatch[%u], app_sid[%s], "
                                    "compet_dsp[%u], compet_type[%u].",
                                    cmatch, app_sid, compet_dsp, compet_type);
                        }
                    } else {
                        std::tuple<uint32_t, const char*, const char*, uint32_t, uint32_t> keys[] =
                        {
                            {cmatch, app_sid, tu, compet_dsp, compet_type},
                            {cmatch, app_sid, "*", compet_dsp, compet_type},
                        };
                        
                        if (CompetMediaNewDict::seek_any(keys, [&](const auto* item) {
                                    bid_top_thr_ratio = item->bid_top_thr_ratio();
                                    fencheng_ratio = item->compet_fc_ratio();
                                    return true;
                                    })
                           ) {
                            is_media = 1;
                            td._compet_status = true;
                            td._compet_price = compet_ecpm;
                            td._compet_fc_ratio = fencheng_ratio;
                            CDEBUG_LOG("hit compet_media_new_dict: cmatch[%u], app_sid[%s], "
                                    "compet_dsp[%u], compet_type[%u].",
                                    cmatch, app_sid, compet_dsp, compet_type);
                        }
                    }
                }
                adv->compet_info_simu.appendf("%u_%u", is_type, is_media);

                if (td._compet_status && (td._compet_price > 0)) {
                    const uint64_t cust_id = (uint64_t)adv->user_id;
                    const int64_t mining_type = (int64_t)adv->mining_type;

                    uint32_t roiq_thr = 0;
                    uint32_t is_cust = 0;
                    uint32_t is_roiq = 0;
                    std::tuple<uint64_t, int64_t, uint32_t, const char*> keys[] =
                    {
                        {cust_id, mining_type, cmatch, tu},
                        {cust_id, mining_type, cmatch, app_sid},
                        {cust_id, -1, cmatch, tu},
                        {cust_id, -1, cmatch, app_sid},
                    };

                    if (CompetCustNewDict::seek_any(keys, [&](const auto* item) {
                                roiq_thr = item->roiq_thr();
                                return true;
                                })
                       ) {
                        is_cust = 1;
                        CDEBUG_LOG("hit compet_cust_new_dict: cust_id[%lu], cmatch[%u], "
                                "roiq_thr[%u], adv_roiq[%u].", cust_id, cmatch, roiq_thr, adv->roiq);
                        if (adv->roiq >= roiq_thr) {
                            is_roiq = 1;
                            adv->bes_support_type_new = adv->bes_support_type_new | BES_BOOST_TYPE_BIT(BES_BOOST_QIMAO_BIT);
                            adv->bes_boost_info.bes_boost_type =
                                adv->bes_boost_info.bes_boost_type | BES_BOOST_TYPE_BIT(BES_BOOST_QIMAO_BIT);
                            adv->bes_boost_info.is_bes_boost_adv = true;
                            is_bes_boost_adv = true;
                            adv->bes_boost_info.bes_boost_bid_ratio_vector[BES_BOOST_QIMAO_BIT] = bid_top_thr_ratio;
                        }
                    }
                    adv->compet_info_simu.appendf("_%u_%u", is_cust, is_roiq);
                }
            }

            /****** bes_compet v3 ******/
            if (g_switches_on(bes_compet_boost_v3)){
                td._compet_back_type = 0;
                adv->compet_info_simu.clear();

                uint32_t is_type = 0;
                const uint32_t cmatch = td.aspreq_data.cmatch[0];
                const char* app_sid = td.aspreq_data.chargelog[0].app_sid;
                const char* tu = td.aspreq_data.chargelog[0].tu;

                uint32_t compet_dsp = td.aspreq_data.compet_dsp;
                uint64_t compet_ecpm = td.aspreq_data.compet_ecpm;
                uint32_t compet_type = td.aspreq_data.compet_type;
                uint32_t compet_status = td.aspreq_data.compet_status;

                if ((compet_dsp != 65535) && (compet_ecpm > 0) && (compet_type != 65535)) {
                    is_type = 2;   // ABCS/ABC
                } else if ((compet_dsp != 65535) && (compet_ecpm > 0) && (compet_type == 65535) &&
                        (compet_status == 65535)) {
                    is_type = 4;   // AB
                } else if ((compet_dsp == 65535) && (compet_ecpm > 0) && (compet_type == 65535) &&
                        (compet_status == 65535)) {
                    is_type = 5;   // B
                }
                if (is_type > 0) {
                    td._compet_status = true;
                    td._compet_price = compet_ecpm;
                    td._compet_back_type = is_type;
                }
                adv->compet_info_simu.appendf("%u", td._compet_back_type);
                CDEBUG_LOG("adv[%llu] compet_dsp[%u], _compet_status[%u], _compet_price[%lu], _compet_back_type[%u], is_type[%u]", 
                    adv->user_id, compet_dsp, td._compet_status, td._compet_price, td._compet_back_type, is_type);

                if (td._compet_status && (td._compet_price > 0)) {
                    uint32_t is_compet_price = 0;
                    uint32_t is_roiq = 0;
                    uint32_t compet_left_bound = 0;
                    uint32_t compet_right_bound = 0;
                    uint32_t compet_level = 0;
                    float max_compet_ratio = 1.0;
                    uint32_t roiq_thr = 0;
                    uint32_t is_compet_winserver = 0;
                    float max_win_ratio = 1.0;
                    float compet_fc_ratio = 1.0;
                    // compet price branch
                    // compet with winserver
                    if (g_switches_on(enable_compet_winserver) && (td.aspreq_data.compet_log == 1)) {
                        uint64_t winserver_left_bound = 0;
                        uint64_t winserver_right_bound = 0;
                        std::tuple<uint32_t, const char*, const char*, int32_t, uint64_t> keys[] =
                            {
                                {cmatch, app_sid, tu, compet_dsp, adv->user_id},
                                {cmatch, app_sid, "*", compet_dsp, adv->user_id},
                                {cmatch, app_sid, tu, compet_dsp, 0},
                                {cmatch, app_sid, "*", compet_dsp, 0},
                                {cmatch, app_sid, "*", -1, 0},
                                {cmatch, "*", "*", compet_dsp, 0},
                                {cmatch, "*", "*", -1, 0},
                            };

                        if (BesCompetWinserverDict::seek_any(keys, [&](const auto* item) {
                            for (int i = 0; i< item->compet_winserver_info_size(); ++i){
                                winserver_left_bound = item->compet_winserver_info(i).left_bound();
                                winserver_right_bound = item->compet_winserver_info(i).right_bound();
                                compet_level = item->compet_winserver_info(i).compet_level();
                                max_win_ratio = item->compet_winserver_info(i).max_win_ratio();
                                compet_fc_ratio = item->compet_winserver_info(i).compet_fc_ratio();
                                td._compet_fc_ratio = compet_fc_ratio;
                                if((compet_ecpm >= winserver_left_bound) && (compet_ecpm < winserver_right_bound)){
                                    adv->compet_level = compet_level;
                                    adv->max_compet_ratio = max_win_ratio;
                                    roiq_thr = item->compet_winserver_info(i).roiq_thr();
                                    break;
                                }
                            }
                            return true;
                            })
                        ){
                            is_compet_winserver = 1;
                            CDEBUG_LOG("adv[%llu] winserver_left_bound[%lu], winserver_right_bound[%lu], compet_level[%lu], max_compet_ratio[%.2f]",
                                        adv->user_id, winserver_left_bound, winserver_right_bound, adv->compet_level, adv->max_compet_ratio);
                            if (adv->roiq >= roiq_thr){
                                is_roiq = 1;
                                adv->bes_support_type_new = adv->bes_support_type_new | BES_BOOST_TYPE_BIT(BES_BOOST_QIMAO_BIT);
                                adv->bes_boost_info.bes_boost_type = 
                                    adv->bes_boost_info.bes_boost_type | BES_BOOST_TYPE_BIT(BES_BOOST_QIMAO_BIT);
                                adv->bes_boost_info.is_bes_boost_adv = true;
                                adv->bes_boost_info.bes_boost_bid_ratio_vector[BES_BOOST_QIMAO_BIT] = adv->max_compet_ratio;
                                CDEBUG_LOG("adv[%llu] adv->bes_support_type_new[%d], bes_boost_bid_ratio_vector[%.2f]",
                                    adv->user_id, adv->bes_support_type_new, adv->bes_boost_info.bes_boost_bid_ratio_vector[BES_BOOST_QIMAO_BIT]);
                            }
                        }
                        adv->compet_info_simu.appendf("_%u_%u_%u_%u_%u_%.2f#%u_%u", is_compet_price, is_roiq, winserver_left_bound, winserver_right_bound, 
                            adv->compet_level, adv->max_compet_ratio, td.aspreq_data.compet_log, is_compet_winserver);
                        CDEBUG_LOG("adv->compet_info_simu[%s]", adv->compet_info_simu.c_str());
                    }
                    if(g_switches_on(enable_compet_price) && !(g_switches_on(enable_compet_winserver) && (td.aspreq_data.compet_log == 1))){
                        std::tuple<uint32_t, const char*, const char*, uint32_t, uint64_t> keys[] =
                            {
                                {cmatch, app_sid, tu, compet_dsp, adv->user_id},
                                {cmatch, app_sid, "*", compet_dsp, adv->user_id},
                            };

                        if (BesCompetPriceDict::seek_any(keys, [&](const auto* item) {
                            for (int i = 0; i< item->compet_level_info_size(); ++i){
                                compet_left_bound = item->compet_level_info(i).left_bound();
                                compet_right_bound = item->compet_level_info(i).right_bound();
                                compet_level = item->compet_level_info(i).compet_level();
                                max_compet_ratio = item->compet_level_info(i).max_compet_ratio();
                                if(((float(compet_ecpm) / 100.0) >= compet_left_bound) && ((float(compet_ecpm) / 100.0) <= compet_right_bound)){
                                    adv->compet_level = compet_level;
                                    adv->max_compet_ratio = max_compet_ratio;
                                    roiq_thr = item->compet_level_info(i).roiq_thr();
                                    break;
                                }
                            }
                            return true;
                            })
                        ){
                            is_compet_price = 1;
                            CDEBUG_LOG("adv[%llu] compet_left_bound[%lu], compet_right_bound[%lu], compet_level[%lu], max_compet_ratio[%.2f]",
                                        adv->user_id, compet_left_bound, compet_right_bound, adv->compet_level, adv->max_compet_ratio);
                            if (adv->roiq >= roiq_thr){
                                is_roiq = 1;
                                adv->bes_support_type_new = adv->bes_support_type_new | BES_BOOST_TYPE_BIT(BES_BOOST_QIMAO_BIT);
                                adv->bes_boost_info.bes_boost_type = 
                                    adv->bes_boost_info.bes_boost_type | BES_BOOST_TYPE_BIT(BES_BOOST_QIMAO_BIT);
                                adv->bes_boost_info.is_bes_boost_adv = true;
                                adv->bes_boost_info.bes_boost_bid_ratio_vector[BES_BOOST_QIMAO_BIT] = adv->max_compet_ratio;
                            }
                        }
                        else{
                            CDEBUG_LOG("adv[%llu] not hit compet price dict", adv->user_id);
                        }
                        adv->compet_info_simu.appendf("_%u_%u_%u_%u_%u_%.2f", is_compet_price, is_roiq, compet_left_bound, compet_right_bound, adv->compet_level, adv->max_compet_ratio);
                    }
                }
            }
        }

        /****** pv标记 ******/
        if (is_bes_boost_adv) {
            td._bes_boost_pv_level = BES_BOOST_PV_LEVEL_3;
        }
    }
    CDEBUG_LOG("bes_boost_set_status->bes_boost_pv_level[%u]", td._bes_boost_pv_level);

    return 0;
}

// boost_type反馈
char BES_OCPC_FEEDBACK_BY_BOOST_TYPE_DICT[] = "bes_ocpc_feedback_by_boost_type";
int bes_boost_feedback(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    
    CHECK_STAT((q_ctx != NULL && advlist != NULL && params != NULL), 
            -1, "q_ctx or advlist or params is null");
    // (void) gid;
    // (void) extra_params;
    // (void) run_level;
    
    if (advlist->empty()) {
        CDEBUG_LOG("advlist is empty");
        return 0;
    }
    // ThreadData& td = TD(q_ctx);
    // 通用字段
    // const char* tu = td.aspreq_data.chargelog[0].tu;

    // 遍历广告, boost_type反馈
    const feed::feedas::new_dict::z::BesOcpcFeedbackByBoostTypeDict::V* bes_ocpc_feedback_by_boost_type_ptr = NULL;
    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
        advt_data_t* adv = *iter;
        CHECK_STAT(adv != NULL, -1, "adv is null");
        
        adv->reach_adjust_coe_boost = 1.0;

        CDEBUG_LOG("bes_boost_feedback: adv[%lu], is_bes_boost_adv[%u], bes_boost_type[%u], reach_adjust_coe_boost[%.2f], "
                         "bes_boost_cpm_delta[%llu], bes_boost_cpm_ratio[%0.2f], bes_boost_price_ratio[%0.2f], "
                         "bes_boost_fillback_cpm_delta[%llu] bes_boost_extra_cpm_delta[%llu]", 
                        adv->user_id, adv->bes_boost_info.is_bes_boost_adv, adv->bes_boost_info.bes_boost_type, adv->reach_adjust_coe_boost,
                        adv->bes_boost_info.bes_boost_cpm_delta, adv->bes_boost_info.bes_boost_cpm_ratio, adv->bes_boost_info.bes_boost_price_ratio,
                        adv->bes_boost_info.bes_boost_fillback_cpm_delta, adv->bes_boost_info.bes_boost_extra_cpm_delta);

        if (adv->bid_type == OCPC_BID_TYPE && adv->ocpc_level == OCPC_SECOND_LEVEL 
                && adv->bes_boost_info.is_bes_boost_adv) {

            if ((bes_ocpc_feedback_by_boost_type_ptr = BesOcpcFeedbackByBoostTypeDict::seek(adv->bes_boost_info.bes_boost_type, 
                        0, adv->user_id)) != NULL) {
                adv->reach_adjust_coe_boost = bes_ocpc_feedback_by_boost_type_ptr->reach_adjust_coe_boost(); 
                CDEBUG_LOG("bes_boost_feedback: adv[%lu], boos_type[%u], reach_adjust_coe_boost[%.2f] from dict", 
                        adv->user_id, adv->bes_boost_info.bes_boost_type, adv->reach_adjust_coe_boost);
            }
        }
    }
    
    return 0;
}

// bes_boost 退场工具
void bes_boost_data_init(
        advt_data_t& adv_data,
        const uint32_t boost_bit,
        const uint32_t boost_exit_status
        ) {

    CDEBUG_LOG("bes_boost_data_init->before_init, adv idea_id[%llu], "
            "bes_support_type[%u] bes_boost_type[%u] bes_boost_exit_status[%u], "
            "bes_boost_cpm_delta_vector->[%lu], bes_boost_cpm_ratio_vector->[%0.2f], "
            "bes_boost_bid_delta_vector->[%lu], bes_boost_bid_ratio_vector->[%0.2f], "
            "bes_boost_price_ratio_vector->[%0.2f], bes_boost_adcpm_ratio_vector->[%0.2f]",
            adv_data.idea_id, adv_data.bes_support_type_new, 
            adv_data.bes_boost_info.bes_boost_type, adv_data.bes_boost_info.bes_boost_exit_status,
            adv_data.bes_boost_info.bes_boost_cpm_delta_vector[boost_bit],
            adv_data.bes_boost_info.bes_boost_cpm_ratio_vector[boost_bit],
            adv_data.bes_boost_info.bes_boost_bid_delta_vector[boost_bit],
            adv_data.bes_boost_info.bes_boost_bid_ratio_vector[boost_bit], 
            adv_data.bes_boost_info.bes_boost_price_ratio_vector[boost_bit],
            adv_data.bes_boost_info.bes_boost_adcpm_ratio_vector[boost_bit]);


    adv_data.bes_support_type_new &= BES_BOOST_TYPE_EXIT_BIT(boost_bit);
    adv_data.bes_boost_info.bes_boost_type &= BES_BOOST_TYPE_EXIT_BIT(boost_bit);
    adv_data.bes_boost_info.bes_boost_exit_status |= boost_exit_status;

    //  boost_结构的初始化
    adv_data.bes_boost_info.bes_boost_cpm_delta_vector[boost_bit] = 0;
    adv_data.bes_boost_info.bes_boost_cpm_ratio_vector[boost_bit] = 1.0;
    
    adv_data.bes_boost_info.bes_boost_bid_delta_vector[boost_bit] = 0;
    adv_data.bes_boost_info.bes_boost_bid_ratio_vector[boost_bit] = 1.0;
    
    adv_data.bes_boost_info.bes_boost_price_ratio_vector[boost_bit] = 1.0;
    adv_data.bes_boost_info.bes_boost_adcpm_ratio_vector[boost_bit] = 1.0;

    CDEBUG_LOG("bes_boost_data_init->after_init, adv idea_id[%llu], "
            "bes_support_type[%u] bes_boost_type[%u] bes_boost_exit_status[%u], "
            "bes_boost_cpm_delta_vector->[%lu], bes_boost_cpm_ratio_vector->[%0.2f], "
            "bes_boost_bid_delta_vector->[%lu], bes_boost_bid_ratio_vector->[%0.2f], "
            "bes_boost_price_ratio_vector->[%0.2f], bes_boost_adcpm_ratio_vector->[%0.2f]",
            adv_data.idea_id, adv_data.bes_support_type_new,
            adv_data.bes_boost_info.bes_boost_type, adv_data.bes_boost_info.bes_boost_exit_status,
            adv_data.bes_boost_info.bes_boost_cpm_delta_vector[boost_bit],
            adv_data.bes_boost_info.bes_boost_cpm_ratio_vector[boost_bit],
            adv_data.bes_boost_info.bes_boost_bid_delta_vector[boost_bit],
            adv_data.bes_boost_info.bes_boost_bid_ratio_vector[boost_bit],
            adv_data.bes_boost_info.bes_boost_price_ratio_vector[boost_bit],
            adv_data.bes_boost_info.bes_boost_adcpm_ratio_vector[boost_bit]);
}

// bes_boost退场插件
char BES_SUPPORT_TU_BLACKLIST_NEW[] = "bes_support_tu_blacklist_new";
int bes_boost_exit(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    
    CHECK_STAT((q_ctx != NULL && advlist != NULL && params != NULL), 
            -1, "q_ctx or advlist or params is null");
    
    (void) gid;
    (void) extra_params;
    (void) run_level;
    
    if (advlist->empty()) {
        CDEBUG_LOG("advlist is empty");
        return 0;
    }
    
    ThreadData& td = TD(q_ctx);

    /***** tu黑名单退场- ******/
    const char* tu = td.aspreq_data.chargelog[0].tu;
    const feed::feedas::new_dict::z::BesSupportTuBlacklistNew::V* dict_result_ptr = NULL;
    if (g_switches_on(bes_boost_tu_blacklist) && tu != NULL && tu[0] != '\0' && 
            ((dict_result_ptr = BesSupportTuBlacklistNew::seek(tu)) != NULL)) {
        
        td._bes_boost_black_support_type = dict_result_ptr->bes_boost_black_support_type();
        CDEBUG_LOG("tu[%s] hit bes_support_tu_blacklist_new, bes_boost_black_support_type[%u]",
                tu, td._bes_boost_black_support_type);
    }

    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
        advt_data_t* adv = *iter;

        // 1.再营销扶持, 枚举1
        if (adv->bes_boost_info.is_bes_boost_adv && 
                ((adv->bes_boost_info.bes_boost_type & BES_BOOST_TYPE_BIT(BES_BOOST_REMARK_BIT)) > 0)) {
            const uint32_t boost_bit = BES_BOOST_REMARK_BIT;

            // 退场标记-tu黑名单
            if (g_switches_on(bes_boost_tu_blacklist) && 
                    (td._bes_boost_black_support_type & BES_BOOST_TYPE_BIT(boost_bit)) > 0) {
                if (!g_switches_on(enable_skip_remarket_init) || adv->persuit_comp_level == 0) {
                    const uint32_t boost_exit_status = BES_BOOST_EXIT_STATUS_TU;
                    bes_boost_data_init(*adv, boost_bit, boost_exit_status);
                }
            }
        }

        // 2.客户冷启动, 枚举4
        if (adv->bes_boost_info.is_bes_boost_adv && 
                ((adv->bes_boost_info.bes_boost_type & BES_BOOST_TYPE_BIT(BES_BOOST_COLDBOOT_BIT)) > 0)) {
            const uint32_t boost_bit = BES_BOOST_COLDBOOT_BIT;

            //  退场标记-强扶持已占流量
            if (td._bes_pv_need_strong_support) {
                const uint32_t boost_exit_status = BES_BOOST_EXIT_STATUS_STRONG;
                bes_boost_data_init(*adv, boost_bit, boost_exit_status);
            }

            // 退场标记-tu黑名单
            if (g_switches_on(bes_boost_tu_blacklist) && 
                    (td._bes_boost_black_support_type & BES_BOOST_TYPE_BIT(boost_bit)) > 0) {    
                const uint32_t boost_exit_status = BES_BOOST_EXIT_STATUS_TU;
                bes_boost_data_init(*adv, boost_bit, boost_exit_status);
            }
        }

        // 3.行业运营-boost, 枚举8
        if (adv->bes_boost_info.is_bes_boost_adv && 
                ((adv->bes_boost_info.bes_boost_type & BES_BOOST_TYPE_BIT(BES_BOOST_TRADE_BIT)) > 0)) {
            const uint32_t boost_bit = BES_BOOST_TRADE_BIT;

            //  退场标记-强扶持已占流量
            if (td._bes_pv_need_strong_support) {
                const uint32_t boost_exit_status = BES_BOOST_EXIT_STATUS_STRONG;
                bes_boost_data_init(*adv, boost_bit, boost_exit_status);
            }

            // 退场标记-tu黑名单
            if (g_switches_on(bes_boost_tu_blacklist) && 
                    (td._bes_boost_black_support_type & BES_BOOST_TYPE_BIT(boost_bit)) > 0) {
                const uint32_t boost_exit_status = BES_BOOST_EXIT_STATUS_TU;
                bes_boost_data_init(*adv, boost_bit, boost_exit_status);
            }

            // 退场标记-预算门槛
            if (adv->bes_boost_info.bes_boost_spend_budget > adv->bes_boost_info.bes_boost_target_budget) {
                const uint32_t boost_exit_status = BES_BOOST_EXIT_STATUS_OVER_BUDGET; 
                bes_boost_data_init(*adv, boost_bit, boost_exit_status);
            }
        }
        
        // 4.行业运营-刷次, 枚举16
        if (adv->bes_boost_info.is_bes_boost_adv && 
                ((adv->bes_boost_info.bes_boost_type & BES_BOOST_TYPE_BIT(BES_BOOST_DEVICE_PV_BIT)) > 0)) {
            const uint32_t boost_bit = BES_BOOST_DEVICE_PV_BIT;

            //  退场标记-强扶持已占流量
            if (td._bes_pv_need_strong_support) {
                const uint32_t boost_exit_status = BES_BOOST_EXIT_STATUS_STRONG;
                bes_boost_data_init(*adv, boost_bit, boost_exit_status);
            }
            
            // 退场标记-tu黑名单
            if (g_switches_on(bes_boost_tu_blacklist) && 
                    (td._bes_boost_black_support_type & BES_BOOST_TYPE_BIT(boost_bit)) > 0) {
                const uint32_t boost_exit_status = BES_BOOST_EXIT_STATUS_TU;
                bes_boost_data_init(*adv, boost_bit, boost_exit_status);
            }
        }

        // 5.助攻扶持, 枚举64
        if (adv->bes_boost_info.is_bes_boost_adv &&
                ((adv->bes_boost_info.bes_boost_type & BES_BOOST_TYPE_BIT(BES_BOOST_ASSISTQ_BIT)) > 0)) {
            const uint32_t boost_bit = BES_BOOST_ASSISTQ_BIT;

            //  退场标记-强扶持已占流量
            if (td._bes_pv_need_strong_support) {
                const uint32_t boost_exit_status = BES_BOOST_EXIT_STATUS_STRONG;
                bes_boost_data_init(*adv, boost_bit, boost_exit_status);
            }

            // 退场标记-tu黑名单
            if (g_switches_on(bes_boost_tu_blacklist) && 
                    (td._bes_boost_black_support_type & BES_BOOST_TYPE_BIT(boost_bit)) > 0) {
                const uint32_t boost_exit_status = BES_BOOST_EXIT_STATUS_TU;
                bes_boost_data_init(*adv, boost_bit, boost_exit_status);
            }

            // 退场标记-助攻q相关
            assist_q_value_t &assistq_value = adv->assistq_value[0];
            if (assistq_value.valid && (assistq_value.qvalue > 0) && 
                    (assistq_value.params.his_val > 0) && 
                    ((assistq_value.strategy_type & BES_BOOST_TRANSFER) > 0)) {

                // 退场标记-助攻q小于门槛
                if (assistq_value.qvalue < assistq_value.params.assistq_filter_threshold) {
                    const uint32_t boost_exit_status = BES_BOOST_EXIT_STATUS_AS_ASSISTQ_THR;
                    bes_boost_data_init(*adv, boost_bit, boost_exit_status);
                }

                // 退场标记-roiq高于门槛
                if (adv->roiq >= assistq_value.params.bid_ratio_roiq_threshold) {
                    const uint32_t boost_exit_status = BES_BOOST_EXIT_STATUS_HIGH_ROIQ_THR;
                    bes_boost_data_init(*adv, boost_bit, boost_exit_status);
                }
            }
        }

        // 6.mvp补余通路, 枚举128
        if (adv->bes_boost_info.is_bes_boost_adv && 
                ((adv->bes_boost_info.bes_boost_type & BES_BOOST_TYPE_BIT(BES_BOOST_BACKFILL_BIT)) > 0)) {
            const uint32_t boost_bit = BES_BOOST_BACKFILL_BIT;

            //  退场标记-强扶持已占流量
            if (td._bes_pv_need_strong_support) {
                const uint32_t boost_exit_status = BES_BOOST_EXIT_STATUS_STRONG;
                bes_boost_data_init(*adv, boost_bit, boost_exit_status);
            }

            // 退场标记-tu黑名单
            if (g_switches_on(bes_boost_tu_blacklist) && 
                    (td._bes_boost_black_support_type & BES_BOOST_TYPE_BIT(boost_bit)) > 0) {
                const uint32_t boost_exit_status = BES_BOOST_EXIT_STATUS_TU;
                bes_boost_data_init(*adv, boost_bit, boost_exit_status);
            }
        }
            
        // 7.mvp已填充通路, 枚举256
        if (adv->bes_boost_info.is_bes_boost_adv &&
                ((adv->bes_boost_info.bes_boost_type & BES_BOOST_TYPE_BIT(BES_BOOST_FILLED_BIT)) > 0)) {
            const uint32_t boost_bit = BES_BOOST_FILLED_BIT;

            //  退场标记-强扶持已占流量
            if (td._bes_pv_need_strong_support) {
                const uint32_t boost_exit_status = BES_BOOST_EXIT_STATUS_STRONG;
                bes_boost_data_init(*adv, boost_bit, boost_exit_status);
            }

            // 退场标记-tu黑名单
            if (g_switches_on(bes_boost_tu_blacklist) && 
                    (td._bes_boost_black_support_type & BES_BOOST_TYPE_BIT(boost_bit)) > 0) {
                const uint32_t boost_exit_status = BES_BOOST_EXIT_STATUS_TU;
                bes_boost_data_init(*adv, boost_bit, boost_exit_status);
            }
        }
        
        // 8.bes RTA dianshang, enum 2
        if (g_switches_on(bes_mvp_trade_dianshang_exit)) {
            CDEBUG_LOG("adv[%llu] use bes_mvp_trade_dianshang_exit", adv->user_id);
            if (adv->bes_boost_info.is_bes_boost_adv && 
                    ((adv->bes_boost_info.bes_boost_type & BES_BOOST_TYPE_BIT(BES_BOOST_DIANSHANG)) > 0)) {
                const uint32_t boost_bit = BES_BOOST_DIANSHANG;

                if (td._bes_pv_need_strong_support) {
                    const uint32_t boost_exit_status = BES_BOOST_EXIT_STATUS_STRONG;
                    bes_boost_data_init(*adv, boost_bit, boost_exit_status);                           
                }
                                                                    
                if (g_switches_on(bes_boost_tu_blacklist) &&                                           
                        (td._bes_boost_black_support_type & BES_BOOST_TYPE_BIT(boost_bit)) > 0) {                                                       
                    const uint32_t boost_exit_status = BES_BOOST_EXIT_STATUS_TU;                                                                      
                    bes_boost_data_init(*adv, boost_bit, boost_exit_status);                                                               
                }
            }    
        } 

        /****** 最终的广告退场标记 ******/
        if (adv->bes_boost_info.bes_boost_type == BES_BOOST_NO && 
                adv->bes_boost_info.bes_boost_exit_status > 0) {
            adv->bes_boost_info.is_bes_boost_adv = false;
            adv->is_need_strong_support = false;
            adv->is_need_cpm_support = false;
            CDEBUG_LOG("adv idea_id[%llu] final exit: "
                    "is_bes_boost_adv[%u] bes_boost_type[%u] bes_boost_exit_status[%u]", 
                    adv->idea_id, adv->bes_boost_info.is_bes_boost_adv, 
                    adv->bes_boost_info.bes_boost_type, adv->bes_boost_info.bes_boost_exit_status);
        }
    }
    
    return 0;
}

// bes_boost合并cpm扶持
int bes_boost_cpm_support(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {

    CHECK_STAT((q_ctx != NULL && advlist != NULL && params != NULL), 
            -1, "q_ctx or advlist or params is null");

    if (advlist->empty()) {
        CDEBUG_LOG("advlist is empty");
        return 0;
    }

    ThreadData& td = TD(q_ctx);

    // 全量流量扶持叠加的boost_type
    std::vector<uint32_t> bes_boost_type_bit_vector;
    if (PD()->global_params_conf->has_bes_boost_type_bit_list()) {
        const std::string& bes_boost_type_bit_list = 
            PD()->global_params_conf->bes_boost_type_bit_list();
        bes_boost_type_bit_vector.clear();
        parse_string_into_int_vector(bes_boost_type_bit_list, bes_boost_type_bit_vector);
        CDEBUG_LOG("global_params->bes_boost_type_bit_vector size[%u]", 
                bes_boost_type_bit_vector.size());
    }

    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
        advt_data_t* adv = *iter;

        // 只针对boost广告进行合并, 最长遍历为 adv_size * 16
        if (adv->bes_boost_info.is_bes_boost_adv) {

            // 需要清空原bs透传的扶持值
            adv->bes_boost_info.bes_boost_cpm_delta = 0;
            adv->bes_boost_info.bes_boost_cpm_ratio = 1.0;
            adv->bes_boost_info.bes_boost_price_ratio = 1.0;
            adv->bes_boost_info.bes_boost_adcpm_ratio = 1.0;
            adv->bes_boost_info.bes_boost_fillback_cpm_delta = 0;
            adv->bes_boost_info.bes_boost_extra_cpm_delta = 0;

            // 全量流量扶持叠加cpm, 同样也是对boost扶持结构做统一控制
            for (const auto &boost_type_bit : bes_boost_type_bit_vector) {
                if ((BES_BOOST_TYPE_BIT(boost_type_bit) & adv->bes_boost_info.bes_boost_type) > 0) {

                    adv->bes_boost_info.bes_boost_cpm_delta += 
                        adv->bes_boost_info.bes_boost_cpm_delta_vector[boost_type_bit];
                    adv->bes_boost_info.bes_boost_cpm_ratio *= 
                        adv->bes_boost_info.bes_boost_cpm_ratio_vector[boost_type_bit];

                    adv->bes_boost_info.bes_boost_price_ratio *= 
                        adv->bes_boost_info.bes_boost_price_ratio_vector[boost_type_bit];
                    adv->bes_boost_info.bes_boost_adcpm_ratio *= 
                        adv->bes_boost_info.bes_boost_adcpm_ratio_vector[boost_type_bit];

                    CDEBUG_LOG("adv[%llu] bes_boost_type_bit->[%u], "\
                            "bes_boost_cpm_delta[%llu] cpm_delta_vector->[%llu], "\
                            "bes_boost_cpm_ratio[%.2f] cpm_ratio_vector->[%.2f], "\
                            "bes_boost_price_ratio[%.2f] price_ratio_vector->[%.2f], "\
                            "bes_boost_adcpm_ratio[%.2f] adcpm_ratio_vector->[%.2f]",
                            adv->idea_id, BES_BOOST_TYPE_BIT(boost_type_bit),
                            adv->bes_boost_info.bes_boost_cpm_delta, 
                            adv->bes_boost_info.bes_boost_cpm_delta_vector[boost_type_bit],
                            adv->bes_boost_info.bes_boost_cpm_ratio,
                            adv->bes_boost_info.bes_boost_cpm_ratio_vector[boost_type_bit],
                            adv->bes_boost_info.bes_boost_price_ratio,
                            adv->bes_boost_info.bes_boost_price_ratio_vector[boost_type_bit],
                            adv->bes_boost_info.bes_boost_adcpm_ratio,
                            adv->bes_boost_info.bes_boost_adcpm_ratio_vector[boost_type_bit]);
                }
            }

            // 为了耦合当前的扶持框架，以下字段也需赋值, 后续会全部使用boost结构体
            adv->bes_support_cpm_b = adv->bes_boost_info.bes_boost_cpm_delta;
            adv->bes_support_cpm_a = adv->bes_boost_info.bes_boost_cpm_ratio;
            adv->bes_support_price_ratio = adv->bes_boost_info.bes_boost_price_ratio;
            adv->bes_support_adcpm_ratio = adv->bes_boost_info.bes_boost_adcpm_ratio;

            // 补余mvp只有单独的boost_type
            if ((BES_BOOST_TYPE_BIT(BES_BOOST_BACKFILL_BIT) & adv->bes_boost_info.bes_boost_type) > 0) {
                
                adv->bes_boost_info.bes_boost_fillback_cpm_delta += 
                    adv->bes_boost_info.bes_boost_cpm_delta_vector[BES_BOOST_BACKFILL_BIT];
            }

            if (g_switches_on(bes_mvp_top1_move)) {
                if ((BES_BOOST_TYPE_BIT(BES_BOOST_TOP_BIT) & adv->bes_boost_info.bes_boost_type) > 0) {
                    adv->bes_boost_info.bes_boost_extra_cpm_delta += 
                        adv->bes_boost_info.bes_boost_cpm_delta_vector[BES_BOOST_TOP_BIT];
                }
            }

            if (g_switches_on(bes_mvp_trade_new)) {
                if ((BES_BOOST_TYPE_BIT(BES_BOOST_TRADE_WIN_LOSS) & adv->bes_boost_info.bes_boost_type) > 0) {
                    adv->bes_boost_info.bes_boost_extra_cpm_delta += 
                        adv->bes_boost_info.bes_boost_cpm_delta_vector[BES_BOOST_TRADE_WIN_LOSS];
                    adv->bes_boost_info.bes_boost_extra_cpm_ratio *= 
                        adv->bes_boost_info.bes_boost_cpm_ratio_vector[BES_BOOST_TRADE_WIN_LOSS];
                }
            }
            
            if (g_switches_on(enable_bes_boost_feedback)) {
                CDEBUG_LOG("bes_boost_cpm_support before: adv[%llu], bes_boost_type[%u], "
                                 "bes_boost_cpm_delta[%llu], bes_boost_cpm_ratio[%0.2f], "
                                 "bes_boost_fillback_cpm_delta[%llu], bes_boost_extra_cpm_delta[%llu], "
                                 "reach_adjust_coe_boost[%.2f]", 
                                 adv->idea_id, adv->bes_boost_info.bes_boost_type, 
                                 adv->bes_boost_info.bes_boost_cpm_delta, adv->bes_boost_info.bes_boost_cpm_ratio, 
                                 adv->bes_boost_info.bes_boost_fillback_cpm_delta, 
                                 adv->bes_boost_info.bes_boost_extra_cpm_delta, adv->reach_adjust_coe_boost);
                adv->bes_boost_info.bes_boost_cpm_delta = static_cast<uint64_t>((double)adv->bes_boost_info.bes_boost_cpm_delta * adv->reach_adjust_coe_boost);
                adv->bes_boost_info.bes_boost_cpm_ratio *= adv->reach_adjust_coe_boost;
                adv->bes_boost_info.bes_boost_fillback_cpm_delta = static_cast<uint64_t>((double)adv->bes_boost_info.bes_boost_fillback_cpm_delta * adv->reach_adjust_coe_boost);
                adv->bes_boost_info.bes_boost_extra_cpm_delta = static_cast<uint64_t>((double)adv->bes_boost_info.bes_boost_extra_cpm_delta * adv->reach_adjust_coe_boost);
                CDEBUG_LOG("bes_boost_cpm_support after: adv[%llu], bes_boost_type[%u], "
                                 "bes_boost_cpm_delta[%llu], bes_boost_cpm_ratio[%0.2f], "
                                 "bes_boost_fillback_cpm_delta[%llu], bes_boost_extra_cpm_delta[%llu], "
                                 "reach_adjust_coe_boost[%.2f]", 
                                 adv->idea_id, adv->bes_boost_info.bes_boost_type, 
                                 adv->bes_boost_info.bes_boost_cpm_delta, adv->bes_boost_info.bes_boost_cpm_ratio, 
                                 adv->bes_boost_info.bes_boost_fillback_cpm_delta, 
                                 adv->bes_boost_info.bes_boost_extra_cpm_delta, adv->reach_adjust_coe_boost);
                adv->bes_support_cpm_b = adv->bes_boost_info.bes_boost_cpm_delta;
                adv->bes_support_cpm_a = adv->bes_boost_info.bes_boost_cpm_ratio;

            }

            CDEBUG_LOG("bes_boost_cpm_support: adv[%llu], "
                    "is_bes_boost_adv[%u] bes_support_type[%u] bes_boost_type[%u], "
                    "bes_boost_cpm_delta[%llu] bes_support_cpm_b[%llu], "
                    "bes_boost_cpm_ratio[%0.2f] bes_support_cpm_a[%0.2f], "
                    "bes_boost_price_ratio[%0.2f] bes_support_price_ratio[%0.2f], "
                    "bes_boost_adcpm_ratio[%0.2f] bes_support_adcpm_ratio[%0.2f], "
                    "bes_boost_fillback_cpm_delta[%llu] bes_boost_extra_cpm_delta[%llu]", 
					adv->idea_id, adv->bes_boost_info.is_bes_boost_adv, 
                    adv->bes_support_type_new, adv->bes_boost_info.bes_boost_type, 
                    adv->bes_boost_info.bes_boost_cpm_delta, adv->bes_support_cpm_b, 
                    adv->bes_boost_info.bes_boost_cpm_ratio, adv->bes_support_cpm_a,
                    adv->bes_boost_info.bes_boost_price_ratio, adv->bes_support_price_ratio,
                    adv->bes_boost_info.bes_boost_adcpm_ratio, adv->bes_support_adcpm_ratio,
                    adv->bes_boost_info.bes_boost_fillback_cpm_delta,
					adv->bes_boost_info.bes_boost_extra_cpm_delta);
        }
    }

    return 0;
}

char BES_ADCPM_STRATEGY_DICT[] = "bes_adcpm_strategy_dict";
char TU_USERID_ADCPM_RATIO_DICT[] = "tu_userid_adcpm_ratio_dict";
char BES_NOT_CACHE_ADCPM_RATIO_ADJUST_DICT[] = "bes_not_cache_adcpm_ratio_adjust_dict";
char BES_ADX_ADCPM_STRATEGY_DICT[] = "bes_adx_adcpm_strategy_dict";
char BES_ADJUST_ADCPM_RATIO_DICT[] = "bes_adjust_adcpm_ratio_dict";
int bes_adcpm_set_status(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {

    CHECK_STAT((q_ctx != NULL && advlist != NULL && params != NULL), 
            -1, "q_ctx or advlist or params is null");

    if (advlist->empty()) {
        CDEBUG_LOG("advlist is empty");
        return 0;
    }

    ThreadData& td = TD(q_ctx);
    // common 
    uint32_t cmatch = td.aspreq_data.cmatch[0];
    const char* app_sid = td.aspreq_data.chargelog[0].app_sid;
    const char* tu = td.aspreq_data.chargelog[0].tu;
    CDEBUG_LOG("flow result app_sid[%s] tu[%s]", app_sid, tu);

    static const uint32_t ALL_KEY_AD = 0;
    //static const std::string ALL_KEY_CL = "*"; 
    static const uint32_t FTYPE_FOR_ALL = 65535;

    // adx flow tu_userid adjust ad_cpm_ratio
    if (g_switches_on(adjust_adx_tu_userid_adcpm_ratio)) {
        float tu_userid_adcpm_ratio = 1.0;
        const feed::feedas::new_dict::z::TuUseridAdcpmRatioDict::V* dict_ptr = NULL;
        for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
            advt_data_t* adv = *iter;
            if (adv == NULL) {
                CWARNING_LOG("adv pointer is null");
                continue;
            }
            
            if ((dict_ptr = TuUseridAdcpmRatioDict::seek(app_sid, tu, adv->user_id)) != NULL) {
                tu_userid_adcpm_ratio = dict_ptr->ad_cpm_ratio();
                CDEBUG_LOG("hit tu_userid_adcpm_ratio_dict, adv[%llu] adcpm_ratio[%.2f]",
                        adv->user_id, tu_userid_adcpm_ratio);
                // recover origin adcpm_ratio
                adv->ad_cpm_ratio = tu_userid_adcpm_ratio;
                CDEBUG_LOG("adv[%llu] after adjust adcpm_ratio[%.2f]", adv->user_id, adv->ad_cpm_ratio());
            }
        }
    }

    // not cache flow adjust adcpm_ratio to improve shows_win
    if (g_switches_on(enable_adjust_cache_flow_adcpm_ratio)) {
        float adjust_ad_cpm_ratio = 1.0;
        ls_cache_info& cache_info = td._ls_cache_info;
        const feed::feedas::new_dict::z::BesNotCacheAdcpmRatioAdjustDict::V* dict_result_ptr = NULL;
        if (cache_info.cache_type == 0) {
            if ((dict_result_ptr = BesNotCacheAdcpmRatioAdjustDict::seek(app_sid, tu)) != NULL) {
                adjust_ad_cpm_ratio = dict_result_ptr->ad_cpm_ratio();
                CDEBUG_LOG("hit not_cache_adcpm_ratio_adjust dict app_sid[%s] tu[%s] adjust_ratio[%.2f]", 
                        app_sid, tu, adjust_ad_cpm_ratio);
                for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
                    advt_data_t* adv = *iter;
                    if (adv == NULL) {
                        CWARNING_LOG("adv pointer is null");
                        continue;
                    }

                    CDEBUG_LOG("before adjust adv[%llu] ad_cpm_ratio[%.2f]", adv->idea_id, adv->ad_cpm_ratio());
                    adv->ad_cpm_ratio *= adjust_ad_cpm_ratio;
                    CDEBUG_LOG("after adjust adv[%llu] ad_cpm_ratio[%.2f]", adv->idea_id, adv->ad_cpm_ratio());
                }
            }
        } else {
            CDEBUG_LOG("not cache flow, skip adjust ad_cpm_ratio");
        }
    }

    if (g_switches_on(enable_adjust_adv_adcpm_ratio)) {
        for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
            advt_data_t* adv = *iter;
            if (adv == NULL) {
                CWARNING_LOG("adv pointer is null");
                continue;
            }

            if (g_switches_on(skip_trade_adcpm_support) && 
                ((adv->retreat_trade_adcpm_support & TU_PRICE_SUPPORT_STRA) > 0)) {
                CDEBUG_LOG("adv[%llu] tu_price_support stra retreat_trade_adcpm_support[%d], "
                    "skip adcpm support", adv->user_id, adv->retreat_trade_adcpm_support);
                continue;
            }

            uint32_t userid = adv->user_id;
            uint32_t ad_lib_src = adv->ad_lib_src;
            float adjust_adcpm_ratio = 1.0f;

            std::tuple<uint32_t, uint64_t, const char*, uint32_t> keys[] = 
            {
                {cmatch, userid, tu, ad_lib_src},
                {cmatch, userid, app_sid, ad_lib_src},
                {cmatch, userid, tu, FTYPE_FOR_ALL},
                {cmatch, userid, app_sid, FTYPE_FOR_ALL},
                {cmatch, userid, "*", ad_lib_src},
                {cmatch, ALL_KEY_AD, tu, ad_lib_src},
                {cmatch, ALL_KEY_AD, app_sid, ad_lib_src},
                {cmatch, userid, "*", FTYPE_FOR_ALL},
                {cmatch, ALL_KEY_AD, tu, FTYPE_FOR_ALL},
                {cmatch, ALL_KEY_AD, app_sid, FTYPE_FOR_ALL},
                {cmatch, ALL_KEY_AD, "*", ad_lib_src},
            };

            if (BesAdjustAdcpmRatioDict::seek_any(keys, [&](const auto* item) {
                    adjust_adcpm_ratio = item->adjust_adcpm_ratio();
                    return true;
                })
            ) {
                CDEBUG_LOG("cmatch[%u] appsid[%s] tu[%s] userid[%lu] hit BES_ADJUST_ADCPM_RATIO_DICT, "
                        "adjust_adcpm_ratio[%.2f]", cmatch, app_sid, tu, userid, adjust_adcpm_ratio);
            } else {
                CDEBUG_LOG("cmatch[%u] appsid[%s] tu[%s] userid[%lu] not hit BES_ADJUST_ADCPM_RATIO_DICT", 
                        cmatch, app_sid, tu, userid);
            }

            CDEBUG_LOG("adv[%llu] before adjust ad_cpm_ratio[%.2f]", adv->idea_id, adv->ad_cpm_ratio());
            adv->ad_cpm_ratio *= adjust_adcpm_ratio;
            CDEBUG_LOG("adv[%llu] after adjust ad_cpm_ratio[%.2f]", adv->idea_id, adv->ad_cpm_ratio());
        }
    }

    if (g_switches_on(bes_adx_strategy_control_v3)) {
        for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
            advt_data_t* adv = *iter;
            CHECK_STAT(adv != NULL, -1, "adv is null");
            if (adv->bid_type != OCPC_BID_TYPE) {
                CDEBUG_LOG("Not ocpc_adv, not adjust adv_adcpm.");
                continue;
            }

            uint64_t user_id = (uint64_t)adv->user_id;
            int64_t mining_type = (int64_t)adv->mining_type;
            time_t t;
            if (FLAGS_bda_test) {
                t = FREQ_NOW_BDA;
            } else {
                t = time(NULL);
            }
            struct tm _tm;
            struct tm *time_info = localtime_r(&t, &_tm);
            uint32_t event_hour = (uint32_t)(time_info->tm_hour);
            uint32_t is_adx_dict = 0;

            std::tuple<const char*, const char*, uint64_t, uint32_t, int64_t> keys[] =
            {
                {app_sid, tu, user_id, event_hour, mining_type},
                {app_sid, tu, user_id, event_hour, -1},
                {app_sid, tu, user_id, 25, mining_type},
                {app_sid, tu, user_id, 25, -1},
                {app_sid, tu, 0, 25, -1},
            };

            if (BesAdxAdcpmStrategyDict::seek_any(keys, [&](const auto* item) {
                        td._is_adcpm_strategy_tu = true;
                        td.bes_adcpm_flow_type = item->flow_type();
                        td.bes_adcpm_min_ratio = item->min_ratio();
                        td.bes_adcpm_max_ratio = item->max_ratio();
                        adv->bes_adx_target_ratio = item->target_ratio();

                        adx_adcpm_bucket_info_t new_bucket;
                        for (int i = 0; i < item->bes_adx_adcpm_bucket_size(); ++i) {
                            const auto bes_adx_adcpm_bucket = item->bes_adx_adcpm_bucket(i);
                            new_bucket.left_adcpm = bes_adx_adcpm_bucket.left_adcpm();
                            new_bucket.right_adcpm = bes_adx_adcpm_bucket.right_adcpm();
                            new_bucket.sprice_buc = bes_adx_adcpm_bucket.sprice_buc();
                            new_bucket.ctr_buc = bes_adx_adcpm_bucket.ctr_buc();
                            new_bucket.cvr_buc = bes_adx_adcpm_bucket.cvr_buc();
                            new_bucket.win_ratio_buc = bes_adx_adcpm_bucket.win_ratio_buc();
                            adv->adx_adcpm_bucket_list.emplace_back(new_bucket);
                        }
                        return true;
                        })
               ) {
                is_adx_dict = 1;
                CDEBUG_LOG("hit bes_adx_adcpm_strategy_dict: app_sid[%s], tu[%s], user_id[%lu], event_hour[%u], "
                        "mining_type[%u], _adx_adcpm_bucket_list_size[%u]", app_sid, tu, user_id, event_hour, mining_type,
                        adv->adx_adcpm_bucket_list.size());
            }
            adv->adx_adcpm_info.appendf("%u_%s_%s_%lu_%u_%u", is_adx_dict, app_sid, tu, user_id, event_hour, mining_type);
        }
    } else {
        const feed::feedas::new_dict::z::BesAdcpmStrategyDict::V* result_ptr = NULL;
        if ((result_ptr = BesAdcpmStrategyDict::seek(app_sid, tu)) != NULL) {
            td._is_adcpm_strategy_tu = true;
            td.bes_adcpm_flow_type = result_ptr->flow_type();
            td.bes_adcpm_target_ratio = result_ptr->target_ratio();
            td.bes_adcpm_min_ratio = result_ptr->min_ratio();
            td.bes_adcpm_max_ratio = result_ptr->max_ratio();

            adcpm_bucket_info_t new_bucket;
            for (int i = 0; i < result_ptr->bes_adcpm_bucket_size(); ++i) {
                const auto bes_adcpm_bucket = result_ptr->bes_adcpm_bucket(i);
                new_bucket.adcpm_min = bes_adcpm_bucket.min_adcpm();
                new_bucket.adcpm_max = bes_adcpm_bucket.max_adcpm();
                new_bucket.sprice = bes_adcpm_bucket.sprice();
                new_bucket.win_ratio = bes_adcpm_bucket.win_ratio();
                td._adcpm_bucket_list.emplace_back(new_bucket);
            }

            CDEBUG_LOG("hit bes_adcpm_strategy_dict app_sid[%s] tu[%s] _is_adcpm_strategy_tu[%d] adcpm_flow_type[%u] "
                "target_ratio[%.2f] min_ratio[%.2f] max_ratio[%.2f] _adcpm_bucket_list_size[%u]", app_sid, tu, 
                td._is_adcpm_strategy_tu, td.bes_adcpm_flow_type, td.bes_adcpm_target_ratio, td.bes_adcpm_min_ratio, 
                td.bes_adcpm_max_ratio, td._adcpm_bucket_list.size());
        }
    }

    return 0;
}

char TU_USERID_ROIQ_BUCKET_DICT[] = "tu_userid_roiq_bucket_dict";
char BES_MINING_TYPE_BRANCH_DICT[] = "bes_mining_type_branch_dict";
char BES_COMPET_PRICE_DICT[] = "bes_compet_price_dict";
int set_tu_userid_q_bucket (
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {

    CHECK_STAT((q_ctx != NULL && advlist != NULL && params != NULL), 
            -1, "q_ctx or advlist or params is null");

    if (advlist->empty()) {
        CDEBUG_LOG("advlist is empty");
        return 0;
    }
    ThreadData& td = TD(q_ctx);
    const char* app_sid = td.aspreq_data.chargelog[0].app_sid;
    const char* tu = td.aspreq_data.chargelog[0].tu;
    uint32_t cmatch = td.aspreq_data.cmatch[0];
    CDEBUG_LOG("flow result cmatch[%lu] app_sid[%s] tu[%s]", cmatch, app_sid, tu);

    // shuaci branch
    if (g_switches_on(bes_compet_boost_shuaci_transfer)) {
        bes_compet_boost_shuaci_func(q_ctx, params);
    }

    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {

        advt_data_t* adv = *iter;
        if (adv == NULL) {
            CWARNING_LOG("adv pointer is null");
            continue;
        }

        std::tuple<uint32_t, const char*, uint64_t> keys[] =
            {
                {cmatch, tu, adv->user_id},
                {cmatch, app_sid, adv->user_id},
            };
            
        // roiq bucket
        if (TuUseridRoiqBucketDict::seek_any(keys, [&](const auto* item) {
            for (int i = 0; i< item->tu_userid_roiq_bucket_size(); ++i) {
                uint64_t roiq_thr = item->tu_userid_roiq_bucket(i).roiq_thr();
                uint32_t roiq_bucket = item->tu_userid_roiq_bucket(i).roiq_bucket();
                if ((roiq_bucket > 0) && (adv->roiq <= roiq_thr)) {
                    adv->roiq_bucket = roiq_bucket;
                    break;
                }
            }
            return true;
            })
       ){
            CDEBUG_LOG("adv[%llu] roiq[%lu], roiq_bucket[%lu]",
                    adv->user_id, adv->roiq, adv->roiq_bucket);
        }
        
        // mining type branch
        if(g_switches_on(enable_mining_type_branch)){
            const feed::feedas::new_dict::z::BesMiningTypeBranchDict::V* bes_mining_type_ptr = NULL;
            if ((bes_mining_type_ptr = BesMiningTypeBranchDict::seek(adv->mining_type)) != NULL) {
                adv->trigger_level = bes_mining_type_ptr->trigger_level();
            }
            CDEBUG_LOG("adv[%llu] mining_type[%lu], trigger_level[%lu]",
                        adv->user_id, adv->mining_type, adv->trigger_level);
        }
    }
    return 0;
}

int set_haokan_long_play_floor_control(
        QueryContext* q_ctx,
        uint64_t,
        const PluginParams* params,
        adv_list_t* advlist,
        void*,
        int) {
    CHECK_STAT((advlist != NULL && params != NULL), -1, "advlist or params is null");
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    const std::string& long_play_ctrl_placeids = PD()->global_params_conf->haokan_long_play_floor_ctrl_placeids();
    if (is_string_in_config(long_play_ctrl_placeids, aspreq_data.place_id)) {
        CDEBUG_LOG("placeid[%s] in haokan_long_play_floor_ctrl_placeids[%s]",
                         aspreq_data.place_id, long_play_ctrl_placeids.c_str());
        if (is_intvalue_in_config(params->long_play_haokan_unprotected_user_types(), td.haokan_protected_user_type)) {
            td.long_play_insert_time = params->long_play_insert_time();
            td.long_play_request_time = params->long_play_request_time();
            td.long_play_refresh_first_floor = params->long_play_refresh_first_floor();
            CDEBUG_LOG("haokan_protected_user_type[%u] in long_play_haokan_unprotected_user_types[%s]",
                             td.haokan_protected_user_type, params->long_play_haokan_unprotected_user_types().c_str());
        }
    }
    CDEBUG_LOG(
            "set_haokan_long_play_floor_control, insert_time[%d] request_time[%d] refresh_first_floor[%u]",
            td.long_play_insert_time, td.long_play_request_time, td.long_play_refresh_first_floor);
    return 0;
}

char BES_SUPPORT_TU_BLACKLIST[] = "bes_support_tu_blacklist";

int live_ctrq_with_assistq(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((q_ctx != NULL && PD() != NULL), -1, "q_ctx or PD is null");
    CHECK_STAT((advlist != NULL && params != NULL),
            -1, "advlist or params is null");
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    CHECK_STAT(aspreq_data.src_num >= 1, -1, "src_num is invalid");
    const uint32_t assistq_num = PD()->global_params_conf->assistq_num();
    const std::string& live_ctrq_with_assistq_transtype = PD()->global_params_conf->live_ctrq_with_assistq_transtype_list();
    float live_ctrq_w_max_upper_bound = params->live_ctrq_w_max_upper_bound();
    float live_ctrq_w_max_lower_bound = params->live_ctrq_w_max_lower_bound();
    float live_ctrq_w_min_upper_bound = params->live_ctrq_w_min_upper_bound();
    float live_ctrq_w_min_lower_bound = params->live_ctrq_w_min_lower_bound();
    float assistq_diff_upper_bound = params->assistq_diff_upper_bound();
    float assistq_diff_lower_bound = params->assistq_diff_lower_bound();

    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
        advt_data_t* adv = *iter;
        CHECK_STAT((adv != NULL), -1, "adv is null");
        if (!is_src_in_config(live_ctrq_with_assistq_transtype, adv->trans_type)) {
            CDEBUG_LOG("adv[%lu] not hit live_ctrq_with_assistq trans_type[%u]", adv->unit_id, adv->trans_type);
            continue;
        }
        uint32_t live_ctrq_threshold = 0;
        float live_ctrq_w_max = 1.0;
        float live_ctrq_w_min = 1.0;
        float live_assistq_ctrq_w= 1.0;
        for (uint32_t assistq_type = 0; assistq_type < ASSISTQ_VALUE_SIZE &&
                assistq_type < assistq_num; ++assistq_type) {
            assist_q_value_t &assistq_value = adv->assistq_value[assistq_type];

            if (assistq_value.valid == false || assistq_value.qvalue <= 0 || 
                    assistq_value.params.his_val <= 0 || 
                    !(assistq_value.strategy_type & LIVE_CTRQ_BY_ASSISTQ)) {
                CDEBUG_LOG("adv[%lu] invalid assistq_type[%u]", adv->unit_id, assistq_type);
                continue;
            }

            live_ctrq_threshold = assistq_value.params.bid_ratio_ctrq_threshold;
            live_ctrq_w_max = assistq_value.params.bid_ratio_max;
            live_ctrq_w_min = assistq_value.params.bid_ratio_min;
            live_ctrq_w_max = max(min(live_ctrq_w_max, live_ctrq_w_max_upper_bound), live_ctrq_w_max_lower_bound);
            live_ctrq_w_min = max(min(live_ctrq_w_min, live_ctrq_w_min_upper_bound), live_ctrq_w_min_lower_bound);

            if (live_ctrq_threshold <= 0 || adv->ctrq >= live_ctrq_threshold) {
                CDEBUG_LOG("adv[%lu] ctrq is not arrive threshold", adv->unit_id);
                continue;
            }

            float diff = 1.0 * assistq_value.qvalue / assistq_value.params.his_val - 1.0f;
            diff = max(min(diff, assistq_diff_upper_bound), assistq_diff_lower_bound);
            float k = 1.0;
            const auto &assistq_bucket_vec = assistq_value.params.bucket_item;
            for (int i = assistq_bucket_vec.size() - 1; i >= 0; --i) {
                if (assistq_bucket_vec[i].first <= assistq_value.qvalue) {
                    k = assistq_bucket_vec[i].second;
                    break;
                }
            }
            live_assistq_ctrq_w *= diff * (diff > 0.0f ? assistq_value.params.right_slope : assistq_value.params.left_slope) + 1.0f;
            live_assistq_ctrq_w *= k;
            assistq_value.params.k = k;
        }
        live_assistq_ctrq_w = max(min(live_assistq_ctrq_w, live_ctrq_w_max), live_ctrq_w_min);

        CDEBUG_LOG("live_ctrq_with_assistq adv[%lu] ori ctrq[%u]", adv->unit_id, adv->ctrq);
        if (live_ctrq_threshold > 0 && adv->ctrq < live_ctrq_threshold) {
            adv->ctrq = min(static_cast<uint32_t>(adv->ctrq * live_assistq_ctrq_w), Q_FACTOR);
            CDEBUG_LOG("after live_ctrq_with_assistq: adv[%lu], ctrq[%u], live_assistq_ctrq_w[%.2f]", adv->unit_id, adv->ctrq, live_assistq_ctrq_w);
        }
    }
    return 0;
}

bool check_is_hit_comp_dict(
        advt_data_t* adv_data, 
        int deviceid_pv, uint64_t pv_limit, 
        uint64_t deeproiq_thr, uint64_t roiq_thr, 
        uint32_t obid_thr) {
    if (adv_data == NULL) {
        CDEBUG_LOG("adv is null!");
        return false;
    }

    bool is_hit_comp_dict = false;

    if ((deviceid_pv > pv_limit) || (deviceid_pv == -1) || (adv_data->ocpc_bid < obid_thr) 
        || (g_switches_on(enable_unified_division) && (deviceid_pv == -2))) {
        CDEBUG_LOG("deviceid_pv[%d] is higher than pv_limit[%lu] or "
            "ocpc_bid[%lu] is lower than obid_thr[%lu]", 
            deviceid_pv, pv_limit, adv_data->ocpc_bid, obid_thr);
        return false;
    }
    
    if (g_switches_on(bes_mt_comp_deep_retreat) && adv_data->is_ocpc_deep
            && adv_data->bes_mt_comp_retreat_roiq_thr > 0 
            && adv_data->bes_mt_comp_retreat_deepq_thr > 0) {
        if (adv_data->deeproiq < adv_data->bes_mt_comp_retreat_deepq_thr
                && adv_data->roiq > adv_data->bes_mt_comp_retreat_roiq_thr) {
            CDEBUG_LOG("adv[%u] deep_trans_type[%u] roiq[%u] deepq[%u] retreat "
                    "for roiq_thr[%u] and deepq_thr[%u]",
                    adv_data->user_id, adv_data->deep_trans_type, adv_data->roiq,
                    adv_data->deeproiq, adv_data->bes_mt_comp_retreat_roiq_thr,
                    adv_data->bes_mt_comp_retreat_deepq_thr);
            return false;
        }
    }

    // 1. for ocpc_deep ads, deeproiq_thr first, then roiq_thr (upper or equal)
    // 2. for not ocpc_deep ads, only compare roiq_thr
    if (adv_data->ocpc_level == OCPC_SECOND_LEVEL && adv_data->bid_type == OCPC_BID_TYPE
            && adv_data->is_ocpc_deep == true && adv_data->deeproiq >= deeproiq_thr) {
        is_hit_comp_dict = true;
        CDEBUG_LOG("adv[%llu] ocpc_deep deep_roiq[%llu] is upper then deeproiq_thr[%llu]", 
                adv_data->user_id, adv_data->deeproiq, deeproiq_thr);
        return is_hit_comp_dict;
    } 
    
    if (g_switches_on(enable_unified_division)) {
        if (adv_data->roiq_bucket >= roiq_thr) {
            is_hit_comp_dict = true;
            CDEBUG_LOG("adv[%llu] roiq bucket judge, roiq_bucket[%llu] is upper "
                "then roiq_thr[%llu]", adv_data->user_id, adv_data->roiq_bucket, roiq_thr);
            return is_hit_comp_dict;
        }
    } else {
        if (adv_data->roiq >= roiq_thr) {
            is_hit_comp_dict = true;
            CDEBUG_LOG("adv[%llu] roiq judge, roiq[%llu] is upper then roiq_thr[%llu]", 
                adv_data->user_id, adv_data->roiq, roiq_thr);
            return is_hit_comp_dict;
        }
    }

    return is_hit_comp_dict;
}

bool check_is_hit_revert_comp_dict(
        advt_data_t* adv_data, 
        int deviceid_pv, uint64_t pv_limit, 
        uint64_t deeproiq_thr, uint64_t roiq_thr, 
        uint32_t obid_thr) {
    if (adv_data == NULL) {
        CDEBUG_LOG("adv is null!");
        return false;
    }

    bool is_hit_revert_comp_dict = false;

    if ((deviceid_pv <= pv_limit) || (deviceid_pv == -1) || (adv_data->ocpc_bid < obid_thr) 
        || (g_switches_on(enable_unified_division) && (deviceid_pv == -2))) {
        CDEBUG_LOG("deviceid_pv[%d] is lower than pv_limit[%lu] or "
            "ocpc_bid[%lu] is lower than obid_thr[%lu]", 
            deviceid_pv, pv_limit, adv_data->ocpc_bid, obid_thr);
        return false;
    }
    
    if (g_switches_on(bes_mt_comp_deep_retreat) && adv_data->is_ocpc_deep
            && adv_data->bes_mt_comp_retreat_roiq_thr > 0 
            && adv_data->bes_mt_comp_retreat_deepq_thr > 0) {
        if (adv_data->deeproiq < adv_data->bes_mt_comp_retreat_deepq_thr
                && adv_data->roiq > adv_data->bes_mt_comp_retreat_roiq_thr) {
            CDEBUG_LOG("adv[%u] deep_trans_type[%u] roiq[%u] deepq[%u] retreat "
                    "for roiq_thr[%u] and deepq_thr[%u]",
                    adv_data->user_id, adv_data->deep_trans_type, adv_data->roiq,
                    adv_data->deeproiq, adv_data->bes_mt_comp_retreat_roiq_thr,
                    adv_data->bes_mt_comp_retreat_deepq_thr);
            return false;
        }
    }

    // 1. for ocpc_deep ads, deeproiq_thr first, then lower than roiq_thr
    // 2. for not ocpc_deep ads, only compare roiq_thr
    if (adv_data->ocpc_level == OCPC_SECOND_LEVEL && adv_data->bid_type == OCPC_BID_TYPE
            && adv_data->is_ocpc_deep == true && adv_data->deeproiq < deeproiq_thr) {
        is_hit_revert_comp_dict = true;
        CDEBUG_LOG("adv[%llu] ocpc_deep deep_roiq[%llu] is lower then deeproiq_thr[%llu]", 
                adv_data->user_id, adv_data->deeproiq, deeproiq_thr);
        return is_hit_revert_comp_dict;
    } 
    
    if (g_switches_on(enable_unified_division)) {
        if (adv_data->roiq_bucket < roiq_thr) {
            is_hit_revert_comp_dict = true;
            CDEBUG_LOG("adv[%llu] roiq bucket judge, roiq_bucket[%llu] is lower "
                "then roiq_thr[%llu]", adv_data->user_id, adv_data->roiq_bucket, roiq_thr);
            return is_hit_revert_comp_dict;
        }
    } else {
        if (adv_data->roiq < roiq_thr) {
            is_hit_revert_comp_dict = true;
            CDEBUG_LOG("adv[%llu] roiq judge, roiq[%llu] is lower then roiq_thr[%llu]", 
                adv_data->user_id, adv_data->roiq, roiq_thr);
            return is_hit_revert_comp_dict;
        }
    }

    return is_hit_revert_comp_dict;
}

char MT_COMP_TU_LEVEL_QCALI_DICT[] = "mt_comp_tu_level_qcali_dict";
int adj_search_for_mt_comp(const uint32 comp_level, const std::string& tu, float* x) {
    CDEBUG_LOG("run adj_search_for_mt_comp");
    const feed::feedas::new_dict::z::MtCompTuLevelQcaliDIct::V* dict_obj_ptr = NULL;
    if ((dict_obj_ptr = MtCompTuLevelQcaliDIct::seek(tu.c_str(), comp_level)) == NULL) {
        CDEBUG_LOG("Dict MtCompTuLevelQcaliDIct cannot find "
            "comp_level[%u], tu[%s], x[%f]",
            comp_level, tu.c_str(), *x);
        return 1;
    }
    uint32_t bin_num = dict_obj_ptr->bucket_item_size();
    
    for (uint32_t i = 0; i < bin_num; ++i) {
        const auto& bucket = dict_obj_ptr->bucket_item(i);
        if (*x < bucket.left()) {
            CDEBUG_LOG("Dict MtCompTuLevelQcaliDIct "
                "comp_level[%u], tu[%s], bin_idx[%u], x[%f],"
                " x less than inner lowest bound:%f",
                comp_level, tu.c_str(), i, *x, bucket.left());
            return -1;
        }
        if (*x < bucket.right()) {
            float cali_x = bucket.a() * (*x) + bucket.b();
            CDEBUG_LOG("Dict MtCompTuLevelQcaliDIct "
                "comp_level[%u], tu[%s], bin_idx[%u], x[%f],"
                " x range found, a[%f], b[%f], cali_x[%f]",
                comp_level, tu.c_str(), i, *x, 
                bucket.a(), bucket.b(), cali_x);
            *x = cali_x;
            return 0;
        }
    }
    CDEBUG_LOG("Dict MtCompTuLevelQcaliDIct "
                     "comp_level[%u], tu[%s], x[%f]"
                     " not in range bound",
                     comp_level, tu.c_str(), *x);
    return -1;
}


#define HIT_MT_LEVEL(level_name, level) \
    do { \
        if (!hit_dict) { \
            std::tuple<uint32_t, const char*, uint32_t> keys##level_name[] = \
                { \
                    {MT_COMP_UID_MING_TU_DIM, userid_miningtype_tu_str.c_str(), level}, \
                    {MT_COMP_UID_TU_DIM, userid_tu_str.c_str(), level}, \
                    {MT_COMP_UID_MING_DIM, userid_miningtype_str.c_str(), level}, \
                    {MT_COMP_UID_DIM, user_id.c_str(), level}, \
                }; \
    \
            if (MtCompLevelNewDict::seek_any(keys##level_name, [&](const auto* item) { \
                    deeproiq_thr = item->deeproiq_thr(); \
                    roiq_thr = item->roiq_thr(); \
                    pv_limit = item->pv_limit(); \
                    obid_thr = item->obid_thr(); \
                    mt_comp_adcpm_ratio = item->ad_cpm_ratio(); \
                    mt_comp_price_ratio = item->adv_price_ratio(); \
                    return true; \
                })) { \
                CDEBUG_LOG("hit "#level_name"_level: adv[%llu], minging_type[%lu], tu[%s] " \
                        "get deeproiq_thr[%llu] roiq_thr[%llu], pv_limit[%llu], " \
                        "obid_thr[%u], adcpm_ratio[%.2f], price_ratio[%.2f]",   \
                        adv->user_id, adv->mining_type, tu, deeproiq_thr, roiq_thr, pv_limit, \
                        obid_thr, mt_comp_adcpm_ratio, mt_comp_price_ratio); \
                if (check_is_hit_comp_dict(adv, deviceid_pv, pv_limit, deeproiq_thr, roiq_thr, obid_thr)) {  \
                    if (g_switches_on(only_for_explore)) { \
                        mt_comp_adcpm_ratio = 1.0f; \
                        mt_comp_price_ratio = 1.0f; \
                    } \
                    adv->ad_cpm_ratio *= mt_comp_adcpm_ratio; \
                    adv->adv_price_ratio *= mt_comp_price_ratio; \
                    adv->mt_comp_level = level; \
                    if (g_switches_on(enable_boost_type_bit)) { \
                        CDEBUG_LOG("mt_comp_"#level_name" was bes_support_type_new[%u] bes_boost_type[%u] before update", adv->bes_support_type_new, adv->bes_boost_info.bes_boost_type); \
                        adv->bes_support_type_new = adv->bes_support_type_new | BES_BOOST_TYPE_BIT(BES_BOOST_MT_COMP_BIT); \
                        adv->bes_boost_info.bes_boost_type = adv->bes_boost_info.bes_boost_type | BES_BOOST_TYPE_BIT(BES_BOOST_MT_COMP_BIT); \
                        CDEBUG_LOG("mt_comp_"#level_name" was bes_support_type_new[%u] bes_boost_type[%u] after update", adv->bes_support_type_new, adv->bes_boost_info.bes_boost_type); \
                    } \
                    if (g_switches_on(enable_unified_division)) { \
                        adv->mt_comp_ad_cpm_ratio = mt_comp_adcpm_ratio; \
                        adv->mt_comp_price_ratio = mt_comp_price_ratio; \
                        CDEBUG_LOG("unified_division framework set mt_comp_ad_cpm_ratio[%.2f] " \
                                "mt_comp_price_ratio[%.2f]", adv->mt_comp_ad_cpm_ratio, adv->mt_comp_price_ratio); \
                    } \
                    hit_dict = true; \
                    CDEBUG_LOG("level_new_dict "#level_name"->adv[%llu] deeproiq[%llu] roiq[%llu] ocpc_bid[%u] " \
                            "after adjust mt_comp_level[%u] adcpm_ratio[%.2f] price_ratio[%.2f]",  \
                            adv->user_id, adv->deeproiq, adv->roiq, adv->ocpc_bid, adv->mt_comp_level, \ 
                            adv->ad_cpm_ratio(), adv->adv_price_ratio); \
                } else { \
                    hit_dict = false; \
                    CDEBUG_LOG("adv[%llu] not hit "#level_name"_level", adv->user_id); \
                } \
            } \
        } \
    } while(0)

#define HIT_REVERT_LEVEL(level_name, level) \
    do { \
        if (!hit_dict) { \
            std::tuple<uint32_t, const char*, uint32_t> keys##level_name[] = \
                { \
                    {MT_COMP_UID_MING_TU_DIM, userid_miningtype_tu_str.c_str(), level}, \
                    {MT_COMP_UID_TU_DIM, userid_tu_str.c_str(), level}, \
                    {MT_COMP_UID_MING_DIM, userid_miningtype_str.c_str(), level}, \
                    {MT_COMP_UID_DIM, user_id.c_str(), level}, \
                }; \
    \
            if (MtCompLevelNewDict::seek_any(keys##level_name, [&](const auto* item) { \
                    deeproiq_thr = item->deeproiq_thr(); \
                    roiq_thr = item->roiq_thr(); \
                    pv_limit = item->pv_limit(); \
                    obid_thr = item->obid_thr(); \
                    mt_comp_adcpm_ratio = item->ad_cpm_ratio(); \
                    mt_comp_price_ratio = item->adv_price_ratio(); \
                    return true; \
                })) { \
                CDEBUG_LOG("hit "#level_name"_level: adv[%llu], minging_type[%lu], tu[%s] " \
                        "get deeproiq_thr[%llu] roiq_thr[%llu], pv_limit[%llu], " \
                        "obid_thr[%u], adcpm_ratio[%.2f], price_ratio[%.2f]",   \
                        adv->user_id, adv->mining_type, tu, deeproiq_thr, roiq_thr, pv_limit, \
                        obid_thr, mt_comp_adcpm_ratio, mt_comp_price_ratio); \
                if (check_is_hit_revert_comp_dict(adv, deviceid_pv, pv_limit, deeproiq_thr, roiq_thr, obid_thr)) {  \
                    if (g_switches_on(only_for_explore)) { \
                        mt_comp_adcpm_ratio = 1.0f; \
                        mt_comp_price_ratio = 1.0f; \
                    } \
                    adv->ad_cpm_ratio *= mt_comp_adcpm_ratio; \
                    adv->adv_price_ratio *= mt_comp_price_ratio; \
                    adv->mt_comp_level = level; \
                    if (g_switches_on(enable_boost_type_bit)) { \
                        CDEBUG_LOG("revert_mt_comp was bes_support_type_new[%u] bes_boost_type[%u] before update", adv->bes_support_type_new, adv->bes_boost_info.bes_boost_type); \
                        adv->bes_support_type_new = adv->bes_support_type_new | BES_BOOST_TYPE_BIT(BES_BOOST_MT_COMP_BIT); \
                        adv->bes_boost_info.bes_boost_type = adv->bes_boost_info.bes_boost_type | BES_BOOST_TYPE_BIT(BES_BOOST_MT_COMP_BIT); \
                        CDEBUG_LOG("revert_mt_comp was bes_support_type_new[%u] bes_boost_type[%u] after update", adv->bes_support_type_new, adv->bes_boost_info.bes_boost_type); \
                    } \
                    if (g_switches_on(enable_unified_division)) { \
                        adv->mt_comp_ad_cpm_ratio = mt_comp_adcpm_ratio; \
                        adv->mt_comp_price_ratio = mt_comp_price_ratio; \
                        CDEBUG_LOG("unified_division framework set mt_comp_ad_cpm_ratio[%.2f] " \
                                "mt_comp_price_ratio[%.2f]", adv->mt_comp_ad_cpm_ratio, adv->mt_comp_price_ratio); \
                    } \
                    hit_dict = true; \
                    CDEBUG_LOG("level_new_dict "#level_name"->adv[%llu] deeproiq[%llu] roiq[%llu] ocpc_bid[%u] " \
                            "after adjust mt_comp_level[%u] adcpm_ratio[%.2f] price_ratio[%.2f]",  \
                            adv->user_id, adv->deeproiq, adv->roiq, adv->ocpc_bid, adv->mt_comp_level, \ 
                            adv->ad_cpm_ratio(), adv->adv_price_ratio); \
                } else { \
                    hit_dict = false; \
                    CDEBUG_LOG("adv[%llu] not hit "#level_name"_level", adv->user_id); \
                } \
            } \
        } \
    } while(0)


char MT_COMP_BLACKLIST_DICT[] = "mt_comp_blacklist_dict";
char MT_COMP_BLACKLIST_NEW_DICT[] = "mt_comp_blacklist_new_dict";
char MT_COMP_WHITELIST_DICT[] = "mt_comp_whitelist_dict";
char MT_COMP_LEVEL_NEW_DICT[] = "mt_comp_level_new_dict";
char BES_OCPC_TO_OCPM_MT_COMP[] = "bes_ocpc_to_ocpm_mt_comp";
char BES_MT_COMP_DEEP_RETREAT_DICT[] = "bes_mt_comp_deep_retreat_dict";
char TRADE_TAG_MT_COMP_LEVEL[] = "trade_tag_mt_comp_level";
int mt_comp_set_status(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {

    CHECK_STAT((q_ctx != NULL && advlist != NULL && params != NULL), 
            -1, "q_ctx or advlist or params is null");

    if (advlist->empty()) {
        CDEBUG_LOG("advlist is empty");
        return 0;
    }
    ThreadData& td = TD(q_ctx);
    uint32_t src_id = TD(q_ctx).aspreq_data.src_id[0];
    char* app_sid = TD(q_ctx).aspreq_data.chargelog[0].app_sid;
    char* tu = TD(q_ctx).aspreq_data.chargelog[0].tu;
    int64_t p_id = (int64_t)TD(q_ctx).aspreq_data.region_idx[0];
    int64_t c_id = (int64_t)TD(q_ctx).aspreq_data.region_idx[1];
    int deviceid_pv = td.bes_deviceid_pv;
    if (g_switches_on(enable_unified_division)) {
        deviceid_pv = td.bes_shuaci_level;  
    }
    uint32_t cmatch = td.aspreq_data.cmatch[0];
    uint32_t mt_comp_level = MT_COMP_LEVEL_DEFAULT;

    const uint32_t rand_skip_num = FLAGS_bda_test ? 0 : std::rand() % 100;

    if (!g_switches_on(enable_bes_ctrq_comp_level_aware)){
        std::tuple<char*, char*, int64_t, int64_t> keys[] = 
            {
                {app_sid, tu, p_id, c_id},
                {app_sid, "*", p_id, c_id},
                {app_sid, tu, p_id, -1},
                {app_sid, "*", p_id, -1},
                {app_sid, tu, -1, -1},
                {app_sid, "*", -1, -1},
            };
        if (MtCompWhitelistDict::seek_any(keys, [&](const auto* item) {
                    td._pv_mt_comp_whitelist = true;
                    return true;
                })
            ) {
                CDEBUG_LOG("appsid[%s] tu[%s] p_id[%lu] c_id[%lu] hit dict, pv_mt_comp_whitelist[%d]", 
                    app_sid, tu, p_id, c_id, td._pv_mt_comp_whitelist);
        } else {
            CDEBUG_LOG("appsid[%s] tu[%s] p_id[%lu] c_id[%lu] not hit dict", 
                app_sid, tu, p_id, c_id);
        }

        if (!td._pv_mt_comp_whitelist) {
            CDEBUG_LOG("flow is not mt_comp_whitelist, judge mt_comp_blacklist");
            if (g_switches_on(enable_mt_comp_blacklist_new)) {
                std::tuple<uint32_t, char*, char*, int64_t, int64_t> new_keys[] = 
                {
                    {cmatch, app_sid, tu, p_id, c_id},
                    {cmatch, app_sid, "*", p_id, c_id},
                    {cmatch, app_sid, tu, p_id, -1},
                    {cmatch, app_sid, "*", p_id, -1},
                    {cmatch, app_sid, tu, -1, -1},
                    {cmatch, app_sid, "*", -1, -1},
                    {cmatch, "*", "*", -1, -1},
                };
                if (MtCompBlacklistNewDict::seek_any(new_keys, [&](const auto* item) {
                            td._pv_mt_comp_blacklist = true;
                            return true;
                        })
                    ) {
                        CDEBUG_LOG("appsid[%s] tu[%s] p_id[%lu] c_id[%lu] hit dict, pv_mt_comp_blacklist[%d]", 
                            app_sid, tu, p_id, c_id, td._pv_mt_comp_blacklist);
                } else {
                    CDEBUG_LOG("appsid[%s] tu[%s] p_id[%lu] c_id[%lu] not hit dict", 
                        app_sid, tu, p_id, c_id);
                }
            } else {
                if (MtCompBlacklistDict::seek_any(keys, [&](const auto* item) {
                            td._pv_mt_comp_blacklist = true;
                            return true;
                        })
                    ) {
                        CDEBUG_LOG("appsid[%s] tu[%s] p_id[%lu] c_id[%lu] hit dict, pv_mt_comp_blacklist[%d]", 
                            app_sid, tu, p_id, c_id, td._pv_mt_comp_blacklist);
                } else {
                    CDEBUG_LOG("appsid[%s] tu[%s] p_id[%lu] c_id[%lu] not hit dict", 
                        app_sid, tu, p_id, c_id);
                }
            }
        }
    }

    if (FLAGS_bda_test) {
        deviceid_pv = 3;
    }

    if (td._pv_mt_comp_whitelist || !td._pv_mt_comp_blacklist) {
        for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
            uint64_t deeproiq_thr = 0;
            uint64_t roiq_thr = 0;
            uint64_t pv_limit = 0;
            uint32_t ctrq_limit = 0;
            uint32_t obid_thr = 0;
            float mt_comp_adcpm_ratio = 1.0;
            float mt_comp_price_ratio = 1.0;
            bool hit_dict = false;
            
            advt_data_t* adv = *iter;
            if (adv == NULL) {
                CWARNING_LOG("adv pointer is null");
                continue;
            }
            
            if (g_switches_on(bes_mt_comp_deep_retreat) && adv->is_ocpc_deep) {
                // cmatch, app_sid, tu
                std::tuple<uint32, uint32, uint32, const char*> keys[] = {
                    {adv->user_id, adv->deep_trans_type, cmatch, tu},
                    {adv->user_id, adv->deep_trans_type, cmatch, app_sid},
                    {adv->user_id, adv->deep_trans_type, cmatch, "*"},
                    {adv->user_id, adv->deep_trans_type, 0, "*"},
                };
                
                if (BesMtCompDeepRetreatDict::seek_any(keys, [&](const auto* item) {
                            if ((item->roiq_thr() > 0) && (item->deepq_thr() > 0)) {
                                adv->bes_mt_comp_retreat_roiq_thr = item->roiq_thr();
                                adv->bes_mt_comp_retreat_deepq_thr = item->deepq_thr();
                                return true;
                            } else {
                                return false;
                            }})) {
                    CDEBUG_LOG("adv[%u] deep_trans_type[%u] cmatch[%u] appsid[%s] tu[%s] hit "
                            "retreat dict got roiq_thr[%u] deepq_thr[%u]",
                            adv->user_id, adv->deep_trans_type, cmatch, app_sid, tu,
                            adv->bes_mt_comp_retreat_roiq_thr,
                            adv->bes_mt_comp_retreat_deepq_thr);
                } else {
                    CDEBUG_LOG("adv[%u] deep_trans_type[%u] cmatch[%u] appsid[%s] tu[%s] miss "
                            "retreat dict got roiq_thr[%u] deepq_thr[%u]",
                            adv->user_id, adv->deep_trans_type, cmatch, app_sid, tu,
                            adv->bes_mt_comp_retreat_roiq_thr,
                            adv->bes_mt_comp_retreat_deepq_thr);
                }
            }

            if (g_switches_on(mt_comp_eshow_thr_exit)) {
                if (td.eshow_freq_cnt >= td.mt_comp_eshow_thr) {
                    adv->is_eshow_freq_control = adv->is_eshow_freq_control | ESHOW_FREQ_CONTROL_EXIT_BIT(MT_COMP_EXIT_BIT);
                    CDEBUG_LOG("eshow_freq_cnt[%u] is higher than mt_comp_eshow_thr[%u], skip mt_comp_level "
                        "is_eshow_freq_control[%u]", td.eshow_freq_cnt, td.mt_comp_eshow_thr, adv->is_eshow_freq_control);
                    continue;
                }
            }
            if (is_src_in_config(PD()->global_params_conf->trade_tag_mt_comp_srcids(), src_id)) {
                constexpr static uint32_t MAX_LEN = 3;
                hit_dict = trade_tag_seek_dict(td, adv, [&](uint32_t media_tag, uint32_t user_tag) -> bool {
                    auto ptr = TradeTagMtCompLevel::seek(media_tag, user_tag);
                    if (ptr != nullptr) {
                        for (size_t i = 0; i < ptr->meta_size() && i < MAX_LEN; i++) {
                            auto meta = ptr->meta(i);
                            if (adv->roiq >= meta.roiq_thr() && adv->roiq_bucket >= meta.roiq_buk_thr()
                                    && (!adv->is_ocpc_deep || adv->deeproiq >= meta.deeproiq_thr()) 
                                    && td.bes_deviceid_pv <= meta.pv_limit()) {
                                adv->mt_comp_level = meta.mt_comp_level();
                                //端智能策略打点
                                if (g_switches_on(enable_boost_type_bit)) {
                                    CDEBUG_LOG("mt_comp was bes_support_type_new[%u] bes_boost_type[%u] before update", adv->bes_support_type_new, adv->bes_boost_info.bes_boost_type);
                                    adv->bes_support_type_new = adv->bes_support_type_new | BES_BOOST_TYPE_BIT(BES_BOOST_MT_COMP_BIT);
                                    adv->bes_boost_info.bes_boost_type = adv->bes_boost_info.bes_boost_type | BES_BOOST_TYPE_BIT(BES_BOOST_MT_COMP_BIT);
                                    CDEBUG_LOG("mt_comp was bes_support_type_new[%u] bes_boost_type[%u] after update", adv->bes_support_type_new, adv->bes_boost_info.bes_boost_type);
                                }
                                CDEBUG_LOG("adv media_tag[%u] user_tag[%u] roiq[%u] deeproiq[%u] hit mt_comp_level[%u]",
                                            media_tag, user_tag, adv->roiq, adv->deeproiq, adv->mt_comp_level);
                                return true;
                            }
                        }
                        // if hit dict, return true whether meet the condition or not
                        if (g_switches_on(buy_sell_package_fix)) {
                            return true;
                        }
                    }
                    return false;
                });
                CDEBUG_LOG("adv[%u] hit dict[%u]", adv->user_id, hit_dict);
            }
            if (!hit_dict && g_switches_on(bes_mt_comp_level_new)) {
                std::string user_id = std::to_string(adv->user_id);
                std::string mining_type = std::to_string(adv->mining_type);

                if (g_switches_on(buy_sell_package_fix) && adv->trigger_signal_mining_type > 0) {
                    mining_type = std::to_string(adv->trigger_signal_mining_type);
                    CDEBUG_LOG("set adv[%u] mining_type[%u] to mining_type_new[%u]", 
                            adv->user_id, adv->mining_type, adv->trigger_signal_mining_type);
                }

                std::string userid_miningtype_tu_str;
                base::string_printf(&userid_miningtype_tu_str, "%s_%s_%s", user_id.c_str(), mining_type.c_str(), tu);

                std::string userid_tu_str;
                base::string_printf(&userid_tu_str, "%s_%s", user_id.c_str(), tu);
                
                std::string userid_miningtype_str;
                base::string_printf(&userid_miningtype_str, "%s_%s", user_id.c_str(), mining_type.c_str());
                
                if (g_switches_on(mt_comp_update)) {
                    for (uint32_t mt_comp_level: td._valid_mt_comp_list) {
                        HIT_MT_LEVEL(level, mt_comp_level);
                    }
                } else {
                    HIT_MT_LEVEL(high, MT_COMP_LEVEL_HIGH);
                    HIT_MT_LEVEL(mid, MT_COMP_LEVEL_MID);
                    HIT_MT_LEVEL(low, MT_COMP_LEVEL_LOW);

                    if (g_switches_on(add_mt_comp_revert_level)) {
                        HIT_REVERT_LEVEL(revert, MT_COMP_LEVEL_REVERT);
                    }
                }
            }

            // tu ectr control exit low acb ads
            if (g_switches_on(mt_comp_acb_control)) {
                adv->mt_comp_orig_ctrq = adv->orig_ctrq;
                CDEBUG_LOG("mt_comp_ori_ctrq[%llu] recored original ctrq[%llu]", 
                        adv->mt_comp_orig_ctrq, adv->orig_ctrq);
            }            

            // model cali
            if(g_switches_on(enable_bes_ctrq_comp_level_aware) && adv->ctrq_cal_comp_level_weight_map.size() > 0 && adv->orig_ctrq != adv->bsq_value){
                float temp_ori_ctrq = adv->orig_ctrq * 1.0 / Q_FACTOR;
                if(temp_ori_ctrq < 1.0 && temp_ori_ctrq > 0){
                    float temp_ori_digit = log(temp_ori_ctrq /( 1 - temp_ori_ctrq));
                    std::string mt_comp_level_str = std::to_string(adv->mt_comp_level);
                    adv->bes_orig_ctrq = adv->orig_ctrq;
                    if(adv->ctrq_cal_comp_level_weight_map.count(mt_comp_level_str) > 0){
                        CDEBUG_LOG("ori_digit is [%f], comp_level_weight is [%f]", temp_ori_digit, adv->ctrq_cal_comp_level_weight_map[mt_comp_level_str]);
                        float comp_level_aware_digit = temp_ori_digit + adv->ctrq_cal_comp_level_weight_map[mt_comp_level_str];
                        float truncate_digit = min(max(comp_level_aware_digit, float(-10.0)), float(10.0));
                        float comp_level_ctrq = 1.0 / (1 + exp(-1.0 * truncate_digit));
                        adv->ctrq = (uint32_t) (comp_level_ctrq * Q_FACTOR);
                        adv->orig_ctrq = adv->ctrq;
                        besctrq_calibrate(q_ctx, adv);
                    }
                }
            }
            // dict cali
            if (g_switches_on(bes_mt_comp_tu_level_qcali)){
                float fctrq = float(adv->ctrq) / Q_FACTOR;
                CDEBUG_LOG("before calibration adv[%u], tu_id[%s], user_id[%lu], unit_id[%lu], fctrq[%f], ctrq[%u], comp_level[%u]",
                    adv->idea_id, tu, adv->user_id, adv->unit_id, fctrq, adv->ctrq, adv->mt_comp_level);
                int ret = adj_search_for_mt_comp(adv->mt_comp_level, tu, &fctrq);
                if (ret == 0) {
                    float truncate_fctrq = min(max(fctrq, float(0.0)), float(1.0));
                    adv->ctrq = truncate_fctrq * Q_FACTOR;
                    CDEBUG_LOG("after calibration adv[%u], tu_id[%s], user_id[%lu], unit_id[%lu], fctrq[%f], truncate_fctrq[%f], ctrq[%u], comp_level[%u]",
                        adv->idea_id, tu, adv->user_id, adv->unit_id, fctrq, truncate_fctrq, adv->ctrq, adv->mt_comp_level);
                }
            }
            // adjust the pricesort_q with new ctrq
            if(g_switches_on(enable_bes_ctrq_comp_level_aware_fix_pricesortq)){
                adv->pricesort_q = convert_q(adv->ctrq, adv->q_t_value);
                if(adv->is_bes_tag_target_ad){
                    CDEBUG_LOG("bes_tag_to_ad_support is on and adv[%lu] is tag target ad", adv->idea_id);
                    if (params->has_bes_tag_target_ad_sort_ratio()) {
                        uint64_t pricesort_q_before = adv->pricesort_q;
                        float support_ratio = params->bes_tag_target_ad_sort_ratio();
                        adv->pricesort_q = static_cast<uint64_t>(adv->pricesort_q * support_ratio);
                        CDEBUG_LOG("adv[%lu] for bes_tag_target_ad support_ratio[%0.1f] pricesort_q_before[%u] and pricesort_q_now[%u]",
                                adv->idea_id, support_ratio, pricesort_q_before, adv->pricesort_q);
                    }
                }
                CDEBUG_LOG("adjust pricesort_q using ratio: [%0.1f]", (adv)->adv_sort_ratio);
                uint64_t pricesort_q_before = adv->pricesort_q;
                adv->pricesort_q = static_cast<uint64_t>(adv->pricesort_q * adv->adv_sort_ratio);
                CDEBUG_LOG("for sort ratio: pricesort_q[%u], pricesort_q_before[%u], adv_sort_ratio[%0.1f]",
                    adv->pricesort_q, pricesort_q_before, adv->adv_sort_ratio);
            }

            // iaa switch to ocpm
            // cmatch x trans_type x userid x mt_comp_level -> ratio
            if (g_switches_on(bes_ocpc_to_ocpm_v7) && adv->ocpm_level != FROM_OCPC_SECOND_LEVEL) {
                uint32_t skip_persent = 0;

                std::tuple<uint32_t, int32_t, uint32_t, uint32_t> keys[] = {
                    {cmatch, -1, adv->user_id, adv->mt_comp_level},
                    {cmatch, adv->trans_type, 0, adv->mt_comp_level},
                };
                if (BesOcpcToOcpmMtComp::seek_any(keys, [&skip_persent] (const auto* item) {
                        skip_persent = item->skip_persent();
                        return true;
                    })) {
                    CDEBUG_LOG("cmatch[%u] userid[%u] trans_type[%u] comp_level[%u] hit dict, persent[%u]",
                            cmatch, adv->user_id, adv->trans_type, adv->mt_comp_level, skip_persent);

                    if (rand_skip_num < skip_persent) {
                        adv->ocpm_level = FROM_OCPC_SECOND_LEVEL;
                        adv->charge_mode = 4;
                        CDEBUG_LOG("userid[%u] enable ocpm", adv->user_id);
                    } else {
                        CDEBUG_LOG("userid[%u] disable ocpm", adv->user_id);
                    }
                } else {
                    CDEBUG_LOG("cmatch[%u] userid[%u] trans_type[%u] comp_level[%u] miss dict",
                            cmatch, adv->user_id, adv->trans_type, adv->mt_comp_level);
                }
            }
        }
    }

    return 0;        
}
#undef HIT_MT_LEVEL
#undef HIT_REVERT_LEVEL

#define MOCK_CVRQ_QEURY_SINGLE_FEATURE(slot, key, weight_sum) \
    feasign = bes_ctr_get_sign(slot, key); \
    CDEBUG_LOG("slot[%u] key[%s] feasign[%lu]", slot, key.c_str(), feasign); \
    if (g_switches_on(mock_cvrq_feasign_weight_fix_dict) ){ \
        if ((fix_obj_ptr = MockCvrqFeasignWeightFixDict::seek(feasign)) != NULL){ \
            weight_sum += fix_obj_ptr->weight_lr_person() * 1.0 / 1024; \
            CDEBUG_LOG("single fix feasign[%lu] weight_sum[%f]", feasign, weight_sum); \
        } \
    }else if ((obj_ptr = MockCvrqFeasignWeightDict::seek(feasign)) != NULL) { \
        weight_sum +=  obj_ptr->weight_lr_person() * 1.0 / 1024; \
        CDEBUG_LOG("weight_sum[%f]", weight_sum); \
    } \

#define MOCK_CVRQ_QEURY_COMBINE_FEATURE(slot, key1, key2, weight_sum) \
    array_query_combine_slot[0] = key1; \
    array_query_combine_slot[1] = key2; \
    feasign = bes_ctr_get_sign(slot, 2, array_query_combine_slot); \
    CDEBUG_LOG("slot[%u] key1[%lu] key2[%lu] feasign[%lu]", slot, key1, key2, feasign); \
    if (g_switches_on(mock_cvrq_feasign_weight_fix_dict)){ \
        if ((fix_obj_ptr = MockCvrqFeasignWeightFixDict::seek(feasign)) != NULL){ \      
            weight_sum += fix_obj_ptr->weight_lr_person() * 1.0 / 1024; \
            CDEBUG_LOG("combine fix feasign[%lu] weight_sum[%f]", feasign, weight_sum); \
        } \
    }else if ((obj_ptr = MockCvrqFeasignWeightDict::seek(feasign)) != NULL) { \
        weight_sum += obj_ptr->weight_lr_person() * 1.0 / 1024; \
        CDEBUG_LOG("weight_sum[%f]", weight_sum); \
    } \

#define MOCK_CVRQ_QEURY_ANYCOMBINE_FEATURE(slot, key1, key2, key3, weight_sum) \
    array_query_anycombine_slot[0] = key1; \
    array_query_anycombine_slot[1] = key2; \
    array_query_anycombine_slot[2] = key3; \
    feasign = bes_ctr_get_sign(slot, 3, array_query_anycombine_slot); \
    CDEBUG_LOG("slot[%u] key1[%lu] key2[%lu] key3[%lu] feasign[%lu]", slot, key1, key2, key3, feasign); \
    if (g_switches_on(mock_cvrq_feasign_weight_fix_dict)){ \
        if ((fix_obj_ptr = MockCvrqFeasignWeightFixDict::seek(feasign)) != NULL){ \
            weight_sum += fix_obj_ptr->weight_lr_person() * 1.0 / 1024; \
            CDEBUG_LOG("anycombine fix feasign[%lu] weight_sum[%f]", feasign, weight_sum); \
        } \
    }else if ((obj_ptr = MockCvrqFeasignWeightDict::seek(feasign)) != NULL) { \
        weight_sum += obj_ptr->weight_lr_person() * 1.0 / 1024; \
        CDEBUG_LOG("weight_sum[%f]", weight_sum); \
    } \

char MOCK_CVRQ_FEASIGN_WEIGHT_DICT[] = "mock_cvrq_feasign_weight_dict";
char MOCK_CVRQ_FEASIGN_WEIGHT_FIX_DICT[] = "mock_cvrq_feasign_weight_fix_dict";
int cal_mock_cvrq(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {

    CHECK_STAT((q_ctx != NULL && advlist != NULL && params != NULL), 
            -1, "q_ctx or advlist or params is null");
    if (advlist->empty()) {
        CDEBUG_LOG("advlist is empty");
        return 0;
    }

    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    const int32_t mock_time_level_nums = PD()->global_params_conf->mock_time_level_nums();
    uint64_t feasign;
    float query_weight_sum = 0.0;
    const feed::feedas::new_dict::z::MockCvrqFeasignWeightFixDict::V* fix_obj_ptr = NULL;
    const feed::feedas::new_dict::z::MockCvrqFeasignWeightDict::V* obj_ptr = NULL;
    uint64_t array_query_combine_slot[2];
    uint64_t array_query_anycombine_slot[3];

    // query schema
    // 1. query
    char encode_query[FEED_MAX_QUERY_LEN] = { 0 };
    ctrstat_encode(encode_query, sizeof(encode_query),
            TD(q_ctx).aspreq_data.original_query);
    std::string query = STR_DEFAULT(encode_query, "-");
    // 2.tu        
    std::string tu = aspreq_data.chargelog[0].tu;
    // 3.Wnettype
    std::string wnettype = STR_DEFAULT(std::to_string(aspreq_data.nettype).c_str(), "-");
    // 4.ScreenWidth
    std::string screen_width = STR_DEFAULT(std::to_string(aspreq_data.screen_width).c_str(), "-");
    // 5.ScreenHeight
    std::string screen_height = STR_DEFAULT(std::to_string(aspreq_data.screen_height).c_str(), "-");
    // 6.chargename
    std::string chargename = STR_DEFAULT(aspreq_data.charge_name, "-");
    // 7.BesBrand
    std::string besbrand = "-";
    if (aspreq_data.dev_tp[0]){
        besbrand = aspreq_data.dev_tp;
    }
    // 8.app_trade2
    std::string app_trade2 = "-";
    if (aspreq_data.app_trade2[0]){
        app_trade2 = aspreq_data.app_trade2;
    }
    CDEBUG_LOG("mock cvrq query schema is query[%s], tu[%s], wnettype[%s], screen_width[%s], screen_height[%s], chargename[%s], besbrand[%s], app_trade2[%s]", 
                        query.c_str(), tu.c_str(), wnettype.c_str(), screen_width.c_str(), screen_height.c_str(), chargename.c_str(), besbrand.c_str(), app_trade2.c_str());
    
    MOCK_CVRQ_QEURY_SINGLE_FEATURE(1, query, query_weight_sum);
    MOCK_CVRQ_QEURY_SINGLE_FEATURE(2, tu, query_weight_sum);
    MOCK_CVRQ_QEURY_SINGLE_FEATURE(3, wnettype, query_weight_sum);
    MOCK_CVRQ_QEURY_SINGLE_FEATURE(4, screen_width, query_weight_sum);
    MOCK_CVRQ_QEURY_SINGLE_FEATURE(5, screen_height, query_weight_sum);
    MOCK_CVRQ_QEURY_SINGLE_FEATURE(6, chargename, query_weight_sum);
    MOCK_CVRQ_QEURY_SINGLE_FEATURE(7, besbrand, query_weight_sum);
    MOCK_CVRQ_QEURY_SINGLE_FEATURE(8, app_trade2, query_weight_sum);

    uint64_t sign_query =  _bes_ctr_get_sign(query.c_str());
    uint64_t sign_tu =  _bes_ctr_get_sign(tu.c_str());
    uint64_t sign_wnettype = _bes_ctr_get_sign(wnettype.c_str());
    uint64_t sign_screen_width = _bes_ctr_get_sign(screen_width.c_str());
    uint64_t sign_screen_height = _bes_ctr_get_sign(screen_height.c_str());
    uint64_t sign_chargename = _bes_ctr_get_sign(chargename.c_str());
    uint64_t sign_besbrand = _bes_ctr_get_sign(besbrand.c_str());
    uint64_t sign_app_trade2 = _bes_ctr_get_sign(app_trade2.c_str());

    // 16.Query-App_trade2
    MOCK_CVRQ_QEURY_COMBINE_FEATURE(16, sign_query, sign_app_trade2, query_weight_sum);
    // 20.Query-Tu
    MOCK_CVRQ_QEURY_COMBINE_FEATURE(20, sign_query, sign_tu, query_weight_sum);
    // 29.ChargeName-Tu
    MOCK_CVRQ_QEURY_COMBINE_FEATURE(29, sign_chargename, sign_tu, query_weight_sum);
    // 30.ScreenWidth-ScreenHeight
    MOCK_CVRQ_QEURY_COMBINE_FEATURE(30, sign_screen_width, sign_screen_height, query_weight_sum);

    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
        
        advt_data_t* adv = *iter;
        float mock_cvrq_weight = query_weight_sum;

        // 9.AdAPPId
        std::string adappid = "0";
        if (!adv->adappid_from_json_apkname.empty() && adv->adappid_from_json_apkname != "-"){
            adappid = adv->adappid_from_json_apkname;
        }
        // 10.MiningType
        std::string mining_type = STR_DEFAULT(std::to_string(adv->mining_type).c_str(), "-");
        // 11.Brand
        std::string brand = STR_DEFAULT(adv->brand.c_str(), "-");
        // 12.Subject
        std::string subject = "-";
        if (adv->subject.size() != 0) {
            subject = adv->subject;
        }
        // 13.MegTrade
        std::string meg_trade = STR_DEFAULT(std::to_string(adv->trade2_meg).c_str(), "-");

        CDEBUG_LOG("mock cvrq pair schema is adappid[%s], mining_type[%s], brand[%s], subject[%s], meg_trade[%s]",
                            adappid.c_str(), mining_type.c_str(), brand.c_str(), subject.c_str(), meg_trade.c_str());

        MOCK_CVRQ_QEURY_SINGLE_FEATURE(9, adappid, mock_cvrq_weight);
        MOCK_CVRQ_QEURY_SINGLE_FEATURE(10, mining_type, mock_cvrq_weight);
        MOCK_CVRQ_QEURY_SINGLE_FEATURE(11, brand, mock_cvrq_weight);
        MOCK_CVRQ_QEURY_SINGLE_FEATURE(12, subject, mock_cvrq_weight);
        MOCK_CVRQ_QEURY_SINGLE_FEATURE(13, meg_trade, mock_cvrq_weight);

        uint64_t sign_adappid =  _bes_ctr_get_sign(adappid.c_str());
        uint64_t sign_mining_type =  _bes_ctr_get_sign(mining_type.c_str());
        uint64_t sign_brand = _bes_ctr_get_sign(brand.c_str());
        uint64_t sign_subject = _bes_ctr_get_sign(subject.c_str());
        uint64_t sign_meg_trade = _bes_ctr_get_sign(meg_trade.c_str());

        // 14.Query-Subject
        MOCK_CVRQ_QEURY_COMBINE_FEATURE(14, sign_query, sign_subject, mock_cvrq_weight);
        // 15.Query-Brand
        MOCK_CVRQ_QEURY_COMBINE_FEATURE(15, sign_query, sign_brand, mock_cvrq_weight);
        // 17.Query-AdAPPId
        MOCK_CVRQ_QEURY_COMBINE_FEATURE(17, sign_query, sign_adappid, mock_cvrq_weight);
        // 18.Query-Brand-AdAPPId
        MOCK_CVRQ_QEURY_ANYCOMBINE_FEATURE(18, sign_query, sign_brand, sign_adappid, mock_cvrq_weight);
        // 19.Query-MegTrade
        MOCK_CVRQ_QEURY_COMBINE_FEATURE(19, sign_query, sign_meg_trade, mock_cvrq_weight);
        // 21.BesBrand-Brand
        MOCK_CVRQ_QEURY_COMBINE_FEATURE(21, sign_besbrand, sign_brand, mock_cvrq_weight);
        // 22.BesBrand-Subject
        MOCK_CVRQ_QEURY_COMBINE_FEATURE(22, sign_besbrand, sign_subject, mock_cvrq_weight);
        // 23.BesBrand-AdAPPId
        MOCK_CVRQ_QEURY_COMBINE_FEATURE(23, sign_besbrand, sign_adappid, mock_cvrq_weight);
        // 24.Wnettype-AdAPPId
        MOCK_CVRQ_QEURY_COMBINE_FEATURE(24, sign_wnettype, sign_adappid, mock_cvrq_weight);
        // 25.Tu-AdAPPId
        MOCK_CVRQ_QEURY_COMBINE_FEATURE(25, sign_tu, sign_adappid, mock_cvrq_weight);
        // 26.App_trade2-AdAPPId
        MOCK_CVRQ_QEURY_COMBINE_FEATURE(26, sign_app_trade2, sign_adappid, mock_cvrq_weight);
        // 27.Brand-Tu
        MOCK_CVRQ_QEURY_COMBINE_FEATURE(27, sign_brand, sign_tu, mock_cvrq_weight);
        // 28.MiningType-Tu
        MOCK_CVRQ_QEURY_COMBINE_FEATURE(28, sign_mining_type, sign_tu, mock_cvrq_weight);
        // 31.ScreenWidth-ScreenHeight-AdAPPId
        MOCK_CVRQ_QEURY_ANYCOMBINE_FEATURE(31, sign_screen_width, sign_screen_height, sign_adappid, mock_cvrq_weight);
        // 32.ctrq
        float orig_ctrq = adv->orig_ctrq * 1.0 / Q_FACTOR;
        float orig_ctrq_digit = 0.0;
        if (orig_ctrq > 0 && orig_ctrq < 1) {
            orig_ctrq_digit = log(orig_ctrq /( 1 - orig_ctrq));
        }
        if (g_switches_on(mock_cvrq_feasign_weight_fix_dict)) {
            if ((fix_obj_ptr = MockCvrqFeasignWeightFixDict::seek(MOCK_CTRQ_FEASIGN)) != NULL){
                mock_cvrq_weight += fix_obj_ptr->weight_lr_person() * 1.0 / 1024 * orig_ctrq_digit;
                CDEBUG_LOG("mock cvrq pair schem ctrq[%u], weight[%d], mock_cvrq_weight[%f]", adv->orig_ctrq, fix_obj_ptr->weight_lr_person(), mock_cvrq_weight);
            }
        }else if ((obj_ptr = MockCvrqFeasignWeightDict::seek(MOCK_CTRQ_FEASIGN)) != NULL) {
            mock_cvrq_weight += obj_ptr->weight_lr_person() * 1.0 / 1024 * orig_ctrq_digit;
            CDEBUG_LOG("mock cvrq pair schem ctrq[%u], weight[%u], mock_cvrq_weight[%f]", adv->orig_ctrq, obj_ptr->weight_lr_person(), mock_cvrq_weight);
        }

        // 33.roiq
        float orig_roiq = adv->orig_roiq * 1.0 / Q_FACTOR;
        float orig_roiq_digit = 0.0;
        if (orig_roiq > 0 && orig_roiq < 1) {
            orig_roiq_digit = log(orig_roiq /( 1 - orig_roiq));
        }
        if (g_switches_on(mock_cvrq_feasign_weight_fix_dict)){
            if ((fix_obj_ptr = MockCvrqFeasignWeightFixDict::seek(MOCK_ROIQ_FEASIGN)) != NULL){
                mock_cvrq_weight += fix_obj_ptr->weight_lr_person() * 1.0 / 1024 * orig_roiq_digit;
                CDEBUG_LOG("mock cvrq pair schem roiq[%u], weight[%d], mock_cvrq_weight[%f]", adv->orig_roiq, fix_obj_ptr->weight_lr_person(), mock_cvrq_weight);
            }
        }else if ((obj_ptr = MockCvrqFeasignWeightDict::seek(MOCK_ROIQ_FEASIGN)) != NULL) {
            mock_cvrq_weight += obj_ptr->weight_lr_person() * 1.0 / 1024 * orig_roiq_digit;
            CDEBUG_LOG("mock cvrq pair schem roiq[%u], weight[%u], mock_cvrq_weight[%f]", adv->orig_roiq, obj_ptr->weight_lr_person(), mock_cvrq_weight);
        }

        // 34.bias
        if (g_switches_on(mock_cvrq_feasign_weight_fix_dict)) {
            if ((fix_obj_ptr = MockCvrqFeasignWeightFixDict::seek(MOCK_BIAS_FEASIGN)) != NULL){
                mock_cvrq_weight += fix_obj_ptr->weight_lr_person() * 1.0 / 1024;
                CDEBUG_LOG("mock cvrq pair schem bias weight[%d], mock_cvrq_weight[%f]", fix_obj_ptr->weight_lr_person(), mock_cvrq_weight);
            }
        }else if ((obj_ptr = MockCvrqFeasignWeightDict::seek(MOCK_BIAS_FEASIGN)) != NULL) {
            mock_cvrq_weight += obj_ptr->weight_lr_person() * 1.0 / 1024;
            CDEBUG_LOG("mock cvrq pair schem bias weight[%u], mock_cvrq_weight[%f]", obj_ptr->weight_lr_person(), mock_cvrq_weight);
        }

        if (g_switches_on(enable_mock_time_cvrq)) {
            // get TopMockTimeLevel by loop
            CDEBUG_LOG("[mockTime] mock_time_level_nums:[%d], calc start", mock_time_level_nums);
            float mock_cvrq_weight_final = 0.0;
            uint32_t top_level = 0;
            for (uint32_t level = 0; level < mock_time_level_nums; level++) {
                std::string level_str = std::to_string(level);
                float mock_cvrq_weight_pre = mock_cvrq_weight;
                uint64_t sign_level = _bes_ctr_get_sign(level_str.c_str());
                // 32.MockTimeBin
                MOCK_CVRQ_QEURY_SINGLE_FEATURE(32, level_str, mock_cvrq_weight_pre);
                // 33.MockTimeBin-AdAPPId 
                MOCK_CVRQ_QEURY_COMBINE_FEATURE(33, sign_level, sign_adappid, mock_cvrq_weight_pre);
                // 34.MockTimeBin-Subject
                MOCK_CVRQ_QEURY_COMBINE_FEATURE(34, sign_level, sign_subject, mock_cvrq_weight_pre);
                // 35.MockTimeBin-Tu
                MOCK_CVRQ_QEURY_COMBINE_FEATURE(35, sign_level, sign_tu, mock_cvrq_weight_pre);
                // 36.MockTimeBin-MiningType-Tu
                MOCK_CVRQ_QEURY_ANYCOMBINE_FEATURE(36, sign_level, sign_mining_type, sign_tu, mock_cvrq_weight_pre);

                // get top weight
                if (level == 0 || mock_cvrq_weight_pre > mock_cvrq_weight_final) {
                    mock_cvrq_weight_final = mock_cvrq_weight_pre;
                    top_level = level + 1; // offline[0, x], online[1, x]
                }
                CDEBUG_LOG("[mockTime] level:[%d], mockcvrq_weight:[%f], max_mockcvrq_weight:[%f]", level, mock_cvrq_weight_pre, mock_cvrq_weight_final);
            }
            adv->mock_time_level = top_level;
            mock_cvrq_weight = mock_cvrq_weight_final;
            CDEBUG_LOG("[mockTime] max_mockcvrq_weight:[%f], mock_time_level:[%d]", mock_cvrq_weight, adv->mock_time_level);
        }

        float truncate_digit = min(max(mock_cvrq_weight, float(-10.0)), float(10.0));
        float mock_cvrq = 1.0 / (1 + exp(-1.0 * truncate_digit));
        adv->mock_cvrq = (uint32_t) (mock_cvrq * Q_FACTOR);
        CDEBUG_LOG("adv[%lu] set mock_cvrq[%u]", adv->idea_id, adv->mock_cvrq);
    }
    return 0;
}

#undef MOCK_CVRQ_QEURY_SINGLE_FEATURE
#undef MOCK_CVRQ_QEURY_COMBINE_FEATURE
#undef MOCK_CVRQ_QEURY_ANYCOMBINE_FEATURE


char EFFECTIVE_INTERACTION_TIME_DICT[] = "effective_interaction_time_dict";
char EFFECTIVE_INTERACTION_ON_SHOWS_DICT[] = "effective_interaction_on_shows_dict";
char EFFECTIVE_INTERACTION_CTRQ_WHITELIST[] = "effective_interaction_ctrq_whitelist";
char EFFECTIVE_INTERACTION_MOCKCVRQ_WHITELIST[] = "effective_interaction_mockcvrq_whitelist";
char EFFECTIVE_INTERACTION_TIME_SERIES_DICT[] = "effective_interaction_time_series_dict";
char EFFECTIVE_INTERACTION_SHOWS_SERIES_DICT[] = "effective_interaction_shows_series_dict";
char EFFECTIVE_CLICK_DEFENCE_TIME_SERIES_DICT[] = "effective_click_defence_time_series_dict";
char BES_INSTALLED_REMARK_DICT[] = "bes_installed_remark_dict";
char EXPAND_ASN_APPROVE_DICT[] = "expand_asn_approve_dict";
int effective_interaction_set_status(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {

    CHECK_STAT((q_ctx != NULL && advlist != NULL && params != NULL), 
            -1, "q_ctx or advlist or params is null");

    if (advlist->empty()) {
        CDEBUG_LOG("advlist is empty");
        return 0;
    }
    ThreadData& td = TD(q_ctx);
    int deviceid_pv = td.bes_deviceid_pv;

    if (FLAGS_bda_test) {
        deviceid_pv = 3;
    }
    aspreq_data_t& aspreq_data = td.aspreq_data;
    const char* app_sid = aspreq_data.chargelog[0].app_sid;
    const char* tu = aspreq_data.chargelog[0].tu;
    const uint32_t mock_time_bk_size = PD()->global_params_conf->mock_time_bucket_size();

    std::set<uint32_t> mining_type_set;
    if (g_switches_on(enable_check_mining_type_comp)) {
        const std::string &comp_mining_type = PD()->global_params_conf->comp_mining_type();
        mining_type_set.clear();
        parse_string_into_uint_set(comp_mining_type, mining_type_set);
    }

    if (!g_switches_on(effective_interaction_skip_device_pv) && deviceid_pv < 0) {
        CDEBUG_LOG("default deviceid_pv, skip!!!");
        return 0;
    }

    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
        uint64_t roiq_thr = 0;
        int32_t pv_limit = 0;

        advt_data_t* adv = *iter;
        if (adv == NULL) {
            CWARNING_LOG("adv pointer is null");
            continue;
        }

        if (g_switches_on(effective_interaction_installed_remark)) {
            uint32_t cmatch = aspreq_data.cmatch[0];
            std::tuple<uint64_t, uint32_t, uint32_t, const char*> keys[] = {
                {adv->user_id, adv->trans_type, cmatch, app_sid},
            };
            
            uint64_t remark_roiq = 0;
            int32_t remark_pv_limit = 0;
            uint32_t installed_remark = 0;
            if (BesInstalledRemarkDict::seek_any(keys, [&](const auto* item) {
                        remark_roiq = item->roiq();
                        remark_pv_limit = item->pv_limit();
                        installed_remark = item->installed_remark();
                        return true;
                        })
               ) {
                if ((deviceid_pv <= remark_pv_limit) && (adv->roiq >= remark_roiq)) {
                    adv->installed_remark = installed_remark;
                }
                
                CDEBUG_LOG("hit bes_installed_remark_dict, user[%lu] trans_type[%u] "
                        "cmatch[%u] appsid[%s], get r_thr[%lu] pv_limit[%d] remark[%u], "
                        "with deviceid_pv[%lu] roiq[%llu] set adv_remark[%u].",
                        adv->user_id, adv->trans_type, cmatch, app_sid,
                        remark_roiq, remark_pv_limit, installed_remark,
                        deviceid_pv, adv->roiq, adv->installed_remark);
            }
        }

        if (g_switches_on(effectvie_interaction_with_ctrq)) {
            std::tuple<uint64_t, uint32_t, const char*, const char*, uint32_t> keys[] = {
                {adv->entity_id_new, adv->user_id, app_sid, tu, adv->mining_type},
                {adv->entity_id_new, adv->user_id, app_sid, tu, 0},
                {adv->entity_id_new, adv->user_id, "*", "*", adv->mining_type},
                {adv->entity_id_new, adv->user_id, "*", "*", 0},
                {0, adv->user_id, app_sid, "*", 0},
                {adv->entity_id_new, 0, "*", "*", 0},
            };

            if (EffectiveInteractionCtrqWhitelist::seek_any(keys, [&](const auto* item) {
                    adv->enable_effective_interaction_ctrq = true;
                    return true;
                })
            ) {
                CDEBUG_LOG("adv[%lu] hit effective_interaction_ctrq[%u], appsid[%s] tu[%s] miningtype[%u]",
                    adv->user_id, adv->enable_effective_interaction_ctrq, app_sid, tu, adv->mining_type);
            } 
            CDEBUG_LOG("adv[%lu] use_ctrq_for_effective_inter[%u], appsid[%s] tu[%s] miningtype[%u]",
                adv->user_id, adv->enable_effective_interaction_ctrq, app_sid, tu, adv->mining_type);
        }
        // use mock_cvrq for effective interaction
        if (g_switches_on(effectvie_interaction_append_mock_cvrq)) {
            std::tuple<uint64_t, uint32_t, const char*, const char*, uint32_t> keys[] = {
                {adv->entity_id_new, adv->user_id, app_sid, tu, adv->mining_type},
                {adv->entity_id_new, adv->user_id, app_sid, tu, 0},
                {adv->entity_id_new, adv->user_id, app_sid, "*", 0},
                {adv->entity_id_new, adv->user_id, "*", "*", adv->mining_type},
                {adv->entity_id_new, adv->user_id, "*", "*", 0},
                {0, adv->user_id, app_sid, "*", 0},
                {adv->entity_id_new, 0, app_sid, "*", 0},
            };

            if (EffectiveInteractionMockCvrqWhitelist::seek_any(keys, [&](const auto* item) {
                    adv->enable_effective_interaction_mock_cvrq = true;
                    return true;
                })
            ) {
                CDEBUG_LOG("adv[%lu] hit effectvie_interaction_append_mock_cvrq[%u], appsid[%s] tu[%s] miningtype[%u]",
                    adv->user_id, adv->enable_effective_interaction_mock_cvrq, app_sid, tu, adv->mining_type);
            } 
            CDEBUG_LOG("adv[%lu] use_mockq_for_effective_inter[%u], appsid[%s] tu[%s] miningtype[%u]",
                adv->user_id, adv->enable_effective_interaction_mock_cvrq, app_sid, tu, adv->mining_type);
        }

        std::tuple<uint32_t, uint64_t, const char*, uint32_t> effective_keys[] = {
            {FEEDBACK_UNIT_TAG, adv->unit_id, tu, adv->mining_type},
            {FEEDBACK_UNIT_TAG, adv->unit_id, tu, 0},
            {FEEDBACK_UNIT_TAG, adv->unit_id, app_sid, adv->mining_type},
            {FEEDBACK_UNIT_TAG, adv->unit_id, app_sid, 0},
            {FEEDBACK_UNIT_TAG, adv->unit_id, "*", adv->mining_type},
            {FEEDBACK_UNIT_TAG, adv->unit_id, "*", 0},
            {FEEDBACK_USER_TAG, adv->user_id, tu, adv->mining_type},
            {FEEDBACK_USER_TAG, adv->user_id, tu, 0},
            {FEEDBACK_USER_TAG, adv->user_id, app_sid, adv->mining_type},
            {FEEDBACK_USER_TAG, adv->user_id, app_sid, 0},
            {FEEDBACK_USER_TAG, adv->user_id, "*", adv->mining_type},
            {FEEDBACK_USER_TAG, adv->user_id, "*", 0},
        };
        
        bool allow_shows_interaction = true;
        if (g_switches_on(bes_shows_efi_deviceid_limit)) {
            // adv->entity_id_new
            if (td.bes_efi_shows_white_entity_set.find(adv->entity_id_new) 
                    == td.bes_efi_shows_white_entity_set.end()) {
                allow_shows_interaction = false;
                CDEBUG_LOG("entityid[%lu] not in shows whitelist_size[%u]",
                        adv->entity_id_new, td.bes_efi_shows_white_entity_set.size());
            }
            adv->allow_shows_interaction = allow_shows_interaction;
        }
        
        if (g_switches_on(interaction_with_time_series_shows) && allow_shows_interaction) {
            // effective_interaction_series
            std::string time_series;
            uint64_t q_thr;
            uint32_t effective_q_tag;

            if (EffectiveInteractionShowsSeriesDict::seek_any(effective_keys, [&](const auto* item) {
                        effective_q_tag = item->q_tag();
                        q_thr = item->q_thr();
                        pv_limit = item->pv_limit();
                        time_series = item->time_series().c_str();
                        return true;
                        })
               ) {
                CDEBUG_LOG("hit effective_interaction_shows_series, adv[%llu] appsid[%s] tu[%s] "
                        "q_thr[%llu] pv_limit[%lu] time_series[%s] allow_minintype[%u], q_tag[%u]", 
                        adv->unit_id, app_sid, tu, q_thr, pv_limit, time_series.c_str(), 
                        adv->mining_type, effective_q_tag);
                if (g_switches_on(effectvie_interaction_append_mock_cvrq)) {
                    if (adv->enable_effective_interaction_mock_cvrq || effective_q_tag == SHOWS_LEVEL_MOCKCVRQ) {
                        if ((deviceid_pv <= pv_limit) && (adv->mock_cvrq >= q_thr)) {
                            adv->bes_effective_q_tag = SHOWS_LEVEL_MOCKCVRQ;
                            adv->bes_effective_interaction = 2;
                            adv->effective_interaction_time_series = time_series;
                        }   
                    } else if (adv->enable_effective_interaction_ctrq || effective_q_tag == SHOWS_LEVEL_CTRQ) {
                        if ((deviceid_pv <= pv_limit) && (adv->ctrq >= q_thr)) {
                            adv->bes_effective_q_tag = SHOWS_LEVEL_CTRQ;
                            adv->bes_effective_interaction = 2;
                            adv->effective_interaction_time_series = time_series;
                        }
                    } else if (effective_q_tag == SHOWS_LEVEL_ROIQ){
                        if ((deviceid_pv <= pv_limit) && (adv->roiq >= q_thr)) {
                            adv->bes_effective_q_tag = SHOWS_LEVEL_ROIQ;
                            adv->bes_effective_interaction = 2;
                            adv->effective_interaction_time_series = time_series;
                        }
                    } else {
                        CDEBUG_LOG("userid[%llu] unitid[%llu] effective_shows_series qtag[%u] wrong.", 
                            adv->user_id, adv->unit_id, effective_q_tag);
                    }
                } 
            }
            
            CDEBUG_LOG("userid[%lu] unitid[%lu] effective_shows use_mockcvrq[%d] use_ctrq[%d], "
                        "appsid[%s] tu[%s] deviceid_pv[%lu] ctrq[%llu] roiq[%llu], mock_cvrq[%llu] "
                        "bes_effective_interaction[%u] with time_series[%s].",
                        adv->user_id, adv->unit_id, adv->enable_effective_interaction_mock_cvrq, adv->enable_effective_interaction_ctrq,
                        app_sid, tu, deviceid_pv, adv->ctrq, adv->roiq, adv->mock_cvrq,
                        adv->bes_effective_interaction, adv->effective_interaction_time_series.c_str());
        }
        
        if (g_switches_on(effective_interaction_on_shows)) {
            uint32_t effective_time = 0;
            uint32_t effective_type = 0;
            std::tuple<uint32_t, uint64_t, const char*, uint32_t> keys[] = {
                {DEFAULT_EFFECTIVE_LEVEL, adv->unit_id, tu, adv->mining_type},
                {DEFAULT_EFFECTIVE_LEVEL, adv->unit_id, tu, 0},
                {DEFAULT_EFFECTIVE_LEVEL, adv->unit_id, app_sid, adv->mining_type},
                {DEFAULT_EFFECTIVE_LEVEL, adv->unit_id, app_sid, 0},
                {DEFAULT_EFFECTIVE_LEVEL, adv->unit_id, "*", adv->mining_type},
                {DEFAULT_EFFECTIVE_LEVEL, adv->unit_id, "*", 0},
                {DEFAULT_EFFECTIVE_LEVEL, adv->user_id, tu, adv->mining_type},
                {DEFAULT_EFFECTIVE_LEVEL, adv->user_id, tu, 0},
                {DEFAULT_EFFECTIVE_LEVEL, adv->user_id, app_sid, adv->mining_type},
                {DEFAULT_EFFECTIVE_LEVEL, adv->user_id, app_sid, 0},
                {DEFAULT_EFFECTIVE_LEVEL, adv->user_id, "*", adv->mining_type},
                {DEFAULT_EFFECTIVE_LEVEL, adv->user_id, "*", 0},
                {SHOWS_EFFECTIVE_LEVEL, adv->unit_id, tu, adv->mining_type},
                {SHOWS_EFFECTIVE_LEVEL, adv->unit_id, tu, 0},
                {SHOWS_EFFECTIVE_LEVEL, adv->unit_id, app_sid, adv->mining_type},
                {SHOWS_EFFECTIVE_LEVEL, adv->unit_id, app_sid, 0},
                {SHOWS_EFFECTIVE_LEVEL, adv->unit_id, "*", adv->mining_type},
                {SHOWS_EFFECTIVE_LEVEL, adv->unit_id, "*", 0},
                {SHOWS_EFFECTIVE_LEVEL, adv->user_id, tu, adv->mining_type},
                {SHOWS_EFFECTIVE_LEVEL, adv->user_id, tu, 0},
                {SHOWS_EFFECTIVE_LEVEL, adv->user_id, app_sid, adv->mining_type},
                {SHOWS_EFFECTIVE_LEVEL, adv->user_id, app_sid, 0},
                {SHOWS_EFFECTIVE_LEVEL, adv->user_id, "*", adv->mining_type},
                {SHOWS_EFFECTIVE_LEVEL, adv->user_id, "*", 0},
            };
            if (EffectiveInteractionOnShowsDict::seek_any(keys, [&](const auto* item) {
                   if (g_switches_on(fix_effective_interaction_on_shows)) {
                        roiq_thr = item->roiq_thr();
                        pv_limit = item->pv_limit();
                        effective_time = item->effective_time();
                        effective_type = item->effective_type();
                        return true;
                    } else {
                        if ((item->roiq_thr() > 0) && (item->pv_limit() > 0)) {
                            roiq_thr = item->roiq_thr();
                            pv_limit = item->pv_limit();
                            effective_time = item->effective_time();
                            effective_type = item->effective_type();
                            return true;
                        } else {
                            return false;
                        }
                    }
		})) {
                CDEBUG_LOG("adv[%lu] hit effective_interaction_time_dict, userid[%lu] unitid[%llu] appsid[%s] tu[%s] "
                    "roiq_thr[%llu] pv_limit[%lu] time[%u] allow_minintype[%u]", 
                    adv->idea_id, adv->user_id, adv->unit_id, app_sid, tu, roiq_thr, pv_limit, effective_time, adv->mining_type);
                if (g_switches_on(effectvie_interaction_append_mock_cvrq)) {
                    if (adv->enable_effective_interaction_mock_cvrq) {
                        if ((deviceid_pv <= pv_limit) && (adv->mock_cvrq >= roiq_thr)) {
                            adv->bes_effective_interaction = effective_type;
                            adv->bes_effective_interaction_time = effective_time;
                        }   
                    } else if (adv->enable_effective_interaction_ctrq) {
                        if ((deviceid_pv <= pv_limit) && (adv->ctrq >= roiq_thr)) {
                            adv->bes_effective_interaction = effective_type;
                            adv->bes_effective_interaction_time = effective_time;
                        }
                    } else {
                        if ((deviceid_pv <= pv_limit) && (adv->roiq >= roiq_thr)) {
                            adv->bes_effective_interaction = effective_type;
                            adv->bes_effective_interaction_time = effective_time;
                        }
                    }
                    CDEBUG_LOG("userid[%lu] unitid[%lu] effective_inter use_mockcvrq[%d] use_ctrq[%d], "
                            "appsid[%s] tu[%s] deviceid_pv[%lu] ctrq[%llu] roiq[%llu], mock_cvrq[%llu] "
                            "bes_effective_interaction[%u] with time[%u].",
                            adv->user_id, adv->unit_id, adv->enable_effective_interaction_ctrq, adv->enable_effective_interaction_mock_cvrq,
                            app_sid, tu, deviceid_pv, adv->ctrq, adv->roiq, adv->mock_cvrq,
                            adv->bes_effective_interaction, adv->bes_effective_interaction_time);
                }
                if (g_switches_on(enable_mock_time_in_mockq_on_shows)) {
                    adv->bes_effective_interaction_time = rand() % 5 + adv->mock_time_level * mock_time_bk_size + 1;
                    if (FLAGS_bda_test) {
                        adv->bes_effective_interaction_time = 21;
                    }
                    CDEBUG_LOG("userid[%lu] unitid[%lu] use mockq_time[%u] with mockq_bucket[%u].",
                        adv->user_id, adv->unit_id, adv->bes_effective_interaction_time, adv->mock_time_level);
                }
                
            } else {
                CDEBUG_LOG("adv[%llu] userid[%lu] unitid[%lu] appsid[%s] tu[%s] deviceid_pv[%lu] roiq[%llu] miss shows effective. "
                            , adv->idea_id, adv->user_id, adv->unit_id, app_sid, tu, deviceid_pv, adv->roiq);
            }
        }

        if (g_switches_on(enable_effective_click_defence)) {
            // effective_interaction_series
            // std::string time_series;
            const char* clk_defence_time;
            uint64_t q_thr;
            uint32_t effective_q_tag;
            uint32_t effective_defence_tag;
            // uint32_t effective_type;
            if (EffectiveClickDefenceTimeSeriesDict::seek_any(effective_keys, [&](const auto* item) {
                    pv_limit = item->pv_limit();
                    effective_q_tag = item->q_tag();
                    q_thr = item->q_thr();
                    clk_defence_time = item->time_series().c_str();
                    effective_defence_tag = item->effective_type();
                    return true;
                })
            ) {
                CDEBUG_LOG("hit effective_click_defence_dict, adv[%llu] appsid[%s] tu[%s] "
                    "q_thr[%llu] pv_limit[%lu] time_series[%s] allow_minintype[%u], q_tag[%u]", 
                    adv->unit_id, app_sid, tu, q_thr, pv_limit, clk_defence_time, adv->mining_type, effective_q_tag);
                if (adv->enable_effective_interaction_mock_cvrq || effective_q_tag == ESHOW_LEVEL_MOCKCVRQ) {
                    if ((deviceid_pv <= pv_limit) && (adv->mock_cvrq >= q_thr)) {
                        // adv->bes_effective_q_tag = ESHOW_LEVEL_MOCKCVRQ;
                        adv->effective_clk_defence_type = effective_defence_tag;
                        adv->effective_clk_defence_time = clk_defence_time;
                    }   
                } else if (adv->enable_effective_interaction_ctrq || effective_q_tag == ESHOW_LEVEL_CTRQ) {
                    if ((deviceid_pv <= pv_limit) && (adv->ctrq >= q_thr)) {
                        // adv->bes_effective_q_tag = ESHOW_LEVEL_CTRQ;
                        adv->effective_clk_defence_type = effective_defence_tag;
                        adv->effective_clk_defence_time = clk_defence_time;
                    }
                } else if (effective_q_tag == ESHOW_LEVEL_ROIQ){
                    if ((deviceid_pv <= pv_limit) && (adv->roiq >= q_thr)) {
                        // adv->bes_effective_q_tag = ESHOW_LEVEL_ROIQ;
                        adv->effective_clk_defence_type = effective_defence_tag;
                        adv->effective_clk_defence_time = clk_defence_time;
                    }
                } else {
                    CDEBUG_LOG("userid[%llu] unitid[%llu] effective_time_series q_tag wrong.", 
                        adv->user_id, adv->unit_id);
                }
            }
        } 

        if (g_switches_on(enable_asn_expand)) {
            if ((adv->bes_effective_interaction & SHOWS_EFFECTIVE_LEVEL) > 0) {
                std::tuple<const char*, uint32_t, int32_t> keys[] = {
                    {tu, adv->user_id, adv->mining_type},
                    {tu, adv->user_id, -1},
                    {tu, 0, adv->mining_type},
                    {app_sid, adv->user_id, adv->mining_type},
                    {app_sid, adv->user_id, -1},
                    {app_sid, 0, adv->mining_type},
                };

                if (ExpandAsnApproveDict::seek_any(keys)) {
                    adv->enable_asn_expand = true;
                    CDEBUG_LOG("userid[%u] hit expand asn", adv->user_id);
                }
            }
        }

        // eshow level with time_series
        if (g_switches_on(enable_effectvie_interaction_time_series)) {
            if (adv->bes_effective_q_tag || (g_switches_on(effective_interaction_on_shows) && adv->bes_effective_interaction == SHOWS_EFFECTIVE_LEVEL)) {
                CDEBUG_LOG("user[%lu] unitid[%lu] bes_effective_q_tag[%u] with shows level.",
                    adv->user_id, adv->unit_id, adv->bes_effective_q_tag);
                if (g_switches_on(enable_shows_click_defence)) {
                    adv->bes_effective_interaction = adv->bes_effective_interaction | adv->effective_clk_defence_type;
                    adv->effective_interaction_time_series.append("_").append(adv->effective_clk_defence_time);
                    CDEBUG_LOG("adv[%llu] appsid[%s] tu[%s] hit effective_click_defence, bes_effective_interaction[%u], time_series[%s].",
                        adv->unit_id, app_sid, tu, adv->bes_effective_interaction, adv->effective_interaction_time_series.c_str());
                }
                continue;
            }

            // effective_interaction_series
            std::string time_series;
            uint64_t q_thr;
            uint32_t effective_time;
            uint32_t effective_q_tag;

            if (EffectiveInteractionTimeSeriesDict::seek_any(effective_keys, [&](const auto* item) {
                if ((item->q_thr() >= 0) && (item->pv_limit() >= 0)) {
                    effective_q_tag = item->q_tag();
                    q_thr = item->q_thr();
                    pv_limit = item->pv_limit();
                    time_series = item->time_series().c_str();
                    return true;
                } else {
                    return false;
                }})
            ) {
                CDEBUG_LOG("hit effective_interaction_time_series, adv[%llu] appsid[%s] tu[%s] "
                    "q_thr[%llu] pv_limit[%lu] time_series[%s] allow_minintype[%u], q_tag[%u]", 
                    adv->unit_id, app_sid, tu, q_thr, pv_limit, time_series.c_str(), adv->mining_type, effective_q_tag);
                if (g_switches_on(effectvie_interaction_append_mock_cvrq)) {
                    if (adv->enable_effective_interaction_mock_cvrq || effective_q_tag == ESHOW_LEVEL_MOCKCVRQ) {
                        if ((deviceid_pv <= pv_limit) && (adv->mock_cvrq >= q_thr)) {
                            adv->bes_effective_q_tag = ESHOW_LEVEL_MOCKCVRQ;
                            adv->bes_effective_interaction = 1;
                            adv->effective_interaction_time_series = time_series;
                        }   
                    } else if (adv->enable_effective_interaction_ctrq || effective_q_tag == ESHOW_LEVEL_CTRQ) {
                        if ((deviceid_pv <= pv_limit) && (adv->ctrq >= q_thr)) {
                            adv->bes_effective_q_tag = ESHOW_LEVEL_CTRQ;
                            adv->bes_effective_interaction = 1;
                            adv->effective_interaction_time_series = time_series;
                        }
                    } else if (effective_q_tag == ESHOW_LEVEL_ROIQ){
                        if ((deviceid_pv <= pv_limit) && (adv->roiq >= q_thr)) {
                            adv->bes_effective_q_tag = ESHOW_LEVEL_ROIQ;
                            adv->bes_effective_interaction = 1;
                            adv->effective_interaction_time_series = time_series;
                        }
                    } else {
                        CDEBUG_LOG("userid[%llu] unitid[%llu] effective_time_series qtag[%u] wrong.", 
                            adv->user_id, adv->unit_id, effective_q_tag);
                    }
                } 
                CDEBUG_LOG("userid[%lu] unitid[%lu] effective_inter use_mockcvrq[%d] use_ctrq[%d], "
                        "appsid[%s] tu[%s] deviceid_pv[%lu] ctrq[%llu] roiq[%llu], mock_cvrq[%llu] "
                        "bes_effective_interaction[%u] with time_series[%s].",
                        adv->user_id, adv->unit_id, adv->enable_effective_interaction_mock_cvrq, adv->enable_effective_interaction_ctrq,
                        app_sid, tu, deviceid_pv, adv->ctrq, adv->roiq, adv->mock_cvrq,
                        adv->bes_effective_interaction, adv->effective_interaction_time_series.c_str());
            } else  {
                if (EffectiveInteractionTimeDict::seek_any(effective_keys, [&](const auto* item) {
                        if ((item->roiq_thr() >= 0) && (item->pv_limit() >= 0)) {
                            q_thr = item->roiq_thr();
                            pv_limit = item->pv_limit();
                            effective_time = item->effective_time();
                            return true;
                        } else {
                            return false;
                        }})) {
                    CDEBUG_LOG("hit effective_interaction_time_dict, adv[%llu] appsid[%s] tu[%s] "
                            "q_thr[%llu] pv_limit[%lu] time[%u] allow_minintype[%u]", 
                            adv->unit_id, app_sid, tu, q_thr, pv_limit, effective_time, adv->mining_type);

                    if (g_switches_on(effectvie_interaction_append_mock_cvrq)) {
                        if (adv->enable_effective_interaction_mock_cvrq) {
                            if ((deviceid_pv <= pv_limit) && (adv->mock_cvrq >= q_thr)) {
                                adv->bes_effective_interaction = 1;
                                adv->bes_effective_interaction_time = effective_time;
                            }   
                        } else if (adv->enable_effective_interaction_ctrq) {
                            if ((deviceid_pv <= pv_limit) && (adv->ctrq >= q_thr)) {
                                adv->bes_effective_interaction = 1;
                                adv->bes_effective_interaction_time = effective_time;
                            }
                        } else {
                            if ((deviceid_pv <= pv_limit) && (adv->roiq >= q_thr)) {
                                adv->bes_effective_interaction = 1;
                                adv->bes_effective_interaction_time = effective_time;
                            }
                        }
                    } 
                    CDEBUG_LOG("userid[%lu] unitid[%lu] effective_inter use_mockcvrq[%d] use_ctrq[%d], "
                                "appsid[%s] tu[%s] deviceid_pv[%lu] ctrq[%llu] roiq[%llu], mock_cvrq[%llu] "
                                "bes_effective_interaction[%u] with time[%u].",
                                adv->user_id, adv->unit_id, adv->enable_effective_interaction_mock_cvrq, adv->enable_effective_interaction_ctrq,
                                app_sid, tu, deviceid_pv, adv->ctrq, adv->roiq, adv->mock_cvrq,
                                adv->bes_effective_interaction, adv->bes_effective_interaction_time); 
                    if (g_switches_on(enable_mock_time_in_mockq)) {
                        adv->bes_effective_interaction_time = rand() % 5 + adv->mock_time_level * mock_time_bk_size + 1;
                        if (FLAGS_bda_test) {
                            adv->bes_effective_interaction_time = 21;
                        }
                        CDEBUG_LOG("userid[%lu] unitid[%lu] use mockq_time[%u] with mockq_bucket[%u].",
                            adv->user_id, adv->unit_id, adv->bes_effective_interaction_time, adv->mock_time_level);
                    }
                }
            }
            CDEBUG_LOG("userid[%lu] unitid[%lu] effective_inter use_mockcvrq[%d] use_ctrq[%d], "
                    "appsid[%s] tu[%s] deviceid_pv[%lu] ctrq[%llu] roiq[%llu], mock_cvrq[%llu] "
                    "bes_effective_interaction[%u] with time[%u], time_series[%s].",
                    adv->user_id, adv->unit_id, adv->enable_effective_interaction_mock_cvrq, adv->enable_effective_interaction_ctrq,
                    app_sid, tu, deviceid_pv, adv->ctrq, adv->roiq, adv->mock_cvrq,
                    adv->bes_effective_interaction, adv->bes_effective_interaction_time, adv->effective_interaction_time_series.c_str());
                    
        } else {
            if (g_switches_on(bes_effective_inter_time_append)) {
                // shows skip eshow
                if (g_switches_on(effective_interaction_on_shows) && adv->bes_effective_interaction == SHOWS_EFFECTIVE_LEVEL) {
                    CDEBUG_LOG("userid[%lu] unitid[%lu] bes_effective_interaction[%u] hit shows level.", 
                        adv->user_id, adv->unit_id, adv->bes_effective_interaction);
                    if (g_switches_on(enable_shows_click_defence)) {
                        adv->bes_effective_interaction = adv->bes_effective_interaction | adv->effective_clk_defence_type;
                        adv->effective_interaction_time_series.append("_").append(adv->effective_clk_defence_time);
                        CDEBUG_LOG("adv[%llu] appsid[%s] tu[%s] hit effective_click_defence, bes_effective_interaction[%u], time_series[%s].",
                            adv->unit_id, app_sid, tu, adv->bes_effective_interaction, adv->effective_interaction_time_series.c_str());
                    }
                    continue;
                }
                uint32_t effective_time = 0;
                std::tuple<uint32_t, uint64_t, const char*, uint32_t> keys[] = {
                    {FEEDBACK_UNIT_TAG, adv->unit_id, tu, adv->mining_type},
                    {FEEDBACK_UNIT_TAG, adv->unit_id, tu, 0},
                    {FEEDBACK_UNIT_TAG, adv->unit_id, app_sid, adv->mining_type},
                    {FEEDBACK_UNIT_TAG, adv->unit_id, app_sid, 0},
                    {FEEDBACK_UNIT_TAG, adv->unit_id, "*", adv->mining_type},
                    {FEEDBACK_UNIT_TAG, adv->unit_id, "*", 0},
                    {FEEDBACK_USER_TAG, adv->user_id, tu, adv->mining_type},
                    {FEEDBACK_USER_TAG, adv->user_id, tu, 0},
                    {FEEDBACK_USER_TAG, adv->user_id, app_sid, adv->mining_type},
                    {FEEDBACK_USER_TAG, adv->user_id, app_sid, 0},
                    {FEEDBACK_USER_TAG, adv->user_id, "*", adv->mining_type},
                    {FEEDBACK_USER_TAG, adv->user_id, "*", 0},
                };
                if (EffectiveInteractionTimeDict::seek_any(keys, [&](const auto* item) {
                        if (g_switches_on(fix_effective_interaction_on_shows)) {
                            roiq_thr = item->roiq_thr();
                            pv_limit = item->pv_limit();
                            effective_time = item->effective_time();
                            return true;
                        } else {
                            if ((item->roiq_thr() > 0) && (item->pv_limit() > 0)) {
                                roiq_thr = item->roiq_thr();
                                pv_limit = item->pv_limit();
                                effective_time = item->effective_time();
                                return true;
                            } else {
                                return false;
                            }
                        }
                    })) {
                    CDEBUG_LOG("hit effective_interaction_time_dict, adv[%llu] appsid[%s] tu[%s] "
                            "roiq_thr[%llu] pv_limit[%lu] time[%u] allow_minintype[%u]", 
                            adv->unit_id, app_sid, tu, roiq_thr, pv_limit, effective_time, adv->mining_type);

                    if (g_switches_on(effectvie_interaction_append_mock_cvrq)) {
                        if (adv->enable_effective_interaction_mock_cvrq) {
                            if ((deviceid_pv <= pv_limit) && (adv->mock_cvrq >= roiq_thr)) {
                                adv->bes_effective_interaction = 1;
                                adv->bes_effective_interaction_time = effective_time;
                            }   
                        } else if (adv->enable_effective_interaction_ctrq) {
                            if ((deviceid_pv <= pv_limit) && (adv->ctrq >= roiq_thr)) {
                                adv->bes_effective_interaction = 1;
                                adv->bes_effective_interaction_time = effective_time;
                            }
                        } else {
                            if ((deviceid_pv <= pv_limit) && (adv->roiq >= roiq_thr)) {
                                adv->bes_effective_interaction = 1;
                                adv->bes_effective_interaction_time = effective_time;
                            }
                        }
                        CDEBUG_LOG("userid[%lu] unitid[%lu] effective_inter use_mockcvrq[%d] use_ctrq[%d], "
                                "appsid[%s] tu[%s] deviceid_pv[%lu] ctrq[%llu] roiq[%llu], mock_cvrq[%llu] "
                                "bes_effective_interaction[%u] with time[%u].",
                                adv->user_id, adv->unit_id, adv->enable_effective_interaction_mock_cvrq, adv->enable_effective_interaction_ctrq,
                                app_sid, tu, deviceid_pv, adv->ctrq, adv->roiq, adv->mock_cvrq,
                                adv->bes_effective_interaction, adv->bes_effective_interaction_time);
                    } 
                    if (g_switches_on(enable_mock_time_in_mockq)) {
                        adv->bes_effective_interaction_time = rand() % 5 + adv->mock_time_level * mock_time_bk_size + 1;
                        if (FLAGS_bda_test) {
                            adv->bes_effective_interaction_time = 21;
                        }
                        CDEBUG_LOG("userid[%lu] unitid[%lu] use mockq_time[%u] with mockq_bucket[%u].",
                            adv->user_id, adv->unit_id, adv->bes_effective_interaction_time, adv->mock_time_level);
                    }
                } else {
                    CDEBUG_LOG("miss effective_interaction_time_dict, adv[%llu] appsid[%s] tu[%s]",
                            adv->unit_id, app_sid, tu);
                }
                
            } 
        }

        if (g_switches_on(enable_effective_click_defence)) {
            adv->bes_effective_interaction = adv->bes_effective_interaction | adv->effective_clk_defence_type;
            adv->effective_interaction_time_series.append("_").append(adv->effective_clk_defence_time);
            CDEBUG_LOG("adv[%llu] appsid[%s] tu[%s] hit effective_click_defence, bes_effective_interaction[%u], time_series[%s].",
                adv->unit_id, app_sid, tu, adv->bes_effective_interaction, adv->effective_interaction_time_series.c_str());
        }

    }

    return 0;
}

#define ADV_PERSUIT_TAG(comp_level, persuit_level) \
    do { \
        if (td._pv_mt_comp_whitelist || !td._pv_mt_comp_blacklist) { \
            adv->mt_comp_level = comp_level; \
            if (g_switches_on(enable_boost_type_bit)) { \
                CDEBUG_LOG("persuit_mt_comp was bes_support_type_new[%u] bes_boost_type[%u] before update", adv->bes_support_type_new, adv->bes_boost_info.bes_boost_type); \
                adv->bes_support_type_new = adv->bes_support_type_new | BES_BOOST_TYPE_BIT(BES_BOOST_MT_COMP_BIT); \
                adv->bes_boost_info.bes_boost_type = adv->bes_boost_info.bes_boost_type | BES_BOOST_TYPE_BIT(BES_BOOST_MT_COMP_BIT); \
                CDEBUG_LOG("persuit_mt_comp was bes_support_type_new[%u] bes_boost_type[%u] after update", adv->bes_support_type_new, adv->bes_boost_info.bes_boost_type); \
            } \
        } \
        td._bes_pv_need_strong_support = true; \
        td._bes_pv_support_sort_target = BesSupportCtrMax; \
        adv->is_need_strong_support = true; \
        adv->bes_support_type_new = adv->bes_support_type_new | BES_BOOST_TYPE_BIT(BES_BOOST_REMARK_BIT); \
        adv->bes_boost_info.bes_boost_type = \
            adv->bes_boost_info.bes_boost_type | BES_BOOST_TYPE_BIT(BES_BOOST_REMARK_BIT); \
        adv->bes_boost_info.is_bes_boost_adv = true; \
        adv->persuit_comp_level = persuit_level; \
        td._is_use_persuit_comp = persuit_level; \
    } while(0)

char PERSUIT_USERID_WHITELIST[] = "persuit_userid_whitelist";
int persuit_comp_set_status(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((q_ctx != NULL && advlist != NULL && params != NULL), -1, "q_ctx or advlist or params is null");

    if (advlist->empty()) {
        CDEBUG_LOG("advlist is empty");
        return 0;
    }
    ThreadData& td = TD(q_ctx);
    uint32_t cmatch = td.aspreq_data.cmatch[0];
    const char* app_sid = td.aspreq_data.chargelog[0].app_sid;
    const char* tu = td.aspreq_data.chargelog[0].tu;
    const int64_t persuit_mobads_timestamp_gap_limit = PD()->global_params_conf->persuit_mobads_timestamp_gap_limit();
    const int64_t persuit_compet_timestamp_gap_limit = PD()->global_params_conf->persuit_compet_timestamp_gap_limit();
    const std::string& mobads_status_high_level_list = PD()->global_params_conf->mobads_status_high_level_list();
    const std::string& mobads_status_low_level_list = PD()->global_params_conf->mobads_status_low_level_list();
    const std::string& persuit_trans_type_list = PD()->global_params_conf->persuit_trans_type_list();

    // high_level
    std::set<std::string> mobads_status_high_level_set;
    mobads_status_high_level_set.clear();
    parse_string_into_string_set(mobads_status_high_level_list, mobads_status_high_level_set);
    std::unordered_set<std::string> high_level_pkg_name_set;
    high_level_pkg_name_set.clear();

    // low_level
    std::set<std::string> mobads_status_low_level_set;
    mobads_status_low_level_set.clear();
    parse_string_into_string_set(mobads_status_low_level_list, mobads_status_low_level_set);
    std::unordered_set<std::string> low_level_pkg_name_set;
    low_level_pkg_name_set.clear();

    // trans_type
    std::set<uint32_t> persuit_trans_type_set;
    persuit_trans_type_set.clear();
    parse_string_into_uint_set(persuit_trans_type_list, persuit_trans_type_set);

    time_t now = time(0);
    if (FLAGS_bda_test) {
        now = 1684742400;  //2023/5/22 16:00:00  beijing
    }

    uint32_t pursuit_mobads_vec_size = td.aspreq_data.pursuit_mobads_vec.size();
    uint32_t td_flag = 0;  // check td mobads status
    if (pursuit_mobads_vec_size > 0) {
        for (uint32_t i = 0; i < pursuit_mobads_vec_size; ++i) {
            uint64_t mobads_timestamp = td.aspreq_data.pursuit_mobads_vec[i].mobads_timestamp;
            const std::string& mobads_status = td.aspreq_data.pursuit_mobads_vec[i].mobads_status;
            const std::string& mobads_pkg_name = td.aspreq_data.pursuit_mobads_vec[i].mobads_pkg_name;
            int64_t timestamp_delta = 0;
            if (g_switches_on(fix_persuit_mobads_timestamp)) {
                timestamp_delta = now - static_cast<uint64_t>(mobads_timestamp / 1000);
                CDEBUG_LOG("after fix now[%llu], mobads_timestamp[%llu], timestamp_delta is [%llu]",
                    now, mobads_timestamp, timestamp_delta);
            } else {
                timestamp_delta = now - mobads_timestamp;
            }
            // check timestamp
            if ((timestamp_delta > persuit_mobads_timestamp_gap_limit) || (timestamp_delta < 0)) {
                CDEBUG_LOG("pursuit_mobads timestamp_delta[%lu] is beyond timestamp_gap_limit[%lu]",
                        timestamp_delta, persuit_mobads_timestamp_gap_limit);
                continue;
            }

            // check status
            if (mobads_status_high_level_set.find(mobads_status) != mobads_status_high_level_set.end()){
                CDEBUG_LOG("cur mobads_status[%s] hit mobads_status_high_level_set", mobads_status.c_str());
                high_level_pkg_name_set.insert(mobads_pkg_name);
                td_flag = 1;
            } else if (mobads_status_low_level_set.find(mobads_status) != mobads_status_low_level_set.end()) {
                CDEBUG_LOG("cur mobads_status[%s] hit mobads_status_low_level_set", mobads_status.c_str());
                low_level_pkg_name_set.insert(mobads_pkg_name);
                td_flag = 1;
            }
        }
    }

    if (td_flag) {
        std::vector<advt_data_t*> persuit_mobads_high_advlist;  // mobads high level houxuan list
        persuit_mobads_high_advlist.reserve(advlist->size());
        persuit_mobads_high_advlist.clear();
        std::vector<advt_data_t*> persuit_mobads_low_advlist;   // mobads low level houxuan list
        persuit_mobads_low_advlist.reserve(advlist->size());
        persuit_mobads_low_advlist.clear();
        uint32_t high_flag = 0;  // check the high level
        uint32_t low_flag = 0;   // check the low level

        for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
            advt_data_t* adv = *iter;
            CHECK_STAT(adv != NULL, -1, "adv is null");
            // check the transtype
            if (persuit_trans_type_set.find(adv->trans_type) == persuit_trans_type_set.end()) {
                CDEBUG_LOG("cur user_id[%llu] trans_type[%lu] not in persuit_trans_type_set",
                        adv->user_id, adv->trans_type);
                continue;
            }

            // check userid whitelist
            uint64_t user_id = (uint64_t)adv->user_id;
            std::tuple<uint64_t, uint32_t, const char*, const char*> keys[] = 
            {
                {user_id, cmatch, app_sid, tu},
                {user_id, cmatch, app_sid, "*"},
                {user_id, cmatch, "*", "*"},
                {user_id, 0, "*", "*"},
            };
            if (PersuitUseridWhitelist::seek_any(keys, [&](const auto* item) {
                        adv->mt_comp_level_tmp = item->mt_comp_level();
                        return true;
                        })
               ){
                CDEBUG_LOG("cur user_id[%llu] is in persuit_userid_whitelist", user_id);
            } else {
                CDEBUG_LOG("cur user_id[%llu] not in persuit_userid_whitelist", user_id);
                continue;
            }

            // add high/low advlist
            if (high_level_pkg_name_set.find(adv->apk_name) != high_level_pkg_name_set.end()) {
                CDEBUG_LOG("cur apk_name[%s] hit high_level_pkg_name_set", adv->apk_name.c_str());
                high_flag = 1;
                persuit_mobads_high_advlist.emplace_back(adv);
            } else if (low_level_pkg_name_set.find(adv->apk_name) != low_level_pkg_name_set.end()) {
                CDEBUG_LOG("cur apk_name[%s] hit low_level_pkg_name_set", adv->apk_name.c_str());
                low_flag = 1;
                persuit_mobads_low_advlist.emplace_back(adv);
            }
        }

        // add adv persuit tag
        if (high_flag == 1){   // high level
            for (auto iter = persuit_mobads_high_advlist.begin(); 
                    iter != persuit_mobads_high_advlist.end(); ++iter) {
                advt_data_t* adv = *iter;
                ADV_PERSUIT_TAG(adv->mt_comp_level_tmp, 3);
                CDEBUG_LOG("Execute persuit_mobads_high_level on user_id[%lu]", adv->user_id);
            }
        } else if (low_flag == 1){   // low level
            for (auto iter = persuit_mobads_low_advlist.begin();
                    iter != persuit_mobads_low_advlist.end(); ++iter) {
                advt_data_t* adv = *iter;
                ADV_PERSUIT_TAG(adv->mt_comp_level_tmp, 2);
                CDEBUG_LOG("Execute persuit_mobads_low_level on user_id[%lu]", adv->user_id);
            }
        }
    }

    // if mobads is tagged, abandon compet
    if ((td._is_use_persuit_comp == 3) || (td._is_use_persuit_comp == 2)){
        CDEBUG_LOG("Execute persuit_mobads, abandon pursuit_compet");
        return 0;
    } 

    uint32_t pursuit_compet_vec_size = td.aspreq_data.pursuit_compet_vec.size();
    std::unordered_set<std::string> compet_pkg_name_set;
    compet_pkg_name_set.clear();

    uint32_t hit_flag = 0;
    if (pursuit_compet_vec_size > 0) {
        for (uint32_t i = 0; i < pursuit_compet_vec_size; ++i) {
            uint64_t compet_timestamp = td.aspreq_data.pursuit_compet_vec[i].compet_timestamp;
            int32_t compet_is_install = td.aspreq_data.pursuit_compet_vec[i].compet_is_install;
            const std::string& compet_pkg_name = td.aspreq_data.pursuit_compet_vec[i].compet_pkg_name;
            int64_t timestamp_delta = now - compet_timestamp;

            // check timestamp
            if ((timestamp_delta > persuit_compet_timestamp_gap_limit) || (timestamp_delta < 0)) {
                CDEBUG_LOG("pursuit_compet timestamp_delta[%lu] is beyond timestamp_gap_limit[%lu]",
                        timestamp_delta, persuit_compet_timestamp_gap_limit);
                continue;
            }

            // check is_install
            if (compet_is_install == 0){
                compet_pkg_name_set.insert(compet_pkg_name);
                hit_flag = 1;
            }
        }
    }

    if (hit_flag) {
        for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
            advt_data_t* adv = *iter;
            CHECK_STAT(adv != NULL, -1, "adv is null");

            // check trans_type
            if (persuit_trans_type_set.find(adv->trans_type) == persuit_trans_type_set.end()) {
                CDEBUG_LOG("cur user_id[%llu] trans_type[%lu] not in persuit_trans_type_set",
                        adv->user_id, adv->trans_type);
                continue;
            }

            // check userid whitelist
            uint64_t user_id = (uint64_t)adv->user_id;
            std::tuple<uint64_t, uint32_t, const char*, const char*> keys[] = 
            {
                {user_id, cmatch, app_sid, tu},
                {user_id, cmatch, app_sid, "*"},
                {user_id, cmatch, "*", "*"},
                {user_id, 0, "*", "*"},
            };
            if (PersuitUseridWhitelist::seek_any(keys, [&](const auto* item) {
                        adv->mt_comp_level_tmp = item->mt_comp_level();
                        return true;
                        })
               ){
                CDEBUG_LOG("cur user_id[%llu] is in persuit_userid_whitelist", user_id);
            } else {
                CDEBUG_LOG("cur user_id[%llu] not in persuit_userid_whitelist", user_id);
                continue;
            }

            // add persuit tags
            if (compet_pkg_name_set.find(adv->apk_name) != compet_pkg_name_set.end()) {
                CDEBUG_LOG("cur apk_name[%s] hit compet_pkg_name_set", adv->apk_name.c_str());
                ADV_PERSUIT_TAG(adv->mt_comp_level_tmp, 1);
                CDEBUG_LOG("Execute persuit_compet on user_id[%lu]", adv->user_id);
            }
        }
    }
    return 0;
}
#undef ADV_PERSUIT_TAG


char VIDEOFEEDASQ_HISTORY_Q_VALUE[] = "videofeedasq_history_q_value";
int feedasq_support_with_historyq(
        QueryContext* q_ctx,
        uint64_t gid,
        const PluginParams* params,
        adv_list_t* advlist,
        void* extra_params, int run_level) {
    CHECK_STAT((q_ctx != NULL && PD() != NULL), -1, "q_ctx or PD is null");
    CHECK_STAT((advlist != NULL && params != NULL),
            -1, "advlist or params is null");
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    CHECK_STAT(aspreq_data.src_num >= 1, -1, "src_num is invalid");
    ThreadData& td = TD(q_ctx);
    float asq_w_max_upper_bound = params->asq_w_max_upper_bound();
    float asq_w_max_lower_bound = params->asq_w_max_lower_bound();
    float asq_w_min_upper_bound = params->asq_w_min_upper_bound();
    float asq_w_min_lower_bound = params->asq_w_min_lower_bound();
    float asq_diff_upper_bound = params->asq_diff_upper_bound();
    float asq_diff_lower_bound = params->asq_diff_lower_bound();

    for (iterator iter = advlist->begin(); iter != advlist->end(); ++iter) {
        advt_data_t* adv = *iter;
        CHECK_STAT((adv != NULL), -1, "adv is null");
        const std::string& feedasq_with_historyq_transtype_list = PD()->global_params_conf->feedasq_with_historyq_transtype_list();
        if (!is_src_in_config(feedasq_with_historyq_transtype_list, adv->trans_type)) {
            CDEBUG_LOG("adv[%lu] not hit feedasq_support_with_historyq trans_type[%u]", adv->unit_id, adv->trans_type);
            continue;
        }
        const feed::feedas::new_dict::z::VideofeedasqHistoryQValue::V* result_ptr = NULL;
        bool hint_flag = false;
        const std::string& cmatch_id = std::to_string(td.aspreq_data.cmatch[0]);
        const std::string& unit_id = std::to_string(adv->unit_id);
        const std::string& user_id = std::to_string(adv->user_id);
        const std::string& entity_id_new = std::to_string(adv->entity_id_new);
        if ((result_ptr = VideofeedasqHistoryQValue::seek(UNITID_CMATCH_DIM_NEW, (unit_id + "_" + cmatch_id).c_str())) != NULL) {
            hint_flag = true;
        } else if ((result_ptr = VideofeedasqHistoryQValue::seek(USERID_CMATCH_DIM_NEW, (user_id + "_" + cmatch_id).c_str())) != NULL) {
            hint_flag = true;
        } else if ((result_ptr = VideofeedasqHistoryQValue::seek(BRAND_CMATCH_DIM_NEW, (adv->brand + "_" + cmatch_id).c_str())) != NULL) {
            hint_flag = true;
        } else if ((result_ptr = VideofeedasqHistoryQValue::seek(ENTITY_CMATCH_DIM_NEW, (entity_id_new + "_" + cmatch_id).c_str())) != NULL) {
            hint_flag = true;
        } else if ((result_ptr = VideofeedasqHistoryQValue::seek(UNITID_DIM_NEW, unit_id.c_str())) != NULL) {
            hint_flag = true;
        } else if ((result_ptr = VideofeedasqHistoryQValue::seek(USERID_DIM_NEW, user_id.c_str())) != NULL) {
            hint_flag = true;
        } else if ((result_ptr = VideofeedasqHistoryQValue::seek(BRAND_DIM_NEW, adv->brand.c_str())) != NULL) {
            hint_flag = true;
        } else if ((result_ptr = VideofeedasqHistoryQValue::seek(ENTITY_DIM_NEW, entity_id_new.c_str())) != NULL) {
            hint_flag = true;
        }
        if (hint_flag && result_ptr) {
            uint32_t history_videofeedasq = result_ptr->history_q_val();
            float right_slope = result_ptr->right_slope();
            float left_slope = result_ptr->left_slope();
            float asq_w_max = result_ptr->asq_w_max();
            float asq_w_min = result_ptr->asq_w_min();
            asq_w_max = max(min(asq_w_max, asq_w_max_upper_bound), asq_w_max_lower_bound);
            asq_w_min = max(min(asq_w_min, asq_w_min_upper_bound), asq_w_min_lower_bound);
            if (history_videofeedasq <= 0) {
                CDEBUG_LOG("feedasq_support_with_historyq adv[%lu] history_q_val is not valid", adv->unit_id);
                continue;
            }
            float diff = 1.0 * adv->ctrq / history_videofeedasq - 1.0f;
            diff = max(min(diff, asq_diff_upper_bound), asq_diff_lower_bound);
            float videofeedasq_w = diff * (diff > 0.0f ? right_slope : left_slope) + 1.0f;
            videofeedasq_w = max(min(videofeedasq_w, asq_w_max), asq_w_min);
            CDEBUG_LOG("feedasq_support_with_historyq adv[%lu] ori ctrq[%u]", adv->unit_id, adv->ctrq);
            adv->ctrq = min(static_cast<uint32_t>(adv->ctrq * videofeedasq_w), Q_FACTOR);
            CDEBUG_LOG("after feedasq_support_with_historyq: adv[%lu], ctrq[%u], videofeedasq_w[%.2f]", adv->unit_id, adv->ctrq, videofeedasq_w);
        }
    }
    return 0;
}

REGISTER_PLUGIN_FUNCTION(mt_revise_multi_src)
REGISTER_PLUGIN_FUNCTION(set_status_mul_src)
REGISTER_PLUGIN_FUNCTION(pv_dedup)
REGISTER_PLUGIN_FUNCTION(transfer_ratio)
REGISTER_PLUGIN_FUNCTION(set_thr_ratio)
REGISTER_PLUGIN_FUNCTION(set_thr_ratio_cpm_adv)
REGISTER_PLUGIN_FUNCTION(andersen_style_transfer)
REGISTER_PLUGIN_FUNCTION(select_mining_type)
REGISTER_PLUGIN_FUNCTION(set_ocpc_to_ocpm_mul_src)
REGISTER_PLUGIN_FUNCTION(bes_coldboot_adv_quit)
REGISTER_PLUGIN_FUNCTION(bes_adjust_for_sort)
REGISTER_PLUGIN_FUNCTION(select_idea_srcid)
REGISTER_PLUGIN_FUNCTION(kan_ocpcfeedback_reach_adjust_coe)
REGISTER_PLUGIN_FUNCTION(set_ad_candidate_info)
REGISTER_PLUGIN_FUNCTION(set_video_coldboot_support)
REGISTER_PLUGIN_FUNCTION(bes_boost_exit)
REGISTER_PLUGIN_FUNCTION(bes_boost_set_status_new)
REGISTER_PLUGIN_FUNCTION(bes_boost_cpm_support)
REGISTER_PLUGIN_FUNCTION(set_haokan_long_play_floor_control)
REGISTER_PLUGIN_FUNCTION(live_ctrq_with_assistq)
REGISTER_PLUGIN_FUNCTION(feedasq_support_with_historyq)
REGISTER_PLUGIN_FUNCTION(bes_adcpm_set_status)
REGISTER_PLUGIN_FUNCTION(set_bes_rta_adjust_ratio)
REGISTER_PLUGIN_FUNCTION(bes_boost_feedback)
REGISTER_PLUGIN_FUNCTION(set_tu_userid_q_bucket)
REGISTER_PLUGIN_FUNCTION(mt_comp_set_status)
REGISTER_PLUGIN_FUNCTION(cal_mock_cvrq)
REGISTER_PLUGIN_FUNCTION(effective_interaction_set_status)
REGISTER_PLUGIN_FUNCTION(persuit_comp_set_status)
    
}//feedas
}//feed
