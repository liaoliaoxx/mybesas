// Copyright (C) 2018 Baidu.com, Inc. All rights reserved

#ifndef APP_ECOM_FEED_FEEDAS_INCLUDE_FEEDUSERXBOX_CENTER_MODULE_H
#define APP_ECOM_FEED_FEEDAS_INCLUDE_FEEDUSERXBOX_CENTER_MODULE_H
#include "remix_pub.h"
#include "filter_base_module.h"
#include "feedas_adv_data.h"
#include "feedas_gflags.h"
#include "xbox_parallel_request_manager.h"
#include "feedbesq_profile.pb.h"
#include "sdk_applist.pb.h"
#include "upin_process_module.h"
#include "feedas_process_data.h"
#include "cache_redis_client_manager.h"
#include "redis_info.pb.h"

//当前阶段的xbox请求尽量放在本模块中
namespace feed {
namespace feedas {
class FeedUserXboxCenterProcData : public im::remix::ModBaseProcData{
public:
    virtual int initialize(const im::remix::RemixConfUnit *module_conf_unit) {
        CTRACE_LOG("feedbes get profile data initialize");
        return 0;
    }
private:
    friend class FeedUserXboxCenterModule;
};

class FeedUserXboxCenterQueryCtx : public im::remix::ModBaseQueryContext {
public:
    FeedUserXboxCenterQueryCtx() {}
    ~FeedUserXboxCenterQueryCtx() {}

    void record_notice_log(im::remix::QueryContext* q_ctx);
    void record_monitor_items(im::remix::QueryContext* q_ctx);
    
    int init_context() {
        CTRACE_LOG("feedbes profile query ctx init context");
        
        clear();
        return 0;
    }
    
    int clear() {
        im::remix::ModBaseQueryContext::clear();
        _bes_profiles.clear();
        CTRACE_LOG("feedbes get profile query ctx clear"); 
        return 0;
    }
    std::string get_key_value(const char* key) {
        if (!key || key == "") {
            return "-";
        }
        std::map<std::string, std::string>::iterator it = _bes_profiles.find(key);
        if (it != _bes_profiles.end()) {
            return it->second;
        }
        return "-";
    }
    const char* get_key_value_safe(const char* key) {
        if (!key || key == "") {
            return "-";
        }
        std::map<std::string, std::string>::iterator it = _bes_profiles.find(key);
        if (it != _bes_profiles.end()) {
            return it->second.c_str();
        }
        return "-";
    }
    std::map<std::string, std::string> _bes_profiles;
private:
    friend class FeedUserXboxCenterModule;

};

class FeedUserXboxCenterModule : public im::remix::FilterModule {
public:
    FeedUserXboxCenterModule(const std::string& identifier) : FilterModule(identifier) {}
    
    DECLEAR_MODULE_PROC_DATA(FeedUserXboxCenterProcData);
    DECLEAR_MODULE_QUERY_CONTEXT(FeedUserXboxCenterQueryCtx);
    
    virtual im::remix::remix_ret_t register_conf();
    virtual im::remix::remix_ret_t register_dict();
    im::remix::remix_ret_t handle_data(
        im::remix::Environment* env,
        im::remix::QueryContext* q_ctx);
    virtual im::remix::remix_ret_t init_monitor_item();
    
    virtual bool should_ignore(
        im::remix::Environment* env,
        im::remix::QueryContext* q_ctx);
};
namespace xbox_center{

class BesProfileXboxRequest : public XboxParallelRequest {
public:
    BesProfileXboxRequest() :
        _key_size(0),
        _q_ctx(NULL),
        _bes_proc_data(NULL) {}
    ~BesProfileXboxRequest() {}
    int fill_request(xbox::XboxHandle* handler);
    int parse_response(xbox::XboxHandle* handler);
    int set_data(im::remix::QueryContext* ctx, FeedUserXboxCenterProcData * bes_proc_data);
private:
    int _key_size;
    im::remix::QueryContext* _q_ctx;
    FeedUserXboxCenterProcData* _bes_proc_data;
};

class SdkApplistParllelRequest : public XboxParallelRequest {
public:
    SdkApplistParllelRequest() :
        _key_size(0),
        _q_ctx(NULL),
        _bes_proc_data(NULL){}
    ~SdkApplistParllelRequest() {};
    int fill_request(xbox::XboxHandle* handle);
    int parse_response(xbox::XboxHandle* handle);
    int set_data(im::remix::QueryContext* ctx, FeedUserXboxCenterProcData * bes_proc_data);
private:
    int _key_size;
    im::remix::QueryContext* _q_ctx;
    FeedUserXboxCenterProcData* _bes_proc_data;
};

class HistorySearchQueryParllelRequest : public XboxParallelRequest {
public:
    HistorySearchQueryParllelRequest() : 
        _key_size(0),
        _q_ctx(NULL),
        _upin_pid(NULL) {};
    ~HistorySearchQueryParllelRequest() {};
    int fill_request(xbox::XboxHandle* handler);
    int parse_response(xbox::XboxHandle* handler);
    int set_data(im::remix::QueryContext* ctx, UpinProcessProcData* upin_pid);
private:
    int _key_size;
    im::remix::QueryContext* _q_ctx;
    UpinProcessProcData* _upin_pid;
};

class XboxFreqControlSearchParllelRequest : public XboxParallelRequest {
public:
    XboxFreqControlSearchParllelRequest() :
        _key_size(0),
        _q_ctx(NULL) {};
    ~XboxFreqControlSearchParllelRequest() {};
    int fill_request(xbox::XboxHandle* handler);
    int parse_response(xbox::XboxHandle* handler);
    int set_data(im::remix::QueryContext* ctx);
private:
    int _key_size;
    im::remix::QueryContext* _q_ctx;
};

class XboxAsyncNextReqParllelRequest : public XboxParallelRequest {
public:
    XboxAsyncNextReqParllelRequest() :
        _key_size(0),
        _q_ctx(NULL) {};
    ~XboxAsyncNextReqParllelRequest() {};
    int fill_request(xbox::XboxHandle* handler);
    int parse_response(xbox::XboxHandle* handler);
    int set_data(im::remix::QueryContext* ctx);
private:
    int _key_size;
    im::remix::QueryContext* _q_ctx;
};

class LongTermFeaParllelRequest : public XboxParallelRequest {
public:
    LongTermFeaParllelRequest()
        : _key_size(0)
        , _q_ctx(NULL) {};
    ~LongTermFeaParllelRequest(){};
    int fill_request(xbox::XboxHandle* handler);
    int parse_response(xbox::XboxHandle* handler);
    int set_data(im::remix::QueryContext* ctx);

private:
    int _key_size;
    im::remix::QueryContext* _q_ctx;
};

class XboxBrandFreqControlSearchParllelRequest : public XboxParallelRequest {
public:
    XboxBrandFreqControlSearchParllelRequest() :
        _key_size(0),
        _q_ctx(NULL) {};
    ~XboxBrandFreqControlSearchParllelRequest() {};
    int fill_request(xbox::XboxHandle* handler);
    int parse_response(xbox::XboxHandle* handler);
    int set_data(im::remix::QueryContext* ctx);
private:
    int _key_size;
    im::remix::QueryContext* _q_ctx;
};

class VideoFeatureSearchParllelRequest : public XboxParallelRequest {
public:
    VideoFeatureSearchParllelRequest() :
        _key_size(0),
        _q_ctx(NULL) {};
    ~VideoFeatureSearchParllelRequest() {};
    int fill_request(xbox::XboxHandle* handler);
    int parse_response(xbox::XboxHandle* handler);
    int set_data(im::remix::QueryContext* ctx);
private:
    int _key_size;
    im::remix::QueryContext* _q_ctx;
};

class HaokanInterestFeatureSearchParllelRequest : public XboxParallelRequest {
public:
    HaokanInterestFeatureSearchParllelRequest() :
        _key_size(0),
        _q_ctx(NULL) {};
    ~HaokanInterestFeatureSearchParllelRequest() {};
    int fill_request(xbox::XboxHandle* handler);
    int parse_response(xbox::XboxHandle* handler);
    int set_data(im::remix::QueryContext* ctx);
private:
    int _key_size;
    im::remix::QueryContext* _q_ctx;
};

class HaokanCuidTagSearchParllelRequest : public XboxParallelRequest {
public:
    HaokanCuidTagSearchParllelRequest() :
        _key_size(0),
        _q_ctx(NULL) {};
    ~HaokanCuidTagSearchParllelRequest() {};
    int fill_request(xbox::XboxHandle* handler);
    int parse_response(xbox::XboxHandle* handler);
    int set_data(im::remix::QueryContext* ctx);
private:
    int _key_size;
    im::remix::QueryContext* _q_ctx;
};

class FeedInterestFeatureSearchParllelRequest : public XboxParallelRequest {
public:
    FeedInterestFeatureSearchParllelRequest() :
        _key_size(0),
        _q_ctx(NULL) {};
    ~FeedInterestFeatureSearchParllelRequest() {};
    int fill_request(xbox::XboxHandle* handler);
    int parse_response(xbox::XboxHandle* handler);
    int set_data(im::remix::QueryContext* ctx);
private:
    int _key_size;
    im::remix::QueryContext* _q_ctx;
};

class UserModelAttentionInfoSearchParllelRequest : public XboxParallelRequest {
public:
    UserModelAttentionInfoSearchParllelRequest() :
        _key_size(0),
        _q_ctx(NULL) {};
    ~UserModelAttentionInfoSearchParllelRequest() {};
    int fill_request(xbox::XboxHandle* handler);
    int parse_response(xbox::XboxHandle* handler);
    int set_data(im::remix::QueryContext* ctx);
private:
    int _key_size;
    im::remix::QueryContext* _q_ctx;
};

class UpinUserPreferenceParallelRequest : public XboxParallelRequest {
public:
    UpinUserPreferenceParallelRequest() : 
        _key_size(0),
        _tag_key_size(0),
        _q_ctx(NULL) {};
    ~UpinUserPreferenceParallelRequest() {};
    int fill_request(xbox::XboxHandle* handler);
    int parse_response(xbox::XboxHandle* handler);
    int set_data(im::remix::QueryContext* ctx);
private:
    int _key_size;
    int _tag_key_size;
    im::remix::QueryContext* _q_ctx;
};

class NovelSceneParallelRequest : public XboxParallelRequest {
    public:
        NovelSceneParallelRequest():
            _key_size(0),
            _q_ctx(NULL){};
        ~NovelSceneParallelRequest() {};
        int fill_request(xbox::XboxHandle* handler);
        int parse_response(xbox::XboxHandle* handler);
        int set_data(im::remix::QueryContext* ctx);
    private:
        int _key_size;
        im::remix::QueryContext* _q_ctx;
};

class BesAttentionParallelRequest : public XboxParallelRequest {
    public:
        BesAttentionParallelRequest():
            _key_size(0),
            _q_ctx(NULL){};
        ~BesAttentionParallelRequest() {};
        int fill_request(xbox::XboxHandle* handler);
        int parse_response(xbox::XboxHandle* handler);
        int set_data(im::remix::QueryContext* ctx);
    private:
        int _key_size;
        im::remix::QueryContext* _q_ctx;
};

class VideoqProfileParallelRequest : public XboxParallelRequest {
    public:
        VideoqProfileParallelRequest():
            _key_size(0),
            _q_ctx(NULL){};
        ~VideoqProfileParallelRequest() {};
        int fill_request(xbox::XboxHandle* handler);
        int parse_response(xbox::XboxHandle* handler);
        int set_data(im::remix::QueryContext* ctx);
    private:
        int _key_size;
        im::remix::QueryContext* _q_ctx;
};

class UeThresholdParallelRequest : public XboxParallelRequest {
    public:
        UeThresholdParallelRequest():
            _key_size(0),
            _q_ctx(NULL){};
        ~UeThresholdParallelRequest() {};
        int fill_request(xbox::XboxHandle* handler);
        int parse_response(xbox::XboxHandle* handler);
        int set_data(im::remix::QueryContext* ctx);
    private:
        int _key_size;
        im::remix::QueryContext* _q_ctx;
};

class BesClkConvProfileParallelRequest : public XboxParallelRequest {
public:
    BesClkConvProfileParallelRequest() :
        _key_size(0),
        _q_ctx(NULL){};
    ~BesClkConvProfileParallelRequest() {};
    int fill_request(xbox::XboxHandle* handler);
    int parse_response(xbox::XboxHandle* handler);
    int set_data(im::remix::QueryContext* ctx);
private:
    static int multichar_split(const std::string &ori_str,
            std::vector<std::string> *result);
    int _key_size;
    im::remix::QueryContext* _q_ctx;
};

class BesMtjProfileParallelRequest : public XboxParallelRequest {
public:
    BesMtjProfileParallelRequest() :
        _key_size(0),
        _q_ctx(NULL){};
    ~BesMtjProfileParallelRequest() {};
    int fill_request(xbox::XboxHandle* handler);
    int parse_response(xbox::XboxHandle* handler);
    int set_data(im::remix::QueryContext* ctx);
private:
    int _key_size;
    im::remix::QueryContext* _q_ctx;
};

class UIDEmbedParallelRequestAhead : public XboxParallelRequest {
public:
    UIDEmbedParallelRequestAhead() : _key_size(0), _q_ctx(NULL) {}
    virtual ~UIDEmbedParallelRequestAhead() {};
    int fill_request(xbox::XboxHandle* handler);
    int parse_response(xbox::XboxHandle* handler);
    int set_data(im::remix::QueryContext* ctx);
private:
    int _key_size;
    im::remix::QueryContext* _q_ctx;
};

class BesInterestParallelRequest : public XboxParallelRequest {
public:
    BesInterestParallelRequest() : 
        _key_size(0),
        _q_ctx(NULL) {};
    ~BesInterestParallelRequest() {};
    int fill_request(xbox::XboxHandle* handler);
    int parse_response(xbox::XboxHandle* handler);
    int set_data(im::remix::QueryContext* ctx);
private:
    int _key_size;
    im::remix::QueryContext* _q_ctx;
};

class FeedGraphUserVecParllelRequest : public XboxParallelRequest {
public:
    FeedGraphUserVecParllelRequest() : 
        _key_size(0),
        _q_ctx(NULL) {};
    ~FeedGraphUserVecParllelRequest() {};
    int fill_request(xbox::XboxHandle* handler);
    int parse_response(xbox::XboxHandle* handler);
    int set_data(im::remix::QueryContext* ctx);
private:
    int _key_size;
    im::remix::QueryContext* _q_ctx;
};

class FeedGraphMaterialUserVecParllelRequest : public XboxParallelRequest {
public:
    FeedGraphMaterialUserVecParllelRequest() : 
        _key_size(0),
        _q_ctx(NULL) {};
    ~FeedGraphMaterialUserVecParllelRequest() {};
    int fill_request(xbox::XboxHandle* handler);
    int parse_response(xbox::XboxHandle* handler);
    int set_data(im::remix::QueryContext* ctx);
private:
    int _key_size;
    im::remix::QueryContext* _q_ctx;
};

class FeedBesAssistqParllelRequest : public XboxParallelRequest {
public:
    FeedBesAssistqParllelRequest() :
        _key_size(0),
        _q_ctx(NULL) {};
    ~FeedBesAssistqParllelRequest() {};
    int fill_request(xbox::XboxHandle* handler);
    int parse_response(xbox::XboxHandle* handler);
    int set_data(im::remix::QueryContext* ctx);
private:
    int _key_size;
    im::remix::QueryContext* _q_ctx;
        
};

class UserHistoryClickParllelRequest : public XboxParallelRequest {
public:
    UserHistoryClickParllelRequest() :
        _key_size(0),
        _q_ctx(NULL) {};
    ~UserHistoryClickParllelRequest() {};
    int fill_request(xbox::XboxHandle* handler);
    int parse_response(xbox::XboxHandle* handler);
    int set_data(im::remix::QueryContext* ctx);
private:
    int _key_size;
    im::remix::QueryContext* _q_ctx;
};

class UserHistoryClickEntityParllelRequest : public XboxParallelRequest {
public:
    UserHistoryClickEntityParllelRequest() :
        _key_size(0),
        _q_ctx(NULL) {};
    ~UserHistoryClickEntityParllelRequest() {};
    int fill_request(xbox::XboxHandle* handler);
    int parse_response(xbox::XboxHandle* handler);
    int set_data(im::remix::QueryContext* ctx);
private:
    int _key_size;
    im::remix::QueryContext* _q_ctx;
};

class ShoubaiCacheBwParllelRequest : public XboxParallelRequest {
public:
    ShoubaiCacheBwParllelRequest() :
        _key_size(0),
        _q_ctx(NULL) {};
    ~ShoubaiCacheBwParllelRequest() {};
    int fill_request(xbox::XboxHandle* handler);
    int parse_response(xbox::XboxHandle* handler);
    int set_data(im::remix::QueryContext* ctx);
private:
    int _key_size;
    im::remix::QueryContext* _q_ctx;
};

class CliqueGraphUserVecParllelRequest : public XboxParallelRequest {
public:
    CliqueGraphUserVecParllelRequest() : 
        _key_size(0),
        _q_ctx(NULL),
        _scene_key_idx(-1),
        _scene_clk_key_idx(-1),
        _scene_conv_key_idx(-1),
        _scene_deepconv_key_idx(-1),
        _query_key_idx(-1) {};
    ~CliqueGraphUserVecParllelRequest() {};
    int fill_request(xbox::XboxHandle* handler);
    int parse_response(xbox::XboxHandle* handler);
    int set_data(im::remix::QueryContext* ctx);
private:
    int _key_size;
    im::remix::QueryContext* _q_ctx;
    int _scene_key_idx = -1;
    int _scene_clk_key_idx = -1;
    int _scene_conv_key_idx = -1;
    int _scene_deepconv_key_idx = -1;
    int _scene_cpt_key_idx = -1; // cmatch、package_name, tu
    int _scenek_cpt_key_idx = -1; // cmatch、package_name, tu
    int _query_key_idx = -1;
};

class SortqCliqueGraphUserVecParllelRequest : public XboxParallelRequest {
public:
    SortqCliqueGraphUserVecParllelRequest() : 
        _key_size(0),
        _q_ctx(NULL){};
    ~SortqCliqueGraphUserVecParllelRequest() {};
    int fill_request(xbox::XboxHandle* handler);
    int parse_response(xbox::XboxHandle* handler);
    int set_data(im::remix::QueryContext* ctx);
private:
    int _key_size;
    im::remix::QueryContext* _q_ctx;
};

class UserUnderstandSignalParllelRequest : public XboxParallelRequest {
public:
    UserUnderstandSignalParllelRequest() : 
        _key_size(0),
        _q_ctx(NULL) {};
    ~UserUnderstandSignalParllelRequest() {};
    int fill_request(xbox::XboxHandle* handler);
    int parse_response(xbox::XboxHandle* handler);
    int set_data(im::remix::QueryContext* ctx);
private:
    int _key_size;
    im::remix::QueryContext* _q_ctx;
};

class ActiveBlacklistParllelRequest : public XboxParallelRequest {
public:
    ActiveBlacklistParllelRequest() : 
        _key_size(0),
        _q_ctx(NULL) {};
    ~ActiveBlacklistParllelRequest() {};
    int fill_request(xbox::XboxHandle* handler);
    int parse_response(xbox::XboxHandle* handler);
    int set_data(im::remix::QueryContext* ctx);
private:
    int _key_size;
    im::remix::QueryContext* _q_ctx;
};

class EshowFreqControlCrowdsParllelRequest : public XboxParallelRequest {
public:
    EshowFreqControlCrowdsParllelRequest() : 
        _key_size(0),
        _q_ctx(NULL) {};
    ~EshowFreqControlCrowdsParllelRequest() {};
    int fill_request(xbox::XboxHandle* handler);
    int parse_response(xbox::XboxHandle* handler);
    int set_data(im::remix::QueryContext* ctx);
private:
    int _key_size;
    im::remix::QueryContext* _q_ctx;
};

class BesInterestedTermParallelRequest : public XboxParallelRequest {
public:
    BesInterestedTermParallelRequest() :
        _key_size(0),
        _q_ctx(NULL) {};
    ~BesInterestedTermParallelRequest() {};
    int fill_request(xbox::XboxHandle* handler);
    int parse_response(xbox::XboxHandle* handler);
    int set_data(im::remix::QueryContext* ctx);
private:
    int _key_size;
    std::vector<string> _status;
    im::remix::QueryContext* _q_ctx;
};

class BesTradeGameProfileParallelRequest : public XboxParallelRequest {
public:
    BesTradeGameProfileParallelRequest() :
        _key_size(0),
        _q_ctx(NULL) {};
    ~BesTradeGameProfileParallelRequest() {};
    int fill_request(xbox::XboxHandle* handler);
    int parse_response(xbox::XboxHandle* handler);
    int set_data(im::remix::QueryContext* ctx);
private:
    int _key_size;
    std::vector<string> _status;
    im::remix::QueryContext* _q_ctx;
};

class AssistAttentionParllelRequest : public XboxParallelRequest {
public:
    AssistAttentionParllelRequest() :
        _key_size(0),
        _q_ctx(NULL) {};
    ~AssistAttentionParllelRequest() {};
    int fill_request(xbox::XboxHandle* handler);
    int parse_response(xbox::XboxHandle* handler);
    int set_data(im::remix::QueryContext* ctx);
private:
    int _key_size;
    im::remix::QueryContext* _q_ctx;
};

class FeedECommerceDeepcfqUserVecParllelRequest : public XboxParallelRequest {
public:
    FeedECommerceDeepcfqUserVecParllelRequest() : 
        _key_size(0),
        _q_ctx(NULL) {};
    ~FeedECommerceDeepcfqUserVecParllelRequest() {};
    int fill_request(xbox::XboxHandle* handler);
    int parse_response(xbox::XboxHandle* handler);
    int set_data(im::remix::QueryContext* ctx);
private:
    int _key_size;
    im::remix::QueryContext* _q_ctx;
};

class BesLpSdkTimeProfileParallelRequest : public XboxParallelRequest {
public:
    BesLpSdkTimeProfileParallelRequest() :
        _key_size(0),
        _q_ctx(NULL){};
    ~BesLpSdkTimeProfileParallelRequest() {};
    int fill_request(xbox::XboxHandle* handler);
    int parse_response(xbox::XboxHandle* handler);
    int set_data(im::remix::QueryContext* ctx);
private:
    int _key_size;
    im::remix::QueryContext* _q_ctx;
};

class BesCuidbookParallelRequest : public XboxParallelRequest {
public:
    BesCuidbookParallelRequest() :
        _key_size(0),
        _q_ctx(NULL){};
    ~BesCuidbookParallelRequest() {};
    int fill_request(xbox::XboxHandle* handler);
    int parse_response(xbox::XboxHandle* handler);
    int set_data(im::remix::QueryContext* ctx);
private:
    int _key_size;
    im::remix::QueryContext* _q_ctx;
};

class BesAtCuidbookParallelRequest : public XboxParallelRequest {
public:
    BesAtCuidbookParallelRequest() :
        _key_size(0),
        _q_ctx(NULL){};
    ~BesAtCuidbookParallelRequest() {};
    int fill_request(xbox::XboxHandle* handler);
    int parse_response(xbox::XboxHandle* handler);
    int set_data(im::remix::QueryContext* ctx);
private:
    int _key_size;
    im::remix::QueryContext* _q_ctx;
};

class BesDxdInfoParallelRequest : public XboxParallelRequest {
public:
    BesDxdInfoParallelRequest() :
        _key_size(0),
        _q_ctx(NULL){};
    ~BesDxdInfoParallelRequest() {};
    int fill_request(xbox::XboxHandle* handler);
    int parse_response(xbox::XboxHandle* handler);
    int set_data(im::remix::QueryContext* ctx);
private:
    int _key_size;
    im::remix::QueryContext* _q_ctx;
};

class BesQueryParallelRequest : public XboxParallelRequest {
public:
    BesQueryParallelRequest() :
        _key_size(0),
        _q_ctx(NULL){};
    ~BesQueryParallelRequest() {};
    int fill_request(xbox::XboxHandle* handler);
    int parse_response(xbox::XboxHandle* handler);
    int set_data(im::remix::QueryContext* ctx);
private:
    int _key_size;
    im::remix::QueryContext* _q_ctx;
};

class BesLongGsParallelRequest : public XboxParallelRequest {
public:
    BesLongGsParallelRequest() :
        _key_size(0),
        _q_ctx(NULL){};
    ~BesLongGsParallelRequest() {};
    int fill_request(xbox::XboxHandle* handler);
    int parse_response(xbox::XboxHandle* handler);
    int set_data(im::remix::QueryContext* ctx);
private:
    int _key_size;
    im::remix::QueryContext* _q_ctx;
};

class BesUserActionParallelRequest : public XboxParallelRequest {
public:
    BesUserActionParallelRequest() :
        _key_size(0),
        _q_ctx(NULL){};
    ~BesUserActionParallelRequest() {};
    int fill_request(xbox::XboxHandle* handler);
    int parse_response(xbox::XboxHandle* handler);
    int set_data(im::remix::QueryContext* ctx);
private:
    int _key_size;
    im::remix::QueryContext* _q_ctx;
};

class BesUserActionNewParallelRequest : public XboxParallelRequest {
public:
    BesUserActionNewParallelRequest() :
        _key_size(0),
        _q_ctx(NULL){};
    ~BesUserActionNewParallelRequest() {};
    int fill_request(xbox::XboxHandle* handler);
    int parse_response(xbox::XboxHandle* handler);
    int set_data(im::remix::QueryContext* ctx);
private:
    int _key_size;
    im::remix::QueryContext* _q_ctx;
};

class BesRecallTradeModelRequest: public XboxParallelRequest {
    public:
        BesRecallTradeModelRequest():
            _key_size(0),
            _q_ctx(NULL){};
        ~BesRecallTradeModelRequest() {};
        int fill_request(xbox::XboxHandle* handler);
        int parse_response(xbox::XboxHandle* handler);
        int set_data(im::remix::QueryContext* ctx);
    private:
        int _key_size;
        int _scene_key_idx = -1;
        im::remix::QueryContext* _q_ctx;
};

class BesRealTimeQueryRedis {
    public:
        BesRealTimeQueryRedis():
            _q_ctx(NULL){};

        ~BesRealTimeQueryRedis(){};

        int write_redis();
        int read_redis();
        int set_data(im::remix::QueryContext* ctx);

    private:
        vector<std::string> redis_keys;
        im::remix::QueryContext* _q_ctx;
};
class BesRecallU2iMegaModelRequest: public XboxParallelRequest {
    public:
        BesRecallU2iMegaModelRequest():
            _key_size(0),
            _q_ctx(NULL){};
        ~BesRecallU2iMegaModelRequest() {};
        int fill_request(xbox::XboxHandle* handler);
        int parse_response(xbox::XboxHandle* handler);
        int set_data(im::remix::QueryContext* ctx);
    private:
        int _key_size;
        im::remix::QueryContext* _q_ctx;
};

// fanmengzhen
class BesYifangCrowdRequest: public XboxParallelRequest {
    public:
        BesYifangCrowdRequest():
            _key_size(0),
            _q_ctx(NULL){};
        ~BesYifangCrowdRequest() {};
        int fill_request(xbox::XboxHandle* handler);
        int parse_response(xbox::XboxHandle* handler);
        int set_data(im::remix::QueryContext* ctx);
    private:
        int _key_size;
        im::remix::QueryContext* _q_ctx;
};

class BesEfiDeviceWhiteListRequest: public XboxParallelRequest {
    public:
        BesEfiDeviceWhiteListRequest():
            _key_size(0),
            _q_ctx(NULL){};
        ~BesEfiDeviceWhiteListRequest() {};
        int fill_request(xbox::XboxHandle* handler);
        int parse_response(xbox::XboxHandle* handler);
        int set_data(im::remix::QueryContext* ctx);
    private:
        int _key_size;
        im::remix::QueryContext* _q_ctx;
};

class BesIaaFreqCrowdParllelRequest : public XboxParallelRequest {
public:
    BesIaaFreqCrowdParllelRequest() : 
        _key_size(0),
        _q_ctx(NULL) {};
    ~BesIaaFreqCrowdParllelRequest() {};
    int fill_request(xbox::XboxHandle* handler);
    int parse_response(xbox::XboxHandle* handler);
    int set_data(im::remix::QueryContext* ctx);
private:
    int _key_size;
    im::remix::QueryContext* _q_ctx;
};

}

}
}
#endif  // INCLUDE/FEEDBES_PROFILE_MODULE_H

/* vim: set ts=4 sw=4 sts=4 tw=100 */
