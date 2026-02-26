/***************************************************************************
 * 
 * Copyright (c) 2019 Baidu.com, Inc. All Rights Reserved
 * 
 **************************************************************************/
 
 
 
/**
 * @file include/xboxcenter_process_module.h
 * @author menjunyi(com@baidu.com)
 * @date 2019-10-12 18:40:07
 * @brief  interact with xbox
 *
 **/

#ifndef  APP_ECOM_FEED_FEEDAS_XBOXCENTER_PROCESS_MODULE_H
#define  APP_ECOM_FEED_FEEDAS_XBOXCENTER_PROCESS_MODULE_H

#include "remix_pub.h"
#include "filter_base_module.h"
#include "feedas_process_data.h"
#include "feedas_defines.h"
#include "feedas_thread_data.h"
#include "feedas_ubmonitor.h"

#include "common_data_struct.h"
#include "ums_process_module.h"
#include "kaiwu_process_module.h"

//当前阶段的xbox请求尽量放在本模块中
namespace feed {
namespace feedas {

    
//===================XboxCenterProcessProcData 区域================
class XboxCenterProcessProcData: public im::remix::ModBaseProcData {

public:
    virtual int initialize(const im::remix::RemixConfUnit *module_conf_unit);
    const char* get_conf_item_to_item_advec() {
        return _conf_item_to_item_advec;
    }
    const char* get_conf_agile_feedback_control_table() {
        return _conf_agile_feedback_control_table;
    }
    const char* get_conf_positionq_user_info_xbox_table() {
        return _conf_positionq_user_info_xbox_table;
    }
    const char* get_conf_boost_pv_xbox_table() {
        return _conf_boost_pv_xbox_table;
    }
    const char* get_conf_acg_credit_score_xbox_table() {
        return _conf_acg_credit_score_xbox_table;
    }
    const char* get_conf_game_crowd_xbox_table() {
        return _conf_game_crowd_xbox_table;
    }
    const char* get_conf_eplay_ideaid_30days_table() {
        return _conf_eplay_ideaid_30days_table;
    }

    const char* get_assistq_union_model_xbox_table() {
        return _assistq_union_model_xbox_table;
    }


// 数据成员定义区域
public:
    char _conf_item_to_item_advec[50];
    char _conf_agile_feedback_control_table[64];
    char _conf_positionq_user_info_xbox_table[64];
    char _conf_boost_pv_xbox_table[64];
    char _conf_acg_credit_score_xbox_table[64];
    char _conf_game_crowd_xbox_table[64];
    char _conf_eplay_ideaid_30days_table[64];
    char _assistq_union_model_xbox_table[64];
};

//===================XboxCenterProcessQueryContext 区域================
class XboxCenterProcessQueryCtx : public im::remix::ModBaseQueryContext {
public:
    // std::map<std::string, std::string>& get_attention_conv_map() {
    //     return _attention_conv_map;
    // }
    bsl::string& get_attention_video_convprofile() {
        return attention_video_convprofile;
    }
    bsl::string& get_short_attentions_convprofile() {
        return short_attentions_convprofile;
    }
    bsl::string& get_attention_statics_convprofile() {
        return attention_statics_convprofile;
    }
    bsl::string& get_secondary_cate_convprofile() {
        return secondary_cate_convprofile;
    }
    bsl::string& get_video_subcate_convprofile() {
        return video_subcate_convprofile;
    }
    bsl::string& get_news_style_convprofile() {
        return news_style_convprofile;
    }
    bsl::string& get_short_recent_convprofile() {
        return short_recent_convprofile;
    }
    bsl::string& get_age_gender_convprofile() {
        return age_gender_convprofile;
    }
    bsl::string& get_refresh_convprofile() {
        return refresh_convprofile;
    }

public:
    virtual int init_context();
    virtual int prepare_context(bsl::mempool *mempool);
    virtual int clear();
    // 添加notice日志
    void record_notice_log(im::remix::QueryContext* q_ctx);
    // 添加监控项
    void record_monitor_items(im::remix::QueryContext* qctx);

    // attention to conv
    // std::map<std::string, std::string> _attention_conv_map;
    bsl::string attention_video_convprofile;
    bsl::string short_attentions_convprofile;
    bsl::string attention_statics_convprofile;
    bsl::string secondary_cate_convprofile;
    bsl::string video_subcate_convprofile;
    bsl::string news_style_convprofile;
    bsl::string short_recent_convprofile;
    bsl::string age_gender_convprofile;
    bsl::string refresh_convprofile;
    uint32_t _key_size;
    uint32_t _res_key_size;

    // 从xbox获取该cuid的历史query实体，并merge最新的搜索记录
    std::map<std::string, UserIntentionItem> intention_query2records;
    std::vector<UserIntentionItem> xbox_added_intention_query; 
    std::vector<UserIntentionItem> xbox_returned_query_entities; 

    feed::BoostPvType boost_pv_type_from_xbox;
};

//===================XboxCenterProcess区域================
class XboxCenterProcessModule : public im::remix::FilterModule { 
public:
    XboxCenterProcessModule(const std::string& identifier): FilterModule(identifier) {}

    DECLEAR_MODULE_PROC_DATA(XboxCenterProcessProcData)
    DECLEAR_MODULE_QUERY_CONTEXT(XboxCenterProcessQueryCtx)

    virtual im::remix::remix_ret_t handle_data(
            im::remix::Environment* env,
            im::remix::QueryContext *q_ctx);

    virtual im::remix::remix_ret_t register_conf();
    virtual im::remix::remix_ret_t register_dict();
    virtual im::remix::remix_ret_t init_monitor_item();
    bool should_ignore(im::remix::Environment* env,
            im::remix::QueryContext* q_ctx);


private:
// =============请勿定义数据成员==========

};

/*继承XboxParallelRequest,完成其中的fill_request and parse_response函数*/
namespace xbox_center {

class FeedOnlineInterestFeatureSearchParllelRequest : public XboxParallelRequest {
public:
    FeedOnlineInterestFeatureSearchParllelRequest() :
        _key_size(0),
        _q_ctx(NULL) {};
    ~FeedOnlineInterestFeatureSearchParllelRequest() {};
    int fill_request(xbox::XboxHandle* handler);
    int parse_response(xbox::XboxHandle* handler);
    int set_data(im::remix::QueryContext* ctx);
    std::vector<std::string> get_history_search_list();
private:
    int _key_size;
    im::remix::QueryContext* _q_ctx;
};
class ItemToItemAdVecSearchParllelRequest : public XboxParallelRequest {
public:
    ItemToItemAdVecSearchParllelRequest() : 
        _key_size(0),
        _q_ctx(NULL) {};
    ~ItemToItemAdVecSearchParllelRequest() {};
    int fill_request(xbox::XboxHandle* handler);
    int parse_response(xbox::XboxHandle* handler);
    int set_data(im::remix::QueryContext* ctx, XboxCenterProcessProcData* xboxcenter_pid);
private:
    int _key_size;
    im::remix::QueryContext* _q_ctx;
    XboxCenterProcessProcData* _xboxcenter_pid;
};

class AgileFeedbackControlParallelRequest : public XboxParallelRequest {
public:
    AgileFeedbackControlParallelRequest() :
        _key_size(0),
        _q_ctx(NULL) {}
    ~AgileFeedbackControlParallelRequest() {};

    int fill_request(xbox::XboxHandle* handler);
    int parse_response(xbox::XboxHandle* handler);
    int set_data(im::remix::QueryContext* ctx);
private:
    int _key_size;
    im::remix::QueryContext* _q_ctx;
};

class UserEmbOfGraphParllelRequest : public XboxParallelRequest {
public:
    UserEmbOfGraphParllelRequest() : 
        _key_size(0),
        _q_ctx(NULL) {};
    ~UserEmbOfGraphParllelRequest() {};
    int fill_request(xbox::XboxHandle* handler);
    int parse_response(xbox::XboxHandle* handler);
    int set_data(im::remix::QueryContext* ctx);
private:
    int _key_size;
    im::remix::QueryContext* _q_ctx;

};

class BoostPvParallelRequest : public XboxParallelRequest {
    public:
        BoostPvParallelRequest():
            _key_size(0),
            _q_ctx(NULL) {};
        ~BoostPvParallelRequest() {};
        int fill_request(xbox::XboxHandle* handler);
        int parse_response(xbox::XboxHandle* handler);
        int set_data(im::remix::QueryContext* ctx);
    private:
        int _key_size;
        im::remix::QueryContext* _q_ctx;
};

class AcgCreditScoreParallelRequest : public XboxParallelRequest {
    public:
        AcgCreditScoreParallelRequest():
            _key_size(0),
            _q_ctx(NULL) {};
        ~AcgCreditScoreParallelRequest() {};
        int fill_request(xbox::XboxHandle* handler);
        int parse_response(xbox::XboxHandle* handler);
        int set_data(im::remix::QueryContext* ctx);
    private:
        int _key_size;
        im::remix::QueryContext* _q_ctx;
};


class AssistqUnionModelParallelRequest : public XboxParallelRequest {
    public:
        AssistqUnionModelParallelRequest():
            _key_size(0),
            _q_ctx(NULL) {
                _cuid_keys.clear();
                _modelid_keys.clear();
            };
        ~AssistqUnionModelParallelRequest() {};
        int fill_request(xbox::XboxHandle* handler);
        int parse_response(xbox::XboxHandle* handler);
        int set_data(im::remix::QueryContext* ctx);
    private:
        int _key_size;
        std::vector<AssistQUnionModelInfo> _cuid_keys;
        std::vector<AssistQUnionModelInfo> _modelid_keys;
        im::remix::QueryContext* _q_ctx;
};

class GameCrowdParallelRequest : public XboxParallelRequest {
    public:
        GameCrowdParallelRequest():
            _key_size(0),
            _q_ctx(NULL) {};
        ~GameCrowdParallelRequest() {};
        int fill_request(xbox::XboxHandle* handler);
        int parse_response(xbox::XboxHandle* handler);
        int set_data(im::remix::QueryContext* ctx);
    private:
        int _key_size;
        im::remix::QueryContext* _q_ctx;
};

class EplayIdeaid30daysParllelRequest : public XboxParallelRequest {
    public:
        EplayIdeaid30daysParllelRequest():
            _key_size(0),
            _q_ctx(NULL) {};
        ~EplayIdeaid30daysParllelRequest() {};
        int fill_request(xbox::XboxHandle* handler);
        int parse_response(xbox::XboxHandle* handler);
        int set_data(im::remix::QueryContext* ctx);
    private:
        int _key_size;
        im::remix::QueryContext* _q_ctx;
};


}
float get_median(std::vector<float>& a);
float decay(float value, uint32_t timestamp, float decay_coef=90 * 24 * 60 * 60);

// 将ums、广告实体和kaiwu_query一同聚合
int get_merged_intention(im::remix::QueryContext* q_ctx);

}
}

#endif  //APP_ECOM_FEED_FEEDAS_XBOXCENTER_PROCESS_MODULE_H

/* vim: set expandtab ts=4 sw=4 sts=4 tw=100: */
