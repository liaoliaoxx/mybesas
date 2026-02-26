/***************************************************************************
 * 
 * Copyright (c) 2016 Baidu.com, Inc. All Rights Reserved
 * 
 **************************************************************************/
 
 
 
/**
 * @file include/predictor_callbacker.h
 * @author fangyanwu(com@baidu.com)
 * @date 2016/12/23 16:50:49
 * @brief 
 *  
 **/

#ifndef  APP_ECOM_FEED_FEEDAS_PREDICT_SCHEMA_EXTRACTOR_H
#define  APP_ECOM_FEED_FEEDAS_PREDICT_SCHEMA_EXTRACTOR_H

#include "bsl/map.h"
#include "predictor_api.pb.h"

// 前置声明区域
namespace im {
namespace remix {
    class QueryContext;
}
}

namespace predictor_if {
class ResponseData;
class RequestData;
}

namespace feed {
namespace predictor {
namespace api {
    class RequestInnerData;
    class ResponseData;
}
}
}

namespace feed {
namespace feedas {

class advt_data_t;
class NewSeparateModelConf;
// 接口升级, query 和 pair层级区分形参
// 接口升级, query 和 pair层级区分形参
// 接口升级, query 和 pair层级区分形参
typedef const char* (*query_schema_extractor)(im::remix::QueryContext*);
typedef const char* (*pair_schema_extractor)(im::remix::QueryContext*, const advt_data_t*);
typedef const char* (*auto_query_schema_extractor)(im::remix::QueryContext*, const std::string &);
class SchemaExtractor {
public:
    SchemaExtractor(query_schema_extractor e): 
        _extractor_query(e), _extractor_pair(nullptr), _extractor_auto_query(nullptr) {}
    SchemaExtractor(pair_schema_extractor e): 
        _extractor_query(nullptr), _extractor_pair(e), _extractor_auto_query(nullptr) {}
    SchemaExtractor(auto_query_schema_extractor e) : 
        _extractor_query(nullptr), _extractor_pair(nullptr), _extractor_auto_query(e) {}
    SchemaExtractor(query_schema_extractor e_q, pair_schema_extractor e_p)
        : _extractor_query(e_q), _extractor_pair(e_p), _extractor_auto_query(nullptr) {}
    SchemaExtractor(query_schema_extractor e_q, pair_schema_extractor e_p, auto_query_schema_extractor e_a)
        : _extractor_query(e_q), _extractor_pair(e_p), _extractor_auto_query(e_a) {}
    void fetch_schema_extractor(query_schema_extractor& e) const {
        e = _extractor_query;
    }
    void fetch_schema_extractor(pair_schema_extractor& e) const {
        e = _extractor_pair;
    }
    void fetch_schema_extractor(auto_query_schema_extractor& e) const {
        e = _extractor_auto_query;
    }
private:
    query_schema_extractor _extractor_query;
    pair_schema_extractor _extractor_pair;
    auto_query_schema_extractor _extractor_auto_query;
};

// pair reserved 
typedef int (*pair_reserved_extractor)(im::remix::QueryContext*, advt_data_t*, std::string&, uint32_t&);

// 如果pair层级数据不来自于广告，需要自行设置
typedef int (*extra_schema_handler)(im::remix::QueryContext*, predictor_if::RequestData*);

// 对结果进行处理的回调
typedef int (*model_response_handler)(im::remix::QueryContext*, predictor_if::ResponseData*);

// 如果pair层级数据不来自于广告，需要自行设置
typedef int (*new_extra_schema_handler)(im::remix::QueryContext*, feed::predictor::api::RequestInnerData*);

// 对观星结果进行处理的回调函数（广告级别）
typedef int (*adv_response_handler)(im::remix::QueryContext*, const feed::predictor::api::ResQuality&, advt_data_t*);

// 请求model的条件判定
typedef bool (*request_condition_handler)(im::remix::QueryContext*);

// 请求观星时ad的判定条件
typedef bool(*ad_condition_handler)(im::remix::QueryContext*, advt_data_t*, const NewSeparateModelConf*);

class SchemaExtractorManager {

public:

    // 初始化map
    int initialize();
    int finalize();

    //TODO 以下register和find代码可复用,待优化

    // 注册schema extractor
    int register_extractor();
    int register_extractor(const std::string &, auto_query_schema_extractor);

    // 生成64位签名
    int generate_key_sign(const char* key, uint64_t* sign);

    // 查找sign对应的schema-key
    const char* find_schema_key(const uint64_t&);

    // 查找sign对应的schame extractor
    bool exist_extractor(const uint64_t&);
    int find_extractor(const uint64_t&, query_schema_extractor&);
    int find_extractor(const uint64_t&, pair_schema_extractor&);
    int find_extractor(const uint64_t&, auto_query_schema_extractor&);

    // 查找sign对应的schame extractor_idx
    int find_extractor_idx(const uint64_t&);

    // extractor_size
    int extractor_size() {
        return _key_mapping.size();
    }

    // 注册extra schema extractor
    int register_extra_extractor();

    // 查找对应的schame extractor
    extra_schema_handler find_extra_extractor(const char*);

    // 查找对应的schame extractor
    new_extra_schema_handler find_extra_extractor_new(const char*);

    // 注册处理结果的回调
    int register_response_handler();

    // 查找对应处理结果的回调
    model_response_handler find_response_handler(const char*);

    // 查找对应处理结果的回调
    adv_response_handler find_adv_response_handler(const char*);

    // 注册请求Q的条件判断
    int register_condition_handler();

    // 查找请求Q的条件判断
    request_condition_handler find_condition_handler(const char* key);

    // 查找请求Q的Ad条件判断
    ad_condition_handler find_ad_condition_handler(const char* key);
    
    // 注册extra schema extractor
    int register_pair_reserved_extractor();

    // 查找sign对应的pair reserved extractor
    pair_reserved_extractor find_pair_reserved_extractor(const uint64_t&);

public:

    static SchemaExtractorManager* instance() {
        static SchemaExtractorManager _instance;
        return &_instance;
    }

    // 与qs约定的schema数量，增大须跟qs同步
    enum { MAX_SCHEMA_NUM = 90 };

private:

    // 所有注册的schema的callbacks，不分层级
    // key_mapping保存schema-key
    typedef bsl::hashmap<uint64_t, SchemaExtractor*> SchemaExtractorMapping;
    SchemaExtractorMapping _mapping;
    bsl::hashmap<uint64_t, const char*> _key_mapping;
    bsl::hashmap<uint64_t, int> _idx_mapping;

    // pair_reserved
    typedef bsl::hashmap<uint64_t, pair_reserved_extractor> PairReservedExtractorMapping;
    PairReservedExtractorMapping _pair_reserved_mapping;

    // 所有自定义的extra_schema_handler
    typedef bsl::hashmap<uint64_t, extra_schema_handler> ExtraSchemaHandlerMapping;
    typedef bsl::hashmap<uint64_t, new_extra_schema_handler> NewExtraSchemaHandlerMapping;
    ExtraSchemaHandlerMapping _handler_mapping;
    NewExtraSchemaHandlerMapping _handler_mapping_new;

    // 所有自定义保存结果的函数
    typedef bsl::hashmap<uint64_t, model_response_handler> ResponseHandlerMapping;
    typedef bsl::hashmap<uint64_t, adv_response_handler> AdvResponseHandlerMapping;
    ResponseHandlerMapping _res_handler_mapping;
    AdvResponseHandlerMapping _adv_response_handler_mapping;

    // 所有自定义的条件判定函数
    typedef bsl::hashmap<uint64_t, request_condition_handler> ConditionHandlerMapping;
    ConditionHandlerMapping _condition_handler_mapping;

    // 所有自定义的广告条件判定函数
    typedef bsl::hashmap<uint64_t, ad_condition_handler> AdConditionHandlerMapping;
    AdConditionHandlerMapping _ad_condition_handler_mapping;
};

}
}

#endif  //APP_ECOM_FEED_FEEDAS_PREDICT_SCHEMA_EXTRACTOR_H

/* vim: set expandtab ts=4 sw=4 sts=4 tw=100: */
