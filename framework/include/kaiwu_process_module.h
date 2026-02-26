// Copyright (c) 2016 Baidu.com, Inc. All Rights Reserved

#ifndef APP_ECOM_FEED_FEEDAS_KAIWU_PROCESS_MODULE_H
#define APP_ECOM_FEED_FEEDAS_KAIWU_PROCESS_MODULE_H

#include "remix_pub.h"
#include "pbrpc_module_data.h"
#include "pbrpc_base_module.h"
#include "upin_process_module.h"
#include "feedas_defines.h"
#include "intentservice_process_module.h"

namespace feed {
namespace feedas {

class KaiwuProcessProcData : public im::remix::ModBaseProcData {
public:
    KaiwuProcessProcData() {}
    ~KaiwuProcessProcData() {}


private:

};

class KaiwuProcessQueryCtx : public im::remix::PbrpcModQueryContext {
public:
    KaiwuProcessQueryCtx(){ clear();}
    ~KaiwuProcessQueryCtx() {}
    const std::string& get_kaiwu_ip() const {
        return _kaiwu_ip;
    }
    const kaiwu_attr_t& get_kaiwu_attr_t() const {
        return  _kaiwu_attr;
    }
    bool is_kaiwu_valid() const {
        return _is_kaiwu_valid;
    }
    int clear() {
        PbrpcModQueryContext::clear();
        _kaiwu_attr.clear_all();
        _kaiwu_ip.clear();
        _is_kaiwu_valid = false;
        _app_infos.clear();
        _looklike_crowds.clear();
        _kaiwu_education = 0;
        _kaiwu_gender = 0;
        _pa_rt_tags.clear();
        _pa_it_tags.clear();
        _pa_kt_list.clear();
        _pa_user_profile.clear();
        _gd_direct_crowds.clear();
        _hao_kan_list.clear();
        _pa_pc_query.clear();
        _pa_wise_query.clear();
    
        return 0;
    }


    // kaiwu
    kaiwu_attr_t _kaiwu_attr;
    std::string _kaiwu_ip;
    bool _is_kaiwu_valid;
    uint64_t _kaiwu_education;
    uint64_t _kaiwu_gender;

    //appid
    std::vector<kaiwu::kaiwu4nad::AppItem> _app_infos;
    //lookalike
    std::vector<kaiwu::kaiwu4nad::UserProfile> _looklike_crowds;
    //pa_rt_tags
    std::vector<kaiwu::kaiwu4nad::UserProfile> _pa_rt_tags;
    //pa_it_tags
    std::vector<kaiwu::kaiwu4nad::UserProfile> _pa_it_tags;
    //pa_kt_list
    std::vector<kaiwu::kaiwu4nad::EIQueryItem> _pa_kt_list;
    //pa_user_profile
    std::vector<kaiwu::kaiwu4nad::UserProfile> _pa_user_profile;
    //gd_direct_crowds
    std::vector<kaiwu::kaiwu4nad::UserProfile> _gd_direct_crowds;
    //hao_kan_list
    std::vector<kaiwu::kaiwu4nad::Haokan> _hao_kan_list;
    //pc_query
    std::vector<kaiwu::kaiwu4nad::QueryItem> _pa_pc_query;
    //wise_query
    std::vector<kaiwu::kaiwu4nad::QueryItem> _pa_wise_query;

    friend class KaiwuProcessModule;
};

class KaiwuProcessModule : public im::remix::PbrpcBaseModule {
public:
    explicit KaiwuProcessModule(const std::string& identifier)
        : im::remix::PbrpcBaseModule(identifier) {}

    DECLEAR_MODULE_PROC_DATA(KaiwuProcessProcData)
    DECLEAR_MODULE_QUERY_CONTEXT(KaiwuProcessQueryCtx)

    // 模块已下线
    im::remix::remix_ret_t handle_response(im::remix::Environment *env, im::remix::QueryContext *q_ctx) {
        return im::remix::REMIX_GO_ON;
    }
    im::remix::remix_ret_t prepare_request(im::remix::Environment *env, im::remix::QueryContext *q_ctx){
        return im::remix::REMIX_GO_ON;
    }
    bool should_ignore(im::remix::Environment* env, im::remix::QueryContext* ctx) {
        return true;
    }

    // 声明RpcService的Stub和Method, 生成send函数
    DECLARE_RPC_SEND_REQUEST_METHOD(kaiwu::kaiwu4nad::Kaiwu4NadService_Stub, search,
            kaiwu::kaiwu4nad::Kaiwu4NadRequest, kaiwu::kaiwu4nad::Kaiwu4NadResponse)

public:

    // Module 禁止成员变量
};

} // namespace feedas
} // namespace feed

#endif  // APP_ECOM_FEED_FEEDAS_KAIWU_PROCESS_MODULE_H

/* vim: set ts=4 sw=4 sts=4 tw=100 et: */
