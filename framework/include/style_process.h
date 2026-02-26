/***************************************************************************
 *
 * Copyright (c) 2020 Baidu.com, Inc. All Rights Reserved
 *
 **************************************************************************/



/**
 * @file style_process.h
 * @author zhangshijing01@baidu.com
 * @date 2020/03/06
 * @brief
 *
 **/

#ifndef APP_ECOM_FEED_FEEDAS_FEEDAS_STYLE_PROCESS_H
#define APP_ECOM_FEED_FEEDAS_FEEDAS_STYLE_PROCESS_H

#include "feedas_adv_data.h"
#include "feedas_dict.h"
#include "style_plugin_manager.h"

#include "strategy_plugin_dict.pb.h"

namespace feed {
namespace feedas {

static const uint32_t HUOR_3 = 3;
static const uint32_t HUOR_10 = 10;
static const uint32_t HUOR_16 = 16;
static const uint32_t HUOR_20 = 20;

static const uint32_t DINNER_TAG = 0; //Íí²Í Ä¬ÈÏ
static const uint32_t BREAKFAST_TAG = 1; // Ôç²Í
static const uint32_t LUNCH_TAG = 2; // Îç²Í
static const uint32_t SUPPER_TAG = 3; // Ò¹Ïü

static const uint32_t NEW_INTERACT_PIC_FLAG = 2048;
static const uint32_t DOWNLOAD_TEMPLATE_FLOATING_CARD = 1;
static const uint32_t COMMON_TEMPLATE_FLOATING_CARD = 2;
static const uint32_t RETAILERS_TEMPLATE_FLOATING_CARD = 3;
static const uint32_t CONTENT_RECOMMAND_REASON = 1;
static const uint32_t CONTENT_TITLE_CUT = 2;
static const double MAX_SCORE_THRESHOLD = 5.0;
static const uint32_t LIVE_ROOM_STR_LIMIT = 5;

static const std::string STYLE_OPTIMIZATION_SEP1 = "^A";
static const std::string STYLE_OPTIMIZATION_SEP2 = "^B";
static const std::string STYLE_OPTIMIZATION_SEP3 = "^C";
static const std::string STYLE_OPTIMIZATION_SEP4 = "^D";

static const int TEMPLATE_TYPE_IMG = 1;
static const int TEMPLATE_TYPE_VIDEO = 2;

int get_max_cpm_weight_height(im::remix::QueryContext* q_ctx);
int req_xbox_for_material(im::remix::QueryContext *q_ctx);
bool need_req_material_xbox(advt_data_t* adv_data);
int get_best_key(im::remix::QueryContext *q_ctx);
int prepare_aod_cibao(im::remix::QueryContext *q_ctx);
int fill_aod_cibao_map(im::remix::QueryContext *q_ctx, const char* wildcard,
        const char* default_value);
int fill_cibao_general_college_map(im::remix::QueryContext *q_ctx);
int fill_cibao_general_map(im::remix::QueryContext *q_ctx, const char* wildcard,
        const char* code_deault_value, std::vector<bsl::string>& search_vec);
int prepare_cibao_generalize(im::remix::QueryContext *q_ctx);
int fill_adv_url_map_new(im::remix::QueryContext *q_ctx, adv_list_t& show_list);
int get_region_name_province(im::remix::QueryContext *q_ctx, std::string& region_name);
extern void replace_target_url(advt_data_t &adv_data, const char *new_target_url);
std::string select_best_pic_key(advt_data_t* adv_data);
int set_webp_xbox_key(im::remix::QueryContext *q_ctx, const StylePluginParams* params);
uint32_t thompson_opt(
        std::vector<thompson_opt_info_t> &thompson_opt_info_list,
        int confi_eshow,
        int confi_click,
        double epsilon,
        int material_info_size);
int select_pic_with_epsilon_opt(bool *cold_boot, int idx, int pic_num, double epsilon);
int generate_prog_comb_id(advt_data_t* it);
int set_prog_pic_size(advt_data_t& adv_data);
void print_andersen_selfimg_mode_log(
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_rp, 
        advt_data_t& adv_data);
int feed_hudong_degrade_big_pic_recover(advt_data_t& adv_data);
void process_plugin(
        bsl::var::IVar& json_dict,
        advt_data_t& adv_data,
        bsl::ResourcePool* p_rp,
        uint32_t plug_id);
int process_vangogh_style(
        bsl::var::IVar& json_dict,
        advt_data_t& adv_data,
        bsl::ResourcePool* p_rp);
int process_animate_style(
        bsl::var::IVar& json_dict,
        advt_data_t& adv_data,
        bsl::ResourcePool* p_rp);
int process_ai_interact_style(
        bsl::var::IVar& json_dict,
        advt_data_t& adv_data,
        bsl::ResourcePool* p_rp);
int is_advances_json_legal(
        bsl::var::IVar& advanced_json_dict,
        advt_data_t& adv_data);
int cal_all_random_time(
        int32_t duration,
        std::vector<int32_t>& time_result);
int process_imageq_optimal(
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_rp,
        advt_data_t& adv_data);
int bes_open_screen_cut_realtime(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        const StylePluginParams* params);
int do_bes_mt_transform(
        im::remix::QueryContext *q_ctx,
        advt_data_t* adv_data,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        const StylePluginParams* params);
bool do_openscreen_mt_transform(
        im::remix::QueryContext *q_ctx,
        advt_data_t* adv_data,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool);
bool bes_replace_single_url(
        advt_data_t* adv,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool);
bool openscreen_replace_single_url(
        advt_data_t* adv,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool);
bool bes_trans_video_to_large (
        advt_data_t* adv,
        bsl::var::IVar& json_dict);
bool select_one_pic (
        advt_data_t* adv,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_rp,
        int pic_index);
bool bes_select_pic_for_vivo(
        advt_data_t* adv,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool);
bool bes_trans_to_vertical_big_pic(
        advt_data_t* adv,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_rp);
bool bes_pic3_to_big_pic (
        advt_data_t* adv,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_rp);
bool bes_pic3_to_banner(
        advt_data_t* adv,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool);
extern void del_json_key(bsl::var::IVar& json_dict, char *key);
extern int get_new_mt_id(int mt_id, int cmatch);
extern uint64_t get_url_sign_fs64(char* url);
void mt_json_pictures_debug(bsl::var::IVar& pic_array, std::string debug_info);
void print_tit_t_log(
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_rp,
        advt_data_t& adv_data);
void print_tit_id_log(
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_rp,
        advt_data_t& adv_data);
void print_smart_title_info_log(
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_rp,
        advt_data_t& adv_data);
int tieba_title_individuation(
        im::remix::QueryContext *q_ctx,
        advt_data_t& adv_data,
        std::string& ori_title,
        std::string& show_title);
int tieba_long_title_replace(
        im::remix::QueryContext *q_ctx,
        advt_data_t& adv_data,
        std::string& ori_title,
        std::string& show_title);
int cibao_general_wildcard_replace(
        im::remix::QueryContext *q_ctx,
        advt_data_t& adv_data,
        std::string& ori_title,
        std::string& show_title);
int appsid_tu_title_trunc(
        im::remix::QueryContext *q_ctx,
        advt_data_t& adv_data,
        std::string& show_title);
int tu_title_change(
        im::remix::QueryContext *q_ctx,
        advt_data_t& adv_data);
int pic3_transfer_func(
        im::remix::QueryContext* q_ctx,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t* adv,
        bsl::var::IVar& json_dict);
int big_pic_transfer_func(
        im::remix::QueryContext* q_ctx,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t* adv,
        bsl::var::IVar& json_dict);
int big_video_download_transfer_func(
        im::remix::QueryContext* q_ctx,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t* adv,
        bsl::var::IVar& json_dict);
int big_video_transfer_func(
        im::remix::QueryContext* q_ctx,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t* adv,
        bsl::var::IVar& json_dict);
int pic3_to_pic1(
        im::remix::QueryContext* q_ctx,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t* adv,
        bsl::var::IVar& json_dict);
int transfer_download_3pic_to_1pic_retroposition(
        advt_data_t* adv,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_rp,
        im::remix::QueryContext* q_ctx);
bool select_random_download_pic (
        advt_data_t* adv,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_rp);
bool select_pic_with_opt (
        advt_data_t* adv,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_rp);
bool select_one_pic_new (
        advt_data_t* adv,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_rp,
        int pic_index,
        uint32_t obj_mt_id);
int transfer_3pic_to_1pic_retroposition(
        advt_data_t* adv,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_rp,
        im::remix::QueryContext* q_ctx);
bool select_random_pic (
        advt_data_t* adv,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_rp);
int select_pic_with_thompson_stra (
        advt_data_t* adv,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_rp);
bool pic3_to_big_pic_new (
        advt_data_t* adv,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_rp);
bool pic3_to_big_pic (
        advt_data_t* adv,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_rp);
bool pic3_to_big_with_opt (
        advt_data_t* adv,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_rp);
bool is_need_mt_process(
        advt_data_t* adv,
        im::remix::QueryContext* q_ctx);
bool is_cmatch_in_pic_3to1_cmatch_id(
        int cmatch_id,
        int pic_3to1_cmatch_info_index);
int mt_process(
        im::remix::QueryContext *q_ctx,
        advt_data_t& adv_data,
        bsl::var::IVar& json_dict,
        uint32_t proc_id,
        bsl::ResourcePool* p_resource_pool);
int sb_comm_proc(
        im::remix::QueryContext *q_ctx,
        advt_data_t& adv_data,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool);
int build_sb_wap_json(
        im::remix::QueryContext *q_ctx,
        advt_data_t& adv_data,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_rp,
        int mt_id);
int video_proc(
        im::remix::QueryContext *q_ctx,
        advt_data_t& adv_data,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool);
int process_app_download_mt_new(
        im::remix::QueryContext *q_ctx,
        advt_data_t& adv_data,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_rp);
extern int add_comment_mingshi_to_json(
        im::remix::QueryContext *q_ctx,
        advt_data_t& adv_data,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_rp,
        uint32_t comment_flag);
extern int add_comment_to_json_for_form_prepose(
        im::remix::QueryContext *q_ctx,
        advt_data_t& adv_data,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_rp);
bool is_abnormal_pic_size(advt_data_t* adv);
bool is_cmatch_in_download_pic_3to1_cmatch_id(
        int cmatch_id,
        int pic_3to1_cmatch_info_index);
bool is_need_download_mt_process(
        advt_data_t* adv,
        im::remix::QueryContext* q_ctx);
int pack_advlist_to_src(
        im::remix::QueryContext *q_ctx, 
        src_adv_t& src_info, 
        adv_list_t& show_list);
int set_adcpm_for_adx_by_rl(im::remix::QueryContext* q_ctx, advt_data_t* adv);
int get_adcpm_feas_adcpm_by_rl(
        im::remix::QueryContext* q_ctx,
        advt_data_t* adv_data,
        std::map<std::string, std::string>& fea_key_value,
        std::vector<std::string>& adcpm_fea_vec);
uint64_t get_sign_adcpm_by_rl(const char *val, int slot);
std::map<int, uint64_t> get_sign_map_adcpm_by_rl(
        std::map<std::string, 
        std::string>& fea_key_value,
        yacl::YaclConfPtr<AdcpmFeaSignConf>& fea_sign_conf);
extern int CaliAdcpmByRank(im::remix::QueryContext *q_ctx);
extern int AdcpmToLayerTag(im::remix::QueryContext *q_ctx);
extern int bes_protect_adcpm(im::remix::QueryContext *q_ctx);
extern int ProtectAdcpmNew(im::remix::QueryContext *q_ctx);
extern int ProtectAdcpm(im::remix::QueryContext *q_ctx, adv_list_t& show_list);
int convert_miniprogram_format(
        im::remix::QueryContext *q_ctx,
        bsl::var::IVar& newstyle_ivar,
        advt_data_t& adv_data,
        adrest_newstyle_info_t& newstyle_item,
        bsl::ResourcePool* p_resource_pool);
int handle_new_format_miniprogram(
        im::remix::QueryContext *q_ctx,
        bsl::var::IVar& newstyle_ivar,
        advt_data_t& adv_data,
        adrest_newstyle_info_t& newstyle_item,
        bsl::ResourcePool* p_resource_pool);
std::string generate_xst_for_bcp(
        im::remix::QueryContext *q_ctx,
        advt_data_t& adv_data);
int table_front_add_solutionid(
    im::remix::QueryContext *q_ctx,
    advt_data_t& adv_data,
    adrest_newstyle_info_t& newstyle_item);
int phone_counseling_add_solutionid(
    im::remix::QueryContext *q_ctx,
    advt_data_t& adv_data,
    adrest_newstyle_info_t& newstyle_item);
int table_front_check_dict(
    im::remix::QueryContext *q_ctx,
    advt_data_t& adv_data,
    adrest_newstyle_info_t& newstyle_item);
int table_front_merge_json(
    im::remix::QueryContext *q_ctx,
    advt_data_t& adv_data,
    adrest_newstyle_info_t& newstyle_item,
    int solution_id);
int form_front_process_newstyle(
        im::remix::QueryContext *q_ctx,
        advt_data_t& adv_data,
        adrest_newstyle_info_t& newstyle_item,
        const feed::feedas::new_dict::z::FormFrontWhiteListDict::V* table_whitelist,
        bool is_origin_form_comp);
int newstyle_material_process(
        im::remix::QueryContext *q_ctx,
        advt_data_t& adv_data);
std::string generate_fid(
        im::remix::QueryContext *q_ctx,
        advt_data_t& adv_data);
std::string generate_bfid(
        im::remix::QueryContext *q_ctx,
        advt_data_t& adv_data);
std::string generate_bxst(
        im::remix::QueryContext *q_ctx,
        advt_data_t& adv_data);
int add_bdvid_to_target_url(
    advt_data_t& adv_data,
    im::remix::QueryContext *q_ctx);
int delete_adv_wildcard_url(
        im::remix::QueryContext *q_ctx, 
        char* input_url);
int replace_adv_wildcard_url_with_map(
        im::remix::QueryContext *q_ctx, 
        advt_data_t& adv_data, 
        char* input_url,
        bool url_field_filter = false);
std::string generate_bdvid_for_clue(
        im::remix::QueryContext *q_ctx,
        advt_data_t& adv_data);
std::string generate_spid(
        im::remix::QueryContext *q_ctx,
        advt_data_t& adv_data);
std::string select_floating_button(std::string floating_button);
int select_floating_item_with_epsilon_opt(
        bool *cold_boot, int idx, int item_num, double epsilon);
uint32_t get_meal_type(int hour);
int deal_common_template_floating_card(
        im::remix::QueryContext* q_ctx,
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        std::string key);
int process_animate_style_new(
        bsl::var::IVar& json_dict,
        advt_data_t& adv_data,
        bsl::ResourcePool* p_rp);
std::string genetrate_v2h_auto_pic(
        std::string pic_base,
        std::string pic_title,
        std::string pic_brand,
        std::string pic_button,
        std::string pic_model,
        std::string pic_url,
        int trunc_length);
std::string genetrate_h2v_auto_pic(
        std::string pic_base,
        std::string pic_title,
        std::string pic_subtitle,
        std::string pic_model,
        std::string pic_url,
        int trunc_length);
std::string extract_title(
        std::string pic_title, int trunc_length);
int set_recommend_tag_template(
    bsl::var::IVar& json_dict,
    bsl::ResourcePool* p_resource_pool,
    advt_data_t& adv_data);
int set_recommend_tag_template_new(
    im::remix::QueryContext *q_ctx,
    bsl::var::IVar& json_dict,
    bsl::ResourcePool* p_resource_pool,
    advt_data_t& adv_data);
int set_download_template(
        bsl::var::IVar& json_dict,
        bsl::ResourcePool* p_resource_pool,
        advt_data_t& adv_data,
        double download_display_minscore);     
int adjust_adcpm_by_tu_user_roiq(
        im::remix::QueryContext *q_ctx,
        advt_data_t* adv);
// add bd_vid_v2 for url
void add_bd_vid_v2(ThreadData& td, advt_data_t& adv_data, std::string& url);
// add bd_bxst_v2 for url
void add_bd_bxst_v2(ThreadData& td, advt_data_t& adv_data, std::string& url);
int replace_wildcard_for_wechat_miniapp(
        im::remix::QueryContext *q_ctx, 
        adrest_newstyle_info_t* newstyle_item,
        advt_data_t& adv_data);

//pv level declare
DECLARE_STYLE_PLUGIN_PV_FUNCTION(multiadvlist_pv_truncate)
DECLARE_STYLE_PLUGIN_PV_FUNCTION(pack_src_adv)
DECLARE_STYLE_PLUGIN_PV_FUNCTION(replace_old_adv)
DECLARE_STYLE_PLUGIN_PV_FUNCTION(cali_adcpm_by_rank)
DECLARE_STYLE_PLUGIN_PV_FUNCTION(novel_bid_layer)
DECLARE_STYLE_PLUGIN_PV_FUNCTION(bes_protect_adcpm_func)
DECLARE_STYLE_PLUGIN_PV_FUNCTION(apk_name_dedup_func)
DECLARE_STYLE_PLUGIN_PV_FUNCTION(ChapterPriceFilter)
DECLARE_STYLE_PLUGIN_PV_FUNCTION(fill_general_wildcard_map)
DECLARE_STYLE_PLUGIN_PV_FUNCTION(req_material_xbox)
DECLARE_STYLE_PLUGIN_PV_FUNCTION(req_pc_window_xbox)
DECLARE_STYLE_PLUGIN_PV_FUNCTION(newstyle_material_select)
DECLARE_STYLE_PLUGIN_PV_FUNCTION(req_webp_material_xbox)
DECLARE_STYLE_PLUGIN_PV_FUNCTION(req_style_optimization_xbox)
//adv level declare
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(download_filter)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(program_idea_set_status)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(general_status_set)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(bes_set_desc_content)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(bes_set_video_info)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(program_idea_assemble)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(ord_adv_program_assemble)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(old_interact_pic_exchange_order)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(rotation_mt_adv_change_pic)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(andersen_selfimg_url_replace)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(process_imageq_optimal_func)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(process_pc_bes_get_gif_func)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(process_pc_window_trans_func)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(encourage_video_assemble)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(video_download_prepose)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(video_add_multiple_template_floating_card)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(topview_add_horizontal_poster)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(dynamic_video_url_change)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(video_adv_poster_replace)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(jude_retailers_template)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(advanced_style_mt_degrade)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(process_advanced_style)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(bes_open_screen_cut_realtime)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(do_bes_mt_transform_func)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(do_openscreen_mt_transform_func)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(shoubai_mt_transfer)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(likes_add_user_name)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(pic_color_only_bw)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(last_pic_color_only_bw)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(print_title_log)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(idea_title_replace)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(feed_notification_bar_title)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(title_replace_process)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(title_normalize)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(tieba_title_process)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(feed_title_wildcard)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(appsid_tu_title_trunc_func)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(full_width_title_func)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(open_screen_default_title)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(aigc_title_replace)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(aigc_product_title_replace)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(live_haokan_mt)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(live_mt_dark_exp_replace)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(add_animation_info_to_json)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(add_comment)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(add_style_to_json)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(add_after_reding_word_to_json)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(add_as_render_flag_to_json)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(add_bes_trade_id)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(add_trans_tpl)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(get_video_id)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(add_sub_tag)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(set_whitelist_zhitou_url)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(add_zhitou_url)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(xiaomi_zhitou_url_process)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(process_common_style_exp)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(cal_pop_view_time)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(cal_button_color)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(video_max_image)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(video_max_black_and_white)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(video_max_front)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(add_recommend_tag)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(add_floating_button)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(dynamic_floating_layer)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(new_interact_module_plugin)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(rec_reason_style_upgrade)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(rebate_style)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(landing_anchor_process)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(bes_call_to_action_process)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(call_to_action_anchor_process)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(monitor_url_process)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(target_url_wildcard_replace)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(ori_landing_url_process)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(url_wildcard_replace)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(exposure_url_process)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(na_url_process)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(ulk_url_process)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(video_rcv_url_process)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(add_fid_to_jimuyu)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(jimuyu_url_general_replace)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(jimuyu_dynamic_host_replace)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(jimuyu_reward_url_replace)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(video_cdn_bd265)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(video_cdn_bd264_plus)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(video_cdn_restrict)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(add_video_cdn_params)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(append_k12_keid_wildcard)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(add_bdvid_process)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(general_status_get)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(form_front_process)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(integrate_ad_na_url_process)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(set_c2s_status)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(add_smallapp_url_from)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(get_excite_video_task_time)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(get_form_anchor_process)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(change_bes_duxiaodian_naurl)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(novel_interval_strategy)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(multi_form_anchor_process)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(reset_global_bid_adjustment_for_log)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(v2h_resolution_mt_after_predictor_process)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(nad_render_pa_wildcard)
DECLARE_STYLE_PLUGIN_ADV_FUNCTION(hudongye_url_process)
} // namespace feedas
} // namespace feed
#endif
