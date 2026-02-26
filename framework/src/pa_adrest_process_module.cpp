#include <boost/preprocessor/repetition/repeat.hpp> 
#include <base/strings/string_util.h>
#include <base/string_splitter.h>
#include "feedas_thread_data.h"
#include "data_manager_module.h"
#include "pa_adrest_process_module.h"
#include "req_process_module.h"
#include "upin_process_module.h"
#include "pa_pre_process_module.h"
#include "pa_bdrp_process_module.h"
#include "feedproxy_process_module.h"
#include "feedas_ubmonitor.h"
#include "feedas_gflags.h"
#include "feedas_defines.h"
#include "feedas_process_data.h"
#include "feedas_debugpf_api.h"
#include "feedas_fengsui.h"
#include "feedas_utils.h"
#include "feedas_lib_md5.h"
#include <algorithm>
#include <cmath>
#include <time.h>
#include <sys/time.h>
#include <xbuiltin/DictV2.h>
#include "maps.h"
#include "data_prepare.h"
#include "select_tool.h"
#include "store_comp_mt_render.h"
#include "feed_traffic.pb.h"
#include "pa_dict.pb.h"

#define MOD_NAME "PaAdrestProcessModule"

namespace feed {
namespace feedas {

MODULE_REGISTER(PaAdrestProcessModule);

using im::remix::remix_ret_t;
using im::remix::REMIX_GO_ON;
using im::remix::REMIX_ERROR;
using im::remix::Environment;
using im::remix::QueryContext;

char PA_FIELD_CHECK_DICT[] = "pa_field_check_dict";
char PA_MT_TRANS_MATERIAL_EX_DICT[] = "pa_mt_trans_material_ex_dict";
char PA_MT_TRANS_MATERIAL_DICT[] = "pa_mt_trans_material_dict";
char PA_IDEA_DYNC_TITLE_CONF_DICT[] = "pa_idea_dync_title_conf_dict";
char PA_IDEA_DYNC_TITLE_DICT[] = "pa_idea_dync_title_dict";
char PA_IMAGE_SERVICE_WHITELIST[] = "pa_image_service_whitelist";
char PA_MT_AUTO_CONVERT[] = "pa_mt_auto_convert";
char PA_MT_AUTO_CONVERT_V2[] = "pa_mt_auto_convert_v2";
char PA_MT_AUTO_CONVERT_VERSION[] = "pa_mt_auto_convert_version";
char PA_VIDEO_CMATCH_DURATION_LIMIT[] = "pa_video_cmatch_duration_limit";
char PA_PROD_NAME_HARD_VERIFY[] = "pa_prod_name_hard_verify";
char PA_PROD_OPT_REPLACE_INFO_DICT[] = "pa_prod_opt_replace_info";
char PA_TITLE_CHECK_REPLACE[] = "pa_title_check_replace";
char PA_IMAGE_ALGO_DICT[] = "pa_image_algo_dict";
char PA_IMAGE_USER_MT_ALGO_DICT[] = "pa_image_user_mt_algo_dict";
char PA_MT_TRANS_BLACK_DICT[] = "pa_mt_trans_black_dict";
char PA_IDEA_DYNC_TITLE_AD_WHITELIST[] = "pa_idea_dync_title_ad_whitelist";
char PA_IDEA_DYNC_TITLE_FULL_FLOW[] = "pa_idea_dync_title_full_flow";
char PA_MULTI_PROD_ONE_IMG_WHITE[] = "pa_multi_prod_one_img_white";
char PA_DEEPLINK_PKG_DICT_V2[] = "pa_deeplink_pkg_dict_v2";
char PA_IDEA_HUITU_VIDEO_DICT[] = "pa_idea_huitu_video_dict";
char PA_IDEA_HUISHI_VIDEO_DICT[] = "pa_idea_huishi_video_dict";
char PA_CUSTOMIZED_IDEA_MATERIAL[] = "pa_customized_idea_material";
char PA_IDEA_FLOAT_TEXT_DICT[] = "pa_idea_float_text_dict";
char PA_USER_WATERMARK_DICT[] = "pa_user_watermark_dict";
char PA_IDEA_WATERMARK_DICT[] = "pa_idea_watermark_dict";
char PA_IMAGE_REPLACE[] = "pa_image_replace";
char PA_IMAGE_DICT[] = "pa_image_dict";
char PA_CITY_DICT[] = "pa_city_dict";
char PA_DISTRICT_DICT[] = "pa_district_dict";
char PA_REGION_DICT[] = "pa_region_dict";
char PA_IMAGE_DHASH_DICT[] = "pa_image_dhash_dict";
char PA_USER_CDN_POSTFIX_DICT[] = "pa_user_cdn_postfix_dict";
char PA_CMATCH_HUITU_POSTFIX_DICT[] = "pa_cmatch_huitu_postfix_dict";
char PA_PROD_FORMAL_OPT_INFO_DICT[] = "pa_prod_formal_opt_info_dict";
char PA_PROD_CATE_TITLE_TPL_DICT[] = "pa_prod_cate_title_tpl_dict";
char PA_TEMPLATE_REPLACE_USERID_WHITELIST_DICT[] = "pa_template_replace_userid_whitelist_dict";
char PA_PROD_CATEGORIES_REWRITE_DICT[] = "pa_prod_categories_rewrite_dict";
char PA_BES_APK_DOWNLOAD_ZHITOU_MT_TRANS[] = "pa_bes_apk_download_zhitou_mt_trans";
char DPA_LIVE_MT_IDEA_WHITELIST[] = "dpa_live_mt_idea_whitelist";
char PA_DEVICE_MODEL[] = "pa_device_model";
char PA_THREE_PICTURE_ORDER_CONF[] = "pa_three_picture_order_conf";
char PA_CATEGORY_FITER_DICT[] = "pa_category_fiter_dict";

const char* PaAdrestProcessQueryCtx::_s_title_truncate_postfix = "...";
const char* IOS_DEFAULT_PACKAGE_NAME = "default";

const static std::map<pa::dsp::interface::Age, std::string> AGE_NAME_MAP = {
    {pa::dsp::interface::AGE_0_17, "00\xba\xf3"}, // 00后
    {pa::dsp::interface::AGE_18_24, "90\xba\xf3"}, // 90后
    {pa::dsp::interface::AGE_25_34, "80\xba\xf3"}, // 80后
    {pa::dsp::interface::AGE_35_44, "70\xba\xf3"}, // 70后
    {pa::dsp::interface::AGE_45_100, "60\xba\xf3"}, // 60后
    {pa::dsp::interface::AGE_55_100, "50\xba\xf3"}, // 50后
    {pa::dsp::interface::UNKNOWN_AGE, "\xc4\xea\xc7\xe1\xc8\xcb"} // 年轻人
};

const static std::map<pa::dsp::interface::Gender, std::string> GENDER_NAME_MAP = {
    {pa::dsp::interface::FEMALE, "\xc5\xae\xca\xbf"}, // 女士
    {pa::dsp::interface::MALE, "\xc4\xd0\xca\xbf"}, // 男士
    {pa::dsp::interface::UNKNOWN_GENDER, "\xb1\xbe\xb5\xd8\xc8\xcb"} // 本地人
};

const static std::map<pa::dsp::interface::Education, std::string> EDU_NAME_MAP = {
    {pa::dsp::interface::MASTER, "\xb8\xdf\xd1\xa7\xc0\xfa"}, // 高学历
    {pa::dsp::interface::BACHELOR, "\xb4\xf3\xd7\xa8\xd1\xa7\xc0\xfa"}, //大专学历
    {pa::dsp::interface::SENIOR, "\xb8\xdf\xd6\xd0\xd1\xa7\xc0\xfa"}, // 高中学历
    {pa::dsp::interface::UNKNOWN_EDU, "\xca\xdc\xb9\xfd\xbd\xcc\xd3\xfd"} // 受过教育
};

const static std::unordered_map<std::string, std::string> COMPAT_KEY_MAP = {
    {"na_url", "naUrl"},
    {"user_portrait", "userPortrait"},
    {"exposure_url", "exposureUrl"},
    {"monitor_url", "monitorUrl"},
    {"url","targetUrl"}
};

static bool insert_same_image(const std::vector<const uint64_t*>& dhash_vec,
                       const uint64_t* dhash, uint32_t thres, uint32_t* sim = NULL) {
    for (size_t i = 0; i < dhash_vec.size(); ++i) {
        int dhash_sim = 0;
        for (size_t j = 0; j < PaImageDesc::DHASH_SIZE; ++j) {
            dhash_sim += 
                64 - __builtin_popcountll(dhash_vec[i][j] ^ dhash[j]);
        }
        if (dhash_sim >= thres) {
            if (sim) {
                *sim = dhash_sim;
            }
            return true;
        }
    }

    return false;
}

extern char LI_JI_XIA_ZAI_ENC[];
extern char CHA_KAN_XIANG_QING_ENC[];
extern std::string genetrate_v2h_auto_pic(
        std::string pic_base,
        std::string pic_title,
        std::string pic_brand,
        std::string pic_button,
        std::string pic_model,
        std::string pic_url,
        int trunc_length);

void PaAdrestMonitor::clear() {
    pa_adv_count = 0;
    pa_product_creative_adv_count = 0;
    pa_campaign_creative_adv_count = 0;
    pa_ecomstore_campaign_adv_count = 0;
    pa_ecomstore_campaign_direct_adv_count = 0;
    pa_ecomstore_campaign_redirect_adv_count = 0;
    pa_ecomstore_product_adv_count = 0;
    
    product_count = 0;
    store_adv_count = 0;
    store_count = 0;

    product_xbox_miss_count = 0;
    product_xbox_error_count = 0;
    store_xbox_miss_count = 0;
    store_xbox_error_count = 0;
    pa_filtered_adv_count = 0;
    pa_filtered_product_count = 0;
    store_filtered_adv_count = 0;

    pa_adv_final_count = 0;
    store_adv_final_count = 0;
    pa_adv_match_type_final_count.resize(PA_ADV_MATCH_TYPE_NUM);
    store_adv_match_type_final_count.resize(PA_ADV_MATCH_TYPE_NUM);
    
    std::fill(pa_adv_match_type_final_count.begin(), 
            pa_adv_match_type_final_count.end(), 0);
    std::fill(store_adv_match_type_final_count.begin(), 
            store_adv_match_type_final_count.end(), 0);

    pa_adv_shown_count = 0;
    store_adv_shown_count = 0;
}

void PaAdrestMonitor::record_adv(advt_data_t& adv) {
    if (adv.is_pa_refactor) {
        pa_adv_count++;
        product_count += adv.product_list.size();

        switch (adv.ad_type) {
        case pa::dsp::interface::PRODUCT_CREATIVE:
            pa_product_creative_adv_count++;
            break;
        case pa::dsp::interface::CAMPAIGN_CREATIVE:
            pa_campaign_creative_adv_count++;
            break;
        case pa::dsp::interface::ECOMMENCE_STORE_CAMPAIGN:
            pa_ecomstore_campaign_adv_count++;
            if (adv.eshop_type == DIRECT_ESHOP_TYPE) {
                pa_ecomstore_campaign_direct_adv_count++;
            } else {
                pa_ecomstore_campaign_redirect_adv_count++;
            }
            break;
        default:
            pa_ecomstore_product_adv_count++;
            break;
        }
    } else if (adv.is_store_refactor) {
        store_adv_count++;
        store_count += adv.product_list.size();
    }
}

void PaAdrestMonitor::record_shown_adv(advt_data_t& adv) {
    if (adv.is_pa_refactor) {
        pa_adv_shown_count++;
    } else if (adv.is_store_refactor) {
        store_adv_shown_count++;
    }
}

void PaAdrestMonitor::record_final_adv(advt_data_t& adv) {
    if (adv.is_pa_refactor) {
        pa_adv_final_count++;
        if (adv.pa_adv_trigger_type < PA_ADV_MATCH_TYPE_NUM) {
            pa_adv_match_type_final_count[adv.pa_adv_trigger_type]++;
        }
    } else if (adv.is_store_refactor) {
        store_adv_final_count++;
        if (adv.pa_adv_trigger_type < PA_ADV_MATCH_TYPE_NUM) {
            store_adv_match_type_final_count[adv.pa_adv_trigger_type]++;
        }
    }
}

void PaAdrestMonitor::flush_monitor(PaAdrestProcessQueryCtx* pa_adrest_ctx) {
    if (pa_adrest_ctx == nullptr) {
        return;
    } 
    uint64_t cmatch_id = pa_adrest_ctx->get_style_ctx().cmatch_id; 
    if (cmatch_id == 0) {
        return;
    }

    pa::dsp::utility::FeedCMatch cmatch = static_cast<pa::dsp::utility::FeedCMatch>(cmatch_id);
    
    WINDOW_AVG_BVAR(pa_adv_count, cmatch) << pa_adv_count;
    WINDOW_AVG_BVAR(pa_product_creative_adv_count, cmatch) << pa_product_creative_adv_count;
    WINDOW_AVG_BVAR(pa_campaign_creative_adv_count, cmatch) << pa_campaign_creative_adv_count;
    WINDOW_AVG_BVAR(pa_ecomstore_product_adv_count, cmatch) << pa_ecomstore_product_adv_count;
    WINDOW_AVG_BVAR(pa_ecomstore_campaign_adv_count, cmatch) << pa_ecomstore_campaign_adv_count;
    WINDOW_AVG_BVAR(pa_ecomstore_campaign_direct_adv_count, cmatch) 
        << pa_ecomstore_campaign_direct_adv_count;
    WINDOW_AVG_BVAR(pa_ecomstore_campaign_redirect_adv_count, cmatch) 
        << pa_ecomstore_campaign_redirect_adv_count;
    WINDOW_AVG_BVAR(product_count, cmatch) << product_count;
    WINDOW_AVG_BVAR(store_adv_count, cmatch) << store_adv_count;
    WINDOW_AVG_BVAR(store_count, cmatch) << store_count;

    WINDOW_AVG_BVAR(product_xbox_miss_avg_count, cmatch) << product_xbox_miss_count;
    WINDOW_AVG_BVAR(product_xbox_error_avg_count, cmatch) << product_xbox_error_count;
    WINDOW_AVG_BVAR(store_xbox_miss_avg_count, cmatch) << store_xbox_miss_count;
    WINDOW_AVG_BVAR(store_xbox_error_avg_count, cmatch) << store_xbox_error_count;

    WINDOW_AVG_BVAR(pa_filtered_adv_count, cmatch) << pa_filtered_adv_count * 10000;
    WINDOW_AVG_BVAR(pa_filtered_product_count, cmatch) << pa_filtered_product_count * 10000;
    WINDOW_AVG_BVAR(store_filtered_adv_count, cmatch) << store_filtered_adv_count * 10000;

#define FLUSH_ADV_MATCH_TYPE_BVAR(z, n, name) \
    if (n < name.size()) { \
        WINDOW_AVG_BVAR(name##_##n, cmatch) << name[n] * 10000; \
    };

    // 批量更新分cmatch_type广告数bvar
    // 21 == PA_ADV_MATCH_TYPE_NUM, 若更新需修改此处 
    BOOST_PP_REPEAT(21, FLUSH_ADV_MATCH_TYPE_BVAR, pa_adv_match_type_final_count)
    BOOST_PP_REPEAT(21, FLUSH_ADV_MATCH_TYPE_BVAR, store_adv_match_type_final_count)

#undef FLUSH_ADV_MATCH_TYPE_BVAR

    WINDOW_AVG_BVAR(pa_adv_final_count, cmatch) << pa_adv_final_count * 10000;
    WINDOW_AVG_BVAR(store_adv_final_count, cmatch) << store_adv_final_count * 10000;
    WINDOW_AVG_BVAR(pa_adv_shown_count, cmatch) << pa_adv_shown_count * 10000;
    WINDOW_AVG_BVAR(store_adv_shown_count, cmatch) << store_adv_shown_count * 10000;
}

void PaStyleCtx::clear() {
    flow_type = 0;
    province_id = 0;
    city_id = 0;
    district_id = 0;
    region_id = 0;
    os = static_cast<pa::dsp::interface::OS>(0);
    age = static_cast<pa::dsp::interface::Age>(0);
    gender = static_cast<pa::dsp::interface::Gender>(0);
    edu = static_cast<pa::dsp::interface::Education>(0);
    ip = 0;
    ipv6 = "";
    device_brand = "";
    device_price = 0;
    device_brand_id = 0;
    device_price_id = 0;
    device_id = "";
    md5_device_id = "";
    base64_device_id = "";
    cu_id = "";
    baidu_id = "";
    passport_id = "";
    device_id = "";
    search_id = "";
    src_id = 0;
    cmatch_id = 0;
    external_flow_type = 0;
    app_pkg_name = "";
    app_version = "";

    exrt_sessid_map.clear();
    string_type_exrt_sessid_map.clear();
    ideaid_to_exrt_info_map.clear();

    pic_size_width = 0;
    pic_size_height = 0;
    mt_size_info_map.clear();

    comp_mt_sign_blacklist.clear();
    original_filter_mts.clear();
    pa_filter_mts.clear();
    mt_filter_ids_to_bs.clear();

    max_duration = 0;
    max_capacity = 0;
    
    gps_info.reset();
    PROTOBUF_CLEAR(uap::utility::ei_transformer::mizong::UserLocations, dummy_user_locations);
    user_locations = &dummy_user_locations;
}

void PaIdea::clear() {
    adv_winfo_id = 0;
    idea_id = 0;
    huitu_id = 0;
    final_huitu_index = NULL;
    PROTOBUF_CLEAR(pa::dsp::adrest::Idea, adrest_idea);
    idea_field_vec.clear();
    image_field_vec.clear();
    other_image_field_vec.clear();
    final_field_map.clear();
    trans_material_map.clear();

    final_mt_content[0] = '\0';
    final_desc[0] = '\0';
    final_title[0] = '\0';
    final_click_url[0] = '\0';
    final_show_url[0] = '\0';

    attached_style_list.clear();

    video_duration = 0;
    video_capacity = 0;

    image_type = 0;
    is_conf_image_index = false;
    conf_image_index.clear();

    dync_title_has_user_id = 0;
    dync_title_is_full_flow_ad = 0;
    dync_title_is_mingtou_ad = 0;
    dync_title_replace_dict_version = 0;
    dync_title_hit_cmatch = 0;
    dync_title_hit_flow = 0;
    dync_title_do_replace = 0;
    dync_title_is_white_list_ad = 0;
    dync_title_optimize_no_replace = 0;
    has_dync_title = false;

    program_element_item_list.clear();

    horizontal_poster = "";
    bottom_picture = "";
    vertical_video = "";
    vertical_poster = "";
    video_text1 = "";
    video_text2 = "";
    
    download_url_type = "";
    download_app_name = "";
    download_apk_name = "";
    download_app_id = "";
    download_doc_id = "";
    download_app_version = "";
    download_developer_name = "";
    download_has_permission = 0;
    download_privacy_url = "";
    download_app_score = 0;
    download_ios_app_url = "";
    download_permission_hex = "";

    mt_trans_type = 0;
    feedas_ori_mt_id = 0;
    pa_prog_mt_id = 0;
}

bool PaIdea::can_element_combine_idea() {
    bool has_valid_title = false;
    bool has_valid_pic_or_video = false;

    for (auto& element_item: program_element_item_list) {
        if (!element_item.is_valid) {
            CDEBUG_LOG("element[%llu] item invalid", element_item.element_id);
            continue;
        }
        CDEBUG_LOG("check element[%llu] etype[%d] title[%d]", 
                element_item.element_id, element_item.etype, TITLE);
        if (!has_valid_title) {
            has_valid_title = (element_item.etype == TITLE);
        }
        if (!has_valid_pic_or_video) {
            has_valid_pic_or_video = (element_item.etype != TITLE); // 非title就是pic/video
        }
    }

    return has_valid_title && has_valid_pic_or_video;
}

bool PaStyleCtx::get_exrt_sessid(
        uint64_t idea_id, uint64_t *sessid, 
        std::string* new_sessid, bool* is_new_session) const {
    if (sessid == NULL || new_sessid == NULL || is_new_session == NULL) {
        return false;
    }
    for (uint64_t custid = 0; custid < EXRT_CUST_NUM; ++custid) {
        if (get_exrt_sessid(
                idea_id, custid, sessid, new_sessid, is_new_session)) {
            return true;
        }
    }
    *sessid = 0;
    return true;
}

bool PaStyleCtx::get_exrt_sessid(uint64_t idea_id, uint64_t custid, uint64_t *sessid,
            std::string* new_sessid, bool* is_new_session) const {
    if (sessid == NULL || new_sessid == NULL || is_new_session == NULL) {
        return false;
    }
    uint64_t key = 0;
    // 目前只支持京东。1688走不同的流，需要后续打通
    key = create_sign_fs64(idea_id, custid);
    *is_new_session = false;

    auto new_fi = string_type_exrt_sessid_map.find(key);
    if (new_fi != string_type_exrt_sessid_map.end()) {
        *new_sessid = new_fi->second;
        *is_new_session = true;
        CDEBUG_LOG("exrt jd get new session id [%s].", (*new_sessid).c_str());
        return true;
    }

    auto fi = exrt_sessid_map.find(key);
    if (fi != exrt_sessid_map.end()) {
        *sessid = fi->second;
        return true;
    }

    return false;
}

void PaImageDesc::clear() {
    original_key[0] = '\0';
    key[0] = '\0';
    base_key[0] = '\0';
    url[0] = '\0';
    image_requirement = NULL;
    float_text[0] = '\0';
    watermark_mt[0] = '\0';
    text[0] = '\0';
    text_2[0] = '\0';
    target_url[0] = '\0';
    na_url[0] = '\0';
    rz_param[0] = '\0';
    url_template = NULL;
    float_text_template = NULL;
    watermark_template = NULL;
    image_replace_template = NULL;
    image_text_template = NULL;
    image_text_2_template = NULL;
    image_target_url_template = NULL;
    na_url_template = NULL;
    is_expand = false;
    expand_index = 0;
    has_dhash = false;
    std::fill(dhash, dhash + DHASH_SIZE, 0);
    product_id.clear();
    has_product_template = false;
}

PaProgramElementItem::PaProgramElementItem(
        const feed::ProgramElementResItem& element):
        element_id(element.element_id()), etype(element.etype()), bs_element(&element) {
    content_after_render_map.init(MAX_IDEA_FIELD_CAPACITY);
    element_mt_id = 0;
    mt_requirement = nullptr;
    huitu = nullptr;
    huitu_index_list.clear();
    other_field_vec.clear();
    image_field_vec.clear();
    content_after_render_map.clear();
    ordered_content_after_render.clear();
    is_valid = false;
}

PaProgramElementItem::PaProgramElementItem(const PaProgramElementItem& element):
        element_id(element.element_id), etype(element.etype), bs_element(element.bs_element),
        element_mt_id(element.element_mt_id), mt_requirement(element.mt_requirement) {
    content_after_render_map.init(MAX_IDEA_FIELD_CAPACITY);
    huitu = nullptr;
    huitu_index_list.clear();
    other_field_vec.clear();
    image_field_vec.clear();
    content_after_render_map.clear();
    ordered_content_after_render.clear();
    is_valid = false;
}

void PaProgramElementItem::clear() {
    element_id = 0;
    etype = 0;
    element_mt_id = 0;
    mt_requirement = nullptr;
    huitu = nullptr;
    bs_element = nullptr;
    huitu_index_list.clear();
    other_field_vec.clear();
    image_field_vec.clear();
    content_after_render_map.clear();
    ordered_content_after_render.clear();
    is_valid = false;
}

int PaAdrestProcessQueryCtx::clear() {
    im::remix::ModBaseQueryContext::clear();

    if (FLAGS_enable_pastore_refactor) {
        _xbox_request_manager.clear();
        _product_material_request.clear();
        _store_material_request.clear();

        _monitor.clear();
        _style_ctx.clear();
        _env_template_map.clear();
        _opt_tpl_map.clear();
        _opt_key_sign_whitemap.clear();
        _opt_prod_field_sign_whitemap.clear();
        _conditinal_opt_img_key_whitemap.clear();
        _need_userid_control_key_whitemap.clear();
        _slide_pic_field_map.clear();
        _product_key_index_map.clear();
        _store_key_index_map.clear();
        for (auto & prod : _product_vec) {
            base::return_object(prod);
        }
        _product_vec.clear();
        _pa_idea_index_map.clear();
        _store_idea_index_map.clear();
        for (auto & idea : _idea_vec) {
            base::return_object(idea);
        }
        _idea_vec.clear();
        
        _replace_buf_1[0] = '\0';
        _replace_buf_2[0] = '\0';
        _replace_final_buf[0] = '\0';
        
        _feedas_white_template_map.clear();
        _other_white_template_map.clear();
        _naurl_white_template_map.clear();
        _target_url_white_template_map.clear();
        _exposure_url_white_template_map.clear();
        _feed_title_url_white_template_map.clear();
        _ulk_url_template_map.clear();

        clear_env();

        _title_blackwords_trie = NULL;
        _mt_conf = NULL;
    }

    _q_ctx = NULL;

    return 0;
}

void PaAdrestProcessQueryCtx::reset_white_map() {
    // 先把配置里的FEEDAS ocpc及其他广告豁免白名单写入map，方便使用
    _feedas_white_template_map.clear();
    const auto& feedas_ocpc_names = PD()->pa_url_template_white_name_conf->feedas_ocpc_names();
    for (int idx = 0; idx < feedas_ocpc_names.size(); ++idx) {
        const auto& iter = feedas_ocpc_names.Get(idx);
        std::string name = iter.name();
        _feedas_white_template_map[create_sign64(name)] = std::move(name);
    }

    _other_white_template_map.clear();
    const auto& other_ocpc_names = PD()->pa_url_template_white_name_conf->other_ocpc_names();
    for (int idx = 0; idx < other_ocpc_names.size(); ++idx) {
        const auto& iter = other_ocpc_names.Get(idx);
        std::string name = iter.name();
        _other_white_template_map[create_sign64(name)] = std::move(name);
    }

    // na_url 的豁免名单
    _naurl_white_template_map.clear();
    const auto& na_url_names = PD()->pa_url_template_white_name_conf->na_url_names();
    for (int idx = 0; idx < na_url_names.size(); ++idx) {
        const auto& iter = na_url_names.Get(idx);
        std::string name = iter.name();
        _naurl_white_template_map[create_sign64(name)] = std::move(name);
    }

    _target_url_white_template_map.clear();
    const auto& target_url_names = PD()->pa_url_template_white_name_conf->target_url_names();
    for (int idx = 0; idx < target_url_names.size(); ++idx) {
        const auto& iter = target_url_names.Get(idx);
        std::string name = iter.name();
        _target_url_white_template_map[create_sign64(name)] = std::move(name);
    }

    _exposure_url_white_template_map.clear();
    const auto& exposure_url_names = PD()->pa_url_template_white_name_conf->exposure_url_names();
    for (int idx = 0; idx < exposure_url_names.size(); ++idx) {
        const auto& iter = exposure_url_names.Get(idx);
        std::string name = iter.name();
        _exposure_url_white_template_map[create_sign64(name)] = std::move(name);
    }

    _feed_title_url_white_template_map.clear();
    const auto& feed_title_names = PD()->pa_url_template_white_name_conf->title_names();
    for (int idx = 0; idx < feed_title_names.size(); ++idx) {
        const auto& iter = feed_title_names.Get(idx);
        const std::string& name = iter.name();
        _feed_title_url_white_template_map[create_sign64(name)] = std::move(name);
    }

    _ulk_url_template_map.clear();
    const auto& ulk_url_names = PD()->pa_url_template_white_name_conf->ulk_url_names();
    for (int idx = 0; idx < ulk_url_names.size(); ++idx) {
        const auto& iter = ulk_url_names.Get(idx);
        const std::string& name = iter.name();
        _ulk_url_template_map[create_sign64(name)] = name;
    }
}

std::unordered_map<uint64_t, std::string>* PaAdrestProcessQueryCtx::get_white_map(
        advt_data_t& adv, const char* p_key) {
    std::unordered_map<uint64_t, std::string>* white_map = NULL;
    // 对所有的广告，monitorurl都要进行豁免
    if (strcmp(p_key, MONITOR_URL) == 0) {
        if (adv.pricing_model == pa::dsp::interface::PricingModel::OCPC
                && adv.is_feedas_ocpc) {
            // 对ocpc广告，判断当前模板对应 key 是否是monitorUrl
            // 对monitor url单独处理，替换模板时允许失败
            white_map = &_feedas_white_template_map;
            CDEBUG_LOG("use white list, key is [%s]", p_key);
        } else {
            white_map = &_other_white_template_map;
            CDEBUG_LOG("use other white list, key is [%s]", p_key);
        }
    } else if (strcmp(p_key, EXPOSURE_URL) == 0) {
        white_map = &_exposure_url_white_template_map;
    } else if (strcmp(p_key, DLINK_URL_KEY) == 0 
            || strcmp(p_key, IMG_DLINK_URL_KEY) == 0) {
        // 对 na_url 进行豁免
        white_map = &_naurl_white_template_map;
        CDEBUG_LOG("use naurl white list, key is [%s]", p_key);
    } else if (strcmp(p_key, TARGET_URL_KEY) == 0 ||
               strcmp(p_key, TITLE_URL_KEY) == 0 ||
               strcmp(p_key, IMAGE_TARGET_URL_KEY) == 0) {
        white_map = &_target_url_white_template_map;
        CDEBUG_LOG("use target url white list, key is [%s]", p_key);
    } else if (strcmp(p_key, TITLE_KEY) == 0) {
        white_map = &_feed_title_url_white_template_map;
        CDEBUG_LOG("adv[%lu] key[%s] hit feed title whitelist.", adv.unit_id, p_key);
    } else if (strcmp(p_key, ULK_URL_KEY) == 0) {
        white_map = &_ulk_url_template_map;
        CDEBUG_LOG("adv[%lu] key[%s] hit universal link whitelist.", adv.unit_id, p_key);
    }
    
    return white_map;
}

void PaAdrestProcessQueryCtx::record_notice_log(im::remix::QueryContext* q_ctx) {
    ThreadData& td = TD(q_ctx);
    bsl::string& notice_log = td.notice_log_buffer;

    notice_log.appendf("pa_adrest_adv=%d|%d|%d|%d ",
                get_monitor().pa_filtered_adv_count,
                get_monitor().store_filtered_adv_count,
                get_monitor().pa_adv_final_count,
                get_monitor().store_adv_final_count
            );
}

// 添加监控项
void PaAdrestProcessQueryCtx::record_monitor_items(im::remix::QueryContext* q_ctx) {
    ThreadData& td = TD(q_ctx);

    get_monitor().flush_monitor(this);

    //module 整体处理耗时，等同于notice中tm耗时
    FEEDAS_ADD_MONITOR(ubmonitor::PA_ADREST_PROCESS_TIME, _mod_query_time.usec_elapsed());
    //module 网络等待耗时，等同于notice中it耗时
    FEEDAS_ADD_MONITOR(ubmonitor::PA_ADREST_IT_TIME, _wait_response_time.usec_elapsed());
}

void PaAdrestProcessQueryCtx::compact_adv_list(adv_list_t& advlist) {
    for (adv_list_t::iterator it = advlist.begin(); it != advlist.end();) {
        advt_data_t& adv = *(*it);

        if (!(adv.is_pa_refactor
                || adv.is_store_refactor)
                || adv.is_valid_pastore) {
            ++it;
            continue;
        }

        uint64_t winfo_id = adv.winfo_id;
        uint64_t idea_id = adv.idea_id;
        uint64_t com_idea_id = adv.com_idea_id;
        CDEBUG_LOG("filter adv[%llu], idea_id[%llu], is_pa_refactor[%d], is_store_refactor[%d], reason[%d]",
                winfo_id, idea_id, adv.is_pa_refactor, adv.is_store_refactor, adv.filter_reason);
        RECORD_ADV_MONITOR(_q_ctx, *it, adv.filter_reason, -1);
        DEBUG_RECORD_DELETED_ADV(&adv, "pa adrest compact, filter reason[%llu]", adv.filter_reason);
        it = advlist.delete_adv(it, adv.filter_reason);
        std::unordered_map<uint64_t, uint32_t>& idea_index_map = 
            adv.is_pa_refactor ? _pa_idea_index_map : _store_idea_index_map;
        // 清空相关PaIdea索引，防止误引用
        if(g_switches_on(prog_super_framework) && g_switches_on(pastore_prog_super_framework)) {
            if (idea_index_map.find(com_idea_id) != idea_index_map.end()) {
                uint32_t idx = idea_index_map[com_idea_id];
                idea_index_map.erase(com_idea_id);
                _idea_vec[idx]->clear();
            }        
        } else {
            if (idea_index_map.find(idea_id) != idea_index_map.end()) {
                uint32_t idx = idea_index_map[idea_id];
                idea_index_map.erase(idea_id);
                _idea_vec[idx]->clear();
            }
        }

        if (adv.is_pa_refactor) {
            get_monitor().pa_filtered_adv_count++;
            get_monitor().pa_filtered_product_count += adv.product_list.size();
        } else {
            get_monitor().store_filtered_adv_count++;
        }
    }
}

void PaAdrestProcessQueryCtx::reorder_product_list(
        advt_data_t* adv, const std::vector<size_t>& order) {
    if (adv == NULL) {
        return;
    }
    
    size_t size = adv->product_list.size();
    if (size != adv->pa_idea_info.product_info.size()) {
        CWARNING_LOG("mismatch product size, product id size[%zu], product_info size[%d]",
                size, adv->pa_idea_info.product_info.size());
        return;
    }
    
    std::vector<uint64_t> new_product_list;
    std::vector<pa_product_info_t> new_product_info_list;
    new_product_list.reserve(size);
    new_product_info_list.reserve(size);
    for (const auto & idx : order) {
        if (idx >= size) {
            CFATAL_LOG("invalid idx[%d] when reorder product list with size[%zu]",
                    idx, size);
            return;
        }
        new_product_list.emplace_back(adv->product_list[idx]);
        new_product_info_list.emplace_back(adv->pa_idea_info.product_info[idx]);
    }
    adv->product_list.swap(new_product_list);
    adv->pa_idea_info.product_info.swap(new_product_info_list);
}

void PaAdrestProcessQueryCtx::compact_product_list(advt_data_t* adv) {
    // only compact adv.product_list, does not modify PaProduct vec
    if (adv == NULL) {
        return;
    }
    
    size_t size = adv->product_list.size();
    if (adv->is_pa_refactor && size != adv->pa_idea_info.product_info.size()) {
        CWARNING_LOG("mismatch product size, product id size[%zu], product_info size[%d]",
                size, adv->pa_idea_info.product_info.size());
        return;
    }
    if (adv->is_store_refactor && (size != adv->store_page_list.size()
            || size != adv->store_idea_info.store_info.size())) {
        CWARNING_LOG("mismatch store size, store id size[%zu], page id size[%d], store_info size[%d]",
                size, adv->store_page_list.size(), adv->store_idea_info.store_info.size());
        return;
    }

    int left_size = 0;
    for (size_t pidx = 0; pidx < size; pidx++) {
        uint64_t product_id = adv->product_list[pidx];
        PaProduct* product = get_unit(*adv, product_id);
        if (!product || !product->is_valid) {
            continue;
        }
        adv->product_list[left_size] = adv->product_list[pidx];
        if (adv->is_pa_refactor) {
            adv->pa_idea_info.product_info[left_size]
                = adv->pa_idea_info.product_info[pidx];
        } else if (adv->is_store_refactor) {
            adv->store_page_list[left_size] = adv->store_page_list[pidx];
            adv->store_idea_info.store_info[left_size]
                = adv->store_idea_info.store_info[pidx];
        }
        left_size++;
    }

    size_t ori_size = adv->product_list.size();
    adv->product_list.resize(left_size);
    if (adv->is_pa_refactor) {
        adv->pa_idea_info.product_info.resize(left_size);

        get_monitor().pa_filtered_product_count += ori_size - left_size;
    } else if (adv->is_store_refactor) {
        adv->store_page_list.resize(left_size);
        adv->store_idea_info.store_info.resize(left_size);  
    }

    CDEBUG_LOG("adv[%llu] product size before compact[%zu], after compact[%d]", 
        adv->idea_id, ori_size, left_size);
}

remix_ret_t PaAdrestProcessModule::init_monitor_item() {
    CHECK_FUNC(ubmonitor::pa_adrest_process_register_monitor(),
            im::remix::REMIX_ERROR,
            "failed to register monitor for adrest_process");
    return REMIX_GO_ON;
}

bool PaAdrestProcessModule::should_ignore(im::remix::Environment* env,
        im::remix::QueryContext* ctx) {
    CHECK_WARNING_RETURN_REMIX(env && ctx);
    if (!FLAGS_enable_pastore_refactor || !g_switches_on(enable_pastore_refactor)) {
        CDEBUG_LOG("enable_pastore_refactor is off, not enabled");
        return true;
    }

    ThreadData& td = TD(ctx);
    aspreq_data_t& aspreq = td.aspreq_data;
    
    PaPreProcessQueryCtx* pa_pre_ctx = dynamic_cast<PaPreProcessQueryCtx*>(
            GET_MODULE_CONTEXT(ctx, PaPreProcessModule));
    if (pa_pre_ctx == NULL) {
        CDEBUG_LOG("invalid pa_pre_ctx, skip");
        return true;
    }

    if (g_switches_on(tu_ignore_feedas_module)) {
        if (aspreq.bes_stra.ignore_feedas_module & TU_IGNORE_PA_ADREST_PROCESS) {
            CDEBUG_LOG("ignore_feedas_module is [%u], ignore pa_adrest_process_module",
                    aspreq.bes_stra.ignore_feedas_module);
            return true;
        }
    }

    int src_id = aspreq.src_id[0];
    if (aspreq.is_pa_req == false) {
        CDEBUG_LOG("src_id[%d] not request pa", src_id);
        return true;
    }
    
    if (!pa_pre_ctx->is_valid_pa_flow()
            && !pa_pre_ctx->is_valid_store_flow()) {
        CDEBUG_LOG("flow is not vaild, skip");
        return true;
    }
    
    CDEBUG_LOG("ignore check false, src_id[%d] request pa", src_id);

    return false;
}

remix_ret_t PaAdrestProcessModule::prepare_request(Environment* env, QueryContext* q_ctx) {
    PaPreProcessQueryCtx* pa_pre_ctx = dynamic_cast<PaPreProcessQueryCtx*>(
            GET_MODULE_CONTEXT(q_ctx, PaPreProcessModule));
    PaAdrestProcessQueryCtx* pa_adrest_ctx = get_self_context(q_ctx);
    if (env == NULL || pa_adrest_ctx == NULL || pa_pre_ctx == NULL) {
        CFATAL_LOG("ctx is NULL!");
        return REMIX_ERROR;
    }

    MriLatencyTracer mri_tracer(&PAADREST_REQ);
    if (build_style_context(q_ctx) != 0) {
        CWARNING_LOG("build adv context failed");
        return REMIX_ERROR;
    }

    if (pa_pre_ctx->is_valid_pa_flow()) {
        if (pa_adrest_ctx->get_product_material_request().set_data(q_ctx) < 0) {
            CWARNING_LOG("product material request set data failed!");
            return REMIX_ERROR;
        }
        if (pa_adrest_ctx->get_xbox_request_manager().register_request(
                    PD()->pa_adrest_conf->product_material_xbox_table_name().c_str(),
                    &pa_adrest_ctx->get_product_material_request()) < 0) {
            CWARNING_LOG("xbox manager register product material request failed");
            return REMIX_ERROR;
        }
    }
   
    if (pa_pre_ctx->is_valid_store_flow()) {
        if (pa_adrest_ctx->get_store_material_request().set_data(q_ctx) < 0) {
            CWARNING_LOG("store material request set data failed!");
            return REMIX_ERROR;
        }
        if (pa_adrest_ctx->get_xbox_request_manager().register_request(
                    PD()->store_adrest_conf->store_material_xbox_table_name().c_str(),
                    &pa_adrest_ctx->get_store_material_request()) < 0) {
            CWARNING_LOG("xbox manager register store material request failed");
            return REMIX_ERROR;
        }
    }

    pa_adrest_ctx->get_xbox_request_manager().send_request();

    return REMIX_GO_ON;
}

int PaAdrestProcessModule::set_prod_opt_control_params(PaAdrestProcessQueryCtx* pa_adrest_ctx) {
    // 设置优化流 策略控制的各种参数

    CHECK_FATAL_RETURN(pa_adrest_ctx != NULL);

    // 允许优化的 mt_content key 的 sign 白名单
    for (const std::string& key : PD()->pa_prod_opt_info_conf->opt_key_whitemap()) {
        uint64_t f_sign = create_sign64(key.c_str());
        pa_adrest_ctx->get_opt_key_sign_whitemap().insert(f_sign);
        CDEBUG_LOG("adding _opt_key_sign_whitemap, key=[%s], sign=[%lu]", key.c_str(), f_sign);
    }
    // 允许优化的 商品 field 的 sign 白名单
    for (const std::string& field : PD()->pa_prod_opt_info_conf->opt_prod_field_whitemap()) {
        uint64_t f_sign = create_sign64(field.c_str());
        pa_adrest_ctx->get_opt_prod_field_sign_whitemap().insert(f_sign);
        CDEBUG_LOG("adding _opt_prod_field_sign_whitemap, key=[%s], sign=[%lu]", field.c_str(), f_sign);
    }
    //  需要考虑特殊场景不替换的 key (主要是图片替换, 例如特殊的慧图模板下不需要替换)
    for (const std::string& field : PD()->pa_prod_opt_info_conf->conditinal_opt_img_key_whitemap()) {
        uint64_t f_sign = create_sign64(field.c_str());
        pa_adrest_ctx->get_conditinal_opt_img_key_whitemap().insert(f_sign);
        CDEBUG_LOG("adding _conditinal_opt_img_key_whitemap, key=[%s], sign=[%lu]",
                field.c_str(), f_sign);
    }
    // 需要userid控制的key
    for (const std::string& field : PD()->pa_prod_opt_info_conf->need_userid_control_key_whitemap()) {
        uint64_t f_sign = create_sign64(field.c_str());
        pa_adrest_ctx->get_need_userid_control_key_whitemap().insert(f_sign);
        CDEBUG_LOG("adding _need_userid_control_key_whitemap, key=[%s], sign=[%lu]",
                field.c_str(), f_sign);
    }
    return 0;
}

int PaAdrestProcessModule::build_style_context(im::remix::QueryContext* ctx) {
    ThreadData& td = TD(ctx);
    adv_list_t& advlist = td.original_advlist;

    PaAdrestProcessQueryCtx* pa_adrest_ctx =
        dynamic_cast<PaAdrestProcessQueryCtx*>(GET_MODULE_CONTEXT(ctx, PaAdrestProcessModule));
    CHECK_FATAL_RETURN(pa_adrest_ctx != NULL);

    // set proc data to ctx
    pa_adrest_ctx->set_title_blackwords_trie(
            &get_proc_data()->get_title_blackwords_trie());
    pa_adrest_ctx->set_mt_conf(
            &get_proc_data()->get_mt_conf_data());
    pa_adrest_ctx->set_query_ctx(ctx);

    pa_adrest_ctx->reset_white_map();

    if (g_switches_on(pa_prod_opt_info_from_adrest)) {
        set_prod_opt_control_params(pa_adrest_ctx);
    }

    pa_adrest_ctx->build_style_ctx();

    // build product & idea
    std::unordered_map<uint64_t, uint32_t>& product_key_index_map = 
        pa_adrest_ctx->get_product_key_index_map();
    std::unordered_map<uint64_t, uint32_t>& store_key_index_map = 
        pa_adrest_ctx->get_store_key_index_map();
    std::unordered_map<uint64_t, uint32_t>& pa_idea_index_map = 
        pa_adrest_ctx->get_pa_idea_index_map();
    std::unordered_map<uint64_t, uint32_t>& store_idea_index_map = 
        pa_adrest_ctx->get_store_idea_index_map();
    std::vector<PaProduct*>& product_vec = pa_adrest_ctx->get_product_vec();
    std::vector<PaIdea*>& idea_vec = pa_adrest_ctx->get_idea_vec();
    for (adv_list_t::iterator it = advlist.begin(); it != advlist.end(); ++it) {
        advt_data_t& adv = *(*it);

        if (!adv.is_pa_refactor
                && !adv.is_store_refactor) {
            continue;
        }

        CDEBUG_LOG("build style context for adv[%llu]", adv.idea_id);
        pa_adrest_ctx->get_monitor().record_adv(adv);

        // 构造adv/idea相关数据结构
        uint64_t winfo_id = adv.winfo_id;
        uint64_t idea_id = adv.idea_id;
        uint64_t com_idea_id = adv.com_idea_id;
        PaIdea* idea = pa_adrest_ctx->alloc_idea(winfo_id, idea_id, com_idea_id);
        if (adv.pa_idea_info.final_huitu_index.is_valid &&
                adv.pa_idea_info.final_huitu_index.selected_huitu >= 0) {
            idea->final_huitu_index = &adv.pa_idea_info.final_huitu_index;
            idea->huitu_id = adv.pa_idea_info.final_huitu_index.huitu_id;
            CDEBUG_LOG("idea[%llu] set huitu_id[%llu]", idea_id, idea->huitu_id);
        }
        idea_vec.emplace_back(idea);
        if (adv.is_pa_refactor) {
            if(g_switches_on(prog_super_framework) && g_switches_on(pastore_prog_super_framework)) {
                pa_idea_index_map[com_idea_id] = idea_vec.size() - 1;
            } else {
                pa_idea_index_map[idea_id] = idea_vec.size() - 1;
            }
        } else {
            if(g_switches_on(prog_super_framework) && g_switches_on(pastore_prog_super_framework)) {
                store_idea_index_map[com_idea_id] = idea_vec.size() - 1;
            } else {
                store_idea_index_map[idea_id] = idea_vec.size() - 1;
            }
        }

        // 获取mt_requirement
        idea->mt_requirement = pa_adrest_ctx->get_mt_requirement(adv.pa_mt_id);
        if (!idea->mt_requirement) {
            CWARNING_LOG("failed to get mt requirement, mt_id[%llu]", adv.pa_mt_id);
            adv.set_pastore_invalid(PA_UNKNOWN_FLT_NUM);
            continue;
        } else {
            idea->feedas_ori_mt_id = idea->mt_requirement->feedas_mt_id();
        }
        idea->pa_prog_mt_id = adv.pa_mt_id;

        // 单品三图词典配置
        idea->image_type = adv.pa_idea_info.image_type;
        if (idea->mt_requirement->is_1_n_mt()) {
            feed::feedas::dict::PaThreePictureOrderConf three_image_order;
            if ((Dict::seek<PA_THREE_PICTURE_ORDER_CONF>(0, 0, adv.unit_id, &three_image_order)
                        == xbuiltin::RESULT_FOUND)
                    || (Dict::seek<PA_THREE_PICTURE_ORDER_CONF>(0, adv.plan_id, 0, &three_image_order)
                        == xbuiltin::RESULT_FOUND)
                    || (Dict::seek<PA_THREE_PICTURE_ORDER_CONF>(adv.user_id, 0, 0, &three_image_order)
                        == xbuiltin::RESULT_FOUND)) {
                idea->is_conf_image_index = true;
                idea->conf_image_index.assign(three_image_order.image_order().begin(),
                                    three_image_order.image_order().end());
                // 词表配置高于业务端配置，暂时提供后台控制功能
                idea->image_type = 0;
            }
        }

        // 遍历商品，构造product相关数据结构
        for (size_t pid_idx = 0; pid_idx < adv.product_list.size(); ++pid_idx) {
            uint64_t product_id = adv.product_list[pid_idx];
            CDEBUG_LOG("adv[%llu] try to add product[%llu]", adv.winfo_id, product_id);
            if (adv.is_pa_refactor) {
                if (product_key_index_map.end() == product_key_index_map.find(product_id)) {
                    PaProduct* product = pa_adrest_ctx->alloc_product(product_id);
                    if (product && adv.pa_idea_info.is_sec_kill) {
                        product->is_sec_kill = true;
                    }
                    product_vec.emplace_back(product);
                    product_key_index_map[product_id] = product_vec.size() - 1;
                }
            } else {
                uint64_t page_id = adv.store_page_list[pid_idx];
                if (store_key_index_map.end() == store_key_index_map.find(product_id)) {
                    product_vec.emplace_back(pa_adrest_ctx->alloc_store(product_id, page_id));
                    store_key_index_map[product_id] = product_vec.size() - 1;
                }
            }
        }

        pa_adrest_ctx->parse_mt_content(adv, idea);

        CDEBUG_LOG("finish build style context for adv[%llu]", adv.idea_id);
    } 

    CDEBUG_LOG("finish build adv context, product size: %d, idea size: %d", product_vec.size(), idea_vec.size()); 
    return 0;
}

int PaAdrestProcessQueryCtx::build_style_ctx() {
    ThreadData& td = TD(_q_ctx);
    const aspreq_data_t& aspreq = td.aspreq_data;

    UpinProcessQueryCtx* upin_ctx = dynamic_cast<UpinProcessQueryCtx*>(
            GET_MODULE_CONTEXT(_q_ctx, UpinProcessModule));
    CHECK_FATAL_RETURN(upin_ctx != NULL);
    const wise_dt_attr_info_t& wise_dt_attr_info = upin_ctx->get_wise_dt_attr_info();
    
    KaiwuProcessQueryCtx* kaiwu_ctx = dynamic_cast<KaiwuProcessQueryCtx*>(
            GET_MODULE_CONTEXT(_q_ctx, KaiwuProcessModule));
    CHECK_FATAL_RETURN(kaiwu_ctx != NULL);
    IntentServiceProcessQueryCtx* intent_ctx = dynamic_cast<IntentServiceProcessQueryCtx*>(
            GET_MODULE_CONTEXT(_q_ctx, IntentServiceProcessModule));
    CHECK_FATAL_RETURN(intent_ctx != NULL);
    PaBdrpProcessQueryCtx* pa_bdrp_ctx = dynamic_cast<PaBdrpProcessQueryCtx*>(
            GET_MODULE_CONTEXT(_q_ctx, PaBdrpProcessModule));
    CHECK_FATAL_RETURN(pa_bdrp_ctx != NULL);
    PaPreProcessQueryCtx* pa_pre_ctx = dynamic_cast<PaPreProcessQueryCtx*>(
            GET_MODULE_CONTEXT(_q_ctx, PaPreProcessModule));
    CHECK_FATAL_RETURN(pa_pre_ctx != NULL);
    CHECK_FATAL_RETURN(pa_pre_ctx->pa_adslot_item != NULL 
            || pa_pre_ctx->store_adslot_item != NULL);
    const feed::feedas::PaAdSlotItem* adslot_item = 
        pa_pre_ctx->pa_adslot_item != NULL ? 
        pa_pre_ctx->pa_adslot_item : pa_pre_ctx->store_adslot_item;

    base::string_printf(&_style_ctx.search_id, "%016llx", aspreq.qid_64);

    _style_ctx.flow_type = aspreq.pa_flow_type;
    _style_ctx.src_id = aspreq.src_id[0];  
    _style_ctx.cmatch_id = adslot_item->cmatch_id();
    _style_ctx.external_flow_type = adslot_item->external_flow_type();
  
    // os
    if (aspreq.os_id == MOB_OS_ID_IPHONE) {
        _style_ctx.os = pa::dsp::interface::IOS;
    } else if (aspreq.os_id == MOB_OS_ID_ANDROID) {
        _style_ctx.os = pa::dsp::interface::ANDROID;
    } else if (aspreq.os_id == MOB_OS_ID_WINDOWS){
        _style_ctx.os = pa::dsp::interface::WINDOWS;
    } else {
        _style_ctx.os = pa::dsp::interface::UNKNOWN_OS;
    }

    _style_ctx.ip = aspreq.user_ip;
    _style_ctx.ipv6 = aspreq.user_ipv6_str;
    
    if (strlen(aspreq.mobile_model) > 0) {
        feed::feedas::dict::DeviceModel device_model;
        if (Dict::seek<PA_DEVICE_MODEL>(
            aspreq.mobile_model, &device_model) == xbuiltin::RESULT_FOUND) {
            _style_ctx.device_price = device_model.device_price();
            _style_ctx.device_brand = device_model.device_brand();
            if (device_model.has_device_brand_id()) {
                _style_ctx.device_brand_id = device_model.device_brand_id();
            }
            if (device_model.has_device_price_id()) {
                _style_ctx.device_price_id = device_model.device_price_id();
            }
        }
    }

    if (FLAGS_move_pa_bdrp_to_upin_phase && g_switches_on(move_pa_bdrp_to_upin_phase)) {
        _style_ctx.device_id = pa_bdrp_ctx->normalized_device_id;
        _style_ctx.md5_device_id = pa_bdrp_ctx->md5_device_id;
        _style_ctx.base64_device_id = pa_bdrp_ctx->base64_device_id;
    } else {
        _style_ctx.device_id = pa_pre_ctx->normalized_device_id;
        _style_ctx.md5_device_id = pa_pre_ctx->md5_device_id;
        _style_ctx.base64_device_id = pa_pre_ctx->base64_device_id;
    }

    // set age
    if (g_switches_on(uas_info_update)) {
        if (td.new_age_v2_id != 0) {
            _style_ctx.age = static_cast<pa::dsp::interface::Age>(td.new_age_v2_id);
            CDEBUG_LOG("pa use new_age_v2_id = [%u]", td.new_age_v2_id);
        } else {
            _style_ctx.age = static_cast<pa::dsp::interface::Age>(td.age_v2_id);
            CDEBUG_LOG("pa use age_v2_id = [%u]", td.age_v2_id);
        }
    } else {
        if (td.new_age_id != 0) {
            _style_ctx.age = static_cast<pa::dsp::interface::Age>(td.new_age_id);
        } else {
            _style_ctx.age = static_cast<pa::dsp::interface::Age>(td.age_id);
        }
    }

    // set gender
    if (g_switches_on(kaiwu_user_gender)) {
        CDEBUG_LOG("proxy feedbs choose set_gender on");
        if (wise_dt_attr_info.gender_id != 0 || kaiwu_ctx->_kaiwu_gender == 0){
            _style_ctx.gender = static_cast
            <pa::dsp::interface::Gender>(wise_dt_attr_info.gender_id);
            CDEBUG_LOG("pa use upin_gender = [%u]", wise_dt_attr_info.gender_id);
        } else {
            if (kaiwu_ctx->_kaiwu_gender == KAIWU_GENDER_IS_MALE) {
                _style_ctx.gender = static_cast
                    <pa::dsp::interface::Gender>(SET_GENDER_MALE);
                CDEBUG_LOG("pa use kaiwu_geder = [%u], set = [%u]", 
                    KAIWU_GENDER_IS_MALE, SET_GENDER_MALE);
            } else {
                _style_ctx.gender = static_cast
                    <pa::dsp::interface::Gender>(SET_GENDER_FEMALE);
                CDEBUG_LOG("pa use kaiwu_geder = [%u], set = [%u]", 
                    KAIWU_GENDER_IS_FEMALE, SET_GENDER_FEMALE);
            }
        }
    } else {
        _style_ctx.gender = static_cast
            <pa::dsp::interface::Gender>(wise_dt_attr_info.gender_id);
    }
    
    // edu
    if (g_switches_on(add_new_intent) && td._is_req_intent) {
        // education
        if (intent_ctx->_kaiwu_education != 0) {
            if (intent_ctx->_kaiwu_education == KAIWU_EDU_PROF_GAOZHONG) {
                _style_ctx.edu = pa::dsp::interface::SENIOR;
            } else if (intent_ctx->_kaiwu_education == KAIWU_EDU_PROF_DAZHUAN) {
                _style_ctx.edu = pa::dsp::interface::BACHELOR;
            } else if (intent_ctx->_kaiwu_education == KAIWU_EDU_PROF_DAXUE) {
                _style_ctx.edu = pa::dsp::interface::MASTER;
            } else {
                _style_ctx.edu = pa::dsp::interface::UNKNOWN_EDU;
            }
            CDEBUG_LOG("pa request ctx set education %d", _style_ctx.edu);
        }
    } else {
        // education
        if (kaiwu_ctx->_kaiwu_education != 0) {
            if (kaiwu_ctx->_kaiwu_education == KAIWU_EDU_PROF_GAOZHONG) {
                _style_ctx.edu = pa::dsp::interface::SENIOR;
            } else if (kaiwu_ctx->_kaiwu_education == KAIWU_EDU_PROF_DAZHUAN) {
                _style_ctx.edu = pa::dsp::interface::BACHELOR;
            } else if (kaiwu_ctx->_kaiwu_education == KAIWU_EDU_PROF_DAXUE) {
                _style_ctx.edu = pa::dsp::interface::MASTER;
            } else {
                _style_ctx.edu = pa::dsp::interface::UNKNOWN_EDU;
            }
            CDEBUG_LOG("pa request ctx set education %d", _style_ctx.edu);
        }
    }
    
    // app_pkg_name
    CDEBUG_LOG("pamixer set deeplink info: app_pkg_name[%s], os_version[%s], app_version[%s]",
        aspreq.app_pkg_name, aspreq.android_version, aspreq.app_version);
    _style_ctx.app_pkg_name = aspreq.app_pkg_name;
    CDEBUG_LOG("pamixer set deeplink device_id[%s]", aspreq.device_id);
    // device_id
    _style_ctx.device_id = aspreq.device_id;
    _style_ctx.app_version = aspreq.app_version;
    
    // set cuid
    if (g_switches_on(user_search_info)) {
        if (td.aspreq_data.is_app_req && td.aspreq_data.mob_cuid[0] != 0) {
            // cuid
            _style_ctx.cu_id = td.aspreq_data.mob_cuid;
            CDEBUG_LOG("pa set request cuid:%s", td.aspreq_data.mob_cuid);
        }
    }

    // baidu id
    if (td.aspreq_data.baidu_id[0] != 0) {
        _style_ctx.baidu_id = td.aspreq_data.baidu_id;
        CDEBUG_LOG("pa set request baidu_id:%s", td.aspreq_data.baidu_id);
    }

    // set passport_id
    if (td.aspreq_data.passport_user_id > 0) {
        _style_ctx.passport_id = aspreq.passport_user_id;
    }
    
    // width & height
    if (1 == td._need_adapt_pic_size) {
        uint32_t pic_width = 0;
        uint32_t pic_height = 0;
        if ((0 == convert_to_uint32(td.aspreq_data.adapt_pic_width, &pic_width))
                && (0 == convert_to_uint32(td.aspreq_data.adapt_pic_height, &pic_height))) {
            CDEBUG_LOG("pa convert pic size success");
        }
        _style_ctx.pic_size_width = pic_width;
        _style_ctx.pic_size_height = pic_height;
        CDEBUG_LOG("pa need adapt pic size, width[%u], height[%u]",
                pic_width, pic_height);
    } else {
        CDEBUG_LOG("pa no need adapt pic size");
    }
   

    const ExrtResponse* exrt_resp = &pa_pre_ctx->ex_rt.get_exrt_resp();
    if (FLAGS_move_pa_bdrp_to_upin_phase && g_switches_on(move_pa_bdrp_to_upin_phase)) {
        exrt_resp = &pa_bdrp_ctx->ex_rt.get_exrt_resp();
    }

    if (exrt_resp->jdrt_status == PA_BDRP_SUCC) {
        const feed::JdRtInfo& info = exrt_resp->jdrt_info;
        for (int idx = 0; idx < info.idea_list_size(); idx++) {
            const auto& idea_info = info.idea_list(idx);

            if (idea_info.has_sessid()) {
                uint64_t sessid = idea_info.sessid();
                _style_ctx.exrt_sessid_map[create_sign_fs64(idea_info.idea_id(), 
                        static_cast<uint64_t>(pa::dsp::interface::EXRT_CUST_JD))] = sessid; 
            }
            if (idea_info.has_new_sessid()) {
                const std::string& new_sessid = idea_info.new_sessid();
                _style_ctx.string_type_exrt_sessid_map[create_sign_fs64(idea_info.idea_id(), 
                        static_cast<uint64_t>(pa::dsp::interface::EXRT_CUST_JD))] = new_sessid; 
            }
            
            if (g_switches_on(enable_exrt_ext_wildcard)) {
                ExrtExtraInfo info_array;
                if (idea_info.has_imp_ext()) {
                    info_array.imp_ext = idea_info.imp_ext().c_str();
                    CDEBUG_LOG("idea[%lu] add imp_ext[%s].", idea_info.idea_id(), idea_info.imp_ext().c_str());
                }
                if (idea_info.has_clk_ext()) {
                    info_array.clk_ext = idea_info.clk_ext().c_str();
                    CDEBUG_LOG("idea[%lu] add clk_ext[%s].", idea_info.idea_id(), idea_info.clk_ext().c_str());
                }
                if (idea_info.has_dp_ext()) {
                    info_array.dp_ext = idea_info.dp_ext().c_str();
                    CDEBUG_LOG("idea[%lu] add dp_ext[%s].", idea_info.idea_id(), idea_info.dp_ext().c_str());
                }
                _style_ctx.ideaid_to_exrt_info_map[idea_info.idea_id()] = info_array;
            }
        }
    }

    try {
        // mt_size_info_map
        if (g_switches_on(mt_mulit_size_info) 
                && !td.aspreq_data.mt_group_list.empty()) {
            for (size_t i = 0; i < td.aspreq_data.mt_group_list.size(); ++i) {
                mt_style_info mt_info = td.aspreq_data.mt_group_list[i];
                uint64_t mt_id = 0;
                if (!g_switches_on(enable_pa_adrest_cast_exception_catch)) {
                    mt_id = boost::lexical_cast<uint64_t>(mt_info.mt_id);
                } else {
                    try {
                        mt_id = boost::lexical_cast<uint64_t>(mt_info.mt_id);
                    } catch (const boost::bad_lexical_cast &e) {
                        CFATAL_LOG("lexical cast mt_id exception: %s", e.what());
                        continue;
                    }
                }
                if (mt_id == 0) {
                    continue;
                }
                const std::vector<uint64_t>* pa_mts = 
                    _mt_conf->convert_mt_to_pa_new(mt_id);
                if (!pa_mts) {
                    continue;
                }
                uint32_t w = mt_info.width;
                uint32_t h = mt_info.height;
                auto size_info = std::make_pair(w, h);
                for (auto & pa_mt : *pa_mts) {
                    if (_style_ctx.mt_size_info_map.set(pa_mt, size_info) == -1) {
                        CFATAL_LOG("pa failed to insert mt size info map");
                        break;
                    }
                    CDEBUG_LOG("pa add mt size info, mt[%llu], w[%u], h[%u]",
                            pa_mt, size_info.first, size_info.second);
                }
            }
        }
    } catch (...) {
        CFATAL_LOG("parse mt size info exception");
    }

    // 设置视频时长,文件大小过滤阈值
    if (g_switches_on(pa_enable_video_info_filter_fix)) {
        // 修正视频过滤阈值问题
        //
        feed::feedas::dict::VideoCmatchDurationLimitDict video_item;
        // 默认使用词典中的限制信息
        if (Dict::seek<PA_VIDEO_CMATCH_DURATION_LIMIT>(
                    _style_ctx.cmatch_id, &video_item) == xbuiltin::RESULT_FOUND) {
            _style_ctx.max_capacity = video_item.max_capacity();
            _style_ctx.max_duration = video_item.max_duration();
        }

        // 流量如果有下发有效的限制信息(阈值大于0), 则使用流量下发的限制信息覆盖词表中的限制信息
        if (aspreq.max_video_duration > 0) {
            _style_ctx.max_duration = aspreq.max_video_duration;
        }
        if (aspreq.video_file_size > 0) {
            _style_ctx.max_capacity = aspreq.video_file_size;
        }

        CDEBUG_LOG("pa video max duration and capacity for cmatch[%lu] is [%u] [%u]",
                _style_ctx.cmatch_id, _style_ctx.max_duration, _style_ctx.max_capacity);

    } else {
        feed::feedas::dict::VideoCmatchDurationLimitDict video_item;
        if (Dict::seek<PA_VIDEO_CMATCH_DURATION_LIMIT>(
                    _style_ctx.cmatch_id, &video_item) == xbuiltin::RESULT_FOUND) {
            _style_ctx.max_capacity = video_item.max_capacity();
        }
        _style_ctx.max_duration = aspreq.max_video_duration;
        CDEBUG_LOG("pa video max duration and capacity for cmatch[%lu] is [%u] [%u]",
                _style_ctx.cmatch_id, _style_ctx.max_duration, _style_ctx.max_capacity);
    }

    // component mt
    static const auto get_mt_id = [](uint64_t mt_id){
        return mt_id;
    };
    std::vector<uint64_t> comp_mt_ids;
    comp_mt_ids.reserve(32);
    CDEBUG_LOG("aspreq.mt_filter_list_new size[%d]", aspreq.mt_filter_list_new.size());
    for (size_t idx = 0; idx < aspreq.mt_filter_list_new.size(); idx++) {
        comp_mt_ids.clear();

        auto & comp_mt = aspreq.mt_filter_list_new[idx];

        CDEBUG_LOG("pa mt_filter[%s]", comp_mt.c_str());
        base::StringSplitter sp(comp_mt.c_str(), ',');
        if (sp) {
            uint64_t mt_id = strtoull(sp.field(), NULL, 10);
            ++sp;
            while (sp) {
                comp_mt_ids.push_back(strtoull(sp.field(), NULL, 10));
                ++sp;
            }
            _style_ctx.comp_mt_sign_blacklist.emplace(
                _style_ctx.get_comp_mt_sign(mt_id, comp_mt_ids, get_mt_id));

            if (comp_mt_ids.size() == 0) {
                CDEBUG_LOG("insert mt_id[%llu] to mt_filter_ids_to_bs", mt_id);
                // 给mt_filter_ids字段传的数据follow原来的逻辑，主MT从原生到闪投的转换在feedbs_mod中完成
                _style_ctx.mt_filter_ids_to_bs.emplace_back(mt_id);
            }
        }
    }

    _style_ctx.parse_pa_filter_mts(get_mt_conf(), _style_ctx.mt_filter_ids_to_bs);
    
    // gps info
    if (g_switches_on(add_gps_to_store) && aspreq.encoded_gps[0] != '\0') {
        _style_ctx.gps_info.set_gps_info(aspreq.encoded_gps);
    }
   
    // user locations
    if (g_switches_on(add_new_intent) && td._is_req_intent) {
        if (intent_ctx->_kaiwu_attr.kaiwu_user_locations.current_locations_size() != 0
                || intent_ctx->_kaiwu_attr.kaiwu_user_locations.historical_locations_size() != 0) {
            _style_ctx.user_locations = &intent_ctx->_kaiwu_attr.kaiwu_user_locations;
            CDEBUG_LOG("feedproxy_req insert user_locations[%s].", 
                    _style_ctx.user_locations->DebugString().c_str());
        }
    } else {
        if (kaiwu_ctx->_kaiwu_attr.kaiwu_user_locations.current_locations_size() != 0
                || kaiwu_ctx->_kaiwu_attr.kaiwu_user_locations.historical_locations_size() != 0) {
            _style_ctx.user_locations = &kaiwu_ctx->_kaiwu_attr.kaiwu_user_locations;
            CDEBUG_LOG("feedproxy_req insert user_locations[%s].",
                    _style_ctx.user_locations->DebugString().c_str());
        }
    }
  
    uint64_t pid = td.aspreq_data.region_idx[0];
    uint64_t cid = td.aspreq_data.region_idx[1];
    if (!g_switches_on(use_intent_pid_cid)) {
        if (g_switches_on(add_intent_location) && td.src_info != NULL && 
                td.src_info->src_params().intent_location_alive() == 1) {
            if (0 == td.afd_pid && 0 == td.intent_pid) {
                pid = td.tl_pid;
                cid = td.tl_cid;
                CDEBUG_LOG("use tianlu pid[%d] cid[%d]", td.tl_pid, td.tl_cid);
            }  else if (0 == td.intent_pid) {
                pid = td.afd_pid;
                cid = td.afd_cid;
                CDEBUG_LOG("use afd pid[%d] cid[%d]", td.afd_pid, td.afd_cid);
            } else {
                pid = td.intent_pid;
                cid = td.intent_cid;
                CDEBUG_LOG("new use intent pid[%d] cid[%d]", td.intent_pid, td.intent_cid);
            }
        } else {
            if (0 == td.afd_pid) {
                pid = td.tl_pid;
                cid = td.tl_cid;
                CDEBUG_LOG("use tianlu pid[%d] cid[%d]", td.tl_pid, td.tl_cid);
            }  else {
                pid = td.afd_pid;
                cid = td.afd_cid;
                CDEBUG_LOG("use afd pid[%d] cid[%d]", td.afd_pid, td.afd_cid);
            }
        }
    }

    _style_ctx.province_id = pid;
    // 直辖市city == province
    if (_style_ctx.province_id == 1 || _style_ctx.province_id == 2
            || _style_ctx.province_id == 3 || _style_ctx.province_id == 33) {
        _style_ctx.city_id = _style_ctx.province_id;
        _style_ctx.district_id = cid;
    } else {
        _style_ctx.city_id = cid;
        _style_ctx.district_id = 0; // 暂时没有区县id
    }
    CDEBUG_LOG("cur_province: %u, cur_city: %u, district_id: %u",
               _style_ctx.province_id, _style_ctx.city_id, _style_ctx.district_id);
    
    if (_style_ctx.user_locations) {
        auto& user_locations = *_style_ctx.user_locations;
        // 商圈id
        _style_ctx.region_id = 0;
        if ((user_locations.current_locations_size() >= 1) &&
            user_locations.current_locations(0).region_size() >= 1) {
            _style_ctx.region_id = user_locations.current_locations(0).region(0);
            CDEBUG_LOG("current_location: region: %lu", _style_ctx.region_id);
        }
    }

    return 0;
}

int PaAdrestProcessQueryCtx::parse_mt_content(advt_data_t& adv, PaIdea* idea) {
    const char* APP_NAME = "app_name";
    const char* APK_NAME = "apk_name";
    const char* APP_ID = "app_id";
    const char* DOC_ID = "doc_id";
    const char* APP_VERSION = "app_version";
    const char* DEVELOPER_NAME = "developer_name";
    const char* HAS_PERMISSION = "has_permission";
    const char* PRIVACY_URL = "privacy_url";
    const char* SCORE = "score";
    const char* PERMISSION_HEX = "permission_hex";
    const char* APP_URL = "app_url";
    const char* URL_TYPE = "url_type"; 
    // vertical poster
    const char* FIELDS_KEY = "fields";
    const char* KEY = "key";
    const char* VALUE = "value";
    const char* IMAGE = "image";
    const char* URL_KEY = "url";
    const char* TEXT= "text";
    const char* H_POSTER = "horizontalCover";
    const char* V_POSTER = "poster";
    const char* VIDEO_URL = "videoUrl";
    const char* VIDEO_TEXT1= "videoText1";
    const char* VIDEO_TEXT2= "videoText2";
    try {
        bsl::ResourcePool* p_resource_pool = (FLAGS_besas_enable_main_sf) ? im::GlobalMempool::instance()->create_ex<bsl::ResourcePool>() : REQ_RP(_q_ctx);
        bsl::var::JsonDeserializer jd(*p_resource_pool);
        const bsl::var::IVar& content_ivar = jd.deserialize(adv.mt_json);
        if (!content_ivar.is_dict()) {
            CDEBUG_LOG("adv[%llu] content[%s] is not dict", adv.winfo_id, adv.mt_json);
            return 0;
        }
        if (!content_ivar.get(URL_TYPE).is_null()) {
            idea->download_url_type = content_ivar[URL_TYPE].to_string().c_str();
        }
        if (!content_ivar.get(APP_NAME).is_null()) {
            idea->download_app_name = content_ivar[APP_NAME].to_string().c_str();
        }
        if (!content_ivar.get(APK_NAME).is_null()) {
            idea->download_apk_name = content_ivar[APK_NAME].to_string().c_str();
        }
        if (!content_ivar.get(APP_ID).is_null()) {
            idea->download_app_id = content_ivar[APP_ID].to_string().c_str();
        }
        if (!content_ivar.get(DOC_ID).is_null()) {
            idea->download_doc_id = content_ivar[DOC_ID].to_string().c_str();
        }
        if (!content_ivar.get(APP_VERSION).is_null()) {
            idea->download_app_version = content_ivar[APP_VERSION].to_string().c_str();
        }
        //
        if (!content_ivar.get(DEVELOPER_NAME).is_null()) {
            idea->download_developer_name = content_ivar[DEVELOPER_NAME].to_string().c_str();
        }
        if (!content_ivar.get(HAS_PERMISSION).is_null()) {
            idea->download_has_permission = content_ivar[HAS_PERMISSION].to_uint64();
        }
        if (!content_ivar.get(PRIVACY_URL).is_null()) {
            idea->download_privacy_url = content_ivar[PRIVACY_URL].to_string().c_str();
        }
        if (!content_ivar.get(SCORE).is_null()) {
            idea->download_app_score = content_ivar[SCORE].to_double();
        }
        if (g_switches_on(bes_trans_permission_hex) && !content_ivar.get(PERMISSION_HEX).is_null()) {
            idea->download_permission_hex = content_ivar[PERMISSION_HEX].to_string().c_str();
            CDEBUG_LOG("got permission_hex[%s] from mt_json", idea->download_permission_hex.c_str());
        }
        if (!content_ivar.get(APP_URL).is_null()) {
            idea->download_ios_app_url = content_ivar[APP_URL].to_string().c_str();
        }
        if (content_ivar.get(FIELDS_KEY).is_null()
                || !content_ivar.get(FIELDS_KEY).is_array()) {
            CDEBUG_LOG("adv[%llu] content[%s] is not dict or no fields", adv.winfo_id, adv.mt_json);
            return 0;
        }

        const bsl::var::IVar& fields_var = content_ivar[FIELDS_KEY];
        for (size_t i = 0; i < fields_var.size(); ++i) {
            const bsl::var::IVar& field_var = fields_var[i];
            if (!field_var.is_dict()) {
                continue;
            }
            CDEBUG_LOG("fields [%zu] member", i);
            const bsl::var::IVar& img_var = field_var[IMAGE];
            const bsl::var::IVar& var = field_var[URL_KEY];
            const bsl::var::IVar& text_var = field_var[TEXT];

            if (img_var.is_dict() && !img_var.get(KEY).is_null() && !img_var.get(VALUE).is_null()) { 
                CDEBUG_LOG("image field key[%s] value[%s]", img_var[KEY].to_string().c_str(), img_var[VALUE].to_string().c_str());
                if (strncmp(img_var[KEY].to_string().c_str(), H_POSTER, strlen(H_POSTER)) == 0) {
                    CDEBUG_LOG("image field key matches [horizontalCover]");
                    // content_info.has_ziti_horizon_cover_img = true;
                    if (has_product_template(img_var[VALUE].to_string().c_str())) {
                        idea->horizontal_poster = "";
                        CDEBUG_LOG("horizonCover[%s] has template flag, discard", img_var[VALUE].to_string().c_str());
                    } else {
                        idea->horizontal_poster = img_var[VALUE].to_string().c_str();
                        CDEBUG_LOG("product adv idea[%llu] mt_id[%lu] has horizontal cover[%s]", 
                                idea->idea_id, adv.pa_mt_id, idea->horizontal_poster);
                    }
                } else if (strncmp(img_var[KEY].to_string().c_str(), V_POSTER, strlen(V_POSTER)) == 0) {
                    CDEBUG_LOG("image field key matches [poster]");
                    if (has_product_template(img_var[VALUE].to_string().c_str())) {
                        idea->vertical_poster = "";
                        CDEBUG_LOG("poster[%s] has template flag, discard", img_var[VALUE].to_string().c_str());
                    } else {
                        idea->vertical_poster = img_var[VALUE].to_string().c_str(); 
                        CDEBUG_LOG("product adv idea[%llu] mt_id[%lu] has vertical poster[%s]", 
                                idea->idea_id, adv.pa_mt_id, idea->vertical_poster);
                    }
                }
            } else if (var.is_dict() && !var.get(KEY).is_null() && !var.get(VALUE).is_null()) { 
                CDEBUG_LOG("url field key[%s] value[%s]", var[KEY].to_string().c_str(), var[VALUE].to_string().c_str());
                if (strncmp(var[KEY].to_string().c_str(), VIDEO_URL, strlen(VIDEO_URL)) == 0) {
                    CDEBUG_LOG("url field key matches [videoUrl]");
                    if (has_product_template(var[VALUE].to_string().c_str())) {
                        idea->vertical_video = "";
                        CDEBUG_LOG("vertical_video[%s] has template flag, discard", var[VALUE].to_string().c_str());
                    } else {
                        idea->vertical_video = var[VALUE].to_string().c_str(); 
                        CDEBUG_LOG("product adv idea[%llu] mt_id[%lu] has video_url[%s]", 
                                idea->idea_id, adv.pa_mt_id, idea->vertical_video);
                    }
                }
            } else if (text_var.is_dict() && !text_var.get(KEY).is_null() && !text_var.get(VALUE).is_null()) {
                CDEBUG_LOG("text field key[%s] value[%s]", text_var[KEY].to_string().c_str(), text_var[VALUE].to_string().c_str());
                if (text_var[KEY].to_string() == VIDEO_TEXT1) {
                    CDEBUG_LOG("test_var field key matches [videoText1]");
                    idea->video_text1 = text_var[VALUE].to_string().c_str(); 
                    CDEBUG_LOG("product adv idea[%llu] mt_id[%lu] has videoText1[%s]", 
                                idea->idea_id, adv.pa_mt_id, idea->video_text1.c_str());
                } else if (text_var[KEY].to_string() == VIDEO_TEXT2) {
                    CDEBUG_LOG("test_var field key matches [videoText2]");
                    idea->video_text2 = text_var[VALUE].to_string().c_str(); 
                    CDEBUG_LOG("product adv idea[%llu] mt_id[%lu] has videoText2[%s]", 
                                idea->idea_id, adv.pa_mt_id, idea->video_text2.c_str());
                }
            }
        }
    } catch (...) {
        CWARNING_LOG("catch exception when parse vertical poster, adv[%llu]", adv.winfo_id);
        return -1;
    }

    return 0;
}

int PaAdrestProcessQueryCtx::select_element_huitu_template(advt_data_t& adv, PaIdea* idea) {
    CDEBUG_LOG("select element huitu template");
    if (!adv.is_program_idea) {
        return 0;
    }

    std::map<uint32_t, std::vector<pa_huitu_index_t *>> etype_huitu_map;

    if (g_switches_on(pa_enable_huitu_index_list)) {
        for (auto& huitu_index: adv.pa_idea_info.huitu_index_list) {
            for (const auto& mt_id: huitu_index.mt_list) {
                auto etype = get_etype_by_element_mt(mt_id);
                if (etype < 0) {
                    continue;
                }
                CDEBUG_LOG("find etype[%d] for mtid[%llu] and huitu_index[%llu], insert",
                        etype, mt_id, huitu_index.huitu_id);
                etype_huitu_map[etype].emplace_back(&huitu_index);
            }
        }
    
        CDEBUG_LOG("set etype_huitu_map by huitu_index_list, NOT READY YET");
    }

    //  2.遍历元素从倒排中找到慧图list进行赋值并优选
    for (auto& element: idea->program_element_item_list) {
        if (etype_huitu_map.find(element.etype) == etype_huitu_map.end()) {
            CDEBUG_LOG("element not use huitu, elementid:%lu, etype:%d",
                element.element_id, element.etype);
            continue;
        }
        element.huitu_index_list = etype_huitu_map[element.etype];
        CDEBUG_LOG("elementid:%lu, etype:%d, huitu list size:%d",
            element.element_id, element.etype, element.huitu_index_list.size());

        if (element.huitu_index_list.empty()) {
            continue;
        }

        // 按权重选择唯一的慧图模板
        SelectUtil::weight_truncate_select(
                element.huitu_index_list.begin(),
                element.huitu_index_list.end(),
                1, [](const pa_huitu_index_t * p_huitu_index) { return p_huitu_index->weight; });

        element.huitu = element.huitu_index_list[0];
        element.huitu->selected_huitu = 0;
        CDEBUG_LOG("select huitu element, etype:%d, huitu_id:%lu, ori huitu list size:%d",
                element.etype, element.huitu->huitu_id, element.huitu_index_list.size());
    }

    return 0;
}

int PaAdrestProcessQueryCtx::get_etype_by_element_mt(uint64_t mt_id) {
    const auto& etype_mt_infos = PD()->pa_program_idea_conf->etype_mt_infos();
    for (int idx = 0; idx < etype_mt_infos.size(); ++idx) {
        const auto& etype_mt = etype_mt_infos.Get(idx);
        for (auto& mt : etype_mt.element_mt_ids()) {
            if (mt == mt_id) {
                return etype_mt.etype();
            }
        }
    }
    CWARNING_LOG("cant find match etype, mt_id:%lu", mt_id);
    return -1;
}

const PaMtRequirement* PaAdrestProcessQueryCtx::get_mt_requirement(uint64_t mt_id) {
    const PaMtRequirement* mt_requirement = NULL;
    mt_requirement = _mt_conf->get_mt_requirement(mt_id);

    // 商品广告不可能为NULL
    if (mt_requirement == NULL) {
        CWARNING_LOG("[mt=%lu] cant find mt requirement", mt_id);
        return NULL;
    }

    if (!mt_requirement->is_product_mt()) {
        return mt_requirement; // 非商品广告MT不需要解析特殊回传字段
    }
    if (!mt_requirement->idea_requirement().has_title_key()
            || mt_requirement->idea_requirement().title_key().empty()) {
        CWARNING_LOG("[mt=%lu] requirement has no title_key", mt_id);
        return NULL;
    }
    if (!mt_requirement->idea_requirement().has_desc_key()
            || mt_requirement->idea_requirement().desc_key().empty()) {
        CWARNING_LOG("[mt=%lu] requirement has no desc_key", mt_id);
        return NULL;
    }
    if (!mt_requirement->idea_requirement().has_click_url_key()
            || mt_requirement->idea_requirement().click_url_key().empty()) {
        CWARNING_LOG("[mt=%lu] requirement has no click_url_key.", mt_id);
        return NULL;
    }

    return mt_requirement;
}

int PaProdMaterialParallelRequest::set_data(im::remix::QueryContext* ctx) {
    CHECK_FATAL_RETURN(ctx != NULL);
    _q_ctx = ctx;
    return 0;
}

int PaProdMaterialParallelRequest::fill_request(xbox::XboxHandle* handler) {
    CHECK_FATAL_RETURN(handler != NULL);
    ThreadData& td = TD(_q_ctx);
    adv_list_t& advlist = td.original_advlist;

    PaAdrestProcessQueryCtx* pa_adrest_ctx =
        dynamic_cast<PaAdrestProcessQueryCtx*>(GET_MODULE_CONTEXT(_q_ctx, PaAdrestProcessModule));
    CHECK_FATAL_RETURN(pa_adrest_ctx != NULL);
    std::unordered_map<uint64_t, uint32_t>& product_key_index_map = 
        pa_adrest_ctx->get_product_key_index_map();

    for (auto pair : product_key_index_map) {
        // 遍历商品，添加xbox key
        uint64_t product_id = pair.first;
        // add pid into xbox key list 
        handler->add_key("%llu", product_id);
        CDEBUG_LOG("add xbox key pid[%llu], index[%u]",
                product_id, _key_size);
        ++_key_size;
    } 

    CDEBUG_LOG("finish add xbox key, add %u key totally", _key_size);
    
    return handler->key_count();
}

int PaProdMaterialParallelRequest::parse_response(xbox::XboxHandle* handler) {
    CHECK_FATAL_RETURN(handler != NULL);
    ::xbox::RawResultSet result;
    if (handler->get_result(&result) < 0) {
        CWARNING_LOG("product material xbox table, get result failed");
        return -1;
    }
    CDEBUG_LOG("product material xbox table get result size[%u]",
            static_cast<uint32_t>(result.size()));

    ThreadData& td = TD(_q_ctx);
    adv_list_t& advlist = td.original_advlist;
    
    PaAdrestProcessQueryCtx* pa_adrest_ctx =
        dynamic_cast<PaAdrestProcessQueryCtx*>(GET_MODULE_CONTEXT(_q_ctx, PaAdrestProcessModule));
    CHECK_FATAL_RETURN(pa_adrest_ctx != NULL);
    std::unordered_map<uint64_t, uint32_t>& product_key_index_map = 
            pa_adrest_ctx->get_product_key_index_map();
    const std::vector<PaProduct*>& product_vec = pa_adrest_ctx->get_product_vec();

    if (result.size() != product_key_index_map.size()) {
        CFATAL_LOG("xbox response size[%u] is different with key size[%u]",
                result.size(), product_key_index_map.size());
        return -1;
    }
    
    pa_product_material::XboxPaProductDetailResponse xbox_pa_product_detail;
    feed::feedas::pa_material::ShantouPaadrestNew xbox_product_schema_new;

    size_t pid_idx = 0;
    for (auto pair : product_key_index_map) {
        do {
            uint64_t product_id = pair.first;
            PaProduct* product = pa_adrest_ctx->get_product(product_id);
            if (product == NULL) {
                CFATAL_LOG("failed to get product[%llu]", product_id);
                break;
            }
            // 先将商品置为 invalid，parse field 成功后召回
            product->is_valid = false;

            if (g_switches_on(pa_product_material_xbox_update)) {
                xbox_product_schema_new.Clear();
                xbox::xbox_result_status_t status 
                    = feed::feedas::pa_material::ShantouPaadrestNew::extract(result, 
                        pid_idx, &xbox_product_schema_new);
                if (status == xbox::XBOX_RESULT_NOT_FOUND) {
                    pa_adrest_ctx->get_monitor().product_xbox_miss_count++;
                    CWARNING_LOG("product[%llu] not found material form xbox", product_id);
                    break;
                } else if (status != xbox::XBOX_RESULT_OK) {
                    pa_adrest_ctx->get_monitor().product_xbox_error_count++;
                    CWARNING_LOG("product[%llu] get materail from xbox failed", product_id);
                    break;
                }

                if (parse_product_by_proto(xbox_product_schema_new, product) != 0) {
                    CWARNING_LOG("product_id[%llu] parse product material failed", product_id);
                    break;
                }            
                if (xbox_product_schema_new.has_huitu_videos()) {
                    product->huitu_videos = std::move(*xbox_product_schema_new.mutable_huitu_videos());
                    CDEBUG_LOG("pid[%llu] get huitu_videos[%s] from xbox",
                        product_id, product->huitu_videos.c_str());
                }
                if (set_product_specific_fields(product) !=0) {
                    break;
                }
            } else {          
                xbox_pa_product_detail.Clear();
                xbox::xbox_result_status_t status
                    = pa_product_material::XboxPaProductDetailResponse
                        ::extract(result, pid_idx, &xbox_pa_product_detail);
                CDEBUG_LOG("extract xbox key pid[%llu], index[%zu]", product_id, pid_idx);
                if (status == xbox::XBOX_RESULT_NOT_FOUND) {
                    pa_adrest_ctx->get_monitor().product_xbox_miss_count++;
                    CWARNING_LOG("product[%llu] not found material form xbox", product_id);
                    break;
                } else if (status != xbox::XBOX_RESULT_OK) {
                    pa_adrest_ctx->get_monitor().product_xbox_error_count++;
                    CWARNING_LOG("product[%llu] get materail from xbox failed", product_id);
                    break;
                }
                    
                if (!xbox_pa_product_detail.has_content()) {
                    CWARNING_LOG("product[%llu] get no content xbox response", product_id);
                    break;
                }
                
                product->raw_product =
                    std::move(*xbox_pa_product_detail.mutable_content());
                if (xbox_pa_product_detail.has_huitu_videos()) {
                    product->huitu_videos = 
                        std::move(*xbox_pa_product_detail.mutable_huitu_videos());
                    CDEBUG_LOG("pid[%llu] get huitu_videos[%s] from xbox",
                        product_id, product->huitu_videos.c_str());
                }
                
                if (parse_product(*product, product->is_sec_kill) != 0) {
                    CWARNING_LOG("product_id[%llu] parse product material failed", product_id);
                    break;
                }
            }

            product->is_valid = true;
            CDEBUG_LOG("pid[%llu] set valid after get material and check it", product_id);
        } while (0);

        pid_idx++;
    }
        
    for (adv_list_t::iterator it = advlist.begin(); it != advlist.end(); ++it) {
        advt_data_t& adv = *(*it);
        
        // 活动类物料无需请求xbox, 若动态商品广告商品数为0，则同样不请求xbox
        if (!adv.is_pa_refactor
                || !adv.is_valid_pastore
                // || adv.filter_reason != pa::dsp::interface::PRODUCT_MATERIAL_FAILED
                || adv.ad_type != pa::dsp::interface::PRODUCT_CREATIVE
                || adv.product_list.size() == 0) {
            continue;
        }
        
        CDEBUG_LOG("product post xbox process for adv[%llu]", adv.winfo_id);
           
        // compact product list
        pa_adrest_ctx->compact_product_list(&adv);

        if (check_product_field(&adv) != 0) {
            CDEBUG_LOG("check product field failed, adv[%llu]", adv.winfo_id);
            adv.set_pastore_invalid(PA_FIELD_CHECK_FAILED_FLT_NUM);
            continue;
        }
        
        if (adv.product_list.size() <
                (size_t) adv.pa_idea_info.min_product_num) {
            CDEBUG_LOG("adrest return too few product[%d<%d], adv[%llu]",
                    adv.product_list.size(), adv.pa_idea_info.min_product_num, adv.winfo_id);
            adv.set_pastore_invalid(PA_PRODUCT_MATERIAL_FAILED_FLT_NUM);
        } else if (adv.product_list.size() >
                (size_t) adv.pa_idea_info.max_product_num) {
            adv.product_list.resize(adv.pa_idea_info.max_product_num);
        }
    }

    return 0;
}

int PaProdMaterialParallelRequest::parse_product_by_proto(
    const feed::feedas::pa_material::ShantouPaadrestNew& product_info, PaProduct* product) {
    if (product == nullptr) {
        return -1;
    }
    if (product_info.key_name_size() == 0 || product_info.key_name_size() != product_info.value_index_size()) {
        CWARNING_LOG("product[%lu] kv size error[%u][%u].", 
            product->product_id, product_info.key_name_size(), product_info.value_index_size());
        return -1;
    }
    try {
        for (int i = 0; i < product_info.key_name_size(); ++i) {
            int value_idx = product_info.value_index(i);
            if (value_idx >= product_info.values_size() || value_idx < 0) {
                CFATAL_LOG("product[%lu] value idx[%d] exceed limit[%lu].", 
                    product->product_id, value_idx, product_info.values_size());
                return -1;
            }
            std::string key = product_info.key_name(i);
            uint64_t sign = create_sign64(key);
            CDEBUG_LOG("parse product sign[%lu] for key[%s].", sign, key.c_str());
            std::string value_str = product_info.values(value_idx);
            STRING_POOL_COPY_RETURN_WITH_LEN(_q_ctx, value, value_str.size() + 1, value_str.c_str(), value_str.size());
           
            if (sign == CITY_PRICE_KEY_SIGN || sign == CITY_DISCOUNT_KEY_SIGN) {
                const char* p_price = parse_city_value(value);
                if (p_price == NULL) {
                    continue;
                }
                product->field_map[sign] = p_price;
                CDEBUG_LOG("parse product sign[%lu] for key[%s], value[%s]", sign, key.c_str(), p_price);
                continue;
            } else if (sign == SEC_KILL_KEY_SIGN) {
                bsl::ResourcePool* resource_pool = (FLAGS_besas_enable_main_sf) ? im::GlobalMempool::instance()->create_ex<bsl::ResourcePool>() : REQ_RP(_q_ctx);
                CHECK_FATAL_RETURN(resource_pool);
                bsl::var::JsonDeserializer jd(*resource_pool);
                const bsl::var::IVar& sec_kill_info = jd.deserialize(value);
                base::FlatMap<uint64_t, const char*> sec_kill_info_map;
                sec_kill_info_map.init(SEC_KILL_INFO_NUM);
                if (parse_sec_kill(sec_kill_info, sec_kill_info_map) != 0) {
                    CWARNING_LOG("parse product[%llu] sec kill info failed", product->product_id);
                    continue;
                }
                for (base::FlatMap<uint64_t, const char*>::const_iterator it = sec_kill_info_map.begin();
                        it != sec_kill_info_map.end(); ++it) {
                    product->field_map[it->first] = it->second;
                }
                continue;
            }
            product->field_map[sign] = value;
            CDEBUG_LOG("parse product sign[%lu] for key[%s], value[%s]", sign, key.c_str(), value);
            // 单品三图优先使用主图，需要知道adrest返回了哪些图片 key
            if (CONSTANT::is_product_image_key(key.c_str())) {
                CDEBUG_LOG("parse product image field [%llu], key[%s], index[%d], sign[%lu], value[%s]",
                        product->product_id, key.c_str(), get_expand_index(key.c_str()), sign, value);
                product->image_key_url_map[get_expand_index(key.c_str())] = value;
            } else if (CONSTANT::is_pc_image_key(key.c_str())) { 
                // 结构化2.0支持解析pcImage wiseImage字段
                int idx = 1;
                for (base::StringSplitter s_p(value, ';'); 
                        s_p && idx < CONSTANT::product_pc_image_index_sign_length(); ++s_p, ++idx) {
                    std::string image_url(s_p.field(), s_p.length());
                    STRING_POOL_COPY_RETURN_WITH_LEN(_q_ctx, tmp_image, MAX_FINAL_MT_CONTENT_LEN,
                            image_url.c_str(), image_url.size());
                    product->field_map[CONSTANT::product_pc_image_index_sign(idx)] = tmp_image;
                    CDEBUG_LOG("product[%llu] pc image key[%s], value[%s]", 
                        product->product_id, key.c_str(), tmp_image);
                }
            } else if (CONSTANT::is_wise_image_key(key.c_str())) {
                int idx = 1;
                for (base::StringSplitter s_p(value, ';'); 
                        s_p && idx < CONSTANT::product_wise_image_index_sign_length(); ++s_p, ++idx) {
                    std::string image_url(s_p.field(), s_p.length());
                    STRING_POOL_COPY_RETURN_WITH_LEN(_q_ctx, tmp_image, MAX_FINAL_MT_CONTENT_LEN,
                            image_url.c_str(), image_url.size());
                    product->field_map[CONSTANT::product_wise_image_index_sign(idx)] = tmp_image;
                    CDEBUG_LOG("product[%llu] wise image key[%s], value[%s]", 
                        product->product_id, key.c_str(), tmp_image);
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
    return 0;
}

int PaProdMaterialParallelRequest::set_product_specific_fields(PaProduct* product) {
    if (product == nullptr) {
        return -1;
    }
    STRING_POOL_RETURN(_q_ctx, p_pid, SMALL_STR_LEN, "%llu", product->product_id);
    product->field_map[INNER_PRODUCT_ID_sign()] = p_pid;
    // 根据product_id查询定制的adrest物料信息
    // 合成视频实验
    // 背景说明:对于部分无视频能力的客户,闪投借助视频凤巢的能力,以商品库图片为原信息合成video
    // 合成的video直接通过挂词表推到线上进行实验
    //
    // step1:移除adrest返回的key=VIDEO_KEY;value=DEFAULT_VIDEO_URL的物料信息
    // 因为这部分数据是人工插入到BMC的,只为通过审核,应该强避免出到线上
    // step2:对于命中的product_id插入词表定制的adrest material
    const char** ptr = product->field_map.seek(VIDEO_KEY_SIGN);
    if (ptr && *ptr
        && (strcmp(*ptr, DEFAULT_VIDEO_URL) == 0
        || strcmp(*ptr, DEFAULT_VIDEO_URL_BMC) == 0)) {
        product->field_map.erase(VIDEO_KEY_SIGN);
        CDEBUG_LOG("remove key:%s with value:%s succ.", VIDEO_KEY, *ptr);
    }

    // 特殊逻辑, 目前ios ulink调起未向客户明示，由业务端挑选投放ios+deeplink的单元在mt_content中刷上ulkUrl:${ulkUrl}字段.
    // 然而单元投放deeplink(商品包含deeplink), 并不能保证该单元所圈商品组中所有商品都包含ulkUrl, 假如不包含则会渲染失败.
    // 因此在这里为每个商品添加一个默认的ulkUrl空值, 防止渲染失败
    uint64_t ulk_url_sign = create_sign64(ULK_URL_BMC_KEY);
    const char** ukl_url_ptr = product->field_map.seek(ulk_url_sign);
    if (ukl_url_ptr == nullptr || *ukl_url_ptr == nullptr) {
        product->field_map[ulk_url_sign] = EMPTY_STR;
    }
    uint64_t ulk_scheme_sign = create_sign64(ULK_SCHEME_BMC_KEY);
    const char** ukl_scheme_ptr = product->field_map.seek(ulk_scheme_sign);
    if (ukl_scheme_ptr == nullptr || *ukl_scheme_ptr == nullptr) {
        product->field_map[ulk_scheme_sign] = EMPTY_STR;
    }
    return 0;
}

int PaProdMaterialParallelRequest::parse_product(PaProduct& product, bool is_sec_kill) {
    if (PD()->pa_adrest_conf->parse_adrest_meta_type() == 2 || is_sec_kill) {
        if (parse_product_by_json(product) != 0) {
            CWARNING_LOG("product[%llu], parse_product_by_json failed",
                             product.product_id);
            return -1;
        }
    } else if (PD()->pa_adrest_conf->parse_adrest_meta_type() == 1) {
        if (parse_product_by_raw(product) != 0) {
            CWARNING_LOG("product[%llu], parse_product_by_raw failed",
                             product.product_id);
            return -1;
        }
    } else {
        if (parse_product_by_json_to_proto(product) != 0) {
            CWARNING_LOG("product[%llu], parse_product_by_json_to_proto failed",
                             product.product_id);
            return -1;
        }
    }
    
    // 根据product_id查询定制的adrest物料信息
    // 合成视频实验
    // 背景说明:对于部分无视频能力的客户,闪投借助视频凤巢的能力,以商品库图片为原信息合成video
    // 合成的video直接通过挂词表推到线上进行实验
    //
    // step1:移除adrest返回的key=VIDEO_KEY;value=DEFAULT_VIDEO_URL的物料信息
    // 因为这部分数据是人工插入到BMC的,只为通过审核,应该强避免出到线上
    // step2:对于命中的product_id插入词表定制的adrest material
    const char** ptr = product.field_map.seek(VIDEO_KEY_SIGN);
    if (ptr && *ptr
        && (strcmp(*ptr, DEFAULT_VIDEO_URL) == 0
        || strcmp(*ptr, DEFAULT_VIDEO_URL_BMC) == 0)) {
        product.field_map.erase(VIDEO_KEY_SIGN);
        CDEBUG_LOG("remove key:%s with value:%s succ.", VIDEO_KEY, *ptr);
    }

    // 特殊逻辑, 目前ios ulink调起未向客户明示，由业务端挑选投放ios+deeplink的单元在mt_content中刷上ulkUrl:${ulkUrl}字段.
    // 然而单元投放deeplink(商品包含deeplink), 并不能保证该单元所圈商品组中所有商品都包含ulkUrl, 假如不包含则会渲染失败.
    // 因此在这里为每个商品添加一个默认的ulkUrl空值, 防止渲染失败
    uint64_t ulk_url_sign = create_sign64(ULK_URL_BMC_KEY);
    const char** ukl_url_ptr = product.field_map.seek(ulk_url_sign);
    if (ukl_url_ptr == nullptr || *ukl_url_ptr == nullptr) {
        product.field_map[ulk_url_sign] = EMPTY_STR;
    }
    uint64_t ulk_scheme_sign = create_sign64(ULK_SCHEME_BMC_KEY);
    const char** ukl_scheme_ptr = product.field_map.seek(ulk_scheme_sign);
    if (ukl_scheme_ptr == nullptr || *ukl_scheme_ptr == nullptr) {
        product.field_map[ulk_scheme_sign] = EMPTY_STR;
    }

    return 0;
}

int PaProdMaterialParallelRequest::parse_product_by_json(PaProduct& product) {
    bsl::ResourcePool* resource_pool = (FLAGS_besas_enable_main_sf) ? im::GlobalMempool::instance()->create_ex<bsl::ResourcePool>() : REQ_RP(_q_ctx);
    CHECK_FATAL_RETURN(resource_pool);

    static const char* FIELDS_KEY = "fields";
    base::FlatMap<uint64_t, const char*> sec_kill_info_map;
    sec_kill_info_map.init(SEC_KILL_INFO_NUM);
    try {
        bsl::var::JsonDeserializer jd(*resource_pool);
        const bsl::var::IVar& product_ivar = jd.deserialize(product.raw_product.c_str());
        if (!product_ivar.is_dict() || product_ivar.get(FIELDS_KEY).is_null()
                || !product_ivar.get(FIELDS_KEY).is_array()) {
            CWARNING_LOG("product[%llu] meta error", product.product_id);
            return -1;
        }

        const bsl::var::IVar& fields_var = product_ivar[FIELDS_KEY];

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

                uint64_t sign = create_sign64(p_key);
                if (sign == SEC_KILL_KEY_SIGN) {
                    const bsl::var::IVar& sec_kill_info = jd.deserialize(p_value);
                    if (parse_sec_kill(sec_kill_info, sec_kill_info_map) != 0) {
                        CWARNING_LOG("parse product[%llu] failed", product.product_id);
                        continue;
                    }
                } else if (sign == CITY_PRICE_KEY_SIGN || sign == CITY_DISCOUNT_KEY_SIGN) {
                    const char* p_price = parse_city_value(p_value);
                    if (p_price == NULL) {
                        CWARNING_LOG("parse product[%llu] city price failed",
                                         product.product_id);
                        continue;
                    }
                    product.field_map[sign] = p_price;
                    CDEBUG_LOG("parse product[%lu], key[%s], sign[%lu], value[%s]",
                                  product.product_id, p_key, sign, p_price);
                } else {
                    product.field_map[sign] = p_value;
                    CDEBUG_LOG("parse product[%lu], key[%s], sign[%lu], value[%s]",
                                  product.product_id, p_key, sign, p_value);
                }
            }
        }
    } catch (bsl::Exception& e) {
        CWARNING_LOG("catch exception when parse product[%llu] meta, msg[%s]",
                         product.product_id, e.what());
        return -1;
    } catch (...) {
        CWARNING_LOG("catch exception when parse product[%llu] meta",
                         product.product_id);
        return -1;
    }

    STRING_POOL_RETURN(_q_ctx, p_pid, SMALL_STR_LEN, "%llu", product.product_id);
    product.field_map[INNER_PRODUCT_ID_sign()] = p_pid;

    for (base::FlatMap<uint64_t, const char*>::const_iterator it = sec_kill_info_map.begin();
            it != sec_kill_info_map.end(); ++it) {
        product.field_map[it->first] = it->second;
    }

    return 0;
}

int PaProdMaterialParallelRequest::parse_product_by_raw(PaProduct& product) {
    static const char NEW_DELIM = '\001';
    static const char* NEW_DELIM_STR = "\001";
    int raw_len = strlen(product.raw_product.c_str());
    STRING_POOL_COPY_RETURN_WITH_LEN(_q_ctx, 
            p_copy_raw, raw_len + 1, product.raw_product.c_str(), raw_len);
    
    json_decode(p_copy_raw, '"', NEW_DELIM);
    
    const char* p = NULL;
    const char* key = NULL;
    const char* value = NULL;

    char* p_tmp = p_copy_raw;
    while ((p = strsep(&p_tmp, NEW_DELIM_STR))) {
        if (strcmp(p, "key") == 0) {
            p = strsep(&p_tmp, NEW_DELIM_STR);
            if (p == NULL) {
                break;
            }
            p = strsep(&p_tmp, NEW_DELIM_STR);
            if (p == NULL) {
                break;
            }
            key = p;
        } else if (strcmp(p, "value") == 0) {
            p = strsep(&p_tmp, NEW_DELIM_STR);
            if (p == NULL) {
                break;
            }
            p = strsep(&p_tmp, NEW_DELIM_STR);
            if (p == NULL) {
                break;
            }
            value = p;
        }
        if (key != NULL && value != NULL) {
            uint64_t sign = create_sign64(key);
            CDEBUG_LOG("parse product sign[%lu] for key[%s].", sign, key);
            if (sign == CITY_PRICE_KEY_SIGN || sign == CITY_DISCOUNT_KEY_SIGN) {
                const char* p_price = parse_city_value(value);
                if (p_price == NULL) {
                    key = NULL;
                    value = NULL;
                    continue;
                }
                product.field_map[sign] = p_price;
            } else {
                product.field_map[sign] = value;

                // 单品三图优先使用主图，需要知道adrest返回了哪些图片 key
                if (CONSTANT::is_product_image_key(key)) {
                    CDEBUG_LOG("parse product image field [%llu], key[%s], index[%d], sign[%lu], value[%s]",
                            product.product_id, key, get_expand_index(key), sign, value);
                    product.image_key_url_map[get_expand_index(key)] = value;
                }

                // 结构化2.0支持解析pcimage wiseimage字段
                if (CONSTANT::is_pc_image_key(key)) {
                    CDEBUG_LOG("product[%llu] parse pc image key[%s], value[%s]",
                            product.product_id, key, value);
                    std::vector<std::string> image_vec;
                    boost::split(image_vec, value, boost::is_any_of(";"));

                    for (uint32_t idx = 1; idx <= image_vec.size()
                            && idx < CONSTANT::product_pc_image_index_sign_length(); idx++) {
                        STRING_POOL_COPY_RETURN_WITH_LEN(
                                _q_ctx, tmp_image, MAX_FINAL_MT_CONTENT_LEN,
                                image_vec[idx - 1].c_str(), image_vec[idx - 1].size());
                        product.field_map[CONSTANT::product_pc_image_index_sign(idx)] = tmp_image;
                    }
                } else if (CONSTANT::is_wise_image_key(key)) {
                    CDEBUG_LOG("product[%llu] parse pc image key[%s], value[%s]",
                            product.product_id, key, value);
                    std::vector<std::string> image_vec;
                    boost::split(image_vec, value, boost::is_any_of(";"));

                    for (uint32_t idx = 1; idx <= image_vec.size()
                            && idx < CONSTANT::product_wise_image_index_sign_length(); idx++) {
                        STRING_POOL_COPY_RETURN_WITH_LEN(
                                _q_ctx, tmp_image, MAX_FINAL_MT_CONTENT_LEN,
                                image_vec[idx - 1].c_str(), image_vec[idx - 1].size());
                        product.field_map[CONSTANT::product_wise_image_index_sign(idx)] = tmp_image;
                    }
                }
            }
            // 清空，寻找下一个key value
            key = NULL;
            value = NULL;
        }
    }
    
    STRING_POOL_RETURN(_q_ctx, p_pid, SMALL_STR_LEN, "%llu", product.product_id);
    product.field_map[INNER_PRODUCT_ID_sign()] = p_pid;

    return 0;
}

int PaProdMaterialParallelRequest::parse_product_by_json_to_proto(PaProduct& product) {
    if (!JsonToProtoMessage(product.raw_product, &product.adrest_product)) {
        CWARNING_LOG("parse adrest response from adrest to pb failed: [%s]",
                         product.raw_product);
        return -1;
    }

    const pa::dsp::adrest::Product* adrest_product = &product.adrest_product;
    for (int j = 0; j < adrest_product->fields_size(); ++j) {
        const pa::dsp::adrest::Product_Field& field = adrest_product->fields(j);
        if (field.has_text()) {
            uint64_t sign = create_sign64(field.text().key().c_str());
            // CityPrice特殊逻辑
            // 分City字段预期不会用在很多字段上，所以直接硬编码
            // 支持当前城市无价格配置时，使用全国默认配置
            if (sign == CITY_PRICE_KEY_SIGN || sign == CITY_DISCOUNT_KEY_SIGN) {
                const char* p_price = parse_city_value(field.text().value().c_str());
                if (p_price == NULL) {
                    CWARNING_LOG("parse city price failed");
                    continue;
                }
                product.field_map.insert(sign, p_price);
                CDEBUG_LOG("parse product[%llu], key[%s], sign[%lu], value[%s]",
                               product.product_id, field.text().key().c_str(), sign, p_price);
            } else {
                product.field_map.insert(sign, field.text().value().c_str());
                CDEBUG_LOG("parse product[%llu], key[%s], sign[%lu], value[%s]",
                               product.product_id,
                               field.text().key().c_str(), sign, field.text().value().c_str());
            }
        } else if (field.has_image()) {
            uint64_t sign = create_sign64(field.image().key().c_str());
            product.field_map.insert(sign, field.image().value().c_str());
            CDEBUG_LOG("parse product[%lu], key[%s], sign[%lu], value[%s]",
                       product.product_id,
                           field.image().key().c_str(), sign, field.image().value().c_str());
        }
    }
    
    STRING_POOL_RETURN(_q_ctx, p_pid, SMALL_STR_LEN, "%llu", product.product_id);
    product.field_map[INNER_PRODUCT_ID_sign()] = p_pid;

    return 0;
}

const char* PaProdMaterialParallelRequest::parse_city_value(const std::string& city_price_str) {
    PaAdrestProcessQueryCtx* pa_adrest_ctx =
        dynamic_cast<PaAdrestProcessQueryCtx*>(GET_MODULE_CONTEXT(_q_ctx, PaAdrestProcessModule));
    if (pa_adrest_ctx == NULL) {
        CFATAL_LOG("pa_adrest_ctx is NULL");
        return NULL;
    }
    
    const char* p_price = NULL;
    if ((p_price = parse_city_value(city_price_str, pa_adrest_ctx->get_style_ctx().city_id))
            || (p_price = parse_city_value(city_price_str, pa_adrest_ctx->get_style_ctx().province_id))
            || (p_price = parse_city_value(city_price_str, 0u))) {
        return p_price;
    }

    return NULL;
}

const char* PaProdMaterialParallelRequest::parse_city_value(
        const std::string& city_price_str, uint32_t city_id) {
    RESOURCE_POOL_CREATE_ARRAY_RETURN_NULL(_q_ctx, p_price, char, SMALL_STR_LEN);

    static const std::string CITY_DELIM = std::string(";");
    static const std::string KEY_VALUE_DELIM = std::string(":");

    std::string cur_city_str = base::UintToString(city_id);
    std::string start_cur_city_flag = cur_city_str + KEY_VALUE_DELIM;
    std::string middle_cur_city_flag = CITY_DELIM + cur_city_str + KEY_VALUE_DELIM;

    // 查找curcity,[pos, end_pos)
    size_t pos = 0;
    if (city_price_str.compare(0, start_cur_city_flag.size(), start_cur_city_flag) == 0) {
        pos += start_cur_city_flag.size();
    } else if ((pos = city_price_str.find(middle_cur_city_flag)) != std::string::npos) {
        pos += middle_cur_city_flag.size();
    } else {
        CDEBUG_LOG("city price parse failed, city[%s], city_price_str[%s]",
                       cur_city_str.c_str(), city_price_str.c_str());
        return NULL;
    }

    size_t end_pos = city_price_str.find(CITY_DELIM, pos);
    if (end_pos == std::string::npos) {
        end_pos = city_price_str.size();
    }

    if (end_pos <= pos) {
        CDEBUG_LOG("city price parse failed, city[%s], city_price_str[%s], %zu:%zu",
                       cur_city_str.c_str(), city_price_str.c_str(), pos, end_pos);
        return NULL;
    }

    int copy_len = string_copy(p_price, SMALL_STR_LEN,
                               city_price_str.c_str() + pos, end_pos - pos);
    if (copy_len <= 0) {
        return NULL;
    }

    return p_price;
}

int PaProdMaterialParallelRequest::parse_sec_kill(const bsl::var::IVar& sec_kill_info,
        base::FlatMap<uint64_t, const char*>& sec_kill_info_map) {
    static const char* START_TIME_KEY = "startTime";
    static const char* END_TIME_KEY = "endTime";
    uint64_t now = 0;
    struct timeval tv;
    gettimeofday(&tv, NULL);
    now = (uint64_t)tv.tv_sec * 1000 + tv.tv_usec / 1000;

    for (size_t idx = 0; idx < sec_kill_info.size(); ++idx) {
        const bsl::var::IVar& sec_kill_var = sec_kill_info[idx];
        const bsl::var::IVar& start_time_var = sec_kill_var.get(START_TIME_KEY);
        const bsl::var::IVar& end_time_var = sec_kill_var.get(END_TIME_KEY);
        if (!start_time_var.is_null() && !end_time_var.is_null()) {
            uint64_t start_time = atoll(start_time_var.c_str());
            uint64_t end_time = atoll(end_time_var.c_str());
            if (now >= start_time && now <= end_time) {
                bsl::var::DictConstIterator iter = sec_kill_var.dict_begin();
                while (iter != sec_kill_var.dict_end()) {
                    uint64_t key_sign = create_sign64(iter->key().c_str());
                    sec_kill_info_map.insert(key_sign, iter->value().c_str());
                    CDEBUG_LOG("sec kill info:key[%s], value[%s]",
                            iter->key().c_str(), iter->value().c_str());
                    ++iter;
                }
                break;
            }
        }
    }

    return 0;
}

int PaProdMaterialParallelRequest::check_product_field(advt_data_t* adv) {
    if (adv == NULL) {
        CFATAL_LOG("adv is NULL");
        return -1;
    }
    // 如果只有一个商品，或者mt最少只需要一个商品，则不需要校验
    if (adv->product_list.size() == 1
            || adv->pa_idea_info.min_product_num == 1) {
        CDEBUG_LOG("adv[%llu] no need to field check", adv->winfo_id);
        return 0;
    }

    // 仅仅对商品进行字段校验，返回满足字段校验的商品子集
    feed::feedas::dict::PaFieldCheckDict field_check;
    if (xbuiltin::RESULT_FOUND
            != Dict::seek<PA_FIELD_CHECK_DICT>(0, 0, adv->unit_id, &field_check)
        && xbuiltin::RESULT_FOUND
            != Dict::seek<PA_FIELD_CHECK_DICT>(0, adv->plan_id, 0, &field_check)
        && xbuiltin::RESULT_FOUND
            != Dict::seek<PA_FIELD_CHECK_DICT>(adv->user_id, 0, 0, &field_check)) {
        CDEBUG_LOG("field check dict miss, skip adv[%llu]", adv->winfo_id);
        return 0;
    }

    int min_product_num = adv->pa_idea_info.min_product_num;
    int max_product_num = adv->pa_idea_info.max_product_num;
    PaAdrestProcessQueryCtx* pa_adrest_ctx =
        dynamic_cast<PaAdrestProcessQueryCtx*>(GET_MODULE_CONTEXT(_q_ctx, PaAdrestProcessModule));
    CHECK_FATAL_RETURN(pa_adrest_ctx != NULL);

    // 商品校验及召回
    // 先遍历商品，对单个商品进行字段为空校验，把每个有效商品的字段key/value放在一个map中
    // 使用std::map保证优先选择优先级高的商品
    std::map<int, FinalFieldMap> pidx_field_value_map;
    for (size_t pid_idx = 0; pid_idx < adv->product_list.size(); ++pid_idx) {
        uint64_t product_id = adv->product_list[pid_idx];
        PaProduct* product = pa_adrest_ctx->get_unit(*adv, product_id);
        if (!product) {
            CWARNING_LOG("failed to get product for id[%llu]", product_id);
            continue;
        }
        FinalFieldMap& field_map = product->field_map;
        for (int fidx = 0; fidx < field_check.fields_size(); ++fidx) {
            feed::feedas::dict::PaFieldCheckDict::Field field = field_check.fields(fidx);
            uint64_t sign = create_sign64(field.field_name().c_str());
            const char** ptr = field_map.seek(sign);
            const char* p_value = (ptr && *ptr) ? *ptr : NULL;
            CDEBUG_LOG("adv[%llu] pid[%llu]'s field[%s] %s, value is [%s]",
                         adv->winfo_id, product_id,
                         field.field_name().c_str(),
                         p_value == NULL ? "not found" : "found",
                         p_value == NULL ? "" : p_value);
            if ((p_value == NULL || p_value[0] == '\0') && field.allow_empty() == 0) {
                CDEBUG_LOG("adv[%llu] product[%lu] field check failed, [%s] not exists or is empty",
                             adv->winfo_id, product_id,
                             field.field_name().c_str());
                pidx_field_value_map.erase(pid_idx); // 商品被过滤则删除该商品在map中数据
                break;
            } else {
                auto& m = pidx_field_value_map[pid_idx];
                if (!m.initialized()) {
                    m.init(64);
                }
                m.insert(sign, p_value ? p_value : "");
            }
        }
    }

    if ((int)pidx_field_value_map.size() < min_product_num) {
        CDEBUG_LOG("there are too few product after field empty check.[%d < %d]",
                     pidx_field_value_map.size(), min_product_num);
        return -1;
    }

    auto f_it = pidx_field_value_map.begin();
    std::unordered_set<int> same_field_pidx_set;
    bool find = false;
    for (; f_it != (std::prev(pidx_field_value_map.end(), min_product_num - 1)); ++f_it) {
        same_field_pidx_set.clear();
        auto s_it = f_it;
        ++s_it;
        for (; s_it != pidx_field_value_map.end(); ++s_it) {
            bool same_field = true;
            for (auto v_it = f_it->second.begin(); v_it != f_it->second.end(); ++v_it) {
                if (strcmp(v_it->second, (s_it->second)[v_it->first]) != 0) {
                    same_field = false;
                    break;
                }
            }
            if (same_field) {
                same_field_pidx_set.emplace(s_it->first);
                // 当通过一致性校验的商品数量达到min_product_num时，则认为通过了校验
                // 然后继续尝试召回更多商品，直到召回max_product_num个商品
                // 当min_product_num == 1时，下面的判断永远不会走到
                // 入口处也控制了min_product_num == 1时不需要执行该函数所有逻辑
                if ((int)same_field_pidx_set.size() == (min_product_num - 1)) {
                    find = true;
                }
                if ((int)same_field_pidx_set.size() == (max_product_num - 1)) {
                    break;
                }
            }
        }

        if (find) {
            break;
        }
    }

    if (!find) {
        CDEBUG_LOG("adv[%llu] field check failed", adv->winfo_id);
        return -1;
    }

    // 找到
    std::vector<size_t> final_rank_product_order;
    final_rank_product_order.reserve(same_field_pidx_set.size());
    final_rank_product_order.emplace_back(f_it->first);
    for (auto pid_it = same_field_pidx_set.begin(); 
            pid_it != same_field_pidx_set.end(); ++pid_it) {
        final_rank_product_order.push_back(*pid_it);
    }
    
    pa_adrest_ctx->reorder_product_list(adv, final_rank_product_order);
    CDEBUG_LOG("adv[%llu] field check passed", adv->winfo_id);

    return 0;
}

int StoreMaterialParallelRequest::set_data(im::remix::QueryContext* ctx) {
    CHECK_FATAL_RETURN(ctx != NULL);
    _q_ctx = ctx;
    return 0;
}

int StoreMaterialParallelRequest::fill_request(xbox::XboxHandle* handler) {
    CHECK_FATAL_RETURN(handler != NULL);
    ThreadData& td = TD(_q_ctx);
    adv_list_t& advlist = td.original_advlist;

    PaAdrestProcessQueryCtx* pa_adrest_ctx =
        dynamic_cast<PaAdrestProcessQueryCtx*>(GET_MODULE_CONTEXT(_q_ctx, PaAdrestProcessModule));
    CHECK_FATAL_RETURN(pa_adrest_ctx != NULL);
    std::unordered_map<uint64_t, uint32_t>& store_key_index_map = 
        pa_adrest_ctx->get_store_key_index_map();

    for (auto pair : store_key_index_map) {
        // 遍历商品，添加xbox key
        uint64_t store_id = pair.first;
        // add pid into xbox key list 
        if (g_switches_on(enable_store_xbox_signed_key)) {
            handler->add_key(store_id);
        } else {
            handler->add_key("%llu", store_id);
        }
        CDEBUG_LOG("add xbox key sid[%llu], index[%u]",
                store_id, _key_size);
        ++_key_size;
    } 

    CDEBUG_LOG("finish add xbox key, add %u key totally", _key_size);
    
    return handler->key_count();
}

int StoreMaterialParallelRequest::parse_response(xbox::XboxHandle* handler) {
    CHECK_FATAL_RETURN(handler != NULL);
    ::xbox::RawResultSet result;
    if (handler->get_result(&result) < 0) {
        CWARNING_LOG("product material xbox table, get result failed");
        return -1;
    }
    CDEBUG_LOG("store material xbox table get result size[%u]",
            static_cast<uint32_t>(result.size()));

    ThreadData& td = TD(_q_ctx);
    adv_list_t& advlist = td.original_advlist;
    
    PaAdrestProcessQueryCtx* pa_adrest_ctx =
        dynamic_cast<PaAdrestProcessQueryCtx*>(GET_MODULE_CONTEXT(_q_ctx, PaAdrestProcessModule));
    CHECK_FATAL_RETURN(pa_adrest_ctx != NULL);
    std::unordered_map<uint64_t, uint32_t>& store_key_index_map = 
            pa_adrest_ctx->get_store_key_index_map();

    if (result.size() != store_key_index_map.size()) {
        CFATAL_LOG("xbox response size[%u] is different with key size[%u]",
                result.size(), store_key_index_map.size());
        return -1;
    }
   
    feed::feedas::store::StoreInfoXboxSchema store_res;
 
    size_t sidx = 0;
    for (auto pair : store_key_index_map) {
        do {
            uint64_t store_id = pair.first;
            PaProduct* store = pa_adrest_ctx->get_store(store_id);
            if (store == NULL) {
                CFATAL_LOG("failed to get product[%llu]", store_id);
                break;
            }
            
            // 先将商品置为 invalid，parse field 成功后召回
            store->is_valid = false;

            store_res.Clear();
            xbox::xbox_result_status_t status
                = store::StoreInfoXboxSchema::extract(result, sidx, &store_res);
            CDEBUG_LOG("extract xbox key sid[%llu], index[%zu]", store_id, sidx);
            if (status == xbox::XBOX_RESULT_NOT_FOUND) {
                pa_adrest_ctx->get_monitor().store_xbox_miss_count++;
                CWARNING_LOG("store[%llu] not found material form xbox", store_id);
                break;
            } else if (status != xbox::XBOX_RESULT_OK) {
                pa_adrest_ctx->get_monitor().store_xbox_miss_count++;
                CWARNING_LOG("store[%llu] get materail from xbox failed", store_id);
                break;
            }
            
            if (store_res.flag() == ADREST_CONTENT_INVALID) {
                CWARNING_LOG("store_id[%llu] get 0 flag xbox response", store_id);
                break;
            }
                
            if (!store_res.has_content()) {
                CWARNING_LOG("product[%llu] get no content xbox response", store_id);
                break;
            }
            
            store->raw_store = 
                std::move(*store_res.mutable_content());
            CDEBUG_LOG("store add content: %s", store->raw_store.c_str());

            store->is_valid = true;
            CDEBUG_LOG("sid[%llu] set valid after get material and check it", store_id);
        } while (0);

        sidx++;
    }
        
    for (adv_list_t::iterator it = advlist.begin(); it != advlist.end(); ++it) {
        advt_data_t& adv = *(*it);

        if (!adv.is_store_refactor
                || !adv.is_valid_pastore
                // || adv.filter_reason != pa::dsp::interface::PRODUCT_MATERIAL_FAILED
                || adv.product_list.size() == 0) {
            continue;
        }
    
        CDEBUG_LOG("store post xbox process for adv[%llu]", adv.winfo_id);

        // compact product list
        pa_adrest_ctx->compact_product_list(&adv);
            
        // 每个广告至少有一个门店
        if (adv.product_list.size() == 0) {
            CDEBUG_LOG("adrest return too few store");
            adv.set_pastore_invalid(PA_PRODUCT_MATERIAL_FAILED_FLT_NUM);
            continue;
        }
        // 门店排序，最终取一个, 后续考虑抽出一个mod
        // 不依赖adrest返回，就在这里做
        if (g_switches_on(refine_store_sort)) {
            if (pa_adrest_ctx->sort_store_refine(adv) < 0) {
                CWARNING_LOG("failed to sort store");
                adv.set_pastore_invalid(PA_PRODUCT_MATERIAL_FAILED_FLT_NUM);
                continue;                
            }
        } else {
            pa_adrest_ctx->sort_store(adv);
        }
    }

    return 0;
}

// 在adrest_process_module中执行
int PaAdrestProcessQueryCtx::parse_store_by_proto(PaProduct& store, advt_data_t& adv) {

    PaIdea* idea = NULL;
    if(g_switches_on(prog_super_framework) && g_switches_on(pastore_prog_super_framework)) {
        idea = get_store_idea(adv.com_idea_id);
    } else {
        idea = get_store_idea(adv.idea_id);
    }

    CHECK_FATAL_RETURN(idea != NULL);

    uint64_t cmatch_id = _style_ctx.cmatch_id;

    std::string error;
    if (!JsonToProtoMessage(store.raw_store, &store.adrest_store, &error)) {
        CWARNING_LOG("parse adrest response from adrest to pb failed: [%s], error[%s]",
                         store.raw_store.c_str(), error.c_str());
        return -1;
    }
    auto page_id = store.page_id;
    CDEBUG_LOG("store_name[%s]", store.adrest_store.store_name().c_str());
    
    if (g_switches_on(store_fix_page_id)) {
        if (adv.product_list.size() == 0 || adv.store_page_list.size() == 0
                || adv.product_list.size() != adv.store_page_list.size()) {
            CWARNING_LOG("store adv[%llu] ideaid[%llu] has no proper store and page", adv.unit_id, adv.idea_id);
            return -1;
        }

        uint64_t store_id = adv.product_list[0];
        if (store_id != store.product_id) {
            CWARNING_LOG("store adv[%llu] ideaid[%llu] store[%llu] mismatch selected store[%llu]",
                    adv.unit_id, adv.idea_id, store.product_id, store_id); 
            return -1;
        }
        page_id = adv.store_page_list[0];
        CDEBUG_LOG("store adv[%llu] ideaid[%llu] store[%llu] with selected store[%llu] page[%llu] with select page[%llu]",
                adv.unit_id, adv.idea_id, store.product_id, store_id, store.page_id, page_id); 
    }

    // 目前物料中只需要用到门店名称,落地页url,小程序url，所以只取这三个信息
    auto store_name = store.adrest_store.store_name();
    const char* store_url = nullptr;
    const char* mini_program_url = nullptr;
    const char *clue_url_of_page_level = nullptr; // 迁移至page层级的咨询组建url
    // 根据page_id找到物料中对应的落地页url
    for (auto & page : store.adrest_store.pages()) {
        if (page.page_id() == page_id) {
            store_url = page.url().c_str();
            mini_program_url = page.mini_program().c_str();
            CDEBUG_LOG("store[%llu] find page[%llu] url[%s] mini_program_url[%s]",
                           store.product_id, page_id, store_url, mini_program_url);
            if (page.has_clue_url()) {
                clue_url_of_page_level = page.clue_url().c_str();
            }
            break;
        }
    }
    // url不存在，解析失败
    if (store_url == nullptr || mini_program_url == nullptr) {
        CWARNING_LOG("store[%llu] find page[%llu] failed",
                         store.product_id, page_id);
        return -1;
    }

    // 针对小程序url，还需要特殊处理，构造一个特定结构后才能使用
    // 下游无组件返回时，保持和原来无diff
    if (idea->attached_style_list.empty()) {
        bsl::ResourcePool* p_resource_pool = (FLAGS_besas_enable_main_sf) ? im::GlobalMempool::instance()->create_ex<bsl::ResourcePool>() : REQ_RP(_q_ctx);
        if (p_resource_pool == nullptr) {
            CWARNING_LOG("p_resource_pool is null");
            return -1;
        }
        bsl::var::Dict& mini_program_url_dict = 
            p_resource_pool->create<bsl::var::Dict>();
        mini_program_url_dict["pluginType"] = 
            p_resource_pool->create<bsl::var::Int32>(MINI_APP_MT_ID);
        mini_program_url_dict["schema"] = 
            p_resource_pool->create<bsl::var::String>(mini_program_url);
        mini_program_url_dict["from"] = 
            p_resource_pool->create<bsl::var::Int32>(5002);
        bsl::AutoBuffer mini_program_url_buffer;
        bsl::var::JsonSerializer js;
        js.serialize(mini_program_url_dict, mini_program_url_buffer);
        STRING_POOL_RETURN(_q_ctx, p_mini_program_url, MAX_FINAL_URL_LEN, "%s", mini_program_url_buffer.c_str());
        store.field_map.insert(ATTACHED_STYLE_KEY_SIGN, p_mini_program_url);
        CDEBUG_LOG("mini_program[%s]", p_mini_program_url);
    }
    // 按相应的key，存入field_map结构
    STRING_POOL_RETURN(_q_ctx, p_store_name, MAX_FINAL_URL_LEN, "%s", store_name.c_str());
    store.field_map.insert(STORE_NAME_KEY_SIGN, p_store_name);

    double distance = 0.0;
    if (store.adrest_store.phone_numbers_size() > 0) {
        STRING_POOL_RETURN(_q_ctx, p_phone_number, 
                MAX_FINAL_PHONE_NUMBER_LEN, "%s", store.adrest_store.phone_numbers(0).c_str());
        store.field_map.insert(IDEACOMP_STOREPHONE_PHONENUMBER_SIGN, p_phone_number);
    }
    
    store.mk_longitude_str = store.adrest_store.mk_longitude();
    store.mk_latitude_str = store.adrest_store.mk_latitude();
    base::StringToDouble(store.mk_longitude_str, &store.mk_longitude);
    base::StringToDouble(store.mk_latitude_str, &store.mk_latitude);
    CDEBUG_LOG("longitude str[%s] double[%lf], latitude str[%s] double[%lf]",
            store.mk_longitude_str.c_str(), store.mk_longitude, 
            store.mk_latitude_str.c_str(), store.mk_latitude);
    if (_style_ctx.gps_info.cal_distance_from_loc(
                store.mk_longitude, store.mk_latitude, &distance)) {
        if (distance < PD()->store_mt_comp_conf->navigator_dist_limit()) {
            if (distance < MT_COMP_NAVIGATOR_100M) {
                STRING_POOL_RETURN(_q_ctx, p_user_store_distance, MAX_FINAL_NAVIGATOR_DIST_LEN,
                        MT_COMP_NAVIGATOR_TEXT_FMT_INNER100M, distance);
                store.field_map.insert(IDEACOMP_STOREDIST_DIST_SIGN, p_user_store_distance);
            } else if (distance < MT_COMP_NAVIGATOR_1KM) {
                STRING_POOL_RETURN(_q_ctx, p_user_store_distance, MAX_FINAL_NAVIGATOR_DIST_LEN,
                        MT_COMP_NAVIGATOR_TEXT_FMT_INNER1KM, distance);
                store.field_map.insert(IDEACOMP_STOREDIST_DIST_SIGN, p_user_store_distance);
            } else {
                STRING_POOL_RETURN(_q_ctx, p_user_store_distance, MAX_FINAL_NAVIGATOR_DIST_LEN,
                        MT_COMP_NAVIGATOR_TEXT_FMT_UPPER1KM, distance / 1000.0);
                store.field_map.insert(IDEACOMP_STOREDIST_DIST_SIGN, p_user_store_distance);
            }
            WINDOW_AVG_BVAR(store_gps_info_inrange_percent, static_cast<
                    pa::dsp::utility::FeedCMatch>(_style_ctx.cmatch_id)) << 10000;
        } else {
            WINDOW_AVG_BVAR(store_gps_info_inrange_percent, static_cast<
                    pa::dsp::utility::FeedCMatch>(_style_ctx.cmatch_id)) << 0;
            CDEBUG_LOG("store distance[%.02lf] too for away from user", distance);
        }
        WINDOW_AVG_BVAR(store_gps_info_valid_percent, static_cast<
                pa::dsp::utility::FeedCMatch>(_style_ctx.cmatch_id)) << 10000;
    } else {
        CDEBUG_LOG("calculate distance between store and user failed");
        WINDOW_AVG_BVAR(store_gps_info_valid_percent, static_cast<
                pa::dsp::utility::FeedCMatch>(_style_ctx.cmatch_id)) << 0;
    }

    // 导航组件和卡券组件直接使用门店落地页url
    // 门店落地页url是落地页层级的，很难做到直接放在store层级下，所以直接复用落地页url
    if (store_url != nullptr && strlen(store_url) > 0) {
        STRING_POOL_RETURN(_q_ctx, p_navigator_url, 
                MAX_FINAL_URL_LEN, "%s", store_url);
        store.field_map.insert(IDEACOMP_STOREDIST_URL_SIGN, p_navigator_url);
    }
    if (store_url != nullptr && strlen(store_url) > 0) {
        STRING_POOL_RETURN(_q_ctx, p_coupon_url, 
                MAX_FINAL_URL_LEN, "%s", store_url);
        store.field_map.insert(IDEACOMP_STORECOUPON_URL_SIGN, p_coupon_url);
    }
    if (clue_url_of_page_level) {
        STRING_POOL_RETURN(_q_ctx, p_clue_url, 
                MAX_FINAL_URL_LEN, "%s", clue_url_of_page_level);
        store.field_map.insert(IDEACOMP_STORECLUE_URL_SIGN, p_clue_url);
    } else {
        if (store.adrest_store.has_clue_url() && !store.adrest_store.clue_url().empty()) {
            STRING_POOL_RETURN(_q_ctx, p_clue_url, 
                    MAX_FINAL_URL_LEN, "%s", store.adrest_store.clue_url().c_str());
            store.field_map.insert(IDEACOMP_STORECLUE_URL_SIGN, p_clue_url);
        }
    }

    // 落地页拼接distance给上游
    if (distance > 0) {
        const char *pos = strchr(store_url, '?');
        // url中如果有"?"说明链接中已经有参数，增加一个参数需要用"&"连接, 否则用"?"
        const char *symbol = pos == nullptr ? "?" : "&";
        STRING_POOL_RETURN(_q_ctx, p_store_url, 
                MAX_FINAL_URL_LEN, "%s%sdist=%0.2lf", store_url, symbol, distance);
        store.field_map.insert(STORE_URL_KEY_SIGN, p_store_url);
        CDEBUG_LOG("store_url[%s]", p_store_url);
    } else {
        STRING_POOL_RETURN(_q_ctx, p_store_url, MAX_FINAL_URL_LEN, "%s", store_url);
        store.field_map.insert(STORE_URL_KEY_SIGN, p_store_url);
        CDEBUG_LOG("store_url[%s]", p_store_url);
    }

    store.city_id = store.adrest_store.city_id();
    store.province_id = store.adrest_store.province_id();

    CDEBUG_LOG("store[%llu], store_name[%s]", store.product_id, p_store_name);
    return 0;
}

int PaAdrestProcessQueryCtx::sort_store_refine(advt_data_t& adv) {
    // store data struct check
    if (adv.product_list.size() == 0) {
        CWARNING_LOG("no store avaliable");
        return -1;
    }

    if (adv.product_list.size() != adv.store_page_list.size()
            || adv.product_list.size() != adv.store_idea_info.store_info.size()) {
        CWARNING_LOG("mismatch store size, store id size[%zu], page id size[%d], store_info size[%d]",
                adv.product_list.size(), adv.store_page_list.size(), adv.store_idea_info.store_info.size());
        return -1;
    }

    std::vector<uint64_t> store_list = adv.product_list;
    // 用户存在当前位置信息
    if (_style_ctx.user_locations != nullptr && _style_ctx.user_locations->current_locations_size() > 0
            && _style_ctx.user_locations->current_locations(0).has_mct_lat_lng()) {
        // 计算门店距离
        for (auto& store_id : store_list) {
            PaProduct* p_store = get_store(store_id);
            if (p_store == NULL) {
                CFATAL_LOG("cannnot find store[%llu]", store_id);
                continue;
            }
            p_store->distance = calc_distance_from_user_to_store(*p_store);
        }
        // 按门店与用户当前位置进行排序
        StoreDistanceCompare cmp;
        cmp.set_ctx(this);
        std::sort(store_list.begin(), store_list.end(), cmp);
    } else {
        // TODO:按后验Tompson统计模型进行排序
        // 目前随机排序
        SelectUtil::random_select(
                store_list.begin(), store_list.end(), 1);
    }
    CDEBUG_LOG("size[%d]", store_list.size());

    uint64_t selected_store_idx = select_store(store_list);
    if (selected_store_idx >= store_list.size()) {
        selected_store_idx = 0;
    }
    uint64_t sel_storeid = store_list[selected_store_idx];
    CDEBUG_LOG("idea_id[%llu], select store_id[%llu]", adv.idea_id, sel_storeid);

    for (int i = 0; i < adv.product_list.size(); ++i) {
        if (adv.product_list[i] == sel_storeid) {
            if (i != 0) {
                adv.product_list[0] = adv.product_list[i];
                adv.store_page_list[0] = adv.store_page_list[i];
                adv.store_idea_info.store_info[0] = adv.store_idea_info.store_info[i];
            }
            break;
        }
    }
    adv.product_list.resize(1);
    adv.store_page_list.resize(1);
    adv.store_idea_info.store_info.resize(1);

    CDEBUG_LOG("adv[%llu] store compact after sort storeid[%llu] pageid[%llu]",
            adv.idea_id, adv.product_list[0], adv.store_page_list[0]);
    return 0;    
}

int PaAdrestProcessQueryCtx::sort_store(advt_data_t& adv) {
    if (!adv.is_valid_pastore || adv.product_list.size() == 0) {
        CWARNING_LOG("invalid adv or 0 store avaliable");
        return 0;
    }
    // 复制store_list，避免直接修改adv.store_list
    std::vector<uint64_t> store_list = adv.product_list;
    // 用户存在当前位置信息
    if (_style_ctx.user_locations->current_locations_size() > 0
            && _style_ctx.user_locations->current_locations(0).has_mct_lat_lng()) {
        // 计算门店距离
        for (auto& store_id : store_list) {
            PaProduct* p_store = get_store(store_id);
            if (p_store == NULL) {
                CFATAL_LOG("cannnot find store[%llu]", store_id);
                continue;
            }
            p_store->distance = calc_distance_from_user_to_store(*p_store);
        }
        // 按门店与用户当前位置进行排序
        StoreDistanceCompare cmp;
        cmp.set_ctx(this);
        std::sort(store_list.begin(), store_list.end(), cmp);
    } else {
        // TODO:按后验Tompson统计模型进行排序
        // 目前随机排序
        SelectUtil::random_select(
                store_list.begin(), store_list.end(), 1);
    }
    CDEBUG_LOG("size[%d]", store_list.size());

    uint64_t selected_store_idx = 0;
    selected_store_idx = select_store(store_list);

    for (size_t sidx = 0; sidx < store_list.size(); sidx++) {
        if (sidx == selected_store_idx) {
            continue;
        }
        PaProduct* store = get_store(store_list[sidx]);
        if (store == NULL) {
            CFATAL_LOG("failed to get store[%llu]", store_list[sidx]);
            continue;
        }
        store->is_valid = false;
    }
    compact_product_list(&adv);
    CDEBUG_LOG("idea_id[%llu], select store_id[%llu]",
                   adv.idea_id, store_list[selected_store_idx]);
    return 0;
}

size_t PaAdrestProcessQueryCtx::select_store(std::vector<uint64_t>& store_list) {
    if (store_list.size() == 0) {
        return 0;
    }
    size_t final_store_idx = 0;
    uint64_t final_store_id = store_list[0];
    auto user_province_id = _style_ctx.province_id;
    auto user_city_id = _style_ctx.city_id;
    if (user_province_id == 0 || user_city_id == 0) {
        return 0;
    }

    for (size_t sidx = 0; sidx < store_list.size(); ++sidx) {
        auto* p_store = get_store(store_list[sidx]);
        if (p_store == NULL) {
            CFATAL_LOG("failed to store[%llu]", store_list[sidx]);
            continue;
        }
        if (user_city_id == p_store->city_id) {
            final_store_idx = sidx;
            CDEBUG_LOG("user_city_id[%d], user_province_id[%d], store_city[%d], store_province[%d]",
                           user_city_id, user_province_id, p_store->city_id, p_store->province_id);
            return final_store_idx;
        }
    }
    for (size_t sidx = 0; sidx < store_list.size(); ++sidx) {
        auto* p_store = get_store(store_list[sidx]);
        if (p_store == NULL) {
            CFATAL_LOG("failed to store[%llu]", store_list[sidx]);
            continue;
        }
        if (user_province_id == p_store->province_id) {
            final_store_idx = sidx;
            CDEBUG_LOG("user_city_id[%d], user_province_id[%d], store_city[%d], store_province[%d]",
                           user_city_id, user_province_id, p_store->city_id, p_store->province_id);
            return final_store_idx;
        }
    }

    auto* p_final_store = get_store(store_list[final_store_idx]);
    if (p_final_store == NULL) {
        CFATAL_LOG("failed to store[%llu]", store_list[final_store_idx]);
        return 0;
    }
    CDEBUG_LOG("user_city_id[%d], user_province_id[%d], store_city[%d], store_province[%d]",
                   user_city_id, user_province_id, p_final_store->city_id, p_final_store->province_id);
    return final_store_idx;
}

double PaAdrestProcessQueryCtx::calc_distance_from_user_to_store(PaProduct& store) {
    // 用户当前坐标，x，y目前只取current_locations中的第一个
    double user_longitude = _style_ctx.
        user_locations->current_locations(0).mct_lat_lng().lng();
    double user_latitude = _style_ctx.
        user_locations->current_locations(0).mct_lat_lng().lat();
    maps::dpoint_t user_point(user_longitude, user_latitude);
    // 门店坐标
    double store_longtitude = store.mk_longitude;
    double store_latitude = store.mk_latitude;
    maps::dpoint_t store_point(store_longtitude, store_latitude);
    double distance = maps::utility::distance(maps::coor::mc2ll(user_point),
                                       maps::coor::mc2ll(store_point));
    CDEBUG_LOG("storeid[%llu] store point[%lf,%lf], user point[%lf,%lf], distance[%lf]",
                   store.product_id, store_longtitude, store_latitude,
                   user_longitude, user_latitude, distance);
    return distance;
}

remix_ret_t PaAdrestProcessModule::handle_response(Environment* env, QueryContext* q_ctx) {
    PaAdrestProcessQueryCtx* pa_adrest_ctx = get_self_context(q_ctx);
    if (env == NULL || pa_adrest_ctx == NULL) {
        CFATAL_LOG("ctx is NULL");
        return REMIX_ERROR;
    }

    MriLatencyTracer mri_tracer(&PAADREST_PARSE);
    pa_adrest_ctx->get_xbox_request_manager().recv_response();
    pa_adrest_ctx->get_xbox_request_manager().clear();

    if (!pa_adrest_ctx->get_product_material_request().status) {
        CWARNING_LOG("get product material from xbox failed");
        return REMIX_ERROR;
    }
    
    if (!pa_adrest_ctx->get_store_material_request().status) {
        CWARNING_LOG("get store material from xbox failed");
        return REMIX_ERROR;
    }

    // feedproxy_module中判断valid_flow，会保证非产品valid_flow不会有对应产品的adv存在
    // 门店逻辑
    // 在adrest_process_mod中执行实际渲染
    parse_store_idea_content(q_ctx);
    
    // 闪投逻辑
    // 闪投非商品广告
    parse_pa_campaign_idea_content(q_ctx); 
    // 闪投商品广告
    parse_pa_idea_content(q_ctx);

    if (prod_name_hard_verify(q_ctx) != 0) {
        CWARNING_LOG("product name and trigger word hard verification failed");
    }

    // 商品类目信息修正
    if (g_switches_on(pa_enable_prod_categories_rewrite)) {
        if (0 != pa_prod_categories_rewrite(q_ctx)) {
            CWARNING_LOG("pa_prod_categories_rewrite failed");
        }
    }
  
    if (g_switches_on(pa_prod_opt_info_replace)) {
        replace_dict_prod_opt_info(q_ctx);
    }

    if (render_idea(q_ctx) != 0) {
        CWARNING_LOG("pa render idea failed");
        return REMIX_ERROR;
    }

    if (render_image(q_ctx) != 0) {
        CWARNING_LOG("pa render image failed");
        return REMIX_ERROR;
    }

    if (render(q_ctx) != 0) {
        CWARNING_LOG("pa render failed");
        return REMIX_ERROR;
    }

    // 商品广告的title、url啥的渲染结果是从mt_content中拿出来的
    if (pack_result(q_ctx) != 0) {
        CWARNING_LOG("pa pack result failed");
        return REMIX_ERROR;
    }
 
    return REMIX_GO_ON;
}

int PaAdrestProcessModule::parse_pa_idea_content(QueryContext* q_ctx) {
    ThreadData& td = TD(q_ctx);
    adv_list_t& advlist = td.original_advlist;

    PaAdrestProcessQueryCtx* pa_adrest_ctx =
        dynamic_cast<PaAdrestProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, PaAdrestProcessModule));
    CHECK_FATAL_RETURN(pa_adrest_ctx != NULL);

    for (adv_list_t::iterator it = advlist.begin(); it != advlist.end(); ++it) {
        advt_data_t& adv = *(*it);

        // 活动类广告不需要请求adrest物料，物料从bs直接返回
        if (!adv.is_pa_refactor
                || !adv.is_valid_pastore
                || adv.ad_type != pa::dsp::interface::PRODUCT_CREATIVE) {
            continue;
        }

        CDEBUG_LOG("parse pa idea content for adv[%llu] is_valid_pastore[%u]", 
                adv.idea_id, adv.is_valid_pastore);

        PaIdea* idea = NULL;

        if(g_switches_on(prog_super_framework) && g_switches_on(pastore_prog_super_framework)) {
            idea = pa_adrest_ctx->get_pa_idea(adv.com_idea_id);
        } else {
            idea = pa_adrest_ctx->get_pa_idea(adv.idea_id);
        }
        CDEBUG_LOG("get idea for com_idea_id[%llu]",adv.com_idea_id);

        if (idea == NULL) {
            CWARNING_LOG("failed to get idea for idea_id[%llu]", adv.idea_id);
            continue;
        }
        // 活动广告不存在IDEA物料，BS返回的是填充好的MT模板
        // 商品广告IDEA物料从BS返回，所以IDEA不需要请求ADREST，直接解析BS返回即可
        // 解析BS返回获取商品广告IDEA物料
        int parse_type = PD()->pa_adrest_conf->parse_mt_content_type();
        int parse_ret = 0;
        switch (parse_type) {
        case 1:
            parse_ret = parse_idea_by_raw(q_ctx, adv, idea);
            break;
        case 2:
            parse_ret = parse_idea_by_json(q_ctx, adv, idea);
            break;
        default:
            parse_ret = parse_idea_by_json_to_proto(q_ctx, adv, idea);
            break;
        }

        if (parse_ret != 0) {
            CWARNING_LOG("parse_idea_by_raw failed, parse_type[%d], mt_json[%s]",
                    parse_type, adv.mt_json);
            adv.set_pastore_invalid(PA_BS_BAD_MT_CONTENT_FLT_NUM);
            continue;
        }
    
        // 视频产品化，兼容图片数量不够导致渲染失败,这个模板比较特殊，如果小于3张图片，也希望合成视频
        // 由于需要用到idea物料，所以只能放到解析idea之后
        complement_img_index_key(q_ctx, adv, idea);
    }

    return 0;
}

int PaAdrestProcessModule::parse_pa_campaign_idea_content(QueryContext* q_ctx) {
    ThreadData& td = TD(q_ctx);
    adv_list_t& advlist = td.original_advlist;

    PaAdrestProcessQueryCtx* pa_adrest_ctx =
        dynamic_cast<PaAdrestProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, PaAdrestProcessModule));
    CHECK_FATAL_RETURN(pa_adrest_ctx != NULL);

    for (adv_list_t::iterator it = advlist.begin(); it != advlist.end(); ++it) {
        advt_data_t& adv = *(*it);

        // 非商品广告物料字段结构解析同门店广告
        if (!adv.is_pa_refactor
                || !adv.is_valid_pastore
                || adv.ad_type == pa::dsp::interface::PRODUCT_CREATIVE) {
            continue;
        }

        CDEBUG_LOG("parse pa campaign idea content for adv[%llu] is_valid_pastore[%u]", 
                adv.idea_id, adv.is_valid_pastore);
        
        PaIdea* idea = NULL;
        if(g_switches_on(prog_super_framework) && g_switches_on(pastore_prog_super_framework)) {
            idea = pa_adrest_ctx->get_pa_idea(adv.com_idea_id);
        } else {
            idea = pa_adrest_ctx->get_pa_idea(adv.idea_id);
        }
        if (idea == NULL) {
            CWARNING_LOG("failed to get idea for idea_id[%llu]", adv.idea_id);
            continue;
        }
        // 闪投非商品广告BS返回的是填充好的MT模板
        // 解析BS返回获取广告IDEA物料
        try {
            bsl::ResourcePool* p_resource_pool = (FLAGS_besas_enable_main_sf) ? im::GlobalMempool::instance()->create_ex<bsl::ResourcePool>() : REQ_RP(q_ctx);
            if (p_resource_pool == nullptr) {
                CFATAL_LOG("p_resource_pool is null");
                return 0;
            }
            bsl::var::JsonDeserializer jd(*p_resource_pool);
            const bsl::var::IVar& content_ivar = jd.deserialize(adv.mt_json);
            bsl::AutoBuffer buffer;
            bsl::var::JsonSerializer js;
            // 解析idea物料简单字段
            for (auto iter = content_ivar.dict_begin(); iter != content_ivar.dict_end(); ++iter) {
                const char* p_key = iter->key().c_str();
                if (g_switches_on(pa_add_adrest_idea_title)) {
                    if (strncmp(p_key, TITLE_KEY, strlen(TITLE_KEY)) == 0 && iter->value().is_string()) {
                        adv.pa_ori_idea_title = iter->value().c_str();
                        CDEBUG_LOG("set pa ori idea title[%s] from pa campaign mt_content title_key", iter->value().c_str());
                    }
                }
            }
        } catch (bsl::Exception& e) {
            CWARNING_LOG("catch exception when parse adv meta, msg[%s], line[%d], stack[%s]", e.what(), e.line(), e.stack());
        } catch (...) {
            CWARNING_LOG("catch exception when parse adv meta");
        }
    }

    return 0;
}

int PaAdrestProcessModule::parse_store_idea_content(QueryContext* q_ctx) {
    ThreadData& td = TD(q_ctx);
    adv_list_t& advlist = td.original_advlist;

    PaAdrestProcessQueryCtx* pa_adrest_ctx =
        dynamic_cast<PaAdrestProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, PaAdrestProcessModule));
    CHECK_FATAL_RETURN(pa_adrest_ctx != NULL);

    for (adv_list_t::iterator it = advlist.begin(); it != advlist.end(); ++it) {
        advt_data_t& adv = *(*it);

        if (!adv.is_store_refactor
                || !adv.is_valid_pastore) {
            continue;
        }
        PaIdea* idea = NULL;
        if(g_switches_on(prog_super_framework) && g_switches_on(pastore_prog_super_framework)) {
            idea = pa_adrest_ctx->get_store_idea(adv.com_idea_id);
        } else {
            idea = pa_adrest_ctx->get_store_idea(adv.idea_id);
        }
        if (idea == NULL) {
            CWARNING_LOG("failed to get idea for idea_id[%llu]", adv.idea_id);
            continue;
        }
        try {
            bsl::ResourcePool* p_resource_pool = (FLAGS_besas_enable_main_sf) ? im::GlobalMempool::instance()->create_ex<bsl::ResourcePool>() : REQ_RP(q_ctx);
            if (p_resource_pool == nullptr) {
                CWARNING_LOG("p_resource_pool is null");
                return -1;
            }
            bsl::var::JsonDeserializer jd(*p_resource_pool);
            const bsl::var::IVar& content_ivar = jd.deserialize(adv.mt_json);
            bsl::AutoBuffer buffer;
            bsl::var::JsonSerializer js;
            // pictures,reserved字段是复杂结构，需要单独解析，其他字段是平铺的简单结构，直接遍历即可
            // 解析pictures
            auto& pictures_ivar = content_ivar.get(PICTURES_KEY);
            if (pictures_ivar.is_null()) {
                CWARNING_LOG("pictures key not found in json");
            } else {
                if (!idea->mt_requirement->is_slide_mt()) {
                    // 非橱窗pictures，作为普通图片处理放入idea_field_vec
                    for (auto i = 0; i < pictures_ivar.size(); i++) {
                        const char* p_value = pictures_ivar[i][IMAGE_KEY].c_str();
                        CDEBUG_LOG("parse image, value[%s]", p_value);
                        STRING_POOL_RETURN(q_ctx, p_img_key,
                                           SMALL_STR_LEN, "%s_%d", IDEA_IMAGE_KEY, i + 1);
                        idea->idea_field_vec.emplace_back(feed::IMAGE, p_img_key, p_value);
                    }
                } else {
                    // 橱窗pictures，复杂结构，直接整段序列化作为一个字段放入idea_field_vec
                    buffer.clear();
                    js.serialize(pictures_ivar, buffer);
                    STRING_POOL_RETURN(q_ctx, p_value, MAX_FINAL_MT_CONTENT_LEN, "%s", buffer.c_str());
                    idea->idea_field_vec.emplace_back(feed::TEXT, PIC_ITEM_LIST, p_value);
                    CDEBUG_LOG("insert idea vec success p_key[%s], p_value[%s], type[%d]",
                                   PIC_ITEM_LIST, p_value, TEXT);
                }
            }

            // 解析reserved
            auto& reserved_ivar = content_ivar.get(RESERVED_KEY);
            if (!reserved_ivar.is_null()) {
                // siteid
                auto& siteid_ivar = reserved_ivar.get(SITEID_KEY);
                uint64_t siteid = 0;
                if (!siteid_ivar.is_null() && siteid_ivar.is_number()) {
                    siteid = siteid_ivar.to_uint64();
                }
                STRING_POOL_RETURN(q_ctx, p_siteid, SMALL_STR_LEN, "%llu", siteid);
                idea->idea_field_vec.emplace_back(feed::TEXT, SITEID_KEY, p_siteid);
                // sjhappid
                auto& sjhappid_ivar = reserved_ivar.get(SJHAPPID_KEY);
                uint64_t sjhappid = 0;
                if (!sjhappid_ivar.is_null() && sjhappid_ivar.is_number()) {
                    sjhappid = sjhappid_ivar.to_uint64();
                }
                STRING_POOL_RETURN(q_ctx, p_sjhappid, SMALL_STR_LEN, "%llu", sjhappid);
                idea->idea_field_vec.emplace_back(feed::TEXT, SJHAPPID_KEY, p_sjhappid);
            }

            // 解析其他简单字段
            for (auto iter = content_ivar.dict_begin(); iter != content_ivar.dict_end(); ++iter) {
                const char* p_key = iter->key().c_str();
                if (COMPAT_KEY_MAP.find(p_key) != COMPAT_KEY_MAP.end()) {
                    CDEBUG_LOG("key need convert, ori_key[%s], after compat key[%s]", 
                            p_key, COMPAT_KEY_MAP.at(p_key).c_str());
                    p_key = COMPAT_KEY_MAP.at(p_key).c_str();
                }
                if (strcmp(p_key, PICTURES_KEY) == 0 ||
                    strcmp(p_key, RESERVED_KEY) == 0) {
                    CDEBUG_LOG("[%s] key skip", p_key);
                    continue;
                }

                if (g_switches_on(pa_add_adrest_idea_title)) {
                    if (strncmp(p_key, TITLE_KEY, strlen(TITLE_KEY)) == 0 && iter->value().is_string()) {
                        adv.pa_ori_idea_title = iter->value().c_str();
                        CDEBUG_LOG("set pa ori idea title[%s] from store mt_content title_key", iter->value().c_str());
                    }
                }
                auto find = idea->mt_requirement->key_type_map().find(p_key);
                if (find == idea->mt_requirement->key_type_map().end()) {
                    CDEBUG_LOG("p_key[%s], not found in mt_requirement", p_key);
                    continue;
                }
                feed::IdeaFieldType type = 
                        (feed::IdeaFieldType)find->second;
                // 分string和非string（目前只有number）处理，string不需要分配内存，可以节省开销
                if (iter->value().is_string()) {
                    idea->idea_field_vec.emplace_back(type, p_key, iter->value().c_str());
                    CDEBUG_LOG("insert idea vec success p_key[%s], p_value[%s], type[%d]",
                                   p_key, iter->value().c_str(), type);
                } else {
                    buffer.clear();
                    js.serialize(iter->value(), buffer);
                    STRING_POOL_RETURN(q_ctx, p_value, SMALL_STR_LEN, "%s", buffer.c_str());
                    idea->idea_field_vec.emplace_back(type, p_key, p_value);
                    CDEBUG_LOG("insert idea vec success p_key[%s], p_value[%s], type[%d]",
                                   p_key, p_value, type);
                }
            }
            CDEBUG_LOG("idea_field_vec size:%d", idea->idea_field_vec.size());
        } catch (bsl::Exception& e) {
            CWARNING_LOG("catch exception when parse adv meta, msg[%s], line[%d], stack[%s]", e.what(), e.line(), e.stack());
        } catch (...) {
            CWARNING_LOG("catch exception when parse adv meta");
        }
    }

    return 0;
}

int PaAdrestProcessModule::parse_idea_by_raw(
        im::remix::QueryContext* ctx, advt_data_t& adv, PaIdea* idea) {
    CHECK_FATAL_RETURN(idea != NULL);

    static const char NEW_DELIM = '\001';
    static const char* NEW_DELIM_STR = "\001";
    char* p_copy_raw = const_cast<char*>(adv.mt_json);
    json_decode(p_copy_raw, '"', NEW_DELIM);
    int type = 0;
    const char* p = NULL;
    const char* key = NULL;
    const char* value = NULL;

    char* p_tmp = p_copy_raw;
    while ((p = strsep(&p_tmp, NEW_DELIM_STR))) {
        if (strcmp(p, "text") == 0) {
            type = feed::TEXT;
            key = NULL;
            value = NULL;
        } else if (strcmp(p, "url") == 0) {
            type = feed::URL;
            key = NULL;
            value = NULL;
        } else if (strcmp(p, "image") == 0) {
            type = feed::IMAGE;
            key = NULL;
            value = NULL;
        } else if (type != 0) {
            if (strcmp(p, "key") == 0) {
                p = strsep(&p_tmp, NEW_DELIM_STR);
                if (p == NULL) {
                    break;
                }
                p = strsep(&p_tmp, NEW_DELIM_STR);
                if (p == NULL) {
                    break;
                }
                key = p;
            } else if (strcmp(p, "value") == 0) {
                p = strsep(&p_tmp, NEW_DELIM_STR);
                if (p == NULL) {
                    break;
                }
                p = strsep(&p_tmp, NEW_DELIM_STR);
                if (p == NULL) {
                    break;
                }
                value = p;
            }
        }
        if (type != 0 && key != NULL && value != NULL) {
            if (g_switches_on(pa_add_adrest_idea_title)) {
                if (strncmp(key, TITLE_KEY, strlen(TITLE_KEY)) == 0) {
                    adv.pa_ori_idea_title = value;
                    CDEBUG_LOG("set pa ori idea title[%s] from pa idea of raw mt_content title_key", value);
                }
            }
            idea->idea_field_vec.emplace_back(
                    static_cast<feed::IdeaFieldType>(type), key, value);
            CDEBUG_LOG("parse adv field, type[%d], key[%s], value[%s]", type, key, value);
            // 清空，寻找下一个key value
            type = 0;
            key = NULL;
            value = NULL;
        }
    }

    return 0;
}

int PaAdrestProcessModule::parse_idea_by_json(
        im::remix::QueryContext* ctx, advt_data_t& adv, PaIdea* idea) {
    CHECK_FATAL_RETURN(idea != NULL);

    bsl::ResourcePool* resource_pool = (FLAGS_besas_enable_main_sf) ? im::GlobalMempool::instance()->create_ex<bsl::ResourcePool>() : REQ_RP(ctx);
    CHECK_FATAL_RETURN(resource_pool);
    
    static const char* FIELDS_KEY = "fields";
    try {
        bsl::AutoBuffer buffer;
        bsl::var::JsonDeserializer jd(*resource_pool);
        bsl::var::JsonSerializer js;
        const bsl::var::IVar& idea_ivar = jd.deserialize(adv.mt_json);

        if (!idea_ivar.is_dict() ||
            idea_ivar.get(FIELDS_KEY).is_null() ||
            !idea_ivar.get(FIELDS_KEY).is_array()) {
            CWARNING_LOG("parse meta error");
            return -1;
        }

        const bsl::var::IVar& fields_var = idea_ivar[FIELDS_KEY];
        idea->idea_field_vec.reserve(fields_var.size());

        for (size_t i = 0; i < fields_var.size(); ++i) {
            const bsl::var::IVar& field_var = fields_var[i];
            if (!field_var.is_dict()) {
                continue;
            }

            const bsl::var::IVar* var = NULL;
            int type = 0;
            if (!field_var.get("text").is_null()) {
                var = &field_var.get("text");
                type = feed::TEXT;
            } else if (!field_var.get("url").is_null()) {
                var = &field_var.get("url");
                type = feed::URL;
            } else if (!field_var.get("image").is_null()) {
                var = &field_var.get("image");
                type = feed::IMAGE;
            }

            if (var != NULL && !var->is_null() && var->is_dict()
                    && !var->get("key").is_null() && !var->get("value").is_null()) {
                const bsl::var::IVar& key = var->get("key");
                const bsl::var::IVar& value = var->get("value");
                if (!key.is_string()) {
                    CWARNING_LOG("field key[%d] is not string type", type);
                    continue;
                }
                const char* p_key = key.c_str();
                const char* p_value = NULL;

                // 如果有慧图的imgUrl，则不使用FIELDS_KEY里面的imgUrl/imgUrl_1/2/3
                if (adv.pa_idea_info.final_huitu_index.is_valid &&
                        adv.pa_idea_info.final_huitu_index.selected_huitu >= 0) {
                    if (strncmp(p_key, IDEA_IMAGE_KEY, strlen(IDEA_IMAGE_KEY)) == 0) {
                        CDEBUG_LOG("discard imgUrl(s):%s because of having huitu imgUrl(s)",
                                p_key);
                        continue;
                    }
                }

                if (g_switches_on(pa_add_adrest_idea_title)) {
                    if (strncmp(p_key, TITLE_KEY, strlen(TITLE_KEY)) == 0 && value.is_string()) {
                        adv.pa_ori_idea_title = value.c_str();
                        CDEBUG_LOG("set pa ori idea title[%s] from pa idea of json mt_content title_key", value.c_str());
                    }
                }

                if (value.is_string()) {
                    p_value = value.c_str();
                } else {
                    buffer.clear();
                    js.serialize(value, buffer);
                    p_value = buffer.c_str();
                }
                idea->idea_field_vec.emplace_back(
                        static_cast<feed::IdeaFieldType>(type), p_key, p_value);
                CDEBUG_LOG("parse adv field succ, key[%s], value[%s]", p_key, p_value);
            }
        }
    } catch (bsl::Exception& e) {
        CWARNING_LOG("catch exception when parse adv meta, msg[%s]", e.what());
        return -1;
    } catch (...) {
        CWARNING_LOG("catch exception when parse adv meta");
        return -1;
    }

    return 0;
}

int PaAdrestProcessModule::parse_idea_by_json_to_proto(
        im::remix::QueryContext* ctx, advt_data_t& adv, PaIdea* idea) {
    CHECK_FATAL_RETURN(idea != NULL);

    if (!JsonToProtoMessage(adv.mt_json, &idea->adrest_idea)) {
        CWARNING_LOG("parse adrest response from feedbs to pb failed: [%s]",
                       adv.mt_json);
        return -1;
    }
    pa::dsp::adrest::Idea& adrest_idea = idea->adrest_idea;
    idea->idea_field_vec.reserve(adrest_idea.fields().size());

    for (size_t i = 0; i < adrest_idea.fields().size(); ++i) {
        const pa::dsp::adrest::Idea_Field& field = adrest_idea.fields(i);
        if (field.has_text()) {
            idea->idea_field_vec.emplace_back(
                    feed::TEXT, field.text().key().c_str(), field.text().value().c_str());
        } else if (field.has_url()) {
            idea->idea_field_vec.emplace_back(
                    feed::URL, field.url().key().c_str(), field.url().value().c_str());
        } else if (field.has_image()) {
            idea->idea_field_vec.emplace_back(
                    feed::IMAGE, field.image().key().c_str(), field.image().value().c_str());
        }
    }

    return 0;
}

int PaAdrestProcessModule::complement_img_index_key(im::remix::QueryContext* q_ctx, 
            advt_data_t& adv, PaIdea* idea) {
    PaAdrestProcessQueryCtx* pa_adrest_ctx =
        dynamic_cast<PaAdrestProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, PaAdrestProcessModule));
    CHECK_FATAL_RETURN(pa_adrest_ctx != NULL);
    
    if (!idea->mt_requirement->is_video_mt()) {
        CDEBUG_LOG("no video mt");
        return 0;
    }
    if (adv.product_list.size() == 0) {
        CDEBUG_LOG("empty rank_product_list");
        return 0;
    }
    
    if (!idea->has_prod_video_url()) {
        CDEBUG_LOG("no prod video url");
        return 0;
    }

    PaProduct* product = pa_adrest_ctx->get_unit(adv, adv.product_list[0]);
    if (!product) {
        CWARNING_LOG("failed to get product for id[%llu]", adv.product_list[0]);
        return -1;
    }

    FinalFieldMap& product_map = product->field_map;
    // image_index在url模版中目前只有3张图,且不太可能增加
    // 如果未来改变则需要扫描一遍url得到image个数替换下面的数字
    for (int i = 0; i < PROD_VIDEO_IMAGE_INDEX_COUNT; i++) {
       STRING_POOL_RETURN(q_ctx, image_key, 
               SMALL_STR_LEN, "%s_%d", PRODUCT_IMAGE_INDEX_BASE_KEY, i + 1);
       uint64_t key_sign = create_sign64(image_key);
       CDEBUG_LOG("key:%s, key_sign:%lu", image_key, key_sign);
       // 没有找到key，则添加一个空字符串到map中，避免渲染失败，pavideo会兼容这种url
       if (!product_map.seek(key_sign)) {
           CDEBUG_LOG("can not find key:%s, key_sign:%lu, insert it", image_key, key_sign);
           product_map.insert(key_sign, "");
       }
    }

    return 0;
}

int PaAdrestProcessModule::prod_name_hard_verify(im::remix::QueryContext* q_ctx) {
    PaAdrestProcessQueryCtx* pa_adrest_ctx =
        dynamic_cast<PaAdrestProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, PaAdrestProcessModule));
    CHECK_FATAL_RETURN(pa_adrest_ctx != NULL);
    
    ThreadData& td = TD(q_ctx);
    adv_list_t& advlist = td.original_advlist;
    
    // 对于adv.idea里的product_list进行硬性校验，即产品的名字必须完全等于触发词
    // 该商品才有可能成为合法商品
    static const char* NAME_KEY = "name";
    uint64_t name_sign = create_sign64(NAME_KEY);
    
    for (adv_list_t::iterator it = advlist.begin(); it != advlist.end(); ++it) {
        advt_data_t& adv = *(*it);
        
        if (!adv.is_pa_refactor
                || !adv.is_valid_pastore
                || adv.pa_adv_trigger_type != pa::dsp::interface::MATCH_TYPE_SEARCH_KEYWORD) {
            continue;
        }
        
        // 字典内并未找到该广告主，说明不用进行此校验
        feed::feedas::dict::PaUserHardProdNameVerify prod_name_verify;
        if (xbuiltin::RESULT_FOUND != 
                Dict::seek<PA_PROD_NAME_HARD_VERIFY>(adv.user_id, &prod_name_verify)) {
            CDEBUG_LOG("user [%llu] not found in the dict", adv.user_id);
            continue;
        }

        STRING_POOL_COPY_RETURN(q_ctx, trigger_word, SMALL_STR_LEN,
                adv.pa_bs_info.trigger_feature.content().c_str());

        for (size_t prod_idx = 0; prod_idx < adv.product_list.size(); ++prod_idx) {
            uint64_t product_id = adv.product_list[prod_idx];
            PaProduct* product = pa_adrest_ctx->get_unit(adv, product_id);
            if (!product) {
                CWARNING_LOG("failed to get product for id[%llu]", product_id);
                continue;
            }

            const FinalFieldMap& field_map = product->field_map;
            const char** ptr = field_map.seek(name_sign);
            const char* p_value = nullptr;
            if (ptr && *ptr) {
                p_value = *ptr;
            }
            if (p_value == nullptr) {
                continue;
            }
            if (strcmp(trigger_word, p_value) != 0) {
                product->is_valid = false;
                CDEBUG_LOG("because of hard prod name verification, product[%llu] has been filtered", 
                        product->product_id);
            }
        }
        pa_adrest_ctx->compact_product_list(&adv);

        if (adv.product_list.size() <
                (size_t)adv.pa_idea_info.min_product_num){
            CDEBUG_LOG("adrest return too few product[%d<%d]",
                    adv.product_list.size(),
                    adv.pa_idea_info.min_product_num);
            adv.set_pastore_invalid(PA_PRODUCT_MATERIAL_FAILED_FLT_NUM);
        } else if (adv.product_list.size() >
                (size_t)adv.pa_idea_info.max_product_num) {
            adv.product_list.resize(adv.pa_idea_info.max_product_num);
        }
    }
    return 0;
}

int PaAdrestProcessModule::replace_dict_prod_opt_info(im::remix::QueryContext* ctx) {
    PaAdrestProcessQueryCtx* pa_adrest_ctx =
        dynamic_cast<PaAdrestProcessQueryCtx*>(GET_MODULE_CONTEXT(ctx, PaAdrestProcessModule));
    CHECK_FATAL_RETURN(pa_adrest_ctx != NULL);
    
    ThreadData& td = TD(ctx);
    adv_list_t& advlist = td.original_advlist;
    
    // 为了满足多组对照实验要求，且控制词表大小，在配置中记录当前实验查询的expid顺序
    // 例如2,1针对同一pid先查expid=2，若没查到再查expid=1
    uint32_t dict_exp_id = PD()->pa_opt_imgurl_replace_conf->dict_exp_id();
    if (dict_exp_id >= PD()->pa_opt_imgurl_replace_conf->dict_expid_list_size()) {
        CFATAL_LOG("dict index[%d] exceed dict expid list size.", dict_exp_id);
        return -1;
    }
    const auto& expid_list = PD()->pa_opt_imgurl_replace_conf->dict_expid_list(dict_exp_id).expid_list();

    for (adv_list_t::iterator it = advlist.begin(); it != advlist.end(); ++it) {
        advt_data_t& adv = *(*it);
        if (!adv.is_pa_refactor
                || !adv.is_valid_pastore
                || adv.product_list.size() == 0) {
            continue;
        }

        // 判断是否需要使用商品原始信息, 如果为是, 则不使用优化流信息
        if (g_switches_on(pa_enable_use_ori_prod_info)) {
            if (need_use_ori_prod_info(adv)) {
                continue;
            }
        }

        const auto& replace_mts = pa_adrest_ctx->get_style_ctx().replace_mts;
        if (replace_mts.find(adv.pa_mt_id) == replace_mts.end()) {
            continue;
        }
        CDEBUG_LOG("pa_mt_id[%llu], do dict opt info replace.", adv.pa_mt_id);

        // replace
        for (size_t pidx = 0; pidx < adv.product_list.size(); ++pidx) {
            PaIdea* idea = NULL;
            if(g_switches_on(prog_super_framework) && g_switches_on(pastore_prog_super_framework)) {
                idea = pa_adrest_ctx->get_pa_idea(adv.com_idea_id);
            } else {
                idea = pa_adrest_ctx->get_pa_idea(adv.idea_id);
            }
            if (!idea) {
                CWARNING_LOG("failed to get idea for adv[%llu]", adv.idea_id);
                continue; 
            }
            uint64_t product_id = adv.product_list[pidx];
            PaProduct* product = pa_adrest_ctx->get_unit(adv, product_id);
            if (!product) {
                CWARNING_LOG("failed to get product for id[%llu]", product_id);
                continue;
            }

            bool info_found = false;
            feed::feedas::dict::ProdOptInfoReplace opt_infos;
            for (const auto& expid : expid_list) {
                if (xbuiltin::RESULT_FOUND == 
                        Dict::seek<PA_PROD_OPT_REPLACE_INFO_DICT>(
                            product_id, expid, &opt_infos)) {
                    info_found = true;
                    break;
                }
            }

            if (!info_found) {
                CDEBUG_LOG("opt_info not found for prod[%llu].", product_id);
                continue;
            }
            // traverse [{k1, v1}, {k2, v2}, ...]
            for (const auto& opt_info : opt_infos.opt_info()) {
                const std::string& prod_key = opt_info.key();
                uint64_t prod_key_sign = create_sign64(prod_key);
                STRING_POOL_COPY_RETURN_WITH_LEN(ctx, replaced_value, MAX_FINAL_URL_LEN,
                                        opt_info.value().c_str(), opt_info.value().size());

                // 判断是否是覆盖原有商品信息
                bool is_replace_opt = false;
                if (g_switches_on(pa_enable_use_ori_prod_info)) {

                    const char** ptr = product->field_map.seek(prod_key_sign);
                    if (ptr) {
                        CDEBUG_LOG("pid[%llu], %s is replace_opt", product_id, prod_key.c_str());
                        is_replace_opt = true;
                    } else {
                        CDEBUG_LOG("pid[%llu], %s is append_opt", product_id, prod_key.c_str());
                    }

                    // 只记录是覆盖式替换的变更
                    if (is_replace_opt) {
                        CDEBUG_LOG("pid[%llu], record ori_val: %s",
                                product_id, product->field_map[prod_key_sign]);
                        product->diff_ori_field_map[prod_key_sign] = 
                            product->field_map[prod_key_sign];
                    }
                }

                CDEBUG_LOG("pid[%llu], field_map key[%s], dict replaced with value[%s].",
                               product_id, prod_key.c_str(), replaced_value);

                product->field_map[prod_key_sign] = replaced_value;

                if (idea->mt_requirement->is_1_n_mt()) {
                    const char *key = prod_key.c_str();

                    if (!CONSTANT::is_product_image_key(key)) {
                        continue;
                    }
                    int key_idx = get_expand_index(key);

                    // 记录变更前的商品属性
                    if (g_switches_on(pa_enable_use_ori_prod_info)) {
                        // 只记录是覆盖式替换的变更
                        if (is_replace_opt) {
                            CDEBUG_LOG("pid[%llu], record ori_img_val: %s",
                                    product_id, product->image_key_url_map[key_idx]);
                            product->diff_ori_image_key_url_map[key_idx] = 
                                product->image_key_url_map[key_idx];
                        }
                    }

                    CDEBUG_LOG("pid[%llu], image_key_url_map key[%d], replaced value[%s]",
                                   product_id, key_idx, replaced_value);
                    product->image_key_url_map[key_idx] = replaced_value;
                }
            }
        }
    }
    
    return 0;
}

bool PaAdrestProcessModule::need_use_ori_prod_info(advt_data_t& adv) {
    // 判断是否需要使用商品原图

    // 场景1: 广告在业务端使用了特定的慧图模板
    if (adv.huitu_id > 0 && 
            adv.pa_idea_info.final_huitu_index.selected_huitu >= 0) {
        CDEBUG_LOG("adv has valid huitu_id: %llu", adv.huitu_id);
        // 判断 huitu_id 以及 huitu_version 是否命中了特定的场景
        for (int i = 0; i < PD()->pa_use_ori_prod_conf->rstr_items_size(); ++i) {
            const feed::feedas::PaUseOriProdInfoConf_Item& item 
                = PD()->pa_use_ori_prod_conf->rstr_items(i);
            uint64_t huitu_id = item.huitu_id();
            uint64_t huitu_version = item.huitu_version();
            // 暂时只使用慧图模板id 即可, 不使用版本号, 后续若有必要, 再加上版本号进行区分
            if (huitu_id == adv.huitu_id) {
                CDEBUG_LOG("hit use_ori_prod_info huitu_id: %llu", adv.huitu_id);
                return true;
            }
        }
    }
    CDEBUG_LOG("NOT hit use_ori_prod_info huitu_id: %llu", adv.huitu_id);
    return false;
}

int PaAdrestProcessModule::pa_prod_categories_rewrite(im::remix::QueryContext* ctx) {

    PaAdrestProcessQueryCtx* pa_adrest_ctx =
        dynamic_cast<PaAdrestProcessQueryCtx*>(GET_MODULE_CONTEXT(ctx, PaAdrestProcessModule));
    CHECK_FATAL_RETURN(pa_adrest_ctx != NULL);

    ThreadData& td = TD(ctx);
    adv_list_t& advlist = td.original_advlist;

    for (adv_list_t::iterator it = advlist.begin(); it != advlist.end(); ++it) {
        advt_data_t& adv = *(*it);
        for (size_t pidx = 0; pidx < adv.product_list.size(); ++pidx) {
            PaIdea* idea = NULL;

            if(g_switches_on(prog_super_framework) && g_switches_on(pastore_prog_super_framework)) {
                idea = pa_adrest_ctx->get_pa_idea(adv.com_idea_id);
            } else {
                idea = pa_adrest_ctx->get_pa_idea(adv.idea_id);
            }
            if (!idea) {
                CDEBUG_LOG("failed to get idea for adv[%llu]", adv.idea_id);
                continue;
            }
            uint64_t product_id = adv.product_list[pidx];
            PaProduct* product = pa_adrest_ctx->get_unit(adv, product_id);
            if (!product) {
                CDEBUG_LOG("failed to get product for id[%llu]", product_id);
                continue;
            }

            CDEBUG_LOG("prod_categories_rewrite for product_id: %llu", product_id);
            if (0 != pa_prod_categories_rewrite_prod_level(ctx, product->field_map)) {
                CWARNING_LOG("failed to rewrite categories for [%llu]", product_id);
            }
        }
    }
    return 0;
}

int PaAdrestProcessModule::pa_prod_categories_rewrite_prod_level(
        im::remix::QueryContext* ctx, FinalFieldMap& product_map) {
    // 商品类目在线修正, 商品层级
    const char** cate_str = product_map.seek(CATEGORY_KEY_SIGN);
    const char** sub_cate_str = product_map.seek(SUB_CATEGORY_KEY_SIGN);
    const char** third_cate_str = product_map.seek(THIRD_CATEGORY_KEY_SIGN);

    const static char* EMPTY_CATE = "";

    // 允许部分类目为空, 增加灵活性
    const char* key_cate = (cate_str == nullptr) ? EMPTY_CATE : *cate_str;
    const char* key_sub_cate = (sub_cate_str == nullptr) ? EMPTY_CATE : *sub_cate_str;
    const char* key_third_cate = (third_cate_str == nullptr) ? EMPTY_CATE : *third_cate_str;

    // 查询改写规则
    uint32_t dict_version = PD()->pa_prod_opt_info_conf->prod_categories_rewrite_version();

    feed::feedas::dict::PaProdCategoriesRewriteDict rewrite_res;

    // 各个层级分别修正, 大部分是第三层级thirdCategory修正, 但保留对其他层级修正的能力
    if (xbuiltin::RESULT_FOUND ==
            Dict::seek<PA_PROD_CATEGORIES_REWRITE_DICT>(
                dict_version, key_cate, key_sub_cate, key_third_cate, CATEGORY_KEY, &rewrite_res)) {
        CDEBUG_LOG("rewrite category, from: [%s] to [%s]",
                product_map[CATEGORY_KEY_SIGN], rewrite_res.rewrite_value().c_str());
        STRING_POOL_COPY_RETURN_WITH_LEN(ctx, rewrite_value, MAX_FINAL_URL_LEN,
            rewrite_res.rewrite_value().c_str(), rewrite_res.rewrite_value().size());
        product_map[CATEGORY_KEY_SIGN] = rewrite_value;
    } else {
        CDEBUG_LOG("category [%s] not replaced", product_map[CATEGORY_KEY_SIGN]);
    }

    if (xbuiltin::RESULT_FOUND ==
            Dict::seek<PA_PROD_CATEGORIES_REWRITE_DICT>(
                dict_version, key_cate, key_sub_cate, key_third_cate, SUB_CATEGORY_KEY, &rewrite_res)) {
        CDEBUG_LOG("rewrite sub_category, from: [%s] to [%s]",
                product_map[SUB_CATEGORY_KEY_SIGN], rewrite_res.rewrite_value().c_str());
        STRING_POOL_COPY_RETURN_WITH_LEN(ctx, rewrite_value, MAX_FINAL_URL_LEN,
            rewrite_res.rewrite_value().c_str(), rewrite_res.rewrite_value().size());
        product_map[SUB_CATEGORY_KEY_SIGN] = rewrite_value;
    } else {
        CDEBUG_LOG("sub_category [%s] not replaced", product_map[SUB_CATEGORY_KEY_SIGN]);
    }

    if (xbuiltin::RESULT_FOUND ==
            Dict::seek<PA_PROD_CATEGORIES_REWRITE_DICT>(
                dict_version, key_cate, key_sub_cate, key_third_cate, THIRD_CATEGORY_KEY, &rewrite_res)) {
        CDEBUG_LOG("rewrite third_category, from: [%s] to [%s]",
                product_map[THIRD_CATEGORY_KEY_SIGN], rewrite_res.rewrite_value().c_str());
        STRING_POOL_COPY_RETURN_WITH_LEN(ctx, rewrite_value, MAX_FINAL_URL_LEN,
            rewrite_res.rewrite_value().c_str(), rewrite_res.rewrite_value().size());
        product_map[THIRD_CATEGORY_KEY_SIGN] = rewrite_value;
    } else {
        CDEBUG_LOG("third_category [%s] not replaced", product_map[THIRD_CATEGORY_KEY_SIGN]);
    }
    return 0;
}

int PaAdrestProcessModule::render_idea(im::remix::QueryContext* ctx) {
    PaAdrestProcessQueryCtx* pa_adrest_ctx =
        dynamic_cast<PaAdrestProcessQueryCtx*>(GET_MODULE_CONTEXT(ctx, PaAdrestProcessModule));
    CHECK_FATAL_RETURN(pa_adrest_ctx != NULL);
    
    ThreadData& td = TD(ctx);
    adv_list_t& advlist = td.original_advlist;
   
    FinalFieldMap& env_template_map = pa_adrest_ctx->get_env_template_map();

    if (pa_adrest_ctx->generate_user_template_map(env_template_map) != 0) {
        CWARNING_LOG("fail to generate_user_template_map");
        return -1;
    }

    if (pa_adrest_ctx->generate_time_template_map(env_template_map) != 0) {
        CWARNING_LOG("fail to generate_time_template_map");
        return -1;
    }

    if (pa_adrest_ctx->generate_device_id_template_map(env_template_map) != 0) {
        CDEBUG_LOG("fail to generate_device_id_template_map");
    }
 
    uint32_t valid_adv_cnt = 0;
    for (adv_list_t::iterator it = advlist.begin(); it != advlist.end(); ++it) {
        advt_data_t& adv = *(*it);
       
        // 程序化创意广告跳过，后续处理
        if (!adv.is_pa_refactor
                || !adv.is_valid_pastore
                || adv.is_program_idea) {
            CDEBUG_LOG("render idea skip adv[%llu], is_pa_refactor[%d], is_valid_pastore[%d], is_program_idea[%d]",
                    adv.idea_id, adv.is_pa_refactor, adv.is_valid_pastore, adv.is_program_idea);
            continue;
        }
            
        valid_adv_cnt++;
        if (pa_adrest_ctx->process_one_ad_idea(ctx, adv) != 0) {
            valid_adv_cnt--;
            // 防止覆盖内部细分状态
            if (adv.is_valid_pastore) {
                adv.set_pastore_invalid(PA_RENDER_IDEA_FAILED_FLT_NUM);
            }
        }
    }
    
    CDEBUG_LOG("after render_idea mod, render %d valid adv in adv_list", valid_adv_cnt);

    return 0;
}

int PaAdrestProcessModule::render_image(im::remix::QueryContext* ctx) {
    PaAdrestProcessQueryCtx* pa_adrest_ctx =
        dynamic_cast<PaAdrestProcessQueryCtx*>(GET_MODULE_CONTEXT(ctx, PaAdrestProcessModule));
    CHECK_FATAL_RETURN(pa_adrest_ctx != NULL);
    
    ThreadData& td = TD(ctx);
    adv_list_t& advlist = td.original_advlist;
    
    uint32_t valid_adv_cnt = 0;
    for (adv_list_t::iterator it = advlist.begin(); it != advlist.end(); ++it) {
        advt_data_t& adv = *(*it);
        
        // 程序化创意广告跳过，后续处理
        if (!adv.is_pa_refactor
                || !adv.is_valid_pastore
                || adv.is_program_idea) {
            CDEBUG_LOG("render image skip adv[%llu], is_pa_refactor[%d], is_valid_pastore[%d], is_program_idea[%d]",
                    adv.idea_id, adv.is_pa_refactor, adv.is_valid_pastore, adv.is_program_idea);
            continue;
        }
        
        valid_adv_cnt++;
        if (adv.ad_type != pa::dsp::interface::PRODUCT_CREATIVE) {
            // && !(adv.ad_type == pa::dsp::interface::ECOMMENCE_STORE_CAMPAIGN
                // && adv.is_program_idea)) {
            CDEBUG_LOG("not product_creative, skip render_image_mod");
            continue;
        }

        if (pa_adrest_ctx->process_one_ad_image(ctx, adv) != 0) {
            valid_adv_cnt--;
            if (adv.is_valid_pastore) { // 内部可能已经设置了子状态，不改写
                adv.set_pastore_invalid(PA_RENDER_IMAGE_FAILED_FLT_NUM);
            }
        }
    }

    CDEBUG_LOG("after render_image mod, render %d valid adv in adv_list", valid_adv_cnt);

    return 0;
}

int PaAdrestProcessQueryCtx::process_element_image(advt_data_t& adv, PaIdea* idea, 
        const std::string& image_service, uint32_t& flow_type) {
    for (auto& element: idea->program_element_item_list) {
        for (auto& image_desc: element.image_field_vec) {
            if (image_desc.url[0] == '\0') {
                continue;
            }
            base::StringPiece sp = get_domain(image_desc.url);
            feed::feedas::dict::ImageServiceWhitelistDict item;
            if ((Dict::seek<PA_IMAGE_SERVICE_WHITELIST>(sp.as_string().c_str(), &item)
                        == xbuiltin::RESULT_FOUND) && flow_type != TIEBA_FLOW_TYPE) {
                element.content_after_render_map[create_sign64(image_desc.key)] = image_desc.url;
                continue; // 对于白名单域名的图片地址，不再进行封装
            }

            // 商品广告竖版横投场景，不做图片的慧图封装
            if (g_switches_on(is_pa_prod_vv2h) && adv.is_pa_prod_vv2h) {
                CDEBUG_LOG("is pa prod vv2h adv, skip image packing");
                continue;
            }

            // 对于已经是image_service的图片地址，不再进行封装，但是需要新增签名
            if (image_service.compare(0, image_service.size(),
                                      image_desc.url, image_service.size()) == 0) {
                if (pack_image_url(adv, image_desc) != 0) {
                    element.is_valid = false;
                    break;
                }
                CDEBUG_LOG("image_desc.url is [%s].", image_desc.url);
                element.content_after_render_map[create_sign64(image_desc.key)] = image_desc.url;
                continue;
            }

            if (pack_one_image(adv, image_desc) != 0) {
                element.is_valid = false;
                break;
            }
            CDEBUG_LOG("image_desc.url is [%s].", image_desc.url);

            element.content_after_render_map[create_sign64(image_desc.key)] = image_desc.url;
        }
    }
    
    if (!idea->can_element_combine_idea()) {
        CWARNING_LOG("element image rander failed, idea:%lu", idea->idea_id);
        return -1;
    }
    
    return 0;
}

int PaAdrestProcessModule::render(im::remix::QueryContext* ctx) {
    PaAdrestProcessQueryCtx* pa_adrest_ctx =
        dynamic_cast<PaAdrestProcessQueryCtx*>(GET_MODULE_CONTEXT(ctx, PaAdrestProcessModule));
    CHECK_FATAL_RETURN(pa_adrest_ctx != NULL);
    
    ThreadData& td = TD(ctx);
    adv_list_t& advlist = td.original_advlist;

    uint32_t valid_adv_cnt = 0;
    for (adv_list_t::iterator it = advlist.begin(); it != advlist.end(); ++it) {
        advt_data_t& adv = *(*it);
       
        // 程序化创意广告跳过，后续处理
        if (!adv.is_pa_refactor
                || !adv.is_valid_pastore
                || adv.is_program_idea) {
            CDEBUG_LOG("render skip adv[%llu], is_pa_refactor[%d], is_valid_pastore[%d], is_program_idea[%d]",
                    adv.idea_id, adv.is_pa_refactor, adv.is_valid_pastore, adv.is_program_idea);
            continue;
        }
        
        if (pa_adrest_ctx->process_one_ad_content(ctx, adv) != 0) {
            CWARNING_LOG("adv[%llu] render mt content failed.", adv.winfo_id);
            if (adv.is_valid_pastore) {
                adv.set_pastore_invalid(PA_RENDER_FAILED_FLT_NUM);
            }
            continue;
        }
        
        valid_adv_cnt++;

        PaIdea* idea = pa_adrest_ctx->get_idea(adv);
        if (idea == NULL) {
            continue;
        }
        CDEBUG_LOG("pa adv[%llu] idea_id[%llu] mtid[%llu] final click_url[%s] "
                    "show_url[%s] title[%s] desc[%s] mt_content[%s]",
                    adv.winfo_id, adv.idea_id, adv.pa_mt_id, idea->final_click_url, idea->final_show_url, 
                    idea->final_title, idea->final_desc, idea->final_mt_content);
    }

    CDEBUG_LOG("after render mod, render %d valid adv in adv_list", valid_adv_cnt);

    return 0;
}

int PaAdrestProcessModule::pack_result(im::remix::QueryContext* ctx) {
    PaAdrestProcessQueryCtx* pa_adrest_ctx =
        dynamic_cast<PaAdrestProcessQueryCtx*>(GET_MODULE_CONTEXT(ctx, PaAdrestProcessModule));
    CHECK_FATAL_RETURN(pa_adrest_ctx != NULL);
    
    ThreadData& td = TD(ctx);
    adv_list_t& advlist = td.original_advlist;
    const aspreq_data_t& aspreq = td.aspreq_data;
    int src_id = aspreq.src_id[0];

    for (adv_list_t::iterator it = advlist.begin(); it != advlist.end(); ++it) {
        advt_data_t& adv = *(*it);
       
        // 程序化创意及门店广告跳过并标记为过滤，后续处理 
        if (!adv.is_pa_refactor
                || !adv.is_valid_pastore
                || adv.is_program_idea) {
            CDEBUG_LOG("pack result skip adv[%llu], is_pa_refactor[%d], is_valid_pastore[%d], is_program_idea[%d]",
                    adv.idea_id, adv.is_pa_refactor, adv.is_valid_pastore, adv.is_program_idea);
            if (g_switches_on(enable_pa_filter_adrest_fail) 
                    && (adv.is_program_idea || adv.is_store_refactor) && adv.is_valid_pastore) {
                CDEBUG_LOG("mark adv[%llu] as adrest failed", adv.idea_id);
                // adrest未处理/处理失败的过滤标记，只在这里标记
                adv.set_pastore_invalid(PA_ADREST_FAILED_FLT_NUM);
            }
            continue;
        }
        // 加一层兜底: 闪投商品广告竖版横投, 如果无底图且竖图为慧图url，过滤
        if (g_switches_on(fix_pa_vertical_video_trans_horizon) && adv.is_pa_prod_vv2h) { 
            PaIdea* idea = pa_adrest_ctx->get_idea(adv);
            if (NULL == idea) {
                CWARNING_LOG("cannot get pa adv idea[%lu]", adv.idea_id);
                continue;
            }
            CDEBUG_LOG("req src[%lu] bottom_picture[%s], horizontal_poster[%s]",
                src_id, idea->bottom_picture.c_str(), idea->horizontal_poster.c_str());
            if ((adv.pa_mt_id == MT_PA_PROD_VV2H || adv.pa_mt_id == MT_PA_PROD_VV2H_DOWNLOAD) && 
                    idea->bottom_picture.empty() && 
                    !idea->horizontal_poster.empty() && 
                    idea->horizontal_poster.find(PD()->pa_adrest_conf->huitu_base_url()) != string::npos) {
                CDEBUG_LOG("vv2h huitu embeds huitu img  in poster, discard");
                adv.set_pastore_invalid(PA_ADREST_VV2H_FLT_NUM);
                continue;
            }
        }
        
        pa_adrest_ctx->pack_one_ad(ctx, adv);
    }
    
    return 0;
}

int PaAdrestProcessQueryCtx::process_one_ad_idea(
        im::remix::QueryContext* ctx, advt_data_t& adv) { 
    PaIdea* idea = get_idea(adv);
    if (idea == NULL) {
        CWARNING_LOG("failed to get idea for winfo_id[%llu]", adv.winfo_id);
        return -1;
    }

    // 程序化创意huitu相关预处理
    if (adv.is_program_idea && select_element_huitu_template(adv, idea) != 0) {
        CWARNING_LOG("select element huitu template failed, adv[%llu]", adv.winfo_id);
        return -1;
    }

    // 渲染idea_key_value前的预处理
    if (pre_process_before_render_idea_key_value(adv, idea) != 0) {
        CWARNING_LOG("pre_process_before_render_idea_key_value failed");
        return -1;
    }

    // 渲染程序化创意元素key_value前的预处理
    if (adv.is_program_idea) {
        if (pre_process_before_render_element_key_value(adv, idea) != 0) {
            CWARNING_LOG("pre_process_before_render_element_key_value failed");
            return -1;
        }
    }

    // 广告基础信息写入模板替换map，unit_id等
    // 基础信息也存储到final_field_map
    for (const auto& item : get_env_template_map()) {
        idea->final_field_map.insert(item.first, item.second);
    }
    if (generate_adv_base_template_map(adv, idea, idea->final_field_map) != 0) {
        CWARNING_LOG("[BuildUrlMod] generate_adv_info_map failed.");
        return -1;
    }

    // 活动广告转置
    bsl::ResourcePool* p_resource_pool = (FLAGS_besas_enable_main_sf) ? im::GlobalMempool::instance()->create_ex<bsl::ResourcePool>() : REQ_RP(ctx);
    auto_convert_mt_for_campain_creative(p_resource_pool, adv, idea);

    // 电商店铺渲染程序化创意字段
    if (adv.is_program_idea && 
            adv.ad_type == pa::dsp::interface::ECOMMENCE_STORE_CAMPAIGN) {
        // 复用已有渲染逻辑
        if (render_program_idea_element(adv, idea) != 0) {
            CWARNING_LOG("render ecom store program idea failed.");
            return -1;
        }
    }

    // STORE DIFF POINT
    // 非商品广告直接使用final_field_map中环境参数、广告属性等等基础属性渲染MT
    if (adv.ad_type != pa::dsp::interface::PRODUCT_CREATIVE
            && adv.ad_type != pa::dsp::interface::STORE_CREATIVE) {
        // 活动计划目前不请求adrest，mt物料模板直接从bs返回，所以不需要渲染idea key value
        CDEBUG_LOG("adv[%llu] ad_type[%llu] return early", adv.idea_id, adv.ad_type);
        return 0;
    }

    // 获取mt所需商品数量
    size_t mt_product_size = adv.product_list.size();

    // 滑屏样式target url有多个，而计费串只有一个，不可能通过计费串302
    // 所以提供一个1x1像素假target url，供计费串跳转，真正跳转由前端发起
    if (idea->mt_requirement->is_slide_mt()) {
        idea->final_field_map[create_sign64(FAKE_CLICK_URL_KEY)] = FAKE_CLICK_URL_VALUE;
    }

    idea->final_field_map[naUrl_sign()] = "";
    idea->final_field_map[userPortrait_sign()] = "";
    idea->final_field_map[videoId_sign()] = "0";
    idea->final_field_map[title_sign()] = "";
    idea->final_field_map[exposureUrl_sign()] = "";
    // 支持ios universal link, 加一个默认空值防止渲染失败
    idea->final_field_map[ulkScheme_sign()] = EMPTY_STR;
    idea->final_field_map[ulkUrl_sign()] = EMPTY_STR;

    // ocpc支持全模版后，非下载样式需要单独处理
    if (!idea->mt_requirement->is_download_mt()) {
        if (handle_not_download_app_ads(adv, idea) != 0) {
            CWARNING_LOG("handdle_not_download_app_ads failed");
            return -1;
        }
    }

    // 慧图改造后,imgUrl在huitu大结构体中，因此需要提取出来
    if (get_huitu_img_url(adv, idea) != 0) {
        CWARNING_LOG("fail to get huitu image url");
        return -1;
    }

    // 模拟业务端idea image扩展物料字段,单图无扩展ID，三图必须有扩展ID
    // 单品单图:imgUrl,无需扩展
    //  1. 业务端字段：imgFloatText、imgWaterMark
    // 单品三图:imgUrl_1,imgUrl_2,imgUrl_3，无需扩展
    //  1. 业务端字段：imgFloatText_1/2/3, imgWaterMark_1/2/3
    // 三品三图:imgUrl，需要扩展为imgUrl_1,imgUrl_2,imgUrl_3
    //  1. 业务端字段：imgFloatText_1/2/3, imgWaterMark_1/2/3
    if (simulate_image_float_text(adv, idea) != 0) {
        CWARNING_LOG("simulate_image_float_text failed");
        return -1;
    }
    if (simulate_image_watermark(adv, idea) != 0) {
        CWARNING_LOG("simulate_image_watermark failed");
        return -1;
    }
    // 优质图片渲染实验
    if (simulate_idea_image_replace(adv, idea) != 0) {
        CWARNING_LOG("simulate_idea_image_replace failed");
        return -1;
    }

    // 动态标题替换实验
    idea_dync_title_replace(adv, idea);

    // 借用replace_picture_num高16位记录动态标题替换实验相关信息
    log_idea_dync_title_replace_info(adv, idea);

    // 多品单图样式,需要将从第二个商品的信息添加到第一个商品的FinalFieldMap中，后续利用其渲染图片
    CDEBUG_LOG("before large img, mt_product_size[%d], huitu_id[%llu]", 
            mt_product_size, idea->huitu_id);
    if (mt_product_size > 1) {
        if (idea->huitu_id != 0) {
            // 走全新的慧图渲染逻辑
            if (simulate_large_mt_huitu(adv, idea) != 0) {
                CWARNING_LOG("simulate_large_mt_huitu failed");
                return -1;
            }
        } else {
            // 走之前的词表渲染逻辑
            if (simulate_large_mt(adv, idea) != 0) {
                CWARNING_LOG("simulate_large_mt failed");
                return -1;
            }
        }
    }

    // 渲染创意
    if (render_idea_key_value(adv, idea) != 0) {
        CWARNING_LOG("render_idea_key_value failed");
        return -1;
    }

    // 渲染程序化创意元素
    if (adv.is_program_idea) {
        if (render_program_idea_element(adv, idea) != 0) {
            CWARNING_LOG("render program idea failed");
            return -1;
        }
    }
    // 在idea.idea_field_vec替换模板通配符成功后,统一后进行后处理
    // 后处理会对idea.final_field_map进行修改
    if (post_process_after_render_idea_key_value(adv, idea) != 0) {
        CWARNING_LOG("post_process_after_render_idea_key_value failed.");
        return -1;
    }

    return 0;
}

int PaAdrestProcessQueryCtx::render_idea_key_value(
        advt_data_t& adv, PaIdea* idea) {
    // 对idea物料每个字段进行模板替换
    // 生成final_field_map、url_field_map、image_field_map
    for (size_t fidx = 0; fidx < idea->idea_field_vec.size(); ++fidx) {
        pa_idea_field_t& field = idea->idea_field_vec[fidx];
        int replace_escape_type = (field.type == feed::URL 
                || field.type == feed::IMAGE) ?
            Renderer::URL_ESCAPE_WITHOUT_START : Renderer::NO_ESCAPE;
        const char* p_key = field.key.c_str();
        const char* p_value = field.value.c_str();

        CDEBUG_LOG("render_idea_key_value for idea_field_vec[%zu]: p_key[%s] p_value[%s]",
                fidx, p_key, p_value);

        bool is_image_related_key = false; // 判断是否为图片相关字段
        // 去掉下标后的key
        RESOURCE_POOL_CREATE_ARRAY_RETURN(
                _q_ctx, image_related_base_key, char, SMALL_STR_LEN);
        bool need_expand = false; // 渲染key和原key是否一致
        int expand_start = 0;
        int expand_end = 0;
        uint64_t sign = create_sign64(p_key);

        if (get_idea_key_render_type(adv, idea, p_key, sign, 
                    is_image_related_key, need_expand, image_related_base_key, 
                    SMALL_STR_LEN, expand_start, expand_end) != 0) {
            CWARNING_LOG("gene render_type for key[%s] failed", p_key);
            return -1;
        }

        CDEBUG_LOG("p_key[%s] p_value[%s]", p_key, p_value);
        //橱窗样式naUrl需要走扩展和不扩展两个流程
        if (field.type == feed::IMAGE 
                && CONSTANT::is_other_image_key(sign)) {
            // 插入非主图图片
            int size = idea->other_image_field_vec.size();
            idea->other_image_field_vec.resize(size + 1);
            idea->other_image_field_vec[size].is_expand = false;
            STRING_COPY_RETURN(idea->other_image_field_vec[size].key, SMALL_STR_LEN, p_key);
            STRING_COPY_RETURN(idea->other_image_field_vec[size].original_key, SMALL_STR_LEN, p_key);
            STRING_COPY_RETURN(idea->other_image_field_vec[size].base_key, SMALL_STR_LEN, p_key);
            idea->other_image_field_vec[size].url_template = p_value;
        } else if (!is_image_related_key) {
            const FinalFieldMap* product_map = NULL;
            if (adv.product_list.size() > 0) {
                PaProduct* first_product = get_unit(adv, adv.product_list[0]);
                if (first_product == NULL) {
                    CWARNING_LOG("failed to get product with id[%llu]", adv.product_list[0]);
                    return -1;
                }
                product_map = &first_product->field_map;
            }
            
            RESOURCE_POOL_CREATE_ARRAY_RETURN(_q_ctx, dest, char, MAX_FINAL_URL_LEN);

            std::unordered_map<uint64_t, std::string>* white_map = get_white_map(adv, p_key);
            if (render_idea_key_value(adv, idea, p_key, p_value,
                                 dest, MAX_FINAL_URL_LEN,
                                 replace_escape_type,
                                 white_map, product_map) != 0) {
                if (strcmp(p_key, NEW_DYNC_TITLE) == 0) {
                    // new_title 替换失败不做过滤，使用原title模版
                    CDEBUG_LOG("[%s] new_dync_title failed, use old title", p_key);
                    idea->has_dync_title = false;
                    continue;
                }
                if (CompMtRenderInfoList::instance().is_mt_comp_key(p_key)) {
                    CDEBUG_LOG("[%s] component render failed, skip", p_key);
                    continue;
                }
                adv.set_pastore_invalid(PA_RENDER_IDEA_FAILED_FLT_NUM,
                                   "Render failed[key:%s][item:%s][code:%u]", p_key,
                                   get_renderer().get_error_item().c_str(),
                                   get_renderer().get_error_code());
                CWARNING_LOG("%s", adv.filter_message.c_str());
                return -1;
            }

            if (idea->has_dync_title && strcmp(p_key, NEW_DYNC_TITLE) == 0) {
                // 使用titile替换时，将替换后的新title模板作为map 中 title_sign 对应的值
                // 用来替换mt_content中的title字段
                CDEBUG_LOG("new_title[%s] is avaliable, add to final_fiedld_map.", p_value);
                idea->final_field_map[title_sign()] = dest;
            }

            idea->final_field_map[sign] = dest;
            CDEBUG_LOG("insert into final field map, key[%s], template[%s], value[%s]",
                         p_key, p_value, dest);
        } else {
            CDEBUG_LOG("image field vec expand, curr_size[%d], expand_end[%d]",
                    idea->image_field_vec.size(), expand_end);
            // 因这里还无法知道某个图片该被第几个商品触发，所以全部把所有图片相关字段按照下标放入数组
            if (idea->image_field_vec.size() < expand_end) {
                idea->image_field_vec.resize(expand_end);
            }
            for (size_t expand_index = expand_start - 1;
                    expand_index <= expand_end - 1; ++expand_index) {
                PaImageDesc& image_desc = idea->image_field_vec[expand_index];
                if (strcmp(image_related_base_key, IDEA_IMAGE_KEY) == 0) {
                    // 模板中，非扩展的优先级更高
                    if (!need_expand || image_desc.url_template == NULL) {
                        image_desc.is_expand = need_expand;
                        STRING_COPY_RETURN(image_desc.original_key, SMALL_STR_LEN, p_key);
                        STRING_COPY_RETURN(image_desc.base_key, 
                                SMALL_STR_LEN, image_related_base_key);
                        STRING_PRINT_RETURN(image_desc.key, SMALL_STR_LEN,
                                            "%s_%d", image_desc.base_key, expand_index + 1);
                        image_desc.url_template = p_value;
                        CDEBUG_LOG("insert image_field_vec[%d], key[%s], ori_key[%s], "
                                     "base_key[%s], url_template[%s], is_expand[%d]",
                                     expand_index + 1, image_desc.key,
                                     p_key, image_related_base_key,
                                     p_value, need_expand);
                    }
                } else if (strcmp(image_related_base_key, IDEA_FLOAT_TEXT_KEY) == 0) {
                    image_desc.float_text_template = p_value;
                } else if (strcmp(image_related_base_key, IDEA_WATERMARK_MT_KEY) == 0) {
                    image_desc.watermark_template = p_value;
                } else if (strcmp(image_related_base_key, IDEA_IMAGE_REPLACE_KEY) == 0) {
                    image_desc.image_replace_template = p_value;
                } else if (strcmp(image_related_base_key, IDEA_IMAGE_TEXT) == 0) {
                    image_desc.image_text_template = p_value;
                } else if (strcmp(image_related_base_key, IDEA_IMAGE_TERGET_URL) == 0) {
                    image_desc.image_target_url_template = p_value;
                } else if (strcmp(image_related_base_key, IDEA_IMAGE_TEXT_2) == 0
                        || strcmp(image_related_base_key, IDEA_IMAGE_PRICE_KEY) == 0) {
                    image_desc.image_text_2_template = p_value;
                } else if (strcmp(image_related_base_key, IMG_DLINK_URL_KEY) == 0) {
                    image_desc.na_url_template = p_value;
                }
            }
        }
    }

    if (render_image_key_value(adv, idea) != 0) {
        CWARNING_LOG("render_image_key_value failed");
        return -1;
    }

    return 0;
}

int PaAdrestProcessQueryCtx::render_idea_key_value(
                        advt_data_t& adv, PaIdea* idea,
                        const char* key, const char* value,
                        char* dest, int dest_len, int replace_escape_type,
                        const std::unordered_map<uint64_t, std::string>* white_map,
                        const FinalFieldMap* product_map) {
    const char* from = value;
    // 商品部分，仅处理模板${}
    if (product_map != NULL) {
        char* replaced_from = nullptr;
        if (adv.is_pa_refactor) {
            // 优化流, 通过修改 value 中的占位符实现(复用后续的render逻辑)
            // 若当前流量无需使用优化流, 或商品属性缺失导致优化流失败, 仍可继续原始逻辑 
            if (g_switches_on(pa_prod_opt_info_from_adrest)) {
                if (do_idea_template_field_replace(
                            adv, key, value, product_map, replaced_from) == 0
                        && replaced_from != nullptr) {
                    from = replaced_from;
                } else {
                    CDEBUG_LOG("template[%s] no replace.", value);
                }
            }
            // 通用的商品属性 render 逻辑
            if (get_renderer().render(from, get_to_buf(from), MAX_FINAL_URL_LEN,
                        PRODUCT_TEPL_START_WITH, PRODUCT_TEPL_END_WITH,
                        *product_map, replace_escape_type, white_map) < 0) {
                CDEBUG_LOG("render product template failed for %s, %s", key, value);
                return -1;
            } else {
                CDEBUG_LOG("template[%s] replaced result[%s].", from, get_to_buf(from));
            }
        } else {
            // STORE DIFF POINT
            if (get_renderer().render(from, get_to_buf(from), MAX_FINAL_URL_LEN,
                                FEEDAS_NOT_PRODUCT_TEPL_START_WITH, FEEDAS_NOT_PRODUCT_TEPL_END_WITH,
                                *product_map, replace_escape_type, white_map) < 0) {
                return -1;
            }
        }
        from = get_to_buf(from);
    } else {
        CDEBUG_LOG("product map is NULL");
    }

    // 环境/用户/广告相关模板替换，需要用到#{}和{{}}两种模板
    if (get_renderer().render(from, get_to_buf(from), MAX_FINAL_URL_LEN,
                  NOT_PRODUCT_TEPL_START_WITH, NOT_PRODUCT_TEPL_END_WITH,
                  idea->final_field_map, replace_escape_type, white_map) < 0) {
        CDEBUG_LOG("render not product template failed for %s, %s", key, value);
        return -1;
    }
    from = get_to_buf(from);

    if (get_renderer().render(from, get_to_buf(from), MAX_FINAL_URL_LEN,
                      FEEDAS_NOT_PRODUCT_TEPL_START_WITH, FEEDAS_NOT_PRODUCT_TEPL_END_WITH,
                      idea->final_field_map, replace_escape_type, white_map) < 0) {
        CDEBUG_LOG("render feedas_not_prodcut_template failed for %s, %s", key, value);
        return -1;
    }
    from = get_to_buf(from);

    // 函数模板替换，FUNC[[xxxx]]，实际上不需要使用模板
    if (get_renderer().render(from, dest, dest_len,
                      FUNCTION_TEPL_START_WITH, FUNCTION_TEPL_END_WITH,
                      _env_template_map, replace_escape_type, white_map) < 0) {
        CDEBUG_LOG("render env template failed for %s, %s", key, value);
        return -1;
    };

    return 0;
}

int PaAdrestProcessQueryCtx::do_idea_template_field_replace(
        advt_data_t& adv, const char* key, const char* value, 
        const FinalFieldMap* product_map, char* &replaced_from) {
    if (key == nullptr || value == nullptr || product_map == nullptr) {
        CDEBUG_LOG("template replace empty ptr.");
        return -1;
    }

    // 判断当前字段是否允许优化替换
    uint64_t key_sign = create_sign64(std::string(key));
    CDEBUG_LOG("create_sign64, key=[%s], sign=[%lu].", key, key_sign);
    if (_opt_key_sign_whitemap.find(key_sign) == _opt_key_sign_whitemap.end()) {
        CDEBUG_LOG("key:%s is not in _opt_key_sign_whitemap, skip", key);
        return -1;
    }

    // userid 粒度的白名单控制
    if (g_switches_on(pa_enable_template_replace_userid_whitelist)) {
        if (_need_userid_control_key_whitemap.find(key_sign) != _need_userid_control_key_whitemap.end()) {

            feed::feedas::dict::PaTemplateReplaceUseridWhitelistDict dict_res;
            if (xbuiltin::RESULT_FOUND !=
                    Dict::seek<PA_TEMPLATE_REPLACE_USERID_WHITELIST_DICT>(adv.user_id, &dict_res)) {
                CDEBUG_LOG("[%lu] is not in template_replace_userid_whitelist", adv.user_id);
                return -1;
            }
        } else {
            CDEBUG_LOG("key=[%s] does not need userid contrl", key);
        }
    }

    // 判断当前字段是否是图片类特殊的不需要替换的场景
    if (g_switches_on(pa_enable_skip_opt_by_condition)) {
        if ((_conditinal_opt_img_key_whitemap.find(key_sign) != _conditinal_opt_img_key_whitemap.end())
                && is_skip_opt_image_condition(adv)) {
            CDEBUG_LOG("key:%s is_skip_opt_image_condition, skip", key);
            return -1;
        }
    }

    uint64_t cmatch_id = _style_ctx.cmatch_id;
    uint64_t mt_id = adv.pa_mt_id;
    uint64_t exp_id = PD()->pa_prod_opt_info_conf->prod_opt_exp_id();

    // 判断当前字段是否允许替换
    feed::feedas::dict::PaProdFormalOptInfoDict opt_res;
    if (0 != get_formal_opt_res(cmatch_id, mt_id, exp_id, key, opt_res)) {
        CDEBUG_LOG("key not found in opt_info_dict, c=%lu, m=%lu, e=%lu, key=%s",
                cmatch_id, mt_id, exp_id, key);
        return -1;
    }

    // 替换率, 可以控制在特定场景下概率性替换, 保证线上多样性
    float opt_ratio = opt_res.opt_ratio();
    if (opt_ratio < 0 || opt_ratio > 1) {
        opt_ratio = 1.0;
    }
    if (FLAGS_bda_test) {
        opt_ratio = 1.0;
    }
    double random_prob = base::RandDouble();
    if (random_prob > opt_ratio) {
        CDEBUG_LOG("random skip optimization");
        return -1;
    }

    if (opt_res.opt_type() == feed::feedas::dict::PaProdFormalOptInfoDict::FULL_REPLACE) {
        CDEBUG_LOG("try full_replace key[%s]", key);
        if (0 != do_tpl_full_replace(adv, value, product_map, opt_res, replaced_from)) {
            CDEBUG_LOG("do_tpl_full_replace fail for key=%s, value=%s", key, value);
            return -1;
        }
        CDEBUG_LOG("template replaced success ori[%s] new[%s].", value, replaced_from);
    } else if (opt_res.opt_type() == feed::feedas::dict::PaProdFormalOptInfoDict::INNER_REPLACE) {
        CDEBUG_LOG("try inner_replace key[%s]", key);
        if (0 != do_tpl_inner_replace(adv, value, product_map, opt_res, replaced_from)) {
            CDEBUG_LOG("do_tpl_inner_replace fail for key=%s, value=%s", key, value);
            return -1;
        }
        CDEBUG_LOG("template replaced success ori[%s] new[%s].", value, replaced_from);
    } else {
        CDEBUG_LOG("unknown opt_type: %u", opt_res.opt_type());
        return -1;
    }

    return 0;
}

int PaAdrestProcessQueryCtx::get_prod_cate_sign(const std::string& str, uint32_t* sign) {
    // 获取商品类目签名
    *sign = UINT32_HASH_FUNCTION_SEED;
    for (auto& ch : str) {
        *sign = ((*sign << 5) + *sign) + ch;
    }
    *sign &= ~(1 << (IM_HALF_SIGN_WIDTH - 1));
    return 0;
}

bool PaAdrestProcessQueryCtx::is_skip_opt_image_condition(const advt_data_t& adv) {
    // 判断当前字段是否是图片类特殊的不需要替换的场景
    //
    // 场景1: 广告在业务端使用了特定的慧图模板
    if (adv.huitu_id > 0 && 
            adv.pa_idea_info.final_huitu_index.selected_huitu >= 0) {
        CDEBUG_LOG("adv has valid huitu_id: %llu", adv.huitu_id);
        // 判断 huitu_id 以及 huitu_version 是否命中了特定的场景
        for (int i = 0; i < PD()->pa_use_ori_prod_conf->rstr_items_size(); ++i) {
            const feed::feedas::PaUseOriProdInfoConf_Item& item 
                = PD()->pa_use_ori_prod_conf->rstr_items(i);
            uint64_t huitu_id = item.huitu_id();
            uint64_t huitu_version = item.huitu_version();
            // 暂时只使用慧图模板id 即可, 不使用版本号, 后续若有必要, 再加上版本号进行区分
            if (huitu_id == adv.huitu_id) {
                CDEBUG_LOG("hit use_ori_prod_info huitu_id: %llu", adv.huitu_id);
                return true;
            }
        }
    }
    CDEBUG_LOG("NOT hit use_ori_prod_info huitu_id: %llu", adv.huitu_id);
    return false;
}

int PaAdrestProcessQueryCtx::do_tpl_full_replace(
        advt_data_t& adv,
        const char* value,
        const FinalFieldMap* product_map,
        const feed::feedas::dict::PaProdFormalOptInfoDict& opt_res,
        char* &replaced_from) {
    // 满足条件的备选优化结果, 挑选一个
    std::vector<char*> candidate_phs;
    candidate_phs.reserve(opt_res.opt_fields_size());

    for (auto fld : opt_res.opt_fields()) {
        uint64_t to_field_sign = create_sign64(fld.to_field().c_str()); 
        if (product_map->seek(to_field_sign) == nullptr) {
            CDEBUG_LOG("key: [%s] key sign[%lu] not found in prod map.",
                    fld.to_field().c_str(), to_field_sign);
            continue;
        }
        STRING_POOL_COPY_RETURN_WITH_LEN(_q_ctx, to_field_ph, MAX_FINAL_URL_LEN,
            fld.to_field_placeholder().c_str(), fld.to_field_placeholder().size());
        candidate_phs.emplace_back(to_field_ph);
        CDEBUG_LOG("adding to candidate_phs: value=%s", to_field_ph);
    }

    if (!candidate_phs.empty()) {
        char* selected_elem = NULL;
        bool selected = true;
        if (FLAGS_bda_test) {
            selected_elem = candidate_phs.at(0);
        } else {
            int selected_num = SelectUtil::random_select(candidate_phs.begin(), candidate_phs.end(), 1);
            if (selected_num > 0) {
                selected_elem = candidate_phs.at(0);
            } else {
                selected = false;
            }
        }
        if (!selected || selected_elem == NULL) {
            CDEBUG_LOG("can not select elem from candidate_phs");
            return -1;
        }
        CDEBUG_LOG("selected_elem: %s", selected_elem);
        STRING_POOL_COPY_RETURN_WITH_LEN(_q_ctx,
                tmp_replaced_from, MAX_FINAL_MT_CONTENT_LEN, selected_elem, strlen(selected_elem));
        replaced_from = tmp_replaced_from;
    } else {
        CDEBUG_LOG("can not find elem for candidate_phs, try prod category based prior title template");
        // 基于商品类目进行优质标题补余, 可以使用渲染好的标题直接替换
        if (g_switches_on(pa_enable_prod_cate_title_tpl)) {
            if (0 != gen_title_by_prod_category(adv, product_map, value, replaced_from)) {
                CDEBUG_LOG("gen_title_by_prod_category failed");
            } else {
                CDEBUG_LOG("after gen_title_by_prod_category, value=%s, new_value=%s", value, replaced_from);
            }
        }
    }
    CDEBUG_LOG("after_full_replace, value=%s, new_value=%s", value, replaced_from);
    return 0;
}

int PaAdrestProcessQueryCtx::do_tpl_inner_replace(
        advt_data_t& adv,
        const char* value,
        const FinalFieldMap* product_map,
        const feed::feedas::dict::PaProdFormalOptInfoDict& opt_res,
        char* &replaced_from) {
    // 获取所有的需要替换的结果
    for (auto fld : opt_res.opt_fields()) {
        uint64_t to_field_sign = create_sign64(fld.to_field().c_str()); 
        if (product_map->seek(to_field_sign) == nullptr) {
            CDEBUG_LOG("to_field_sign [%lu] not found in prod map.", to_field_sign);
            continue;
        }
        // 注意, 这里记录的是 from_field_sign -> to_field_placeholder 的映射
        // 举例: 借用 render 函数, 将 xxx${image}xxx 渲染成 xxx${optimizer.opt_image}xxx
        uint64_t from_field_sign = create_sign64(fld.from_field().c_str()); 
        STRING_POOL_COPY_RETURN_WITH_LEN(_q_ctx, to_field_ph, MAX_FINAL_URL_LEN,
            fld.to_field_placeholder().c_str(), fld.to_field_placeholder().size());
        _opt_tpl_map.insert(from_field_sign, to_field_ph);
        CDEBUG_LOG("adding to _opt_tpl_map: key=%lu, value=%s", from_field_sign, to_field_ph);
    }

    if (_opt_tpl_map.empty()) {
        CDEBUG_LOG("_opt_tpl_map is empty");
        return -1;
    }

    // 复用 render, 执行占位符替换
    replaced_from = get_to_buf(replaced_from);
    if (get_renderer().render(value, replaced_from, MAX_FINAL_URL_LEN,
                  PRODUCT_TEPL_START_WITH, PRODUCT_TEPL_END_WITH,
                  _opt_tpl_map, Renderer::NO_ESCAPE, NULL, true) < 0) {
        CDEBUG_LOG("template render replace failed");
        return -1;
    }
    return 0;
}

int PaAdrestProcessQueryCtx::get_formal_opt_res(
        uint64_t cmatch_id, uint64_t mt_id, uint64_t exp_id,
        const char* key, feed::feedas::dict::PaProdFormalOptInfoDict& opt_res) {
    // 判断特定的场景下是否可以使用优化流, 分 cmatch 和mt 控制, 并且有实验版本
    // 允许通配, cmatch 通配0, mt_id 通配0
    if (Dict::seek<PA_PROD_FORMAL_OPT_INFO_DICT>(
                mt_id, exp_id, cmatch_id, key, &opt_res) == xbuiltin::RESULT_FOUND) {
        CDEBUG_LOG("template found for mt[%lu], exp_id[%lu], cmatch_id[%lu], key[%s].",
                mt_id, exp_id, cmatch_id, key);
    } else if (Dict::seek<PA_PROD_FORMAL_OPT_INFO_DICT>(
                0, exp_id, cmatch_id, key, &opt_res) == xbuiltin::RESULT_FOUND) {
        CDEBUG_LOG("template found for all_mt, exp_id[%lu], cmatch_id[%lu], key[%s].",
                exp_id, cmatch_id, key);
    } else if (Dict::seek<PA_PROD_FORMAL_OPT_INFO_DICT>(
                mt_id, exp_id, 0, key, &opt_res) == xbuiltin::RESULT_FOUND) {
        CDEBUG_LOG("template found for mt[%lu], exp_id[%lu], all cmatch, key[%s].",
                mt_id, exp_id, key);
    } else if (Dict::seek<PA_PROD_FORMAL_OPT_INFO_DICT>(
                0, exp_id, 0, key, &opt_res) == xbuiltin::RESULT_FOUND) {
        CDEBUG_LOG("template found for all_mt, exp_id[%lu], all cmatch, key[%s].", exp_id, key);
    } else {
        CDEBUG_LOG("template not found, input mt[%lu], exp_id[%lu], cmatch_id[%lu], key[%s].",
                mt_id, exp_id, cmatch_id, key);
        return -1;
    }
    return 0;
}

int PaAdrestProcessQueryCtx::gen_title_by_prod_category(
        advt_data_t& adv,
        const FinalFieldMap* product_map, const char* value, char* &replaced_from) {

    replaced_from = NULL;

    // 基于商品的类目信息 查询优化标题(模板)
    size_t product_template_size = adv.product_list.size();
    if (product_template_size == 0) {
        CDEBUG_LOG("no product");
        return 0;
    }
    uint64_t product_id = adv.product_list[0];
    PaProduct* first_product = get_unit(adv, product_id);

    if (first_product == NULL) {
        CDEBUG_LOG("first_product is NULL");
        return 0;
    }
    CDEBUG_LOG("current_product_id: %lu", product_id);

    // 计算商品类目签名
    uint32_t category_sign = 0;
    uint32_t sub_category_sign = 0;
    uint32_t third_category_sign = 0;

    const char** cate_str = product_map->seek(CATEGORY_KEY_SIGN);
    const char** sub_cate_str = product_map->seek(SUB_CATEGORY_KEY_SIGN);
    const char** third_cate_str = product_map->seek(THIRD_CATEGORY_KEY_SIGN);
    if (cate_str != nullptr) {
        get_prod_cate_sign(*cate_str, &category_sign);
        CDEBUG_LOG("category: %s, category_sign: %u", *cate_str, category_sign);
    }
    if (sub_cate_str != nullptr) {
        get_prod_cate_sign(*sub_cate_str, &sub_category_sign);
        CDEBUG_LOG("sub_category: %s, sub_category_sign: %u", *sub_cate_str, sub_category_sign);
    }
    if (third_cate_str != nullptr) {
        get_prod_cate_sign(*third_cate_str, &third_category_sign);
        CDEBUG_LOG("third_category: %s, third_category_sign: %u", *third_cate_str, third_category_sign);
    }
    CDEBUG_LOG("get cate signs by get_prod_cate_sign: %u, %u, %u",
            category_sign, sub_category_sign, third_category_sign);

    if (0 == category_sign && 0 == sub_category_sign && 0 == third_category_sign) {
        CDEBUG_LOG("category_signs not intact");
        return 0;
    }

    // 查本地词表, 获取商品类目推荐的标题
    uint64_t tpl_version = PD()->pa_prod_opt_info_conf->prod_cate_title_tpl_version();
    float score_thr = PD()->pa_prod_opt_info_conf->prod_cate_title_tpl_score_thr();

    feed::feedas::dict::PaProdCateTitleTplDict tpl_res;

    if (xbuiltin::RESULT_FOUND !=
            Dict::seek<PA_PROD_CATE_TITLE_TPL_DICT>(
                tpl_version, category_sign, sub_category_sign, third_category_sign, &tpl_res)) {
        CDEBUG_LOG("current category do not have title templates");
        return 0;
    }
    if (tpl_res.opt_title_items_size() == 0) {
        CDEBUG_LOG("no title templates");
        return 0;
    }
    // 备选标题按照 score 降序排序, 若查找到当前标题相同的备选, 可直接退出
    uint32_t ori_title_sign = 0 ;
    get_prod_cate_sign(value, &ori_title_sign);
    CDEBUG_LOG("ori_title_sign, title %s, sign: %u", value, ori_title_sign);

    // 符合筛选条件的备选标题
    std::vector<feed::feedas::dict::OptTitleItem> candidate_opt_res;
    candidate_opt_res.reserve(tpl_res.opt_title_items_size());

    for (int i = 0; i < tpl_res.opt_title_items_size(); ++i) {
        feed::feedas::dict::OptTitleItem ot_item = tpl_res.opt_title_items(i);
        CDEBUG_LOG("processing, title %s, score: %f",
                ot_item.title().c_str(), ot_item.score());

        if (ot_item.score() < score_thr) {
            CDEBUG_LOG("filter_by_score_thr, title %s, score: %f",
                    ot_item.title().c_str(), ot_item.score());
            continue;
        }

        if (ot_item.title_sign() == ori_title_sign) {
            CDEBUG_LOG("candidate selection break at ori_title %s, score: %f",
                    ot_item.title().c_str(), ot_item.score());
            break;
        }
        candidate_opt_res.emplace_back(ot_item);
    }

    if (candidate_opt_res.size() == 0) {
        CDEBUG_LOG("no candidate_opt_res title templates");
        return 0;
    }

    int random_index = int(base::RandInt(0, candidate_opt_res.size() - 1));
    if (FLAGS_bda_test) {
        random_index = 0;
    }
    std::string selected_title_tpl = candidate_opt_res.at(random_index).title();
    CDEBUG_LOG("selected_title_tpl, title %s score: %f",
            candidate_opt_res.at(random_index).title().c_str(),
            candidate_opt_res.at(random_index).score());

    // 尝试 render, 如果失败直接放弃
    replaced_from = get_to_buf(replaced_from);
    if (get_renderer().render(selected_title_tpl.c_str(),
                                      replaced_from, MAX_FINAL_URL_LEN,
                                      PRODUCT_TEPL_START_WITH, PRODUCT_TEPL_END_WITH,
                                      *product_map, Renderer::NO_ESCAPE) < 0) {
        CDEBUG_LOG("prod cate title template render replace failed");
        replaced_from = NULL;
        return -1;
    }
    return 0;
}

int PaAdrestProcessQueryCtx::get_idea_key_render_type(
                        advt_data_t& adv, PaIdea* idea,
                        const char* key, uint64_t key_sign,
                        bool& is_image_related_key,
                        bool& need_expand,
                        char* image_related_base_key, int len,
                        int& expand_start, int& expand_end) {
    int mt_image = idea->mt_requirement->idea_requirement().image_size();
    int image_related_key_expand_index = 0; // 如果为扩展key，扩展的index
    if (CONSTANT::is_image_related_key(key_sign)) {
        is_image_related_key = true;
        need_expand = true;
        expand_start = 1;
        if (idea->mt_requirement->is_slide_mt()) {
            expand_end = adv.product_list.size();
        } else {
            expand_end = mt_image;
        }
        // 由于程序化创意528、529把img_size设置成了0（创意渲染写死的mt没有图片）
        // 这里可能出现start>end情况，所以做一层兜底逻辑
        expand_end = std::max(expand_end, expand_start);
        STRING_COPY_RETURN(image_related_base_key, len, key);
    } else if (CONSTANT::is_image_related_expand_key(
                key, image_related_key_expand_index, image_related_base_key, len)) {
        is_image_related_key = true;
        need_expand = false;
        if (image_related_key_expand_index <= 0) {
            CWARNING_LOG("key[%s], bad index: %d ", 
                    key, image_related_key_expand_index);
            return -1;
        }
        expand_start = expand_end = image_related_key_expand_index;
    }
    CDEBUG_LOG("get_idea_key_render_type, key[%s], is_img_related[%d], "
                 "need_expand[%d], img_related_base_key[%s], start[%d], end[%d]",
                 key, is_image_related_key, need_expand,
                 image_related_base_key, expand_start, expand_end);

    return 0;
}

// V2修复活动计划下换图失效问题，场景如下
// 1. 以单品单图为例，活动计划时imgUrl字段不包含商品模板字段
// 2. 所以render_image_key_value时，认为imgUrl不需要用商品模板,使用全局模板进行渲染
// 3. 该创意配置了图片替换，替换url包含商品模板字段
// 4. 替换url替换失败
// 修复方案：
// 1. 在判断是否需要商品模板前，先选择好使用imgUrl还是替换url
// 2. 不在使用imgUrl对替换url出错时进行补余
// 该方案不解决如下问题:
// 1. 活动单元退化成非商品单元，此时如果替换url包含商品模板则会替换失败，符合业务逻辑
int PaAdrestProcessQueryCtx::render_image_key_value(advt_data_t& adv, PaIdea* idea) {
    int product_template_size = adv.product_list.size();

    PaImageSelector image_selector(this, adv, idea);
    for (size_t fidx = 0, pt_index = 0; 
            fidx < idea->image_field_vec.size(); ++fidx) {

        PaImageDesc &image_desc = idea->image_field_vec[fidx];

        CDEBUG_LOG("start render image_field_vec[%zu], key:%s, url_template:%s",
                fidx, image_desc.key, image_desc.url_template);

        if (image_desc.image_replace_template != nullptr) {
            image_desc.url_template = image_desc.image_replace_template;
        }
        if (image_desc.url_template == nullptr) {
            CDEBUG_LOG("image vec[%zu]'s url template is NULL", fidx);
            continue;
        }
        image_desc.has_product_template = has_product_template(image_desc.url_template);

        FinalFieldMap* product_map = nullptr;
        if (image_desc.has_product_template) {
            if (idea->mt_requirement->is_1_n_mt() && product_template_size > 0) {
                PaProduct* first_product = get_unit(adv, adv.product_list[0]);
                if (first_product == NULL) {
                    CWARNING_LOG("failed to get first product");
                    return -1;
                }
                CDEBUG_LOG("adv[%llu] image idx[%d] get product[%llu]", adv.winfo_id, fidx, first_product->product_id);
                product_map = &first_product->field_map;
                // 单品三图非自提图片
                if (idea->image_type == 1 
                        || (idea->image_type == 0 && idea->is_conf_image_index)) {
                    // 优先主图和配置固定下标
                    const char* p_value = image_selector.get_image(fidx);
                    CDEBUG_LOG("find img %zu", fidx);
                    if (p_value != nullptr) {
                        CDEBUG_LOG("find img %zu, %s", fidx, p_value);
                        (*product_map)[CONSTANT::product_image_index_sign(fidx)] = p_value;
                    } else if (idea->is_conf_image_index) {
                        // 如果是配置固定顺序的就报错
                        CWARNING_LOG("image [%zu] not find in product image key url map", fidx);
                        return -1;
                    }
                } else {
                    // 使用 more image 1 2 3
                    CDEBUG_LOG("fix more image order");
                }
            } else if (pt_index < product_template_size) {
                // 多品多图逻辑
                PaProduct* product = get_unit(adv, adv.product_list[pt_index]);
                if (product == NULL) {
                    CWARNING_LOG("failed to get first product");
                    return -1;
                }
                CDEBUG_LOG("adv[%llu] image idx[%zu] get product[%llu]", adv.winfo_id, fidx, product->product_id);
                product_map = &product->field_map;
                ++pt_index;
            } else {
                // 自提固定图片
                CDEBUG_LOG("adv[%llu] image idx[%zu] campaign fixed image",
                        adv.winfo_id, fidx);
                continue;
            }
        }

        if (product_map == nullptr) {
            CDEBUG_LOG("product map is NULL before render one image");
        } else {
            CDEBUG_LOG("product map is not NULL!");
        }

        if (product_map != nullptr
                && product_map->seek(INNER_PRODUCT_ID_sign())) {
            image_desc.product_id.assign((*product_map)[INNER_PRODUCT_ID_sign()]);
        }

        if (render_one_image(adv, idea, image_desc, product_map) != 0) {
            CDEBUG_LOG("render_one_image failed for idea.image_field_vec, idx: %zu", fidx);
            return -1;
        }
    }

    for (auto & image_desc : idea->other_image_field_vec) {
        if (image_desc.url_template == NULL) {
            continue;
        }
        FinalFieldMap* product_map = NULL;
        if (product_template_size > 0) {
            PaProduct* product = get_unit(adv, adv.product_list[0]);
            if (product == NULL) {
                CWARNING_LOG("failed to get first product");
                return -1;
            }
            product_map = &product->field_map;
        }
        if (render_one_image(adv, idea, image_desc, product_map) != 0) {
            CDEBUG_LOG("render_one_image failed for idea.other_image_field_vec, url_template: %s",
                    image_desc.url_template);
            return -1;
        }
    }

    return 0;
}

int PaAdrestProcessQueryCtx::render_one_image(advt_data_t& adv, PaIdea* idea,
            PaImageDesc& image_desc, FinalFieldMap* product_map) {
    if (render_single_image_key_value(adv, idea, image_desc, product_map) != 0) {
        adv.set_pastore_invalid(PA_RENDER_IDEA_FAILED_FLT_NUM,
                           "Render failed[key:%s][item:%s][code:%u]", image_desc.key,
                           get_renderer().get_error_item().c_str(),
                           get_renderer().get_error_code());
        CWARNING_LOG("%s", adv.filter_message.c_str());
        return -1;
    }

    CDEBUG_LOG("render url for image[%s], value[%s]", image_desc.key, image_desc.url);

    // 对于固定图片，这里不清楚是否进行了物料退化，所以不进行渲染浮层（理论上可以做到，下期做）
    if (image_desc.float_text_template != NULL && image_desc.has_product_template) {
        if (render_idea_key_value(adv, idea, 
                              image_desc.key, image_desc.float_text_template,
                              image_desc.float_text, SMALL_STR_LEN,
                              Renderer::NO_ESCAPE, NULL, product_map) != 0) {
            adv.set_pastore_invalid(PA_RENDER_IDEA_FAILED_FLT_NUM,
                               "Render failed[key:%s][item:%s][code:%u]", image_desc.key,
                               get_renderer().get_error_item().c_str(),
                               get_renderer().get_error_code());
            CWARNING_LOG("%s", adv.filter_message.c_str());
            return -1;
        }
        CDEBUG_LOG("render float for image[%s], value[%s]",
                     image_desc.key, image_desc.float_text);
    }

    if (image_desc.watermark_template != NULL) {
        if (render_idea_key_value(adv, idea,
                              image_desc.key,
                              image_desc.watermark_template,
                              image_desc.watermark_mt, SMALL_STR_LEN,
                              Renderer::NO_ESCAPE, NULL, product_map) != 0) {
            adv.set_pastore_invalid(PA_RENDER_IDEA_FAILED_FLT_NUM,
                               "Render failed[key:%s][item:%s][code:%u]", image_desc.key,
                               get_renderer().get_error_item().c_str(),
                               get_renderer().get_error_code());
            CWARNING_LOG("%s", adv.filter_message.c_str());
            return -1;
        }
        CDEBUG_LOG("render watermark for image[%s], value[%s]",
                     image_desc.key, image_desc.watermark_mt);
    }
    if (image_desc.image_text_template != NULL) {
        if (render_idea_key_value(adv, idea,
                              image_desc.key, image_desc.image_text_template,
                              image_desc.text, SMALL_STR_LEN,
                              Renderer::NO_ESCAPE, NULL, product_map) != 0) {
            adv.set_pastore_invalid(PA_RENDER_IDEA_FAILED_FLT_NUM,
                               "Render failed[key:%s][item:%s][code:%u]", image_desc.key,
                               get_renderer().get_error_item().c_str(),
                               get_renderer().get_error_code());
            CWARNING_LOG("%s", adv.filter_message.c_str());
            return -1;
        }
        // truncate text
        auto find = idea->mt_requirement->text_requirement_map().find(IDEA_IMAGE_TEXT);
        if (find != idea->mt_requirement->text_requirement_map().end()) {
            int max_length = find->second.max_length();
            if (max_length != 0) {
                int original_len = strlen(image_desc.text);
                if (original_len > max_length) {
                    int truncate_len = max_length - strlen(_s_title_truncate_postfix);
                    truncate_gbk(image_desc.text, truncate_len);
                    strcat(image_desc.text, _s_title_truncate_postfix);
                }
            }
        }
        CDEBUG_LOG( "render text for image[%s], value[%s]",
                     image_desc.key, image_desc.text);
    }
    if (image_desc.image_target_url_template != NULL) {
        std::unordered_map<uint64_t, std::string>* white_map = nullptr;
        white_map = get_white_map(adv, IMAGE_TARGET_URL_KEY);
        if (render_idea_key_value(adv, idea,
                              image_desc.key, image_desc.image_target_url_template,
                              image_desc.target_url, MAX_FINAL_URL_LEN,
                              Renderer::NO_ESCAPE, white_map, product_map) != 0) {
            adv.set_pastore_invalid(PA_RENDER_IDEA_FAILED_FLT_NUM,
                               "Render failed[key:%s][item:%s][code:%u]", image_desc.key,
                               get_renderer().get_error_item().c_str(),
                               get_renderer().get_error_code());
            CWARNING_LOG("%s", adv.filter_message.c_str());
            return -1;
        }
        CDEBUG_LOG("render target url for image[%s], value[%s]",
                     image_desc.key, image_desc.target_url);
    }
    if (image_desc.image_text_2_template != NULL) {
        if (render_idea_key_value(adv, idea,
                              image_desc.key, image_desc.image_text_2_template,
                              image_desc.text_2, MAX_FINAL_URL_LEN,
                              Renderer::NO_ESCAPE, NULL, product_map) != 0) {
            adv.set_pastore_invalid(PA_RENDER_IDEA_FAILED_FLT_NUM,
                               "Render failed[key:%s][item:%s][code:%u]", image_desc.key,
                               get_renderer().get_error_item().c_str(),
                               get_renderer().get_error_code());
            CWARNING_LOG("%s", adv.filter_message.c_str());
            return -1;
        }
        CDEBUG_LOG("render text2 for image[%s], value[%s]",
                     image_desc.key, image_desc.text_2);
    }
    if (image_desc.na_url_template != NULL) {
        std::unordered_map<uint64_t, std::string>* white_map = nullptr;
        white_map = get_white_map(adv, IMG_DLINK_URL_KEY);
        if (render_idea_key_value(adv, idea,
                              image_desc.key, image_desc.na_url_template,
                              image_desc.na_url, MAX_FINAL_URL_LEN,
                              Renderer::URL_ESCAPE_WITHOUT_START,
                              white_map, product_map) != 0) {
            adv.set_pastore_invalid(PA_RENDER_IDEA_FAILED_FLT_NUM,
                               "Render failed[key:%s][item:%s][code:%u]", image_desc.key,
                               get_renderer().get_error_item().c_str(),
                               get_renderer().get_error_code());
            CWARNING_LOG("%s", adv.filter_message.c_str());
            return -1;
        }
        CDEBUG_LOG("render naurl for image[%s], value[%s]",
                    image_desc.key, image_desc.na_url);
    }
    return 0;
}

int PaAdrestProcessQueryCtx::render_single_image_key_value(
        advt_data_t& adv, PaIdea* idea, PaImageDesc& image_desc, 
        const FinalFieldMap* product_map, const PaMtRequirement* mt_requirement) {
    if (idea == NULL) {
        CFATAL_LOG("idea is NULL");
        return -1;
    }
    if (mt_requirement == NULL) {
        mt_requirement = idea->mt_requirement;
    }
    // 获取image requirement
    auto find = mt_requirement->image_requirement_map().find(image_desc.original_key);
    if (find == mt_requirement->image_requirement_map().end()) {
        find = mt_requirement->image_requirement_map().find(image_desc.base_key);
    }
    if (find == mt_requirement->image_requirement_map().end()) {
        CDEBUG_LOG("can not find image requirement for ori_key:%s, base_key:%s",
                image_desc.original_key, image_desc.base_key);
        return -1;
    }
    image_desc.image_requirement = &find->second;

    // 生成慧图及图片尺寸等模板参数
    const char* algo = PD()->pa_image_render_conf->algo().c_str();
    feed::feedas::dict::ImageAlgoDict image_algo_dict_info;
    if (Dict::seek<PA_IMAGE_ALGO_DICT>(
            adv.user_id, &image_algo_dict_info) == xbuiltin::RESULT_FOUND) {
        algo = image_algo_dict_info.algo_new().c_str();
        CDEBUG_LOG("userid [%lu] use algo [%s].", adv.user_id, algo);
    }
    feed::feedas::dict::ImageUserMtAlgoDict image_user_mt_algo_dict_info;
    if (Dict::seek<PA_IMAGE_USER_MT_ALGO_DICT>(
            adv.user_id, adv.pa_mt_id, &image_user_mt_algo_dict_info) == xbuiltin::RESULT_FOUND) {
        algo = image_user_mt_algo_dict_info.algo_new().c_str();
        CDEBUG_LOG("userid [%lu] mtid [%lu] use algo [%s].", adv.user_id, adv.pa_mt_id, algo);
    }
    
    const int algo_level = PD()->pa_image_render_conf->algo_level();

    generate_img_service_template_map(idea->final_field_map);

    if (image_desc.image_requirement != NULL
        && image_desc.image_requirement->has_width()
        && image_desc.image_requirement->has_height()) {
        uint32_t cut_width = 0;
        uint32_t cut_height = 0;

        bool is_union_flow = false;
        if (_style_ctx.flow_type == pa::dsp::interface::BES) {
            is_union_flow = true;
        }
        if (is_union_flow && _style_ctx.has_valid_image_size(adv.pa_mt_id)) {
            cut_width = _style_ctx.pic_size_width;
            cut_height = _style_ctx.pic_size_height;
            if (auto it = _style_ctx.mt_size_info_map.find(adv.pa_mt_id)) {
                cut_width = it->second.first;
                cut_height = it->second.second;
            }
        } else {
            cut_width = image_desc.image_requirement->width();
            cut_height = image_desc.image_requirement->height();
        }

        snprintf(image_desc.rz_param, SMALL_STR_LEN, "%s_%d_%u_%u",
                 algo, algo_level, cut_width, cut_height);
        idea->final_field_map[PAIMG_RZ_sign()] = image_desc.rz_param;

        STRING_POOL_RETURN(_q_ctx, p_width, SMALL_STR_LEN, "%ld", image_desc.image_requirement->width());
        STRING_POOL_RETURN(_q_ctx, p_height, SMALL_STR_LEN, "%ld", image_desc.image_requirement->height());
        idea->final_field_map.insert(WIDTH_sign(), p_width);
        idea->final_field_map.insert(HEIGHT_sign(), p_height);
    } else {
        CDEBUG_LOG("image_requirement is NUll or width/height missing, %s, %s",
                image_desc.key, image_desc.url_template);
    }

    if (render_idea_key_value(adv, idea,
                              image_desc.key, image_desc.url_template,
                              image_desc.url, MAX_FINAL_URL_LEN,
                              Renderer::URL_ESCAPE_WITHOUT_START, NULL, product_map) != 0) {
        CDEBUG_LOG("render_idea_key_value failed for %s, %s", image_desc.key, image_desc.url_template);
        return -1;
    }

    idea->final_field_map[create_sign64(image_desc.key)] = image_desc.url;
    CDEBUG_LOG("Insert image key:%s, value:%s to final_field_map temporarily",
        image_desc.key, image_desc.url);
    return 0;
}

int PaAdrestProcessQueryCtx::post_process_after_render_idea_key_value(
        advt_data_t& adv, PaIdea* idea) {
    if (NULL == idea) {
        CWARNING_LOG("p_adv is NULL");
        return -1;
    }
    // 1. 对于下载mt,优选用subTitle取代appName
    if (idea->mt_requirement->is_download_mt()) {
        const char** ptr = idea->final_field_map.seek(SUBTITLE_KEY_SIGN);
        if (ptr && *ptr && *ptr[0]) {
            idea->final_field_map.insert(DOWNLOAD_APP_NAME_sign(), *ptr);
            CDEBUG_LOG("replace app_name with sub_title:%s "
                "for idea_id:%llu, unit_id:%llu", ptr, idea->idea_id, adv.unit_id);
        }
    }
    // 2.根据慧图视频生成URL签名得到视频ID
    const char** ptr = idea->final_field_map.seek(IDEA_VIDEO_KEY_SIGN);
    if (ptr && *ptr) {
        // step1:根据一定的规则得到慧图视频ID
        std::string video_id;
        generate_huitu_videoid(*ptr, &video_id);
        // 如果视频ID不空,则说明是动态视频,需要从xbox查询合成的视频结果
        if (!video_id.empty()) {
            // step2:校验慧图视频ID是否在商品物料里
            bool video_usable = false;
            for (uint32_t idx = 0; idx < adv.product_list.size(); ++idx) {
                uint64_t product_id = adv.product_list[idx];
                PaProduct* p_product = get_unit(adv, product_id);
                if (p_product == NULL) {
                    CWARNING_LOG("failed to get product");
                    return -1;
                }
                if (p_product->huitu_videos.find(video_id) != std::string::npos) {
                    CDEBUG_LOG("huitu video usable for pid:%llu", p_product->product_id);
                    video_usable = true;
                    break;
                }
            }
            if (video_usable) {
                // 视频URL:https://ms.bdimg.com/huituvideo/ID.mp4和视频poster:https://ms.bdimg.com/huituvideo/ID.png
                std::string video_prefix;
                video_prefix.append(PD()->pa_image_render_conf->pa_video_url());
                video_prefix.append("/");
                video_prefix.append(video_id);
                STRING_POOL_RETURN(_q_ctx, p_video_url, MAX_STR_BUFF_LEN, "%s.mp4", video_prefix.c_str());
                idea->final_field_map[IDEA_VIDEO_KEY_SIGN] = p_video_url;
                if (adv.pa_idea_info.enable_auto_poster) {
                    for (auto & image_desc : idea->other_image_field_vec) {
                        if (strcmp(VIDEO_POSTER_KEY, image_desc.key) == 0) {
                            snprintf(image_desc.url, MAX_FINAL_URL_LEN, "%s.png", video_prefix.c_str());
                            break;
                        }
                    }
                }
            } else {
                CDEBUG_LOG("huitu dynamic video is not available for idea_id:%llu, unit_id:%llu, filtered",
                        adv.unit_id, idea->idea_id);
                adv.set_pastore_invalid(PA_HUITU_VIDEO_NOT_AVAIL_FLT_NUM);
                PaHuituVideoUpdater::get_instance()->collect(*ptr);
            }
        }
    }
    // 3.动态落地页URL增加参数
    // 目前是通过判断URL的前缀是否为http://padycdn.baidu.com来识别动态落地页
    // 待业务端产品化后会通过业务端下发的标记来识别
    const char* dyurl_prefix = PD()->pa_image_render_conf->dy_landing_url().c_str();
    ptr = idea->final_field_map.seek(TARGET_URL_KEY_SIGN);
    if (ptr && *ptr) {
        if (strncmp(*ptr, dyurl_prefix, strlen(dyurl_prefix)) == 0) {
            std::string params;
            base::string_appendf(&params, "&cmatch=%lu", _style_ctx.cmatch_id);
            base::string_appendf(&params, "&app_version=%s", _style_ctx.app_version.c_str());
            base::string_appendf(&params, "&baidu_id=%s", _style_ctx.baidu_id.c_str());
            base::string_appendf(&params, "&passport_id=%s", _style_ctx.passport_id.c_str());
            base::string_appendf(&params, "&cuid=%s", _style_ctx.cu_id.c_str());
            base::string_appendf(&params, "&os=%lu", _style_ctx.os);
            base::string_appendf(&params, "&device_id=%s", _style_ctx.device_id.c_str());
            STRING_POOL_RETURN(_q_ctx, p_url, MAX_STR_BUFF_LEN, "%s%s", *ptr, params.c_str());
            idea->final_field_map[TARGET_URL_KEY_SIGN] = p_url;
            CDEBUG_LOG("idea_id:%llu, dy_params:%s, final_dy_url:%s",
                    idea->idea_id, params.c_str(), p_url);
        }
    }

    // 4.mt转置物料替换
    // 检索端的mt暗转实验,比如三图转大图,三图转视频
    // 一期先在好看流量上实验,对齐原生的功能
    bsl::ResourcePool* p_resource_pool = (FLAGS_besas_enable_main_sf) ? im::GlobalMempool::instance()->create_ex<bsl::ResourcePool>() : REQ_RP(_q_ctx);
    auto_convert_mt_exp(p_resource_pool, adv, idea);

    return 0;
}

void PaAdrestProcessQueryCtx::generate_huitu_videoid(
        const std::string& video_url, std::string* p_out) {
    // step1:从视频URL中取出tpl参数值,比如TPL_ID,对其中非单词字符替换为'_'
    // step2:对视频URL中的原始参数md5签名
    // step3:拼接得到视频ID
    std::string video_tpl_after_replace;
    auto begin = video_url.find("tpl=");
    if (begin != std::string::npos) {
        auto end = video_url.find("&", begin);
        if (end != std::string::npos) {
            auto count = end - begin - strlen("tpl=");
            if (count > 0) {
                std::string video_tpl = video_url.substr(begin + strlen("tpl="), count);
                CDEBUG_LOG("video_tpl:%s", video_tpl.c_str());
                boost::regex pattern("\\W");
                video_tpl_after_replace = boost::regex_replace(video_tpl, pattern, "_");
            }
        }
    }

    char param_sign[100];
    param_sign[0] = '\0';
    auto find_iter = video_url.find("?");
    if (find_iter != std::string::npos) {
        std::string param = video_url.substr(find_iter + 1);
        MDString(param_sign, const_cast<char*>(param.c_str()));
        CDEBUG_LOG("video param:%s and md5:%s", param.c_str(), param_sign);
    }
    if (!video_tpl_after_replace.empty() &&
        param_sign[0] != '\0') {
        p_out->append(video_tpl_after_replace);
        p_out->append("_");
        p_out->append(param_sign);
        CDEBUG_LOG("final huitu video id:%s", p_out->c_str());
    }
}

int PaAdrestProcessQueryCtx::auto_convert_mt_exp(
        bsl::ResourcePool* pool, advt_data_t& adv, PaIdea* idea) {
    if (pool == NULL || idea == NULL) {
        CFATAL_LOG("p_adv is NULL");
        return -1;
    }

    // step1: 转置准入
    if (!is_mt_trans_supported(adv, idea)) {
        return 0;
    }

    CDEBUG_LOG("target_mt_id: %u, mt_transtype: %u", 
            adv.pa_mt_id, idea->mt_trans_type);

    // step2:准备转置后的mt需要的素材,不同的转置类型需要的
    // 素材可能不同,比如三图转大图,需要合成大图URL,三图转视频需要准备视频URL和封面
    if (g_switches_on(pa_enable_mt_auto_convert_ex)) {
        // 从商品信息中搜集转置所需的素材
        collect_trans_material_from_product(adv, idea);

        // 从广告信息中搜集转置所需的素材
        collect_trans_material_from_idea(adv, idea);

        // 获取慧图相关的渲染属性
        generate_img_service_template_map(idea->trans_material_map);

        // 使用各个渠道搜集到的转置素材, 渲染转置后的内容
        mt_auto_convert_ex_render_material(adv, idea);

    } else if (idea->mt_trans_type > 0) {
        CDEBUG_LOG("adv[%llu] do mt trans material, trans type[%d]", 
                adv.winfo_id, idea->mt_trans_type);
        feed::feedas::dict::MtTransMaterialDict mt_trans_material;
        if (Dict::seek<PA_MT_TRANS_MATERIAL_DICT>(
                idea->mt_trans_type, &mt_trans_material) 
                    == xbuiltin::RESULT_FOUND) {
            CDEBUG_LOG("mt_trans_material[%s]", mt_trans_material.ShortDebugString().c_str());
            //根据流量筛选出图片尺寸
            uint32_t width = 0;
            uint32_t height = 0;
            get_matched_mt_trans_imgsize(mt_trans_material, adv, width, height);
            for (auto field : mt_trans_material.fields()) {
                //选出匹配流量尺寸的图片
                if (field.has_imgsize() &&
                        (field.imgsize().width() != width || field.imgsize().height() != height)) {
                    CDEBUG_LOG("imgsize filter value:%s,width:%d,height:%d", 
                            field.value().c_str(), width, height);
                    continue;
                }
                CDEBUG_LOG("render value:%s, width:%d, height:%d",
                        field.value().c_str(), field.imgsize().width(), field.imgsize().height());

                Renderer::ESCAPE_TYPE escape_type = Renderer::NO_ESCAPE;
                if ((int)field.type() == (int)feed::IMAGE ||
                    (int)field.type() == (int)feed::URL) {
                    escape_type = Renderer::URL_ESCAPE_WITHOUT_START;
                }

                RESOURCE_POOL_CREATE_ARRAY_RETURN(
                        _q_ctx, field_value, char, MAX_FINAL_URL_LEN);
                const char* from = field.value().c_str();
                //渲染慧图域名，词表中的域名将改为通配符，在此进行渲染
                if (get_renderer().render(from, get_to_buf(from), MAX_FINAL_URL_LEN,
                                      FEEDAS_NOT_PRODUCT_TEPL_START_WITH, FEEDAS_NOT_PRODUCT_TEPL_END_WITH,
                                      idea->final_field_map, escape_type) < 0) {
                    adv.set_pastore_invalid(PA_RENDER_IDEA_FAILED_FLT_NUM,
                                          "Render failed[key:%s][item:%s][code:%u]", field.value().c_str(),
                                          get_renderer().get_error_item().c_str(),
                                          get_renderer().get_error_code());
                    CWARNING_LOG("%s", adv.filter_message.c_str());
                    return -1;
                }
                from = get_to_buf(from);
                CDEBUG_LOG("from value:%s for mt trans", from);
                //渲染素材
                if (get_renderer().render(from,
                        field_value, MAX_FINAL_URL_LEN,
                        PRODUCT_TEPL_START_WITH, PRODUCT_TEPL_END_WITH,
                        idea->final_field_map, escape_type) < 0) {
                        adv.set_pastore_invalid(PA_RENDER_IDEA_FAILED_FLT_NUM,
                                       "Render failed[key:%s][item:%s][code:%u]", field.value().c_str(),
                                        get_renderer().get_error_item().c_str(),
                                        get_renderer().get_error_code());
                    CWARNING_LOG("%s", adv.filter_message.c_str());
                    return -1;
                }
                CDEBUG_LOG("field_key: %s, field_value: %s", field.key().c_str(), field_value);
                //替换转置后素材
                uint64_t sign = create_sign64(field.key().c_str());
                for (auto & image_desc : idea->image_field_vec) {
                    if (strcmp(field.key().c_str(), image_desc.key) == 0) {
                        snprintf(image_desc.url, MAX_FINAL_URL_LEN, "%s", field_value);
                    }
                }
                if (g_switches_on(pa_enable_convert_to_video_mt) && 
                        adv.ad_type == pa::dsp::interface::PRODUCT_CREATIVE &&
                        adv.product_list.size() != 0) {
                    if (strcmp(field.key().c_str(), IDEA_VIDEO_KEY) == 0) {
                        std::string video_id;
                        generate_huitu_videoid(field_value, &video_id);
                        generate_huitu_videoUrl(adv, idea, field_value, video_id);
                    } else if (strcmp(field.key().c_str(), DURATION_KEY) == 0) {
                        idea->final_field_map[DURATION_KEY_SIGN] = field_value;
                    }
                }
                CDEBUG_LOG("Insert value:%s for mt trans", field_value);
            }
        }
    }

    return 0;
}

void PaAdrestProcessQueryCtx::get_matched_mt_trans_imgsize(
        const feed::feedas::dict::MtTransMaterialDict& mt_trans_material,
            advt_data_t& adv, uint32_t& width, uint32_t& height){
    uint32_t req_aspect_ratio = 0;
    // 当前最小宽高比
    uint32_t min_deviation = UINT_MAX;

    uint32_t w = 0;
    uint32_t h = 0;
    if (_style_ctx.has_valid_image_size(adv.pa_mt_id)) {
        w = _style_ctx.pic_size_width;
        h = _style_ctx.pic_size_height;
        if (auto it = _style_ctx.mt_size_info_map.find(adv.pa_mt_id)) {
            w = it->second.first;
            h = it->second.second;
        }
        if (h != 0) {
            req_aspect_ratio = w * 1.0 / h * 1000;
        }
    }

    for (auto field : mt_trans_material.fields()) {
        if (!field.has_imgsize() || field.imgsize().width() == 0 
                    || field.imgsize().height() == 0) {
            CDEBUG_LOG("value: %s, do not has valid image size", field.value().c_str());
            continue;
        }
        // 找出宽高比与流量尺寸差别最小的
        uint32_t mt_trans_img_aspect_ratio = 
            field.imgsize().width() * 1.0 / field.imgsize().height() * 1000;
        int abs_deviation = abs(int(mt_trans_img_aspect_ratio) - int(req_aspect_ratio));

        // 当前宽高比不是最小的，则匹配失败
        if (abs_deviation >= min_deviation){
            CDEBUG_LOG("trans mt huitu size adaption filter becase of optimization, "
                    "abs_deviation:%u,min_deviation:%u",
                           abs_deviation, min_deviation);
            continue;
        }
        min_deviation = abs_deviation;

        width = field.imgsize().width();
        height = field.imgsize().height();

        CDEBUG_LOG("match img request[%d,%d],mt_trans_img[%d,%d],ratio[%u,%u],value:%s, min_deviation:%d",
                       w, h,
                       field.imgsize().width(),
                       field.imgsize().height(),
                       req_aspect_ratio,
                       mt_trans_img_aspect_ratio,
                       field.value().c_str(),
                       min_deviation);
    }
}

int PaAdrestProcessQueryCtx::generate_huitu_videoUrl(advt_data_t& adv, PaIdea* idea,
        const std::string& video_url, const std::string& video_id) {
    // step2:校验慧图视频ID是否在商品物料里
    bool video_usable = false;
    for (uint32_t idx = 0; idx < adv.product_list.size(); ++idx) {
        PaProduct* p_product = get_unit(adv, adv.product_list[idx]);
        if (p_product == NULL) {
            CWARNING_LOG("failed to get product with id[%llu]", adv.product_list[idx]);
            return -1;
        }
        if (p_product->huitu_videos.find(video_id) != std::string::npos) {
            CDEBUG_LOG("huitu video usable for pid:%llu", p_product->product_id);
            video_usable = true;
            break;
        }
    }
    if (video_usable) {
        // 视频URL:https://ms.bdimg.com/huituvideo/ID.mp4和视频poster:https://ms.bdimg.com/huituvideo/ID.png
        std::string video_prefix;
        video_prefix.append(PD()->pa_image_render_conf->pa_video_url());
        video_prefix.append("/");
        video_prefix.append(video_id);
        STRING_POOL_RETURN(_q_ctx, p_video_url, MAX_STR_BUFF_LEN, "%s.mp4", video_prefix.c_str());
        idea->final_field_map[IDEA_VIDEO_KEY_SIGN] = p_video_url;
        CDEBUG_LOG("p_video_url is: %s", p_video_url);
        if (idea->mt_trans_type == 
                feed::feedas::dict::PaMtAutoConvertDict::IMAGE_TO_VIDEO) {
            STRING_POOL_RETURN(_q_ctx, p_poster_url, 
                    MAX_STR_BUFF_LEN, "%s.png", video_prefix.c_str());
            idea->final_field_map[VIDEO_POSTER_KEY_SIGN] = p_poster_url;
        }
    } else {
        CDEBUG_LOG("huitu dynamic video is not available for idea_id:%llu, unit_id:%llu, filtered",
                adv.unit_id, idea->idea_id);
        adv.set_pastore_invalid(PA_HUITU_VIDEO_NOT_AVAIL_FLT_NUM);
        PaHuituVideoUpdater::get_instance()->collect(video_url);
    }

    return 0;
}

void PaAdrestProcessQueryCtx::auto_convert_mt(advt_data_t& adv, PaIdea* idea, 
        PaMtTransInfo * p_mt_trans_result) {
    // 判断 MT 转置的准入信息, 尝试获取转置信息 MtTransInfo
    if (idea == NULL || p_mt_trans_result == NULL) {
        CFATAL_LOG("Input param is NULL");
        return;
    }

    uint64_t cmatch_id = _style_ctx.cmatch_id;
    uint64_t user_id = adv.user_id;
    uint64_t ori_pa_mt_id = adv.pa_mt_id;

    // 默认值未转置前的mt_id
    p_mt_trans_result->target_mt_id = ori_pa_mt_id;
    p_mt_trans_result->mt_trans_type = 0;
    p_mt_trans_result->p_mt_requirement = idea->mt_requirement;

    // 命中黑名单,不对mt进行转置
    feed::feedas::dict::MtTransBlackDict black_item;
    if (Dict::seek<PA_MT_TRANS_BLACK_DICT>(
            feed::feedas::dict::MtTransBlackDict::USER_TYPE, 
                user_id, &black_item) == xbuiltin::RESULT_FOUND) {
        CDEBUG_LOG("Hit mt trans black list, user_id:%lu", user_id);
        return;
    }
    if (Dict::seek<PA_MT_TRANS_BLACK_DICT>(
            feed::feedas::dict::MtTransBlackDict::PLAN_TYPE, 
                adv.plan_id, &black_item) == xbuiltin::RESULT_FOUND) {
        CDEBUG_LOG("Hit mt trans black list, plan_id:%lu", adv.plan_id);
        return;
    }
    if (Dict::seek<PA_MT_TRANS_BLACK_DICT>(
            feed::feedas::dict::MtTransBlackDict::UNIT_TYPE, 
                adv.unit_id, &black_item) == xbuiltin::RESULT_FOUND) {
        CDEBUG_LOG("Hit mt trans black list, unit_id:%lu", adv.unit_id);
        return;
    }
    if (Dict::seek<PA_MT_TRANS_BLACK_DICT>(
            feed::feedas::dict::MtTransBlackDict::IDEA_TYPE, 
                idea->idea_id, &black_item) == xbuiltin::RESULT_FOUND) {
        CDEBUG_LOG("Hit mt trans black list, idea_id:%lu", idea->idea_id);
        return;
    }

    if (g_switches_on(pa_enable_mt_auto_convert_ex)) {
        // 升级后的转置流量准入逻辑
        uint64_t final_auto_mt;
        uint32_t final_trans_type;

        if (g_switches_on(pa_enable_mt_trans_ex_access_version)) {
            // 有版本的准入词表
            uint32_t acc_version = PD()->pa_mt_trans_conf->mt_trans_ex_access_version();
            feed::feedas::dict::PaMtAutoConvertVersionDict v_item;;
            if (Dict::seek<PA_MT_AUTO_CONVERT_VERSION>(
                    acc_version, cmatch_id, ori_pa_mt_id, &v_item) != xbuiltin::RESULT_FOUND) {
                CDEBUG_LOG("acc_version: %lu, cmatch_id: %lu, ori_pa_mt_id: %lu has no mt_trans_ex config",
                        acc_version, cmatch_id, ori_pa_mt_id);
                return;
            }
            final_auto_mt = v_item.auto_mt();
            final_trans_type = v_item.trans_type();
            CDEBUG_LOG("acc_version: %lu, cmatch_id: %lu, ori_pa_mt_id: %lu, trans_type: %lu",
                    acc_version, cmatch_id, ori_pa_mt_id, final_trans_type);
        } else {
            // 无版本的准入词表
            feed::feedas::dict::PaMtAutoConvertDict ex_item;
            if (Dict::seek<PA_MT_AUTO_CONVERT>(
                        cmatch_id, ori_pa_mt_id, &ex_item) != xbuiltin::RESULT_FOUND) {
                CDEBUG_LOG("cmatch_id: %lu, ori_pa_mt_id: %lu has no mt_trans_ex config",
                        cmatch_id, ori_pa_mt_id);
                return;
            }
            final_auto_mt = ex_item.auto_mt();
            final_trans_type = ex_item.trans_type();
        }

        // MT mt_requirement 校验
        const PaMtRequirement * p_mt_requirement = get_mt_requirement(final_auto_mt);
        if (p_mt_requirement == NULL) {
            CWARNING_LOG("mt_id[%lu]'s requirement is NULL", final_auto_mt);
            return;
        }

        // 根据不同的转置类型, 做基本的条件准入, 开关控制
        if (final_trans_type >=
                feed::feedas::dict::PaMtAutoConvertDict::MT_1_3_TO_1_1_LARGE &&
            final_trans_type <=
                feed::feedas::dict::PaMtAutoConvertDict::ANDROID_DLD_MT_3_3_TO_3_1_LARGE &&
            final_trans_type != 
                feed::feedas::dict::PaMtAutoConvertDict::IMAGE_TO_VIDEO
            ) {
            // 图片已经使用了慧图的不进行转置 (即业务端直接配置了慧图)
            if (adv.pa_idea_info.final_huitu_index.selected_huitu >= 0) {
                CDEBUG_LOG("adv is originally using huitu, skip mt_trans");
                return;
            }
        } else if (final_trans_type == 
                feed::feedas::dict::PaMtAutoConvertDict::IMAGE_TO_VIDEO) {
            // 对图转视频, 检查商品数量, 广告类型
            if (g_switches_on(pa_enable_mt_auto_convert_ex_image_to_video)) {
                if (adv.ad_type != pa::dsp::interface::PRODUCT_CREATIVE ||
                        adv.product_list.size() == 0) {
                    CDEBUG_LOG(
                            "adv is not PRODUCT_CREATIVE, or has no product, skip mt_trans image_to_video");
                    return;
                }
            } else {
                CDEBUG_LOG("swith off, do not convert image to video");
                return;
            }
        } else if (final_trans_type == 
                feed::feedas::dict::PaMtAutoConvertDict::MT_1_1_LARGE_TO_OPEN_SCREEN) {
            // 对单品大图转开屏, 检查流量必须有尺寸下发
            if (!_style_ctx.has_valid_image_size(final_auto_mt)) {
                CWARNING_LOG("request has no image size, do not need mt convert");
                return;
            }
        }

        // 转置后的pa_mt_id对应的mt_id在流量下发的黑名单里,则干掉
        if (_style_ctx.original_filter_mts.count(
                p_mt_requirement->feedas_mt_id()) > 0) {
            CDEBUG_LOG("mt_id:%lu hit filter mts", p_mt_requirement->feedas_mt_id());
            return;
        }
        p_mt_trans_result->target_mt_id = final_auto_mt;
        p_mt_trans_result->mt_trans_type = final_trans_type;
        p_mt_trans_result->p_mt_requirement = p_mt_requirement;
        CDEBUG_LOG("mt_trans_ex, cmatch[%lu], mt[%lu] -> mt[%lu], trans_type[%u]",
            cmatch_id, ori_pa_mt_id, final_auto_mt, p_mt_trans_result->mt_trans_type);
        
    } else {
        // 命中转置词表,则替换mt_id,并记录转置的类型
        feed::feedas::dict::PaMtAutoConvertDict item;
        feed::feedas::dict::PaMtAutoConvertDictV2 item2;
        uint64_t final_auto_mt;
        uint32_t final_trans_type;
        if ((!g_switches_on(pa_enable_convert_to_video_mt) 
                && Dict::seek<PA_MT_AUTO_CONVERT>(cmatch_id, ori_pa_mt_id, &item)
                    == xbuiltin::RESULT_FOUND) ||
            (g_switches_on(pa_enable_convert_to_video_mt)
                && Dict::seek<PA_MT_AUTO_CONVERT_V2>(cmatch_id, ori_pa_mt_id, &item2)
                    == xbuiltin::RESULT_FOUND)) {
            if (!g_switches_on(pa_enable_convert_to_video_mt)) {
                final_auto_mt = item.auto_mt();
                final_trans_type = item.trans_type();
            } else {
                final_auto_mt = item2.auto_mt();
                final_trans_type = item2.trans_type();
            }
            const PaMtRequirement * p_mt_requirement = get_mt_requirement(final_auto_mt);
            if (p_mt_requirement == NULL) {
                CWARNING_LOG("mt_id[%lu]'s requirement is NULL", final_auto_mt);
                return;
            }

            // 老逻辑仅支持1-5的转置类型
            if (final_trans_type > feed::feedas::dict::PaMtAutoConvertDict::IMAGE_TO_VIDEO) {
                CDEBUG_LOG("do not support final_trans_type: %u", final_trans_type);
                return;
            }

            // 三图转大图的case,对图片已经使用了慧图的不进行转置
            // 目前业务端还不支持三图使用慧图,提前兼容
            if (final_trans_type == feed::feedas::dict::PaMtAutoConvertDict::MT_1_3_TO_1_1_LARGE ||
                final_trans_type == feed::feedas::dict::PaMtAutoConvertDict::MT_3_3_TO_3_1_LARGE) {
                const std::string & huitu_domain =
                    PD()->pa_image_render_conf->service_url();
                for (const auto & image_desc : idea->image_field_vec) {
                    if (strncmp(image_desc.key, IDEA_IMAGE_KEY, strlen(IDEA_IMAGE_KEY)) == 0 &&
                        strncmp(image_desc.url, huitu_domain.c_str(), huitu_domain.size()) == 0) {
                        CWARNING_LOG("Huitu pictures, do not need mt convert");
                        return;
                    }
                }
            }

            //兼容逻辑，开关关闭时不做图文转视频
            if (!g_switches_on(pa_enable_convert_to_video_mt) &&
                    final_trans_type == feed::feedas::dict::PaMtAutoConvertDict::IMAGE_TO_VIDEO) {
                CDEBUG_LOG("DYNC_enable_convert_to_video_mt is close, do not convert to video");
                return;
            }
            if (g_switches_on(pa_enable_convert_to_video_mt) &&
                    final_trans_type == feed::feedas::dict::PaMtAutoConvertDict::IMAGE_TO_VIDEO &&
                    (adv.ad_type != pa::dsp::interface::PRODUCT_CREATIVE ||
                     adv.product_list.size() == 0)) {
                return;
            }

            // 大图转开屏必须有流量尺寸下发才能转置
            if (final_trans_type == feed::feedas::dict::PaMtAutoConvertDict::MT_1_1_LARGE_TO_OPEN_SCREEN &&
                    !_style_ctx.has_valid_image_size(final_auto_mt)) {
                CWARNING_LOG("request has no image size, do not need mt convert");
                return;
            }

            // 转置后的pa_mt_id对应的mt_id在流量下发的黑名单里,则干掉
            if (_style_ctx.original_filter_mts.count(
                    p_mt_requirement->feedas_mt_id()) > 0) {
                CDEBUG_LOG("mt_id:%lu hit filter mts",
                    p_mt_requirement->feedas_mt_id());
                return;
            }
            p_mt_trans_result->target_mt_id = final_auto_mt;
            p_mt_trans_result->mt_trans_type = final_trans_type;
            p_mt_trans_result->p_mt_requirement = p_mt_requirement;
            CDEBUG_LOG("auto mt, cmatch[%lu],mt[%lu] -> mt[%lu], trans_type[%u]",
                cmatch_id, ori_pa_mt_id, final_auto_mt,
                p_mt_trans_result->mt_trans_type);
            return;
        }
    }
}

int PaAdrestProcessQueryCtx::collect_trans_material_from_product(
        advt_data_t& adv, PaIdea* idea) {
    // 从商品处, 搜集转置需要的各种素材
    if (adv.product_list.size() == 0) {
        CDEBUG_LOG("empty rank_product_list");
        return -1;
    }

    CDEBUG_LOG("idea: %lu rank_product_list size: %u", 
            idea->idea_id, adv.product_list.size());
    // 遍历 idea 下挂的各个商品(可能存在多商品的情况), 全部存到素材中
    for (size_t prod_idx = 0; prod_idx < adv.product_list.size(); prod_idx++) {
        PaProduct* p_product = get_unit(adv, adv.product_list[prod_idx]);
        if (p_product == NULL) {
            CWARNING_LOG("failed to get product with id[%llu]", adv.product_list[prod_idx]);
            return -1;
        }
        FinalFieldMap& product_map = p_product->field_map;

        uint32_t added_main_image_num = 0;
        uint32_t added_more_image_num = 0;
        uint32_t added_brand_num = 0;
        uint32_t added_title_num = 0;

        // 添加主图
        if (product_map.seek(PRODUCT_MAIN_IMAGE_KEY_SIGN) != NULL) {
            // 主图, image_1, 表示第一个商品的主图
            if (product_map.seek(PRODUCT_MAIN_IMAGE_KEY_SIGN) != NULL) {
                STRING_POOL_RETURN(_q_ctx, trans_main_image_key, SMALL_STR_LEN, "%s_%d",
                        PRODUCT_MAIN_IMAGE_KEY, prod_idx + 1);
                uint64_t trans_main_key_sign = create_sign64(trans_main_image_key);
                idea->trans_material_map[trans_main_key_sign] = product_map[PRODUCT_MAIN_IMAGE_KEY_SIGN];
                CDEBUG_LOG("insert prod_main_image into trans_material_map, key: %s, value: %s",
                        trans_main_image_key, product_map[PRODUCT_MAIN_IMAGE_KEY_SIGN]);
                added_main_image_num++;
            } else {
                CDEBUG_LOG("prod_idx: %zu do not have main_image", prod_idx);
            }
        }

        // 添加更多图片
        for (size_t img_idx = 0; img_idx < PRODUCT_MORE_IMAGES_MAX_NUM; img_idx++) {

            STRING_POOL_RETURN(_q_ctx, prod_image_key, SMALL_STR_LEN, "%s_%d",
                    PRODUCT_IMAGE_INDEX_BASE_KEY, img_idx + 1);
            STRING_POOL_RETURN(_q_ctx, trans_image_key, SMALL_STR_LEN, "%s_%d_%d",
                    PRODUCT_IMAGE_INDEX_BASE_KEY, prod_idx + 1, img_idx + 1);
            uint64_t prod_key_sign = create_sign64(prod_image_key);
            uint64_t trans_key_sign = create_sign64(trans_image_key);

            // 只添加有效的属性到 trans_material_map 中
            if (product_map.seek(prod_key_sign) != NULL) {
                idea->trans_material_map[trans_key_sign] = product_map[prod_key_sign];
                CDEBUG_LOG("insert prod_more_image into trans_material_map, key: %s, value: %s",
                        trans_image_key, product_map[prod_key_sign]);
                added_more_image_num++;
            } else {
                CDEBUG_LOG("prod_idx: %zu do not have image_index_%zu", prod_idx, img_idx + 1);
            }
        }

        // 添加 brand
        uint64_t brand_key_sign = create_sign64(BRAND_KEY);
        if (product_map.seek(brand_key_sign) != NULL) {
            STRING_POOL_RETURN(_q_ctx, trans_brand_key, SMALL_STR_LEN, "%s_%d", BRAND_KEY, prod_idx + 1);
            uint64_t trans_brand_key_sign = create_sign64(trans_brand_key);
            idea->trans_material_map[trans_brand_key_sign] = product_map[brand_key_sign];
            CDEBUG_LOG("insert brand into trans_material_map, key: %s, value: %s",
                    trans_brand_key, product_map[brand_key_sign]);
            added_brand_num++;
        } else {
            CDEBUG_LOG("prod_idx: %zu do not have brand", prod_idx);
        }
        
        // 添加 title
        uint64_t title_key_sign = create_sign64(TITLE_KEY);
        if (product_map.seek(title_key_sign) != NULL) {
            STRING_POOL_RETURN(_q_ctx, trans_title_key, SMALL_STR_LEN, "%s_%d", TITLE_KEY, prod_idx + 1);
            uint64_t trans_title_key_sign = create_sign64(trans_title_key);
            idea->trans_material_map[trans_title_key_sign] = product_map[title_key_sign];
            CDEBUG_LOG("insert title into trans_material_map, key: %s, value: %s",
                    trans_title_key, product_map[title_key_sign]);
            added_title_num++;
        } else {
            CDEBUG_LOG("prod_idx: %zu do not have title", prod_idx);
        }

        // 添加 INNER_PRODUCT_ID, 添加各个商品的, 后续可以允许选择特定的商品 ID
        STRING_POOL_RETURN(_q_ctx, p_pid, SMALL_STR_LEN, "%lu", p_product->product_id);
        idea->trans_material_map[CONSTANT::inner_product_id_sign(prod_idx + 1)] = p_pid;
        CDEBUG_LOG("insert prod_idx: %zu, inner_product_id: %s into trans_material_map",
                prod_idx, p_pid);

        CDEBUG_LOG("prod_idx: %zu, a_main_image: %u, a_more_image: %u, a_title: %u, a_brand: %u",
                prod_idx, added_main_image_num, added_more_image_num, added_title_num, added_brand_num);
    }
    CDEBUG_LOG("collect trans material from product done, trans_material_map size: %u",
            idea->trans_material_map.size());

    return 0;
}

int PaAdrestProcessQueryCtx::collect_trans_material_from_idea(
        advt_data_t& adv, PaIdea* idea) {
    // 从广告处, 搜集转置需要的各种素材

    // 搜集图片素材
    for (int imgurl_idx = 0; imgurl_idx < ADV_IMGURL_MAX_NUM; imgurl_idx++) {
        STRING_POOL_RETURN(_q_ctx, idea_more_image_key, SMALL_STR_LEN, "%s_%d",
                IDEA_IMAGE_KEY, imgurl_idx + 1);
        uint64_t key_sign = create_sign64(std::string(idea_more_image_key));
        auto* ptr = idea->final_field_map.seek(key_sign);
        if (!ptr) {
            CDEBUG_LOG("can not find material_image: key=%s, sign: %u", 
                    idea_more_image_key, key_sign);
            continue;
        }
        idea->trans_material_map[key_sign] = *ptr;
        CDEBUG_LOG("insert idea_image key:%s, value:%s to trans_material_map", idea_more_image_key, *ptr);
    }
    CDEBUG_LOG("trans_material_map size: %u", idea->trans_material_map.size());
    // TODO, 搜集其他素材
    return 0;
}

int PaAdrestProcessQueryCtx::mt_auto_convert_ex_render_material(
        advt_data_t& adv, PaIdea* idea) {
    // MT 转置, 渲染转置后的素材
    feed::feedas::dict::MtTransMaterialExDict mt_trans_material_ex;
    uint32_t ex_dict_version = PD()->pa_mt_trans_conf->mt_trans_ex_dict_version();
    if (Dict::seek<PA_MT_TRANS_MATERIAL_EX_DICT>(
            ex_dict_version, idea->mt_trans_type, &mt_trans_material_ex) 
                != xbuiltin::RESULT_FOUND) {
        CDEBUG_LOG("ex_dict_version: %u, mt_trans_type : %u not found in mt_trans_material_ex_dict",
                ex_dict_version, idea->mt_trans_type);
        adv.set_pastore_invalid(PA_RENDER_IDEA_FAILED_FLT_NUM,
                "can not find mt_trans_material for trans_type: %u", idea->mt_trans_type);
        return -1;
    }

    // 根据流量筛选出模板的外部尺寸
    uint32_t best_tpl_width = 0;
    uint32_t best_tpl_height = 0;
    get_best_match_tpl_size(adv, mt_trans_material_ex, best_tpl_width, best_tpl_height);

    // 遍历配置的各个慧图模板素材(如果必要, 可以结合模板的参数做选择)
    bool is_mt_trans_ex_succ = false;
    for (auto tpl : mt_trans_material_ex.templates()) {

        // 模板选择逻辑, 判断模板和当前流量, 广告样式是否匹配
        if (!is_trans_template_matched(adv, idea,
                     tpl, best_tpl_width, best_tpl_height)) {
            CDEBUG_LOG("template_id: %u does not match", tpl.tpl_id());
            continue;
        }

        // 图片素材选择逻辑
        // TODO, 加入图片素材尺寸判断逻辑, 根据模板要求的内部素材尺寸选择图片, 看是否能选出足够数量的图片
        if (0 != select_trans_material_images(adv, idea, tpl)) {
            CDEBUG_LOG("select_trans_material_images failed for template_id: %u", tpl.tpl_id());
            continue;
        }

        for (auto field : tpl.fields()) {
            // 提取待渲染字段, 放入from
            const char* from = field.value().c_str();
            // 转义类型
            int escape_type = ((int)field.type() == (int)feed::URL 
                    || (int)field.type() == (int)feed::IMAGE) ?
                Renderer::URL_ESCAPE_WITHOUT_START : Renderer::NO_ESCAPE;

            RESOURCE_POOL_CREATE_ARRAY_RETURN(_q_ctx, to, char, MAX_FINAL_URL_LEN);

            if (0 == render_mt_trans_content(adv, idea, from, to, escape_type)) {
                CDEBUG_LOG("succ render material from: %s to %s", from, to);

                if ((int)field.type() == (int)feed::IMAGE) {
                    // 替换转置后图片素材
                    uint64_t sign = create_sign64(field.key().c_str());
                    for (auto & image_desc : idea->image_field_vec) {
                        if (strncmp(field.key().c_str(), image_desc.key, strlen(image_desc.key)) == 0) {
                            snprintf(image_desc.url, MAX_FINAL_URL_LEN, "%s", to);
                        }
                    }
                } else if ((int)field.type() == (int)feed::URL) {
                    // 替换转置后的视频(URL)素材
                    if (g_switches_on(pa_enable_mt_auto_convert_ex_image_to_video)) {
                        if (strcmp(field.key().c_str(), IDEA_VIDEO_KEY) == 0) {
                            std::string video_id;
                            generate_huitu_videoid(to, &video_id);
                            generate_huitu_videoUrl(adv, idea, to, video_id);
                            CDEBUG_LOG("set huitu_url in final_field_map, video_id: %s", video_id.c_str());
                        }
                    }
                } else if ((int)field.type() == (int)feed::TEXT) {
                    if (g_switches_on(pa_enable_mt_auto_convert_ex_image_to_video)) {
                        if (strcmp(field.key().c_str(), DURATION_KEY) == 0) {
                            idea->final_field_map[DURATION_KEY_SIGN] = to;;
                            CDEBUG_LOG("set video duration in final_field_map, duration: %s", to);
                        }
                    }
                } else {
                    CDEBUG_LOG("invalid field_type: %d", (int)(field.type()));
                    continue;
                }
            }
        }
        is_mt_trans_ex_succ = true;
        break;    // 只需要一个模板替换成功即可
    } // end for template select

    // 若转置失败, 将广告设置为无效
    if (!is_mt_trans_ex_succ) {
        adv.set_pastore_invalid(PA_RENDER_IDEA_FAILED_FLT_NUM,
                "can not render trans_material for trans_type: %u", idea->mt_trans_type);
    }

    return 0;
}

void PaAdrestProcessQueryCtx::log_idea_dync_title_replace_info(
        advt_data_t& adv, PaIdea* idea) {
    if (idea == NULL) {
        return;
    }
    // adv replace_picture_num字段高16位标注动态标题实验
    // 16位：是否有userid
    // 17位：是否全流量单元
    // 18位：是否命中流量
    // 19位：是否命中白名单实验
    // 20位：是否命中cmatch mt配置词典
    // 21位：是否进行动态标题替换
    // 22位：是否不进行优化流下动态标题替换
    // 23位：是否业务端开启动态标题
    // 24 ~ 31位：记录标题版本
    adv.pa_replace_picture_num += (idea->dync_title_has_user_id << 16)
        + (idea->dync_title_is_full_flow_ad << 17)
        + (idea->dync_title_hit_flow << 18)
        + (idea->dync_title_is_white_list_ad << 19)
        + (idea->dync_title_hit_cmatch << 20)
        + (idea->dync_title_do_replace << 21)
        + (idea->dync_title_optimize_no_replace << 22)
        + (idea->dync_title_is_mingtou_ad << 23)
        + (idea->dync_title_replace_dict_version << 24);
}

int PaAdrestProcessQueryCtx::idea_dync_title_replace(advt_data_t& adv, PaIdea* idea) {
    if (!adv.is_valid_pastore) {
        CDEBUG_LOG("idea is invalid, skip");
        return 0;
    }
    int rank_product_size = adv.product_list.size();
    if (rank_product_size == 0) {
        CDEBUG_LOG("idea rank_product_size is zero, skip");
        return 0;
    }

    // 拿第一个商品来进行匹配
    uint64_t product_id = adv.product_list[0];
    pa_product_info_t& product_info = adv.pa_idea_info.product_info[0];
    PaProduct* first_product = get_unit(adv, product_id);
    if (first_product == NULL) {
        CWARNING_LOG("failed to get first product");
        return -1;
    }
    // 利用 <cmatch, mt_id, version> 查看字典确定是否进行标题替换
    uint64_t cmatch_id = _style_ctx.cmatch_id;
    uint64_t pa_mt_id = adv.pa_mt_id;
    uint32_t dict_version = PD()->pa_idea_dync_title_conf->dict_version();

    uint32_t opt_dict_version;
    int flow_dict_res = is_dync_title_hit_full_flow(adv, idea, opt_dict_version);

    //命中全流量词典，包括命中流量或者反流量， 日志记录命中全流量以及标题替换版本
    //命中流量进行动态标题替换
    if (flow_dict_res == DYNC_TITLE_FULL_DICT_HIT_FLOW
            || flow_dict_res == DYNC_TITLE_FULL_DICT_HIT_REVERSE_FLOW) {

        // 标记有用户cookie且命中全流量并记录标题替换版本
        idea->dync_title_has_user_id = 1;
        idea->dync_title_is_full_flow_ad = 1;
        idea->dync_title_replace_dict_version = opt_dict_version;

        // 动态标题替换cmatch mtid配置词典
        CDEBUG_LOG("cmatch[%lu] pa_mt_id[%lu] dict_version[%lu]",
                cmatch_id, pa_mt_id, opt_dict_version);
        feed::feedas::dict::IdeaDyncTitleConfDict idea_dync_title_item;
        if (xbuiltin::RESULT_FOUND !=
                Dict::seek<PA_IDEA_DYNC_TITLE_CONF_DICT>(
                    cmatch_id, pa_mt_id, dict_version, &idea_dync_title_item)) {
            CDEBUG_LOG("cmatch[%lu] pa_mt_id[%lu] version[%lu] not in replace whitelist",
                    cmatch_id, pa_mt_id, dict_version);
            return 0;
        }
        // cmatch mtid 配置该全流量单元版本
        idea->dync_title_hit_cmatch = 1;

        // 命中流量，进行动态标题替换
        if (flow_dict_res == DYNC_TITLE_FULL_DICT_HIT_FLOW) {
            idea->dync_title_hit_flow = 1;
            bsl::ResourcePool* p_resource_pool = (FLAGS_besas_enable_main_sf) ? im::GlobalMempool::instance()->create_ex<bsl::ResourcePool>() : REQ_RP(_q_ctx);
            idea_dync_title_optimizer_select(p_resource_pool, 
                    adv, idea, first_product, opt_dict_version);
        } else {
            CDEBUG_LOG("ad hit reverse flow");
        }

        if (idea->has_dync_title) {
            idea->dync_title_do_replace = 1;
            CDEBUG_LOG("ad optimize title replace:succeed");
        }

        return 0;
    } else if (flow_dict_res == DYNC_TITLE_FULL_DICT_NOT_HIT_DICT) {
        // 没有命中全流量词典
        idea->dync_title_has_user_id = 1;
        CDEBUG_LOG("ad not hit full flow dict");
    } else {
        CDEBUG_LOG("ad has no user id");
    }

    CDEBUG_LOG("cmatch[%lu] pa_mt_id[%lu] product_id[%llu]",
            cmatch_id, pa_mt_id, first_product->product_id);
    feed::feedas::dict::IdeaDyncTitleConfDict idea_dync_title_item;
    if (xbuiltin::RESULT_FOUND !=
            Dict::seek<PA_IDEA_DYNC_TITLE_CONF_DICT>(
                cmatch_id, pa_mt_id, dict_version, &idea_dync_title_item)) {
        CDEBUG_LOG("cmatch[%lu] pa_mt_id[%lu] version[%lu] not in replace whitelist",
                cmatch_id, pa_mt_id, dict_version);
        return 0;
    }

    // 标记cmatch mtid 配置命中爱迪生实验下发动态标题实验版本
    idea->dync_title_hit_cmatch = 1;

    if (!is_dync_title_hit_ad_whitelist(adv)) {
        CDEBUG_LOG("ad no hit whitelist, no need replace title");
        return 0;
    }

    // 标记命中白名单实验并记录实验版本
    idea->dync_title_is_white_list_ad = 1;
    idea->dync_title_replace_dict_version = dict_version;
    // 多级查找字典进行替换
    // 优先级 product_id --> third_category
    // 利用 product id 检索得到title
    const uint64_t PRODUCT_ID_SEARCH_TYPE = 0;
    feed::feedas::dict::IdeaDyncTitleDict idea_dync_title_dict;
    if (xbuiltin::RESULT_FOUND ==
            Dict::seek<PA_IDEA_DYNC_TITLE_DICT>(
                first_product->product_id,
                PRODUCT_ID_SEARCH_TYPE,
                dict_version, &idea_dync_title_dict)) {
        CDEBUG_LOG("product_id[%llu] version[%lu] has dync title",
                first_product->product_id, dict_version);
        idea_dync_title_select(idea_dync_title_dict, idea);

        // 标记白名单实验标题替换成功
        if (idea->has_dync_title) {
            idea->dync_title_do_replace = 1;
        }

        return 0;
    }
    CDEBUG_LOG("product_id[%llu] version[%lu] do not have dyn title",
            first_product->product_id, dict_version);

    // 利用商品的三级类目检索字典
    const uint64_t THIRD_CATEGORY_SEARCH_TYPE = 1;
    if (product_info.third_category_sign > 0) {
        uint64_t third_category_sign = product_info.third_category_sign;
        if (xbuiltin::RESULT_FOUND ==
                Dict::seek<PA_IDEA_DYNC_TITLE_DICT>(
                    third_category_sign,
                    THIRD_CATEGORY_SEARCH_TYPE,
                    dict_version, &idea_dync_title_dict)) {
            CDEBUG_LOG("third_category_sign[%lu] version[%lu] has dync title",
                    third_category_sign, dict_version);
            idea_dync_title_select(idea_dync_title_dict, idea);

            // 标记白名单实验标题替换成功
            if (idea->has_dync_title) {
                idea->dync_title_do_replace = 1;
            }

            return 0;
        }
        CDEBUG_LOG("third_category_sign[%lu] version[%lu] do not have dync title",
                third_category_sign, dict_version);
    }

    return 0;
}

int PaAdrestProcessQueryCtx::idea_dync_title_select(
            const feed::feedas::dict::IdeaDyncTitleDict& search_result, PaIdea* idea) {
    if (search_result.titles_size() == 0) {
        CDEBUG_LOG("no title in search result");
        return 0;
    }
    // random 选择一个
    int random_index = int(base::RandInt(0, search_result.titles_size() - 1));
    if (FLAGS_bda_test) {
        random_index = 0;
    }
    std::string selected_title = search_result.titles(random_index);

    // 设置到idea 中
    idea->idea_field_vec.emplace_back(
            feed::TEXT, NEW_DYNC_TITLE, selected_title.c_str());
    idea->has_dync_title = true;

    CDEBUG_LOG("find idea[%llu] in dict, selected new dync title is[%s]",
            idea->idea_id, selected_title.c_str());

    return 0;
}

bool PaAdrestProcessQueryCtx::is_dync_title_hit_ad_whitelist(advt_data_t& adv) {
    uint64_t dict_version = PD()->pa_idea_dync_title_conf->dict_version();
    CDEBUG_LOG("ad_info user_id[%lu], planid[%lu], unit_id[%llu], ideaid[%llu]",
            adv.user_id, adv.plan_id, adv.unit_id, adv.idea_id);
    // 分别从 user_id, plan_id, unit id, idea id 去查白名单字典
    // 只要其中一个条件命中，就算命中白名单
    // USERID 是否命中白名单
    feed::feedas::dict::IdeaDyncTitleAdWhitelistDict item;
    static const int USER_ID_TYPE = 0;
    if (xbuiltin::RESULT_FOUND ==
            Dict::seek<PA_IDEA_DYNC_TITLE_AD_WHITELIST>(
                USER_ID_TYPE, adv.user_id, dict_version, &item)) {
        CDEBUG_LOG("user_id=[%lu] hit whitelist dict", adv.user_id);
        return true;
    }

    // PLAN ID 是否命中白名单
    static const int PLAN_ID_TYPE = 1;
    if (xbuiltin::RESULT_FOUND ==
            Dict::seek<PA_IDEA_DYNC_TITLE_AD_WHITELIST>(
                PLAN_ID_TYPE, adv.plan_id, dict_version, &item)) {
        CDEBUG_LOG("plan_id=[%lu] hit whitelist dict", adv.plan_id);
        return true;
    }

    // UNIT ID 是否命中白名单
    static const int UNIT_ID_TYPE = 2;
    if (xbuiltin::RESULT_FOUND ==
            Dict::seek<PA_IDEA_DYNC_TITLE_AD_WHITELIST>(
                UNIT_ID_TYPE, adv.unit_id, dict_version, &item)) {
        CDEBUG_LOG("unit_id=[%llu] hit whitelist dict", adv.unit_id);
        return true;
    }
    // IDEA ID 是否命中白名单
    static const int IDEA_ID_TYPE = 3;
    if (xbuiltin::RESULT_FOUND ==
            Dict::seek<PA_IDEA_DYNC_TITLE_AD_WHITELIST>(
                IDEA_ID_TYPE, adv.idea_id, dict_version, &item)) {
        CDEBUG_LOG("idea_id=[%llu] hit whitelist dict", adv.idea_id);
        return true;
    }

    return false;
}

int PaAdrestProcessQueryCtx::is_dync_title_hit_full_flow(
        advt_data_t& adv, PaIdea* idea, uint32_t& dict_version) {
    std::string user_id = "";
    if (get_high_priority_user_id(user_id) < 0) {
        CDEBUG_LOG("ad has no user id, idea title optimizer replace skipped.");
        return DYNC_TITLE_FULL_DICT_NO_USER_ID;
    }

    uint64_t sign_mod = create_sign64(user_id) % DYNC_TITLE_FLOWRATE_MOD;
    CDEBUG_LOG("ad_info user_id[%lu], planid[%lu], unit_id[%llu], ideaid[%llu], signmod[%lu]",
            adv.user_id, adv.plan_id, adv.unit_id, idea->idea_id, sign_mod);
    // USERID 是否配置流量
    static int USER_ID_TYPE = 0;
    // PLAN ID 是否配置流量
    static int PLAN_ID_TYPE = 1;
    // UNIT ID 是否配置流量
    static int UNIT_ID_TYPE = 2;
    // IDEA ID 是否配置流量
    static int IDEA_ID_TYPE = 3;

    std::vector<std::pair<int, uint64_t> > type_value_pairs;
    type_value_pairs.push_back(std::make_pair(USER_ID_TYPE, adv.user_id));
    type_value_pairs.push_back(std::make_pair(PLAN_ID_TYPE, adv.plan_id));
    type_value_pairs.push_back(std::make_pair(UNIT_ID_TYPE, adv.unit_id));
    type_value_pairs.push_back(std::make_pair(IDEA_ID_TYPE, idea->idea_id));
    feed::feedas::dict::IdeaDyncTitleFullFlowDict idea_dync_title_full_flow_item;
    for (auto type_value : type_value_pairs) {
        // 分别从 user_id, plan_id, unit id, idea id 去查流量配置字典
        // 命中取出流量配置值和词典版本
        if (xbuiltin::RESULT_FOUND == Dict::seek<PA_IDEA_DYNC_TITLE_FULL_FLOW>(
                    type_value.first, type_value.second,  &idea_dync_title_full_flow_item)) {
            CDEBUG_LOG("ad hit full flow dict, type:[%lu], value:[%lu], dict_version:[%lu], flow_rate:[%lu]",
                    type_value.first, type_value.second, idea_dync_title_full_flow_item.dict_version(),
                    idea_dync_title_full_flow_item.flow_rate());
            dict_version = (uint32_t)(idea_dync_title_full_flow_item.dict_version());
            if (sign_mod < idea_dync_title_full_flow_item.flow_rate()) {
                return DYNC_TITLE_FULL_DICT_HIT_FLOW;
            } else {
                return DYNC_TITLE_FULL_DICT_HIT_REVERSE_FLOW;
            }
        }
    }
    return DYNC_TITLE_FULL_DICT_NOT_HIT_DICT;
}

int PaAdrestProcessQueryCtx::get_high_priority_user_id(std::string& user_id) {
    if (!_style_ctx.cu_id.empty()) {
        user_id = _style_ctx.cu_id;
    } else if (!_style_ctx.baidu_id.empty()) {
        user_id = _style_ctx.baidu_id;
    } else if (!_style_ctx.passport_id.empty()) {
        user_id = _style_ctx.passport_id;
    } else if (!_style_ctx.device_id.empty()) {
        user_id = _style_ctx.device_id;
    } else {
        CDEBUG_LOG("ad has no cuid, baiduid, passportid or deviceid.");
        return -1;
    }
    return 0;
}

/**
 * 获取商品物料优化流的候选标题集合，以对应的概率值从中选择动态标题，替换创意标题
 * 动态标题候选集进行标题选择时，eg:
 * (title0, 0.1), (title1, 0.3), (title2, 0.6)
 * 随机数prob: 0.35， 选中title1
 * 如果title1为空，则表示不进行动态标题替换，使用创意原标题
 * */
int PaAdrestProcessQueryCtx::idea_dync_title_optimizer_select(
        bsl::ResourcePool* resource_pool,
        advt_data_t& adv, PaIdea* idea, 
        PaProduct* product, const uint32_t& dict_version) {
    CHECK_FATAL_RETURN(idea != NULL);
    CHECK_FATAL_RETURN(product != NULL);
    // 候选替换标题及其选中概率值
    std::vector<std::pair<const char*, double> > title_prob_pairs;
    if (parse_product_DI_title(
            resource_pool, product, dict_version, title_prob_pairs) < 0) {
        return -1;
    }

    uint64_t product_id = product->product_id;
    if (title_prob_pairs.empty()) {
        CDEBUG_LOG("product:[%llu] has no DI titles under dict_version:[%lu]", product_id, dict_version);
        return -1;
    }
    double random_prob = base::RandDouble();
    if (FLAGS_bda_test) {
        random_prob = 0.5;
    }
    for (auto title_prob : title_prob_pairs) {
        if (random_prob < title_prob.second) {
            // 动态标题非空，进行标题替换
            if (title_prob.first[0] != '\0') {
                STRING_POOL_RETURN(_q_ctx, new_dync_title, 
                        MAX_DESC_TITLE_LEN, "%s", title_prob.first);
                idea->idea_field_vec.emplace_back(
                        feed::TEXT, NEW_DYNC_TITLE, new_dync_title);
                idea->has_dync_title = true;
                CDEBUG_LOG("product:[%llu] has target DI title under dict_version:[%u]", product_id, dict_version);
                CDEBUG_LOG("select new dync title:[%s] for idea:[%llu]", new_dync_title, idea->idea_id);
            } else {
                // 动态标题内容为空，不进行动态标题替换，为标题优选做准备
                idea->dync_title_optimize_no_replace = 1;
                CDEBUG_LOG("do not replace idea title with product:[%llu] optimize titles", product_id);
            }
            return 0;
        }else {
            random_prob -= title_prob.second;
        }
    }
    return -1;
}

// 从商品物料中解析优化流标题
int PaAdrestProcessQueryCtx::parse_product_DI_title(
        bsl::ResourcePool* resource_pool,
        PaProduct* product, const uint32_t& dict_version,
        std::vector<std::pair<const char*, double> >& title_prob_pairs) {
    uint64_t product_id = product->product_id;
    FinalFieldMap& product_map = product->field_map;
    // json 对象key值为字符串
    std::string dict_str;
    if (!g_switches_on(enable_pa_adrest_cast_exception_catch)) {
        dict_str = boost::lexical_cast<string>(dict_version);
    } else {
        try {
            dict_str = boost::lexical_cast<string>(dict_version);
        } catch (const boost::bad_lexical_cast &e) {
            CFATAL_LOG("lexical cast dict_version exception: %s", e.what());
            return -1;
        }
    }

    // 优化流动态标题字段前缀:optimizer.DI_title
    static const char* DI_TITLE_KEY = "optimizer.DI_title";
    uint64_t key_sign = create_sign64(DI_TITLE_KEY);

    const char** ptr = product_map.seek(key_sign);
    if (!ptr || !*ptr) {
        CDEBUG_LOG("key:[%s] not found in product:[%llu] field map", DI_TITLE_KEY, product_id);
        return -1;
    }
    const char* di_titles = *ptr;

    // 优化流动态标题json反序列化
    try {
        bsl::var::JsonDeserializer jd(*resource_pool);
        const bsl::var::IVar& title_ivar = jd.deserialize(di_titles);
        if (title_ivar.is_null() || !title_ivar.is_dict()) {
            CDEBUG_LOG("parse product:[%llu] DI title, meta error", product_id);
            return -1;
        }

        // 从动态标题优化流解析属于当前实验版本的动态标题候选集
        if (title_ivar.get(dict_str.c_str()).is_null() 
                || !title_ivar.get(dict_str.c_str()).is_array()) {
            CDEBUG_LOG("parse product:[%llu] DI title, no dict_version:[%lu] ",
                    product_id, dict_version);
            return -1;
        }

        const bsl::var::IVar& title_arr = title_ivar[dict_str.c_str()];

        for (size_t i = 0; i < title_arr.size(); ++i) {
            const bsl::var::IVar& title_dict = title_arr[i];
            if (!title_dict.is_dict() || title_dict.get("title").is_null()
                    || title_dict.get("sp").is_null()) {
                continue;
            }

            // 候选替换标题及其选中概率值
            const char* dync_title = title_dict.get("title").c_str();
            double show_prob = title_dict.get("sp").to_double();
            title_prob_pairs.push_back(std::make_pair(dync_title, show_prob));
        }

    } catch (bsl::Exception& e) {
        CWARNING_LOG("catch exception when parse product:[%llu] DI title, msg:[%s]",
                product_id, e.what());
        return -1;
    } catch (...) {
        CWARNING_LOG("catch exception when parse product:[%llu] DI title", product_id);
        return -1;
    }

    return 0;
}

int PaAdrestProcessQueryCtx::simulate_large_mt_huitu(
        advt_data_t& adv, PaIdea* idea) {
    CHECK_FATAL_RETURN(idea);
    if (adv.product_list.size() == 0) {
        return 0;
    }
    // 优先使用改版后的慧图结构
    // 再兼容原先的慧图结构
    std::string* huitu_extend_field = NULL;
    if (idea->final_huitu_index != NULL &&
            idea->final_huitu_index->selected_huitu >= 0) {
        uint32_t selected_idx = idea->final_huitu_index->selected_huitu;
        huitu_extend_field = 
            &idea->final_huitu_index->huitu_list[selected_idx].extend_fields;
    }
    std::string& extend_field = 
        (!huitu_extend_field || huitu_extend_field->empty()) ?
        adv.pa_bs_info.extend_fields : *huitu_extend_field;
    if (extend_field.size() == 0) {
        CDEBUG_LOG("extend_field size is 0");
        return 0;
    }

    PaProduct* first_product = get_unit(adv, adv.product_list[0]);
    if (first_product == NULL) {
        CWARNING_LOG("failed to get product with id[%llu]", adv.product_list[0]);
        return -1;
    }
    // idea.extend_fields 以"关键词':'"的形式存在
    std::size_t begin_pos = 0;
    std::size_t found_pos = extend_field.find(":",begin_pos);

    while (found_pos != std::string::npos) {
        // 获取需要拓展的关键词
        STRING_POOL_COPY_RETURN_WITH_LEN(_q_ctx, field_key_base, SMALL_STR_LEN,
                            extend_field.c_str() + begin_pos, found_pos-begin_pos);
        const char* field_value_base = NULL;

        for (size_t pidx = 0; pidx < adv.product_list.size(); pidx++) {
            PaProduct* product = get_unit(adv, adv.product_list[pidx]);
            if (product == NULL) {
                CWARNING_LOG("failed to get product with id[%llu]", adv.product_list[pidx]);
                return -1;
            }
            STRING_POOL_RETURN(_q_ctx, field_key_suf, 
                    SMALL_STR_LEN, "%s_%d", field_key_base, pidx + 1);
            RESOURCE_POOL_CREATE_ARRAY_RETURN(
                    _q_ctx, field_value_suf, char, MAX_FINAL_URL_LEN);

            // 在商品字段map中找到相应的字段，并取出其value
            uint64_t key_sign = create_sign64(field_key_base);
            const char** ptr = (product->field_map).seek(key_sign);
            if (!ptr || !*ptr) {
                CDEBUG_LOG("[%s] not found in idea.rank_product_list[j]->field_map.", field_key_base);
                continue;
            }
            field_value_base = *ptr;

            CDEBUG_LOG("field_key_base and field_value_base is [%s] [%s].",
                       field_key_base, field_value_base);

            // 首先判断是否为product相关：若相关，利用render::render实现替换；若不相关，则直接为field_value_base
            if (has_product_template(field_value_base)) {
                // 商品部分模板${}
                if (get_renderer().render(field_value_base,
                                      field_value_suf, MAX_FINAL_URL_LEN,
                                      PRODUCT_TEPL_START_WITH, PRODUCT_TEPL_END_WITH,
                                      product->field_map, Renderer::NO_ESCAPE) < 0) {
                    adv.set_pastore_invalid(PA_RENDER_IDEA_FAILED_FLT_NUM,
                                       "Render failed[key:%s][item:%s][code:%u]", field_key_suf,
                                       get_renderer().get_error_item().c_str(),
                                       get_renderer().get_error_code());
                    CWARNING_LOG("%s", adv.filter_message.c_str());
                    return -1;
                }
            } else {
                field_value_suf = const_cast<char*>(field_value_base);
            }

            CDEBUG_LOG("field_key_suf and field_value_suf is [%s] [%s].",
                       field_key_suf, field_value_suf);

            // 计算签名，插入模板
            uint64_t field_key_sign = create_sign64(field_key_suf);
            first_product->field_map[field_key_sign] = field_value_suf;
        }
        // 更新开始位置
        begin_pos = found_pos + 1;
        found_pos = extend_field.find(":",begin_pos);
    }

    return 0;
}

int PaAdrestProcessQueryCtx::simulate_large_mt(
        advt_data_t& adv, PaIdea* idea) {
    CHECK_FATAL_RETURN(idea);
    if (adv.product_list.size() == 0) {
        return 0;
    }

    CDEBUG_LOG("simulate large mt, adv[%llu]", adv.idea_id);
    // 查询idea维度白名单
    feed::feedas::dict::MultiProdOneImgWhiteDict multi_prod_one_img_info;
    if (xbuiltin::RESULT_FOUND !=
            Dict::seek<PA_MULTI_PROD_ONE_IMG_WHITE>(
                idea->idea_id, &multi_prod_one_img_info)) {
        CDEBUG_LOG("multi prod one img info not found for idea_id[%llu]", idea->idea_id);
        return 0;
    }

    // 判断是否为大图样式
    uint64_t mt_id = adv.pa_mt_id;
    if ((mt_id != MT_1_1_LARGE)
            && (mt_id != MT_1_1_LARGE_IOS_DOWNLOAD)
            && (mt_id != MT_1_1_LARGE_ANDROID_DOWNLOAD)) {  
        return 0;
    }
    
    PaProduct* first_product = get_unit(adv, adv.product_list[0]);
    if (first_product == NULL) {
        CWARNING_LOG("failed to get product with id[%llu]", adv.product_list[0]);
        return -1;
    }

    for (size_t fidx = 0; fidx < multi_prod_one_img_info.user_defined_fields_size(); fidx++) {
        STRING_POOL_COPY_RETURN_WITH_LEN(_q_ctx, field_key_base, SMALL_STR_LEN,
                multi_prod_one_img_info.user_defined_fields(fidx).field_key().c_str(),
                multi_prod_one_img_info.user_defined_fields(fidx).field_key().size());
        STRING_POOL_COPY_RETURN_WITH_LEN(_q_ctx, field_value_base, SMALL_STR_LEN,
                multi_prod_one_img_info.user_defined_fields(fidx).field_value().c_str(),
                multi_prod_one_img_info.user_defined_fields(fidx).field_value().size());
        for (size_t pidx = 0; pidx < adv.product_list.size(); pidx++) {
            PaProduct* product = get_unit(adv, adv.product_list[pidx]);
            if (product == NULL) {
                CWARNING_LOG("failed to get product with id[%llu]", adv.product_list[pidx]);
                return -1;
            }
            STRING_POOL_RETURN(_q_ctx, field_key_suf, 
                    SMALL_STR_LEN, "%s_%d", field_key_base, pidx + 1);
            RESOURCE_POOL_CREATE_ARRAY_RETURN(_q_ctx, 
                    field_value_suf, char, MAX_FINAL_URL_LEN);

            // 首先判断是否为product相关：若相关，利用render::render实现替换；若不相关，则直接为field_value_base
            if (has_product_template(field_value_base)) {
                // 商品部分模板${}
                if (get_renderer().render(field_value_base,
                            field_value_suf, MAX_FINAL_URL_LEN,
                            PRODUCT_TEPL_START_WITH, PRODUCT_TEPL_END_WITH,
                            product->field_map, Renderer::NO_ESCAPE) < 0) {
                    adv.set_pastore_invalid(PA_RENDER_IDEA_FAILED_FLT_NUM,
                                       "Render failed[key:%s][item:%s][code:%u]", field_key_suf,
                                        get_renderer().get_error_item().c_str(),
                                        get_renderer().get_error_code());
                    CWARNING_LOG("%s", adv.filter_message.c_str());
                    return -1;
                }
            } else {
                field_value_suf = field_value_base;
            }

            // 计算签名，插入模板
            uint64_t field_key_sign = create_sign64(field_key_suf);
            first_product->field_map[field_key_sign] = field_value_suf;
            CDEBUG_LOG("insert product[%llu] field map, key[%s], value[%s]",
                    product->product_id, field_key_suf, field_value_suf);
        }
    }

    return 0;
}

bool PaAdrestProcessQueryCtx::has_product_template(const char* str) {
    if (str == nullptr) {
        return false;
    }
    const static int start_len = strlen(PRODUCT_TEPL_START_WITH);
    const char* start = strstr(str, PRODUCT_TEPL_START_WITH);
    if (start == NULL) {
        return false;
    }
    const char* end = strstr(start + start_len, PRODUCT_TEPL_END_WITH);
    if (end == NULL) {
        return false;
    }

    return true;
}

int PaAdrestProcessQueryCtx::generate_adv_base_template_map(
        advt_data_t& adv, PaIdea* idea, FinalFieldMap& adv_info_map) {
    const PaStyleCtx& style_ctx = _style_ctx;
    const int BUF_SIZE = 100;
    char buf[BUF_SIZE + 1];

    //userid, unitid, planid
    STRING_POOL_RETURN(_q_ctx, p_user, SMALL_STR_LEN, "%lu", adv.user_id);
    adv_info_map.insert(USER_ID_sign(), p_user);
    STRING_POOL_RETURN(_q_ctx, p_plan, SMALL_STR_LEN, "%lu", adv.plan_id);
    adv_info_map.insert(PLAN_ID_sign(), p_plan);
    STRING_POOL_RETURN(_q_ctx, p_unit, SMALL_STR_LEN, "%llu", adv.unit_id);
    adv_info_map.insert(UNIT_ID_sign(), p_unit);
    STRING_POOL_RETURN(_q_ctx, p_idea, SMALL_STR_LEN, "%llu", adv.idea_id);
    adv_info_map.insert(IDEA_ID_sign(), p_idea);

    STRING_POOL_RETURN(_q_ctx, p_mt, SMALL_STR_LEN, "%lu", adv.pa_mt_id);
    adv_info_map.insert(MT_ID_sign(), p_mt);

    // huitu_id, huitu_version
    if (idea->final_huitu_index != NULL &&
        idea->final_huitu_index->selected_huitu >= 0) {
        uint64_t huitu_id = idea->final_huitu_index->huitu_id;
        uint64_t huitu_version = idea->final_huitu_index->huitu_version;
        STRING_POOL_RETURN(_q_ctx, p_huitu_id, SMALL_STR_LEN, "%ld", huitu_id);
        STRING_POOL_RETURN(_q_ctx, p_huitu_version, SMALL_STR_LEN, "%ld", huitu_version);
        adv_info_map.insert(HUITU_ID_sign(), p_huitu_id);
        adv_info_map.insert(HUITU_VERSION_sign(), p_huitu_version);
    }

    // p_set_id
    STRING_POOL_RETURN(_q_ctx, p_psid, SMALL_STR_LEN, "%lu", adv.product_set_id);
    adv_info_map.insert(PRODUCT_SET_ID_sign(), p_psid);

    // trigger
    STRING_POOL_RETURN(_q_ctx, p_tc, SMALL_STR_LEN, "%u", adv.trigger_channel);
    adv_info_map.insert(TRIGGER_ID_sign(), p_tc);

    // external flow_type
    STRING_POOL_RETURN(_q_ctx, p_eft, SMALL_STR_LEN, "%u", style_ctx.external_flow_type);
    adv_info_map.insert(EXTERNAL_FLOW_TYPE_sign(), p_eft);

    // adv_flow_type
    if (style_ctx.external_flow_type == ADV_FLOW_TYPE_WISE_USIGN_VALUE) {
        adv_info_map.insert(ADV_FLOW_TYPE_sign(), ADV_FLOW_TYPE_WISE);
    } else if (style_ctx.external_flow_type == ADV_FLOW_TYPE_APP_USIGN_VALUE) {
        adv_info_map.insert(ADV_FLOW_TYPE_sign(), ADV_FLOW_TYPE_APP);
    } else {
        adv_info_map.insert(ADV_FLOW_TYPE_sign(), "");
    }

    // click_id
    // ocpc 添加 cmatch 到 searchid 中
    // 取异或避免透传
    STRING_POOL_RETURN(_q_ctx, p_cid, SMALL_STR_LEN, "%s%03x_%lu",
            style_ctx.search_id.c_str(),
            style_ctx.cmatch_id ^ OCPC_REAL_XOR,
            adv.idea_id);
    adv_info_map.insert(CLICK_ID_sign(), p_cid);
    adv_info_map.insert(CLICK_KEY_sign(), p_cid);

    if (adv.trigger_channel == pa::dsp::interface::KT_TRIGGER) {
        if (adv.pa_bs_info.trigger_feature.has_content()
                && adv.pa_bs_info.trigger_feature.content() != "") {
            adv_info_map.insert(U__BIDWORD_sign(),
                    adv.pa_bs_info.trigger_feature.content().c_str());
        }
    }

    if (generate_deeplink_template_map(adv, idea, adv_info_map) != 0) {
        CWARNING_LOG("fail to generate_deeplink_template_map");
        return -1;
    }

    if (generate_app_download_template_map(adv, idea, adv_info_map) != 0) {
        CWARNING_LOG("fail to generate_download_template_map");
        return -1;
    }

    if (generate_exrt_info_map(adv, idea, adv_info_map) != 0) {
        CWARNING_LOG("fail to generate_exrt_info_map");
        return -1;
    }

    if (adv.ad_type == pa::dsp::interface::PRODUCT_CREATIVE) {
        generate_product_outid_template_map(adv, idea, adv_info_map);
    }

    adv_info_map[PA_HUITU_VIDEO_sign()] =
        PD()->pa_image_render_conf->service_url_huitu_video().c_str();

    //视频产品化url域名sign
    adv_info_map.insert(PA_VIDEO_PREFIX_sign(), 
        PD()->pa_image_render_conf->service_url_huitu_video().c_str());

    return 0;
}

int PaAdrestProcessQueryCtx::generate_product_outid_template_map(
        advt_data_t& adv, PaIdea* idea, FinalFieldMap& adv_info_map) {
    // 给product id 填充默认值，防止渲染失败被过滤
    adv_info_map.insert(PRODUCT_ID_sign(), EMPTY_STR);
    adv_info_map.insert(INNER_PRODUCT_ID_sign(), EMPTY_STR);
    adv_info_map.insert(MORE_PRODUCT_IDS_sign(), EMPTY_STR);

    for (uint32_t idx = 0; idx < 
            idea->mt_requirement->idea_requirement().image_size(); ++idx) {
        adv_info_map.insert(
                    CONSTANT::outer_product_id_sign(idx + 1), EMPTY_STR);
        adv_info_map.insert(
                    CONSTANT::inner_product_id_sign(idx + 1), EMPTY_STR);
    }

    std::string more_product_ids;
    uint64_t rank_product_id = 0;
    for (uint32_t idx = 0; idx < adv.product_list.size(); ++idx) {
        uint64_t product_id = adv.product_list[idx];
        PaProduct* p_product = get_unit(adv, product_id);
        if (p_product == NULL) {
            CWARNING_LOG("product is NULL, product_id[%llu]", product_id);
            continue;
        }

        STRING_POOL_RETURN(_q_ctx, p_pid, SMALL_STR_LEN, "%lu", product_id);
        adv_info_map[CONSTANT::inner_product_id_sign(idx + 1)] = p_pid;

        const char** ptr = p_product->field_map.seek(outerID_sign());
        if (ptr && *ptr) {
            if (idx == 0) {
                adv_info_map[PRODUCT_ID_sign()] = *ptr;
                adv_info_map[INNER_PRODUCT_ID_sign()] = p_pid;
                rank_product_id = product_id;
            }
            adv_info_map[CONSTANT::outer_product_id_sign(idx + 1)] = *ptr;
        }
    }

    for (uint32_t idx = adv.product_list.size();
         idx < (size_t)adv.pa_idea_info.max_product_num; ++idx) {
        adv_info_map.insert(CONSTANT::inner_product_id_sign(idx + 1), "");
    }

    const static uint32_t MAX_PRODUCT_IDS_TPL = 20;
    char buffer[32];
    buffer[0] = '\0';
    uint32_t count = 0;
    for (uint32_t idx = 0; idx < adv.product_list.size(); ++idx) {
        uint64_t product_id = adv.product_list[idx];
        PaProduct* p_product = get_unit(adv, product_id);
        if (p_product == NULL) {
            CWARNING_LOG("product is NULL, product_id[%llu]", product_id);
            continue;
        }
        if (product_id != rank_product_id) {
            count += 1;
            if (count == 1) {
                snprintf(buffer, 32, "%llu", product_id);
            } else {
                snprintf(buffer, 32, ",%llu", product_id);
            }
            more_product_ids.append(buffer);
        }
        if (count == MAX_PRODUCT_IDS_TPL) {
            break;
        }
    }

    if (!more_product_ids.empty()) {
        STRING_POOL_RETURN(_q_ctx, p_pids, MAX_STR_BUFF_LEN, "%s", more_product_ids.c_str());
        adv_info_map[MORE_PRODUCT_IDS_sign()] = p_pids;
        CDEBUG_LOG("add value:%s for MORE_PRODUCT_IDS_sign",
                       more_product_ids.c_str());
    }

    return 0; 
}

int PaAdrestProcessQueryCtx::generate_deeplink_template_map(
        advt_data_t& adv, PaIdea* idea, FinalFieldMap& adv_info_map) {
    const PaStyleCtx& style_ctx = _style_ctx;
    
    adv_info_map.insert(BACKAPP_sign(), "");

    adv_info_map.insert(BACKAPP_sign(), "backup");
    
    if (style_ctx.os == pa::dsp::interface::IOS
            || style_ctx.os == pa::dsp::interface::ANDROID) {
        feed::feedas::dict::DeeplinkPkgDict deeplink_pkg;
        feed::feedas::dict::DeeplinkPkgDictV2 deeplink_pkg_v2;
        const char* app_pkg_name = style_ctx.app_pkg_name.c_str();
        if (style_ctx.os == pa::dsp::interface::IOS
                && style_ctx.app_pkg_name.empty()) {
            // 20171023观察京东广告部有1.7%的MT渲染失败，日志查看由package_name
            // 问题导致，其中主要为ios下包名为空，此处对空改为default。
            app_pkg_name = IOS_DEFAULT_PACKAGE_NAME;
        }

        if (Dict::seek<PA_DEEPLINK_PKG_DICT_V2>(
                style_ctx.cmatch_id,
                int(style_ctx.os),
                app_pkg_name,
                &deeplink_pkg_v2) == xbuiltin::RESULT_FOUND) {
            CDEBUG_LOG("deeplink template v2: [%s]",
                    deeplink_pkg.user_package_str().c_str());
            STRING_POOL_COPY_RETURN_WITH_LEN(_q_ctx, p_ba, SMALL_STR_LEN,
                    deeplink_pkg.user_package_str().c_str(),
                    deeplink_pkg.user_package_str().size());
            adv_info_map.insert(BACKAPP_sign(), p_ba);
        }
        return 0;
    }

    return 0;
}

int PaAdrestProcessQueryCtx::generate_app_download_template_map(
        advt_data_t& adv, PaIdea* idea, FinalFieldMap& adv_info_map) {
    if (!idea->mt_requirement->is_download_mt()) {
        return 0;
    }

    adv_info_map.insert(DOWNLOAD_URL_TYPE_sign(), 
                        idea->download_url_type.c_str());
    adv_info_map.insert(DOWNLOAD_APP_ID_sign(),
                        idea->download_app_id.c_str());
    adv_info_map.insert(DOWNLOAD_DOC_ID_sign(),
                        idea->download_doc_id.c_str());
    adv_info_map.insert(DOWNLOAD_APP_VERSION_sign(),
                        idea->download_app_version.c_str());

    // 设置app信息默认值, 避免渲染失败被过滤
    adv_info_map.insert(DOWNLOAD_DEVELOPER_NAME_sign(), EMPTY_STR);
    adv_info_map.insert(DOWNLOAD_HAS_PERMISSION_sign(), VALUE_ZERO_STR);
    adv_info_map.insert(DOWNLOAD_PRIVACY_URL_sign(), EMPTY_STR);
    adv_info_map.insert(DOWNLOAD_APP_SCORE_sign(), VALUE_ZERO_STR);
    adv_info_map.insert(DOWNLOAD_PERMISSION_HEX_sign(), EMPTY_STR);

    if (g_switches_on(pa_enable_app_download_rectify)) {
        adv_info_map.insert(
                DOWNLOAD_DEVELOPER_NAME_sign(), idea->download_developer_name.c_str());
        STRING_POOL_RETURN(_q_ctx, p_has_permission, SMALL_STR_LEN, "%u", idea->download_has_permission);
        adv_info_map.insert(DOWNLOAD_HAS_PERMISSION_sign(), p_has_permission);
        adv_info_map.insert(
                DOWNLOAD_PRIVACY_URL_sign(), idea->download_privacy_url.c_str());
        STRING_POOL_RETURN(_q_ctx, p_app_score, SMALL_STR_LEN, "%f", idea->download_app_score);
        adv_info_map.insert(DOWNLOAD_APP_SCORE_sign(), p_app_score);
    }

    adv_info_map.insert(DOWNLOAD_IOS_APP_URL_sign(), // android贴吧也有app_url
                        idea->download_ios_app_url.c_str());

    if (g_switches_on(bes_trans_permission_hex)) {
        adv_info_map.insert(DOWNLOAD_PERMISSION_HEX_sign(), idea->download_permission_hex.c_str());
        CDEBUG_LOG("add download_permission_hex[%s] to final field map.", idea->download_permission_hex.c_str());
    }

    if (g_switches_on(pa_download_render_fix)) {
        adv_info_map.insert(DOWNLOAD_APP_NAME_sign(), idea->download_app_name.c_str());
        adv_info_map.insert(DOWNLOAD_APK_NAME_sign(), idea->download_apk_name.c_str());
    } else {  
        if (idea->download_app_name.length() > 0) {
            adv_info_map.insert(DOWNLOAD_APP_NAME_sign(),
                idea->download_app_name.c_str());
        }
        if (idea->download_apk_name.length() > 0) {
            adv_info_map.insert(DOWNLOAD_APK_NAME_sign(),
                idea->download_apk_name.c_str());
        }
    }

    if (adv.pa_idea_info.zhitou_url.length() > 0) {
        adv_info_map.insert(zhitou_url_sign(), adv.pa_idea_info.zhitou_url.c_str());
        CDEBUG_LOG("parse zhitou_url[%s].", adv.pa_idea_info.zhitou_url.c_str());
    } else {
        adv_info_map.insert(zhitou_url_sign(), EMPTY_STR);
    }
    
    return 0;
}

int PaAdrestProcessQueryCtx::generate_exrt_info_map(
        advt_data_t& adv, PaIdea* idea, FinalFieldMap& adv_info_map) {
    const PaStyleCtx& style_ctx = _style_ctx;
    // cust session id
    uint64_t sessid = 0;
    std::string new_sessid;
    bool is_new_session = false;
    if (style_ctx.get_exrt_sessid(idea->idea_id, &sessid, &new_sessid, &is_new_session)) {
        if (is_new_session) {
            STRING_POOL_RETURN(_q_ctx, p_sessid, SMALL_STR_LEN, "%s", new_sessid.c_str());
            adv_info_map.insert(SESSION_ID_sign(), p_sessid);
        } else {
            STRING_POOL_RETURN(_q_ctx, p_sessid, SMALL_STR_LEN, "%llu", sessid);
            adv_info_map.insert(SESSION_ID_sign(), p_sessid);
        }
    }
    if (g_switches_on(enable_exrt_ext_wildcard)) {
        adv_info_map.insert(IMP_EXT_sign(), EMPTY_STR);
        adv_info_map.insert(CLK_EXT_sign(), EMPTY_STR);
        adv_info_map.insert(DP_EXT_sign(), EMPTY_STR);
        auto info_iter = style_ctx.ideaid_to_exrt_info_map.find(idea->idea_id);
        if (info_iter != style_ctx.ideaid_to_exrt_info_map.end()) {
            auto& info_array = info_iter->second;
            if (info_array.imp_ext) {
                adv_info_map[IMP_EXT_sign()] = info_array.imp_ext;
            }
            if (info_array.clk_ext) {
                adv_info_map[CLK_EXT_sign()] = info_array.clk_ext;
            }
            if (info_array.dp_ext) {
                adv_info_map[DP_EXT_sign()] = info_array.dp_ext;
            }
        }
    }

    return 0;
}

int PaAdrestProcessQueryCtx::pre_process_before_render_idea_key_value(
        advt_data_t& adv, PaIdea* idea) {
    if (NULL == idea) {
        CWARNING_LOG("ctx or idea is NULL");
        return -1;
    }

    if (g_switches_on(pa_enable_convert_to_video_mt)) {
        if (adv.ad_type == pa::dsp::interface::PRODUCT_CREATIVE &&
                adv.product_list.size() != 0) {
            pre_process_for_convert_video(adv, idea);
        }
    }

    // 设置idea.idea_field_vec的逻辑都可以放到这里统一管理
    // 1.根据idea_id查询慧图视频URL,如果命中则进行替换
    if (idea->mt_requirement->is_video_mt()) {
        feed::feedas::dict::PaIdeaHuituVideoDict huitu_videos;
        if (Dict::seek<PA_IDEA_HUITU_VIDEO_DICT>(
                    idea->idea_id, &huitu_videos) == xbuiltin::RESULT_FOUND) {
            if (huitu_videos.video_urls_size() > 0) {
                STRING_POOL_RETURN(_q_ctx, p_value, MAX_STR_BUFF_LEN, "%s", huitu_videos.video_urls(0).c_str());
                idea->idea_field_vec.emplace_back(
                        feed::URL, IDEA_VIDEO_KEY, p_value);
                adv.pa_idea_info.enable_auto_poster = (bool)huitu_videos.auto_poster();
                CDEBUG_LOG("unit_id:%llu, idea_id:%llu add huitu video:%s, auto_poster:%u",
                        adv.unit_id, idea->idea_id, p_value, adv.pa_idea_info.enable_auto_poster);
            }
        }
        uint32_t base_video_dict_version = 0;
        uint32_t exp_video_dict_version = 0;
        // 全流量版本
        base_video_dict_version = PD()->pa_huishi_video_conf->base_video_dict_version();
        if (g_switches_on(pa_enable_idea_huishi_video_dict)) {
            // 实验版本
            exp_video_dict_version = PD()->pa_huishi_video_conf->huishi_video_dict_version();
        }
        
        feed::feedas::dict::PaIdeaHuishiVideoDict huishi_videos;
        if (Dict::seek<PA_IDEA_HUISHI_VIDEO_DICT>(adv.idea_id,
                    &huishi_videos) == xbuiltin::RESULT_FOUND) {
            for (auto video_url_with_version : huishi_videos.video_url_with_versions()) {
                uint32_t dict_version = video_url_with_version.dict_version();
                if (dict_version == 0 || 
                        (dict_version != base_video_dict_version 
                         && dict_version != exp_video_dict_version)) {
                    continue;
                }
                if (video_url_with_version.video_urls_size() > 0) {
                    STRING_POOL_RETURN(_q_ctx, p_value, MAX_STR_BUFF_LEN, 
                            "%s", video_url_with_version.video_urls(0).c_str());
                    idea->idea_field_vec.emplace_back(
                            feed::URL, IDEA_VIDEO_KEY, p_value);
                    adv.pa_idea_info.enable_auto_poster = (bool)video_url_with_version.auto_poster();
                    CDEBUG_LOG("unit_id:%llu, idea_id:%llu add dict_version:%d, huitu video:%s, auto_poster:%u",
                            adv.unit_id, idea->idea_id, dict_version, p_value, adv.pa_idea_info.enable_auto_poster);
                }
            }
        }
    }
    // 2.用尺寸适配后的图片替换原图片,目前只针对联盟流量生效
    if (adv.pa_idea_info.alter_image.img_url_size() > 0) {
        for (uint32_t idx = 0; idx < adv.pa_idea_info.alter_image.img_url_size(); ++idx) {
            const char* image_url = adv.pa_idea_info.alter_image.img_url(idx).c_str();
            STRING_POOL_RETURN(_q_ctx, p_key, SMALL_STR_LEN, "%s_%d", IDEA_IMAGE_KEY, idx + 1);
            idea->idea_field_vec.emplace_back(
                    feed::IMAGE, p_key, image_url);
            CDEBUG_LOG("unit_id:%llu, idea_id:%llu add size adapted image:%s with key:%s",
                adv.unit_id, idea->idea_id, image_url, p_key);
        }
    }

    // 3.创意素材替换实验,比如对落地页地址进行替换
    feed::feedas::dict::CustomizedIdeaMaterialDict idea_material;
    if (Dict::seek<PA_CUSTOMIZED_IDEA_MATERIAL>(
                idea->idea_id, &idea_material) == xbuiltin::RESULT_FOUND) {
        uint32_t required_version = PD()->pa_image_render_conf->creative_exp_version();
        uint32_t max_version = idea_material.version_fields_size();
        if (required_version <= 0 || required_version > max_version) {
            CDEBUG_LOG("Skip dynamic idea exp");
        } else {
            uint32_t used_version = required_version - 1;
            for (auto field : idea_material.version_fields(used_version).fields()) {
                STRING_POOL_RETURN(_q_ctx, p_key, SMALL_STR_LEN, "%s", field.key().c_str());
                STRING_POOL_RETURN(_q_ctx, p_value, MAX_STR_BUFF_LEN, "%s", field.value().c_str());
                idea->idea_field_vec.emplace_back(
                        (feed::IdeaFieldType) field.type(), p_key, p_value);
                CDEBUG_LOG("unit_id:%llu, idea_id:%llu add idea_material type:%u, key:%s, value:%s",
                        adv.unit_id, idea->idea_id, field.type(), p_key , p_value);
            }
        }
    }

    // 4. 根据商品返回是否有抠图字段进行慧图模板替换
    idea_huitu_ic_tpl_replace(adv, idea);

    return 0;
}

int PaAdrestProcessQueryCtx::pre_process_before_render_element_key_value(
        advt_data_t& adv, PaIdea* idea) {
    // 填充渲染element所需信息
    for (auto& element: idea->program_element_item_list) {
        // 普通程序化创意content从bs下发的元素中获取
        // 慧图叠加程序化创意content从huitu结构中获取
        if (element.huitu == nullptr) {
            // 图片(包括视频主图)放入image_field_vec,其他字段放入other_field_vec
            add_element_title_content_before_render(element);
            add_element_image_content_before_render(element);
            add_element_video_content_before_render(element);
        } else {
            int64_t selected_huitu_idx = element.huitu->selected_huitu;
            if (selected_huitu_idx >= element.huitu->huitu_list.size()) {
                CFATAL_LOG("invalid selected huitu index, index[%ld], list size[%d]",
                        selected_huitu_idx, element.huitu->huitu_list.size());
                return -1;
            }
            pa_huitu_t& selected_huitu = element.huitu->huitu_list[selected_huitu_idx];
            for (uint32_t idx = 0; idx < selected_huitu.img_url_vec.size(); ++idx) {
                add_element_image_desc(element, 
                        selected_huitu.img_url_vec[idx].value.c_str(), idx);
                CDEBUG_LOG("add program idea huitu, huitu_id:%lu, content:%s, element_id:%lu",
                               element.huitu->huitu_id,
                               selected_huitu.img_url_vec[idx].value,
                               element.element_id);
            }
        }
    }

    return 0;
}

void PaAdrestProcessQueryCtx::add_element_title_content_before_render(
        PaProgramElementItem& element) {
    if (!element.is_title_element()) {
        return;
    }

    for (uint32_t idx = 0; idx < element.bs_element->content_size(); ++idx) {
        element.other_field_vec.emplace_back(feed::TEXT, 
                TITLE_KEY, element.bs_element->content(idx).c_str());
        CDEBUG_LOG("add title element, element_id:%lu, content:%s",
                element.bs_element->element_id(), element.bs_element->content(idx).c_str());
    }
}

void PaAdrestProcessQueryCtx::add_element_image_content_before_render(
        PaProgramElementItem& element) {
    if (!element.is_image_element()) {
        return;
    }

    for (uint32_t idx = 0; idx < element.bs_element->content_size(); ++idx) {
        add_element_image_desc(element, 
                element.bs_element->content(idx).c_str(), idx);
    }
}

void PaAdrestProcessQueryCtx::add_element_video_content_before_render(
        PaProgramElementItem& element) {
    if (!element.is_video_element()) {
        return;
    }

    // 视频content结构：[0]:viderUrl, [1]:videoid, [2]:pictureUrl, [3]:videoDuration
    // [2]放入imageDesc, 其他放入content
    element.other_field_vec.emplace_back(feed::URL, 
            IDEA_VIDEO_KEY, element.bs_element->content(0).c_str());
    element.other_field_vec.emplace_back(feed::TEXT, 
            VIDEO_ID_KEY, element.bs_element->content(1).c_str());
    add_element_image_desc(element, element.bs_element->content(2).c_str());
    element.other_field_vec.emplace_back(feed::TEXT, 
            DURATION_KEY, element.bs_element->content(3).c_str());
    CDEBUG_LOG("add video element, element_id:%lu, url:%s, videoid:%s, picUrl:%s, duration:%s",
                       element.bs_element->element_id(), element.bs_element->content(0).c_str(),
                       element.bs_element->content(1).c_str(), element.bs_element->content(2).c_str(),
                       element.bs_element->content(3).c_str());
}

int PaAdrestProcessQueryCtx::add_element_image_desc(
        PaProgramElementItem& element, const char* content, uint32_t idx) {
    if (content == nullptr) {
        return -1;
    }

    PaImageDesc image_desc;
    image_desc.url_template = content;
    // 这里之所以要设置这几个key是为了
    // 1.在render_single_image_key_value中可以通过key获取到相应的图片参数
    // 2.渲染完成后进行排序的依据
    STRING_PRINT_RETURN(image_desc.base_key, 
            SMALL_STR_LEN, "%s", IDEA_IMAGE_KEY);
    STRING_PRINT_RETURN(image_desc.key, 
            SMALL_STR_LEN, "%s_%d", IDEA_IMAGE_KEY, idx + 1);
    STRING_PRINT_RETURN(image_desc.original_key, 
            SMALL_STR_LEN, "%s_%d", IDEA_IMAGE_KEY, idx + 1);
    CDEBUG_LOG("prog idea add image desc, base_key:%s, original_key:%s, content:%s",
                   image_desc.base_key, image_desc.original_key, image_desc.url_template);
    element.image_field_vec.emplace_back(image_desc);

    return 0;
}

int PaAdrestProcessQueryCtx::render_program_idea_element(
        advt_data_t& adv, PaIdea* idea) {
    uint32_t image_failed_cnt = 0;
    uint32_t other_failed_cnt = 0;
    auto& elements = idea->program_element_item_list;
    for (auto& element : elements) {
        element.is_valid = false;
        // 分别渲染元素中的图片和非图片字段
        image_failed_cnt += render_image_element(adv, idea, element);
        other_failed_cnt += render_other_element(adv, idea, element);
    }
    if (image_failed_cnt > 0 || other_failed_cnt > 0) {
        CWARNING_LOG("%d image elements render failed, "
                "%d other elements render failed, idea id: %llu", 
                image_failed_cnt, other_failed_cnt, idea->idea_id);
    }
    // 过滤不能组成创意的元素组合,同时有title和非title元素才能组合成创意
    if (!idea->can_element_combine_idea()) {
        adv.set_pastore_invalid(PA_RENDER_IDEA_FAILED_FLT_NUM,
                           "Render element failed[item:%s][code:%u]",
                           get_renderer().get_error_item().c_str(),
                           get_renderer().get_error_code());
        CWARNING_LOG("%s", adv.filter_message.c_str());
        return -1;
    }

    return 0;
}

int PaAdrestProcessQueryCtx::render_image_element(
        advt_data_t& adv, PaIdea* idea, PaProgramElementItem& element) {
    if (element.is_title_element()) {
        return 0;
    }
    // 生成慧图字段供渲染
    // 这里需要每次渲染都重置HUITU_ID和HUITU_VERSION，原因是每个元素的慧图字段都是不一样的
    generate_huitu_field_for_element_render(element.huitu, idea->final_field_map);
    // 图片渲染
    FinalFieldMap* product_map = nullptr;
    if (!adv.product_list.empty()) {
        PaProduct* product = get_unit(adv, adv.product_list[0]);
        if (product == nullptr) {
            CFATAL_LOG("failed to get first product id[%llu]", adv.product_list[0]);
            return -1;
        }
        product_map = &product->field_map;
    }
    for (auto & image_desc : element.image_field_vec) {
        CDEBUG_LOG("prog idea render image, value:%s", image_desc.url_template);
        auto result = render_single_image_key_value(adv, idea, image_desc,
                                                product_map, element.mt_requirement);
        if (result != 0) {
            element.is_valid = false;
            CWARNING_LOG("element render failed, element_id:%lu, idea_id:%lu",
                             element.element_id, idea->idea_id);
            return 1;
        }
        CDEBUG_LOG("prog idea render image success, value:%s", image_desc.url);
        element.is_valid = true;
    }

    return 0;
}

int PaAdrestProcessQueryCtx::render_other_element(
        advt_data_t& adv, PaIdea* idea, PaProgramElementItem& element) {
    // title/video url渲染
    for (auto& field : element.other_field_vec) {
        int replace_escape_type = field.type == feed::URL ?
             Renderer::URL_ESCAPE_WITHOUT_START : Renderer::NO_ESCAPE;
        CDEBUG_LOG("prog render other, value:%s", field.value);
        RESOURCE_POOL_CREATE_ARRAY_RETURN(_q_ctx, dest, char, MAX_FINAL_URL_LEN);
        if (dest == nullptr) {
            continue;
        }

        FinalFieldMap* product_map = nullptr;
        if (!adv.product_list.empty()) {
            PaProduct* product = get_unit(adv, adv.product_list[0]);
            if (product == nullptr) {
                CFATAL_LOG("failed to get first product id[%llu]", adv.product_list[0]);
                return -1;
            }
            product_map = &product->field_map;
        }

        int result = 0;
        if (element.is_title_element()) {
            std::unordered_map<uint64_t, std::string>* 
                    feed_title_url_white_template_map = nullptr;
            feed_title_url_white_template_map = &_feed_title_url_white_template_map;
            result = render_idea_key_value(adv, idea, 
                            field.key.c_str(), field.value.c_str(),
                            dest, MAX_FINAL_URL_LEN,
                            replace_escape_type, 
                            feed_title_url_white_template_map,
                            product_map);
        } else {
            result = render_idea_key_value(adv, idea, 
                            field.key.c_str(), field.value.c_str(),
                            dest, MAX_FINAL_URL_LEN,
                            replace_escape_type, NULL,
                            product_map);
        }
        if (result != 0) {
            element.is_valid = false;
            CDEBUG_LOG("element render failed, element_id:%lu, idea_id:%lu",
                             element.element_id, idea->idea_id);
            return 1;
        }
        CDEBUG_LOG("prog render other success, value:%s", dest);

        // text/video的渲染在此结束了，所以在此放入最终结果集，图片还需要在render
        // image中进行封装后再放入
        auto sign = create_sign64(field.key);
        element.content_after_render_map[sign] = dest;
        element.is_valid = true;
    }

    return 0;
}

int PaAdrestProcessQueryCtx::generate_huitu_field_for_element_render(
        const pa_huitu_index_t *const p_huitu, FinalFieldMap& adv_info_map) {
    if (p_huitu == nullptr) {
        return 0;
    }

    const uint64_t& huitu_id = p_huitu->huitu_id;
    const uint64_t& huitu_version = p_huitu->huitu_version;
    STRING_POOL_RETURN(_q_ctx, p_huitu_id, SMALL_STR_LEN, "%ld", huitu_id);
    STRING_POOL_RETURN(_q_ctx, p_huitu_version, SMALL_STR_LEN, "%ld", huitu_version);
    adv_info_map[HUITU_ID_sign()] =  p_huitu_id;
    adv_info_map[HUITU_VERSION_sign()] = p_huitu_version;

    return 0;
}

int PaAdrestProcessQueryCtx::auto_convert_mt_for_campain_creative(
        bsl::ResourcePool* resource_pool, advt_data_t& adv, PaIdea* idea) {
    CHECK_FATAL_RETURN(resource_pool);
    CHECK_FATAL_RETURN(idea);
    
    if (adv.ad_type != pa::dsp::interface::CAMPAIGN_CREATIVE
            && adv.ad_type != pa::dsp::interface::ECOMMENCE_STORE_CAMPAIGN) {
        CDEBUG_LOG("not CAMPAIGN_CREATIVE, ad_type[%llu]", adv.ad_type);
        return 0;
    }

    // step1: 转置准入
    if (!is_mt_trans_supported(adv, idea)) {
        return 0;
    }

    CDEBUG_LOG("target_mt_id: %u, mt_transtype: %u", adv.pa_mt_id, idea->mt_trans_type);

    if (idea->mt_trans_type <= 0) {
        CDEBUG_LOG("invalid trans_type:%d", idea->mt_trans_type);
        return -1;
    }

    try {
        // 反序列化mt_content，替换需要转置的字段
        CDEBUG_LOG("mt_content before trans: %s", adv.mt_json);
        bsl::var::JsonDeserializer jd(*resource_pool);
        bsl::var::IVar& content_ivar = jd.deserialize(adv.mt_json);

        auto& pictures_ivar = content_ivar[PICTURES_KEY];
        if (pictures_ivar.is_null()) {
            CWARNING_LOG("pictures key not found in json");
            return -1;
        }

        bsl::var::JsonSerializer js;

        if (g_switches_on(pa_enable_mt_auto_convert_ex)) {
            // 标记是否转置成功, 若失败, 则将 adv 设置为无效
            bool is_mt_trans_ex_succ = false;

            // 升级后的逻辑
            feed::feedas::dict::MtTransMaterialExDict mt_trans_material_ex;
            uint32_t ex_dict_version = PD()->pa_mt_trans_conf->mt_trans_ex_dict_version();
            if (Dict::seek<PA_MT_TRANS_MATERIAL_EX_DICT>(
                        ex_dict_version, idea->mt_trans_type, 
                            &mt_trans_material_ex) != xbuiltin::RESULT_FOUND) {
                CDEBUG_LOG("ex_dict_version: %u, mt_trans_type : %u not found in mt_trans_material_ex_dict",
                        ex_dict_version, idea->mt_trans_type);
                adv.set_pastore_invalid(PA_RENDER_IDEA_FAILED_FLT_NUM,
                        "can not find mt_trans_material for trans_type: %u", idea->mt_trans_type);
                return -1;
            }
            // 搜集来自客户自提的图片素材, 即pictures 下面的图片(可能有多个), 加入到 trans_material_map
            for (auto i = 0; i < pictures_ivar.size(); i++) {
                idea->trans_material_map[CONSTANT::idea_image_sign(i + 1)] = 
                    pictures_ivar[i][IMAGE_KEY].c_str();
            }
            // 获取慧图相关的渲染属性
            generate_img_service_template_map(idea->trans_material_map);

            // 根据流量获取最佳模板尺寸
            uint32_t best_tpl_width = 0;
            uint32_t best_tpl_height = 0;
            get_best_match_tpl_size(adv, mt_trans_material_ex, best_tpl_width, best_tpl_height);

            // 遍历配置的各个慧图模板素材(如果必要, 可以结合模板的参数做选择)
            for (auto tpl : mt_trans_material_ex.templates()) {
                // 模板选择逻辑, 判断模板和当前流量, 广告样式是否匹配
                if (!is_trans_template_matched(adv, idea, 
                             tpl, best_tpl_width, best_tpl_height)) {
                    CDEBUG_LOG("template_id: %u does not match", tpl.tpl_id());
                    continue;
                }
                // 图片素材选择逻辑
                if (0 != select_trans_material_images(adv, idea, tpl)) {
                    CDEBUG_LOG("select_trans_material_images failed for template_id: %u", tpl.tpl_id());
                    continue;
                }
                for (auto field : tpl.fields()) {
                    // 提取待渲染字段, 放入from
                    const char* from = field.value().c_str();
                    // 转义类型
                    int escape_type = ((int)field.type() == (int)feed::URL 
                            || (int)field.type() == (int)feed::IMAGE) ?
                        Renderer::URL_ESCAPE_WITHOUT_START : Renderer::NO_ESCAPE;

                    RESOURCE_POOL_CREATE_ARRAY_RETURN(_q_ctx, to, char, MAX_FINAL_URL_LEN);
                    if (0 == render_mt_trans_content(adv, idea, from, to, escape_type)) {
                        CDEBUG_LOG("Insert value:%s for mt trans", to);

                        if ((int)field.type() == (int)feed::IMAGE) {
                            // 替换转置后图片素材
                            bsl::var::Dict& pic_dict = resource_pool->create<bsl::var::Dict>();
                            pic_dict["image"] = resource_pool->create<bsl::var::String>(to);
                            bsl::var::Array& pic_array = resource_pool->create<bsl::var::Array>();
                            pic_array[0] = pic_dict;
                            content_ivar[PICTURES_KEY] = pic_array;
                        } else if ((int)field.type() == (int)feed::URL) {
                            // 替换转置后的视频(URL)素材
                            if (g_switches_on(pa_enable_mt_auto_convert_ex_image_to_video)) {
                                // TODO, 活动广告, 自提, 图转视频, 目前不支持
                                CDEBUG_LOG("CAMPAIGN_CREATIVE, image_to_video not supported, field_type: %d",
                                        (int)(field.type()));
                            }
                        } else if ((int)field.type() == (int)feed::TEXT) {
                            // 替换转置后的文本素材, 暂时没有这个场景
                            CDEBUG_LOG("no replacement for field_type: %d", (int)(field.type()));
                        } else {
                            CDEBUG_LOG("invalid field_type: %d", (int)(field.type()));
                            continue;
                        }
                    }
                }
                // 只需要有一个模板替换成功即可
                is_mt_trans_ex_succ = true;
                break;
            } // end for template select

            // 若转置失败, 将广告设置为无效
            if (!is_mt_trans_ex_succ) {
                adv.set_pastore_invalid(PA_RENDER_IDEA_FAILED_FLT_NUM,
                        "can not render trans_material for trans_type: %u", idea->mt_trans_type);
            }

        } else {
            // 原有逻辑
            feed::feedas::dict::MtTransMaterialDict mt_trans_material;
            if (Dict::seek<PA_MT_TRANS_MATERIAL_DICT>(
                        idea->mt_trans_type, &mt_trans_material)
                != xbuiltin::RESULT_FOUND) {
                return -1;
            }
            for (auto field : mt_trans_material.fields()) {
                int escape_type = ((int)field.type() == (int)feed::URL 
                        || (int)field.type() == (int)feed::IMAGE) ?
                    Renderer::URL_ESCAPE_WITHOUT_START : Renderer::NO_ESCAPE;

                // 提取待渲染字段, 放入from
                const char* from = field.value().c_str();

                // 获取渲染物料，放入final_field_map
                // 目前仅支持json中pictures节点的图片替换，未来如有视频转置需要修改这部分
                if ((int)field.type() == (int)feed::IMAGE) {
                    auto& pictures_ivar = content_ivar[PICTURES_KEY];
                    if (pictures_ivar.is_null()) {
                        CWARNING_LOG("pictures key not found in json");
                        continue;
                    }
                    for (auto i = 0; i < pictures_ivar.size(); i++) {
                        idea->final_field_map[CONSTANT::idea_image_sign(i + 1)] = 
                            pictures_ivar[i][IMAGE_KEY].c_str();
                    }
                }

                // 渲染待替换字段
                generate_img_service_template_map(idea->final_field_map);
                RESOURCE_POOL_CREATE_ARRAY_RETURN(_q_ctx, to, char, MAX_FINAL_URL_LEN);
                if (render_auto_convert_content(adv, idea, from, to, escape_type) != 0) {
                    CWARNING_LOG("render auto convert content failed");
                    return -1;
                }
                CDEBUG_LOG("Insert value:%s for mt trans", to);

                if ((int)field.type() == (int)feed::IMAGE) {
                    // 替换转置后图片素材
                    bsl::var::Dict& pic_dict = resource_pool->create<bsl::var::Dict>();
                    pic_dict["image"] = resource_pool->create<bsl::var::String>(to);
                    bsl::var::Array& pic_array = resource_pool->create<bsl::var::Array>();
                    pic_array[0] = pic_dict;
                    content_ivar[PICTURES_KEY] = pic_array;
                }
            }
        }

        // 替换完成, 序列化后回填mt_content
        bsl::AutoBuffer buffer;
        js.serialize(content_ivar, buffer);
        uint32_t src_len = strlen(buffer.c_str());
        if (g_switches_on(enable_pa_adrest_src_len_fix)) {
            src_len++;
        }
        if (src_len > MAX_ADV_JSON_LEN) {
            CWARNING_LOG("converted json len[%d] larger than max len[%d]", 
                    src_len, MAX_ADV_JSON_LEN);
            return -1;
        }
        memmove(adv.mt_json, buffer.c_str(), src_len);
        CDEBUG_LOG("mt_content after trans: %s", buffer.c_str());

    } catch (bsl::Exception& e) {
        CWARNING_LOG("%s thrown from %s:%d:%s is caught!<CR>  message:%s<CR>  stack:<CR>%s",
                e.name(), e.file(), e.line(), e.function(), e.what(), e.stack());
    } catch (...) {
        CWARNING_LOG("catch exception when parse adv meta");
    }

    return 0;
}

bool PaAdrestProcessQueryCtx::is_mt_trans_supported(advt_data_t& adv, PaIdea* idea) {
    // MT 转置准入, 判断特定流量是否支持 MT 转置
    PaMtTransInfo mt_trans_result;
    auto_convert_mt(adv, idea, &mt_trans_result);

    if (mt_trans_result.mt_trans_type > 0) {
        CDEBUG_LOG("cmatch: %llu, ori_pa_mt_id: %u support mt trans",
                _style_ctx.cmatch_id, adv.pa_mt_id);
        adv.pa_mt_id = mt_trans_result.target_mt_id;
        idea->mt_trans_type = mt_trans_result.mt_trans_type;
        idea->mt_requirement = mt_trans_result.p_mt_requirement;
    } else {
        CDEBUG_LOG("cmatch: %llu, ori_pa_mt_id: %u do NOT support mt trans",
                _style_ctx.cmatch_id, adv.pa_mt_id);
        return false;
    }
    return true;
}

int PaAdrestProcessQueryCtx::handle_not_download_app_ads(advt_data_t& adv, PaIdea* idea) {
    uint64_t monitor_url_sign = monitorUrl_sign();
    // 业务端可能不下发 monitor_url 字段，防止渲染失败需要提前初始化一个空串
    idea->final_field_map[monitor_url_sign] = EMPTY_STR;
    return 0;
}

int PaAdrestProcessQueryCtx::get_huitu_img_url(advt_data_t& adv, PaIdea* idea) {
    if (idea == NULL) {
        CWARNING_LOG("p_idea is NULL");
        return -1;
    }

    if (idea->final_huitu_index != NULL &&
        idea->final_huitu_index->selected_huitu >= 0) {
        uint32_t selected_huitu = idea->final_huitu_index->selected_huitu;
        pa_huitu_t& huitu = idea->final_huitu_index->huitu_list[selected_huitu];
        for (const auto & item : huitu.img_url_vec) {
            idea->idea_field_vec.emplace_back(item);
            CDEBUG_LOG("add one huitu image:%s,%s for huitu_id:%ld",
                item.key.c_str(), item.value.c_str(), idea->final_huitu_index->huitu_id);
        }
    } else { // 删去 if (idea->final_image_pkg != NULL) 
        for (const auto & item : adv.pa_idea_info.final_image_pkg.img_list) {
            idea->idea_field_vec.emplace_back(item);
            CDEBUG_LOG("add one programmatic_creative image:%s,%s with sign:%ld",
                item.key.c_str(), item.value.c_str(), adv.pa_idea_info.final_image_pkg.sign);
        }
    }

    return 0;
}

int PaAdrestProcessQueryCtx::simulate_image_float_text(advt_data_t& adv, PaIdea* idea) {
    // 补上idea文字浮层创意物料
    // 如果配置中该idea有浮层，则需要模拟idea物料中有浮层字段配置
    feed::feedas::dict::IdeaFloatTextDict idea_float_text;
    if (Dict::seek<PA_IDEA_FLOAT_TEXT_DICT>(idea->idea_id, &idea_float_text)
            != xbuiltin::RESULT_FOUND) {
        return 0;
    }

    // 如果配置了text_template_list，则必须和mt_image_size一致
    int mt_image = idea->mt_requirement->idea_requirement().image_size();
    if (idea_float_text.text_template_list_size() != 0) {
        CDEBUG_LOG("mt_image require num:[%d], list has num:[%d]", 
                mt_image, idea_float_text.text_template_list_size());
        if (mt_image != idea_float_text.text_template_list_size()) {
            CWARNING_LOG("wrong idea float text, mismatch with text template");
            return -1;
        }
    }

    for (int i = 0; i < mt_image; ++i) {
        // 兼容旧的 text_template
        const char* p_value = NULL;
        if (idea_float_text.text_template_list_size() != 0) {
            // 新的不同位置配置不同的文字浮层
            STRING_POOL_COPY_RETURN_WITH_LEN(
                    _q_ctx, p_tmp, SMALL_STR_LEN,
                    idea_float_text.text_template_list(i).c_str(),
                    idea_float_text.text_template_list(i).size());
            p_value = p_tmp;
        } else {
            STRING_POOL_COPY_RETURN_WITH_LEN(
                    _q_ctx, p_tmp, SMALL_STR_LEN,
                    idea_float_text.text_template().c_str(),
                    idea_float_text.text_template().size());
            p_value = p_tmp;
        }
        STRING_POOL_RETURN(_q_ctx, p_key, 
                SMALL_STR_LEN, "%s_%d", IDEA_FLOAT_TEXT_KEY, i + 1);
        idea->idea_field_vec.emplace_back(
                feed::TEXT, p_key, p_value);
        CDEBUG_LOG("idea float text [%d, %s]", i, p_value);
    }

    adv.is_floating_layer = true;

    return 0;
}

int PaAdrestProcessQueryCtx::simulate_image_watermark(advt_data_t& adv, PaIdea* idea) {
    // 0:not found; 1:user_dict; 2:idea_dict
    int wm_dict_type = 0;
    feed::feedas::dict::UserWatermarkDict user_watermark;
    if (Dict::seek<PA_USER_WATERMARK_DICT>(adv.user_id, &user_watermark)
                == xbuiltin::RESULT_FOUND) {
        wm_dict_type = 1;
    }
    feed::feedas::dict::IdeaWatermarkDict idea_watermark;
    if (Dict::seek<PA_IDEA_WATERMARK_DICT>(idea->idea_id, &idea_watermark)
                == xbuiltin::RESULT_FOUND) {
        wm_dict_type = 2;
    }

    int mt_image = idea->mt_requirement->idea_requirement().image_size();
    if (wm_dict_type == 1) {
        if (mt_image > user_watermark.wm_mt_size()) {
            CWARNING_LOG("wrong user watermark, style size smaller than mt image");
            return -1;
        }
    } else if (wm_dict_type == 2) {
        if (mt_image != idea_watermark.wm_mt_size()) {
            CWARNING_LOG("wrong idea watermark, style size smaller than mt image");
            return -1;
        }
    } else {
        return 0;
    }

    for (int i = 0; i < mt_image; ++i) {
        STRING_POOL_RETURN(_q_ctx, p_key, SMALL_STR_LEN, "%s_%d", IDEA_WATERMARK_MT_KEY, i + 1);
        if (wm_dict_type == 1) {
            STRING_POOL_RETURN(_q_ctx, p_value, SMALL_STR_LEN, "%d", user_watermark.wm_mt(i));
            CDEBUG_LOG("user water mark [%d, %d]", i, user_watermark.wm_mt(i));
            idea->idea_field_vec.emplace_back(
                    feed::TEXT, p_key, p_value);
        } else if (wm_dict_type == 2) {
            STRING_POOL_RETURN(_q_ctx, p_value, SMALL_STR_LEN, "%d", idea_watermark.wm_mt(i));
            CDEBUG_LOG("idea water mark [%d, %d]", i, idea_watermark.wm_mt(i));
            idea->idea_field_vec.emplace_back(
                    feed::TEXT, p_key, p_value);
        }
    }

    adv.is_water_mark = true;

    return 0;
}

int PaAdrestProcessQueryCtx::simulate_idea_image_replace(
        advt_data_t& adv, PaIdea* idea) {
    feed::feedas::dict::ImageReplace image_replace;
    // 查询商品替换图片配置
    if (Dict::seek<PA_IMAGE_REPLACE>(idea->idea_id, 
                &image_replace) != xbuiltin::RESULT_FOUND) {
        return 0;
    }

    int mt_image = idea->mt_requirement->idea_requirement().image_size();
    for (int i = 0; i< image_replace.image_tags_size(); ++i) {
        feed::feedas::dict::ImageTag image_tag = image_replace.image_tags(i);
        // 每个 tag 所需商品数目
        // image_tag.idx 如 [0,1,2] 表示rank为第0,1,2个商品用该 tag 的图片进行随机替换
        int expect_image_size = image_tag.idx_size();
        if (expect_image_size == 0) {
            continue;
        }
        feed::feedas::dict::Image image;
        if (Dict::seek<PA_IMAGE_DICT>(image_tag.tag().c_str(), &image) == xbuiltin::RESULT_FOUND) {
            // 每个 tag 在词典中所含商品数目
            int dict_image_url_size = image.urls_size();
            if (dict_image_url_size < image_tag.idx_size()) {
                CWARNING_LOG("image not enough, tag: %s", image_tag.tag().c_str());
                continue;
            }
            std::vector<int> selected_photo_index_list(dict_image_url_size);
            std::iota(selected_photo_index_list.begin(),
                        selected_photo_index_list.end(), 0);
            int expect_num = SelectUtil::random_select(
                    selected_photo_index_list.begin(),
                    selected_photo_index_list.end(), image_tag.idx_size());
            selected_photo_index_list.resize(expect_num);
            for (int image_idx = 0; image_idx < image_tag.idx_size(); ++image_idx) {
                int real_image_idx = image_tag.idx(image_idx);
                STRING_POOL_RETURN(_q_ctx, p_key, SMALL_STR_LEN, 
                        "%s_%d", IDEA_IMAGE_REPLACE_KEY, real_image_idx + 1);

                const std::string& expand_image_url = image.urls(selected_photo_index_list[image_idx]);
                STRING_POOL_COPY_RETURN_WITH_LEN(_q_ctx, p_value, MAX_FINAL_URL_LEN,
                        expand_image_url.c_str(), expand_image_url.size());
                idea->idea_field_vec.emplace_back(
                        feed::TEXT, p_key, p_value);
                CDEBUG_LOG("image replace, pidx: %lu, url: %s", 
                        real_image_idx, expand_image_url.c_str());
            }
        }
    }

    return 0;
}

int PaAdrestProcessQueryCtx::render_auto_convert_content(
        advt_data_t& adv, PaIdea* idea,  
        const char* from, char* to, int escape_type) {
    CHECK_FATAL_RETURN(idea != NULL);
    //渲染慧图域名
    if (get_renderer().render(from,
                          get_to_buf(from), MAX_FINAL_URL_LEN,
                          FEEDAS_NOT_PRODUCT_TEPL_START_WITH, 
                          FEEDAS_NOT_PRODUCT_TEPL_END_WITH,
                            idea->final_field_map, escape_type) < 0) {
        adv.set_pastore_invalid(PA_RENDER_IDEA_FAILED_FLT_NUM,
                              "Render failed[key:%s][item:%s][code:%u]", from,
                              get_renderer().get_error_item().c_str(),
                              get_renderer().get_error_code());
        CWARNING_LOG("%s", adv.filter_message.c_str());
        return -1;
    }
    from = get_to_buf(from);
    CDEBUG_LOG("from value:%s for mt trans", from);
    //渲染素材
    if (get_renderer().render(from,
                              to, MAX_FINAL_URL_LEN,
                              PRODUCT_TEPL_START_WITH, PRODUCT_TEPL_END_WITH,
                              idea->final_field_map, escape_type) < 0) {
        adv.set_pastore_invalid(PA_RENDER_IDEA_FAILED_FLT_NUM,
                              "Render failed[key:%s][item:%s][code:%u]", from,
                              get_renderer().get_error_item().c_str(),
                              get_renderer().get_error_code());
        CWARNING_LOG("%s", adv.filter_message.c_str());
        return -1;
    }

    return 0;
}

int PaAdrestProcessQueryCtx::render_mt_trans_content(
        advt_data_t& adv, PaIdea* idea, const char* from, char* to, 
        int escape_type, FinalFieldMap* p_trans_map) {
    // 默认使用 adv.idea.trans_material_map, 也可以接受自定义
    if (NULL == p_trans_map) {
        p_trans_map = &idea->trans_material_map;
    }

    CDEBUG_LOG("before render huitu service, tpl: %s", from);
    //渲染慧图域名
    if (get_renderer().render(from, get_to_buf(from), MAX_FINAL_URL_LEN,
                              FEEDAS_NOT_PRODUCT_TEPL_START_WITH, FEEDAS_NOT_PRODUCT_TEPL_END_WITH,
                              *p_trans_map, escape_type) < 0) {
        adv.set_pastore_invalid(PA_RENDER_IDEA_FAILED_FLT_NUM,
                              "Render failed[key:%s][item:%s][code:%u]", from,
                              get_renderer().get_error_item().c_str(),
                              get_renderer().get_error_code());
        CWARNING_LOG("%s", adv.filter_message.c_str());
        return -1;
    }

    from = get_to_buf(from);
    CDEBUG_LOG("after render huitu service, tpl: %s", from);

    //渲染素材
    if (get_renderer().render(from, to, MAX_FINAL_URL_LEN,
                              PRODUCT_TEPL_START_WITH, PRODUCT_TEPL_END_WITH,
                              *p_trans_map, escape_type) < 0) {
        adv.set_pastore_invalid(PA_RENDER_IDEA_FAILED_FLT_NUM,
                              "Render failed[key:%s][item:%s][code:%u]", from,
                              get_renderer().get_error_item().c_str(),
                              get_renderer().get_error_code());
        CWARNING_LOG("%s", adv.filter_message.c_str());
        return -1;
    }

    CDEBUG_LOG("after render product meta, tpl: %s", to);
    return 0;
}

int PaAdrestProcessQueryCtx::generate_img_service_template_map(FinalFieldMap& adv_info_map) {
    const std::string& image_service = PD()->pa_image_render_conf->service_url();
    const std::string& image_service_huitu = PD()->pa_image_render_conf->service_url_huitu();
    const std::string& service_url_huitu_video = PD()->pa_image_render_conf->service_url_huitu_video();

    CDEBUG_LOG("generate img service template, PAIMG_CDN[%s], PAIMG_CDN_HUITU[%s], PA_HUITU_VIDEO[%s]", 
            image_service.c_str(), image_service_huitu.c_str(), service_url_huitu_video.c_str());
    adv_info_map.insert(PAIMG_CDN_sign(), image_service.c_str());
    adv_info_map.insert(PAIMG_CDN_HUITU_sign(), image_service_huitu.c_str());
    adv_info_map.insert(PA_HUITU_VIDEO_sign(), service_url_huitu_video.c_str());
    return 0;
}

void PaAdrestProcessQueryCtx::get_best_match_tpl_size(const advt_data_t& adv, 
        const feed::feedas::dict::MtTransMaterialExDict& mt_trans_material_ex,
        uint32_t& best_tpl_width, uint32_t& best_tpl_height) {
    uint32_t req_aspect_ratio = 0;
    uint32_t min_deviation = UINT_MAX;

    uint32_t w = 0;
    uint32_t h = 0;
    if (_style_ctx.has_valid_image_size(adv.pa_mt_id)) {
        w = _style_ctx.pic_size_width;
        h = _style_ctx.pic_size_height;
        if (auto it = _style_ctx.mt_size_info_map.find(adv.pa_mt_id)) {
            w = it->second.first;
            h = it->second.second;
        }
        if (h != 0) {
            req_aspect_ratio = w * 1.0 / h * 1000;
        }
        CDEBUG_LOG("req_pic_size, w:%u, h:%u, ratio:%u", w, h, req_aspect_ratio);
    }

    for (auto tpl: mt_trans_material_ex.templates()) {
        uint32_t outer_w = tpl.outer_tpl_size().width();
        uint32_t outer_h = tpl.outer_tpl_size().height();
        CDEBUG_LOG("outer_tpl_size %u * %u, tpl_id:%u", outer_w, outer_h, tpl.tpl_id());

        if (outer_w <= 0 || outer_h <= 0) {
            CDEBUG_LOG("invalid outer_tpl_size %u * %u, tpl_id:%u", outer_w, outer_h, tpl.tpl_id());
            continue;
        }

        // 找出宽高比与流量尺寸差别最小的

        uint32_t mt_trans_img_aspect_ratio = 0;
        if (outer_h > 0) {
            mt_trans_img_aspect_ratio = uint32_t((outer_w * 1.0 / (outer_h)) * 1000);
        }

        int abs_deviation = abs(int(mt_trans_img_aspect_ratio) - int(req_aspect_ratio));
        if (abs_deviation >= min_deviation){
            CDEBUG_LOG("skip, abs_deviation:%u, min_deviation:%u", abs_deviation, min_deviation);
            continue;
        }

        min_deviation = abs_deviation;
        best_tpl_width = tpl.outer_tpl_size().width();
        best_tpl_height = tpl.outer_tpl_size().height();
    }
    CDEBUG_LOG("best_tpl_width: %u, best_tpl_height: %u", best_tpl_width, best_tpl_height);
    return;
}

bool PaAdrestProcessQueryCtx::is_trans_template_matched(
        const advt_data_t& adv, PaIdea* idea,
        const feed::feedas::dict::MtTransMaterialExDict::MaterialTemplate& tpl,
        uint32_t& best_tpl_width, uint32_t& best_tpl_height) {
    // 判断MT转置模板是否与要求匹配 (配置词典的时候检查, 这里做再一次的校验)
    
    // 过滤条件:  获取 原始MT 和转置后的MT 需要的商品数量 是否一致
    // 怎么判断三品, 目前根据 _mt_conf 中的信息进行判断

    uint32_t need_product_num = 
        idea->mt_requirement->idea_requirement().product_num();
    if (need_product_num == NEED_PRODUCT_NUM_IS_THREE 
            && (!idea->mt_requirement->is_1_n_mt())) {
        // 三品三图
        if (tpl.is_multi_prod() == 0 || tpl.prod_num() != need_product_num) {
            CDEBUG_LOG("3_prod_3_pic, tpl mismatch for: %u", tpl.tpl_id());
            return false;
        }
    } else if (need_product_num == NEED_PRODUCT_NUM_IS_ONE 
            && (!idea->mt_requirement->is_1_n_mt())) {
        // 单品三图
        if (tpl.is_multi_prod() == 1 || tpl.prod_num() != need_product_num) {
            CDEBUG_LOG("1_prod_3_pic, tpl mismatch for: %u", tpl.tpl_id());
            return false;
        }
    }

    // 过滤条件: 流量对外部图片(即转置后的图片)尺寸的要求, 选择宽高比最接近的
    if (tpl.outer_tpl_size().width() != best_tpl_width 
            || tpl.outer_tpl_size().height() != best_tpl_height) {
        CDEBUG_LOG("outer_tpl_size does not match best size");
        return false;
    }
    return true;
}

int PaAdrestProcessQueryCtx::idea_huitu_ic_tpl_replace(advt_data_t& adv, PaIdea* idea) {
    CHECK_FATAL_RETURN(idea != NULL);

    int product_size = adv.product_list.size();
    if (product_size == 0) {
        CDEBUG_LOG("idea rank_product_size is zero, skip huitu image cut template replace");
        return 0;
    }
    PaProduct* product = get_unit(adv, adv.product_list[0]);
    if (!product) {
        CWARNING_LOG("failed to get product for id[%llu]", adv.product_list[0]);
        return -1;
    }

    int huitu_ic_tpl_size = adv.pa_idea_info.huitu_ic_tpl_list.size();
    if (huitu_ic_tpl_size == 0) {
        CDEBUG_LOG("idea huitu_ic_tpl_size is zero, skip huitu image cut template replace");
        return 0;
    }

    if (!has_product_ic_image(product)) {
        CDEBUG_LOG("product do NOT have ic_image");
        return 0;
    }

    // 商品包含抠图图片字段且有配置抠图模板,则进行模板替换
    pa_huitu_index_t* huitu_ic_index = NULL;
    pa_huitu_t* selected_huitu = NULL;
    int selected_num = 0;

    if (FLAGS_bda_test) {
        selected_num = 1;
    } else {
        selected_num = SelectUtil::random_select(
            adv.pa_idea_info.huitu_ic_tpl_list.begin(),
            adv.pa_idea_info.huitu_ic_tpl_list.end(), 1);
    }

    if (selected_num > 0) {
        huitu_ic_index = &adv.pa_idea_info.huitu_ic_tpl_list.at(0);
        selected_num = SelectUtil::random_select(
                huitu_ic_index->huitu_list.begin(),
                huitu_ic_index->huitu_list.end(),
                1);
        if (selected_num > 0) {
            selected_huitu = &huitu_ic_index->huitu_list.at(0);
        }
    }

    if (huitu_ic_index != NULL && selected_huitu != NULL) {
        idea->final_huitu_index = huitu_ic_index;
        if (idea->final_huitu_index != NULL) {
            idea->final_huitu_index->selected_huitu = 0;
            idea->huitu_id = idea->final_huitu_index->huitu_id;
            CDEBUG_LOG("select final huitu image cut template: huitu_id:%ld, img_url_size:%ld",
                    idea->final_huitu_index->huitu_id,
                    selected_huitu->img_url_vec.size());
        } else {
            CWARNING_LOG("ic final_huitu_index is NULL");
        }

    } else {
        CWARNING_LOG("can not select one huitu ic template");
    }

    return 0;
}

int PaAdrestProcessQueryCtx::select_trans_material_images(
        const advt_data_t& adv, PaIdea* idea,
        const feed::feedas::dict::MtTransMaterialExDict::MaterialTemplate& tpl) {
    // 为当前的转置模板选择适当的转置素材图片, 设置到对应的 material_image_xxx 中
    // eg. 对于三图转大图
    //     根据目标是单品/多品, 选择不同来源的素材图片
    // eg. 对于图转视频
    //     根据要求的图片数量, 从图片素材池子中选择图片
    // eg. 注意不同来源的图片, 可能有重复, 可以根据 url 进行去重
    
    uint32_t require_image_num = tpl.image_num();
    uint32_t inner_r_width = tpl.inner_r_width();
    uint32_t inner_r_height = tpl.inner_r_height();
    uint32_t prod_num = tpl.prod_num();
    uint32_t mt_trans_type = idea->mt_trans_type;
    CDEBUG_LOG("select images for tpl_id: %u, rw: %u, rh: %u, prod_num: %u, trans_type: %u",
            tpl.tpl_id(), inner_r_width, inner_r_height, prod_num, mt_trans_type);

    if (0 == require_image_num) {
        CDEBUG_LOG("invalid require_image_num: %u, tpl_id: %u", require_image_num, tpl.tpl_id());
        return -1;
    }

    // 选中的图片素材 key_sign, 兼顾去重, (选中的图片数量很少, vector 查找可接受)
    std::vector<uint64_t> selected_image_key_signs;

    // 看看素材库里的数据
    for (const auto& item : idea->trans_material_map) {
        CDEBUG_LOG("trans_material_map pairs: k=%u, v=%s", item.first, item.second);
    }

    if (mt_trans_type == 
            feed::feedas::dict::PaMtAutoConvertDict::MT_1_1_LARGE_TO_OPEN_SCREEN) {
        // 单品大图转开屏, 图片选择逻辑, 选择单品下面的图片imgUrl_1
        add_material_image_sign(
                tpl, IDEA_IMAGE_KEY, idea->trans_material_map, selected_image_key_signs);

    } else if (mt_trans_type == 
            feed::feedas::dict::PaMtAutoConvertDict::IMAGE_TO_VIDEO) {
        // 图转视频
        // 先选广告图片, 再依次选各个商品下面的图片(宽度优先遍历每个商品), 满足数量为止
        CDEBUG_LOG("image_to_video, trans_type: %u", mt_trans_type);

        add_material_image_sign(
                tpl, IDEA_IMAGE_KEY, idea->trans_material_map, selected_image_key_signs);
        add_material_image_sign(
                tpl, PRODUCT_MAIN_IMAGE_KEY, idea->trans_material_map, selected_image_key_signs);
        add_material_image_sign(
                tpl, PRODUCT_IMAGE_INDEX_BASE_KEY, idea->trans_material_map, selected_image_key_signs);

    } else if (mt_trans_type > 
            feed::feedas::dict::PaMtAutoConvertDict::UNKNOWN_TYPE) {
        CDEBUG_LOG("3 image to 1 large image, trans_type: %u", mt_trans_type);
        // 三图转大图逻辑
        // 单品三图转大图, 先选广告图片, 再选 1 个商品下面的商品图片
        // 三品三图转大图, 先选广告图片, 再选 3 个商品下面的商品图片(宽度优先遍历各个商品)
        add_material_image_sign(
                tpl, IDEA_IMAGE_KEY, idea->trans_material_map, selected_image_key_signs);

        add_material_image_sign(
                tpl, PRODUCT_MAIN_IMAGE_KEY, idea->trans_material_map, selected_image_key_signs);

        add_material_image_sign(
                tpl, PRODUCT_IMAGE_INDEX_BASE_KEY, idea->trans_material_map, selected_image_key_signs);
    } else {
        CDEBUG_LOG("invalid mt_trans_type: %u", mt_trans_type);
        return -1;
    }

    // 校验要求的图片数量和最终能够选中的图片数量是否一致
    uint32_t succ_image_num = selected_image_key_signs.size();
    if (require_image_num != succ_image_num) {
        CDEBUG_LOG("set_material_image failed, succ_image_num: %u < require_image_num: %u, tpl_id: %u",
                succ_image_num, require_image_num, tpl.tpl_id());
        return -1; 
    }

    // 将选中的图片素材, 设置到 material_image_xx 字段
    if (0 != set_material_image_url(
                require_image_num, selected_image_key_signs, idea->trans_material_map)) {
        CDEBUG_LOG("set_material_image_url failed");
        return -1;
    }

    return 0;
}

int PaAdrestProcessQueryCtx::add_material_image_sign(
        const feed::feedas::dict::MtTransMaterialExDict::MaterialTemplate& tpl,
        const char* key_sign_type, FinalFieldMap& trans_material_map,
        std::vector<uint64_t>& selected_image_key_signs) {
    // 根据不同的策略, 选择不同来源的图片,作为渲染素材备选
    
    // 可以根据是单品/三品, 控制遍历的商品个数, 未设置则使用最大可能商品数量
    uint32_t use_prod_num = tpl.prod_num();
    if (0 == use_prod_num || use_prod_num > ADV_PRODUCT_MAX_NUM) {
        use_prod_num = ADV_PRODUCT_MAX_NUM;
    }

    CDEBUG_LOG("before, require: %u, selected: %u", 
            tpl.image_num(), selected_image_key_signs.size());
    // 增加选中的素材图片的sign, key_sign_type 区分不同的来源,
    // 注意不同的来源 key_sign_type 可能前缀相同(eg. image_index, image), 比较的时候注意长度和内容必须都一致
    size_t key_sign_type_len = strlen(key_sign_type);
    if (strlen(IDEA_IMAGE_KEY) == key_sign_type_len && 
            0 == strncmp(key_sign_type, IDEA_IMAGE_KEY, strlen(IDEA_IMAGE_KEY))) {
        CDEBUG_LOG("add material image from idea");
        // imgUrl, 来自广告的图片
        for (int imgurl_idx = 0; imgurl_idx < ADV_IMGURL_MAX_NUM; imgurl_idx++) {
            STRING_POOL_RETURN(_q_ctx, idea_more_image_key, SMALL_STR_LEN, "%s_%d",
                    IDEA_IMAGE_KEY, imgurl_idx + 1);
            if (check_and_add_material_image_key_sign(
                    tpl, trans_material_map,
                    idea_more_image_key, selected_image_key_signs) < 0) {
                break;
            }
        }

    } else if (strlen(PRODUCT_MAIN_IMAGE_KEY) == key_sign_type_len &&
            0 == strncmp(key_sign_type, PRODUCT_MAIN_IMAGE_KEY, strlen(PRODUCT_MAIN_IMAGE_KEY))) {
        CDEBUG_LOG("add material image from product_main_image");
        // 商品主图, image_{prod_idx}, 其中, prod_idx 用于区分商品来源
        for (int prod_idx = 0; prod_idx < use_prod_num; prod_idx++) {
            STRING_POOL_RETURN(_q_ctx, prod_main_image_key, SMALL_STR_LEN, "%s_%d",
                    PRODUCT_MAIN_IMAGE_KEY, prod_idx + 1);
            if (check_and_add_material_image_key_sign(
                    tpl, trans_material_map,
                    prod_main_image_key, selected_image_key_signs) < 0) {
                break;
            }
        }

    } else if (strlen(PRODUCT_IMAGE_INDEX_BASE_KEY) == key_sign_type_len &&
            0 == strncmp(key_sign_type, PRODUCT_IMAGE_INDEX_BASE_KEY,
                strlen(PRODUCT_IMAGE_INDEX_BASE_KEY))) {
        // image_index, 商品更多图片, (尽可能每个商品下挑选, 提高丰富度)
        CDEBUG_LOG("add material image from product_more_image");
        bool has_enough_image = false;
        for (int img_idx = 0; img_idx < PRODUCT_MORE_IMAGES_MAX_NUM; img_idx++) {
            for (int prod_idx = 0; prod_idx < use_prod_num; prod_idx++) {
                STRING_POOL_RETURN(_q_ctx, prod_more_image_key, SMALL_STR_LEN, "%s_%d_%d",
                        PRODUCT_IMAGE_INDEX_BASE_KEY, prod_idx + 1, img_idx + 1);
                if (check_and_add_material_image_key_sign(
                        tpl, trans_material_map,
                        prod_more_image_key, selected_image_key_signs) < 0) {
                    has_enough_image = true;
                    break;
                }
            }
            if (has_enough_image) {
                CDEBUG_LOG("has_enough_image, skip at img_idx: %u", img_idx);
                break;
            }
        }
    } else {
        CDEBUG_LOG("invalid key_sign_type: %s", key_sign_type);
    }
    CDEBUG_LOG("after, require: %u, selected: %u", tpl.image_num(), selected_image_key_signs.size());
    return 0;
}

int PaAdrestProcessQueryCtx::check_and_add_material_image_key_sign(
        const feed::feedas::dict::MtTransMaterialExDict::MaterialTemplate& tpl,
        const FinalFieldMap& trans_material_map, 
        const char* ori_key, std::vector<uint64_t>& res) {
    uint32_t require_image_num = tpl.image_num();

    if (res.size() >= require_image_num) {
        CDEBUG_LOG("skip adding %s, selected: %u >= require_image_num: %u",
                ori_key, res.size(), require_image_num);
        return -1;
    }

    // 添加有效的 key
    uint64_t key_sign = create_sign64(std::string(ori_key));
    auto* ptr = trans_material_map.seek(key_sign);
    if (!ptr) {
        CDEBUG_LOG("can not find material_image: key=%s, sign: %u", ori_key, key_sign);
        return 0;
    }
    if (!(*ptr)) {
        CDEBUG_LOG("invalid material_image: key=%s", ori_key);
        return 0;
    }
    CDEBUG_LOG("found material_image: key=%s", ori_key);
    // 判断是否可能有重复
    std::vector<uint64_t>::iterator iter = std::find(res.begin(), res.end(), key_sign);
    if (iter != res.end()) {
        CDEBUG_LOG("found duplicate material_image: key=%s, val=%s, skip this img",
                ori_key, *ptr);
        return 0;
    }

    // 判断尺寸是否符合模板要求,
    uint32_t inner_r_width = tpl.inner_r_width();
    uint32_t inner_r_height = tpl.inner_r_height();
    if (!is_inner_r_width_height_matched(*ptr, inner_r_width, inner_r_height)) {
        CDEBUG_LOG("inner image aspect ratio do not match: key=%s, val=%s, skip this img",
                ori_key, *ptr);
        return 0;
    }

    CDEBUG_LOG("found and add material_image: key=%s, val=%s", ori_key, *ptr);
    res.emplace_back(key_sign);
    return 0;
}

bool PaAdrestProcessQueryCtx::is_inner_r_width_height_matched(
        const char* material_image_url,
        const uint32_t inner_r_width, const uint32_t inner_r_height) {
    // 判断内部素材图片的尺寸是否符合要求
    // 目前根据图片的来源来近似预估图片尺寸, 商品图片认为是1:1, 其他:3:2
    // 后续能够准确获取到素材图片的宽高信息之后, 可以升级这部分内容

    if (0 == inner_r_width && 0 == inner_r_height) {
        // 如果模板没有设置要求, 则认为没有限制
        // TODO, 后续如果图转视频之类的有这种限制, 可以通过修改转置素材配置来支持
        CDEBUG_LOG("no aspect ratio requirement by huitu template");
        return true;
    }

    if (0 == strncmp(material_image_url, BMC_IMG_PREFIX, strlen(BMC_IMG_PREFIX))) {
        // BMC 商品图片, 默认认为是 1:1 的
        uint32_t bmc_image_r_width = PD()->pa_mt_trans_conf->bmc_image_r_width();
        uint32_t bmc_image_r_height = PD()->pa_mt_trans_conf->bmc_image_r_height();
        if (inner_r_width != bmc_image_r_width || inner_r_height != bmc_image_r_height) {
            CDEBUG_LOG("bmc image aspect ratio not match, tpl expect w/h is: %u/%u",
                    inner_r_width, inner_r_height);
            return false;
        }
    } else {
        // 非 BMC 商品图片, 默认认为是 3:2 的
        uint32_t not_bmc_image_r_width = PD()->pa_mt_trans_conf->not_bmc_image_r_width();
        uint32_t not_bmc_image_r_height = PD()->pa_mt_trans_conf->not_bmc_image_r_height();
        if (inner_r_width != not_bmc_image_r_width || inner_r_height != not_bmc_image_r_height) {
            CDEBUG_LOG("not_bmc image aspect ratio not match, tpl expect w/h is: %u/%u",
                    inner_r_width, inner_r_height);
            return false;
        }
    }
    return true;
}

int PaAdrestProcessQueryCtx::set_material_image_url(
        uint32_t require_image_num,
        std::vector<uint64_t>& selected_image_key_signs, FinalFieldMap& trans_material_map) {
    // 设置MT转置统一素材图片的信息到 material_image_xx
    
    if (selected_image_key_signs.size() > MT_TRANS_MATERIAL_IMAGE_MAX_NUM) {
        CWARNING_LOG("selected_image_key_signs cnt: %u exceeds MT_TRANS_MATERIAL_IMAGE_MAX_NUM: %u",
                selected_image_key_signs.size(), MT_TRANS_MATERIAL_IMAGE_MAX_NUM);
        return -1;
    }
    
    for (size_t idx = 0; idx < MT_TRANS_MATERIAL_IMAGE_MAX_NUM; idx++) {
        STRING_POOL_RETURN(_q_ctx, mtl_key, SMALL_STR_LEN, "%s_%d",
                MT_TRANS_MATERIAL_IMAGE_BASE_KEY, idx + 1);
        uint64_t mtl_key_sign = create_sign64(std::string(mtl_key));
        auto* ptr = trans_material_map.seek(mtl_key_sign);
        // 先重置所有统一素材
        if (ptr && *ptr) {
            CDEBUG_LOG("reset mtl_keye: %s", mtl_key);
            *ptr = NULL;
        }
        // 对在下标在范围内的素材, 赋值到统一素材的键 material_image_xxx
        if (idx < require_image_num) {
            uint64_t s_key_sign = selected_image_key_signs[idx];
            auto* p_val = trans_material_map.seek(s_key_sign);
            if (p_val) {
                trans_material_map[mtl_key_sign] = *p_val;
                CDEBUG_LOG("set trans_material_image: %s", *p_val);
            } else {
                // 保险起见的多重校验, 如果出现脏数据, 则认为数据准备失败
                CDEBUG_LOG("p_val is empty for idx: %zu", idx);
                continue;
            }
        }
        CDEBUG_LOG("after, mtl_img, idx: %zu, mtl_key: %s, val: %s",
                idx, mtl_key, trans_material_map[mtl_key_sign]);
    }

    return 0;
}

bool PaAdrestProcessQueryCtx::has_product_ic_image(PaProduct* product) {
    CHECK_FATAL_RETURN(product != NULL);
    uint64_t product_id = product->product_id;
    FinalFieldMap& product_map = product->field_map;
    // 商品图抠图字段:optimizer.DI_IC_image
    static const char* DI_IC_IMAGE_KEY = "optimizer.DI_IC_image";
    uint64_t key_sign = create_sign64(DI_IC_IMAGE_KEY);

    const char** ptr = product_map.seek(key_sign);
    if (ptr && *ptr) {
        CDEBUG_LOG("key:[%s] found in product:[%llu] field map", DI_IC_IMAGE_KEY, product_id);
        return true;
    }
    CDEBUG_LOG("key:[%s] NOT found in product:[%llu] field map", DI_IC_IMAGE_KEY, product_id);
    return false;
}

int PaAdrestProcessQueryCtx::pre_process_for_convert_video(advt_data_t& adv, PaIdea* idea) {
    uint64_t cmatch_id = _style_ctx.cmatch_id;
    uint64_t ori_pa_mt_id = adv.pa_mt_id;
    feed::feedas::dict::PaMtAutoConvertDictV2 item;
    CDEBUG_LOG("cmatch_id: %u, ori_pa_mt_id: %u", cmatch_id, ori_pa_mt_id);
    if (Dict::seek<PA_MT_AUTO_CONVERT_V2>(cmatch_id, ori_pa_mt_id, &item)
        != xbuiltin::RESULT_FOUND ||
            item.trans_type() != feed::feedas::dict::PaMtAutoConvertDictV2::IMAGE_TO_VIDEO) {
        CDEBUG_LOG("the idea not need to convert to video");
        return 0;
    }
    if (adv.product_list.size() == 0) {
        CDEBUG_LOG("empty rank_product_list");
        return 0;
    }
    PaProduct* product = get_unit(adv, adv.product_list[0]);
    if (!product) {
        CWARNING_LOG("failed to get product for id[%llu]", adv.product_list[0]);
        return -1;
    }
    FinalFieldMap& product_map = product->field_map;
    for (int image_idx = 0; image_idx < PROD_VIDEO_IMAGE_INDEX_COUNT; image_idx++) {
        STRING_POOL_RETURN(_q_ctx, image_key, SMALL_STR_LEN, 
                "%s_%d", PRODUCT_IMAGE_INDEX_BASE_KEY, image_idx + 1);
        uint64_t key_sign = create_sign64(image_key);
        CDEBUG_LOG("key:%s, key_sign:%lu", image_key, key_sign);
        // 没有找到key，则添加一个空字符串到map中，避免渲染失败，pavideo会兼容这种url
        if (product_map.seek(key_sign) != NULL) {
            idea->final_field_map[key_sign] = product_map[key_sign];
            CDEBUG_LOG("insert into final_field_map, key: %s, value: %s", 
                    image_key, product_map[key_sign]);
        } else {
            CDEBUG_LOG("can not find key:%s, key_sign:%lu, insert it", image_key, key_sign);
            idea->final_field_map[key_sign] = "";
        }
    }
    if (product_map.seek(PRODUCT_MAIN_IMAGE_KEY_SIGN) != NULL) {
        idea->final_field_map[PRODUCT_MAIN_IMAGE_KEY_SIGN] = 
            product_map[PRODUCT_MAIN_IMAGE_KEY_SIGN];
        CDEBUG_LOG("insert into final_field_map, key: %s, value: %s", "image", 
                product_map[PRODUCT_MAIN_IMAGE_KEY_SIGN]);
    }

    return 0;
}

int PaAdrestProcessQueryCtx::generate_user_template_map(FinalFieldMap& adv_info_map) {
    const PaStyleCtx& style_ctx = _style_ctx;
    // city
    uint64_t city_id = style_ctx.city_id;
    uint64_t province_id = style_ctx.province_id;
    feed::feedas::dict::PaCityDict city_dict_item;
    if (xbuiltin::RESULT_FOUND ==
            Dict::seek<PA_CITY_DICT>(city_id, province_id, &city_dict_item)
        || xbuiltin::RESULT_FOUND ==
            Dict::seek<PA_CITY_DICT>(0lu, province_id, &city_dict_item)) {
        STRING_POOL_COPY_RETURN_WITH_LEN(_q_ctx, p_ucity, SMALL_STR_LEN,
                city_dict_item.city_str().c_str(), city_dict_item.city_str().size());
        adv_info_map.insert(U__CITY_sign(), p_ucity);
        adv_info_map.insert(UCITY_sign(), p_ucity);
        CDEBUG_LOG("add u_city: %lu : %s", U__CITY_sign(), city_dict_item.city_str().c_str());
    } else {
        CDEBUG_LOG("city not found, city_id[%llu], province_id[%llu]", 
                city_id, province_id);
    }

    static const char* bendi = "\xb1\xbe\xb5\xd8"; // 本地

    // district
    uint64_t district_id = style_ctx.district_id;
    CDEBUG_LOG("_request->district() is [%d].", district_id);
    feed::feedas::dict::PaDistrictDict district_dict_item;
    if (xbuiltin::RESULT_FOUND ==
            Dict::seek<PA_DISTRICT_DICT>(district_id, &district_dict_item)) {
        STRING_POOL_COPY_RETURN_WITH_LEN(
                _q_ctx, p_district, SMALL_STR_LEN,
                district_dict_item.district_str().c_str(),
                district_dict_item.district_str().size());
        adv_info_map.insert(UDISTRICT_sign(), p_district);
        CDEBUG_LOG("district_id is [%lu] [%s].", district_id, p_district);
    } else {
        STRING_POOL_COPY_RETURN(_q_ctx, p_district, SMALL_STR_LEN, bendi);
        adv_info_map.insert(UDISTRICT_sign(), p_district);
    }
    CDEBUG_LOG("add u_district: %lu : %s", UDISTRICT_sign(), adv_info_map[UDISTRICT_sign()]);

    // region
    uint64_t region_id = style_ctx.region_id;
    CDEBUG_LOG("_requst->region() is [%d].", region_id);
    feed::feedas::dict::PaRegionDict region_dict_item;

    if (xbuiltin::RESULT_FOUND ==
            Dict::seek<PA_REGION_DICT>(region_id, &region_dict_item)) {
        STRING_POOL_COPY_RETURN_WITH_LEN(
                _q_ctx, p_region, SMALL_STR_LEN,
                region_dict_item.region_str().c_str(),
                region_dict_item.region_str().size());
        adv_info_map.insert(UREGION_sign(), p_region);
        CDEBUG_LOG("region_id is [%lu] [%s].", region_id, p_region);
    } else {
        STRING_POOL_COPY_RETURN(_q_ctx, p_region, SMALL_STR_LEN, bendi);
        adv_info_map.insert(UREGION_sign(), p_region);
    }
    CDEBUG_LOG("add u_region: %lu : %s", UREGION_sign(), adv_info_map[UREGION_sign()]);

    if (g_switches_on(pa_add_region_wildcard_for_dylp)) {
        STRING_POOL_RETURN(_q_ctx, p_province_id, 
                SMALL_STR_LEN, "%lu", province_id);
        STRING_POOL_RETURN(_q_ctx, p_city_id, SMALL_STR_LEN, "%lu", city_id);
        adv_info_map.insert(tpid_sign(), p_province_id);
        adv_info_map.insert(tcid_sign(), p_city_id);
        CDEBUG_LOG("add tpid[%lu], tcid[%lu].", province_id, city_id);
    }

    // OS
    adv_info_map.insert(UOS_sign(), OS_TEXT[style_ctx.os]);
    CDEBUG_LOG("add u_os: %lu : %s", UOS_sign(), OS_TEXT[style_ctx.os]);

    // age
    std::string str_age = AGE_NAME_MAP.find(style_ctx.age)->second;
    STRING_POOL_COPY_RETURN_WITH_LEN(_q_ctx, p_age, 
            SMALL_STR_LEN, str_age.c_str(), str_age.size());
    adv_info_map.insert(U__AGE_sign(), p_age);
    adv_info_map.insert(UAGE_sign(), p_age);
    CDEBUG_LOG("age is [%d] : [%s]", style_ctx.age, str_age.c_str());

    // gender
    std::string str_gender = GENDER_NAME_MAP.find(style_ctx.gender)->second;
    STRING_POOL_COPY_RETURN_WITH_LEN(
            _q_ctx, p_gender, SMALL_STR_LEN,
            str_gender.c_str(), str_gender.size());
    adv_info_map.insert(U__GENDER_sign(), p_gender);
    adv_info_map.insert(UGENDER_sign(), p_gender);
    CDEBUG_LOG("gender is [%d] : [%s]", style_ctx.gender, str_gender.c_str());

    // edu
    std::string str_edu = EDU_NAME_MAP.find(style_ctx.edu)->second;
    STRING_POOL_COPY_RETURN_WITH_LEN(
            _q_ctx, p_edu, SMALL_STR_LEN,
            str_edu.c_str(), str_edu.size());
    adv_info_map.insert(U__EDU_sign(), p_edu);
    adv_info_map.insert(UEDU_sign(), p_edu);
    CDEBUG_LOG("edu is [%d] : [%s]", style_ctx.edu, str_edu.c_str());

    // IP
    if (style_ctx.ip != 0) {
        RESOURCE_POOL_CREATE_ARRAY_RETURN(_q_ctx, p_ip, char, SMALL_STR_LEN);
        im::lib::ipmap_t::ip_to_str(ntohl(style_ctx.ip), p_ip, SMALL_STR_LEN);
        adv_info_map.insert(IP_sign(), p_ip);
    } else if (style_ctx.ipv6 != "") {
        adv_info_map.insert(IP_sign(), style_ctx.ipv6.c_str());
    }

    // U__MB
    adv_info_map.insert(U__MB_sign(), DFT_SHOU_JI);
    return 0;
}

int PaAdrestProcessQueryCtx::generate_time_template_map(FinalFieldMap& adv_info_map) {
    const PaStyleCtx& style_ctx = _style_ctx;
    
    struct tm _tm;
    struct tm* p_tm = NULL;
    time_t t = time(NULL);
    p_tm = (g_switches_on(use_localtime_r) ? localtime_r(&t, &_tm) : localtime(&t));

    if (FLAGS_bda_test) {
        adv_info_map.insert(E__AMPM_sign(), HOUR_TEXT[0]);
        adv_info_map.insert(E__MONTH_sign(), MONTH_TEXT[0]);
        adv_info_map.insert(E__WEEK_sign(), WEEKDAY_TEXT[0]);
        adv_info_map.insert(EAMPM_sign(), HOUR_TEXT[0]);
        adv_info_map.insert(EMONTH_sign(), MONTH_TEXT[0]);
        adv_info_map.insert(EWEEK_sign(), WEEKDAY_TEXT[0]);
        STRING_POOL_RETURN(_q_ctx, p_date, SMALL_STR_LEN, "%s%s", "1\xd4\xc2", "1\xc8\xd5");
        adv_info_map.insert(EDATE_sign(), p_date);
    } else {
        adv_info_map.insert(E__AMPM_sign(), HOUR_TEXT[p_tm->tm_hour]);
        adv_info_map.insert(E__MONTH_sign(), MONTH_TEXT[p_tm->tm_mon]);
        adv_info_map.insert(E__WEEK_sign(), WEEKDAY_TEXT[p_tm->tm_wday]);
        adv_info_map.insert(EAMPM_sign(), HOUR_TEXT[p_tm->tm_hour]);
        adv_info_map.insert(EMONTH_sign(), MONTH_TEXT[p_tm->tm_mon]);
        adv_info_map.insert(EWEEK_sign(), WEEKDAY_TEXT[p_tm->tm_wday]);
        STRING_POOL_RETURN(_q_ctx, p_date, SMALL_STR_LEN, "%s%d\xc8\xd5", MONTH_TEXT[p_tm->tm_mon], p_tm->tm_mday);
        adv_info_map.insert(EDATE_sign(), p_date);
        CDEBUG_LOG("add e_date: %lu : %s", EDATE_sign(), p_date);
    }

    return 0;
}

int PaAdrestProcessQueryCtx::generate_device_id_template_map(FinalFieldMap& adv_info_map) {
    PaStyleCtx& style_ctx = _style_ctx;
    std::string& device_id = style_ctx.device_id;
    std::string& md5_device_id = style_ctx.md5_device_id;
    std::string& base64_device_id = style_ctx.base64_device_id;

    ThreadData& td = TD(_q_ctx);
    aspreq_data_t& aspreq = td.aspreq_data;

    // device_id_type
    uint32_t device_id_type = 0;
    if (!base64_device_id.empty()) {
        if (style_ctx.os == pa::dsp::interface::ANDROID) {
            if (g_switches_on(fix_dpa_deviceid_android)) {
                if (td.pa_is_use_oaid) {
                    device_id_type = DEVICE_ID_TYPE_OAID;
                } else {
                    device_id_type = DEVICE_ID_TYPE_IMEI;
                }
            } else {
                if (g_switches_on(dpa_support_oaid) && td.pa_is_only_oaid) {
                    device_id_type = DEVICE_ID_TYPE_OAID;
                } else {
                    device_id_type = DEVICE_ID_TYPE_IMEI;
                }
            }
        } else if (style_ctx.os == pa::dsp::interface::IOS) {
            device_id_type = DEVICE_ID_TYPE_IDFA;
        }
        CDEBUG_LOG("set pa device_id_type[%lu].", device_id_type);
    }
    STRING_POOL_RETURN(_q_ctx, p_device_id, SMALL_STR_LEN, "%u", device_id_type);
    adv_info_map[DEVICE_ID_TYPE_sign()] = p_device_id;

    // idfa + imei, md5 + base64
    STRING_POOL_COPY_RETURN_WITH_LEN(
            _q_ctx, p_base64_device_id, SMALL_STR_LEN,
            base64_device_id.c_str(), base64_device_id.size());
    adv_info_map.insert(DEVICE_ID_sign(), p_base64_device_id);
    if (style_ctx.os == pa::dsp::interface::ANDROID) {
        adv_info_map.insert(IMEI_sign(), p_base64_device_id);
        adv_info_map.insert(IDFA_sign(), "");
        adv_info_map.insert(IMEI_MD5_B64_sign(), p_base64_device_id);
        adv_info_map.insert(IDFA_MD5_B64_sign(), "");
    } else {
        adv_info_map.insert(IDFA_sign(), p_base64_device_id);
        adv_info_map.insert(IMEI_sign(), "");
        adv_info_map.insert(IDFA_MD5_B64_sign(), p_base64_device_id);
        adv_info_map.insert(IMEI_MD5_B64_sign(), "");
    }

    // idfa + imei, md5
    if (style_ctx.os == pa::dsp::interface::ANDROID) {
        StringToLowerASCII(&md5_device_id);
        STRING_POOL_COPY_RETURN_WITH_LEN(
                _q_ctx, p_md5_device_id, SMALL_STR_LEN,
                md5_device_id.c_str(), md5_device_id.size());
        adv_info_map.insert(IMEI_MD5_sign(), p_md5_device_id);
        StringToUpperASCII(&md5_device_id);
        STRING_POOL_COPY_RETURN_WITH_LEN(
                _q_ctx, p_md5_up_device_id, SMALL_STR_LEN,
                md5_device_id.c_str(), md5_device_id.size());
        adv_info_map.insert(IMEI_MD5_UP_sign(), p_md5_up_device_id);

        adv_info_map.insert(IDFA_MD5_sign(), "");
        adv_info_map.insert(IDFA_MD5_UP_sign(), "");
    } else {
        StringToLowerASCII(&md5_device_id);
        STRING_POOL_COPY_RETURN_WITH_LEN(
                _q_ctx, p_md5_device_id, SMALL_STR_LEN,
                md5_device_id.c_str(), md5_device_id.size());
        adv_info_map.insert(IDFA_MD5_sign(), p_md5_device_id);
        StringToUpperASCII(&_style_ctx.md5_device_id);
        STRING_POOL_COPY_RETURN_WITH_LEN(
                _q_ctx, p_md5_up_device_id, SMALL_STR_LEN,
                md5_device_id.c_str(), md5_device_id.size());
        adv_info_map.insert(IDFA_MD5_UP_sign(), p_md5_up_device_id);

        adv_info_map.insert(IMEI_MD5_sign(), "");
        adv_info_map.insert(IMEI_MD5_UP_sign(), "");
    }

    return 0;
}

int PaAdrestProcessQueryCtx::process_one_ad_image(
        im::remix::QueryContext* ctx, advt_data_t& adv) {
    PaIdea* idea = get_idea(adv);
    if (idea == NULL) {
        CWARNING_LOG("failed to get idea for winfo_id[%llu]", adv.winfo_id);
        return -1;
    }
    
    std::unordered_set<uint64_t> image_dedup_set;
    uint32_t flow_type = _style_ctx.flow_type;

    const std::string& image_service = PD()->pa_image_render_conf->service_url();
    for (auto & image_desc : idea->image_field_vec) {
        CDEBUG_LOG("adv[%llu] process image field vec field[%s]",
                adv.idea_id, image_desc.url);
        if (image_desc.url[0] == '\0') {
            CDEBUG_LOG("image_desc.url is empty");
            continue;
        }

        // 图片去重
        CDEBUG_LOG("image dedup set size: %d", image_dedup_set.size());
        uint64_t image_sign = create_sign64(image_desc.url);
        if (image_dedup_set.find(image_sign) != image_dedup_set.end()) {
            adv.set_pastore_invalid(PA_IMAGE_DUPLICATE_FLT_NUM);
            CDEBUG_LOG("image[%s] dedup filtered", image_desc.url);
            return -1;
        } else {
            image_dedup_set.emplace(image_sign);
            CDEBUG_LOG("image[%s] dedup not filtered", image_desc.url);
        }

        base::StringPiece sp = get_domain(image_desc.url);
        feed::feedas::dict::ImageServiceWhitelistDict item;
        if ((Dict::seek<PA_IMAGE_SERVICE_WHITELIST>(sp.as_string().c_str(), &item)
                    == xbuiltin::RESULT_FOUND) && flow_type != TIEBA_FLOW_TYPE) {
            CDEBUG_LOG("%s hit image_service_whitelist_dict, skip pack_one_image", image_desc.url);
            continue; // 对于白名单域名的图片地址，不再进行封装
        }

        // 商品广告竖版横投场景，不做图片的慧图封装
        if (g_switches_on(is_pa_prod_vv2h) && adv.is_pa_prod_vv2h) {
            CDEBUG_LOG("is pa prod vv2h adv, skip image packing");
            continue;
        }

        // 对于已经是image_service的图片地址，不再进行封装，但是需要新增签名
        if (image_service.compare(0, image_service.size(),
                    image_desc.url, image_service.size()) == 0) {
            if (pack_image_url(adv, image_desc) != 0) {
                return -1;
            }
            CDEBUG_LOG("image_desc.url is [%s].", image_desc.url);
            continue;
        }

        // 如果是三图创意广告
        if (idea->mt_requirement->idea_requirement().image_size() == 3) {
            feed::feedas::dict::ImageDhashDict dhash;
            if (Dict::seek<PA_IMAGE_DHASH_DICT>(image_desc.url, &dhash) == xbuiltin::RESULT_FOUND) {
                CDEBUG_LOG("img[%s], dhash1[%lu], dhash2[%lu], dhash3[%lu], dhash4[%lu]",
                        image_desc.url, dhash.dhash1(), dhash.dhash2(), dhash.dhash3(), dhash.dhash4());
                image_desc.dhash[0] = dhash.dhash1();
                image_desc.dhash[1] = dhash.dhash2();
                image_desc.dhash[2] = dhash.dhash3();
                image_desc.dhash[3] = dhash.dhash4();
                image_desc.has_dhash = true;
            }
        }
        
        if (pack_one_image(adv, image_desc) != 0) {
            CDEBUG_LOG("pack_one_image failed for %s", image_desc.url);
            return -1;
        }
        CDEBUG_LOG("image_desc.url is %s", image_desc.url);
    }

    for (auto & image_desc : idea->other_image_field_vec) {
        CDEBUG_LOG("adv[%llu] process other image field vec field[%s]",
                adv.idea_id, image_desc.url);
        if (image_desc.url[0] == '\0') {
            continue;
        }
        base::StringPiece sp = get_domain(image_desc.url);
        feed::feedas::dict::ImageServiceWhitelistDict item;
        if ((Dict::seek<PA_IMAGE_SERVICE_WHITELIST>(sp.as_string().c_str(), &item)
                    == xbuiltin::RESULT_FOUND) && flow_type != TIEBA_FLOW_TYPE) {
            idea->final_field_map[create_sign64(image_desc.key)] = image_desc.url;
            continue; // 对于白名单域名的图片地址，不再进行封装
        }

        // 商品广告竖版横投场景，不做图片的慧图封装
        if (g_switches_on(is_pa_prod_vv2h) && adv.is_pa_prod_vv2h) {
            CDEBUG_LOG("is pa prod vv2h adv, skip image packing");
            continue;
        }

        // 对于已经是image_service的图片地址，不再进行封装，但是需要新增签名
        if (image_service.compare(0, image_service.size(),
                    image_desc.url, image_service.size()) == 0) {
            if (pack_image_url(adv, image_desc) != 0) {
                return -1;
            }
            CDEBUG_LOG("image_desc.url is [%s].", image_desc.url);
            idea->final_field_map[create_sign64(image_desc.key)] = image_desc.url;
            continue;
        }

        if (pack_one_image(adv, image_desc) != 0) {
            return -1;
        }
        CDEBUG_LOG("image_desc.url is [%s].", image_desc.url);
        idea->final_field_map[create_sign64(image_desc.key)] = image_desc.url;
    }
    
    if (adv.is_program_idea) {
        if (process_element_image(adv, idea, 
                    image_service, flow_type) == -1) {
            return -1;
        }
    }

    if (final_select_image(adv, idea) != 0) {
        return -1;
    }

    return 0;
}

int PaAdrestProcessQueryCtx::clear_env() {
    _encoded_text[0] = '\0';
    _ft_param[0] = '\0';
    _image_url[0] = '\0';
    _formated_text.clear();
    _image_param.clear();
    return 0;
}

int PaAdrestProcessQueryCtx::pack_one_image(advt_data_t& adv, PaImageDesc& image_desc) {
    clear_env();

    if (url_escape(image_desc.url, strlen(image_desc.url),
                   _encoded_text, MAX_STR_BUFF_LEN) <= 0) {
        CWARNING_LOG("urlencode final_text [%s] failed", image_desc.url);
        return -1;
    }
    URLUtil::append_attr(_image_param, "src", _encoded_text);

    // 添加图片裁剪参数
    if (image_desc.rz_param[0]  != '\0') {
        URLUtil::append_attr(_image_param, "rz", image_desc.rz_param);
    }

    if (append_float_text(adv, image_desc) != 0) {
        return -1;
    }

    // 添加idea水印
    if (image_desc.watermark_mt[0] != '\0' && strcmp(image_desc.watermark_mt, "0") != 0) {
        URLUtil::append_attr(_image_param, "wm", image_desc.watermark_mt);
    }

    if (pack_image_url_with_param(adv, image_desc) != 0) {
        return -1;
    }

    return 0;
}

int PaAdrestProcessQueryCtx::append_float_text(
        advt_data_t& adv, PaImageDesc& image_desc) {
    // 添加idea文字浮层
    feed::feedas::dict::IdeaFloatTextDict idea_float_text;
    if(Dict::seek<PA_IDEA_FLOAT_TEXT_DICT>(adv.idea_id, &idea_float_text)
            == xbuiltin::RESULT_FOUND && image_desc.float_text[0] != '\0') {
        // final_text不能存在"_"，因为ft各参数用"_"分隔
        base::RemoveChars(image_desc.float_text, "_", &_formated_text);

        if ((int)_formated_text.size() > idea_float_text.text_max_length()) {
            CWARNING_LOG("float text is too long");
            return -1;
        }

        // 文本需要通过urlencode编码传输
        if (url_escape(_formated_text.c_str(), _formated_text.size(),
                       _encoded_text, MAX_STR_BUFF_LEN) <= 0) {
            CWARNING_LOG("urlencode final_text [%s] failed", _formated_text.c_str());
            return -1;
        }

        int len = snprintf(_ft_param, MAX_STR_BUFF_LEN, "%u_%s_%u_%s_%u_%u_%u_%s",
                idea_float_text.position(),
                idea_float_text.backgroud_color().c_str(),
                idea_float_text.backgroud_size(),
                idea_float_text.text_color().c_str(),
                idea_float_text.text_size(),
                idea_float_text.text_align(),
                idea_float_text.text_font(),
                _encoded_text);
        if (len >= MAX_STR_BUFF_LEN) {
            CWARNING_LOG("generate idea float_text [%s] failed", image_desc.float_text);
            return -1;
        }
        URLUtil::append_attr(_image_param, "ft", _ft_param);
    }

    return 0;
}

int PaAdrestProcessQueryCtx::pack_image_url_with_param(
        advt_data_t& adv, PaImageDesc& image_desc) {

    const std::string& image_service = PD()->pa_image_render_conf->service_url();
    const std::string anti_fake = PD()->pa_image_render_conf->anti_fake();

    if (g_switches_on(pa_enable_cmatch_huitu_postfix)) {
        // 根据 cmatch 维度 查询
        feed::feedas::dict::PaCmatchHuituPostfixDict dict_res;
        Dict::seek<PA_CMATCH_HUITU_POSTFIX_DICT>(_style_ctx.cmatch_id, &dict_res);

        if (!dict_res.postfix().empty()) {
            URLUtil::append_attr(_image_param,
                    PD()->pa_image_render_conf->cmatch_cdn_postfix_key().c_str(),
                    dict_res.postfix().c_str());
        }
        CDEBUG_LOG("use cmatch_huitu_postfix_dict");
    }

    // 根据 user_id 维度查询
    feed::feedas::dict::UserCdnPostfixDict user_cdn_postfix; // 不需要关注是否能够查到
    Dict::seek<PA_USER_CDN_POSTFIX_DICT>(adv.user_id, &user_cdn_postfix);

    // 添加MD5校验方式
    if (!user_cdn_postfix.cdn_postfix().empty()) {
        URLUtil::append_attr(_image_param,
                PD()->pa_image_render_conf->user_cdn_postfix_key().c_str(),
                user_cdn_postfix.cdn_postfix().c_str());
    }
    int real_param_size = _image_param.size();
    URLUtil::append_attr(_image_param, "salt", anti_fake.c_str());
    char param_sign[100];
    MDString(param_sign, const_cast<char*>(_image_param.c_str()));
    CharToUpperASCII(param_sign);
    _image_param.resize(real_param_size);

    STRING_PRINT_RETURN(image_desc.url, MAX_FINAL_URL_LEN, "%s/v.%s%s",
                        image_service.c_str(), param_sign, _image_param.c_str());
    return 0;
}

int PaAdrestProcessQueryCtx::pack_image_url(advt_data_t& adv, PaImageDesc& image_desc) {
    const std::string anti_fake = PD()->pa_image_render_conf->anti_fake();

    char * param_pos = strchr(image_desc.url, '?'); // 图片参数部分
    if (param_pos == NULL) {
        CDEBUG_LOG("image_desc url params is null");
        return -1;
    }
    int image_server_size = param_pos - image_desc.url;
    _image_param.assign(param_pos);

    if (g_switches_on(pa_enable_cmatch_huitu_postfix)) {
        // 根据 cmatch 维度 查询
        feed::feedas::dict::PaCmatchHuituPostfixDict dict_res;
        Dict::seek<PA_CMATCH_HUITU_POSTFIX_DICT>(_style_ctx.cmatch_id, &dict_res);

        if (!dict_res.postfix().empty()) {
            URLUtil::append_attr(_image_param,
                    PD()->pa_image_render_conf->cmatch_cdn_postfix_key().c_str(),
                    dict_res.postfix().c_str());
        }
        CDEBUG_LOG("use cmatch_huitu_postfix_dict");
    }

    feed::feedas::dict::UserCdnPostfixDict user_cdn_postfix; // 不需要关注是否能够查到
    Dict::seek<PA_USER_CDN_POSTFIX_DICT>(adv.user_id, &user_cdn_postfix);
    if (!user_cdn_postfix.cdn_postfix().empty()) {
        URLUtil::append_attr(_image_param,
                PD()->pa_image_render_conf->user_cdn_postfix_key().c_str(),
                user_cdn_postfix.cdn_postfix().c_str());
    }

    int real_param_size = _image_param.size();
    URLUtil::append_attr(_image_param, "salt", anti_fake.c_str());
    char param_sign[100]; // 参数签名
    MDString(param_sign, const_cast<char*>(_image_param.c_str()));
    CharToUpperASCII(param_sign);
    _image_param.resize(real_param_size);

    STRING_PRINT_RETURN(param_pos, MAX_FINAL_URL_LEN - image_server_size,
                        "/v.%s%s", param_sign, _image_param.c_str());
    return 0;
}

int PaAdrestProcessQueryCtx::final_select_image(advt_data_t& adv, PaIdea* idea) {
    uint32_t dhash_thres = PD()->pa_image_dedup_conf->dhash_thres();
    
    // 本次所选图片的dhash列表
    int image_vec_size = idea->image_field_vec.size();
    std::vector<const uint64_t*> dhash_vec;
    dhash_vec.reserve(image_vec_size);

    // STORE DIFF POINT
    int mt_image = idea->mt_requirement->is_slide_mt() && adv.is_pa_refactor ?
        adv.product_list.size() : 
        idea->mt_requirement->idea_requirement().image_size();

    if (mt_image > image_vec_size) {
        adv.set_pastore_invalid(PA_IMAGE_TOO_FEW_IMAGE_FLT_NUM);
        CDEBUG_LOG("image too few image filter, mt_image[%d], image_vec_size[%d]",
                mt_image, image_vec_size);
        return -1;
    }

    // 先校验有效性
    for (size_t i = 0; i < mt_image; ++i) {
        CDEBUG_LOG("image dedup check, url[%s]",
                idea->image_field_vec[i].url);
        if (idea->image_field_vec[i].url[0] == '\0') {
            adv.set_pastore_invalid(PA_IMAGE_EMPTY_URL_FLT_NUM);
            CDEBUG_LOG("image empty url");
            return -1;
        }

        if (idea->mt_requirement->is_slide_mt()) {
            // STORE DIFF POINT
            if (adv.is_pa_refactor && idea->image_field_vec[i].product_id.empty()) {
                return -1;
            }
        }

        const uint64_t* dhash = idea->image_field_vec[i].dhash;
        uint32_t sim = 0;
        if (idea->image_field_vec[i].has_dhash
                && insert_same_image(dhash_vec, dhash, dhash_thres, &sim)) {
            CDEBUG_LOG("find sim imaged hash[%u], filtered", sim);
            adv.set_pastore_invalid(PA_IMAGE_DHASH_DEDUP_FLT_NUM);
            return -1;
        }
        if (idea->image_field_vec[i].has_dhash) {
            dhash_vec.emplace_back(dhash);
        }
    }

    if (!idea->mt_requirement->is_slide_mt()) {
        for (size_t i = 0; i < mt_image; ++i) {
            idea->final_field_map[CONSTANT::idea_image_sign(i + 1)]
                = idea->image_field_vec[i].url;
            CDEBUG_LOG("idea final field map: [key:%s][value:%s]",
                    idea->image_field_vec[i].key, idea->image_field_vec[i].url);
        }
    } else { // 橱窗样式使用新的渲染模板
        if (render_slide_pic_tmpl(adv, idea, mt_image) != 0) {
            return -1;
        }
    }

    return 0;
}

int PaAdrestProcessQueryCtx::render_slide_pic_tmpl(advt_data_t& adv, PaIdea* idea, int mt_image) {
    // STORE DIFF POINT
    if (adv.is_store_refactor) {
        return 0;
    }
    RESOURCE_POOL_CREATE_ARRAY_RETURN(_q_ctx, 
            p_pic_tmpl, char, MAX_FINAL_MT_CONTENT_LEN);
    int copy_len = 0;
    for (size_t i = 0; i < mt_image && i < idea->image_field_vec.size(); ++i) {
        _slide_pic_field_map.clear();
        _slide_pic_field_map[IDEA_IMAGE_KEY_SIGN] = idea->image_field_vec[i].url;
        _slide_pic_field_map[INNER_PRODUCT_ID_sign()] = idea->image_field_vec[i].product_id.c_str();
        _slide_pic_field_map[IDEA_IMAGE_TERGET_URL_SIGN] = idea->image_field_vec[i].target_url;
        _slide_pic_field_map[IDEA_IMAGE_TEXT_SIGN] = idea->image_field_vec[i].text;
        _slide_pic_field_map[IDEA_IMAGE_TEXT_2_SIGN] = idea->image_field_vec[i].text_2;
        _slide_pic_field_map[imgNaUrl_sign()] = idea->image_field_vec[i].na_url;
        int len = get_renderer().render(
                    idea->mt_requirement->idea_requirement().pic_item_tmpl().c_str(),
                    p_pic_tmpl + copy_len, MAX_FINAL_MT_CONTENT_LEN - copy_len,
                    PRODUCT_TEPL_START_WITH, PRODUCT_TEPL_END_WITH,
                    _slide_pic_field_map, Renderer::JSON_ESCAPE);
        if (len < 0) {
            adv.set_pastore_invalid(PA_RENDER_IMAGE_FAILED_FLT_NUM,
                               "Render failed[item:%s][code:%u]",
                               get_renderer().get_error_item().c_str(),
                               get_renderer().get_error_code());
            CWARNING_LOG("%s", adv.filter_message.c_str());
            return -1;
        }
        copy_len += len;
        if (i != mt_image - 1) { // 需要加上,分隔符
            if (copy_len >= MAX_FINAL_MT_CONTENT_LEN - 1) {
                return -1; // 超长
            }
            p_pic_tmpl[copy_len++] = ',';
        }
    }
    idea->final_field_map[PIC_ITEM_LIST_sign()] = p_pic_tmpl;
    CDEBUG_LOG("insert into fianl field, key[%s], value[%s]", "PIC_ITEM_LIST", p_pic_tmpl);

    return 0;
}

const char* PaAdrestProcessQueryCtx::prepare_mt_content(advt_data_t& adv) {
    uint64_t mt_id = adv.pa_mt_id;

    // STORE DIFF POINT
    // 活动类创意mt content直接来自feedbs
    if (adv.ad_type != pa::dsp::interface::PRODUCT_CREATIVE
            && adv.ad_type != pa::dsp::interface::STORE_CREATIVE) {
        return adv.mt_json;
    } else {
        if (!adv.pa_idea_info.zhitou_url.empty()) {
            feed::feedas::dict::BesApkDownloadZhitouMtTrans mt_trans;
            if (Dict::seek<PA_BES_APK_DOWNLOAD_ZHITOU_MT_TRANS>(mt_id, &mt_trans) 
                    == xbuiltin::RESULT_FOUND) {
                CDEBUG_LOG("ori_mt_id[%lu] trans to new_mt_id[%lu]", mt_id, mt_trans.new_mt_id());
                mt_id = mt_trans.new_mt_id();
            }
        }
        // 2021.06.29 判断是否为竖版横投二期广告样式(521, 523), 以及是否为配置的流量(545, 640, 588等)
        if (g_switches_on(is_pa_prod_vv2h) && adv.is_pa_prod_vv2h) {
            int ret = trans_pa_prod_vv2h_mt(adv);
            if (ret != 0) {
                CDEBUG_LOG("faile to trans vv2h");
                adv.set_pastore_invalid(PA_RENDER_VV2H_FAILED_FLT_NUM);
            } else {
                mt_id = adv.pa_mt_id;
                CDEBUG_LOG("after vv2h trans, mt_id[%lu]", mt_id);
            }
        }
        // 从mt配置中获取mt content
        const char* mt_content = _mt_conf->get_mt_content(mt_id);
        return mt_content;
    }

    return NULL;
}

// 竖版横投二期mt转换， 521 -> 621, 523 -> 623
int PaAdrestProcessQueryCtx::trans_pa_prod_vv2h_mt(advt_data_t& adv) {
    PaIdea* idea = get_idea(adv);
    if (idea == NULL) {
        CWARNING_LOG("failed to get idea for winfo_id[%llu]", adv.winfo_id);
        return -1;
    }
    // 底图模板第一个位置的文本
    const char* bottom_pic_template_first_pos = "";
    // 底图模板第二个位置的文本
    const char* bottom_pic_template_second_pos = "";
    // 底图模板第三个位置的文本
    const char* bottom_pic_template_third_pos = "";
    const char* bottom_pic_template_third_pos_enc = "";
    if (adv.pa_mt_id == MT_VERTICAL_VIDEO) {
        bottom_pic_template_second_pos = PD()->pa_mt_trans_conf->pa_prod_vv2h_second_pos_mt521().c_str();
        bottom_pic_template_third_pos = PD()->pa_mt_trans_conf->pa_prod_vv2h_third_pos_mt521().c_str();
        bottom_pic_template_third_pos_enc = CHA_KAN_XIANG_QING_ENC;
        adv.pa_mt_id = MT_PA_PROD_VV2H;
        CDEBUG_LOG("vertical video mt trans to horizon, mtid[%lu]", adv.pa_mt_id);
    } else if (adv.pa_mt_id == MT_HORIZONTAL_VIDEO) {
        bottom_pic_template_second_pos = PD()->pa_mt_trans_conf->pa_prod_vv2h_second_pos_mt523().c_str();
        bottom_pic_template_third_pos = PD()->pa_mt_trans_conf->pa_prod_vv2h_third_pos_mt523().c_str();
        bottom_pic_template_third_pos_enc = LI_JI_XIA_ZAI_ENC;
        adv.pa_mt_id = MT_PA_PROD_VV2H_DOWNLOAD;
        CDEBUG_LOG("vertical video mt trans to horizon, mtid[%lu]", adv.pa_mt_id);
    } else {
        CDEBUG_LOG("not target mt for vertical video trans to horizon, mtid[%lu]", adv.pa_mt_id);
        return -1;
    }
    
    // 添加horizontalCover, videoUrl,  poster, bottomPicture到final_field_map中
    // 1. 横版封面 horizontalCover
    const char** horizontalCover = idea->final_field_map.seek(horizontalCover_sign());
    const char* final_horizon_cover = "";
    if (NULL != horizontalCover) {
        final_horizon_cover = *horizontalCover;
    }
    if (!horizontalCover || !*horizontalCover 
            || (*horizontalCover)[0] == '\0') {
        CDEBUG_LOG("can not find horizontalCover in final_field_map");
        if (!idea->horizontal_poster.empty()) {
            STRING_POOL_RETURN(_q_ctx, p_horizontal_poster, 
                    MAX_FINAL_URL_LEN, "%s", idea->horizontal_poster.c_str());
            idea->final_field_map.insert(horizontalCover_sign(), p_horizontal_poster);
            final_horizon_cover = p_horizontal_poster;
            CDEBUG_LOG("replace horizontal_poster[%s] with custom data", p_horizontal_poster);
        } else {
            CDEBUG_LOG("no valid horizontalCover to trans, skip");
            return -1;
        }
    }
    CDEBUG_LOG("vv2h horizontalCover[%s]", final_horizon_cover);
    // 2. 竖版视频 videoUrl
    const char** ptr = idea->final_field_map.seek(IDEA_VIDEO_KEY_SIGN);
    const char* final_video_url = "";
    if (NULL != ptr) {
        final_video_url = *ptr;
    }
    if (!ptr || !*ptr || (*ptr)[0] == '\0') {
        CDEBUG_LOG("can not find videoUrl in final_field_map");
        if (!idea->vertical_video.empty()) {
            STRING_POOL_RETURN(_q_ctx, p_vertical_video, 
                    MAX_FINAL_URL_LEN, "%s", idea->vertical_video.c_str());
            idea->final_field_map.insert(IDEA_VIDEO_KEY_SIGN, p_vertical_video);
            final_video_url = p_vertical_video;
            CDEBUG_LOG("replace videoUrl[%s] with custom data", p_vertical_video);
        } else {
            CDEBUG_LOG("no valid videoUrl to trans, skip");
            return -1;
        }
    }
    CDEBUG_LOG("vv2h videoUrl[%s]", final_video_url);
    // 3. 竖版封面 poster
    const char** vertical_poster = idea->final_field_map.seek(VIDEO_POSTER_KEY_SIGN);
    const char*  final_vertical_poster = "";
    if (NULL != vertical_poster) {
        final_vertical_poster = *vertical_poster;
    }
    if (!vertical_poster || !*vertical_poster || (*vertical_poster)[0] == '\0') {
        CDEBUG_LOG("can not find poster in final_field_map");
        if (!idea->vertical_poster.empty()) {
            STRING_POOL_RETURN(_q_ctx, p_vertical_poster, 
                    MAX_FINAL_URL_LEN, "%s", idea->vertical_poster.c_str());
            idea->final_field_map.insert(VIDEO_POSTER_KEY_SIGN, p_vertical_poster);
            final_vertical_poster = p_vertical_poster;
            CDEBUG_LOG("replace poster[%s] with custom data", p_vertical_poster);
        } else {
            CDEBUG_LOG("no valid poster to trans, skip");
            return -1;
        }
    }
    // 如果竖版图片已经是huitu url，无法再次转化为底图
    if (strstr(final_vertical_poster, PD()->pa_adrest_conf->huitu_base_url().c_str()) != NULL) {
        CWARNING_LOG("dpa product vv2h failed, poster url with huitu template, ideaid[%lu]",
                idea->idea_id);
        return -1;
    }
    CDEBUG_LOG("vv2h poster[%s]", final_vertical_poster);
    // 4. 横版底图 bottomPicture
    /* 示例：https://paimgcdn-feed.baidu.com/huitu?
            tpl=sbb/huitu/7951_0.zip&
            image1=http://su.bcebos.com/dsp-image/4479344496.png&
            first=Gucci&
            second=点击查看详情&
            third=查看详情&
            enc=utf-8
    */
    ptr = idea->final_field_map.seek(bottomPicture_sign());
    if (!ptr || !*ptr || (*ptr)[0] == '\0') {
        CDEBUG_LOG("can not find bottomPicture in final_field_map");
        std::string brand = adv.brand;
        uint64_t desc_sign = create_sign64(
                idea->mt_requirement->idea_requirement().desc_key().c_str());
        ptr = idea->final_field_map.seek(desc_sign);
        if (ptr && *ptr && *ptr != "") {
            brand = *ptr;
            CDEBUG_LOG("use brand from product, brand[%s]", brand.c_str());
        }
        if (!brand.empty()) {
            bottom_pic_template_first_pos = brand.c_str();
        }
        CDEBUG_LOG("bottom picture with video_text1[%s], video_text2[%s]", 
                idea->video_text1.c_str(),
                idea->video_text2.c_str());
        if (!idea->video_text1.empty()) {
            bottom_pic_template_first_pos = idea->video_text1.c_str();
        }
        if (!idea->video_text2.empty()) {
            bottom_pic_template_second_pos = idea->video_text2.c_str();
        }
        CDEBUG_LOG("final dpa bottom_pic_template_first_pos[%s], bottom_pic_template_second_pos[%s], brand[%s]",
                bottom_pic_template_first_pos,
                bottom_pic_template_second_pos,
                brand);
        const std::string& image_service_huitu = PD()->pa_image_render_conf->service_url_huitu();
        const std::string& pa_prod_vv2h_tpl = PD()->pa_mt_trans_conf->pa_prod_vv2h_tpl();
        const std::string& pa_v2h_pic_auto_base_url = PD()->pa_mt_trans_conf->pa_v2h_pic_auto_base_url();
        const std::string& pa_bottom_template = PD()->pa_mt_trans_conf->pa_bottom_template();
        const int& pa_v2h_title_trunc_length = PD()->pa_mt_trans_conf->pa_v2h_title_trunc_length();
        const std::string& pa_prod_vv2h_enc = PD()->pa_mt_trans_conf->pa_prod_vv2h_enc();
        const std::string& anti_fake = PD()->pa_image_render_conf->anti_fake();
        CDEBUG_LOG("pre assemble bottomPicture, brand[%s], image_service_huitu[%s], "
                "bottom_pic_template_second_pos[%s], bottom_pic_template_third_pos[%s], "
                "pa_prod_vv2h_tpl[%s], pa_prod_vv2h_enc[%s]",
                bottom_pic_template_first_pos, 
                image_service_huitu.c_str(),
                bottom_pic_template_second_pos,
                bottom_pic_template_third_pos,
                pa_prod_vv2h_tpl.c_str(),
                pa_prod_vv2h_enc.c_str());
        if (bottom_pic_template_first_pos[0] == '\0' ||
                image_service_huitu.empty() ||
                bottom_pic_template_second_pos[0] == '\0' ||
                bottom_pic_template_third_pos[0] == '\0' ||
                pa_prod_vv2h_tpl.empty() ||
                pa_prod_vv2h_enc.empty()) {
            CDEBUG_LOG("not all field valid for vertical video mt trans");
            return -1;
        }
        std::string image_url_concat = genetrate_v2h_auto_pic(
                pa_v2h_pic_auto_base_url,
                bottom_pic_template_second_pos,
                bottom_pic_template_first_pos,
                bottom_pic_template_third_pos_enc,
                pa_bottom_template,
                final_vertical_poster,
                pa_v2h_title_trunc_length
        );

        STRING_POOL_RETURN(_q_ctx, p_bottomPicture, MAX_FINAL_URL_LEN, "%s", image_url_concat.c_str());
        idea->final_field_map.insert(bottomPicture_sign(), p_bottomPicture);
        idea->bottom_picture = p_bottomPicture;
        CDEBUG_LOG("final bottomPicture[%s]", idea->bottom_picture.c_str());
    } else {
        // 正常情况下是没有底图的
        CDEBUG_LOG("find bottomPicture[%s] in final_field_map, error", *ptr);
        return -1;
    }

    return 0;
}

int PaAdrestProcessQueryCtx::pa_cmatch_apptu_category_filter(im::remix::QueryContext* q_ctx,
    advt_data_t& adv, FinalFieldMap product_map) {
        // 获取app_sid和tu
        ThreadData& td = TD(q_ctx);
        const char* app_sid = td.aspreq_data.chargelog[0].app_sid;
        const char* tu = td.aspreq_data.chargelog[0].tu;
        if (app_sid != NULL && tu != NULL && app_sid[0] != '\0' && tu[0] != '\0'){
            // 获取词典和category方便后续判断,允许部分类目为空,增加灵活性
            const char** cate_filter_str = product_map.seek(CATEGORY_KEY_SIGN);
            const static char* EMPTY_CATE = "";
            const char* key_filter_cate = (cate_filter_str == nullptr) ? EMPTY_CATE : *cate_filter_str;
            
            // 词典查找过滤--用0表示通配appsid或者tu
            feed::feedas::dict::PaCategoryFiterDict pa_cate_dict;
            if ((xbuiltin::RESULT_FOUND ==
            Dict::seek<PA_CATEGORY_FITER_DICT>(_style_ctx.cmatch_id, app_sid, key_filter_cate, &pa_cate_dict)) || 
            (xbuiltin::RESULT_FOUND == 
            Dict::seek<PA_CATEGORY_FITER_DICT>(_style_ctx.cmatch_id, tu, key_filter_cate, &pa_cate_dict)) ) {
                CDEBUG_LOG("cmatch_id [%u] match category [%s] filter.", _style_ctx.cmatch_id, key_filter_cate);
                adv.set_pastore_invalid(PA_CMATCH_APPTU_CATEGORY_FLT_NUM);
                return -1;
            } else {
                CDEBUG_LOG("cmatch_id [%u] not match category [%s] filter.", _style_ctx.cmatch_id, key_filter_cate);
                return 0;
            }
        } else {
            CDEBUG_LOG("app_sid and tu is null and not use cmatch_apptu_category_filter");
            return 0;
        }
}

int PaAdrestProcessQueryCtx::process_one_ad_content(
        im::remix::QueryContext* ctx, advt_data_t& adv) {
    bsl::ResourcePool* resource_pool = (FLAGS_besas_enable_main_sf) ? im::GlobalMempool::instance()->create_ex<bsl::ResourcePool>() : REQ_RP(_q_ctx);
    PaIdea* idea = get_idea(adv);
    if (idea == NULL) {
        CWARNING_LOG("adv failed to get idea for winfo_id[%llu]", adv.winfo_id);
        adv.set_pastore_invalid(PA_UNKNOWN_FLT_NUM);
        return -1;
    }
    
    if (adv.is_program_idea) {
        select_one_element_for_idea(adv, idea);
    }
    
    // 准备数据，查找mt对应的模板content，待填充
    const char* mt_content = NULL;
    mt_content = prepare_mt_content(adv);
    CDEBUG_LOG("selected mt_content: %s", mt_content);
    if (mt_content == NULL) {
        CWARNING_LOG("adv[%llu] prepare mt content failed.", adv.winfo_id);
        adv.set_pastore_invalid(PA_RENDER_FAILED_FLT_NUM);
        return -1;
    }

    title_check_replace(adv, idea);

    pa::dsp::utility::FeedCMatch cmatch_id = 
        static_cast<pa::dsp::utility::FeedCMatch>(_style_ctx.cmatch_id);
    if (adv.ad_type != pa::dsp::interface::PRODUCT_CREATIVE
            && adv.ad_type != pa::dsp::interface::STORE_CREATIVE) {
        // 活动计划仅支持{{}}模板
        std::unordered_map<uint64_t, std::string>* white_map = NULL;
        white_map = &_naurl_white_template_map;
        if (get_renderer().render(mt_content,
                    idea->final_mt_content, MAX_FINAL_MT_CONTENT_LEN,
                    NOT_PRODUCT_TEPL_START_WITH, NOT_PRODUCT_TEPL_END_WITH,
                    idea->final_field_map,
                    Renderer::NO_ESCAPE, white_map) < 0) {
            adv.set_pastore_invalid(PA_RENDER_FAILED_FLT_NUM,
                               "Render failed[item:%s][code:%u]",
                               get_renderer().get_error_item().c_str(),
                               get_renderer().get_error_code());
            CWARNING_LOG("%s", adv.filter_message.c_str());
            return -1;
        }
    } else {
        // 设置叠加mt列表
        // 目前只支持商品单元
        parse_attached_style_list(resource_pool, adv, idea);

        // 商品广告IDEA级别模板支持{}、{{}}、${}，但是MT级别模板仅支持${}
        // 替换之前需要进行json转义
        if (get_renderer().render(mt_content,
                    idea->final_mt_content, MAX_FINAL_MT_CONTENT_LEN,
                    PRODUCT_TEPL_START_WITH, PRODUCT_TEPL_END_WITH,
                    idea->final_field_map,
                    Renderer::JSON_ESCAPE) < 0) {
            adv.set_pastore_invalid(PA_RENDER_FAILED_FLT_NUM,
                               "Render failed[item:%s][code:%u]",
                               get_renderer().get_error_item().c_str(),
                               get_renderer().get_error_code());
            CWARNING_LOG("%s", adv.filter_message.c_str());
            return -1;
        }
    }

    // 活动计划仅支持{{}}模板
    if (adv.ad_type != pa::dsp::interface::PRODUCT_CREATIVE
            && adv.ad_type != pa::dsp::interface::STORE_CREATIVE) {
        strncpy(idea->final_desc, adv.desc1.c_str(), MAX_DESC_TITLE_LEN - 1);
        idea->final_show_url[0] = '\0';

        if (get_renderer().render(adv.title.c_str(),
                    idea->final_title, MAX_DESC_TITLE_LEN,
                    NOT_PRODUCT_TEPL_START_WITH, NOT_PRODUCT_TEPL_END_WITH,
                    idea->final_field_map,
                    Renderer::NO_ESCAPE) < 0) {
            adv.set_pastore_invalid(PA_RENDER_FAILED_FLT_NUM,
                               "Render failed[item:%s][code:%u]",
                                get_renderer().get_error_item().c_str(),
                                get_renderer().get_error_code());
            CWARNING_LOG("%s", adv.filter_message.c_str());
            return -1;
        }

        std::unordered_map<uint64_t, std::string>* clk_url_white_map = NULL;
        clk_url_white_map = &_target_url_white_template_map;
        if (get_renderer().render(adv.target_url,
                    idea->final_click_url, MAX_FINAL_URL_LEN,
                    NOT_PRODUCT_TEPL_START_WITH, NOT_PRODUCT_TEPL_END_WITH,
                    idea->final_field_map,
                    Renderer::NO_ESCAPE, clk_url_white_map) < 0) {
            adv.set_pastore_invalid(PA_RENDER_FAILED_FLT_NUM,
                               "Render failed[item:%s][code:%u]",
                               get_renderer().get_error_item().c_str(),
                               get_renderer().get_error_code());
            CWARNING_LOG("%s", adv.filter_message.c_str());
            return -1;
        }
        
        idea->final_show_url[0] = '\0';
    } else {
        // 商品广告这些字段需要从mt_requirement里获取
        uint64_t desc_sign = create_sign64(
                idea->mt_requirement->idea_requirement().desc_key().c_str());
        uint64_t title_sign = create_sign64(
                idea->mt_requirement->idea_requirement().title_key().c_str());
        uint64_t click_url_sign = create_sign64(
                idea->mt_requirement->idea_requirement().click_url_key().c_str());

        const char** ptr = idea->final_field_map.seek(desc_sign);
        if (!ptr || !*ptr) {
            CWARNING_LOG("cant find desc");
            return -1;
        }
        strncpy(idea->final_desc, *ptr, MAX_DESC_TITLE_LEN - 1);

        ptr = idea->final_field_map.seek(title_sign);
        if (!ptr || !*ptr) {
            CWARNING_LOG("cant find title");
            return -1;
        }
        strncpy(idea->final_title, *ptr, MAX_DESC_TITLE_LEN - 1);

        ptr = idea->final_field_map.seek(click_url_sign);
        if (!ptr || !*ptr) {
            CWARNING_LOG("cant find click url");
            return -1;
        }
        int url_len = strlen(*ptr);
        if (url_len >= MAX_FINAL_URL_LEN) {
            CWARNING_LOG("click_url is too long");
            return -1;
        }
        memcpy(idea->final_click_url, *ptr, url_len);
        idea->final_click_url[url_len] = '\0';
        idea->final_show_url[0] = '\0';
    }
       
    if (adv.is_program_idea) {
        // 元素维度过滤
        element_filter_after_render(adv, idea);
    } else {
        // 普通创意过滤
        // title黑名单
        if (!g_switches_on(close_pa_title_blackwords)) {
            bool is_blackwords_hit_filter = 
                    get_title_blackwords_trie()->is_match(idea->final_title);
            if (is_blackwords_hit_filter) {
                CWARNING_LOG("adv[%llu] title match blackwords.", adv.winfo_id);
                adv.set_pastore_invalid(PA_TITLE_MATCH_BLACKWORDS_FLT_NUM);
                return -1;
            }
        } else {
            CDEBUG_LOG("skip pa title blackwords");
        }
        // 视频时长大小
        bool is_video_duration_capacity_filter = 
                video_duration_capacity_filter_new(
                        adv, idea, idea->mt_requirement,
                        idea->final_field_map, idea->idea_id);
        if (is_video_duration_capacity_filter) {
            CWARNING_LOG("adv[%llu] filtered by video duration capacity", adv.winfo_id);
            adv.set_pastore_invalid(PA_RENDER_VIDEO_DURATION_FLT_NUM);
            return -1;
        }

        // category黑名单过滤
        if (g_switches_on(enable_pa_category_filter) && 0 != 
        pa_cmatch_apptu_category_filter(ctx, adv, idea->final_field_map)) {
            CDEBUG_LOG("adv[%llu] filtered by pa_cmatch_apptu_category", adv.winfo_id);
            adv.set_pastore_invalid(PA_CMATCH_APPTU_CATEGORY_FLT_NUM);
            return -1;  
        }
    }

    return 0;
}

void PaAdrestProcessQueryCtx::parse_attached_style_list(
        bsl::ResourcePool* resource_pool, advt_data_t& adv, PaIdea* idea) {
    if (resource_pool == NULL) {
        CWARNING_LOG("resource pool is NULL");
        return;
    }
    
    // STORE DIFF POINT
    if (adv.is_pa_refactor) {
        try {
            const char** ptr = idea->final_field_map.seek(ATTACHED_STYLE_KEY_SIGN);
            if (ptr && *ptr) {
                bsl::var::JsonDeserializer jd(*resource_pool);
                bsl::var::JsonSerializer js;
                bsl::AutoBuffer buffer;

                const bsl::var::IVar & attached_styles = jd.deserialize(*ptr);
                // 接口上支持多个叠加mt,所以这里是数组
                if (!attached_styles.is_null() && attached_styles.is_array()) {
                    for (uint32_t idx = 0; idx < attached_styles.size(); ++idx) {
                        PaAttachedStyle tmp_attached_style;
                        uint64_t mt_id = 0;
                        const bsl::var::IVar & attached_style =
                            attached_styles[idx];
                        if (!attached_style.get("pluginType").is_null() &&
                            attached_style.get("pluginType").is_number()) {
                            mt_id = attached_style["pluginType"].to_uint64();
                        }

                        if (mt_id != 0) {
                            // 叠加mt黑名单
                            if (_style_ctx.original_filter_mts.count(mt_id) > 0) {
                                CDEBUG_LOG("mt_id:%lu hit filter mts", mt_id);
                                continue;
                            }

                            buffer.clear();
                            js.serialize(attached_style, buffer);
                            tmp_attached_style.mt_id = mt_id;
                            tmp_attached_style.mt_json = buffer.c_str();
                            idea->attached_style_list.emplace_back(tmp_attached_style);
                            CDEBUG_LOG("add one attached_style, mt_id:%ld, mt_json:%s",
                                tmp_attached_style.mt_id, tmp_attached_style.mt_json.c_str());
                        }
                    }

                    // mt组件黑名单清空attached_style_list
                    auto * mt_requirement = _mt_conf->get_mt_requirement(adv.pa_mt_id);
                    if (mt_requirement && _style_ctx.comp_mt_sign_blacklist.size() > 0) {
                        static const auto get_mt_id = [](PaAttachedStyle& attached_style) {
                            return static_cast<uint64_t>(attached_style.mt_id);
                        };
                        uint64_t outer_mt_id = mt_requirement->feedas_mt_id();
                        uint64_t sign = _style_ctx.get_comp_mt_sign(outer_mt_id,
                                idea->attached_style_list, get_mt_id);
                        if (_style_ctx.comp_mt_sign_blacklist.find(sign) !=
                                _style_ctx.comp_mt_sign_blacklist.end()) {
                            idea->attached_style_list.clear();
                            CDEBUG_LOG("clear attacked style list, idea[%llu], sign[%llu]",
                                    idea->idea_id, sign);
                        }
                    }

                }
            }
        } catch (const bsl::Exception & e) {
            CWARNING_LOG("bsl exception:%s", e.what());
        } catch (const std::exception & e) {
            CWARNING_LOG("std exception:%s", e.what());
        } catch (...) {
            CWARNING_LOG("other exception");
        }
    } else {
        for (auto &comp_mt_render_info : CompMtRenderInfoList::instance()) {
            const char **mt_json = idea->final_field_map.seek(comp_mt_render_info.render_key_sign());
            if (mt_json && *mt_json) {
                idea->attached_style_list.emplace_back(
                        comp_mt_render_info.mt_id(), *mt_json);
                CDEBUG_LOG("add attached style list, mt_id[%llu], json[%s]",
                        comp_mt_render_info.mt_id(), *mt_json);
            }
        }

        // mt组件黑名单清空attached_style_list（当前只支持单组件）
        // TODO：支持多组件后，需考虑在尽可能保留更优的组件的情况下，干掉其他组件，实现相对复杂
        auto *mt_requirement = _mt_conf->get_mt_requirement(adv.pa_mt_id);
        if (mt_requirement &&
                _style_ctx.comp_mt_sign_blacklist.size() > 0) {
            uint64_t outer_mt_id = mt_requirement->feedas_mt_id();
            static const auto get_mt_id = [](PaAttachedStyle& attached_style) {
                return static_cast<uint64_t>(attached_style.mt_id);
            };
            uint64_t sign = _style_ctx.get_comp_mt_sign(outer_mt_id,
                    idea->attached_style_list, get_mt_id);
            if (_style_ctx.comp_mt_sign_blacklist.find(sign) !=
                    _style_ctx.comp_mt_sign_blacklist.end()) {
                idea->attached_style_list.clear();
                CDEBUG_LOG("clear attacked style list, idea[%llu], sign[%llu]",
                    idea->idea_id, sign);
            }
        }
    }
}

void PaAdrestProcessQueryCtx::video_duration_capacity_filter(
        advt_data_t& adv, PaIdea* idea) {
    if (NULL == idea) {
        CDEBUG_LOG("p_adv is NULL");
        return;
    }

    uint64_t idea_id = idea->idea_id;
    if (!idea->mt_requirement->is_video_mt()) {
        CDEBUG_LOG("idea[%llu] is not video mt", idea_id);
        return;
    }
    CDEBUG_LOG("filtering video duration capacity for idea[%llu]", idea_id);

    uint64_t cmatch_id = _style_ctx.cmatch_id;
    uint32_t max_duration = _style_ctx.max_duration;
    uint32_t max_capacity = _style_ctx.max_capacity;
    CDEBUG_LOG("video max duration and capacity for idea[%llu] in cmatch[%lu] is [%u] [%u]",
            idea_id, cmatch_id, max_duration, max_capacity);

    uint32_t video_duration = 0;
    const char** ptr_d = idea->final_field_map.seek(duration_sign());
    if (!ptr_d || !*ptr_d) {
        CDEBUG_LOG("idea[%llu] do not have video duration key", idea_id);
    } else {
        if (!g_switches_on(enable_pa_adrest_cast_exception_catch)) {
            video_duration = boost::lexical_cast<uint32_t>(*ptr_d);
        } else {
            try {
                video_duration = boost::lexical_cast<uint32_t>(*ptr_d);
            } catch (const boost::bad_lexical_cast &e) {
                CWARNING_LOG("invalid video duration[%s], exception: %s", *ptr_d, e.what());
                adv.set_pastore_invalid(PA_RENDER_VIDEO_DURATION_FLT_NUM);
                return;
            }
        }
    }
    idea->video_duration = video_duration;
    if (video_duration != 0 && max_duration != 0 && video_duration > max_duration) {
        CDEBUG_LOG("video duration[%u] exceeded maximum duration[%u] for cmatch[%lu], adv filtered",
                video_duration, max_duration, cmatch_id);
        adv.set_pastore_invalid(PA_RENDER_VIDEO_DURATION_FLT_NUM);
    }

    // 视频默认capacity估算：默认码率*时长*单位转换乘数
    // 针对没有下发capacity的视频（合成视频的情况）
    uint32_t video_capacity = video_duration * VIDEO_DEFAULT_FILE_SIZE_RATE * VIDEO_FILE_SIZE_CONVERT_MULTIPLE;
    const char** ptr_c = idea->final_field_map.seek(capacity_sign());
    if (!ptr_c || !*ptr_c) {
        CDEBUG_LOG("idea[%llu] do not have video capacity key", idea_id);
    } else {
        if (!g_switches_on(enable_pa_adrest_cast_exception_catch)) {
            video_capacity = boost::lexical_cast<uint32_t>(*ptr_c);
        } else {    
            try {
                video_capacity = boost::lexical_cast<uint32_t>(*ptr_c);
            } catch (const boost::bad_lexical_cast &e) {
                CFATAL_LOG("invalid video capacity[%s], exception: %s", *ptr_c, e.what());
                adv.set_pastore_invalid(PA_RENDER_VIDEO_DURATION_FLT_NUM);
                return;
            }
        }
    }
    // 业务端及词典配置视频文件大小单位为byte, feedas要求返回单位为KB
    idea->video_capacity = video_capacity / VIDEO_FILE_SIZE_CONVERT_MULTIPLE;
    if (video_capacity != 0 && max_capacity != 0 && video_capacity > max_capacity) {
        CDEBUG_LOG("video capacity[%u] exceeded maximum capacity[%u] for cmatch[%lu], adv filtered",
                video_capacity, max_capacity, cmatch_id);
        adv.set_pastore_invalid(PA_RENDER_VIDEO_DURATION_FLT_NUM);
    }
    return;
}

int PaAdrestProcessQueryCtx::select_one_element_for_idea(advt_data_t& adv, PaIdea* idea) {
    // title选择第一个
    for (auto & element : idea->program_element_item_list) {
        if (element.is_title_element()) {
            for (auto& field : element.content_after_render_map) {
                idea->final_field_map.insert(field.first, field.second);
                CDEBUG_LOG("select title, first:%llu, second:%s, title_sign", field.first, field.second);
            }
            break;
        }
    }
    // mt选择优先级：大图>小图>三图>视频
    // 大图
    for (auto & element : idea->program_element_item_list) {
        if ((element.element_mt_id == MT_1_1_LARGE) ||
            (element.element_mt_id == MT_1_1_LARGE_IOS_DOWNLOAD) ||
            (element.element_mt_id == MT_1_1_LARGE_ANDROID_DOWNLOAD)) {
            adv.pa_mt_id = element.element_mt_id;
            for (auto& field : element.content_after_render_map) {
                idea->final_field_map.insert(field.first, field.second);
                CDEBUG_LOG("select large pic, first:%llu, second:%s", field.first, field.second);
            }

            return 0;
        }
    }
    
    // 小图
    for (auto & element: idea->program_element_item_list) {
        if ((element.element_mt_id == MT_1_1) ||
            (element.element_mt_id == MT_1_1_IOS_DOWNLOAD) ||
            (element.element_mt_id == MT_1_1_ANDROID_DOWNLOAD)) {
            adv.pa_mt_id = element.element_mt_id;
            for (auto & field : element.content_after_render_map) {
                idea->final_field_map.insert(field.first, field.second);
                CDEBUG_LOG("select one pic, first:%llu, second:%s", field.first, field.second);
            }

            return 0;
        }
    }

    // 三图
    for (auto & element : idea->program_element_item_list) {
        if ((element.element_mt_id == MT_1_3) ||
            (element.element_mt_id == MT_1_3_IOS_DOWNLOAD) ||
            (element.element_mt_id == MT_1_3_ANDROID_DOWNLOAD)) {
            adv.pa_mt_id = element.element_mt_id;
            for (auto & field : element.content_after_render_map) {
                idea->final_field_map.insert(field.first, field.second);
                CDEBUG_LOG("select 3 pic, first:%llu, second:%s", field.first, field.second);
            }
            return 0;
        }
    }

    // 视频和其他非title元素
    for (auto & element : idea->program_element_item_list) {
        if (element.is_title_element()) {
            continue;
        }
        adv.pa_mt_id = element.element_mt_id;
        for (auto & field : element.content_after_render_map) {
            idea->final_field_map.insert(field.first, field.second);
            CDEBUG_LOG("select other, first:%llu, second:%s", field.first, field.second);
        }
        idea->final_field_map.insert(VIDEO_POSTER_KEY_SIGN, 
                element.content_after_render_map[IMAGEURL_1_KEY_SIGN]);
        break;
    }

    return 0;
}

int PaAdrestProcessQueryCtx::title_check_replace(advt_data_t& adv, PaIdea* idea) {
    uint32_t replace_check_title_version = 
            PD()->pa_title_check_replace_conf->title_check_replace_version();
    // 直接利用明文进行查看
    if (idea->final_field_map.seek(title_sign())) {
        feed::feedas::dict::TitleCheckReplace title_check_replace;
        if (Dict::seek<PA_TITLE_CHECK_REPLACE>(
                replace_check_title_version, idea->final_field_map[title_sign()], &title_check_replace)
                    == xbuiltin::RESULT_FOUND) {
            STRING_POOL_COPY_RETURN_WITH_LEN(
                    _q_ctx, title_new, MAX_DESC_TITLE_LEN,
                    title_check_replace.title_new().c_str(),
                    title_check_replace.title_new().size());
            idea->final_field_map[title_sign()] = title_new;
            CDEBUG_LOG("[%lu] is found in title_check_replace dict.", title_sign());
        }
    }

    if (adv.is_program_idea) {
        for (auto& element: idea->program_element_item_list) {
            if (!element.is_title_element()){
                continue;
            }
            feed::feedas::dict::TitleCheckReplace title_check_replace;
            if (Dict::seek<PA_TITLE_CHECK_REPLACE>(
                replace_check_title_version, element.content_after_render_map[title_sign()], 
                    &title_check_replace) == xbuiltin::RESULT_FOUND) {
                STRING_POOL_COPY_RETURN_WITH_LEN(_q_ctx, title_new, MAX_DESC_TITLE_LEN,
                                         title_check_replace.title_new().c_str(),
                                         title_check_replace.title_new().size());
                element.content_after_render_map[title_sign()] = title_new;
                CDEBUG_LOG("[%lu] is found in title_check_replace dict.", title_sign());
            }
        }
    }
    return 0;
}

void PaAdrestProcessQueryCtx::element_filter_after_render(
        advt_data_t& adv, PaIdea* idea) {
    for (auto & element : idea->program_element_item_list) {
        if (!element.is_valid) {
            continue;
        }
        // title黑名单
        if (element.is_title_element()) {
            bool is_blackwords_hit_filter = get_title_blackwords_trie()->
                        is_match(element.content_after_render_map[title_sign()]);
            if (is_blackwords_hit_filter) {
                CDEBUG_LOG("element:%llu title:%s match blackwords_hit",
                        element.element_id, element.content_after_render_map[title_sign()]);
                element.is_valid = false;
                continue;
            }
        }
        // 视频时长大小
        if (element.is_video_element()) {
            if (element.mt_requirement == NULL) {
                CWARNING_LOG("adv[%llu] element[%llu] mt requirement is NULL",
                        adv.idea_id, element.element_id);
                continue;
            }
            bool is_video_duration_capacity_filter = 
                    video_duration_capacity_filter_new(adv, idea,
                        element.mt_requirement, element.content_after_render_map, element.element_id);
            if (is_video_duration_capacity_filter) {
                CDEBUG_LOG("element:%llu filtered by video duration/capacity", element.element_id);
                element.is_valid = false;
            }
        }
    }

    if (!idea->can_element_combine_idea()) {
        CWARNING_LOG("idea:%llu filtered by insufficient element", idea->idea_id);
        adv.set_pastore_invalid(PA_RENDER_IDEA_FAILED_FLT_NUM);
    }
}

bool PaAdrestProcessQueryCtx::video_duration_capacity_filter_new(advt_data_t& adv, PaIdea* idea, 
        const PaMtRequirement* mt_requirement, FinalFieldMap field_map, uint64_t log_id) {
    uint64_t idea_id = idea->idea_id;
    if (!mt_requirement->is_video_mt()) {
        CDEBUG_LOG("id[%llu] is not video mt", log_id);
        return false;
    }

    uint64_t cmatch_id = _style_ctx.cmatch_id;
    uint32_t max_duration = _style_ctx.max_duration;
    uint32_t max_capacity = _style_ctx.max_capacity;
    CDEBUG_LOG("video max duration and capacity for idea[%llu], id[%llu] in cmatch[%lu] is [%u] [%u]",
            idea_id, log_id, cmatch_id, max_duration, max_capacity);

    uint32_t video_duration = 0;
    const char** ptr_d = field_map.seek(duration_sign());
    if (!ptr_d || !*ptr_d) {
        CDEBUG_LOG("idea[%llu], id[%llu] do not have video duration key", idea_id, log_id);
    } else {
        CDEBUG_LOG("cast %s to video_duration", *ptr_d);
        if (!g_switches_on(enable_pa_adrest_cast_exception_catch)) {
            video_duration = boost::lexical_cast<uint32_t>(*ptr_d);
        } else {
            try {
                video_duration = boost::lexical_cast<uint32_t>(*ptr_d);
            } catch (const boost::bad_lexical_cast &e) {
                CWARNING_LOG("invalid video duration[%s], exception: %s", *ptr_d, e.what());
                return true;
            }
        }
    }
    idea->video_duration = video_duration;
    if (video_duration != 0 && max_duration != 0 && video_duration > max_duration) {
        CDEBUG_LOG("video duration[%u] exceeded maximum duration[%u] for cmatch[%lu], adv filtered",
                video_duration, max_duration, cmatch_id);
        return true;
    }

    // 视频默认capacity估算：默认码率*时长*单位转换乘数
    // 针对没有下发capacity的视频（合成视频的情况）
    uint32_t video_capacity = video_duration * 
        VIDEO_DEFAULT_FILE_SIZE_RATE * VIDEO_FILE_SIZE_CONVERT_MULTIPLE;
    const char** ptr_c = field_map.seek(capacity_sign());
    if (!ptr_c || !*ptr_c) {
        CDEBUG_LOG("idea[%llu], id[%llu] do not have video capacity key", idea_id, log_id);
    } else {
        CDEBUG_LOG("cast %s to video_duration", *ptr_c);
        if (!g_switches_on(enable_pa_adrest_cast_exception_catch)) {
            video_capacity = boost::lexical_cast<uint32_t>(*ptr_c);
        } else {
            try {
                video_capacity = boost::lexical_cast<uint32_t>(*ptr_c);
            } catch (const boost::bad_lexical_cast &e) {
                CFATAL_LOG("invalid video capacity[%s], exception: %s", *ptr_c, e.what());
                return true;
            }
        }
    }
    // 业务端及词典配置视频文件大小单位为byte, feedas要求返回单位为KB
    idea->video_capacity = video_capacity / VIDEO_FILE_SIZE_CONVERT_MULTIPLE;
    if (video_capacity != 0 && max_capacity != 0 && video_capacity > max_capacity) {
        CDEBUG_LOG("video capacity[%u] exceeded maximum capacity[%u] for cmatch[%lu], adv filtered",
                video_capacity, max_capacity, cmatch_id);
        return true;
    }
    return false;

}

int PaAdrestProcessQueryCtx::parse_program_idea_element(
        advt_data_t& adv, const feed::ProgramElementResItem& adrest_element) {
    if (!adv.is_program_idea) {
        CDEBUG_LOG("adv is not program idea");
        return 0;
    }

    PaIdea* idea = get_idea(adv);
    if (idea == NULL) {
        CWARNING_LOG("failed to get idea for winfo_id[%llu]", adv.winfo_id);
        return -1;
    }

    CDEBUG_LOG("adrest element[%s]", adrest_element.ShortDebugString().c_str());
    idea->program_element_item_list.emplace_back(PaProgramElementItem(adrest_element));

    PaProgramElementItem& element = *idea->program_element_item_list.rbegin();

    if (!element.is_title_element()) {
        // pamixer逻辑中idea.prog_mt_id == idea.mt_id
        element.element_mt_id =
            get_element_mt_by_prog_mt_and_etype(adv.pa_mt_id, element.etype);
        element.mt_requirement = get_mt_requirement(element.element_mt_id);
        CDEBUG_LOG("get mt requirement for element[%llu]", element.element_mt_id);
        if (element.mt_requirement == nullptr) {
            CWARNING_LOG("mt_id[%lu]'s requirement is NULL", element.element_mt_id);
            // 去除无效的element
            idea->program_element_item_list.pop_back();
            return -1;
        }
    }

    if (g_switches_on(pa_enable_program_idea_refactor)) {
        // 针对商品图片程序化创意, 基于pabs/pacombs传递的元素信息进行替换操作
        if (0 != prod_program_idea_elements_replace(adv, element)) {
            CWARNING_LOG("fail prod_program_idea_elements_replace, idea_id[%lu]", adv.idea_id);
            return -1;
        }
    }

    return 0;
}

int PaAdrestProcessQueryCtx::prod_program_idea_elements_replace(
        advt_data_t& adv,
        const PaProgramElementItem& element) {
    // 针对商品图片程序化创意, 基于pabs/pacombs传递的元素信息进行替换操作
    // 确定程序化创意类型, 商品/自提
    int32_t picture_type = adv.pa_program_meta.comm_pa_program_picture_type;
    uint32_t etype = element.etype;
    uint32_t element_id = element.element_id;
    // 从pabs/pacombs 传递上来的原始 商品程序化元素信息
    const char* raw_element_content = nullptr;
    if (picture_type == PA_PROD_PROGRAM_IDEA) {
        // 仅商品程序化创意，需要用创意中填充的元素内容替换ADREST返回的元素内容
        // 单图，大图，三图，横版视频，竖版视频, content 进行替换, element_sign 不替换
        if (etype == SMALL_PIC) {
            raw_element_content = adv.pa_program_meta.prod_single_pic_content.c_str();
        } else if (etype == BIG_PIC) {
            raw_element_content = adv.pa_program_meta.prod_large_pic_content.c_str();
        } else if (etype == PIC_SET) {
            raw_element_content = adv.pa_program_meta.prod_triple_pic_content.c_str();
        } else if (etype == VIDEO_NORMAL) {
            raw_element_content = adv.pa_program_meta.prod_video_h_content.c_str();
        } else if (etype == VIDEO_ERECT) {
            raw_element_content = adv.pa_program_meta.prod_video_v_content.c_str();
        }
        CDEBUG_LOG("prod_program_idea, idea_id[%lu], etype[%lu], element_id[%lu], raw_element[%s]",
                adv.idea_id, etype, element_id, raw_element_content);
        // 利用 raw_element_content中的内容, 替换来自 ADREST 的内容
        // 注意这里的 bs_element->content() 实际是一个 repeated 字段
        if (raw_element_content != nullptr) {
            if (0 != fill_element_content(raw_element_content, element.bs_element, etype)) {
                CWARNING_LOG("fail to fill element content, idea_id[%lu], etype[%lu], element_id[%lu]",
                        adv.idea_id, etype, element_id);
                return -1;
            }
        }
    } else {
        CDEBUG_LOG("pa_ziti_program_idea do NOT need none_title_element replace, idea_id[%lu]", adv.idea_id);
    }
    // 商品图片程序化创意, 自提图片程序化创意, 标题都需要进行替换
    // 使用 content.template 中的内容映射替换
    std::unordered_map<uint64_t, std::string>& title_map = adv.pa_program_meta.all_merge_title_content_map;
    if (etype == TITLE && (title_map.size() > 0)) {
        //uint64_t need_replace_content_sign = word_sign(iter->content().c_str());
        uint64_t need_replace_content_sign = element.bs_element->element_sign();
        auto map_iter = title_map.find(need_replace_content_sign);
        if (map_iter == title_map.end()) {
            CDEBUG_LOG("no title_replace for idea_id[%lu], etype[%lu], element_id[%lu]",
                    adv.idea_id, etype, element_id);
            return 0;
        }
        raw_element_content = map_iter->second.c_str();
        CDEBUG_LOG("execute title_replace for idea_id[%lu], etype[%lu], element_id[%lu]",
                adv.idea_id, etype, element_id);
        if (0 != fill_element_content(raw_element_content, element.bs_element, etype)) {
            CWARNING_LOG("fail to fill element content, idea_id[%lu], etype[%lu], element_id[%lu]",
                    adv.idea_id, etype, element_id);
            return -1;
        }
    }
    return 0;
}

int PaAdrestProcessQueryCtx::fill_element_content(
        std::string const& content, const feed::ProgramElementResItem* const_bs_element, uint32_t etype) {
    // 基于raw_element_content, 基于 proto 填充程序化创意元素结构 (部分字段可能需要 split)
    if (content == "") {
        CDEBUG_LOG("content is empty, skip fill_element_content");
        return 0;
    }
    // 商品广告需要替换元素内容, 转换一下
    feed::ProgramElementResItem* bs_element = const_cast<feed::ProgramElementResItem*>(const_bs_element);
    if (bs_element == NULL) {
        CDEBUG_LOG("bs_element is NULL, return");
        return 0;
    }

    uint64_t element_id = bs_element->element_id();
    // 先清空原始内容
    // bs_element->Clear();
    if (g_switches_on(fix_pa_program)) { 
        bs_element->clear_content();
    } else {
        bs_element->Clear();
    }
    // 标题, 单图, 大图元素：content不做切分
    if (etype == TITLE || etype == SMALL_PIC || etype == BIG_PIC) {
        bs_element->add_content(content);
        CDEBUG_LOG("element_id[%llu], etype[%lu], add element content: [%s]",
                element_id, etype, content.c_str());
        return 0;
    }
    // 三图, 横版视频, 竖版视频,  元素之间按照空格切分
    try {
        for (base::StringSplitter sp(content.c_str(), ' '); sp; ++sp) {
            std::string val(sp.field(), sp.length());
            CDEBUG_LOG("element_id[%llu], etype[%lu], add element content: [%s]",
                    element_id, etype, val.c_str());
            bs_element->add_content(val);
        }
    } catch (std::exception& exp) {
        CFATAL_LOG("parse_element_content exception[%s] been caught", exp.what());
        return -1;
    } catch (...) {
        CFATAL_LOG("parse_element_content unknown exception");
        return -1;
    }
    return 0;

}

int PaAdrestProcessQueryCtx::get_element_mt_by_prog_mt_and_etype(
        uint64_t prog_mt_id, uint32_t etype) {
    const auto& etype_mt_infos = PD()->pa_program_idea_conf->etype_mt_infos();
    for (int idx = 0; idx < etype_mt_infos.size(); ++idx) {
        const auto& etype_mt = etype_mt_infos.Get(idx);
        if (etype_mt.mt_id() == prog_mt_id && etype_mt.etype() == etype) {
            CDEBUG_LOG("find etype:%d, prog_mt_id:%lu, element_mt_id:%lu",
                    etype, prog_mt_id, etype_mt.element_mt_ids(0));
            return etype_mt.element_mt_ids(0);
        }
    }

    CWARNING_LOG("can not find match element_mt_id, prog_mt_id:%lu, etype:%d", prog_mt_id, etype);
    return -1;
}

int PaAdrestProcessQueryCtx::parse_adrest_newstyle_list(advt_data_t& adv) {
    PaIdea* idea = get_idea(adv);
    if (idea == NULL) {
        CFATAL_LOG("failed to get idea from adv[%llu]", adv.winfo_id);
        return -1;
    }

    for (auto &attached_style : adv.adrest_newstyle_list) {
        STRING_POOL_RETURN(_q_ctx, p_key, SMALL_STR_LEN, 
                "%s_%llu", MT_COMP_RENDER_KEY_PREFIX, attached_style.newstyle_id);
        STRING_POOL_RETURN(_q_ctx, p_value, 
                MAX_FINAL_MT_COMP_JSON_LEN, "%s", attached_style.mt_json.c_str());
        idea->idea_field_vec.emplace_back(feed::TEXT, p_key, p_value);
        CDEBUG_LOG("add newstyle key[%s] value[%s]", p_key, p_value);
    }
    
    WINDOW_AVG_BVAR(store_mt_comp_count, static_cast<
            pa::dsp::utility::FeedCMatch>(_style_ctx.cmatch_id)) << adv.adrest_newstyle_list.size();
    
    adv.adrest_newstyle_list.clear();

    return 0;
}

int PaAdrestProcessQueryCtx::pack_one_ad(
        im::remix::QueryContext* ctx, advt_data_t& adv) {
    PaIdea* idea = get_idea(adv);
    if (idea == NULL) {
        CWARNING_LOG("adv failed to get idea for winfo_id[%llu]", adv.winfo_id);
        adv.set_pastore_invalid(PA_UNKNOWN_FLT_NUM);
        return -1;
    }
       
    adv.desc1 = idea->final_desc;
    adv.title = idea->final_title;
    if (adv.title.empty()) {
        adv.title = adv.desc1;
        CDEBUG_LOG("idea_id[%llu] uses brand[%s] to replace empty title",
                idea->idea_id, adv.desc1.c_str());
    }
    adv.ori_title = adv.title;
    adv.normalized_title = adv.title;

    uint32_t src_len = strlen(idea->final_click_url) + 1;
    if (src_len > MAX_ADV_URL_LEN) {
        CFATAL_LOG("idea json size greater than reserve size idea[%lu] real_size[%u]",
                idea->idea_id, src_len);
        adv.set_pastore_invalid(PA_RENDER_FAILED_FLT_NUM);
        return -1;
    }
    memmove(adv.target_url, idea->final_click_url, src_len);
    
    src_len = strlen(idea->final_show_url) + 1;
    if (src_len > MAX_ADV_URL_LEN) {
        CFATAL_LOG("idea json size greater than reserve size idea[%lu] real_size[%u]",
                idea->idea_id, src_len);
        adv.set_pastore_invalid(PA_RENDER_FAILED_FLT_NUM);
        return -1;
    }
    memmove(adv.show_url, idea->final_show_url, src_len);

    src_len = strlen(idea->final_mt_content) + 1;
    if (src_len > MAX_ADV_JSON_LEN) {
        CFATAL_LOG("idea json size greater than reserve size idea[%lu] real_size[%u]",
                idea->idea_id, src_len);
        adv.set_pastore_invalid(PA_RENDER_FAILED_FLT_NUM);
        return -1;
    }
    memmove(adv.mt_json, idea->final_mt_content, src_len);
     
    adv.mt_id = idea->mt_requirement->feedas_mt_id();
    if (adv.mt_id == 2) {
        adv.mt_id = SB_WAP_SINGLE_PIC_STYLENO;
    } else if (adv.mt_id == 3) {
        adv.mt_id = SB_WAP_MULTI_PIC_STYLENO;
    }
    adv.ori_mt_id = idea->feedas_ori_mt_id;
    if (adv.ori_mt_id == 0) {
        adv.ori_mt_id = adv.mt_id;
    }
    
    // 程序化创意mt置为原生的程序化mt(18888/19888)
    if (idea->pa_prog_mt_id == MT_PROG_LINK) {
        adv.mt_id = PROGRAM_IDEA_STYLENO;
        adv.ori_mt_id = PROGRAM_IDEA_STYLENO;
    }
    if (idea->pa_prog_mt_id == MT_PROG_DOWNLOAD) {
        adv.mt_id = PROGRAM_IDEA_DOWNLOAD_STYLENO;
        adv.ori_mt_id = PROGRAM_IDEA_DOWNLOAD_STYLENO;
    }
    
    if ((g_switches_on(pa_live_mt_enable_all_adtype) || adv.ad_type == pa::dsp::interface::ECOMMENCE_STORE_CAMPAIGN)
            && adv.mt_id == FEED_MT_1_LARGE_IMAGE) {
        if (do_store_live_mt_transform(
                idea->final_mt_content, adv, idea) != 0) {
            adv.set_pastore_invalid(PA_RENDER_FAILED_FLT_NUM);
            return -1;
        }
    }

    // STORE DIFF POINT
    if (adv.is_store_refactor) {
        // TODO 优化
        std::vector<uint64_t> product_list = adv.product_list;
        adv.product_list.clear();
        for (size_t sidx = 0; sidx < product_list.size(); ++sidx) {
            adv.product_list.emplace_back(product_list[sidx]);
            adv.product_list.emplace_back(adv.store_page_list[sidx]);
            adv.product_list.emplace_back(0);
        }
    }
        
    CDEBUG_LOG("pack final adv[%llu] idea_id[%llu] mtid[%llu] "
                "is_pa_refactor[%d] is_store_refactor[%d] desc1[%s] title[%s]"
                "target_url[%s] show_url[%s] mt_json[%s] adv.mtid[%llu], adv.ori_mtid[%llu]",
                adv.winfo_id, adv.idea_id, adv.pa_mt_id, 
                adv.is_pa_refactor, adv.is_store_refactor, 
                adv.desc1.c_str(), adv.title.c_str(), adv.target_url, 
                adv.show_url, adv.mt_json, adv.mt_id, adv.ori_mt_id);

    return 0;
}

int PaAdrestProcessQueryCtx::do_store_live_mt_transform(
        const char* final_mt_content, advt_data_t& adv, PaIdea* idea) {
    if (final_mt_content == nullptr || idea == nullptr) {
        CFATAL_LOG("do_store_live_mt_transform null input pointer.");
        return -1;
    }

    // 上游下发的样式过滤黑名单, 包含手百版本控制
    for (uint64_t blk_mt : _style_ctx.mt_filter_ids_to_bs) {
        if (blk_mt == LIVE_ADS_MT) {
            CDEBUG_LOG("idea_id[%llu] hit mt blacklist skip transform.", idea->idea_id);
            return 0;
        }
    }

    uint64_t src_id = _style_ctx.src_id;
    // src+idea白名单
    feed::feedas::dict::DpaLiveMtIdeaWhitelist dpa_live_mt_idea_whitelist;
    if ((Dict::seek<DPA_LIVE_MT_IDEA_WHITELIST>(idea->idea_id, 0, 
                &dpa_live_mt_idea_whitelist) == xbuiltin::RESULT_NOT_FOUND)
        && (Dict::seek<DPA_LIVE_MT_IDEA_WHITELIST>(idea->idea_id, src_id,
                &dpa_live_mt_idea_whitelist) == xbuiltin::RESULT_NOT_FOUND)) {
        CDEBUG_LOG("idea_id[%llu] src_id[%llu] not hit dpa live mt idea whitelist", 
                idea->idea_id, src_id);
        return 0;
    }

    CDEBUG_LOG("before replace pa live mt, src_id[%llu], idea_id[%llu], feed mt_id[%llu].",
                   src_id, idea->idea_id, adv.mt_id);
    try {
        bsl::ResourcePool* resource_pool = (FLAGS_besas_enable_main_sf) ? im::GlobalMempool::instance()->create_ex<bsl::ResourcePool>() : REQ_RP(_q_ctx);
        if (resource_pool == nullptr) {
            CWARNING_LOG("resource_pool is null");
            return -1;
        }
        bsl::var::JsonDeserializer jd(*resource_pool);
        bsl::var::IVar& mt_content_ivar = jd.deserialize(final_mt_content);
        mt_content_ivar[LIVE_START_TIME] =
                resource_pool->create<bsl::var::Int64>(
                        dpa_live_mt_idea_whitelist.live_start_time());
        mt_content_ivar[LIVE_END_TIME] =
                resource_pool->create<bsl::var::Int64>(
                        dpa_live_mt_idea_whitelist.live_end_time());
        bsl::var::JsonSerializer js;
        bsl::AutoBuffer buf;
        js.serialize(mt_content_ivar, buf);
        uint32_t src_len = strlen(buf.c_str()) + 1;
        src_len = src_len > MAX_ADV_JSON_LEN ? MAX_ADV_JSON_LEN : src_len;
        adv.mt_json[0] = '\0';
        memmove(adv.mt_json, buf.c_str(), src_len);
        CDEBUG_LOG("live mt trans, new final_mt_content[%s]", buf.c_str());
    } catch (bsl::Exception& e) {
        CWARNING_LOG("%s thrown from %s:%d:%s is caught!<CR>  message:%s<CR>  stack:<CR>%s",
                e.name(), e.file(), e.line(), e.function(), e.what(), e.stack());
        return -1;
    } catch (...) {
        CWARNING_LOG("catch exception when replace live mt content");
        return -1;
    }

    adv.mt_id = LIVE_ADS_MT;
    CDEBUG_LOG("after replace pa live mt, idea_id[%llu], feed mt_id[%llu].",
                   idea->idea_id, adv.mt_id);
    return 0;
}

} // namespace feedas
} // namespace feed
#undef MOD_NAME
