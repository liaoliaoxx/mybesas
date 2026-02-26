#ifndef APP_ECOM_FEED_FEEDAS_ADREST_PROCESS_MODULE_H
#define APP_ECOM_FEED_FEEDAS_ADREST_PROCESS_MODULE_H

#include "remix_pub.h"
#include "pbrpc_base_module.h"
#include "feedas_defines.h"
#include "feedas_gflags.h"
#include "feedas_adv_data.h"
#include "feedadrest.pb.h"
#include "dynamic_ads.pb.h"
#include "strategy_plugin_dict.pb.h"
#include "xbox_parallel_request_manager.h"
#include "pa_adrest_process_module.h"
#include "dynamic_ads_xbox.pb.h"
#include "feedas_dict.h"
#include "xbox_material_content.pb.h"
#include "xbox_dynamic_image.pb.h"

namespace feed {
namespace feedas {

enum AdvLevel {
    USER_LEVEL = 1,
    UNIT_LEVEL = 2,
    PLAN_LEVEL = 3,
    IDEA_LEVEL = 4,
};

enum DynamicAdStatus {
    BLACKLIST    = 0,
    WHITELIST    = 2,
    AUGMENTIMAGE = 3,
    CONTENT_IDEA = 4,
    VIDEO_FRAME  = 5,
};

enum RandSelectPicFunc {
    START_TAG = -1,
    VIDEO_FUNC = 0,
    MULTI_FUNC = 1,
    BIG_FUNC = 2,
    SMALL_FUNC = 3,
    RAND_SELECT_PIC_FUN_LEN 
};

//程序化创意单个idea xbox返回的物料数量
const int PROGRAM_XBOX_MATERIAL_NUM = 3;

//单个请求中最大的程序化创意数量默认值
const int MAX_PROGRAM_IDEA_NUM = 10;

//程序化创意广告添加拷贝广告后最大的QUOTA
const int MAX_PROGRAM_IDEA_QUOTA = 160;
//普通创意程序化允许最多广告个数
const int MAX_ORD_PROGRAM_ADV_NUM = 20;

//请求asq允许的最大广告个数
const int MAX_QUOTA_ASQ = 160;

//程序化创意中视频的标记（用于xbox）
const int PROG_VIDEO_TAG = 2;

class AdrestProcessProcData : public im::remix::ModBaseProcData {
public:
    virtual int initialize(const im::remix::RemixConfUnit* module_conf_unit) {
        CTRACE_LOG("adrest process proc data initialize");
        return 0;
    }

private:
    friend class AdrestProcessModule;

}; // class AdrestProcessProcData

class AdrestProcessQueryCtx : public im::remix::PbrpcModQueryContext {
public:
    AdrestProcessQueryCtx() :
        _adrest_ip(""),
        _is_adrest_valid(false),
        _feedadrest_request(nullptr),
        _feedadrest_response(nullptr),
        _feedadrest_cntl(nullptr) {}
    ~AdrestProcessQueryCtx() {}
    virtual int init_context() {
        CTRACE_LOG("adrest process query ctx init context");

        clear();
        return 0;
    }

    virtual int clear() {
        im::remix::PbrpcModQueryContext::clear();
        _adrest_ip.clear();
        _is_adrest_valid = false;
        _is_program_idea_random_strategy = false;
        if (FLAGS_besas_enable_main_sf) {
            PROTOBUF_CLEAR_PTR(feed::FeedAdrestReq, _feedadrest_request);
            PROTOBUF_CLEAR_PTR(feed::FeedAdrestRes, _feedadrest_response);
        } else {
            _feedadrest_response = NULL;
            _feedadrest_request = NULL;
        }
        if (_feedadrest_cntl) {
            delete _feedadrest_cntl;
            _feedadrest_cntl = nullptr;
        }
        return 0;
    }

    void record_notice_log(im::remix::QueryContext* q_ctx);
    // 添加监控项
    void record_monitor_items(im::remix::QueryContext* qctx);

    const std::string& get_adrest_ip() const {
        return _adrest_ip;
    }

    bool is_adrest_valid() const {
        return _is_adrest_valid;
    }

    bool _is_program_idea_random_strategy;

    feed::FeedAdrestReq* _feedadrest_request;
    feed::FeedAdrestRes* _feedadrest_response;
    im::rpc::GSTRpcController* _feedadrest_cntl;

private:
    // 交互的ip
    std::string _adrest_ip;
    bool _is_adrest_valid;

    friend class AdrestProcessModule;

}; // class AdrestProcessQueryCtx

class OrdProgramParllelRequest : public XboxParallelRequest {
public:
    OrdProgramParllelRequest() : 
        _key_size(0),
        _q_ctx(NULL) {}
    ~OrdProgramParllelRequest() {}
    int fill_request(xbox::XboxHandle* handler);
    int parse_response(xbox::XboxHandle* handler);
    int set_data(im::remix::QueryContext* ctx);
private:
    int _key_size;
    im::remix::QueryContext* _q_ctx;
};

class AdrestProcessModule : public im::remix::PbrpcBaseModule {
public:
    AdrestProcessModule(const std::string& identifier): PbrpcBaseModule(identifier) {}

    DECLEAR_MODULE_PROC_DATA(AdrestProcessProcData)
    DECLEAR_MODULE_QUERY_CONTEXT(AdrestProcessQueryCtx)

    //重写create_rpc_channel以支持实验平台
    virtual im::remix::remix_ret_t create_rpc_channel(
            im::remix::Environment *env,
            im::remix::QueryContext *q_ctx);

    virtual im::remix::remix_ret_t register_conf();
    virtual im::remix::remix_ret_t register_dict();
    virtual im::remix::remix_ret_t init_monitor_item();
    virtual im::remix::remix_ret_t prepare_request(im::remix::Environment* env, im::remix::QueryContext* q_ctx);
    virtual im::remix::remix_ret_t handle_response(im::remix::Environment* env, im::remix::QueryContext* q_ctx);

    bool should_ignore(im::remix::Environment* env,
            im::remix::QueryContext* ctx);
    // 声明RpcService的Stub和Method, 生成send函数
    DECLARE_RPC_SEND_REQUEST_METHOD(FeedAdrestServicePbDesc_Stub, seek_ad_info,
            FeedAdrestReq, FeedAdrestRes);

    static int select_best_material(
            im::remix::QueryContext* qctx,
            advt_data_t* adv_data,
            std::vector<int>& best_top_material,
            int valid_srcid);
    bool is_programmatic_creative_valid(
            advt_data_t* adv_data,
            im::remix::QueryContext *q_ctx);
    static bool is_hit_mt_list(std::vector<uint32_t>& valid_mt_list, uint32_t mt_id);
    static bool program_csid_set_dedup(
            std::vector<std::string> & csid_res, 
            im::remix::QueryContext* _q_ctx);
    int parse_program_response(
            im::remix::QueryContext* q_ctx,
            advt_data_t* adv,
            const feed::SeekAdInfoResSetItem& adrest_item,
            bool is_program_select_material_srcid);
    // 解析程序化创意元素信息
    int parse_program_element(im::remix::QueryContext* q_ctx, 
                           advt_data_t* adv, const feed::ProgramElementResItem &program_item, 
                           bool& is_program_select_material_srcid);
    void mt_preprocess(im::remix::QueryContext* q_ctx, advt_data_t* adv);
    int architecture_master_from_xbox(im::remix::QueryContext* q_ctx, advt_data_t* adv);
    int insert_arch_element(im::remix::QueryContext* q_ctx, advt_data_t* adv, arch_master_info_t& arch_master_info);
    bool is_available_arch_strategy(advt_data_t* adv, arch_master_info_t& arch_master_info);
    bool filter_aspect_ratio(im::remix::QueryContext* q_ctx, advt_data_t* adv, adrest_program_info_t & pinfo);
    bool is_fliter_aspect_ratio(im::remix::QueryContext* q_ctx, uint32_t mt_id, uint32_t width, uint32_t height);
    int judge_architecture_master_strategy(im::remix::QueryContext* q_ctx);
    int architecture_master(im::remix::QueryContext* q_ctx, advt_data_t* adv);
    int insert_new_element(im::remix::QueryContext* q_ctx, advt_data_t* adv, adrest_program_info_t pinfo, uint32_t archi_strategy, uint32_t etype);
    int new_element_assign_pic_info(advt_data_t* adv, std::vector<std::string>& url_vec,
            std::vector<std::string>& csid_vec, std::vector<std::string>& extra_content_vec,
            adrest_program_info_t& new_pinfo);
    int new_element_assign_video_info(advt_data_t* adv, std::vector<std::string>& url_vec,
            std::vector<std::string>& csid_vec, std::vector<std::string>& extra_content_vec,
            adrest_program_info_t& new_pinfo);
    int prog_mt_filter(im::remix::QueryContext* q_ctx, advt_data_t* adv);
    int video_length_filter(im::remix::QueryContext* q_ctx, advt_data_t* adv);
    int check_video_length(im::remix::QueryContext* q_ctx, advt_data_t* adv, std::vector<uint64_t>& video_vector);
    bool title_dedup(im::remix::QueryContext* q_ctx, uint64_t title_sign);
    static bool video_dedup(im::remix::QueryContext* q_ctx, uint64_t video_sign);
    bsl::string get_comb_key(prog_material_comb_t& comb_info);
    bsl::string get_comb_key_new(prog_material_comb_t& comb_info, uint64_t idea_id);
    int fill_comb_vec_sec_stage_from_comb_vec_fir_stage(im::remix::QueryContext* q_ctx, advt_data_t* adv);
    int assign_comb_vec_fir_stage_by_comb_vec_sec_stage(im::remix::QueryContext* q_ctx, advt_data_t* adv);
    int adv_stage_select(im::remix::QueryContext* q_ctx, advt_data_t* adv);
    int get_random_material_fir_stage(im::remix::QueryContext* q_ctx, advt_data_t* adv);
    int get_comb_materail_based_on_compete_to_quit(im::remix::QueryContext* qctx, advt_data_t* adv);
    
    int get_mtq_key(
            advt_data_t* adv,    
            dynamic_material_info& mat,
            bsl::string& key);
    int add_material_comb_mtq(im::remix::QueryContext* qctx, advt_data_t* adv_data);
    int insert_video_mtq(
            advt_data_t* adv_data, 
            uint64_t video_sign,
            dynamic_material_info& ads_info);
    int insert_pic_mtq(
            advt_data_t* adv_data, 
            std::string csid,
            dynamic_material_info& ads_info);

    //program batch explore
    void sort_title_and_pic_vec_by_element_q(advt_data_t* adv);
    void sort_comb_vec_by_element_q(advt_data_t* adv);
    void get_two_comb_vec_by_xbox(im::remix::QueryContext* q_ctx, advt_data_t* adv);
    advt_data_t* copy_one_program_adv(im::remix::QueryContext* q_ctx, advt_data_t* adv);
    int get_prog_comb_q(im::remix::QueryContext* qctx, advt_data_t* adv, prog_material_comb_t& comb);
    int sort_first_stage_comb(im::remix::QueryContext* q_ctx, advt_data_t* adv);
    int get_total_title_and_pic_vec(im::remix::QueryContext* q_ctx, advt_data_t* adv);
    void makeup_one_comb(adrest_program_info_t& title, adrest_program_info_t& pic, prog_material_comb_t& ret_comb);
    bool is_not_find_horizon_frame(im::remix::QueryContext* q_ctx, advt_data_t* adv, adrest_program_info_t& title,
            adrest_program_info_t& pic, std::set<std::string>& cur_idea_portrate_frames_set);
    int filter_frames_and_videos(advt_data_t* adv, std::set<std::string>& cur_idea_portrate_frames_set);
    int get_program_title_id_by_frame_replace_type_in_title(im::remix::QueryContext* q_ctx, 
            adrest_program_info_t& title, uint64_t& program_title_id);

    uint32_t mtid_etype_map(uint32_t mt_id);
    bool is_download_mt(uint32_t mt_id);

    //program titleq select
    static int thompson_opt(
            std::vector<thompson_opt_info_t> &thompson_opt_info_list,
            int confi_eshow, int confi_click, double epsilon,
            std::vector<int>& best_top, uint32_t best_material_size);
    static int select_best_with_epsilon_opt(
            std::vector<bool>& cold_boot,
            std::vector<int>& best_top,
            uint32_t element_num, double epsilon, uint32_t best_top_size);
    int assign_pic_info(
            advt_data_t* adv_data,
            std::string csid,
            uint32_t mt_id);
    int assign_video_info(
            advt_data_t* adv_data,
            uint64_t video_sign,
            uint32_t mt_id);
    int assign_title_info(
            advt_data_t* new_adv,
            uint64_t title_sign);
    std::string select_pic_by_pri(
        advt_data_t* adv_data,
        im::remix::QueryContext* qctx, 
        std::vector<std::string> small_pic_vec,
        std::vector<std::string> big_pic_vec,
        std::vector<std::string> set_pic_vec,
        std::vector<std::string> multi_pic_vec);
    int get_material_set(
            im::remix::QueryContext* q_ctx, 
            advt_data_t* adv);
    static bool is_video_mtid(uint32_t mt_id);
    std::string get_sig_pic_url(
        advt_data_t* adv_data,
        std::string pic_sign);
    uint64_t get_sig_pic_id(
        advt_data_t* adv_data,
        std::string pic_sign);


    // advanced style
    void advanced_style_plugin(
            advt_data_t* adv,
            im::remix::QueryContext* q_ctx, int src_id);
    bool is_advanced_style_plugin_mt_filter(
            advt_data_t* adv,
            im::remix::QueryContext* q_ctx,
            int src_id,
            uint32_t advanced_style_mtid);


    bool is_hit_mt_set(im::remix::QueryContext* q_ctx, advt_data_t* adv, uint32_t pic_type);
    int get_src_mt_set(im::remix::QueryContext* qctx);
    bool is_filter_video_length(im::remix::QueryContext* q_ctx, uint32_t duration);
    int get_video_frame_material(im::remix::QueryContext* qctx);
    int get_edit_img_material(im::remix::QueryContext* qctx);
    int image_enhancement_blacklist(advt_data_t* adv);
    int image_enhancement_process(im::remix::QueryContext* qctx);
    uint32_t get_mt_id_from_json_id(advt_data_t* adv, uint64_t input_json_id);
    int advanced_style_plugin_by_thompson(advt_data_t* adv, im::remix::QueryContext* q_ctx, int src_id);
    int get_advanced_style_eshow_clk_conv(
        advt_data_t* adv_data,
        dict::AdvancedStyleThompsonDataDict& thompson_data_res,
        std::map<uint64_t,thompson_opt_info_t>& thompson_opt_info_list);
    int advanced_style_thompson_opt(
        std::map<uint64_t,thompson_opt_info_t>& thompson_opt_info_list, 
        advt_data_t* adv_data,
        uint64_t& select_advanced_mt_id,
        std::string& select_advanced_json_style);
    bool is_hit_advanced_style_mt(uint32_t mt_id);
    
private:
    void fill_newstylelist_by_dict(advt_data_t* adv);
    void make_adrest_request(im::remix::QueryContext* q_ctx, feed::FeedAdrestReq* adrest_request);
    int parse_adrest_response(im::remix::QueryContext* q_ctx, feed::FeedAdrestRes* adrest_response);
    int append_likes_shares_combmt_exp(im::remix::QueryContext* q_ctx, advt_data_t* adv);

    // form front process
    int form_front_process_exp(im::remix::QueryContext* q_ctx, advt_data_t* adv);
    int form_front_process_newstyle_exp(
        im::remix::QueryContext *q_ctx,
        advt_data_t& adv_data,
        adrest_newstyle_info_t& newstyle_item,
        const feed::feedas::new_dict::z::FormFrontWhiteListDict::V* table_whitelist_ptr,
        bool is_origin_form_comp);

    // call to action
    int append_call_to_action_combmt_exp(im::remix::QueryContext* q_ctx, advt_data_t* adv);
    bool hit_blacklist_mt(im::remix::QueryContext* q_ctx, bsl::string& adv_mts);

    // call to action text thompson opt
    int get_text_eshow_clk_conv(
        advt_data_t* adv,
        std::map<std::string, thompson_opt_info_t>& thompson_opt_info_map,
        dict::CallToActionThompsonDataDict& newstyle_info_res);
    int prepare_call_to_action_material(
        im::remix::QueryContext* q_ctx,
        advt_data_t* adv);
    int prepare_call_to_action_srcid_material(
        im::remix::QueryContext* q_ctx,
        advt_data_t* adv);

    // ====== dynamic ads ======
    void dynamic_ads_exp_blacklist(advt_data_t* adv);

    void set_adrest_ovlexp(im::rpc::GSTRpcController* cntl, im::remix::QueryContext* q_ctx);
    int process_program_idea(im::remix::QueryContext* qctx);
    int process_program_idea_light(im::remix::QueryContext* qctx);
    int get_available_light_framework_comb(im::remix::QueryContext* q_ctx, advt_data_t* adv_data);
    bool is_available_light_framework_comb(im::remix::QueryContext* q_ctx, advt_data_t* adv, 
            const dict::LightFrameworkCombInfo& prog_light_framework_comb_info);
    bool insert_light_framework_comb(im::remix::QueryContext* q_ctx, advt_data_t* adv, 
            const dict::LightFrameworkCombInfo& prog_light_framework_comb_info);
    int get_total_title_and_pic_set(im::remix::QueryContext* q_ctx, advt_data_t* adv);
    int assign_comb_info(advt_data_t* adv_data, const prog_material_comb_t& comb_info);
    // pastore refactor
    int parse_pastore_program_response(
            im::remix::QueryContext* q_ctx, advt_data_t* adv,
            const feed::SeekAdInfoResSetItem& adrest_item);
    int parse_pastore_program_idea(
            im::remix::QueryContext* ctx, advt_data_t& adv,
            const feed::ProgramElementResItem& program_item);

    int process_pa_program_idea(
            im::remix::QueryContext* ctx,
            PaAdrestProcessQueryCtx* pa_ctx, advt_data_t& adv);
    int render_pa_prog_idea(im::remix::QueryContext* ctx,
            PaAdrestProcessQueryCtx* pa_ctx, advt_data_t& adv);
    int render_pa_prog_image(im::remix::QueryContext* ctx,
            PaAdrestProcessQueryCtx* pa_ctx, advt_data_t& adv);
    int render_pa_prog(im::remix::QueryContext* ctx,
            PaAdrestProcessQueryCtx* pa_ctx, advt_data_t& adv);
    int pack_pa_prog_result(im::remix::QueryContext* ctx,
            PaAdrestProcessQueryCtx* pa_ctx, advt_data_t& adv);
    template <typename T>
    int get_ordered_content_after_render(T& element, 
            std::vector<std::string>& ordered_content_after_render);
    template <typename T> 
    int pack_pastore_prog_element(advt_data_t& adv, T* idea);
   
    // 门店广告渲染函数
    int render_store(im::remix::QueryContext* ctx,
            PaAdrestProcessQueryCtx* pa_ctx, advt_data_t& adv);
    int pack_store_newstyle_list(advt_data_t& adv, PaIdea* idea);

    // wx_game 前卡
    bool is_wx_game_qianka(advt_data_t* adv, aspreq_data_t& aspreq_data);
}; // class AdrestProcessQueryCtx

} // namespace feedas
} // namespace feed

#endif
