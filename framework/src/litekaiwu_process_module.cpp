/***************************************************************************
 * 
 * Copyright (c) 2019 Baidu.com, Inc. All Rights Reserved
 * 
 **************************************************************************/
 
 
 
/**
 * @file litekaiwu_process_module.cpp
 * @author work(xuxueyi@baidu.com)
 * @date 2019/10/16 15:32:08
 * @brief 
 *  
 **/


#include "litekaiwu_process_module.h"
#include "feedas_defines.h"
#include <string>
#include "data_manager_module.h"
#include "common_data_struct.h"
#include "feedas_gflags.h"
#include "feedas_ubmonitor.h"
#include "feedas_debugpf_api.h"
#include "feedas_fengsui.h"
#include <cmath>
#include "utility.h"
#include "req_process_module.h"

#define MOD_NAME "LiteKaiwuProcessModule"

namespace feed {
namespace feedas {

MODULE_REGISTER(LiteKaiwuProcessModule)

static const int MAX_PROFILE_SIZE = 1024;
static const uint32_t MAX_DMP_USER_PROFILE_PB_LEN = 64 * 1024;

int LiteKaiwuProcessProcData::initialize(const im::remix::RemixConfUnit* module_conf_unit) {
    if (module_conf_unit == NULL) {
        CFATAL_LOG("module_conf_unit == NULL");
        return -1;
    }

    // Read Conf Here

    return 0;
}

int LiteKaiwuProcessQueryCtx::init_context() {
    
    clear();
    return 0;
}

int LiteKaiwuProcessQueryCtx::clear() {
    PbrpcModQueryContext::clear();
    _lite_kaiwu_ip = "";
    _is_lite_kaiwu_valid = false;
    return 0;
}

void LiteKaiwuProcessQueryCtx::record_notice_log(im::remix::QueryContext* q_ctx) {
}

void LiteKaiwuProcessQueryCtx::record_monitor_items(im::remix::QueryContext* q_ctx){
}

void LiteKaiwuProcessQueryCtx::record_index_log(im::remix::QueryContext *q_ctx) {
}

int LiteKaiwuProcessModule::parse_response(im::remix::QueryContext* q_ctx, uap::proto::dmp::DMPResponse* response){
    CHECK_FATAL_RETURN_REMIX(response != NULL);
    CHECK_FATAL_RETURN_REMIX(q_ctx != NULL);
    
    KaiwuProcessQueryCtx* kaiwu_ctx = dynamic_cast<KaiwuProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, KaiwuProcessModule));
    CHECK_FATAL_RETURN_REMIX(kaiwu_ctx != NULL);

    CDEBUG_LOG("lite_kaiwu response:%s", response->DebugString().c_str());
    uint32_t dmp_lookalike_num_limit = PD()->global_params_conf->dmp_lookalike_num_limit();
    uint32_t dmp_rt_tag_num_limit = PD()->global_params_conf->dmp_rt_tag_num_limit();
    if (kaiwu_ctx->_looklike_crowds.size() >= dmp_lookalike_num_limit && kaiwu_ctx->_pa_user_profile.size() >= dmp_rt_tag_num_limit){
        return -1;
    }

    if (response->has_user_feature()){
        int profiles_size = response->user_feature().profiles_size();
        for (int profiles_index = 0; profiles_index < profiles_size; ++profiles_index) {
            if (response->user_feature().profiles(profiles_index).has_profile_scope() && 
                uap::proto::dmp::UserFeature::UserProfile::LAL == 
                response->user_feature().profiles(profiles_index).profile_scope()){

                const uap::proto::dmp::UserFeature::UserProfile& user_profile_pb = response->user_feature()
                    .profiles(profiles_index);
                uint32_t profile_tags_size = user_profile_pb.profile_tags_size();
                if (profile_tags_size == 0){
                    continue;
                }

                int profile_tags_len = min(profile_tags_size, dmp_lookalike_num_limit);
                kaiwu_ctx->_looklike_crowds.reserve(profile_tags_len);
                profile_tags_len = min(profile_tags_size, dmp_rt_tag_num_limit);
                kaiwu_ctx->_pa_user_profile.reserve(profile_tags_len);

                for (int tag_index = 0; tag_index < profile_tags_size; tag_index++) {
                    bool add = false;
                    if (user_profile_pb.profile_tags(tag_index).has_openid_property()){
                        if (kaiwu_ctx->_pa_user_profile.size() < dmp_rt_tag_num_limit){
                            kaiwu_ctx->_pa_user_profile.push_back(kaiwu::kaiwu4nad::UserProfile());
                            kaiwu::kaiwu4nad::UserProfile& one_user_profile = kaiwu_ctx->_pa_user_profile.back();
                            one_user_profile.set_tag_id(user_profile_pb.profile_tags(tag_index).tag_id());
                            one_user_profile.set_weight(user_profile_pb.profile_tags(tag_index).weight());
                            one_user_profile.set_source(kaiwu::kaiwu4nad::UserProfile::SHANTOU);
                            one_user_profile.set_timestamp(user_profile_pb.profile_tags(tag_index).timestamp());
                            uap::proto::dmp::UserFeature::UserProfile::ProfileTag::OpenidProperty*  openid_property = 
                                one_user_profile.mutable_openid_property();
                            if (openid_property == NULL) {
                                CWARNING_LOG("openid_property is null");
                                return -1;
                            }
                            *openid_property = user_profile_pb.profile_tags(tag_index).openid_property();
                            add = true;
                            CDEBUG_LOG("pa_user_profile lite_kaiwu looklike_item:%s", one_user_profile.DebugString().c_str());
                        }
                    } else {
                        if (kaiwu_ctx->_looklike_crowds.size() < dmp_lookalike_num_limit) {
                            kaiwu_ctx->_looklike_crowds.push_back(kaiwu::kaiwu4nad::UserProfile());
                            kaiwu::kaiwu4nad::UserProfile& looklike_crowd = kaiwu_ctx->_looklike_crowds.back();
                            looklike_crowd.set_tag_id(user_profile_pb.profile_tags(tag_index).tag_id());
                            looklike_crowd.set_weight(user_profile_pb.profile_tags(tag_index).weight());
                            looklike_crowd.set_source(kaiwu::kaiwu4nad::UserProfile::LOOKALIKE);
                            looklike_crowd.set_timestamp(user_profile_pb.profile_tags(tag_index).timestamp());
                            add = true;
                            CDEBUG_LOG("looklike_crowds lite_kaiwu looklike_item:%s", looklike_crowd.DebugString().c_str());
                        }
                    }
                    if (!add){
                        break;
                    }
                }
                std::vector<kaiwu::kaiwu4nad::UserProfile> (kaiwu_ctx->_looklike_crowds).swap(kaiwu_ctx->_looklike_crowds);
                std::vector<kaiwu::kaiwu4nad::UserProfile> (kaiwu_ctx->_pa_user_profile).swap(kaiwu_ctx->_pa_user_profile);
                break;
               
            }
        }
    }
    return 0;
}

}

}
#undef MOD_NAME

/* vim: set expandtab ts=4 sw=4 sts=4 tw=100: */
