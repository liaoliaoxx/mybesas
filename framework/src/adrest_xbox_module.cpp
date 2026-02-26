// Copyright (C) 2018 Baidu.com, Inc. All rights reserved
// @author liaojian (liaojian@baidu.com)
// @brief 
#include "adrest_xbox_module.h"
#include "adrest_process_module.h"
#include "feedas_defines.h"
#include "common_data_struct.h"
#include "feedas_gflags.h"
#include "feedas_ubmonitor.h"
#include "feedas_debugpf_api.h"
#include "feedas_utils.h"
#include "program_xbox.pb.h"
#include "advector_cos.pb.h"

const std::string MOD_NAME = "FeedAdrestXboxModule";

namespace feed {
namespace feedas{
MODULE_REGISTER(FeedAdrestXboxModule);

void FeedAdrestXboxQueryCtx::record_notice_log(im::remix::QueryContext* q_ctx) {
    CHECK_NULL_VOID(q_ctx);
    ThreadData& td = TD(q_ctx);
    bsl::string& notice_log = td.notice_log_buffer;
    return;
}

void FeedAdrestXboxQueryCtx::record_monitor_items(im::remix::QueryContext* qctx) {
    FEEDAS_ADD_MONITOR(ubmonitor::ADREST_XBOX_PROCESS_TIME, _mod_query_time.usec_elapsed());
    return;
}

im::remix::remix_ret_t FeedAdrestXboxModule::register_conf() {
    return im::remix::REMIX_GO_ON;
}

im::remix::remix_ret_t FeedAdrestXboxModule::register_dict() {
    return im::remix::REMIX_GO_ON;
}

im::remix::remix_ret_t FeedAdrestXboxModule::init_monitor_item() {
    CHECK_FUNC(ubmonitor::adrest_xbox_register_monitor(), im::remix::REMIX_ERROR, "failed to register monitor for adrest_xbox_module");
    return im::remix::REMIX_GO_ON;
}

im::remix::remix_ret_t FeedAdrestXboxModule::handle_data(
        im::remix::Environment* env,
        im::remix::QueryContext* q_ctx) {
    MriLatencyTracer mri_tracer(&FEEDADREST_XBOX);

    CDEBUG_LOG("ADREST_XBOX HANDLE_DATA ENTER!");
    CHECK_FATAL_RETURN_REMIX(env != NULL);
    if (q_ctx == NULL) {
        CWARNING_LOG("AdrestXbox q_ctx is NULL");
        return im::remix::REMIX_ERROR;
    }
    FeedAdrestXboxQueryCtx* curr_ctx = get_self_context(q_ctx);
    if (curr_ctx == NULL) {
        CWARNING_LOG("AdrestXbox curr_ctx is NULL");
        return im::remix::REMIX_ERROR;
    }
    
    // 为了使得adrest_xbox_module模块中请求xbox的函数能够全部并行，
    // 因此将所有请求xbox的类前置声明，并作为参数分别传人各自的函数中
    // 保证了无diff
    XboxParallelRequestManager xbox_parallel_request_manager;
    ProgramNewParllelRequest program_new_xbox_request;

    ThreadData& td = TD(q_ctx);
    //program_move_xbox这个开关废弃, 用program_src_move_xbox
    //TODO推全新xbox后，删除is_program_req_new_xbox这个字段还有开关
    if (g_switches_on(enable_prog_lightweight_framework) && td.is_prog_lightweight_framework) {
        CDEBUG_LOG("prog_lightweight_framework, no need program_new_xbox");
    } else { 
        if (FLAGS_program_idea && g_switches_on(program_idea) &&
                TD(q_ctx).is_program_idea_srcid && TD(q_ctx).is_program_req_new_xbox == 1)  {
            //程序化创意所用的xbox，用于获取元素和组合的eshow、click、stage、cvr等后验数据
            //这个模块和adrest并行，adrest先发请求，才执行这个请求和解析xbox，会把结果存起来
            //在adrest的解析物料阶段可以用这个xbox的返回数据
            BEGIN_FUNC_TIME_TRACKER(q_ctx, "program_new_xbox");
            program_new_xbox(q_ctx, xbox_parallel_request_manager, program_new_xbox_request);
            END_FUNC_TIME_TRACKER(q_ctx, "program_new_xbox");
        }
    }

    BEGIN_FUNC_TIME_TRACKER(q_ctx, "adrest_xbox_request");
    xbox_parallel_request_manager.wait_all_done();
    END_FUNC_TIME_TRACKER(q_ctx, "adrest_xbox_request");

    return im::remix::REMIX_GO_ON;
}

bool FeedAdrestXboxModule::should_ignore(im::remix::Environment* env, im::remix::QueryContext* q_ctx) {
    CHECK_WARNING_RETURN(env);
    CHECK_WARNING_RETURN(q_ctx);
    UNUSED(env);
    if (!(FLAGS_adrest_xbox && g_switches_on(adrest_xbox))) {
        CDEBUG_LOG("xbox_adrest is off, not run adrest xbox");
        return true;
    }

    CDEBUG_LOG("adrest xbox is on");
    return false;
}

int FeedAdrestXboxModule::program_new_xbox(im::remix::QueryContext* q_ctx, 
        XboxParallelRequestManager& xbox_parallel_request_manager, ProgramNewParllelRequest& program_new_xbox_request) {
    CHECK_STAT(q_ctx != NULL, -1, "q_ctx is NULL!");
    ThreadData& td = TD(q_ctx);
    program_new_xbox_request.set_data(q_ctx);
    CDEBUG_LOG("program_new_xbox_request table_name:%s",
            TD(q_ctx).program_xbox_name.c_str());
    if (xbox_parallel_request_manager.register_request(
            TD(q_ctx).program_xbox_name.c_str(),
            &program_new_xbox_request) < 0) {
        return -1;
    }
    return 0;
}

int ProgramNewParllelRequest::set_data(im::remix::QueryContext* q_ctx) {
    CHECK_FATAL_RETURN(q_ctx != NULL);
    _q_ctx = q_ctx;
    return 0;
}

int ProgramNewParllelRequest::fill_request(xbox::XboxHandle* handler) {
    CHECK_FATAL_RETURN(handler != NULL);
    ThreadData& td = TD(_q_ctx);
    //xbox主版本为1
    adv_list_t& advlist = TD(_q_ctx).original_advlist;
    uint32_t xbox_version = 1;
    if (PD()->program_conf->has_program_params()) {
        xbox_version = PD()->program_conf->program_params().program_xbox_version();
    }
    uint32_t req_xbox_quota_limit = 0xFFFF;
    if (PD()->program_conf->has_program_params()) {
        req_xbox_quota_limit = PD()->program_conf->program_params().req_xbox_quota_limit();
    }
    req_xbox_quota_limit = td.req_xbox_quota_limit;

    for (adv_list_t::iterator it = advlist.begin(); it != advlist.end(); ++it) {
        advt_data_t& adv = *(*it);
        //新框架下对程序化创意is_program_idea为0，就不在这里请求xbox了
        if (!adv.is_program_idea) {
            CDEBUG_LOG("idea[%lu] skip request program creative xbox", adv.idea_id);
            continue;
        }

        if (_key_size >= req_xbox_quota_limit) {
            CDEBUG_LOG("prog req_xbox_quota_limit=[%u], no more", req_xbox_quota_limit);
            break;
        }

        if (handler->add_key("%lu_%u", adv.idea_id, xbox_version) < 0) {
            CWARNING_LOG("idea[%lu] add key for ProgramNewParllelRequest fail", adv.idea_id);
            continue;
        }
        adv.is_program_idea_req_xbox = true;
        _key_size++;
    }

    if (g_switches_on(program_funnel_update)) {
        ubmonitor::monitor_record_general_value(_q_ctx, _key_size * 1.0, "req_new_xbox", "program_idea");
    }

    if (_key_size < 1) {
        if (g_switches_on(fix_wf)) {
            return 0;
        }
        return -1;
    }
    return handler->key_count();
}

int ProgramNewParllelRequest::parse_response(xbox::XboxHandle* handler) {
    CHECK_FATAL_RETURN(handler != NULL);
    xbox::RawResultSet result;
    CHECK_STAT((handler->get_result(&result) >= 0), -1, "get result failed in ProgramNewParllelRequest xbox");
    ThreadData& td = TD(_q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    adv_list_t& advlist = TD(_q_ctx).original_advlist;
    int key_idx = 0;
    for (adv_list_t::iterator it = advlist.begin(); it != advlist.end(); ++it) {
        advt_data_t& adv = *(*it);
        if (!adv.is_program_idea || !adv.is_program_idea_req_xbox) {
            CDEBUG_LOG("idea[%lu] skip parse ProgramNewParllelRequest xbox result", adv.idea_id);
            continue;
        }
        pc_ee_mt::PcEeMtNew program_res;
        xbox::xbox_result_status_t status = pc_ee_mt::PcEeMtNew::extract(result, key_idx, &program_res);
        key_idx++;
        if (status != xbox::XBOX_RESULT_OK) {
            CDEBUG_LOG("ideaid[%lu] num[%d] extract a xbox ProgramNewParllelRequest result failed!",
                    adv.idea_id, key_idx-1);
            continue;
        }
        adv.is_program_idea_req_xbox_succ = true;
        
        //这里解析的program_res里，有四个repeated结构
        //prog_title_info解析到program_title_xbox_result里,key=title_sign,64位int
        //prog_video_info解析到program_video_xbox_result里,key=video_sign,64位int
        //prog_pic_info解析到program_pic_xbox_result里,key=csid,字符串
        //prog_comb_info解析到program_combine_xbox_result里,key=ele_sign，由title_sign和csid或者video_sign拼出来的字符串

        //解析prog_title_info
        for (int i = 0; i < program_res.prog_title_info_size(); ++i) {
            program_idea_title_t program_idea_title;
            if (program_res.prog_title_info(i).has_title_sign()) {
                program_idea_title.title_sign = program_res.prog_title_info(i).title_sign();
            }
            if (program_res.prog_title_info(i).has_eshow()) {
                program_idea_title.eshow = program_res.prog_title_info(i).eshow();
            }
            if (program_res.prog_title_info(i).has_click()) {
                program_idea_title.click = program_res.prog_title_info(i).click();
            }
            if (program_res.prog_title_info(i).has_cvr()) {
                program_idea_title.cvr = program_res.prog_title_info(i).cvr();
            }
            if (program_res.prog_title_info(i).has_stage()) {
                program_idea_title.stage = program_res.prog_title_info(i).stage();
            }
            adv.program_title_xbox_result[program_idea_title.title_sign] = program_idea_title;
        }
        //解析prog_video_info
        for (int i = 0; i < program_res.prog_video_info_size(); ++i) {
            program_idea_picture_t program_idea_video;//video和pic共用program_idea_picture_t这个结构
            if (program_res.prog_video_info(i).has_csid()) {
                program_idea_video.csid = program_res.prog_video_info(i).csid();
            }
            if (program_res.prog_video_info(i).has_eshow()) {
                program_idea_video.eshow = program_res.prog_video_info(i).eshow();
            }
            if (program_res.prog_video_info(i).has_click()) {
                program_idea_video.click = program_res.prog_video_info(i).click();
            }
            if (program_res.prog_video_info(i).has_cvr()) {
                program_idea_video.cvr = program_res.prog_video_info(i).cvr();
            }
            if (program_res.prog_video_info(i).has_stage()) {
                program_idea_video.stage = program_res.prog_video_info(i).stage();
            }
            if (program_res.prog_video_info(i).has_mt_id()) {
                program_idea_video.mt_id = program_res.prog_video_info(i).mt_id();
            }
            if (program_res.prog_video_info(i).has_pic_set()) {
                program_idea_video.is_picture_set = program_res.prog_video_info(i).pic_set();
            }
            if (program_res.prog_video_info(i).has_video_sign()) {
                adv.program_video_xbox_result[program_res.prog_video_info(i).video_sign()] = program_idea_video;
            } else {
                CWARNING_LOG("ProgramNewParllelRequest no video_sign, ideaid=[%lu]", adv.idea_id);
            }
        }
        //解析prog_pic_info
        for (int i = 0; i < program_res.prog_pic_info_size(); ++i) {
            program_idea_picture_t program_idea_picture;//video和pic共用program_idea_picture_t这个结构
            if (program_res.prog_pic_info(i).has_csid()) {
                program_idea_picture.csid = program_res.prog_pic_info(i).csid();
            }
            if (program_res.prog_pic_info(i).has_eshow()) {
                program_idea_picture.eshow = program_res.prog_pic_info(i).eshow();
            }
            if (program_res.prog_pic_info(i).has_click()) {
                program_idea_picture.click = program_res.prog_pic_info(i).click();
            }
            if (program_res.prog_pic_info(i).has_cvr()) {
                program_idea_picture.cvr = program_res.prog_pic_info(i).cvr();
            }
            if (program_res.prog_pic_info(i).has_stage()) {
                program_idea_picture.stage = program_res.prog_pic_info(i).stage();
            }
            if (program_res.prog_pic_info(i).has_mt_id()) {
                program_idea_picture.mt_id = program_res.prog_pic_info(i).mt_id();
            }
            if (program_res.prog_pic_info(i).has_pic_set()) {
                program_idea_picture.is_picture_set = program_res.prog_pic_info(i).pic_set();
            }
            adv.program_pic_xbox_result[program_idea_picture.csid] = program_idea_picture;
        }
        //解析prog_comb_info
        for (int i = 0; i < program_res.prog_comb_info_size(); ++i) {
            program_idea_combine_t program_idea_combine;//video和pic共用program_idea_picture_t这个结构
            if (program_res.prog_comb_info(i).has_ele_sign()) {
                program_idea_combine.ele_sign = program_res.prog_comb_info(i).ele_sign();
            }
            if (program_res.prog_comb_info(i).has_csid()) {
                program_idea_combine.csid = program_res.prog_comb_info(i).csid();
            }
            if (program_res.prog_comb_info(i).has_title_sign()) {
                program_idea_combine.title_sign = program_res.prog_comb_info(i).title_sign();
            }
            if (program_res.prog_comb_info(i).has_eshow()) {
                program_idea_combine.eshow = program_res.prog_comb_info(i).eshow();
            }
            if (program_res.prog_comb_info(i).has_click()) {
                program_idea_combine.click = program_res.prog_comb_info(i).click();
            }
            if (program_res.prog_comb_info(i).has_cvr()) {
                program_idea_combine.cvr = program_res.prog_comb_info(i).cvr();
            }
            if (program_res.prog_comb_info(i).has_stage()) {
                program_idea_combine.stage = program_res.prog_comb_info(i).stage();
            }
            if (program_res.prog_comb_info(i).has_mt_id()) {
                program_idea_combine.mt_id = program_res.prog_comb_info(i).mt_id();
            }
            if (program_res.prog_comb_info(i).has_pic_set()) {
                program_idea_combine.is_picture_set = program_res.prog_comb_info(i).pic_set();
            }
            adv.program_combine_xbox_result[program_idea_combine.ele_sign] = program_idea_combine;
        }
        CDEBUG_LOG("ideaid[%lu] xbox ProgramNewParllelRequest response done", adv.idea_id);
    }
    
    if (g_switches_on(program_funnel_update)) {
        ubmonitor::monitor_record_general_value(_q_ctx, key_idx * 1.0, "new_xbox_response", "program_idea");
    }

    return 0;
}

}// namespace feedas
}// namespace feed

/* vim: set ts=4 sw=4 sts=4 tw=100 */
