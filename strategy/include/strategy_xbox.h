#include "xbox_parallel_request_manager.h"
#include "strategy_plugin_dict.pb.h"
#include "strategy_plugin_conf.yacl.h"
#include "remix_pub.h"
#include "feedas_process_data.h"
#include <xbuiltin/DictV2.h>
#include "feedas_adv_data.h"
#include "ums_process_module.h"
#include "xbox_id_mapping.pb.h"
#include "pa_material_xbox.pb.h"
#include "bes_ad_entity.pb.h"

namespace feed {
namespace feedas {


typedef adv_list_t::iterator iterator;

const std::string spuid_tag = "spuId=";
static const uint32_t ONE_HOUR_SEC = 3600;
static const uint32_t PAIR_SLOT_NUMS = 10;
static const uint32_t QUERY_SLOT_NUMS = 10;

extern void replace_target_url(advt_data_t &adv_data, const char *new_target_url);

enum ImageqPriorityType {
    IMAGEQ_PRIORITY_MIN = 1,
    IMAGEQ_PRIORITY_VERY_LOW = 2,
    IMAGEQ_PRIORITY_LOW = 3,
    IMAGEQ_PRIORITY_NORMAL = 4,
    IMAGEQ_PRIORITY_HIGH = 5,
    IMAGEQ_PRIORITY_VERY_HIGH = 6,
    IMAGEQ_PRIORITY_MAX = 7,
};

//CookieBrandParallelRequest
class CookieBrandParallelRequest : public XboxParallelRequest {
public:
    CookieBrandParallelRequest() : _key_size(0), _q_ctx(NULL), _adv_list(NULL), _params(NULL) {};
    ~CookieBrandParallelRequest() {};
    int fill_request(xbox::XboxHandle* handler);
    int parse_response(xbox::XboxHandle* handler);
    int set_data(im::remix::QueryContext* ctx, adv_list_t* adv_list, const PluginParams* params);
private:
    int _key_size;
    im::remix::QueryContext* _q_ctx;
    adv_list_t* _adv_list;  
    const PluginParams* _params; 
};

//ImageqParallelRequest
class ImageqParallelRequest : public XboxParallelRequest {
public:
    ImageqParallelRequest() :
        _key_size(0),
        _q_ctx(NULL),
        _adv_list(NULL),
        _params(NULL),
        _req_part(0),
        _trigger_key_select(false) {};
    ~ImageqParallelRequest() {};
    int fill_request(xbox::XboxHandle* handler);
    int parse_response(xbox::XboxHandle* handler);
    int set_data(im::remix::QueryContext* ctx, adv_list_t* adv_list, const PluginParams* params, int req_part);
private:
    int _key_size;
    int _req_part;
    im::remix::QueryContext* _q_ctx;
    adv_list_t* _adv_list;
    const PluginParams* _params;
    std::vector<int> _status;

    bool _trigger_key_select;
    std::map<uint32_t, uint32_t> _key_select_idx_map;
};

// ImageqParallelRequest is an older version of material advec:
// if enable_imageuserq_split_tower is on:
//   1) ImageqParallelRequest request CTR advec
//   2) ImageqQualityParallelRequest request CVR advec
// if enable_imageuserq_split_tower is off:
//   ImageqParallelRequest request CTR&CVR advec

// P.S. imageq is upgraded to MTQ now
// Bt in order to align with existed history codes, still name MTQ as imageq in feed codes
class ImageqQualityParallelRequest : public XboxParallelRequest {
public:
    ImageqQualityParallelRequest() :
        _key_size(0),
        _q_ctx(NULL),
        _adv_list(NULL),
        _params(NULL),
        _trigger_key_select(false) {};
    ~ImageqQualityParallelRequest() {};
    int fill_request(xbox::XboxHandle* handler);
    int parse_response(xbox::XboxHandle* handler);
    int set_data(im::remix::QueryContext* ctx, adv_list_t* adv_list, const PluginParams* params);
private:
    int _key_size;
    im::remix::QueryContext* _q_ctx;
    adv_list_t* _adv_list;
    const PluginParams* _params;
    std::vector<int> _status;

    bool _trigger_key_select;
    std::map<uint32_t, uint32_t> _key_select_idx_map;
};

class CuidRefreshParallelRequest : public XboxParallelRequest {
public:
    CuidRefreshParallelRequest() :
        _key_size(0),
        _q_ctx(NULL),
        _adv_list(NULL),
        _params(NULL) {};
    ~CuidRefreshParallelRequest() {};
    int fill_request(xbox::XboxHandle* handler);
    int parse_response(xbox::XboxHandle* handler);
    int set_data(im::remix::QueryContext* ctx, adv_list_t* adv_list, const PluginParams* params);
private:
    int _key_size;
    im::remix::QueryContext* _q_ctx;
    adv_list_t* _adv_list;
    const PluginParams* _params;
    std::vector<int> _status;
};

//RigqParallelRequest
class RigqParallelRequest : public XboxParallelRequest {
public:
    RigqParallelRequest() : 
        _key_size(0), 
        _tag_key_size(0), 
        _attention_key_size(0), 
        _key_size_with_word(0),
        _q_ctx(NULL), 
        _adv_list(NULL), 
        _params(NULL) {};
    ~RigqParallelRequest() {};
    int fill_request(xbox::XboxHandle* handler);
    int parse_response(xbox::XboxHandle* handler);
    int set_data(im::remix::QueryContext* ctx, adv_list_t* adv_list, const PluginParams* params);
    int add_attention_to_xbox_req(xbox::XboxHandle* handler, 
        const vector<ums_common_item> & ums_attention_list, uint32_t attention_key);
    int parse_xbox_attention_res(xbox::XboxHandle* handler, xbox::RawResultSet& result, 
        const vector<ums_common_item> & ums_attention_list, size_t curr_result_idx);
private:
    int _key_size;
    int _tag_key_size;
    int _attention_key_size;
    int _key_size_with_word;
    im::remix::QueryContext* _q_ctx;
    adv_list_t* _adv_list;   
    const PluginParams* _params;
};

// RoiqFeaIdMappingRequest
class RoiqFeaIdMappingRequest : public XboxParallelRequest {
    public:
        RoiqFeaIdMappingRequest() :
            _key_size(0),
            _q_ctx(NULL),
            _adv_list(NULL),
            _params(NULL) {};
        int fill_request(xbox::XboxHandle* handler);
        int parse_response(xbox::XboxHandle* handler);
        int set_data(im::remix::QueryContext* ctx, adv_list_t* adv_list, const PluginParams* params);
    private:
        int _key_size;
        im::remix::QueryContext* _q_ctx;
        adv_list_t* _adv_list;
        const PluginParams* _params;
        std::vector<int> _status;
};

//CuidChurnRatioParallelRequest
class CuidChurnRatioParallelRequest : public XboxParallelRequest {
public:
    CuidChurnRatioParallelRequest() : 
        _key_size(0), 
        _tag_key_size(0), 
        _q_ctx(NULL), 
        _adv_list(NULL), 
        _params(NULL) {};
    ~CuidChurnRatioParallelRequest() {};
    int fill_request(xbox::XboxHandle* handler);
    int parse_response(xbox::XboxHandle* handler);
    int set_data(im::remix::QueryContext* ctx, adv_list_t* adv_list, const PluginParams* params);
private:
    int _key_size;
    int _tag_key_size;
    im::remix::QueryContext* _q_ctx;
    adv_list_t* _adv_list;   
    const PluginParams* _params;
};


// EmbVectorParallelRequest
class EmbVectorParallelRequest : public XboxParallelRequest {
public:
    EmbVectorParallelRequest() :
        _key_size(0),
        _q_ctx(NULL),
        _adv_list(NULL),
        _params(NULL) {};
    ~EmbVectorParallelRequest() {};
    int fill_request(xbox::XboxHandle* handler);
    int parse_response(xbox::XboxHandle* handler);
    int set_data(im::remix::QueryContext* ctx, adv_list_t* adv_list, const PluginParams* params);
private:
    int _key_size;
    im::remix::QueryContext* _q_ctx;
    adv_list_t* _adv_list;
    const PluginParams* _params;
};


class UserLevelSearchParllelRequest : public XboxParallelRequest {
public:
    UserLevelSearchParllelRequest() : 
        _key_size(0),
        _q_ctx(NULL),
        _adv_list(NULL),
        _params(NULL) {}
    ~UserLevelSearchParllelRequest() {};
    int fill_request(xbox::XboxHandle* handler);
    int parse_response(xbox::XboxHandle* handler);
    int set_data(im::remix::QueryContext* ctx, adv_list_t* adv_list, const PluginParams* params);
private:
    int _key_size;
    im::remix::QueryContext* _q_ctx;
    adv_list_t* _adv_list;
    const PluginParams* _params;
    std::vector<int> _status;
};

class RichqAdvVectorSearchParllelRequest : public XboxParallelRequest {
public:
    RichqAdvVectorSearchParllelRequest() :
        _key_size(0),
        _q_ctx(NULL),
        _adv_list(NULL),
        _params(NULL){};
    ~RichqAdvVectorSearchParllelRequest() {};
    int fill_request(xbox::XboxHandle* handler);
    int parse_response(xbox::XboxHandle* handler);
    int set_data(im::remix::QueryContext* ctx, adv_list_t* adv_list, const PluginParams* params);
private:
    int _key_size;
    im::remix::QueryContext* _q_ctx;
    adv_list_t* _adv_list;
    const PluginParams* _params;
    std::vector<int> _status;
};

class LastClkTitleVecParallelRequest : public XboxParallelRequest {
public:
    LastClkTitleVecParallelRequest() :
        _key_size(0),
        _q_ctx(NULL),
        _adv_list(NULL),
        _params(NULL),
        _status(NULL),
        last_title_vec(NULL),
        last_video_vec(NULL),
        content_title_sign(0),
        video_title_sign(0){};
    ~LastClkTitleVecParallelRequest() {};
    int fill_request(xbox::XboxHandle* handler);
    int parse_response(xbox::XboxHandle* handler);
    int set_data(im::remix::QueryContext* ctx, adv_list_t* adv_list, const PluginParams* params);
private:
    int _key_size;
    im::remix::QueryContext* _q_ctx;
    adv_list_t* _adv_list;
    const PluginParams* _params;
    std::vector<int> _status;
    std::vector<double> last_title_vec;
    std::vector<double> last_video_vec;
    uint64_t content_title_sign;
    uint64_t video_title_sign;
};

class MaterialSelectParallelRequest : public XboxParallelRequest {
    public:
        MaterialSelectParallelRequest():
            _key_size(0),
            _q_ctx(NULL),
            _adv_list(NULL),
            _params(NULL){};
        ~MaterialSelectParallelRequest() {};
        int fill_request(xbox::XboxHandle* handler);
        int parse_response(xbox::XboxHandle* handler);
        int set_data(im::remix::QueryContext* ctx, adv_list_t* adv_list, const PluginParams* params);
    private:
        int _key_size;
        im::remix::QueryContext* _q_ctx;
        adv_list_t* _adv_list;
        const PluginParams* _params;
}; 

class GameInterestQueryParallelRequest : public XboxParallelRequest {
    public:
        GameInterestQueryParallelRequest():
            _key_size(0),
            _q_ctx(NULL),
            _adv_list(NULL),
            _params(NULL){};
        ~GameInterestQueryParallelRequest() {};
        int fill_request(xbox::XboxHandle* handler);
        int parse_response(xbox::XboxHandle* handler);
        int set_data(im::remix::QueryContext* ctx, adv_list_t* adv_list, const PluginParams* params);
    private:
        int _key_size;
        im::remix::QueryContext* _q_ctx;
        adv_list_t* _adv_list;
        const PluginParams* _params;
};

class QuitSupportCuidWhitelistParallelRequest : public XboxParallelRequest {
    public:
        QuitSupportCuidWhitelistParallelRequest():
            _key_size(0),
            _q_ctx(NULL),
            _adv_list(NULL),
            _params(NULL){};
        ~QuitSupportCuidWhitelistParallelRequest() {};
        int fill_request(xbox::XboxHandle* handler);
        int parse_response(xbox::XboxHandle* handler);
        int set_data(im::remix::QueryContext* ctx, adv_list_t* adv_list, const PluginParams* params);
    private:
        int _key_size;
        im::remix::QueryContext* _q_ctx;
        adv_list_t* _adv_list;
        const PluginParams* _params;
};

class BesMtTransformParallelRequest : public XboxParallelRequest {
    public:
        BesMtTransformParallelRequest():
            _key_size(0),
            _q_ctx(NULL),
            _adv_list(NULL),
            _params(NULL){};
        ~BesMtTransformParallelRequest() {};
        int fill_request(xbox::XboxHandle* handler);
        int parse_response(xbox::XboxHandle* handler);
        int set_data(im::remix::QueryContext* ctx, adv_list_t* adv_list, const PluginParams* params);
    private:
        int _key_size;
        im::remix::QueryContext* _q_ctx;
        adv_list_t* _adv_list;
        const PluginParams* _params;
};

class OpenscreenMtTransformParallelRequest : public XboxParallelRequest {
    public:
        OpenscreenMtTransformParallelRequest():
            _key_size(0),
            _q_ctx(NULL),
            _adv_list(NULL),
            _params(NULL){};
        ~OpenscreenMtTransformParallelRequest() {};
        int fill_request(xbox::XboxHandle* handler);
        int parse_response(xbox::XboxHandle* handler);
        int set_data(im::remix::QueryContext* ctx, adv_list_t* adv_list, const PluginParams* params);
    private:
        int _key_size;
        im::remix::QueryContext* _q_ctx;
        adv_list_t* _adv_list;
        const PluginParams* _params;
};

class NovelDynamicIntervalParallelRequest: public XboxParallelRequest {
    public:
        NovelDynamicIntervalParallelRequest():
            _key_size(0),
            _q_ctx(NULL),
            _adv_list(NULL),
            _params(NULL){};
        ~NovelDynamicIntervalParallelRequest() {};
        int fill_request(xbox::XboxHandle* handler);
        int parse_response(xbox::XboxHandle* handler);
        int set_data(im::remix::QueryContext* ctx, adv_list_t* adv_list, const PluginParams* params);
    private:
        int _key_size;
        im::remix::QueryContext* _q_ctx;
        const PluginParams* _params;
        adv_list_t* _adv_list;   
};

// HistoryClickedAdSimilarityParllelRequest
class HistoryClickedAdSimilarityParllelRequest : public XboxParallelRequest {
public:
    HistoryClickedAdSimilarityParllelRequest() :
        _q_ctx(NULL),
        _adv_list(NULL),
        _params(NULL){};
    ~HistoryClickedAdSimilarityParllelRequest() {};
    int fill_request(xbox::XboxHandle* handler);
    int parse_response(xbox::XboxHandle* handler);
    int set_data(im::remix::QueryContext* ctx, adv_list_t* adv_list, const PluginParams* params);
private:
    im::remix::QueryContext* _q_ctx;
    adv_list_t* _adv_list;
    const PluginParams* _params;
    std::vector<int> _status;
};

class UIDEmbedParallelRequest : public XboxParallelRequest {
public:
    UIDEmbedParallelRequest() : _key_size(0), _q_ctx(NULL) {}
    virtual ~UIDEmbedParallelRequest() {};
    int fill_request(xbox::XboxHandle* handler);
    int parse_response(xbox::XboxHandle* handler);
    int set_data(im::remix::QueryContext* ctx, adv_list_t* adv_list, const PluginParams* params);
private:
    int _key_size;
    im::remix::QueryContext* _q_ctx;
};

class LiveRoomParllelRequest : public XboxParallelRequest {
public:
    LiveRoomParllelRequest() :
        _q_ctx(NULL),
        _adv_list(NULL),
        _params(NULL){};
    virtual ~LiveRoomParllelRequest() {};
    int fill_request(xbox::XboxHandle* handler);
    int parse_response(xbox::XboxHandle* handler);
    int set_data(im::remix::QueryContext* ctx, adv_list_t* adv_list, const PluginParams* params);
private:
    im::remix::QueryContext* _q_ctx;
    adv_list_t* _adv_list;
    const PluginParams* _params;
    std::vector<int> _status;
    uint32_t _src_id = 0;
};
//videoq mmdict
class VideoqMmdictParllelRequest : public XboxParallelRequest {
public:
    VideoqMmdictParllelRequest() :
        _clk_nums(0),
        _eplay_nums(0),
        _q_ctx(NULL),
        _adv_list(NULL),
        _params(NULL){};
    virtual ~VideoqMmdictParllelRequest() {};
    int fill_request(xbox::XboxHandle* handler);
    int parse_response(xbox::XboxHandle* handler);
    int set_data(im::remix::QueryContext* ctx, adv_list_t* adv_list, const PluginParams* params);
private:
    uint32_t _clk_nums;
    uint32_t _eplay_nums;
    im::remix::QueryContext* _q_ctx;
    adv_list_t* _adv_list;
    const PluginParams* _params;
    std::vector<int> _status;
};

// ImageInfoParllelRequest
class ImageInfoFeaParllelRequest : public XboxParallelRequest {
public:
    ImageInfoFeaParllelRequest() :
        _q_ctx(NULL),
        _adv_list(NULL),
        _params(NULL){};
    ~ImageInfoFeaParllelRequest() {};
    int fill_request(xbox::XboxHandle* handler);
    int parse_response(xbox::XboxHandle* handler);
    int set_data(im::remix::QueryContext* ctx, adv_list_t* adv_list, const PluginParams* params);
private:
    im::remix::QueryContext* _q_ctx;
    adv_list_t* _adv_list;
    const PluginParams* _params;
    std::vector<int> _status;
};

// ImageInfoFeaWithMtqParllelRequest
class ImageInfoFeaWithMtqParllelRequest : public XboxParallelRequest {
public:
    ImageInfoFeaWithMtqParllelRequest() :
        _key_size(0),
        _q_ctx(NULL),
        _adv_list(NULL),
        _params(NULL){};
    ~ImageInfoFeaWithMtqParllelRequest() {};
    int fill_request(xbox::XboxHandle* handler);
    int parse_response(xbox::XboxHandle* handler);
    int set_data(im::remix::QueryContext* ctx, adv_list_t* adv_list, const PluginParams* params);
private:
    int _key_size;
    im::remix::QueryContext* _q_ctx;
    adv_list_t* _adv_list;
    const PluginParams* _params;
    std::vector<int> _status;
    std::map<bsl::string, int> _key_to_idx_map;
};

// AdvAttentionParllelRequest
class AdvAttentionParllelRequest : public XboxParallelRequest {
    public:
    AdvAttentionParllelRequest() :
                _q_ctx(NULL),
                _adv_list(NULL),
                _params(NULL){};
        ~AdvAttentionParllelRequest() {};
        int fill_request(xbox::XboxHandle* handler);
        int parse_response(xbox::XboxHandle* handler);
        int set_data(im::remix::QueryContext* ctx, adv_list_t* adv_list, const PluginParams* params);
    private:
        im::remix::QueryContext* _q_ctx;
        adv_list_t* _adv_list;
        const PluginParams* _params;
        std::vector<int> _status;
};

//UserPreferenceParallelRequest
class UserPreferenceParallelRequest : public XboxParallelRequest {
public:
    UserPreferenceParallelRequest() : 
        _key_size(0), 
        _tag_key_size(0), 
        _q_ctx(NULL), 
        _adv_list(NULL), 
        _params(NULL) {};
    ~UserPreferenceParallelRequest() {};
    int fill_request(xbox::XboxHandle* handler);
    int parse_response(xbox::XboxHandle* handler);
    int set_data(im::remix::QueryContext* ctx, const PluginParams* params);
private:
    int _key_size;
    int _tag_key_size;
    im::remix::QueryContext* _q_ctx;
    adv_list_t* _adv_list;   
    const PluginParams* _params;
};

// AdClkSeqRequest
class AdClkSeqParallelRequest : public XboxParallelRequest {
    public:
        AdClkSeqParallelRequest() :
            _key_size(0),
            _q_ctx(NULL),
            _adv_list(NULL),
            _params(NULL) {};
        int fill_request(xbox::XboxHandle* handler);
        int parse_response(xbox::XboxHandle* handler);
        int set_data(im::remix::QueryContext* ctx, adv_list_t* adv_list, const PluginParams* params);
    private:
        int _key_size;
        im::remix::QueryContext* _q_ctx;
        adv_list_t* _adv_list;
        const PluginParams* _params;
        std::vector<int> _status;
};

//OcpcGameFavorCuidParallelRequest
class OcpcGameFavorCuidParallelRequest: public XboxParallelRequest {
public:
    OcpcGameFavorCuidParallelRequest() : 
        _key_size(0), 
        _tag_key_size(0), 
        _q_ctx(NULL), 
        _adv_list(NULL), 
        _params(NULL) {};
    ~OcpcGameFavorCuidParallelRequest() {};
    int fill_request(xbox::XboxHandle* handler);
    int parse_response(xbox::XboxHandle* handler);
    int set_data(im::remix::QueryContext* ctx, adv_list_t* adv_list, const PluginParams* params);
private:
    int _key_size;
    int _tag_key_size;
    im::remix::QueryContext* _q_ctx;
    adv_list_t* _adv_list;   
    const PluginParams* _params;
};
// AdcpmFeaWParallelRequest
class AdcpmFeaWParallelRequest : public XboxParallelRequest {
    public:
        AdcpmFeaWParallelRequest() :
            _key_size(0),
            _q_ctx(NULL),
            _adv_data(NULL),
            _params(NULL) {};
        int fill_request(xbox::XboxHandle* handler);
        int parse_response(xbox::XboxHandle* handler);
        int set_data(im::remix::QueryContext* ctx, std::map<int, uint64_t> fea_key_sign, advt_data_t* adv_data, const PluginParams* params);
    private:
        int _key_size;
        im::remix::QueryContext* _q_ctx;
        
        advt_data_t* _adv_data;
        std::map<int, uint64_t> _fea_key_sign;
        const PluginParams* _params;
        std::vector<int> _status;
};
// V2hMaterialParallelRequest
class V2hMaterialParallelRequest : public XboxParallelRequest {
public:
    V2hMaterialParallelRequest() :
        _key_size(0),
        _q_ctx(NULL),
        _adv_list(NULL),
        _params(NULL) {};
    ~V2hMaterialParallelRequest() {};
    int fill_request(xbox::XboxHandle* handler);
    int parse_response(xbox::XboxHandle* handler);
    int set_data(im::remix::QueryContext* ctx, adv_list_t* adv_list, const PluginParams* params);
private:
    int _key_size;
    im::remix::QueryContext* _q_ctx;
    adv_list_t* _adv_list;
    const PluginParams* _params;
    std::vector<int> _status;
};

// Duxiaodian order optimize
class DuxiaodianOrderOptimizeRequest : public XboxParallelRequest {
public:
    DuxiaodianOrderOptimizeRequest()  : 
        _q_ctx(NULL), 
        _adv_list(NULL), 
        _params(NULL) {};
    virtual ~DuxiaodianOrderOptimizeRequest() {};
    int fill_request(xbox::XboxHandle* handler);
    int parse_response(xbox::XboxHandle* handler);
    int set_data(im::remix::QueryContext* ctx, adv_list_t* adv_list, const PluginParams* params);
    int parse_shantou_info_new(const feed::feedas::pa_material::ShantouPaadrestNew& shantou_info_new, 
            advt_data_t* adv, xbox::XboxHandle* handler);
private:
    im::remix::QueryContext* _q_ctx;
    adv_list_t* _adv_list;   
    const PluginParams* _params;
    std::vector<int> _status;
};

class CuidSequentialEventParllelRequest : public XboxParallelRequest {
public:
    CuidSequentialEventParllelRequest() :
        _q_ctx(NULL),
        _adv_list(NULL),
        _params(NULL){};
    virtual ~CuidSequentialEventParllelRequest() {};
    int fill_request(xbox::XboxHandle* handler);
    int parse_response(xbox::XboxHandle* handler);
    int set_data(im::remix::QueryContext* ctx, adv_list_t* adv_list, const PluginParams* params);
private:
    im::remix::QueryContext* _q_ctx;
    adv_list_t* _adv_list;
    const PluginParams* _params;
    std::vector<int> _status;
    std::vector<int> _status_entity;
    std::vector<int> _status_brand;
};

class VideoIdeaidQuantMmdictParllelRequest : public XboxParallelRequest {
public:
    VideoIdeaidQuantMmdictParllelRequest() :
        _q_ctx(NULL),
        _adv_list(NULL),
        _params(NULL){};
    virtual ~VideoIdeaidQuantMmdictParllelRequest() {};
    int fill_request(xbox::XboxHandle* handler);
    int quantid_sort_trunc(std::vector<std::string> &input_vec, uint32_t trunc_num);
    size_t mmdictid_sort_map_trunc_assign(bsl::string &mmdictid, bsl::string &wcnt_mmdictid,
        const std::unordered_map<std::string, uint32_t> &input_map,
        uint32_t trunc_num);
    int fill_24h_eplay_quantid(xbox::XboxHandle* handler, xbox::RawResultSet &result);
    int fill_30days_eplay_mmdictid(xbox::XboxHandle* handler, xbox::RawResultSet &result);
    int fill_adv_list_quantid(xbox::XboxHandle* handler, xbox::RawResultSet &result);
    int parse_response(xbox::XboxHandle* handler);
    int set_data(im::remix::QueryContext* ctx, adv_list_t* adv_list, const PluginParams* params);
private:
    im::remix::QueryContext* _q_ctx;
    adv_list_t* _adv_list;
    const PluginParams* _params;
    std::vector<int> _status;
    std::vector<uint64_t> _total_com_idea_id_lists;
    uint32_t _24h_eplay_nums;
    uint32_t _30days_eplay_num;
    uint32_t _succ_add_key_index;
    static const int _expect_cluster_split_num = 4;
    static const int _category_cluster_num = 5;
};

class AdDevIdMatchedTermParllelRequest : public XboxParallelRequest {
public:
    AdDevIdMatchedTermParllelRequest() :
        _q_ctx(NULL),
        _adv_list(NULL),
        _params(NULL){};
    virtual ~AdDevIdMatchedTermParllelRequest() {};
    int fill_request(xbox::XboxHandle* handler);
    int parse_response(xbox::XboxHandle* handler);
    int set_data(im::remix::QueryContext* ctx, adv_list_t* adv_list, const PluginParams* params);
private:
    im::remix::QueryContext* _q_ctx;
    adv_list_t* _adv_list;
    const PluginParams* _params;
    std::vector<int> _status;
};

class BesCacheAwareParallelRequest : public XboxParallelRequest {
public:
    BesCacheAwareParallelRequest() :
        _q_ctx(NULL),
        _adv_list(NULL),
        _params(NULL){};
    virtual ~BesCacheAwareParallelRequest() {};
    int fill_request(xbox::XboxHandle* handler);
    int parse_response(xbox::XboxHandle* handler);
    int set_data(im::remix::QueryContext* ctx, adv_list_t* adv_list, const PluginParams* params);
private:
    im::remix::QueryContext* _q_ctx;
    adv_list_t* _adv_list;
    const PluginParams* _params;
    std::vector<int> _status;
};

class BesCompLevelAwareParallelRequest : public XboxParallelRequest {
public:
    BesCompLevelAwareParallelRequest() :
        _q_ctx(NULL),
        _adv_list(NULL),
        _params(NULL){};
    virtual ~BesCompLevelAwareParallelRequest() {};
    int fill_request(xbox::XboxHandle* handler);
    int parse_response(xbox::XboxHandle* handler);
    int set_data(im::remix::QueryContext* ctx, adv_list_t* adv_list, const PluginParams* params);
private:
    im::remix::QueryContext* _q_ctx;
    adv_list_t* _adv_list;
    const PluginParams* _params;
    std::vector<int> _status;
};

class BesWinqAwareParallelRequest : public XboxParallelRequest {
public:
    BesWinqAwareParallelRequest() :
        _q_ctx(NULL),
        _adv_list(NULL),
        _params(NULL){};
    virtual ~BesWinqAwareParallelRequest() {};
    int fill_request(xbox::XboxHandle* handler);
    int parse_response(xbox::XboxHandle* handler);
    int set_data(im::remix::QueryContext* ctx, adv_list_t* adv_list, const PluginParams* params);
private:
    im::remix::QueryContext* _q_ctx;
    adv_list_t* _adv_list;
    const PluginParams* _params;
    std::vector<int> _status;
};

class BesWinqAwareAdxParallelRequest : public XboxParallelRequest {
public:
    BesWinqAwareAdxParallelRequest() :
        _q_ctx(NULL),
        _adv_list(NULL),
        _params(NULL){};
    virtual ~BesWinqAwareAdxParallelRequest() {};
    int fill_request(xbox::XboxHandle* handler);
    int parse_response(xbox::XboxHandle* handler);
    int set_data(im::remix::QueryContext* ctx, adv_list_t* adv_list, const PluginParams* params);
private:
    im::remix::QueryContext* _q_ctx;
    adv_list_t* _adv_list;
    const PluginParams* _params;
    std::vector<int> _status;
};

class BesShopParallelRequest : public XboxParallelRequest {
public:
    BesShopParallelRequest() :
        _q_ctx(NULL),
        _adv_list(NULL),
        _params(NULL){};
    virtual ~BesShopParallelRequest() {};
    int fill_request(xbox::XboxHandle* handler);
    int parse_response(xbox::XboxHandle* handler);
    int set_data(im::remix::QueryContext* ctx, adv_list_t* adv_list, const PluginParams* params);
private:
    im::remix::QueryContext* _q_ctx;
    adv_list_t* _adv_list;
    const PluginParams* _params;
    std::vector<int> _status;
};

class BesTuAdSessionParallelRequest : public XboxParallelRequest {
public:
    BesTuAdSessionParallelRequest() :
        _q_ctx(NULL),
        _adv_list(NULL),
        _params(NULL){};
    virtual ~BesTuAdSessionParallelRequest() {};
    int fill_request(xbox::XboxHandle* handler);
    int parse_response(xbox::XboxHandle* handler);
    int set_data(im::remix::QueryContext* ctx, adv_list_t* adv_list, const PluginParams* params);
private:
    im::remix::QueryContext* _q_ctx;
    adv_list_t* _adv_list;
    const PluginParams* _params;
    std::vector<int> _status;
};

class AdEntityCategoryParllelRequest : public XboxParallelRequest {
public:
    AdEntityCategoryParllelRequest() :
        _q_ctx(NULL),
        _adv_list(NULL),
        _params(NULL){};
    virtual ~AdEntityCategoryParllelRequest() {};
    int fill_request(xbox::XboxHandle* handler);
    int parse_response(xbox::XboxHandle* handler);
    int set_data(im::remix::QueryContext* ctx, adv_list_t* adv_list, const PluginParams* params);
private:
    im::remix::QueryContext* _q_ctx;
    adv_list_t* _adv_list;
    const PluginParams* _params;
    std::vector<int> _status;
};

class AdDxdProdParllelRequest : public XboxParallelRequest {
public:
    AdDxdProdParllelRequest() :
        _q_ctx(NULL),
        _adv_list(NULL),
        _params(NULL){};
    virtual ~AdDxdProdParllelRequest() {};
    int fill_request(xbox::XboxHandle* handler);
    int parse_response(xbox::XboxHandle* handler);
    int set_data(im::remix::QueryContext* ctx, adv_list_t* adv_list, const PluginParams* params);
private:
    im::remix::QueryContext* _q_ctx;
    adv_list_t* _adv_list;
    const PluginParams* _params;
    std::vector<int> _status;
};

class AigcTitleParllelRequest : public XboxParallelRequest {
public:
    AigcTitleParllelRequest() :
        _q_ctx(NULL),
        _adv_list(NULL),
        _params(NULL){};
    virtual ~AigcTitleParllelRequest() {};
    int fill_request(xbox::XboxHandle* handler);
    int parse_response(xbox::XboxHandle* handler);
    int set_data(im::remix::QueryContext* ctx, adv_list_t* adv_list, const PluginParams* params);
private:
    im::remix::QueryContext* _q_ctx;
    adv_list_t* _adv_list;
    const PluginParams* _params;
    std::vector<int> _status;
};

}
}
