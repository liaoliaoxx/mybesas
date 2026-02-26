#ifndef APP_ECOM_FEED_FEEDAS_PA_ADREST_PROCESS_MODULE_H
#define APP_ECOM_FEED_FEEDAS_PA_ADREST_PROCESS_MODULE_H

#include <stdlib.h>
#include <optional>
#include <functional>
#include <base/object_pool.h>
#include <base/containers/flat_map.h>
#include <json_to_pb.h>
#include <bsl/pool.h>
#include <bsl/pool/bsl_cachedpoolappend.h>
#include "bsl/var/IVar.h"
#include "bsl/ResourcePool.h"
#include "bsl/var/JsonDeserializer.h"
#include "bsl/var/JsonSerializer.h"
#include "remix_pub.h"
#include "pbrpc_base_module.h"
#include "feedas_gflags.h"
#include "feedas_adv_data.h"
#include "feedas_bvar.h"
#include "xbox_parallel_request_manager.h"
#include "pa_mt_conf.h"
#include "pa_renderer.h"
#include "pa_constants.h"
#include "store_gps_info.h"
#include "pa_dict_match_trie.h"
#include "pa_huitu_video_updater.h"
#include "adrest.pb.h"
#include "pa_product_material.pb.h"
#include "store_material.pb.h"
#include "store_material_xbox.pb.h"
#include "pa_material_xbox.pb.h"
#include "pa_dict.pb.h"

namespace feed {
namespace feedas {

template <typename T>
using optional_ref = std::optional<std::reference_wrapper<T>>;

typedef base::FlatMap<uint64_t, const char*> FinalFieldMap;

// 门店物料是否有效状态
enum AdrestContentFlag {
    ADREST_CONTENT_INVALID = 0,
    ADREST_CONTENT_VALID = 1
};

struct ExrtExtraInfo {
    const char* imp_ext;
    const char* clk_ext;
    const char* dp_ext;
    ExrtExtraInfo() : imp_ext(nullptr), clk_ext(nullptr), dp_ext(nullptr) {}
};

class PaProdMaterialParallelRequest;
class PaAdrestProcessQueryCtx;

class PaAdrestMonitor {
public:
    PaAdrestMonitor() {};

    void clear();
    void record_adv(advt_data_t& adv);
    void record_final_adv(advt_data_t& adv);
    void record_shown_adv(advt_data_t& adv);
    void flush_monitor(PaAdrestProcessQueryCtx* pa_adrest_ctx);

    uint32_t pa_adv_count;
    uint32_t pa_product_creative_adv_count;
    uint32_t pa_campaign_creative_adv_count;
    uint32_t pa_ecomstore_campaign_adv_count;
    uint32_t pa_ecomstore_campaign_direct_adv_count;
    uint32_t pa_ecomstore_campaign_redirect_adv_count;
    uint32_t pa_ecomstore_product_adv_count;
    uint32_t product_count;

    uint32_t store_adv_count;
    uint32_t store_count;
    
    uint32_t product_xbox_miss_count;
    uint32_t product_xbox_error_count;
    uint32_t store_xbox_miss_count;
    uint32_t store_xbox_error_count;

    uint32_t pa_filtered_adv_count;
    uint32_t pa_filtered_product_count;
    uint32_t store_filtered_adv_count;

    uint32_t pa_adv_final_count;
    uint32_t store_adv_final_count;
    std::vector<uint32_t> pa_adv_match_type_final_count;
    std::vector<uint32_t> store_adv_match_type_final_count;

    uint32_t pa_adv_shown_count;
    uint32_t store_adv_shown_count;
};

class PaStyleCtx {
public:
    PaStyleCtx() {};
public:
    uint32_t flow_type;
    uint32_t province_id;
    uint32_t city_id;
    uint32_t district_id;
    uint32_t region_id;
    pa::dsp::interface::OS os; 
    pa::dsp::interface::Age age; 
    pa::dsp::interface::Gender gender;
    pa::dsp::interface::Education edu;
    uint32_t ip;
    std::string ipv6;
    std::string device_brand;
    uint32_t device_price;
    uint32_t device_brand_id;
    uint32_t device_price_id;

    std::string device_id; // normalized device id
    std::string md5_device_id;
    std::string base64_device_id;

    std::string cu_id;
    std::string baidu_id;
    std::string passport_id;

    std::string search_id;
    uint64_t src_id;
    uint64_t cmatch_id;
    uint32_t external_flow_type;

    std::string app_pkg_name;
    std::string app_version;

    std::unordered_map<uint64_t, uint64_t> exrt_sessid_map;
    std::unordered_map<uint64_t, std::string> string_type_exrt_sessid_map;
    std::unordered_map<uint64_t, ExrtExtraInfo> ideaid_to_exrt_info_map;

    uint64_t pic_size_width;
    uint64_t pic_size_height;
    bsl::hashmap<uint64_t, std::pair<uint32_t, uint32_t> > mt_size_info_map;
   
    // 组件MT黑名单
    // sign列表，为当前request不支持的mt/组件mt集合的sign
    // 即：sign(mt_id, comp_mt_id0, comp_mt_id1, ...)，mt_id在前，comp_mt_id需排序
    std::unordered_set<uint64_t> comp_mt_sign_blacklist;
    std::unordered_map<uint64_t, size_t> comp_mt_mask_idx_map;
    // 组件MT掩码位映射表
    std::set<uint64_t> original_filter_mts;
    std::set<uint64_t> pa_filter_mts;
    std::vector<uint64_t> mt_filter_ids_to_bs;

    std::unordered_set<uint64_t> replace_mts;

    // video
    uint32_t max_duration;
    uint32_t max_capacity;
    
    GpsInfo gps_info;
    uap::utility::ei_transformer::mizong::UserLocations dummy_user_locations;
    uap::utility::ei_transformer::mizong::UserLocations* user_locations;

    int init() {
        if (mt_size_info_map.create(MT_MAP_LIMIT) != 0) {
            CFATAL_LOG("mt size info map init failed");
            return -1;
        }
        if (CARRAY_SIZE(COMP_MT_MASK_LIST) + MAIN_MT_BASE_BITS > 64) {
            CFATAL_LOG("too many component mt id");
            return -1;
        }
        comp_mt_mask_idx_map.clear();
        for (size_t i = 0; i < CARRAY_SIZE(COMP_MT_MASK_LIST); ++i) {
            comp_mt_mask_idx_map[COMP_MT_MASK_LIST[i]] = i + MAIN_MT_BASE_BITS;
        }

        replace_mts.clear();
        for (auto replace_mt : PD()->pa_opt_imgurl_replace_conf->opt_img_mt_id()) {
            replace_mts.insert(replace_mt);
        }
        return 0;
    }

    void clear();

    template<typename _tCompMtIds, typename _tMtIdGetter>
    uint64_t get_comp_mt_sign(uint64_t mt_id,
            _tCompMtIds &comp_mt_ids, _tMtIdGetter &getter) {
        static const uint64_t MAIN_MT_BASE = (1LLU << MAIN_MT_BASE_BITS);
        static const uint64_t MAIN_MT_MASK = MAIN_MT_BASE - 1;

        if (mt_id > MAIN_MT_BASE) {
            CFATAL_LOG("unexpected mt_id: %llu", mt_id);
            return 0LLU;
        }
        
        uint64_t sign = mt_id & MAIN_MT_MASK; // 低MAIN_MT_BASE_BITS位给主mt_id
        for (auto &comp_mt_id : comp_mt_ids) {
            auto iter = comp_mt_mask_idx_map.find(getter(comp_mt_id));
            if (iter != comp_mt_mask_idx_map.end()) {
                sign |= (1LLU << iter->second);
            }
        }
        return sign;
    }

    bool get_exrt_sessid(
            uint64_t idea_id, uint64_t *sessid, 
            std::string* new_sessid, bool* is_new_session) const;
    
    bool get_exrt_sessid(uint64_t idea_id, uint64_t custid, uint64_t *sessid,
            std::string* new_sessid, bool* is_new_session) const;

    bool has_valid_image_size(uint64_t mt_id) {
        if (mt_id != 0) {
            // mt指定size
            if (auto it = mt_size_info_map.find(mt_id)) {
                return it->second.first != 0 && it->second.second != 0;
            }
        }
        // 全局size
        return pic_size_width != 0 && pic_size_height != 0;
    }

    template<typename _tMtList>
    void parse_pa_filter_mts(PaMtConfData* mt_conf, _tMtList &mt_list) {
        for (auto mt_id : mt_list) {
            CDEBUG_LOG("parse pa filter mt id:%d", mt_id);
            // attach mt id
            if (mt_id == static_cast<uint32_t>(MINI_APP_MT_ID)) {
                CDEBUG_LOG("filter attach mt id:%lu", mt_id);
                pa_filter_mts.emplace(mt_id);
            }
            original_filter_mts.emplace(mt_id);

            const std::vector<uint64_t>* filter_mts = mt_conf->convert_mt_to_pa_new(mt_id);
            if (!filter_mts) {
                continue;
            }
            pa_filter_mts.insert(filter_mts->begin(), filter_mts->end());
        }
    }
};

class PaProduct {
public:
    typedef std::map<int, const char*> PCharMap;
    
    const static size_t MAX_PRODUCT_FILED_CAPACITY = 128;
    
    PaProduct() {
        field_map.init(MAX_PRODUCT_FILED_CAPACITY);
        diff_ori_field_map.init(MAX_PRODUCT_FILED_CAPACITY);
        clear();
    }
    void clear() {
        product_id = 0;
        page_id = 0;
        mk_longitude_str = "";
        mk_longitude = 0.0;
        mk_latitude_str = "";
        mk_latitude = 0.0;
        distance = 0.0;
        biz_rgn = 0;
        province_id = 0;
        city_id = 0;
        is_valid = true;
        is_sec_kill = false;
        PROTOBUF_CLEAR(store::StoreInfo, adrest_store);
        raw_store.clear();
        PROTOBUF_CLEAR(pa::dsp::adrest::Product, adrest_product);
        raw_product.clear();
        huitu_videos.clear();
        field_map.clear();
        diff_ori_field_map.clear();
        image_key_url_map.clear();
        diff_ori_image_key_url_map.clear();
    }

    uint64_t product_id;
    // 门店
    uint64_t page_id;
    std::string mk_longitude_str;
    double mk_longitude;
    std::string mk_latitude_str;
    double mk_latitude;
    double distance;
    uint64_t biz_rgn;
    uint64_t province_id;
    uint64_t city_id;
    // valid flag，默认为true
    // 在请求adrest之前都是true，因为无法确定product的有效性
    // 在请求adrest之后，如果idea的final_product无效，则直接剔除该adv
    // 门店：请求xbox前设置为false，如果请求成功则设置为true；门店优选不影响该值
    bool is_valid;
    bool is_sec_kill;

    pa::dsp::adrest::Product adrest_product;
    std::string raw_product;
    
    store::StoreInfo adrest_store;
    std::string raw_store;
    
    std::string huitu_videos;
    // 统一解析后格式
    FinalFieldMap field_map;
    // paadrest 返回的图片物料(image, image_index_x)
    // 对于单品三图，默认优先使用主图（image），然后再尝试使用moreimage(image_index_x)
    // PCharMap根据字符串进行key排序，保证优先使用主图
    PCharMap image_key_url_map;

    // 原始的商品信息, 只记录有变更的部分(例如, 被优化流替换), 用于在特殊场景下使用商品的原始信息
    FinalFieldMap diff_ori_field_map;
    // 原始的商品图片信息, 只记录有变更的部分(例如, 被优化流替换), 用于在特殊场景下使用商品的原始信息
    PCharMap diff_ori_image_key_url_map;
};

class PaAttachedStyle {
public:
    uint64_t mt_id;
    std::string mt_json;

    PaAttachedStyle() {
        clear();
    }
    PaAttachedStyle(uint64_t m, const char* mj) {
        mt_id = m;
        mt_json = mj;
    }

    void clear() {
        mt_id = 0;
        mt_json.clear();
    }
};

class PaImageSelector;

class PaImageDesc {
public:
    PaImageDesc() {
        clear();
    }
    void clear();
public:
    // 原始key
    char original_key[SMALL_STR_LEN];
    // 扩展后的key
    char key[SMALL_STR_LEN];
    // 不考虑扩展部分的key
    char base_key[SMALL_STR_LEN];
    // image url明文
    char url[MAX_FINAL_URL_LEN];
    // mt配置中对image样式要求，不能为空
    const pa::dsp::requirement::Image* image_requirement;
    // 浮层字符串
    char float_text[SMALL_STR_LEN];
    // 水印样式
    char watermark_mt[SMALL_STR_LEN];
    // 图片文字描述
    char text[SMALL_STR_LEN];
    // 图片文字描述2
    char text_2[SMALL_STR_LEN];
    // 图片点击url，目前只有橱窗支持图片有不同的url
    char target_url[MAX_FINAL_URL_LEN];
    // NaUrl，橱窗专用字段
    char na_url[MAX_FINAL_URL_LEN];
    // RZ采样参数
    char rz_param[SMALL_STR_LEN];
    // 水印、替换、浮层等template
    const char* url_template;
    const char* float_text_template;
    const char* watermark_template;
    const char* image_replace_template;
    const char* image_text_template;
    const char* image_text_2_template;
    const char* image_target_url_template;
    const char* na_url_template;
    // 是否扩展key，并非有下标即为扩展key，而是key != original_key
    bool is_expand;
    // 扩展下标,和is_expand无关
    int expand_index;
    // dhash，图片相似性去重
    static const int DHASH_SIZE = 4;
    bool has_dhash;
    uint64_t dhash[DHASH_SIZE];
    // product_id，仅橱窗时使用
    std::string product_id;
    bool has_product_template;
};

struct PaProgramElementItem {
public:
    PaProgramElementItem(const feed::ProgramElementResItem& element); 
    PaProgramElementItem(const PaProgramElementItem& element);

    void clear();
    // 是否图片元素
    bool is_image_element() {
        return etype == SMALL_PIC || etype == BIG_PIC || etype == PIC_SET;
    };
    // 是否标题元素
    bool is_title_element() {
        return etype == TITLE;
    };
    // 是否视频元素
    bool is_video_element() {
        return etype == VIDEO_NORMAL || etype == VIDEO_ERECT;
    };
public:
    // 元素基本信息
    // 元素id
    uint64_t element_id; 
    // 元素类型：1标题，2小图，3大图，4三图, 5横版视频, 6竖版视频
    uint32_t etype; 
    // 元素的mtid，mtid与etype有映射关系
    uint64_t element_mt_id;
    // 每个元素对应一个mt_requirement
    const PaMtRequirement* mt_requirement;
    // 该元素支持的慧图模板列表
    std::vector<pa_huitu_index_t*> huitu_index_list;
    // 优选后的慧图模板
    pa_huitu_index_t* huitu;
    // 指向原始bs返回的指针, 用来获取元素其他字段，避免拷贝
    const feed::ProgramElementResItem *bs_element; 

    // 渲染相关字段
    // 和etype对应，为标题或者视频链接待渲染字段
    std::vector<pa_idea_field_t> other_field_vec;
    // 和etype对应，为图片链接待渲染字段
    std::vector<PaImageDesc> image_field_vec;
    // 渲染后的content
    FinalFieldMap content_after_render_map;
    // content_after_render_map排序后结果,如果需要返回给as需要用此字段
    std::vector<std::string> ordered_content_after_render;
    // 是否合法元素
    bool is_valid;
};

class PaIdea {
public:
    const static size_t MAX_IDEA_FILED_CAPACITY = 256;
    
    PaIdea() {
        final_field_map.init(MAX_IDEA_FILED_CAPACITY);
        trans_material_map.init(MAX_IDEA_FILED_CAPACITY);
        clear();
    }

    void clear();

    bool has_prod_video_url() {
        for (auto & idea_field : idea_field_vec) {
            if (idea_field.key == IDEA_VIDEO_KEY && idea_field.value == PA_VIDEO_PREFIX_KEY) {
                CDEBUG_LOG("has prod video");
                return true;
            }
        }
        return false;
    }

    bool can_element_combine_idea();

    uint64_t adv_winfo_id;
    uint64_t idea_id;
    uint64_t com_idea_id;

    pa::dsp::adrest::Idea adrest_idea;

    std::vector<pa_idea_field_t> idea_field_vec;
    FinalFieldMap final_field_map;
   
    std::vector<PaImageDesc> image_field_vec;
    std::vector<PaImageDesc> other_image_field_vec;

    FinalFieldMap trans_material_map;

    const PaMtRequirement* mt_requirement;

    pa_huitu_index_t* final_huitu_index;
    uint64_t huitu_id;
 
    char final_mt_content[MAX_FINAL_MT_CONTENT_LEN];
    char final_desc[MAX_DESC_TITLE_LEN];
    char final_title[MAX_DESC_TITLE_LEN];
    char final_click_url[MAX_FINAL_URL_LEN];
    char final_show_url[MAX_FINAL_URL_LEN];

    std::vector<PaAttachedStyle> attached_style_list;

    uint32_t video_duration;
    uint32_t video_capacity;
   
    uint32_t image_type;
    bool is_conf_image_index;
    std::vector<int> conf_image_index;

    uint32_t dync_title_has_user_id;
    uint32_t dync_title_is_full_flow_ad;
    uint32_t dync_title_is_mingtou_ad;
    uint32_t dync_title_replace_dict_version;
    uint32_t dync_title_hit_cmatch;
    uint32_t dync_title_hit_flow;
    uint32_t dync_title_do_replace;
    uint32_t dync_title_is_white_list_ad;
    uint32_t dync_title_optimize_no_replace;
    bool has_dync_title;

    std::vector<PaProgramElementItem> program_element_item_list;

    std::string horizontal_poster;
    std::string bottom_picture;
    std::string vertical_video;
    std::string vertical_poster;
    std::string video_text1;
    std::string video_text2;

    std::string download_url_type;
    std::string download_app_name;
    std::string download_apk_name;
    std::string download_app_id;
    std::string download_doc_id;
    std::string download_app_version;

    std::string download_developer_name;
    uint32_t download_has_permission;
    std::string download_privacy_url;
    float download_app_score;
    std::string download_permission_hex;

    std::string download_ios_app_url;

    uint32_t mt_trans_type;
    uint64_t feedas_ori_mt_id;
    uint64_t pa_prog_mt_id;
};

class PaProdMaterialParallelRequest : public XboxParallelRequest {
public:
    PaProdMaterialParallelRequest() : 
        _key_size(0),
        _q_ctx(NULL) {}
    ~PaProdMaterialParallelRequest() {}
    int fill_request(xbox::XboxHandle* handler);
    int parse_response(xbox::XboxHandle* handler);
    int set_data(im::remix::QueryContext* ctx);
    void clear() {
        _key_size = 0;
        _q_ctx = NULL;
    };
private:
    int _key_size;
    im::remix::QueryContext* _q_ctx;
    
    int parse_product(PaProduct& product, bool is_sec_kill);
    int parse_product_by_json(PaProduct& product);
    int parse_product_by_raw(PaProduct& product);
    int parse_product_by_json_to_proto(PaProduct& product);
    int parse_product_by_proto(const feed::feedas::pa_material::ShantouPaadrestNew& product_info, 
        PaProduct* product);
    int set_product_specific_fields(PaProduct* product);

    int parse_sec_kill(const bsl::var::IVar& sec_kill_info, 
            base::FlatMap<uint64_t, const char*>& sec_kill_info_map);
    const char* parse_city_value(const std::string& city_price_str);
    const char* parse_city_value(const std::string& city_price_str, uint32_t city_id);

    int check_product_field(advt_data_t* adv);
};

class StoreMaterialParallelRequest : public XboxParallelRequest {
public:
    StoreMaterialParallelRequest() : 
        _key_size(0),
        _q_ctx(NULL) {}
    ~StoreMaterialParallelRequest() {}
    int fill_request(xbox::XboxHandle* handler);
    int parse_response(xbox::XboxHandle* handler);
    int set_data(im::remix::QueryContext* ctx);
    void clear() {
        _key_size = 0;
        _q_ctx = NULL;
    };
private:
    int _key_size;
    im::remix::QueryContext* _q_ctx;
    
    const char* parse_city_value(const std::string& city_price_str);
    const char* parse_city_value(const std::string& city_price_str, uint32_t city_id);
};

class PaAdrestProcessProcData : public im::remix::ModBaseProcData {
public:
    virtual int initialize(const im::remix::RemixConfUnit* module_conf_unit) {
        CTRACE_LOG("pa adrest process proc data initialize");
        _title_blackwords_trie.init("./data", "pa_title_blackwords_trie.txt");
        _mt_conf_data.init();
        return 0;
    }

    int reload(const im::remix::RemixConfUnit *module_conf_unit) {
        _title_blackwords_trie.reload();
        _mt_conf_data.reload();
        return 0;
    }

    DictMatchTrie& get_title_blackwords_trie() {
        return _title_blackwords_trie;
    }

    PaMtConfData& get_mt_conf_data() {
        return _mt_conf_data;
    }
private:
    DictMatchTrie _title_blackwords_trie;
    PaMtConfData _mt_conf_data;

    friend class PaAdrestProcessModule;

}; // class PaAdrestProcessProcData

class PaAdrestProcessQueryCtx : public im::remix::ModBaseQueryContext {
public:
    class StoreDistanceCompare {
    public:
        void set_ctx(PaAdrestProcessQueryCtx* ctx) {
            _ctx = ctx;
        }
        bool operator()(const uint64_t left, const uint64_t right) const {
            if (_ctx == NULL) {
                CFATAL_LOG("ctx is NULL!");
                return false;
            }
            PaProduct* left_store = _ctx->get_store(left);
            PaProduct* right_store = _ctx->get_store(right);
            if (left_store == NULL || right_store == NULL) {
                CFATAL_LOG("failed to get store, left[%llu], right[%llu]", left, right);
                return false;
            }
            if (left_store->distance != right_store->distance) {
                return left_store->distance < right_store->distance;
            }
            return left < right;
        }
    private:
        PaAdrestProcessQueryCtx* _ctx;
    };
public:
    PaAdrestProcessQueryCtx() { 
        _replace_buf_1 = NULL;
        _replace_buf_2 = NULL;
        _replace_final_buf = NULL;
    }

    virtual int init_context() {
        CTRACE_LOG("pa adrest process query ctx init context");

        if (FLAGS_enable_pastore_refactor) {
            if (_style_ctx.init() != 0) {
                CFATAL_LOG("request context init failed");
                return -1;
            }
            _env_template_map.init(MAX_ENV_TEMPLATE_CAPACITY);
            _opt_tpl_map.init(MAX_ENV_TEMPLATE_CAPACITY);
            _slide_pic_field_map.init(MAX_SLIDE_PIC_CAPACITY);
            
            _replace_buf_1 = new (std::nothrow) char[MAX_FINAL_URL_LEN + 1];
            _replace_buf_2 = new (std::nothrow) char[MAX_FINAL_URL_LEN + 1];
            _replace_final_buf = new (std::nothrow) char[MAX_FINAL_URL_LEN + 1];

            if (_replace_buf_1 == NULL || _replace_buf_2 == NULL 
                    || _replace_final_buf == NULL) {
                CFATAL_LOG("new render buf failed");
                return -1;
            }

            clear();
        }
        return 0;
    }

    virtual int clear();

    void record_notice_log(im::remix::QueryContext* q_ctx);
    // 添加监控项
    void record_monitor_items(im::remix::QueryContext* qctx);

    void set_query_ctx(im::remix::QueryContext* ctx) {
        _q_ctx = ctx;
    }

    void set_title_blackwords_trie(DictMatchTrie* trie) {
        _title_blackwords_trie = trie;
    }

    DictMatchTrie* get_title_blackwords_trie() {
        return _title_blackwords_trie;
    }

    std::unordered_map<uint64_t, uint32_t>& get_product_key_index_map() {
        return _product_key_index_map;
    }
    
    std::unordered_map<uint64_t, uint32_t>& get_store_key_index_map() {
        return _store_key_index_map;
    }
    
    void set_mt_conf(PaMtConfData* mt) {
        _mt_conf = mt;
    }
    
    PaMtConfData* get_mt_conf() {
        return _mt_conf;
    }

    PaAdrestMonitor& get_monitor() {
        return _monitor;
    }

    PaStyleCtx& get_style_ctx() {
        return _style_ctx;
    }

    FinalFieldMap& get_env_template_map() {
        return _env_template_map;
    }

    std::vector<PaProduct*>& get_product_vec() {
        return _product_vec;
    }

    std::vector<PaIdea*>& get_idea_vec() {
        return _idea_vec;
    }
    
    std::unordered_map<uint64_t, uint32_t>& get_pa_idea_index_map() {
        return _pa_idea_index_map;
    }
    std::unordered_map<uint64_t, uint32_t>& get_store_idea_index_map() {
        return _store_idea_index_map;
    }

    PaProduct* alloc_store(uint64_t store_id, uint64_t page_id) {
        PaProduct* store = base::get_object<PaProduct>();
        if (store) {
            store->clear();
            store->product_id = store_id;
            store->page_id = page_id;
        }
        return store;
    }

    PaProduct* alloc_product(uint64_t product_id = 0) {
        PaProduct* prod = base::get_object<PaProduct>();
        if (prod) {
            prod->clear();
            prod->product_id = product_id;
        }
        return prod;
    }

    PaProduct* get_unit(advt_data_t& adv, uint64_t product_id) {
        if (adv.is_pa_refactor) {
            return get_product(product_id);
        } else if (adv.is_store_refactor) {
            return get_store(product_id);
        }
        return NULL;
    }

    PaProduct* get_product(uint64_t product_id) {
        if (_product_key_index_map.end() != _product_key_index_map.find(product_id)) {
            uint32_t product_index = _product_key_index_map[product_id];
            if (product_index < _product_vec.size()) {
                return _product_vec[product_index];
            }
        } 
        return NULL;
    }
    
    PaProduct* get_store(uint64_t product_id) {
        if (_store_key_index_map.end() != _store_key_index_map.find(product_id)) {
            uint32_t product_index = _store_key_index_map[product_id];
            if (product_index < _product_vec.size()) {
                return _product_vec[product_index];
            }
        }
        return NULL;
    }
    
    PaIdea* alloc_idea(uint64_t winfo_id = 0, uint64_t idea_id = 0, uint64_t com_idea_id = 0) {
        PaIdea* idea = base::get_object<PaIdea>();
        if (idea) {
            idea->clear();
            idea->adv_winfo_id = winfo_id;
            idea->idea_id = idea_id;
            idea->com_idea_id = com_idea_id;
        }
        return idea;
    }

    PaIdea* get_idea(advt_data_t& adv) {
        if (adv.is_pa_refactor) {
            if(g_switches_on(prog_super_framework) && g_switches_on(pastore_prog_super_framework)) {
                return get_pa_idea(adv.com_idea_id);
            } else {
                return get_pa_idea(adv.idea_id);
            }
        } else if (adv.is_store_refactor) {
            if(g_switches_on(prog_super_framework) && g_switches_on(pastore_prog_super_framework)) {
                return get_store_idea(adv.com_idea_id);
            } else {
                return get_store_idea(adv.idea_id);
            }
        }
        return NULL;
    }

    PaIdea* get_pa_idea(uint64_t idea_id) {
        if (_pa_idea_index_map.end() != _pa_idea_index_map.find(idea_id)) {
            uint32_t idea_index = _pa_idea_index_map[idea_id];
            if (idea_index < _idea_vec.size()) {
                return _idea_vec[idea_index];
            }
        } 
        return NULL;
    }
    
    PaIdea* get_store_idea(uint64_t idea_id) {
        if (_store_idea_index_map.end() != _store_idea_index_map.find(idea_id)) {
            uint32_t idea_index = _store_idea_index_map[idea_id];
            if (idea_index < _idea_vec.size()) {
                return _idea_vec[idea_index];
            }
        } 
        return NULL;
    }

    Renderer& get_renderer() {
        return _renderer;
    }

    XboxParallelRequestManager& get_xbox_request_manager() {
        return _xbox_request_manager;
    }

    PaProdMaterialParallelRequest& get_product_material_request() {
        return _product_material_request;
    }

    StoreMaterialParallelRequest& get_store_material_request() {
        return _store_material_request;
    }
    
    char* get_to_buf(const char* from) {
        return from == _replace_buf_1 ? _replace_buf_2 : _replace_buf_1;
    }

    std::unordered_set<uint64_t>& get_opt_key_sign_whitemap() {
        return _opt_key_sign_whitemap;
    }

    std::unordered_set<uint64_t>& get_opt_prod_field_sign_whitemap() {
        return _opt_prod_field_sign_whitemap;
    }

    std::unordered_set<uint64_t>& get_conditinal_opt_img_key_whitemap() {
        return _conditinal_opt_img_key_whitemap;
    }

    std::unordered_set<uint64_t>& get_need_userid_control_key_whitemap() {
        return _need_userid_control_key_whitemap;
    }

    FinalFieldMap& get_opt_tpl_map() {
        return _opt_tpl_map;
    }

    void reset_white_map();
    
    std::unordered_map<uint64_t, std::string>* get_white_map(
            advt_data_t& adv, const char* p_key);

    void compact_adv_list(adv_list_t& advlist);

    void reorder_product_list(advt_data_t* adv, const std::vector<size_t>& order);

    void compact_product_list(advt_data_t* adv);

    int build_style_ctx();

private:
    const PaMtRequirement* get_mt_requirement(uint64_t mt_id);
    
    int parse_mt_content(advt_data_t& adv, PaIdea* idea);
    int select_element_huitu_template(advt_data_t& adv, PaIdea* idea);
    int get_etype_by_element_mt(uint64_t mt_id);

    int parse_store_by_proto(PaProduct& store, advt_data_t& adv);
    int sort_store(advt_data_t& adv);
    int sort_store_refine(advt_data_t& adv);
    size_t select_store(std::vector<uint64_t>& store_list);
    double calc_distance_from_user_to_store(PaProduct& store);
    
    // render idea
    int process_one_ad_idea(im::remix::QueryContext* ctx, advt_data_t& adv);
   
    int generate_user_template_map(FinalFieldMap& adv_info_map);
    int generate_time_template_map(FinalFieldMap& adv_info_map);
    int generate_device_id_template_map(FinalFieldMap& adv_info_map);
    int generate_adv_base_template_map(
            advt_data_t& adv, PaIdea* idea, FinalFieldMap& adv_info_map);
    int generate_deeplink_template_map(
            advt_data_t& adv, PaIdea* idea, FinalFieldMap& adv_info_map);
    int generate_app_download_template_map(
            advt_data_t& adv, PaIdea* idea, FinalFieldMap& adv_info_map);
    int generate_exrt_info_map(
            advt_data_t& adv, PaIdea* idea, FinalFieldMap& adv_info_map);
    int generate_product_outid_template_map(
            advt_data_t& adv, PaIdea* idea, FinalFieldMap& adv_info_map);
    int auto_convert_mt_for_campain_creative(
            bsl::ResourcePool* resource_pool, advt_data_t& adv, PaIdea* idea);
    int generate_img_service_template_map(FinalFieldMap& adv_info_map);
    bool is_mt_trans_supported(advt_data_t& adv, PaIdea* idea);
    void auto_convert_mt(advt_data_t& adv, PaIdea* idea, PaMtTransInfo* p_mt_trans_result);

    int pre_process_before_render_idea_key_value(advt_data_t& adv, PaIdea* idea);
    int pre_process_before_render_element_key_value(advt_data_t& adv, PaIdea* idea);
    void add_element_title_content_before_render(PaProgramElementItem& element);
    void add_element_image_content_before_render(PaProgramElementItem& element);
    void add_element_video_content_before_render(PaProgramElementItem& element);
    int add_element_image_desc(PaProgramElementItem& element, 
            const char* content, uint32_t idx = 0);
    int render_program_idea_element(advt_data_t& adv, PaIdea* idea);
    int render_image_element(advt_data_t& adv, 
            PaIdea* idea, PaProgramElementItem& element);
    int render_other_element(advt_data_t& adv, 
            PaIdea* idea, PaProgramElementItem& element);
    int generate_huitu_field_for_element_render(
            const pa_huitu_index_t *const p_huitu, FinalFieldMap& adv_info_map);

    int pre_process_for_convert_video(advt_data_t& adv, PaIdea* idea);
    int idea_huitu_ic_tpl_replace(advt_data_t& adv, PaIdea* idea);
    bool has_product_ic_image(PaProduct* prod);
    void get_best_match_tpl_size(const advt_data_t& adv, 
            const feed::feedas::dict::MtTransMaterialExDict& mt_trans_material_ex,
            uint32_t& best_tpl_width, uint32_t& best_tpl_height);
    bool is_trans_template_matched(const advt_data_t& adv, PaIdea* idea,
            const feed::feedas::dict::MtTransMaterialExDict::MaterialTemplate& tpl,
            uint32_t& best_tpl_width, uint32_t& best_tpl_height);
    int select_trans_material_images(const advt_data_t& adv, PaIdea* idea,  
            const feed::feedas::dict::MtTransMaterialExDict::MaterialTemplate& tpl);
    int add_material_image_sign(
            const feed::feedas::dict::MtTransMaterialExDict::MaterialTemplate& tpl,
            const char* key_sign_type, FinalFieldMap& trans_material_map,
            std::vector<uint64_t>& selected_image_key_signs);
    int check_and_add_material_image_key_sign(
            const feed::feedas::dict::MtTransMaterialExDict::MaterialTemplate& tpl,
            const FinalFieldMap& trans_material_map, 
            const char* ori_key, std::vector<uint64_t>& res);
    bool is_inner_r_width_height_matched(const char* material_image_url,
            const uint32_t inner_r_width, const uint32_t inner_r_height);
    int set_material_image_url(uint32_t require_image_num,
            std::vector<uint64_t>& selected_image_key_signs, FinalFieldMap& trans_material_map);
    int render_mt_trans_content(advt_data_t& adv, PaIdea* idea,
            const char* from, char* to, 
            int escape_type, FinalFieldMap* p_trans_map = NULL);
    int render_auto_convert_content(advt_data_t& adv, PaIdea* idea, 
            const char* from, char* to, int escape_type);
    int handle_not_download_app_ads(advt_data_t& adv, PaIdea* idea);
    int get_huitu_img_url(advt_data_t& adv, PaIdea* idea);

    int simulate_image_float_text(advt_data_t& adv, PaIdea* idea);
    int simulate_image_watermark(advt_data_t& adv, PaIdea* idea);
    int simulate_idea_image_replace(advt_data_t& adv, PaIdea* idea);
    int idea_dync_title_replace(advt_data_t& adv, PaIdea* idea);
    void log_idea_dync_title_replace_info(advt_data_t& adv, PaIdea* idea);
    int is_dync_title_hit_full_flow(advt_data_t& adv, PaIdea* idea, uint32_t& dict_version);
    int get_high_priority_user_id(std::string& user_id);
    int idea_dync_title_optimizer_select(bsl::ResourcePool* resource_pool,
            advt_data_t& adv, PaIdea* idea, PaProduct* product, const uint32_t& dict_version); 
    int parse_product_DI_title(
        bsl::ResourcePool* resource_pool,
        PaProduct* product, const uint32_t& dict_version,
        std::vector<std::pair<const char*, double> >& title_prob_pairs);
    bool is_dync_title_hit_ad_whitelist(advt_data_t& adv);
    int idea_dync_title_select(
            const feed::feedas::dict::IdeaDyncTitleDict& search_result, PaIdea* idea);

    int simulate_large_mt_huitu(advt_data_t& adv, PaIdea* idea);
    int simulate_large_mt(advt_data_t& adv, PaIdea* idea); 
    bool has_product_template(const char* str);

    // 优化流, 对value进行商品属性局部替换
    int do_tpl_inner_replace(
        advt_data_t& adv,
        const char* value, const FinalFieldMap* product_map,
        const feed::feedas::dict::PaProdFormalOptInfoDict& opt_res,
        char* &replaced_from);
    // 优化流, 对value进行完整替换
    int do_tpl_full_replace(
        advt_data_t& adv,
        const char* value, const FinalFieldMap* product_map,
        const feed::feedas::dict::PaProdFormalOptInfoDict& opt_res,
        char* &replaced_from);
    // 查询指定的条件下 特定的属性是否需要替换
    int get_formal_opt_res(
        uint64_t cmatch_id, uint64_t mt_id, uint64_t exp_id,
        const char* key, feed::feedas::dict::PaProdFormalOptInfoDict& opt_res);
    // 基于商品的类目信息 查询优化标题(模板)
    int gen_title_by_prod_category(
        advt_data_t& adv,
        const FinalFieldMap* product_map,
        const char* value,
        char* &replaced_from);
    // 是否特殊场景不需要图片优化(如慧图中的图片)
    bool is_skip_opt_image_condition(const advt_data_t& adv);
    // 计算商品类目签名(与上游保持一致)
    int get_prod_cate_sign(const std::string& str, uint32_t* sign);

    int render_idea_key_value(advt_data_t& adv, PaIdea* idea);
    int render_idea_key_value(advt_data_t& adv, PaIdea* idea, 
                            const char* key, const char* value,
                            char* dest, int dest_len, int replace_escape_type,
                            const std::unordered_map<uint64_t, std::string>* white_map,
                            const FinalFieldMap* product_map);
    int do_idea_template_field_replace(
        advt_data_t& adv, const char* key, const char* value, 
        const FinalFieldMap* product_map, char* &replaced_from);
    int get_idea_key_render_type(advt_data_t& adv, PaIdea* idea,
                            const char* key, uint64_t key_sign,
                            bool& is_image_related_key, bool& need_expand,
                            char* image_related_base_key, int len,
                            int& expand_start, int& expand_end);
    bool need_append_akey(advt_data_t& adv);
    int append_akey(advt_data_t& adv, char* monitor_url);

    int render_image_key_value(advt_data_t& adv, PaIdea* idea);
    int render_one_image(advt_data_t& adv, PaIdea* idea,
            PaImageDesc& image_desc, FinalFieldMap* product_map);
    int render_single_image_key_value(
            advt_data_t& adv, PaIdea* idea, PaImageDesc& image_desc, 
            const FinalFieldMap* product_map, 
            const PaMtRequirement* mt_requirement = NULL);

    int post_process_after_render_idea_key_value(advt_data_t& adv, PaIdea* idea);
    void generate_huitu_videoid(const std::string& video_url, std::string* p_out);
    int auto_convert_mt_exp(bsl::ResourcePool* pool, advt_data_t& adv, PaIdea* idea);
    void get_matched_mt_trans_imgsize(
            const feed::feedas::dict::MtTransMaterialDict& mt_trans_material,
                advt_data_t& adv, uint32_t& width, uint32_t& height);
    int generate_huitu_videoUrl(advt_data_t& adv, PaIdea* idea,
            const std::string& video_url, const std::string& video_id);
    int collect_trans_material_from_product(advt_data_t& adv, PaIdea* idea);
    int collect_trans_material_from_idea(advt_data_t& adv, PaIdea* idea);
    int mt_auto_convert_ex_render_material(advt_data_t& adv, PaIdea* idea);
    
    // render image
    int process_one_ad_image(im::remix::QueryContext* ctx, advt_data_t& adv);
    int clear_env();
    int pack_one_image(advt_data_t& adv, PaImageDesc& image_desc);
    int append_float_text(advt_data_t& adv, PaImageDesc& image_desc);
    int pack_image_url_with_param(advt_data_t& adv, PaImageDesc& image_desc);
    int pack_image_url(advt_data_t& adv, PaImageDesc& image_desc); 
    int final_select_image(advt_data_t& adv, PaIdea* idea);
    int render_slide_pic_tmpl(advt_data_t& adv, PaIdea* idea, int mt_image);
    int process_element_image(advt_data_t& adv, PaIdea* idea, 
            const std::string& image_service, uint32_t& flow_type);

    // render
    const char* prepare_mt_content(advt_data_t& adv);
    int trans_pa_prod_vv2h_mt(advt_data_t& adv);
    int process_one_ad_content(im::remix::QueryContext* ctx, advt_data_t& adv);
    void parse_attached_style_list(
            bsl::ResourcePool* resource_pool, 
            advt_data_t& adv, PaIdea* idea); 
    void video_duration_capacity_filter(advt_data_t& adv, PaIdea* idea);
    int select_one_element_for_idea(advt_data_t& adv, PaIdea* idea);
    int title_check_replace(advt_data_t& adv, PaIdea* idea);
    void element_filter_after_render(advt_data_t& adv, PaIdea* idea);
    bool video_duration_capacity_filter_new(advt_data_t& adv, PaIdea* idea, 
            const PaMtRequirement* mt_requirement, 
            FinalFieldMap field_map, uint64_t log_id); 
    // 商品类目cmatch idea_unit category 过滤 
    int pa_cmatch_apptu_category_filter(im::remix::QueryContext* q_ctx,
            advt_data_t& adv, FinalFieldMap product_map);

    // program idea
    int parse_program_idea_element(advt_data_t& adv, 
            const feed::ProgramElementResItem& element);

    int prod_program_idea_elements_replace(advt_data_t& adv, const PaProgramElementItem& element);
    int fill_element_content(
            std::string const& content, const feed::ProgramElementResItem* bs_element, uint32_t etype);

    int get_element_mt_by_prog_mt_and_etype(uint64_t prog_mt_id, uint32_t etype);
    
    // comp newstyle
    int parse_adrest_newstyle_list(advt_data_t& adv);

    int pack_one_ad(im::remix::QueryContext* ctx, advt_data_t& adv);
    int do_store_live_mt_transform(const char* mt_content, 
            advt_data_t& adv, PaIdea* idea);

    friend class AdrestProcessModule;
    friend class PaAdrestProcessModule;
    friend class PaProdMaterialParallelRequest;
    friend class StoreMaterialParallelRequest;

    static const char* _s_title_truncate_postfix;

    im::remix::QueryContext* _q_ctx;
    
    DictMatchTrie* _title_blackwords_trie; 
    PaMtConfData* _mt_conf;

    Renderer _renderer;

    XboxParallelRequestManager _xbox_request_manager;
    PaProdMaterialParallelRequest _product_material_request;
    StoreMaterialParallelRequest _store_material_request;

    PaAdrestMonitor _monitor;
    PaStyleCtx _style_ctx;

    std::unordered_map<uint64_t, uint32_t> _product_key_index_map;
    std::unordered_map<uint64_t, uint32_t> _store_key_index_map;
    std::vector<PaProduct*> _product_vec; // containing product of all pa advs
    
    std::unordered_map<uint64_t, uint32_t> _pa_idea_index_map;
    std::unordered_map<uint64_t, uint32_t> _store_idea_index_map;
    std::vector<PaIdea*> _idea_vec; // containing idea of all pastore advs
   
    // render idea使用
    FinalFieldMap _env_template_map;
    
    // 模版替换时使用到的key
    char* _replace_buf_1;
    char* _replace_buf_2;
    char* _replace_final_buf;
    
    // 各种模板参数的豁免设置
    std::unordered_map<uint64_t, std::string> _feedas_white_template_map;
    std::unordered_map<uint64_t, std::string> _other_white_template_map;
    std::unordered_map<uint64_t, std::string> _naurl_white_template_map;
    std::unordered_map<uint64_t, std::string> _target_url_white_template_map;
    std::unordered_map<uint64_t, std::string> _exposure_url_white_template_map;
    std::unordered_map<uint64_t, std::string> _feed_title_url_white_template_map;
    std::unordered_map<uint64_t, std::string> _ulk_url_template_map;

    // render image使用
    char _encoded_text[MAX_STR_BUFF_LEN + 1];
    char _ft_param[MAX_STR_BUFF_LEN + 1];
    char _image_url[MAX_STR_BUFF_LEN + 1];
    std::string _formated_text;
    std::string _image_param;

    FinalFieldMap _slide_pic_field_map;

    // 允许优化的 mt_content key 的 sign 白名单
    std::unordered_set<uint64_t> _opt_key_sign_whitemap;
    // 允许优化的 商品 field 的 sign 白名单
    std::unordered_set<uint64_t> _opt_prod_field_sign_whitemap;
    // 需要考虑特殊场景不替换的 key (主要是图片替换, 例如特殊的慧图模板下不需要替换)
    std::unordered_set<uint64_t> _conditinal_opt_img_key_whitemap;
    // 需要 userid 粒度白名单控制的 key
    std::unordered_set<uint64_t> _need_userid_control_key_whitemap;
    // 用于存储优化流替换数据的map
    FinalFieldMap _opt_tpl_map;
}; // class PaAdrestProcessQueryCtx

class PaAdrestProcessModule : public im::remix::UpstreamBaseModule {
public:
    PaAdrestProcessModule(const std::string& identifier): UpstreamBaseModule(identifier) {}

    DECLEAR_MODULE_PROC_DATA(PaAdrestProcessProcData)
    DECLEAR_MODULE_QUERY_CONTEXT(PaAdrestProcessQueryCtx)

    virtual im::remix::remix_ret_t register_conf() {
        PaAdrestProcessProcData* proc_data = get_proc_data();

        if (FLAGS_enable_pastore_refactor) {
             if (PaHuituVideoUpdater::get_instance()->start_update() != 0) {
                CFATAL_LOG("start huitu video updater failed");
                return im::remix::REMIX_ERROR;
            }
            CWARNING_LOG("succ start huitu video updater");

            if (proc_data->get_mt_conf_data().load(PD()->pa_mt_conf) != 0) {
                CFATAL_LOG("load mt conf data failed");
                return im::remix::REMIX_ERROR;
            }
            CWARNING_LOG("succ load mt conf data");
        }

        CWARNING_LOG("succ register pa_adrest_process_module conf");

        return im::remix::REMIX_GO_ON;
    };

    virtual im::remix::remix_ret_t register_dict() {
        return im::remix::REMIX_GO_ON;   
    };
    virtual im::remix::remix_ret_t init_monitor_item();
    virtual im::remix::remix_ret_t prepare_request(im::remix::Environment* env, im::remix::QueryContext* q_ctx);
    virtual im::remix::remix_ret_t handle_response(im::remix::Environment* env, im::remix::QueryContext* q_ctx);

    bool should_ignore(im::remix::Environment* env,
            im::remix::QueryContext* ctx);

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
    virtual int expect_run_time() {
        return 0;
    }

private:
    int build_style_context(im::remix::QueryContext* ctx);
    int set_prod_opt_control_params(PaAdrestProcessQueryCtx* pa_adrest_ctx);

    int parse_pa_idea_content(im::remix::QueryContext* ctx);
    int parse_store_idea_content(im::remix::QueryContext* ctx);
    int parse_pa_campaign_idea_content(im::remix::QueryContext* ctx);

    int parse_idea_by_raw(im::remix::QueryContext* ctx, 
            advt_data_t& adv, PaIdea* idea);
    int parse_idea_by_json(im::remix::QueryContext* ctx, 
            advt_data_t& adv, PaIdea* idea);
    int parse_idea_by_json_to_proto(im::remix::QueryContext* ctx, 
            advt_data_t& adv, PaIdea* idea);

    int complement_img_index_key(im::remix::QueryContext* ctx, 
            advt_data_t& adv, PaIdea* idea);

    int prod_name_hard_verify(im::remix::QueryContext* ctx);
    int replace_dict_prod_opt_info(im::remix::QueryContext* ctx);
    bool need_use_ori_prod_info(advt_data_t& adv);

    // 商品类目在线修正
    int pa_prod_categories_rewrite(im::remix::QueryContext* ctx);
    int pa_prod_categories_rewrite_prod_level(
            im::remix::QueryContext* ctx, FinalFieldMap& p_product_map);

    int render_idea(im::remix::QueryContext* ctx);
    int render_image(im::remix::QueryContext* ctx);
    int render(im::remix::QueryContext* ctx);
    int pack_result(im::remix::QueryContext* ctx);
}; // class PaAdrestProcessModule

// 对于单品三图，升级逻辑为优先使用image字段，然后尝试使用image_index_x
// 配置文件中给定的图片顺序，目前要求只能配置和业务端一样的逻辑
// 该类同时兼容两种不同的图片选择方法
class PaImageSelector {
public:
    PaImageSelector(PaAdrestProcessQueryCtx* ctx, 
            advt_data_t& i_adv, PaIdea* i_idea) 
            : adv(i_adv), idea(i_idea) {
        if (ctx != NULL && adv.product_list.size() > 0) {
            uint64_t product_id = adv.product_list[0];
            first_product = ctx->get_product(product_id);
            if (first_product != NULL) {
                image_key_url_map_ptr = &first_product->image_key_url_map;
                image_kv_iter = first_product->image_key_url_map.begin();
            }
        }
    }
    const char* get_image(int index) {
        CDEBUG_LOG("ImageSelector get image[%d], image_type[%d], is_conf_image_index[%d]", 
                index, idea->image_type, idea->is_conf_image_index);
        if (adv.product_list.size() == 0
                || idea == NULL
                || first_product == NULL
                || image_key_url_map_ptr == NULL) {
            return NULL;
        }
        auto& image_key_url_map = *image_key_url_map_ptr;
        // 非优先主图，配置了下标
        if (idea->image_type == 0 && idea->is_conf_image_index) {
            if (index < idea->conf_image_index.size()) {
                auto iter = image_key_url_map.find(idea->conf_image_index[index]);
                if (iter == image_key_url_map.end()) {
                    return NULL;
                } else {
                    CDEBUG_LOG("none main image first, use conf_image_index[%d], sign[%llu], value[%s]",
                            idea->conf_image_index[index], iter->first, iter->second);
                    return iter->second;
                }
            }
        } else if (idea->image_type == 1) {
            // 优先主图
            if (image_kv_iter == image_key_url_map.end()) {
                CDEBUG_LOG("end of image key url_map");
                return NULL;
            } else {
                CDEBUG_LOG("main image first, use sign[%llu], value[%s]",
                        image_kv_iter->first, image_kv_iter->second);
                return (image_kv_iter++)->second;
            }
        }
        // 外部调用时已确保使用 more image 1 2 3 的情况不会调用 get image方法，返回空属于异常情况
        return NULL;
    }

private:
    PaIdea* idea;
    advt_data_t& adv;
    PaProduct* first_product;
    PaProduct::PCharMap::iterator image_kv_iter;
    PaProduct::PCharMap* image_key_url_map_ptr;
};

} // namespace feedas
} // namespace feed

#endif
