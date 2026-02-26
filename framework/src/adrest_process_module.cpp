#include "adrest_process_module.h"
#include "req_process_module.h"
#include "feedas_thread_data.h"
#include "data_manager_module.h"
#include "feedas_ubmonitor.h"
#include "feedas_gflags.h"
#include "feedas_defines.h"
#include "feedas_process_data.h"
#include "feedas_debugpf_api.h"
#include "feedas_fengsui.h"
#include <algorithm>
#include <cmath>
#include <time.h>
#include <sys/time.h>
#include <xbuiltin/DictV2.h>
#include "program_xbox.pb.h"
#include "feedas_utils.h"
#include "feedas_dict.h"
#include "data_prepare.h"
#include "style_process.h"
#include "advector_cos.pb.h"
#include "feed_titleq_param.pb.h"
#include "feed_content_idea_dict.pb.h"
#include "usercenter_process_module.h"
#include "feedas_adv_data.h"
#include "bsl/var/GbkJsonDeserializer.h"

#define MOD_NAME "AdrestProcessModule"
namespace feed {
namespace feedas {
MODULE_REGISTER(AdrestProcessModule);

using im::remix::remix_ret_t;
using im::remix::REMIX_GO_ON;
using im::remix::REMIX_ERROR;
using im::remix::Environment;
using im::remix::QueryContext;

char PROG_IMAGEQ_CALIB_DICT[] = "prog_imageq_calib_dict";

static double EPSILON = 0.05;
const int MAX_ITER_NUM = 10000;
static const char* STRATEGY_NAME = "thompson";
const int PIC_NUM = 3; 
const int PR_TITLE_NUM = 12; 
const int PR_PIC_VIDEO_NUM = 12; 
const int PR_SMALL_THREE_PIC__NUM = 120; 

void AdrestProcessQueryCtx::record_notice_log(im::remix::QueryContext* q_ctx) {
    ThreadData& td = TD(q_ctx);
    bsl::string& notice_log = td.notice_log_buffer;
    notice_log.appendf("adrest_ip=%s ", _adrest_ip.c_str());
    notice_log.appendf("adrest_valid=%d ", _is_adrest_valid);
    notice_log.appendf("pg_freq=(%s) ", td.pg_freq.c_str());

    return;
}

// 添加监控项
void AdrestProcessQueryCtx::record_monitor_items(im::remix::QueryContext* q_ctx) {
    ThreadData& td = TD(q_ctx);
    //module 整体处理耗时，等同于notice中tm耗时
    FEEDAS_ADD_MONITOR(ubmonitor::ADREST_PROCESS_TIME, _mod_query_time.usec_elapsed());
    //module 网络等待耗时，等同于notice中it耗时
    FEEDAS_ADD_MONITOR(ubmonitor::ADREST_IT_TIME, _wait_response_time.usec_elapsed());
    return;
}

remix_ret_t AdrestProcessModule::register_conf() {
    return REMIX_GO_ON;
}

remix_ret_t AdrestProcessModule::register_dict() {
    return REMIX_GO_ON;
}

remix_ret_t AdrestProcessModule::init_monitor_item() {
    CHECK_FUNC(ubmonitor::adrest_process_register_monitor(),
            im::remix::REMIX_ERROR,
            "failed to register monitor for adrest_process");
    return REMIX_GO_ON;
}

remix_ret_t AdrestProcessModule::prepare_request(Environment* env, QueryContext* q_ctx) {
    // fill up adrest request
    MriLatencyTracer mri_tracer(&ADREST_REQ);

    AdrestProcessQueryCtx* curr_ctx = dynamic_cast<AdrestProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, AdrestProcessModule));
    CHECK_WARNING_RETURN_REMIX(curr_ctx != NULL);

    feed::FeedAdrestReq* adrest_request = nullptr;
    if (FLAGS_besas_enable_main_sf) {
        if (curr_ctx->_feedadrest_request == nullptr) {
            adrest_request = new (std::nothrow) feed::FeedAdrestReq();
            curr_ctx->_feedadrest_request = adrest_request;
        } else {
            adrest_request = curr_ctx->_feedadrest_request;
        }
    } else {
        adrest_request = dynamic_cast<feed::FeedAdrestReq*>(q_ctx->alloc_message(_request_message_name));
    }

    if (adrest_request == NULL) {
        CWARNING_LOG("adrest_request is null, alloc message or dynamic cast failed");
        return REMIX_ERROR;
    }
    
    make_adrest_request(q_ctx, adrest_request);

    // gst add request
    im::rpc::GSTRpcController* cntl = nullptr;
    if (FLAGS_besas_enable_main_sf) {
        cntl = new (std::nothrow) im::rpc::GSTRpcController();
        curr_ctx->_feedadrest_cntl = cntl;
    } else {
        cntl = q_ctx->alloc_rpc_controller();
    }
    if (cntl == NULL) {
        CWARNING_LOG("cntl is null, alloc rpc controller failed");
        return REMIX_ERROR;
    }
    cntl->set_partition(0);
    cntl->set_qid(TD(q_ctx).aspreq_data.qid_64);

    // set ovlexp
    set_adrest_ovlexp(cntl, q_ctx);

    feed::FeedAdrestRes* adrest_response = nullptr;
    if (FLAGS_besas_enable_main_sf) {
        if (curr_ctx->_feedadrest_response == nullptr) {
            adrest_response = new (std::nothrow) feed::FeedAdrestRes();
            curr_ctx->_feedadrest_response = adrest_response;
        } else {
            adrest_response = curr_ctx->_feedadrest_response;
        }
        CHECK_WARNING_RETURN_REMIX(adrest_response != NULL);
        curr_ctx->add_request(cntl, adrest_request, adrest_response);
    } else {
        add_request(q_ctx, cntl, adrest_request);
    }
    
    return REMIX_GO_ON;
}

bool AdrestProcessModule::is_hit_mt_list(std::vector<uint32_t>& valid_mt_list, uint32_t mt_id) {
    std::vector<uint32_t>::iterator iter = valid_mt_list.begin();
    for (; iter != valid_mt_list.end(); ++iter) {
        if (mt_id == *iter) {
            CDEBUG_LOG("mtid[%u] hit valid_mt_list [%u]", mt_id, *iter);
            return true;
        }
    }
    CDEBUG_LOG("mtid[%u] not hit valid_mt_list", mt_id);
    return false;
}


int AdrestProcessModule::image_enhancement_blacklist(advt_data_t* adv) {
    if (adv == NULL) {
        return 1;
    }
    return 0;
}

char IMAGE_ENHANCEMENT_DICT[] = "image_enhancement_dict";
int AdrestProcessModule::image_enhancement_process(im::remix::QueryContext* q_ctx) {
    CHECK_STAT(q_ctx != NULL, -1, "QueryContext ctx is NULL");
    ThreadData& td = TD(q_ctx);
    // 判断srcid
    bool is_image_enhancement_src = false;
    if (PD()->global_params_conf->has_image_enhancement_srcids()) {
        std::string image_enhancement_srcids =
            PD()->global_params_conf->image_enhancement_srcids();
        aspreq_data_t& aspreq_data = td.aspreq_data;
        for (uint32_t i = 0; i < aspreq_data.src_num; ++i) {
            int src_id = aspreq_data.src_id[i];
            if (is_src_in_config(image_enhancement_srcids, src_id)) {
                CDEBUG_LOG("src_id[%d] match image_enhancement_srcids[%s]", src_id, 
                        PD()->global_params_conf->image_enhancement_srcids().c_str());
                is_image_enhancement_src = true;
                break;
            }
        }
    }
    if (!is_image_enhancement_src) {
        CDEBUG_LOG("no need for image enhancement");
        return 0;
    }
    // 读取物料
    adv_list_t& advlist = td.original_advlist;
    for (adv_list_t::iterator it = advlist.begin(); it != advlist.end(); ++it) {
        advt_data_t* adv = *it;
        if (adv == NULL) {
            continue;
        }
        if (adv->is_program_idea || adv->dynamic_ad > 0) {
            continue;
        }
        try {
            uint64_t idea_id = adv->idea_id;
            if (image_enhancement_blacklist(adv) > 0) {
                CDEBUG_LOG("adv[%lu] image enhancement match blacklist", idea_id);
                continue;
            }
            std::string csid_key = "";
            std::vector<std::string>::iterator csid_iter = adv->pic_csid.begin();
            for (; csid_iter != adv->pic_csid.end(); ++csid_iter) {
                if (*csid_iter != "-" && *csid_iter != "") {
                    csid_key += (*csid_iter);
                    if (csid_iter + 1 != adv->pic_csid.end()) {
                        csid_key += "#";
                    }
                }
            }
            if (csid_key == "") {
                CDEBUG_LOG("adv[%lu] csid is empty", idea_id);
                continue;
            }
            const feed::feedas::new_dict::z::ImageEnhancementDict::V* image_enhancement_res_ptr = NULL;
            if ((image_enhancement_res_ptr = ImageEnhancementDict::seek(idea_id, csid_key.c_str())) == NULL) {
                CDEBUG_LOG("adv[%lu] not hit ImageEnhancementDict", adv->idea_id);
                continue;
            }
            int materials_size = image_enhancement_res_ptr->materials_size();
            if (materials_size != adv->pic_csid.size()) {
                CWARNING_LOG("adv[%lu] materials size not match", idea_id);
                continue;
            }
            std::vector<std::string> csid_array;
            std::vector<uint64_t> new_pic_csid64;
            adv->selfimg_edit_imgurls.clear();
            bool miss_field_flag = false;
            for (size_t i = 0; i < materials_size; ++i) {
                auto material = image_enhancement_res_ptr->materials(i);
                const std::string recimg_url = material.url().c_str();
                const std::string recimg_csid = material.csid().c_str();
                uint64_t csid = csid_to_uint64(recimg_csid);
                adv->selfimg_edit_imgurls.push_back(recimg_url);
                csid_array.push_back(recimg_csid);
                new_pic_csid64.push_back(csid);
            }
            if (miss_field_flag) {
                continue;
            }
            CDEBUG_LOG("adv[%lu] oricsid[%s] change to procsid[%s] procsid64[%lu]", 
                    adv->idea_id, adv->pic_csid[0].c_str(), csid_array[0].c_str(), new_pic_csid64[0]);
            adv->pic_csid = csid_array;
            adv->pic_csid64 = new_pic_csid64;
            adv->andersen_selfimg_edit_mode = 1;
        } catch (const bsl::Exception &cre) {
            CWARNING_LOG("bsl except msg:%s", cre.what());
            CWARNING_LOG("bsl except stack:%s", cre.stack());
            continue;
        } catch (const std::exception &cre) {
            CWARNING_LOG("std except msg:%s", cre.what());
            continue;
        } catch (...) {
            CWARNING_LOG("other except");
            continue;
        }
    }
    return 0;
}

remix_ret_t AdrestProcessModule::handle_response(Environment* env, QueryContext* q_ctx) {
    MriLatencyTracer mri_tracer(&ADREST_PARSE);

    ::google::protobuf::RpcController* rpc_cntl = NULL;
    feed::FeedAdrestRes* adrest_response = dynamic_cast<feed::FeedAdrestRes*>(
            get_response(q_ctx, 0, &rpc_cntl));
    im::rpc::GSTRpcController* cntl = dynamic_cast<im::rpc::GSTRpcController*>(rpc_cntl);
    if (adrest_response == NULL || cntl == NULL) {
        CWARNING_LOG("adrest_response or cntl is null");
        return REMIX_ERROR;
    }
    // 记录bs_ip
    get_self_context(q_ctx)->_adrest_ip =
        STR_DEFAULT(cntl->get_downstream_peer_ip(), "");

    if (cntl->Failed()) {
        CWARNING_LOG("cntl failed, msg[%s]", cntl->ErrorText().c_str());
        return REMIX_ERROR;
    }
    
    get_self_context(q_ctx)->_is_adrest_valid = true;

    get_src_mt_set(q_ctx);
     
    CDEBUG_LOG("adrest_response[%s]", adrest_response->DebugString().c_str());

    parse_adrest_response(q_ctx, adrest_response);

    // 程序化创意重要最新逻辑都在这里
    // 程序化创意新框架，这个函数还会走进去process_program_idea,但是遍历adv队列的时候，会选择性的执行策略
    // 执行完这个函数，adrest里程序化就没有用的函数了，直接走到strategy阶段
    if (FLAGS_program_idea && g_switches_on(program_idea) && TD(q_ctx).is_program_idea_srcid) {
        BEGIN_FUNC_TIME_TRACKER(q_ctx, "program_idea_select_total_time");
        if (g_switches_on(enable_prog_lightweight_framework) && TD(q_ctx).is_prog_lightweight_framework) {
            process_program_idea_light(q_ctx);
            CDEBUG_LOG("process prog_lightweight_framework");
        } else {
            process_program_idea(q_ctx);
        }
        END_FUNC_TIME_TRACKER(q_ctx, "program_idea_select_total_time");
    }

    // 图像增强
    if (g_switches_on(image_enhancement)) {
        image_enhancement_process(q_ctx);
    }
    
    return REMIX_GO_ON;
}

int AdrestProcessModule::get_program_title_id_by_frame_replace_type_in_title(
        im::remix::QueryContext* q_ctx,
        adrest_program_info_t& title,
        uint64_t& program_title_id) {
    CHECK_STAT(q_ctx != NULL, -1, "invalid q_ctx");

    ThreadData& td = TD(q_ctx);
    uint32_t prog_poster_replace_type = td.program_poster_replace_type;
    switch (prog_poster_replace_type) {
        case VERTICAL_VIDEO_VERTICAL_TO_HORIZON:
            program_title_id = title.element_id;
            break;
        case VERTICAL_VIDEO_VERTICAL_TO_SQUARE:
            program_title_id = VERTICAL_VIDEO_FRAME_TO_SQUARE_PROG_TITLE_ID;
            break;
        default:
            program_title_id = 0;
            break;
    }
    CDEBUG_LOG("cur prog_poster_replace_type[%u] and prog_poster_replace_program_title_id[%lu] in adrest",
            prog_poster_replace_type, program_title_id);

    return 0;
}

char PROGRAM_IDEA_VIDEO_MT_POSTER_EXT_DICT[] = "program_idea_video_mt_poster_ext_dict";
extern char V2H_AUTO_PIC_BLACKLIST[];
bool AdrestProcessModule::is_not_find_horizon_frame(im::remix::QueryContext* q_ctx, advt_data_t* adv, 
        adrest_program_info_t& title, adrest_program_info_t& pic, std::set<std::string>& cur_idea_portrate_frames_set) { 
    CHECK_STAT(adv != NULL, false, "invalid adv");
    CHECK_STAT(q_ctx != NULL, false, "invalid q_ctx");

    bool not_find_horizon_frame = true;
    uint64_t program_title_id = 0;
    if (g_switches_on(program_verti_video_transfer_type)) {
        get_program_title_id_by_frame_replace_type_in_title(q_ctx, title, program_title_id);
    } else {
        program_title_id = title.element_id;    
    }
    uint32_t frame_csid_size = pic.frame_csid.size();
    CDEBUG_LOG("idea[%lu] program_title_id[%lu], cur video frame_csid_size[%u]", adv->idea_id, program_title_id, frame_csid_size);
    
    std::vector<std::string>::iterator csid_it = pic.frame_csid.begin();
    for (; csid_it != pic.frame_csid.end(); ) {
        uint64_t csid = csid_to_uint64(*csid_it);
        // v2h_auto_pic blacklist
        bool use_auto_pic = true;
        if (g_switches_on(enable_v2h_auto_pic_blacklist)) {
            if (V2hAutoPicBlacklist::seek(adv->idea_id, program_title_id, csid) != NULL) {
                CDEBUG_LOG("adv[%lu] hit v2h auto pic blacklist", adv->idea_id);
                use_auto_pic = false;
            }
        }
        if (g_switches_on(enable_auto_v2h_pic_prog) && use_auto_pic) {
            // Baseline of program idea v2h auto pic, skip frame check
            not_find_horizon_frame = false;
            CDEBUG_LOG("adv[%lu], program_title_id[%lu], csid[%lu] use auto pic for video_id[%lu]",
                    adv->idea_id, program_title_id, csid, pic.element_id);
            cur_idea_portrate_frames_set.insert(*csid_it);
            csid_it++;
            continue;
        }
        if (NewProgramIdeaVideoMtPosterExtDict::seek(
                adv->idea_id, program_title_id, csid) != NULL) {
            not_find_horizon_frame = false;
            CDEBUG_LOG("adv[%lu], program_title_id[%lu], csid[%lu] find horizon frame for video_id[%lu]",
                    adv->idea_id, program_title_id, csid, pic.element_id);
            cur_idea_portrate_frames_set.insert(*csid_it);
        } 
        csid_it++;
    }
 
    return not_find_horizon_frame;
}

int AdrestProcessModule::filter_frames_and_videos(advt_data_t* adv, std::set<std::string>& cur_idea_portrate_frames_set) {
    CHECK_STAT(adv != NULL, -1, "invalid adv");

    for (int i = 0; i < adv->universe_portrate_video_vec.size(); ++i) {
        if (adv->program_video_map.find(adv->universe_portrate_video_vec[i]) != adv->program_video_map.end()) {
            adrest_program_info_t& pinfo = adv->program_video_map[adv->universe_portrate_video_vec[i]];
            if (pinfo.frame_sign.size() != pinfo.frame_csid.size() || pinfo.frame_sign.size() != pinfo.frame_url.size()) {
                adv->program_video_map.erase(adv->universe_portrate_video_vec[i]);
                CDEBUG_LOG("cur video frame size dont match and delete this video");
                continue;
            }

            std::vector<std::string>::iterator sign_it = pinfo.frame_sign.begin();
            std::vector<std::string>::iterator csid_it = pinfo.frame_csid.begin();
            std::vector<std::string>::iterator url_it = pinfo.frame_url.begin();
            for (; sign_it != pinfo.frame_sign.end() && csid_it != pinfo.frame_csid.end() && url_it != pinfo.frame_url.end(); ) {
                if (cur_idea_portrate_frames_set.find(*csid_it) != cur_idea_portrate_frames_set.end()) {
                    sign_it++;
                    csid_it++;
                    url_it++;
                    continue;
                } else {
                    sign_it = pinfo.frame_sign.erase(sign_it);
                    csid_it = pinfo.frame_csid.erase(csid_it);
                    url_it = pinfo.frame_url.erase(url_it);
                    CDEBUG_LOG("cur frame cant find horizon frame in all titles and delete this frame");
                }
            }

            if (pinfo.frame_sign.empty()) {
                adv->program_video_map.erase(adv->universe_portrate_video_vec[i]);
                CDEBUG_LOG("cur vertical video deleted for all frames deleted");
            }
        }
    }

    return 0;
}

void AdrestProcessModule::get_two_comb_vec_by_xbox(
        im::remix::QueryContext* q_ctx,
        advt_data_t* adv) {
    if (q_ctx == NULL || adv == NULL) {
        return ;
    }
    ThreadData& td = TD(q_ctx);
    uint32_t src_id = td.aspreq_data.src_id[0];
    uint32_t total_title_size = adv->prog_total_title_vec.size();
    uint32_t total_pic_size = adv->prog_total_pic_vec.size();
    std::set<std::string> cur_idea_portrate_frames_set;
    std::string prog_verti_video_frame_trans_srcids = "";
    if (PD()->global_params_conf->has_prog_verti_video_frame_trans_srcids()) {
        prog_verti_video_frame_trans_srcids = PD()->global_params_conf->prog_verti_video_frame_trans_srcids(); 
    }
    CDEBUG_LOG("total title num[%u], total pic num[%u]", total_title_size, total_pic_size);
    CDEBUG_LOG("total aval comb size is[%u]", total_title_size * total_pic_size);

    for (int i = 0; i < total_title_size; ++i) {
        for (int j = 0; j < total_pic_size; ++j) {
            adrest_program_info_t& title = adv->prog_total_title_vec[i];
            adrest_program_info_t& pic = adv->prog_total_pic_vec[j];
            CDEBUG_LOG("title element_id[%lu] and pic element_id[%lu]", title.element_id, pic.element_id);
            //对于1092且当前pic是竖版视频，若该竖版视频所有封面帧都找不到对应的横版封面帧，则舍弃该comb
            //同时标记下找到过横版封面帧的封面帧
            if (g_switches_on(enable_prog_video_poster_ext)
                    && is_src_in_config(prog_verti_video_frame_trans_srcids, src_id)
                    && is_prog_vertical_video_materiel(pic.etype) 
                    && is_not_find_horizon_frame(q_ctx, adv, title, pic, cur_idea_portrate_frames_set)) {
                CDEBUG_LOG("no horizon frame for video_id[%lu] and skip this comb", pic.element_id);
                continue;
            }
            prog_material_comb_t comb;
            makeup_one_comb(title, pic, comb);
            bsl::string key = get_comb_key(comb);
            if (adv->program_combine_xbox_result.find(key.c_str()) != adv->program_combine_xbox_result.end()) {
                comb.stage = adv->program_combine_xbox_result[key.c_str()].stage;
                CDEBUG_LOG("xbox get succeed, comb_sign[%s] stage[%u]", key.c_str(), comb.stage);
            }
            //根据当前adv的组合黑名单进行过滤
            if (g_switches_on(blk_comb_filter)) {
                if (adv->program_blk_comb_set.find(key.c_str()) != adv->program_blk_comb_set.end()) {
                        comb.stage = EXIT_STAGE;
                        CDEBUG_LOG("cur comb[%s] exit for hitting blklist", key.c_str());
                        ubmonitor::monitor_record_general_value(q_ctx, 1.0, "blk_comb_filter_num", "program_idea");
                } else {
                    CDEBUG_LOG("cur comb[%s] not hit blklist", key.c_str());
                    ubmonitor::monitor_record_general_value(q_ctx, 0.0, "blk_comb_filter_num", "program_idea");
                }
            }
            if (g_switches_on(prog_architecture_master_comb_set_stage2)
               && comb.stage != EXIT_STAGE
               && comb.archi_tag > 0) {
                // 建筑大师组合直接进二阶优选（退场组合除外）
                comb.stage = SECOND_STAGE;
                CDEBUG_LOG("adv[%lu] archi_master comb[%s] archi_tag[%u] stage[%d]", 
                        adv->idea_id, key.c_str(), comb.archi_tag, comb.stage);
            }
            CDEBUG_LOG("comb_sign[%s] get stage[%u]", key.c_str(), comb.stage); 
            if (comb.stage == EXIT_STAGE) {
                CDEBUG_LOG("erase comb title[%lu] video[%lu] csid[%s] stage[%d] out of exit stage",
                        comb.title_sign, comb.video_sign, comb.csid.c_str(), comb.stage);
            } else if (comb.stage == SECOND_STAGE) {
                adv->comb_vec_sec_stage.push_back(comb);
            } else {
                adv->comb_vec_fir_stage.push_back(comb);
            }
        }
    }

    //若该adv有竖版视频，则对其竖版视频所有封面帧过滤，去除在所有title下都找不到对应横版封面的封面帧
    //如果该竖版视频所有封面帧都被删掉则该竖版视频也从map中delte
    if (g_switches_on(enable_prog_video_poster_ext) 
            && is_src_in_config(prog_verti_video_frame_trans_srcids, src_id)) {
        filter_frames_and_videos(adv, cur_idea_portrate_frames_set);
    }

    ubmonitor::monitor_record_general_value(q_ctx, adv->comb_vec_fir_stage.size() * 1.0, "comb_vec_fir_stage", "program_idea");
    ubmonitor::monitor_record_general_value(q_ctx, adv->comb_vec_sec_stage.size() * 1.0, "comb_vec_sec_stage", "program_idea");
    ubmonitor::monitor_record_general_value(q_ctx, total_title_size * total_pic_size * 1.0, "total_avaliable_comb_vec", "program_idea");
    CDEBUG_LOG("total title num[%u], total pic num[%u]", total_title_size, total_pic_size);
    CDEBUG_LOG("total aval comb size is[%u]", total_title_size * total_pic_size);
    CDEBUG_LOG("prog_curr_first_comb_batch_vec_size[%u], prog_curr_sec_comb_batch_vec_size[%u]",
            adv->comb_vec_fir_stage.size(), adv->comb_vec_sec_stage.size());
    
    if (g_switches_on(prog_idea_filter_log)) {
        if (adv->comb_vec_fir_stage.size() + adv->comb_vec_sec_stage.size() == 0) {
            adv->prog_comb_empty_idea = true;
            ubmonitor::monitor_record_general_value(q_ctx, 1.0, "comb_empty_idea_num", "program_idea");        
        } else {
            ubmonitor::monitor_record_general_value(q_ctx, 0.0, "comb_empty_idea_num", "program_idea");
        }
    }

} 

int AdrestProcessModule::process_program_idea(im::remix::QueryContext* q_ctx) {
    CHECK_STAT(q_ctx != NULL, -1, "invalid q_ctx");
    ubmonitor::monitor_record_general_value(q_ctx, TD(q_ctx).bs_res_prog_adv_num * 1.0, "bs_res_prog_adv_num", "program_idea");
    adv_list_t& advlist = TD(q_ctx).original_advlist;
    for (adv_list_t::iterator it = advlist.begin(); it != advlist.end();) {    
        advt_data_t* adv = *it;
        if (!adv->is_program_idea) {
            //程序化创意新框架，程序化创意广告用is_prog_adv标记，因此走到这里会被continue掉
            //老框架的程序化创意adv继续执行下面的逻辑：
            //生成全部候选组合、离线q、一二阶段退场、adv走random还是mtq优选、生成请求mtq的候选集合
            //新框架以上逻辑全部迁移到bs或业务端
            ++it;
            continue;
        }
        CDEBUG_LOG("process_program_idea[%lu]", adv->idea_id);
        //程序化创意频控无物料提前过滤
        if (adv->prog_freq_filter_idea) {
            DEBUG_RECORD_DELETED_ADV(adv, "program idea freq control filter"); 
            RECORD_ADV_MONITOR(q_ctx, adv, PROGRAM_FREQ_FLT_NUM, -1);
            it = advlist.delete_adv(it, PROGRAM_FREQ_FLT_NUM);
            continue;
        }
        //程序化创意样式过滤无物料提前过滤
        if (adv->prog_mt_filter_idea) {
            DEBUG_RECORD_DELETED_ADV(adv, "program idea mt fliter");
            RECORD_ADV_MONITOR(q_ctx, adv, PROGRAM_MT_FLT_NUM, -1);
            it = advlist.delete_adv(it, PROGRAM_MT_FLT_NUM);
            continue;
        }

        get_total_title_and_pic_vec(q_ctx, adv);

        get_two_comb_vec_by_xbox(q_ctx, adv);
        
        //程序化创意广告提前过滤
        if (adv->prog_comb_empty_idea) {
            DEBUG_RECORD_DELETED_ADV(adv, "program idea comb emmty filter");
            RECORD_ADV_MONITOR(q_ctx, adv, PROGRAM_COMB_EMPTY_FLT_NUM, -1);
            it = advlist.delete_adv(it, PROGRAM_COMB_EMPTY_FLT_NUM);
            continue;
        }
  
        sort_first_stage_comb(q_ctx, adv);

        if (g_switches_on(prog_batch_comb_reset_stage2_vec)) {
            // 选择'随机'or'优选'
            adv_stage_select(q_ctx, adv);
            // 为mtq添加所需物料
            if (add_material_comb_mtq(q_ctx, adv) == -1) {
                CDEBUG_LOG("adv[%lu] add material to mtq failed!", adv->idea_id);
            }
            
            ubmonitor::monitor_record_general_value(q_ctx, adv->comb_vec_fir_stage.size() * 1.0,
                    "comb_vec_fir_stage_reset", "program_idea");
            ubmonitor::monitor_record_general_value(q_ctx, adv->comb_vec_sec_stage.size() * 1.0,
                    "comb_vec_sec_stage_reset", "program_idea");
        } else {
            // 为mtq添加所需物料
            if (add_material_comb_mtq(q_ctx, adv) == -1) {
                CDEBUG_LOG("adv[%lu] add material to mtq failed!", adv->idea_id);
            }
            // 选择'随机'or'优选'
            adv_stage_select(q_ctx, adv);
        }

        if (adv->prog_go_fir_stage) {
            CDEBUG_LOG("adv[%lu] select first stage adv", adv->idea_id);
        } else {
            adv->prog_stage_comb = SECOND_STAGE;
            CDEBUG_LOG("adv[%lu] select second stage adv", adv->idea_id);
        }
        
        CDEBUG_LOG("process_program_idea_finish[%lu]", adv->idea_id);
        ++it;
    }
    return 0;
}


//轻量级程序化创意框架
int AdrestProcessModule::process_program_idea_light(im::remix::QueryContext* q_ctx) {
    CHECK_STAT(q_ctx != NULL, -1, "invalid q_ctx");
    ubmonitor::monitor_record_general_value(q_ctx, TD(q_ctx).bs_res_prog_adv_num * 1.0, "bs_res_prog_adv_num", "program_idea");
    adv_list_t& advlist = TD(q_ctx).original_advlist;
    int light_framework_comb_vec_empty_idea_num = 0;
    for (adv_list_t::iterator it = advlist.begin(); it != advlist.end();) {
        advt_data_t* adv = *it;
        if (NULL == adv || !adv->is_program_idea) {
            ++it;
            continue;
        }
        CDEBUG_LOG("process_program_idea_light[%lu]", adv->idea_id);
        //获取所有的标题到adv->prog_total_title_set  所有的图片到adv->prog_total_pic_set 所有视频到adv->prog_total_video_set 
        get_total_title_and_pic_set(q_ctx, adv);
        //通过词表获取所有的组合到light_framework_comb_vec
        get_available_light_framework_comb(q_ctx, adv);
        //组合选择
        if (adv->light_framework_comb_vec_size != 0) {
            int select_idx = get_random_index(adv->light_framework_comb_vec_size);
            prog_material_comb_t& comb_info = adv->light_framework_comb_vec[select_idx];
            //将组合信息复制到adv中
            assign_comb_info(adv, comb_info);
            CDEBUG_LOG("adv[%lu] light_framework_comb_vec_size[%d] select_idx[%d]", adv->idea_id, adv->light_framework_comb_vec_size, select_idx);
        } else {
            light_framework_comb_vec_empty_idea_num++;
            CDEBUG_LOG("adv[%lu] light_framework_comb_vec_size[%d] is zero", adv->idea_id, adv->light_framework_comb_vec_size);
            if (adv->get_light_framework_comb_success) {
                CDEBUG_LOG("prog adv[%lu] filter by light framework comb empty", adv->idea_id);
                DEBUG_RECORD_DELETED_ADV(adv, "program idea filter light framework comb empty");
                RECORD_ADV_MONITOR(q_ctx, adv, PROGRAM_LIGHT_FRAMEWORK_EMPTY_FLT_NUM, -1);
                it = advlist.delete_adv(it, PROGRAM_LIGHT_FRAMEWORK_EMPTY_FLT_NUM);
            } else {
                CDEBUG_LOG("prog adv[%lu] filter by light framework seek dict fail", adv->idea_id);
                DEBUG_RECORD_DELETED_ADV(adv, "program idea filter light framework seek dict fail");
                RECORD_ADV_MONITOR(q_ctx, adv, PROGRAM_LIGHT_FRAMEWORK_SEEK_DICT_FLT_NUM, -1);
                it = advlist.delete_adv(it, PROGRAM_LIGHT_FRAMEWORK_SEEK_DICT_FLT_NUM);
            }
            continue;
        }
        adv->program_strategy = PROGRAM_LIGHT_FRAMEWORK;
        ++it;
    }
    ubmonitor::monitor_record_general_value(q_ctx, light_framework_comb_vec_empty_idea_num * 1.0, "light_framework_comb_vec_empty_idea_num", "program_idea");
    return 0;
}
//通过词表获取所有的组合到light_framework_comb_vec
char PROG_LIGHT_FRAMEWORK_COMB_DICT[] = "prog_light_framework_comb_dict";
int AdrestProcessModule::get_available_light_framework_comb(im::remix::QueryContext* q_ctx, advt_data_t* adv_data) {
    CHECK_STAT(q_ctx != NULL && adv_data != NULL, -1, "qctx | adv_data is NULL");
    ThreadData& td = TD(q_ctx);
    uint32_t prog_flow_level = td.prog_flow_level;
    CDEBUG_LOG("get_available_light_framework_comb adv[%lu] prog_flow_level[%u]", adv_data->idea_id, prog_flow_level);
    dict::ProgLightFrameworkCombDict prog_light_framework_comb;
    if (MDict::seek<PROG_LIGHT_FRAMEWORK_COMB_DICT,
                    dict::ProgLightFrameworkCombDict>(adv_data->idea_id, prog_flow_level, &prog_light_framework_comb) == xbuiltin::RESULT_FOUND) {
        CDEBUG_LOG("adv[%lu] light_framework_comb size[%u]", adv_data->idea_id, prog_light_framework_comb.prog_light_framework_comb_info_size());
        for (int comb_idx = 0; comb_idx < prog_light_framework_comb.prog_light_framework_comb_info_size(); comb_idx++) {
            const dict::LightFrameworkCombInfo& comb_info = prog_light_framework_comb.prog_light_framework_comb_info(comb_idx);
            if (is_available_light_framework_comb(q_ctx, adv_data, comb_info)) {
                if (insert_light_framework_comb(q_ctx, adv_data, comb_info)) {
                    CDEBUG_LOG("adv[%lu] insert available_light_framework_comb size[%u]", 
                        adv_data->idea_id, adv_data->light_framework_comb_vec.size());
                }
            }
        }
        adv_data->get_light_framework_comb_success=true;
        ubmonitor::monitor_record_general_value(q_ctx, 1.0, "get_light_framework_comb_success_num", "program_idea");
    } else {
        adv_data->get_light_framework_comb_success=false;
        ubmonitor::monitor_record_general_value(q_ctx, 0.0, "get_light_framework_comb_success_num", "program_idea");
    }
    adv_data->light_framework_comb_vec_size = adv_data->light_framework_comb_vec.size();
    ubmonitor::monitor_record_general_value(q_ctx, adv_data->light_framework_comb_vec_size * 1.0, "light_framework_comb_vec_size", "program_idea");
    CDEBUG_LOG("adv[%lu] get available_light_framework_comb size[%u]", adv_data->idea_id, adv_data->light_framework_comb_vec_size);
    return 0;
}
//判断轻量级框架组合是否存在
bool AdrestProcessModule::is_available_light_framework_comb(im::remix::QueryContext* q_ctx, advt_data_t* adv, const dict::LightFrameworkCombInfo& prog_light_framework_comb_info) {
    if (q_ctx == NULL || adv == NULL) {
        return false;
    }
    uint64_t title_sign = prog_light_framework_comb_info.title_sign();
    const std::string& csid = prog_light_framework_comb_info.csid();
    uint64_t video_sign = prog_light_framework_comb_info.video_sign();
    uint32_t mt_id = prog_light_framework_comb_info.mt_id();
    //判断标题是否存在
    if (adv->prog_total_title_set.find(title_sign) == adv->prog_total_title_set.end()) {
        CDEBUG_LOG("adv[%lu] light_framework_comb title_sign[%lu] is not in prog_total_title_set",
            adv->idea_id, title_sign);
        ubmonitor::monitor_record_general_value(q_ctx, 0.0, "light_framework_title_alive", "program_idea");
        return false;
    } else {
        ubmonitor::monitor_record_general_value(q_ctx, 1.0, "light_framework_title_alive", "program_idea");
    }

    if (is_video_mtid(mt_id)) {
        //视频检查video_sign
        if (adv->prog_total_video_set.find(video_sign) == adv->prog_total_video_set.end()) {
            CDEBUG_LOG("adv[%lu] light_framework_comb video_sign[%lu] is not in prog_total_video_set",
                adv->idea_id, video_sign);
            ubmonitor::monitor_record_general_value(q_ctx, 0.0, "light_framework_video_alive", "program_idea");
            return false;
        } else {
            ubmonitor::monitor_record_general_value(q_ctx, 1.0, "light_framework_video_alive", "program_idea");
        }

    } else {
        //图片检查csid
        if (adv->prog_total_pic_set.find(csid) == adv->prog_total_pic_set.end()) {
            CDEBUG_LOG("adv[%lu] light_framework_comb csid[%s] is not in prog_total_pic_set",
                adv->idea_id, csid.c_str());
            ubmonitor::monitor_record_general_value(q_ctx, 0.0, "light_framework_pic_alive", "program_idea");
            return false;
        } else {
            ubmonitor::monitor_record_general_value(q_ctx, 1.0, "light_framework_pic_alive", "program_idea");
        }
    }
    CDEBUG_LOG("adv[%lu] light_framework_comb mt_id[%u] title_sign[%lu] video_sign[%lu] csid[%s] is available",
            adv->idea_id, mt_id, title_sign, video_sign, csid.c_str());
    return true;
}
//插入程序化创意轻量级组合
bool AdrestProcessModule::insert_light_framework_comb(im::remix::QueryContext* q_ctx, advt_data_t* adv, 
        const dict::LightFrameworkCombInfo& prog_light_framework_comb_info) {
    CHECK_STAT(q_ctx != NULL && adv != NULL, -1, "q_ctx | adv_data is NULL");
    uint64_t title_sign = prog_light_framework_comb_info.title_sign();
    const std::string& csid = prog_light_framework_comb_info.csid();
    uint64_t video_sign = prog_light_framework_comb_info.video_sign();
    uint32_t mt_id = prog_light_framework_comb_info.mt_id();
    prog_material_comb_t comb;
    if (adv->program_title_map.find(title_sign) == adv->program_title_map.end()) {
        CDEBUG_LOG("adv[%lu] light_framework_comb mt_id[%u] title_sign[%lu] not in program_title_map",
           adv->idea_id, mt_id, title_sign); 
        return false;
    }
    adrest_program_info_t& title = adv->program_title_map[title_sign];
    if (is_video_mtid(mt_id)) {
        //视频
        if (adv->program_video_map.find(video_sign) == adv->program_video_map.end()) {
            CDEBUG_LOG("adv[%lu] light_framework_comb mt_id[%u] title_sign[%lu] video_sign[%lu] not in program_video_map",
                adv->idea_id, mt_id, title_sign, video_sign);
            return false;
        }
        adrest_program_info_t& pic = adv->program_video_map[video_sign];
        makeup_one_comb(title, pic, comb);
    } else {
        //图片
        if (adv->program_csid_map.find(csid) == adv->program_csid_map.end()) {
            CDEBUG_LOG("adv[%lu] light_framework_comb mt_id[%u] title_sign[%lu] csid[%s] not in program_csid_map",
                adv->idea_id, mt_id, title_sign, csid.c_str());
            return false;
        }       
        adrest_program_info_t& pic = adv->program_csid_map[csid];
        makeup_one_comb(title, pic, comb);
    }
    //根据当前adv的组合黑名单进行过滤
    if (g_switches_on(blk_comb_filter)) {
        bsl::string key = get_comb_key(comb);
        if ((!adv->program_blk_comb_set.empty()) 
            && adv->program_blk_comb_set.find(key.c_str()) != adv->program_blk_comb_set.end()) {
                CDEBUG_LOG("cur comb[%s] hit blk in lite framework", key.c_str());
                ubmonitor::monitor_record_general_value(q_ctx, 1.0, "blk_comb_filter_num", "program_idea");
                return false;
        } else {
            CDEBUG_LOG("cur comb[%s] not hit blk in lite framework", key.c_str());
            ubmonitor::monitor_record_general_value(q_ctx, 0.0, "blk_comb_filter_num", "program_idea");
        }
    }
    comb.eshow = prog_light_framework_comb_info.eshow();
    comb.click = prog_light_framework_comb_info.clk();
    comb.cvr = prog_light_framework_comb_info.cvr();
    adv->light_framework_comb_vec.push_back(comb);
    CDEBUG_LOG("adv[%lu] light_framework_comb mt_id[%u] title_sign[%lu] video_sign[%lu] csid[%s] make_up light_framework_comb eshow[%lu] clk[%lu] cvr[%.3f]",
        adv->idea_id, mt_id, title_sign, video_sign, csid.c_str(), comb.eshow, comb.click, comb.cvr);
    return true;
}

int AdrestProcessModule::assign_comb_info(
        advt_data_t* adv_data, 
        const prog_material_comb_t& comb_info) {
    CHECK_STAT(adv_data != NULL, -1, "adv_data is NULL");
    if (assign_title_info(adv_data, comb_info.title_sign) == -1) {
        CDEBUG_LOG("adv[%lu] assign title info error!", adv_data->idea_id);
        return -1;
    }
    if (is_video_mtid(comb_info.mt_id)) {
        if (assign_video_info(adv_data, comb_info.video_sign, comb_info.mt_id) == -1) {
            CDEBUG_LOG("adv[%lu] assign video info error!", adv_data->idea_id);
            return -1;
        }
    } else {
        if (assign_pic_info(adv_data, comb_info.csid, comb_info.mt_id) == -1) {
            CDEBUG_LOG("adv[%lu] assign csid info error!", adv_data->idea_id);
            return -1;
        }
    }
    CDEBUG_LOG("adv[%lu] assign material success!", adv_data->idea_id);
    return 0;
}

bool mtq_compare(
        const dynamic_material_info &p1,
        const dynamic_material_info &p2) {
    return p1.q > p2.q;
}

int AdrestProcessModule::get_mtq_key(
        advt_data_t* adv,    
        dynamic_material_info& mat,
        bsl::string& key) {
    if (adv == NULL) {
        return -1;
    }
    
    if ((mat.videosign > 0)) {
        if (!mat.csid.empty()) {
            key.appendf("%s#%lu#%lu", mat.csid.c_str(), mat.videosign, mat.titlesign);
            CDEBUG_LOG("set program adv[%lu] key with videosign %lu titlesign %lu csid %s", \
                adv->idea_id, mat.videosign, mat.titlesign, mat.csid.c_str());
        } else {
            key.appendf("%lu#%lu", mat.videosign, mat.titlesign);
            CDEBUG_LOG("set program adv[%lu] key with videosign %lu titlesign %lu", \
                adv->idea_id, mat.videosign, mat.titlesign);
        }
    } else {
        key.appendf("%s#%lu", mat.csid.c_str(), mat.titlesign);
        CDEBUG_LOG("set program adv[%lu] key with titlesign %lu", adv->idea_id, \
            mat.titlesign);
    }
    
    return 0;

}
        
bool prog_comb_q_compare(const prog_material_comb_t& prog_comb1, const prog_material_comb_t& prog_comb2) 
{
    float comb_q1 = prog_comb1.comb_q;
    float comb_q2= prog_comb2.comb_q;
    if (comb_q1 < 0 || comb_q1 > 1
            || comb_q2 < 0 || comb_q2 > 1) {
        return false;
    }

    return (bool)(comb_q1 > comb_q2);
}

bool prog_comb_q_material_compare(const prog_material_comb_t& prog_comb1, const prog_material_comb_t& prog_comb2) 
{
    float comb_q1 = prog_comb1.comb_q;
    float comb_q2= prog_comb2.comb_q;
    if (comb_q1 < 0 || comb_q1 > 1
            || comb_q2 < 0 || comb_q2 > 1) {
        return false;
    }
    if (fabs(comb_q1 - comb_q2) > 1e-5) {
        return (bool)(comb_q1 > comb_q2);
    }

    // 若q值相等，则先按pic|video排序，再按title_sign排序
    std::string comb1_pic_video = prog_comb1.csid;
    std::string comb2_pic_video = prog_comb2.csid;
    try {
        if (is_video_mtid(prog_comb1.mt_id)) {
            comb1_pic_video = boost::lexical_cast<std::string>(prog_comb1.video_sign);
        }
        if (is_video_mtid(prog_comb2.mt_id)) {
            comb2_pic_video = boost::lexical_cast<std::string>(prog_comb2.video_sign);
        }
    } catch (...) {
        CWARNING_LOG("video_sign to string error,comb1_video_sign[%lu],comb2_video_sign[%lu]",
                prog_comb1.video_sign, prog_comb2.video_sign);
        return false;
    }
    if (comb1_pic_video != comb2_pic_video) {
        return (bool)(comb1_pic_video < comb2_pic_video);
    }
    
    return (bool)(prog_comb1.title_sign < prog_comb2.title_sign);
}

void AdrestProcessModule::sort_comb_vec_by_element_q(
        advt_data_t* adv) {
    if (adv == NULL) {
        return ;
    }
    
    if (g_switches_on(prog_idea_comb_ele_sort_v2)) {
        CDEBUG_LOG("use prog_idea_comb_ele_sort_v2");
        std::sort(adv->comb_vec_fir_stage.begin(), adv->comb_vec_fir_stage.end(), prog_comb_q_material_compare);
    } else {
        std::sort(adv->comb_vec_fir_stage.begin(), adv->comb_vec_fir_stage.end(), prog_comb_q_compare);
    }
}

void AdrestProcessModule::makeup_one_comb(adrest_program_info_t& title, adrest_program_info_t& pic, prog_material_comb_t& ret_comb) {
    //pic inclue video or picture
    ret_comb.title_sign = title.element_sign;
    CDEBUG_LOG("insert title_info: [%lu]", ret_comb.title_sign);
    
    if (is_video_mtid(pic.pic_video_mt_id)) {
        ret_comb.video_sign = pic.element_sign;
        CDEBUG_LOG("insert video_info[%lu]", ret_comb.video_sign);
    } else {
        ret_comb.csid = pic.pic_csid_key; 
        CDEBUG_LOG("insert pic_info[%s]", ret_comb.csid.c_str());
    }
    if (g_switches_on(prog_architecture_master_comb_set_stage2)) {
        // 组合archi_tag赋值
        ret_comb.archi_tag = pic.archi_tag;
        CDEBUG_LOG("insert comb archi_tag[%u]", ret_comb.archi_tag);
    }
    
    ret_comb.mt_id = pic.pic_video_mt_id;
    CDEBUG_LOG("comb mt_id[%u]", ret_comb.mt_id);
}

//获取程序化所有标题、图片、视频set 新增物料类型需要同步
int AdrestProcessModule::get_total_title_and_pic_set(
        im::remix::QueryContext* q_ctx,
        advt_data_t* adv) {
    
    CHECK_STAT(q_ctx != NULL && adv != NULL, -1, "invalid q_ctx");
    //1.join title
    for (int i = 0; i < adv->universe_title_sign_vec.size(); ++i) {
        adv->prog_total_title_set.insert(adv->universe_title_sign_vec[i]);
        CDEBUG_LOG("adv[%lu] insert title_sign[%lu] to prog_total_title_set", adv->idea_id, adv->universe_title_sign_vec[i]); 
    }
    //2.join pic
    //2.1 small pic
    for (int i = 0; i < adv->universe_small_pic_vec.size(); ++i) {
        adv->prog_total_pic_set.insert(adv->universe_small_pic_vec[i]);
        CDEBUG_LOG("adv[%lu] insert csid[%s] to prog_total_pic_set", adv->idea_id, adv->universe_small_pic_vec[i].c_str());
    }
    //2.2 big_pic大图
    for (int i = 0; i < adv->universe_big_pic_vec.size(); ++i) {
        adv->prog_total_pic_set.insert(adv->universe_big_pic_vec[i]);
        CDEBUG_LOG("adv[%lu] insert csid[%s] to prog_total_pic_set", adv->idea_id, adv->universe_big_pic_vec[i].c_str());
    }
    //2.3 set_pic套图，传统三图
    for (int i = 0; i < adv->universe_set_pic_vec.size(); ++i) {
        adv->prog_total_pic_set.insert(adv->universe_set_pic_vec[i]);
        CDEBUG_LOG("adv[%lu] insert csid[%s] to prog_total_pic_set", adv->idea_id, adv->universe_set_pic_vec[i].c_str());
    }

    //2.4 multi_pic小图拼的三图
    for (int i = 0; i < adv->universe_multi_pic_vec.size(); ++i) {
        adv->prog_total_pic_set.insert(adv->universe_multi_pic_vec[i]);
        CDEBUG_LOG("adv[%lu] insert csid[%s] to prog_total_pic_set", adv->idea_id, adv->universe_multi_pic_vec[i].c_str());
    }
    //2.5 landscape_video横屏
    for (int i = 0; i < adv->universe_landscape_video_vec.size(); ++i) {
        adv->prog_total_video_set.insert(adv->universe_landscape_video_vec[i]);
        CDEBUG_LOG("adv[%lu] insert video_sign[%lu] to prog_total_video_set", adv->idea_id, adv->universe_landscape_video_vec[i]);
    }
    //2.6 portrate_video竖屏
    for (int i = 0; i < adv->universe_portrate_video_vec.size(); ++i) {
        adv->prog_total_video_set.insert(adv->universe_portrate_video_vec[i]);
        CDEBUG_LOG("adv[%lu] insert video_sign[%lu] to prog_total_video_set", adv->idea_id, adv->universe_portrate_video_vec[i]);
    }
    //互动图
    for (std::map<uint32_t, std::vector<std::string> >::iterator map_iter = adv->universe_pic_vec_map.begin(); 
            map_iter != adv->universe_pic_vec_map.end(); ++map_iter) {
        for (int i = 0; i < map_iter->second.size(); ++i) {
            adv->prog_total_pic_set.insert(map_iter->second[i]);
            CDEBUG_LOG("adv[%lu] insert csid[%s] to prog_total_pic_set from universe_pic_vec_map[%u]",
                            adv->idea_id, map_iter->second[i].c_str(), map_iter->first);
        }
    }
    adv->prog_after_freq_title_num = adv->prog_total_title_set.size();
    adv->prog_after_freq_pic_num = adv->prog_total_pic_set.size() + adv->prog_total_video_set.size();
    ubmonitor::monitor_record_general_value(q_ctx, adv->prog_after_freq_title_num * 1.0, "total_title_num", "program_idea");
    ubmonitor::monitor_record_general_value(q_ctx, adv->prog_after_freq_pic_num * 1.0, "total_pic_num", "program_idea");
    CDEBUG_LOG("get_total_title_and_pic_set done, idea_id[%lu], title num[%u], pic num[%u]", adv->idea_id, adv->prog_after_freq_title_num, adv->prog_after_freq_pic_num);
    return 0;
}

int AdrestProcessModule::get_total_title_and_pic_vec(
        im::remix::QueryContext* q_ctx,
        advt_data_t* adv) {
    CHECK_STAT(q_ctx != NULL && adv != NULL, -1, "invalid q_ctx");

    //1.join title
    for (int i = 0; i < adv->universe_title_sign_vec.size(); ++i) {
        if (adv->program_title_map.find(adv->universe_title_sign_vec[i]) != adv->program_title_map.end()) {
            adv->prog_total_title_vec.push_back(adv->program_title_map[adv->universe_title_sign_vec[i]]);
            CDEBUG_LOG("find key[%lu] from prog_total_title_vec and title_sign_vec", adv->universe_title_sign_vec[i]); 
        }
    }
    //2.join pic
    //2.1 small pic
    for (int i = 0; i < adv->universe_small_pic_vec.size(); ++i) {
        if (adv->program_csid_map.find(adv->universe_small_pic_vec[i]) != adv->program_csid_map.end()) {
            adv->prog_total_pic_vec.push_back(adv->program_csid_map[adv->universe_small_pic_vec[i]]);
            CDEBUG_LOG("find key[%s] from program_csid_map and small_pic_vec", adv->universe_small_pic_vec[i].c_str());
        }
    }
    //2.2 big_pic大图
    for (int i = 0; i < adv->universe_big_pic_vec.size(); ++i) {
        if (adv->program_csid_map.find(adv->universe_big_pic_vec[i]) != adv->program_csid_map.end()) {
            adv->prog_total_pic_vec.push_back(adv->program_csid_map[adv->universe_big_pic_vec[i]]);
            CDEBUG_LOG("find key[%s] from program_csid_map and big_pic_vec", adv->universe_big_pic_vec[i].c_str());
        }
    }
    //2.3 set_pic套图，传统三图
    for (int i = 0; i < adv->universe_set_pic_vec.size(); ++i) {
        if (adv->program_csid_map.find(adv->universe_set_pic_vec[i]) != adv->program_csid_map.end()) {
            adv->prog_total_pic_vec.push_back(adv->program_csid_map[adv->universe_set_pic_vec[i]]);
            CDEBUG_LOG("find key[%s] from program_csid_map and set_pic_vec", adv->universe_set_pic_vec[i].c_str());
        }
    }
    //2.4 multi_pic小图拼的三图
    for (int i = 0; i < adv->universe_multi_pic_vec.size(); ++i) {
        if (adv->program_csid_map.find(adv->universe_multi_pic_vec[i]) != adv->program_csid_map.end()) {
            adv->prog_total_pic_vec.push_back(adv->program_csid_map[adv->universe_multi_pic_vec[i]]);
            CDEBUG_LOG("find key[%s] from program_csid_map and multi_pic_vec", adv->universe_multi_pic_vec[i].c_str());
        }
    }
    //2.5 landscape_video横屏
    for (int i = 0; i < adv->universe_landscape_video_vec.size(); ++i) {
        if (adv->program_video_map.find(adv->universe_landscape_video_vec[i]) != adv->program_video_map.end()) {
            adv->prog_total_pic_vec.push_back(adv->program_video_map[adv->universe_landscape_video_vec[i]]);
            CDEBUG_LOG("find key[%lu] from prog_total_pic_vec and landscape_video_vec", adv->universe_landscape_video_vec[i]);
        }
    }
    //2.6 portrate_video竖屏
    for (int i = 0; i < adv->universe_portrate_video_vec.size(); ++i) {
        if (adv->program_video_map.find(adv->universe_portrate_video_vec[i]) != adv->program_video_map.end()) {
            adv->prog_total_pic_vec.push_back(adv->program_video_map[adv->universe_portrate_video_vec[i]]);
            CDEBUG_LOG("find key[%lu] from prog_total_pic_vec and portrate_video_vec", adv->universe_portrate_video_vec[i]);
        }
    }

    //互动图
    if (g_switches_on(animation_style)) {
        for (std::map<uint32_t, std::vector<std::string> >::iterator map_iter = adv->universe_pic_vec_map.begin(); 
                map_iter != adv->universe_pic_vec_map.end(); ++map_iter) {
            for (int i = 0; i < map_iter->second.size(); ++i) {
                if (adv->program_csid_map.find(map_iter->second[i]) != adv->program_csid_map.end()) {
                    adv->prog_total_pic_vec.push_back(adv->program_csid_map[map_iter->second[i]]);
                    CDEBUG_LOG("find key[%s] from program_csid_map and universe_pic_vec_map[%u]",
                            map_iter->second[i].c_str(), map_iter->first);
                }
            }
        }
    }
    
    if (g_switches_on(add_program_notice_log)) {
        adv->prog_after_freq_title_num = adv->prog_total_title_vec.size();
        adv->prog_after_freq_pic_num = adv->prog_total_pic_vec.size();
    }
    if (g_switches_on(program_funnel_update)) {
        ubmonitor::monitor_record_general_value(q_ctx, adv->prog_total_title_vec.size() * 1.0, "total_title_num", "program_idea");
        ubmonitor::monitor_record_general_value(q_ctx, adv->prog_total_pic_vec.size() * 1.0, "total_pic_num", "program_idea");
    }
    CDEBUG_LOG("program_material_element_join_with_element_dict done, idea_id=[%lu], title num[%u], pic num[%u]", adv->idea_id, adv->prog_total_title_vec.size(), adv->prog_total_pic_vec.size());
    return 0;
}

uint32_t AdrestProcessModule::get_mt_id_from_json_id(advt_data_t* adv, uint64_t input_json_id) {
    //组件样式，adrest返回值里没有mt_id只有json_id，需要as通过json_id查找comp_info来获取mt_id
    CHECK_STAT(adv != NULL, 0, "invalid adv");
    for (int i = 0; i < adv->comp_info.size(); ++i) {
        if (adv->comp_info[i].comp_json_id == input_json_id) {
            return adv->comp_info[i].comp_mt_id;
        }
    }
    return 0;
}

void AdrestProcessModule::make_adrest_request(QueryContext* q_ctx,
        feed::FeedAdrestReq* adrest_request) {
    if (q_ctx == NULL || adrest_request == NULL) {
        CWARNING_LOG("q_ctx or adrest request is null");
        return;
    }
    ThreadData& td = TD(q_ctx);
    adv_list_t& advlist = TD(q_ctx).original_advlist;
    // set SeekAdInfoReqItem
    for (adv_list_t::iterator it = advlist.begin(); it != advlist.end(); it++) {
        advt_data_t* adv = *it;
        SeekAdInfoReqItem* adv_req_item = adrest_request->add_req_items();
        if (g_switches_on(fix_pointer_problem)) {
            if (adv == NULL || adv_req_item == NULL) {
                CFATAL_LOG("adv is null or adv_req_item is null");
                return;
            }
        }
        adv_req_item->set_idea_id(adv->idea_id);
        adv_req_item->set_winfo_id(adv->winfo_id);
        adv_req_item->set_unit_id(adv->unit_id);
        adv_req_item->set_plan_id(adv->plan_id);
        adv_req_item->set_user_id(adv->user_id);
        if (g_switches_on(prog_avoid_req_adrest) && !adv->is_program_idea) {
            //是重山新程序化创意广告，不需要adrest sekk 元素
            adv_req_item->set_no_need_seek_prog(1);
            CDEBUG_LOG("prog_avoid_req_adrest idea_id[%lu] com_idea_id[%lu]",
                    adv->idea_id, adv->com_idea_id);
        }
        for (int i = 0; i < adv->comp_info.size(); ++i) {
            adv_req_item->add_json_id(adv->comp_info[i].comp_json_id);
            CDEBUG_LOG("adrest_request add adv[%lu] comp_json_id[%lu]",
                    adv->idea_id, adv->comp_info[i].comp_json_id);
        }
        CDEBUG_LOG("adrest_request add adv[%lu] idea_id[%lu], winfo_id[%lu], unit_id[%lu], "
                "plan_id[%lu], user_id[%u]", adv->idea_id, adv_req_item->idea_id(),
                adv_req_item->winfo_id(), adv_req_item->unit_id(),adv_req_item->plan_id(),
                adv_req_item->user_id());
    }

    // set SeekAdInfoReqShare
    SeekAdInfoReqShare* ad_req_share = adrest_request->mutable_share();
    ad_req_share->set_qid(td.aspreq_data.qid_64);
    if (g_switches_on(add_trace_tag) && td.aspreq_data.mri_trace_tag >= 0) {
        ad_req_share->set_trace_tag(td.aspreq_data.mri_trace_tag);
        CDEBUG_LOG("ad_req_share set trace_tag:[%ld]", td.aspreq_data.mri_trace_tag);
	}
    aspreq_data_t& aspreq_data = td.aspreq_data;
    for (int idx = 0; idx < aspreq_data.src_num; ++idx) {
        ad_req_share->add_src_id(aspreq_data.src_id[idx]);
        CDEBUG_LOG("adrest_request add src_id[%u]", ad_req_share->src_id(idx));
    }
    
    CDEBUG_LOG("adrest_request[%s]", adrest_request->DebugString().c_str());
}

char AUTO_ADD_NEWSTYLE_DICT[] = "auto_add_newstyle_dict";
void AdrestProcessModule::fill_newstylelist_by_dict(advt_data_t* adv)
{
    if (adv == NULL){
        return;
    }

    const feed::feedas::new_dict::z::AutoAddNewstyleDict::V* newstyle_res_ptr = NULL;
    if ((newstyle_res_ptr = AutoAddNewstyleDict::seek(adv->idea_id)) == NULL) {
        CDEBUG_LOG("the idea_id:[%u] doesn't hit AutoAddNewstyleDict", adv->idea_id);
        if (g_switches_on(auto_add_newstyle_log)) {
            adv->auto_add_newstyle |= NOT_HIT_PHONE_DICT;
        }
        return;
    }

    adrest_newstyle_info_t newstyle_info;
    newstyle_info.newstyle_id = newstyle_res_ptr->newstyle_mt_id();
    newstyle_info.json_id = newstyle_res_ptr->json_id();
    newstyle_info.mt_json = newstyle_res_ptr->newstyle_json().c_str();
    adv->adrest_newstyle_list.push_back(newstyle_info);
    CDEBUG_LOG("hit dict adv[%lu] add newstyle[%u] json_id[%lu] mt_json[%s]",
            adv->idea_id, newstyle_info.newstyle_id, newstyle_info.json_id,
            newstyle_info.mt_json.c_str());
    if (g_switches_on(auto_add_newstyle_log)) {
        adv->auto_add_newstyle |= HIT_PHONE_DICT;
    }
}

char DOWNLOAD_MT_DICT[] = "download_mt_dict";
void add_download_mt_for_tuwen(advt_data_t* adv, QueryContext* q_ctx)
{
    if (adv == NULL){
        return;
    }

    const feed::feedas::new_dict::z::DownloadMtDict::V* newstyle_res_ptr = NULL;
    if ((newstyle_res_ptr = DownloadMtDict::seek(adv->idea_id, TD(q_ctx).aspreq_data.os_id)) == NULL) {
        CDEBUG_LOG("the idea_id:[%u] doesn't hit download_mt_dict", adv->idea_id);
        adv->auto_add_newstyle |= NOT_HIT_DOWNLOAD_MT_DICT;
        return;
    }

    adrest_newstyle_info_t newstyle_info;
    newstyle_info.newstyle_id = newstyle_res_ptr->newstyle_mt_id();
    newstyle_info.json_id = newstyle_res_ptr->json_id();
    newstyle_info.mt_json = newstyle_res_ptr->newstyle_json().c_str();
    adv->adrest_newstyle_list.push_back(newstyle_info);
    CDEBUG_LOG("hit dict adv[%lu] add newstyle[%u] json_id[%lu] mt_json[%s]",
            adv->idea_id, newstyle_info.newstyle_id, newstyle_info.json_id,
            newstyle_info.mt_json.c_str());
    
    adv->auto_add_newstyle |= HIT_DOWNLOAD_MT_DICT;


}

uint64_t get_target_url_without_parameter_sign(advt_data_t* adv)
{
    int url_without_parameter_len = 0; 
    char* cur_ptr = adv->target_url;
    while (*cur_ptr != '\0') {
        if (*cur_ptr == '?') {
            adv->url_with_parameter = 1;
            CDEBUG_LOG("the idea_id:[%lu] target_url has paramter", adv->idea_id);
            break;
        }
        cur_ptr++;
        url_without_parameter_len++;
    }
  
    uint64_t target_url_without_parameter_sign = adv->target_url_sign;
    if (adv->url_with_parameter) {
        uint32_t target_url_sign_tmp[2];
        creat_sign_fs64(adv->target_url, url_without_parameter_len,
                &target_url_sign_tmp[0], &target_url_sign_tmp[1]);
        target_url_without_parameter_sign = ((uint64_t)(target_url_sign_tmp[0]) << 32) | target_url_sign_tmp[1];
        CDEBUG_LOG("the idea_id:[%lu] new target_url sign is:[%lu]", adv->idea_id, target_url_without_parameter_sign);
    }

    return target_url_without_parameter_sign;
}

char FORM_PREPOSE_INFO[] = "form_prepose_info";
void add_form_info_newstyle(advt_data_t* adv, QueryContext* q_ctx)
{
    if (adv == NULL || q_ctx == NULL){
        return;
    }

    uint64_t target_url_without_parameter_sign = get_target_url_without_parameter_sign(adv);
    CDEBUG_LOG("the idea_id:[%lu] target_url sign is:[%lu]", adv->idea_id, target_url_without_parameter_sign);
    const feed::feedas::new_dict::z::FormPreposeInfo::V* newstyle_res_ptr = NULL;
    if ((newstyle_res_ptr = FormPreposeInfo::seek(target_url_without_parameter_sign)) == NULL) {
        CDEBUG_LOG("the idea_id:[%lu] target_url_without_parameter_sign:[%lu] doesn't hit form_prepose_info dict", 
                adv->idea_id, target_url_without_parameter_sign);
        adv->auto_add_newstyle |= NOT_HIT_FORM_PREPOSE_INFO;
        return;
    }

    adrest_newstyle_info_t newstyle_info;
    newstyle_info.newstyle_id = newstyle_res_ptr->newstyle_mt_id();
    newstyle_info.json_id = newstyle_res_ptr->json_id();
    newstyle_info.mt_json = newstyle_res_ptr->newstyle_json().c_str();
    adv->adrest_newstyle_list.push_back(newstyle_info);
    adv->comment_num = newstyle_res_ptr->comment().c_str();
    adv->add_param_to_lp_url = newstyle_res_ptr->add_param_to_lp_url();
    CDEBUG_LOG("hit dict adv[%lu] target_url_without_parameter_sign[%lu] add newstyle[%u] json_id[%lu] mt_json[%s]",
            adv->idea_id, target_url_without_parameter_sign, newstyle_info.newstyle_id, newstyle_info.json_id,
            newstyle_info.mt_json.c_str());
    
    adv->auto_add_newstyle |= HIT_FORM_PREPOSE_INFO;

}


bool AdrestProcessModule::is_advanced_style_plugin_mt_filter(
        advt_data_t* adv,
        im::remix::QueryContext* q_ctx,
        int src_id,
        uint32_t advanced_style_mtid) {
    if (adv==NULL || q_ctx == NULL) {
        CWARNING_LOG("adv or q_ctx is null!");
        return false;
    }

    std::set<uint32_t> legal_mt_set;
    {
       //bes流量使用白名单进行兜底
        if (PD()->get_show_mt_bes(src_id, legal_mt_set, TD(q_ctx).aspreq_data.mt_whitelist) == false) {
            CWARNING_LOG("adv[%lu] get legal_mt_set failed", adv->idea_id);
            return false;
        }
    
    }
    if (legal_mt_set.find(advanced_style_mtid) == legal_mt_set.end()) {
        CDEBUG_LOG("adv[%lu] advanced_style_mtid[%u] is not available for srcid[%d]",
                        adv->idea_id, advanced_style_mtid, src_id);
        return false;
    }

    // 前置上游下发样式黑名单的过滤
    if (g_switches_on(enable_prepose_advanced_style_mt_filter)) {
        bsl::string adv_mts = "";
        adv_mts.appendf("%u", advanced_style_mtid);
        bsl::string ori_mts = adv_mts;

        // 主样式的过滤
        if (hit_blacklist_mt(q_ctx, adv_mts)) {
            CDEBUG_LOG("adv[%lu] advanced_style_mtid[%u] hit blacklist mt and is filtered",\
                    adv->idea_id, advanced_style_mtid);
            return false;
        }
        // 叠加样式的过滤
        std::vector<adrest_newstyle_info_t>::iterator newstyle_item =
                adv->adrest_newstyle_list.begin();
        for (; newstyle_item != adv->adrest_newstyle_list.end(); newstyle_item++) {
            adv_mts = ori_mts; // 还原主样式
            adv_mts.appendf(",%u", newstyle_item->newstyle_id);
            if (hit_blacklist_mt(q_ctx, adv_mts)) {
                CDEBUG_LOG("adv[%lu] advanced_style_mtid[%u] hit blacklist mt and is filtered",\
                        adv->idea_id, advanced_style_mtid);
                return false;
            }
        }
    }
    CDEBUG_LOG("adv[%lu] advanced_style_mtid[%u] is available for srcid[%d]",
                adv->idea_id, advanced_style_mtid, src_id);
    return true;
}

char ADVANCED_STYLE_INFO[] = "advanced_style_info";
char ADVANCED_STYLE_ANIMATE_INFO[] = "advanced_style_animate_info";
void AdrestProcessModule::advanced_style_plugin(
        advt_data_t* adv,
        QueryContext* q_ctx, int src_id) {
    if (adv == NULL || q_ctx == NULL){
        return;
    }
    uint32_t baidulite = TD(q_ctx).aspreq_data.baidulite;
    if (baidulite == 1) {
        CDEBUG_LOG("baidulite[%u] disuse", baidulite);
        return;
    }
    const feed::feedas::new_dict::z::AdvancdeStyleInfo::V* advancedstyle_res_ptr = NULL;
    // decouple ai interactive and animate style
    if (g_switches_on(enable_decouple_ai_interactive_and_animate)) {
        bool is_hit_res = false;
        if (g_switches_on(enable_ai_interactive)) {
            if ((advancedstyle_res_ptr = AdvancdeStyleInfo::seek(adv->idea_id)) != NULL) {
                CDEBUG_LOG("adv:[%lu] hit ai_interactive style dict", adv->idea_id);
                is_hit_res = true;
            }
        }
        if (!is_hit_res) {
            if (g_switches_on(enable_animate_style)) {
                if ((advancedstyle_res_ptr = NewAdvancdeStyleInfo::seek(adv->idea_id)) != NULL) {
                    CDEBUG_LOG("adv:[%lu] hit animate style dict", adv->idea_id);
                } else {
                    CDEBUG_LOG("adv:[%lu] doesn't hit animate style dict", adv->idea_id);
                    return;
                }
            } else {
                CDEBUG_LOG("adv:[%lu] doesn't hit ai_interactive style dict", adv->idea_id);
                return;
            }
        }
    } else {
        if ((advancedstyle_res_ptr = AdvancdeStyleInfo::seek(adv->idea_id)) == NULL) {
            CDEBUG_LOG("adv:[%lu] doesn't hit advanced style dict",
            adv->idea_id);
            return;
        }
    }

    if (advancedstyle_res_ptr->style_json().empty()) {
        return;
    }

    advanced_style_info newstyle_info;
    newstyle_info.mt_json = advancedstyle_res_ptr->style_json().c_str();
    const AdvancedMtProcessInfo* advanced_mt_info = PD()->get_advanced_mt_desc(advancedstyle_res_ptr->mt_id());
    if (advanced_mt_info == NULL
        || !is_src_in_config(advanced_mt_info->srcid_list(), src_id)) {
        return;
    }

    if (g_switches_on(advanced_style_filter_mtid)) {
        CDEBUG_LOG("adv[%lu] begin to process advanced style mt filter", adv->idea_id);
        if (true == is_advanced_style_plugin_mt_filter(adv, q_ctx, src_id, advancedstyle_res_ptr->mt_id())) {
            CDEBUG_LOG("adv[%lu] no need to filter mtid[%u]", adv->idea_id, advancedstyle_res_ptr->mt_id());
        } else {
            CDEBUG_LOG("adv[%lu] do need to filter mtid[%u]", adv->idea_id, advancedstyle_res_ptr->mt_id());
            return ;
        }
    }

    std::vector<uint32_t> plug_id_list;
    int plug_info_size = advanced_mt_info->plug_info_size();
    for (int i = 0; i < plug_info_size; ++i) {
        plug_id_list.push_back(advanced_mt_info->plug_info(i).plug_id());
        CDEBUG_LOG("adv[%lu] with advanced_mt[%u] add advanced style plugin[%d]", adv->idea_id, advancedstyle_res_ptr->mt_id(),
                advanced_mt_info->plug_info(i).plug_id());
    }
    newstyle_info.plug_id_list = plug_id_list;
    adv->advanced_style = newstyle_info;
    adv->advanced_mt_id = advancedstyle_res_ptr->mt_id();
    if (g_switches_on(fix_advanced_plus_newstyle)) {
        adv->ori_mt_id = adv->mt_id;
        adv->mt_id = adv->advanced_mt_id;
        CDEBUG_LOG("adv[%lu] change mtid[%u] to advanced style[%u]", adv->idea_id, adv->ori_mt_id, adv->mt_id);
    }
    CDEBUG_LOG("hit dict adv[%lu] add advanced mt_id[%u] mt_json[%s]",
            adv->idea_id, adv->advanced_mt_id, newstyle_info.mt_json.c_str());
}

bool AdrestProcessModule::hit_blacklist_mt(im::remix::QueryContext* q_ctx,
        bsl::string& adv_mts) {
    CHECK_STAT(q_ctx != NULL && !adv_mts.empty(), false,
            "invalid q_ctx or adv_mts");
    ThreadData& td = TD(q_ctx);
    for (size_t i = 0; i < td.aspreq_data.mt_filter_list_new.size(); ++i) {
        std::string& mt_blacklist_item = td.aspreq_data.mt_filter_list_new[i];
        if (adv_mts.length() != mt_blacklist_item.length()) {
            CDEBUG_LOG("adv_mts[%s] not hit blacklist_mt[%s]",
                    adv_mts.c_str(), mt_blacklist_item.c_str());
            continue;
        }
        if (strncmp(adv_mts.c_str(), mt_blacklist_item.c_str(), adv_mts.length()) == 0) {
            CDEBUG_LOG("adv_mts[%s] hit blacklist_mt[%s]",
                    adv_mts.c_str(), mt_blacklist_item.c_str());
            return true;
        }
    }
    CDEBUG_LOG("adv_mts[%s] not hit blacklist_mt", adv_mts.c_str());
    return false;
}

char LIKES_SHARES_EXP_DICT[] = "likes_shares_exp_dict";
char UGC_PERSONALITY_DICT[] = "ugc_personality_dict";
int AdrestProcessModule::append_likes_shares_combmt_exp(
        QueryContext* q_ctx,
        advt_data_t* adv) {
    if (q_ctx == NULL || adv == NULL) {
        CWARNING_LOG("q_ctx or adv is NULL");
        return -1;
    }

    uint32_t baidulite = TD(q_ctx).aspreq_data.baidulite;
    if (baidulite == 1) {
        CDEBUG_LOG("baidulite[%u] disuse likes shares exp", baidulite);
        return -1;
    }
    
    const feed::feedas::new_dict::z::LikeShareExpDict::V* likeShareExpDict_ptr = NULL;
    if ((likeShareExpDict_ptr = LikeShareExpDict::seek(adv->user_id)) == NULL) { // not find in dict
        CDEBUG_LOG("userid[%u] adv[%lu] not find likes shares comb mt", adv->user_id, adv->idea_id);
        return -1;
    } else {
        if (g_switches_on(enable_prepose_filter_mt)) {
            bsl::string adv_mts = "";
            uint32_t newstyle_id = likeShareExpDict_ptr->mtid();
            adv_mts.appendf("%u", adv->mt_id);
            adv_mts.appendf(",%u", newstyle_id);
            if (hit_blacklist_mt(q_ctx, adv_mts)) {
                CDEBUG_LOG("newstyle[%u] hit mt blacklist", newstyle_id);
                return -1;
            }
        }
        adrest_newstyle_info_t newstyle_info;
        newstyle_info.newstyle_id = likeShareExpDict_ptr->mtid();
        newstyle_info.plug_type = likeShareExpDict_ptr->plugtype();
        newstyle_info.json_id = likeShareExpDict_ptr->jsonid();
        newstyle_info.mt_json = likeShareExpDict_ptr->json().c_str();
        adv->adrest_newstyle_list.push_back(newstyle_info);
        CDEBUG_LOG("like share dict userid[%u] adv[%lu] add newstyle[%u] json_id[%lu] mt_json[%s]",
                adv->user_id, adv->idea_id, newstyle_info.newstyle_id, newstyle_info.json_id,
                newstyle_info.mt_json.c_str());
    }
    return 0;
}

// 查询文案优选词表
int AdrestProcessModule::get_text_eshow_clk_conv(
        advt_data_t* adv,
        std::map<std::string, thompson_opt_info_t>& thompson_opt_info_map,
        dict::CallToActionThompsonDataDict& newstyle_info_res) {

    if (adv == NULL) {
        CWARNING_LOG("adv is NULL");
        return -1;
    }
    int mt_json_data_size = newstyle_info_res.mt_json_data_size();
    // 建立文案到优选数据的映射表
    for (int thompson_data_idx = 0; thompson_data_idx < mt_json_data_size; ++thompson_data_idx) {
        CDEBUG_LOG("execute set thompson data");
        try{
            // 获取优选数据
            const dict::CallToActionThompsonData& mt_json_data = newstyle_info_res.mt_json_data(thompson_data_idx);
            if (!mt_json_data.has_mt_json()
                    || !mt_json_data.has_eshow()
                    || !mt_json_data.has_click() 
                    || !mt_json_data.has_cvr()) {
                CDEBUG_LOG("adv[%lu] thompson_data[%d] miss fields",
                        adv->idea_id, thompson_data_idx);
                continue;
            }
            std::string mt_json = mt_json_data.mt_json();
            uint64_t eshow = mt_json_data.eshow();
            uint64_t click = mt_json_data.click();
            float cvr = mt_json_data.cvr();
            
            thompson_opt_info_t thompson_opt_info;
            thompson_opt_info.clear();
            thompson_opt_info.set(eshow, click, cvr, mt_json);
            thompson_opt_info_map.emplace(mt_json, thompson_opt_info);
            CDEBUG_LOG("set the thompson data success mt_json[%s],eshow=[%lu],click=[%lu],cvr=[%.2f]",\
                    mt_json.c_str(), eshow, click, cvr);

        } catch(...){
            CWARNING_LOG("adv[%lu] parse text thompson opt dict failed!", adv->idea_id);
            continue;
        }
    }
    return 0;
}


char CALL_TO_ACTION_THOMPSON_DATA_DICT[] = "call_to_action_thompson_data_dict";
int AdrestProcessModule::prepare_call_to_action_material(
        im::remix::QueryContext* q_ctx,
        advt_data_t* adv) {
    if (q_ctx == NULL || adv == NULL) {
        CWARNING_LOG("q_ctx or adv is NULL");
        return -1;
    }

    // 先用idea_id查，再用user_id查
    dict::CallToActionThompsonDataDict newstyle_info_res;
    if (MDict::seek<CALL_TO_ACTION_THOMPSON_DATA_DICT,
            dict::CallToActionThompsonDataDict>(adv->idea_id, &newstyle_info_res)
            != xbuiltin::RESULT_FOUND) { // idea_id is not found
        if (MDict::seek<CALL_TO_ACTION_THOMPSON_DATA_DICT,
                dict::CallToActionThompsonDataDict>(adv->user_id, &newstyle_info_res)
                != xbuiltin::RESULT_FOUND) { // neither idea_id nor user_id hit dict
            CDEBUG_LOG("user_id[%u] adv[%lu] not hit call to action dict", adv->user_id, adv->idea_id);
            return -1;
        } else { // user_id is found
            CDEBUG_LOG("user_id[%u] hit call to action dict", adv->user_id);
        }
    }
    // 到这里，说明用idea_id或者user_id已找到物料
    if (!newstyle_info_res.has_mtid()
            ||!newstyle_info_res.has_plugtype()
            || !newstyle_info_res.has_jsonid()) { // miss fields
        CDEBUG_LOG("user_id[%u] adv[%lu] hit call to action dict, but miss fields",
                adv->user_id, adv->idea_id);
        return -1;
    } else {
        // 先进行组件样式的过滤
        // 前置样式(基础样式+组件样式)的过滤，命中asp样式黑名单的不获取组件样式物料
        // 防止精选的广告在最后post阶段被过滤
        if (g_switches_on(enable_prepose_filter_mt)) {
            // 拼接样式过滤项，基础样式,组件样式从小到大排序，逗号分隔
            bsl::string adv_mts = "";
            uint32_t newstyle_id = newstyle_info_res.mtid();
            adv_mts.appendf("%u", adv->mt_id);
            adv_mts.appendf(",%u", newstyle_id);
            if (hit_blacklist_mt(q_ctx, adv_mts)) {
                //样式过滤项命中黑名单，不获取行动号召物料
                CDEBUG_LOG("newstyle[%u] hit mt blacklist", newstyle_id);
                return -1;
            }
        }
        // 保存优选出的文案
        std::string select_mt_json;
        // 优选数据map
        std::map<std::string, thompson_opt_info_t> thompson_opt_info_map;

        // 将查询的优选数据保存到map中
        get_text_eshow_clk_conv(adv, thompson_opt_info_map, newstyle_info_res);
        if (thompson_opt_info_map.empty()) {
            CDEBUG_LOG("thompson_opt_info_map is empty!");
            return -1;
        }

        // 文案优选
        main_text_thompson_opt(adv, thompson_opt_info_map, select_mt_json);

        // 组装成newstyle_info
        adrest_newstyle_info_t newstyle_info;
        newstyle_info.newstyle_id = newstyle_info_res.mtid();
        newstyle_info.plug_type = newstyle_info_res.plugtype();
        newstyle_info.json_id = newstyle_info_res.jsonid();

        // 将优选出的文案写回mt_json
        newstyle_info.mt_json = bsl::string(select_mt_json.c_str());
        adv->adrest_newstyle_list.emplace_back(newstyle_info);
        CDEBUG_LOG("call to action dict userid[%u] adv[%lu] add newstyle[%u] json_id[%lu] mt_json[%s]",\
                adv->user_id, adv->idea_id, newstyle_info.newstyle_id, newstyle_info.json_id,
                newstyle_info.mt_json.c_str());
    }
    return 0;
}

int AdrestProcessModule::form_front_process_newstyle_exp(
    im::remix::QueryContext *q_ctx,
    advt_data_t& adv_data,
    adrest_newstyle_info_t& newstyle_item,
    const feed::feedas::new_dict::z::FormFrontWhiteListDict::V* table_whitelist_ptr,
    bool is_origin_form_comp) {

    CHECK_WARNING_RETURN(q_ctx != NULL && table_whitelist_ptr != NULL);
    CDEBUG_LOG("form_front_filter_form_type_mask  form_type:%u", table_whitelist_ptr->form_type());
    //if form_type && mask not 0  will return
    if (g_switches_on(form_front_filter_form_type_mask)){
        if (TD(q_ctx).src_info == NULL){
            CWARNING_LOG("src_info is null");
            return -1;
        }
        uint64_t form_front_filter_form_type_mask = TD(q_ctx).src_info->form_front_filter_form_type_mask();
        CDEBUG_LOG("form_front_filter_form_type_mask: %llu, (uint64_t) 1 << form_type:%u", 
                form_front_filter_form_type_mask, (uint64_t) 1 << table_whitelist_ptr->form_type());
        if ((uint64_t) 1 << table_whitelist_ptr->form_type() & form_front_filter_form_type_mask) {
            CDEBUG_LOG("filter form_front_filter_form_type_mask: %llu, (uint64_t) 1 << form_type:%u", 
                form_front_filter_form_type_mask, (uint64_t) 1 << table_whitelist_ptr->form_type());
            if (g_switches_on(form_front_filter_form_type_mask_fix)) {
                CDEBUG_LOG("filter form_front_filter_form_type_mask_fix return -1");
                return -1;
            } else {
                return 0;
            }
        }
    }
    try {
        bsl::ResourcePool* p_resource_pool = (FLAGS_besas_enable_main_sf) ? im::GlobalMempool::instance()->create_ex<bsl::ResourcePool>() : REQ_RP(q_ctx);
        bsl::var::GBKJsonDeserializer jd(*p_resource_pool);
        bsl::var::IVar& newstyle_ivar = jd.deserialize(newstyle_item.mt_json.c_str());
        
        CDEBUG_LOG("before form front add info, json str is: %s", newstyle_item.mt_json.c_str());
        // 判断是否已走业务端（优先级最高）自提表单前置，如果是则solutionId不会为空，不再走此暗投的逻辑
        if (newstyle_ivar["solutionId"].is_null()) {
            // 写入文案信息
            newstyle_ivar["solutionId"] = p_resource_pool->create<bsl::var::Int32>(table_whitelist_ptr->solution_id());
            // 非新增的16545，则不需要从字典中取formTitle和buttonName
            if (!is_origin_form_comp){
                newstyle_ivar["formTitle"] = p_resource_pool->create<bsl::var::String>(table_whitelist_ptr->form_title().c_str());
                newstyle_ivar["buttonName"] = p_resource_pool->create<bsl::var::String>(table_whitelist_ptr->button_name().c_str());
                // 添加anchorUrl，保证post阶段加上buttonRcvUrl
                std::string anchor_url = std::string(adv_data.target_url);
                newstyle_ivar["anchorUrl"] = p_resource_pool->create<bsl::var::String>(anchor_url.c_str());
            }
            // 浮层文案
            if (g_switches_on(enable_get_floating_info)) {
                newstyle_ivar["popFormTitle"] = p_resource_pool->create<bsl::var::String>(table_whitelist_ptr->pop_form_title().c_str());
                newstyle_ivar["popButtonName"] = p_resource_pool->create<bsl::var::String>(table_whitelist_ptr->pop_button_name().c_str());
            }

            // 此处合成fid的cmatch和rank都为0，修改为在post阶段处理
            if (!g_switches_on(add_front_fid_post)){
                std::string fid_params = generate_fid(q_ctx, adv_data);
                newstyle_ivar["fid"] = p_resource_pool->create<bsl::var::String>(fid_params.c_str());
            }

            if (g_switches_on(form_front_filter_form_type_mask)){
                newstyle_ivar["formType"] = p_resource_pool->create<bsl::var::Int32>(table_whitelist_ptr->form_type());
                newstyle_ivar["formInputNum"] = p_resource_pool->create<bsl::var::Int32>(table_whitelist_ptr->form_input_num());
            }

            //mt json打包
            bsl::AutoBuffer* p_buf = TD(q_ctx).p_auto_buf;
            p_buf->clear();
            bsl::var::JsonSerializer js;
            js.set_input_encoding(bsl::var::JsonSerializer::GBK); 
            js.serialize(newstyle_ivar, *p_buf);
            newstyle_item.mt_json = p_buf->c_str();
            CDEBUG_LOG("after form front add info, json str is: %s", newstyle_item.mt_json.c_str());

            // 落表单前置标识统一在post阶段处理
            if (!g_switches_on(add_front_fid_post)){
                //添加表单前置标识字段form_2，落als asp日志
                if (g_switches_on(enable_use_sidsign)) {
                    adv_data.front_general_sign += "f_2#";
                    CDEBUG_LOG("adv[%lu] add table_front solutionid sign[%s] success.",
                            adv_data.idea_id, adv_data.front_general_sign.c_str());
                }
            }

            adv_data.is_form_front_in_adrest = true;
            CDEBUG_LOG("adv[%lu] table front process success in adrest.", adv_data.idea_id);
        }
    } catch (const bsl::Exception &cre) {
        CWARNING_LOG("bsl except msg:%s", cre.what());
        CWARNING_LOG("bsl except stack:%s", cre.stack());
        return -1;
    } catch (const std::exception &cre) {
        CWARNING_LOG("std except msg:%s", cre.what());
        return -1;
    } catch (...) {
        CWARNING_LOG("other except");
        return -1;
    }

    return 0;
}

int AdrestProcessModule::form_front_process_exp(
        QueryContext* q_ctx,
        advt_data_t* adv) {
    if (q_ctx == NULL || adv == NULL) {
        CWARNING_LOG("q_ctx or adv is NULL");
        return -1;
    }
    CDEBUG_LOG("do form front in adrest process");

    // 是否为移动营销页(delete)、trans_type=3 且命中词表
    const feed::feedas::new_dict::z::FormFrontWhiteListDict::V* table_whitelist_ptr = NULL;
    if (adv->trans_type != TRANS_TYPE_FORM ||
            (table_whitelist_ptr = FormFrontWhiteListDict::seek(adv->idea_id)) == NULL) {
        CDEBUG_LOG("adv[%lu] does not meet the conditions for antou form front. ignore it", adv->idea_id);
        return 0;
    }

    // 判断是否命中上游下发的黑名单 若有则跳过 防止广告在post阶段被过滤
    if (g_switches_on(form_front_black_hit)) {
        // 拼接样式过滤项，基础样式,组件样式从小到大排序，逗号分隔
        bsl::string adv_mts = "";
        adv_mts.appendf("%u", adv->mt_id);
        adv_mts.appendf(",%u", FORM_COMP_STYLENO);
        if (hit_blacklist_mt(q_ctx, adv_mts)) {
            //样式过滤项命中黑名单，不获取表单前置物料
            CDEBUG_LOG("newstyle[%u] hit mt blacklist in form_front_process_exp.", FORM_COMP_STYLENO);
            return 0;
        }
    }

    try {
        CDEBUG_LOG("adv[%lu] meet the conditions for antou form front.", adv->idea_id);
        std::vector<adrest_newstyle_info_t>& adrest_newstyle_list =
                adv->adrest_newstyle_list;
        for (uint32_t i = 0; i < adrest_newstyle_list.size(); i++) {
            adrest_newstyle_info_t& newstyle_item = adrest_newstyle_list[i];
            if (newstyle_item.newstyle_id == FORM_COMP_STYLENO){
                // 处理16545叠加mt的文案信息
                CHECK_FUNC(form_front_process_newstyle_exp(q_ctx, *adv, newstyle_item, table_whitelist_ptr, true),
                        -1, "failed to form_front_process_newstyle");
                CDEBUG_LOG("adv[%lu] table front process success by origin newstyle_item", adv->idea_id);
            }
        }
        if (g_switches_on(enable_form_front_add) && adv->adrest_newstyle_list.size() < 1){
            // 新增一个16545的newstyle_item，并处理
            adrest_newstyle_info_t newstyle_info;
            newstyle_info.newstyle_id = FORM_COMP_STYLENO;
            newstyle_info.is_filtered = false;
            newstyle_info.mt_json = "{}";
            if (form_front_process_newstyle_exp(q_ctx, *adv, newstyle_info, table_whitelist_ptr, false) == 0) {
                adv->adrest_newstyle_list.emplace_back(newstyle_info);
                CDEBUG_LOG("adv[%lu] table front process success by adding a new newstyle_item", adv->idea_id);
            }
        }
    }catch (...) {
        CWARNING_LOG("form front process exception");
        return -1;
    }
    return 0;
}

char SRCID_CALL_TO_ACTION_THOMPSON_DATA_DICT[] = "srcid_call_to_action_thompson_data_dict";
int AdrestProcessModule::prepare_call_to_action_srcid_material(
        im::remix::QueryContext* q_ctx,
        advt_data_t* adv) {
    if (q_ctx == NULL || adv == NULL) {
        CWARNING_LOG("q_ctx or adv is NULL");
        return -1;
    }
    int src_id = TD(q_ctx).aspreq_data.src_id[0];
    // 先用idea_id查，再用user_id查
    const feed::feedas::new_dict::z::SrcidCallToActionThompsonDataDict::V* newstyle_info_res_ptr = NULL;
    if ((newstyle_info_res_ptr = SrcidCallToActionThompsonDataDict::seek(src_id, IDEA_ID_TYPE, adv->idea_id)) == NULL) { 
        if ((newstyle_info_res_ptr = SrcidCallToActionThompsonDataDict::seek(src_id, USER_ID_TYPE, adv->user_id)) == NULL) { 
            CDEBUG_LOG("user_id[%u] adv[%lu] not hit call to action dict", adv->user_id, adv->idea_id);
            return -1;
        } else { // user_id is found
            CDEBUG_LOG("user_id[%u] hit call to action dict", adv->user_id);
        }
    }

    // 先进行组件样式的过滤
    // 前置样式(基础样式+组件样式)的过滤，命中asp样式黑名单的不获取组件样式物料
    // 防止精选的广告在最后post阶段被过滤
    if (g_switches_on(enable_prepose_filter_mt)) {
        // 拼接样式过滤项，基础样式,组件样式从小到大排序，逗号分隔
        bsl::string adv_mts = "";
        uint32_t newstyle_id = newstyle_info_res_ptr->mtid();
        adv_mts.appendf("%u", adv->mt_id);
        adv_mts.appendf(",%u", newstyle_id);
        if (hit_blacklist_mt(q_ctx, adv_mts)) {
            //样式过滤项命中黑名单，不获取行动号召物料
            CDEBUG_LOG("newstyle[%u] hit mt blacklist", newstyle_id);
            return -1;
        }
    }
    // 保存优选出的文案
    std::string select_mt_json;
    // 优选数据map
    std::map<std::string, thompson_opt_info_t> thompson_opt_info_map;

    // 将查询的优选数据保存到map中
    get_srcid_text_eshow_clk_conv(adv, thompson_opt_info_map, newstyle_info_res_ptr);
    if (thompson_opt_info_map.empty()) {
        CDEBUG_LOG("thompson_opt_info_map is empty!");
        return -1;
    }

    // 文案优选
    main_text_thompson_opt(adv, thompson_opt_info_map, select_mt_json);
    // 组装成newstyle_info
    adrest_newstyle_info_t newstyle_info;
    newstyle_info.newstyle_id = newstyle_info_res_ptr->mtid();
    newstyle_info.plug_type = newstyle_info_res_ptr->plugtype();
    newstyle_info.json_id = newstyle_info_res_ptr->jsonid();

    // 将优选出的文案写回mt_json
    newstyle_info.mt_json = bsl::string(select_mt_json.c_str());
    adv->adrest_newstyle_list.emplace_back(newstyle_info);
    CDEBUG_LOG("call to action dict userid[%u] adv[%lu] add newstyle[%u] json_id[%lu] mt_json[%s]",\
            adv->user_id, adv->idea_id, newstyle_info.newstyle_id, newstyle_info.json_id,
            newstyle_info.mt_json.c_str());
    return 0;
}

int AdrestProcessModule::append_call_to_action_combmt_exp(
        QueryContext* q_ctx,
        advt_data_t* adv) {
    if (q_ctx == NULL || adv == NULL) {
        CWARNING_LOG("q_ctx or adv is NULL");
        return -1;
    }

    uint32_t baidulite = TD(q_ctx).aspreq_data.baidulite;
    if (baidulite == 1) {
        CDEBUG_LOG("baidulite[%u] disuse call to action exp", baidulite);
        return -1;
    }

    if (g_switches_on(enable_unifiy_button_name)) {
        if (prepare_call_to_action_srcid_material(q_ctx, adv) != 0) {
                CDEBUG_LOG("adv[%lu] prepare call to action material exec failed", adv->idea_id);
                return -1;
        };
    } else {
        if (g_switches_on(enable_call_to_action_thompson_opt)) {
            if (prepare_call_to_action_material(q_ctx, adv) != 0) {
                CDEBUG_LOG("adv[%lu] prepare call to action material exec failed", adv->idea_id);
                return -1;
            };
        }
    }
    return 0;
}

// 判断是否wx_game前卡
const char * GAME_QK_MIN_APP_VERSION = "13.10";
bool AdrestProcessModule::is_wx_game_qianka(advt_data_t* adv, aspreq_data_t& aspreq_data) {
    // shoubai主版, app version, trans_type
    if (aspreq_data.osbranch != "a0" && aspreq_data.osbranch != "i0") {
        CDEBUG_LOG("osbranch[%s] invalid for wx_qianka", aspreq_data.osbranch.c_str());
        return false;
    }
    if (compare_app_version_prefex(aspreq_data.app_version, GAME_QK_MIN_APP_VERSION) < 0) {
        CDEBUG_LOG("app_version[%s] lower than [%s] for wx_qianka",
            aspreq_data.app_version, GAME_QK_MIN_APP_VERSION);
        return false;
    }
    if (adv->trans_type != TRANS_TYPE_LOGIN && adv->trans_type != TRANS_TYPE_PAY) {
        CDEBUG_LOG("adv[%lu] not hit wx_qianka trans_type[%u]", adv->idea_id, adv->trans_type);
        return false;
    }
    // 16596叠加样式
    for (uint32_t i = 0; i < adv->adrest_newstyle_list.size(); i++) {
        adrest_newstyle_info_t& newstyle_item = adv->adrest_newstyle_list[i];
        if (newstyle_item.newstyle_id == MINIPROG_GAME_FRONT_CARD) {
            CDEBUG_LOG("adv[%lu] hit wx_qianka newstyle_id[%u], trans_type[%u], user osbranch[%s], app_version[%s]",
                        adv->idea_id,
                        newstyle_item.newstyle_id,
                        adv->trans_type,
                        aspreq_data.osbranch,
                        aspreq_data.app_version);
            return true;
        }
    }
    return false;
}

char PROG_BLACKLIST_DICT[] = "prog_blacklist_dict";
int AdrestProcessModule::parse_adrest_response(QueryContext* q_ctx,
        feed::FeedAdrestRes* adrest_response) {
    MriLatencyTracer mri_tracer(&PARSE_ADREST_RESPONSE);

    if (q_ctx == NULL || adrest_response == NULL) {
        CWARNING_LOG("q_ctx or adrest_response is NULL");
        return -1;
    }
    ThreadData& td = TD(q_ctx);
    adv_list_t& advlist = TD(q_ctx).original_advlist;
    uint32_t adrest_size = adrest_response->res_items_size();
    int src_id = TD(q_ctx).aspreq_data.src_id[0];
   
    PaAdrestProcessQueryCtx* pa_adrest_ctx = 
        dynamic_cast<PaAdrestProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, PaAdrestProcessModule));
    CHECK_FATAL_RETURN(pa_adrest_ctx != NULL); 

    if (adrest_size != advlist.size()) {
        if (g_switches_on(add_adrest_req_res_check)) {
            CWARNING_LOG("adrest response size[%u] not equal to request size[%u], remote_side[%s]",
                    adrest_size, advlist.size(), get_self_context(q_ctx)->_adrest_ip.c_str());
        }
        return -1;
    }
    try {

        adv_list_t::iterator it = advlist.begin();
        uint32_t adrest_idx = 0;
        uint32_t curr_program_req_mtq_count = 0;
        for (;it != advlist.end() && adrest_idx < adrest_size; it++, adrest_idx++) {
            
            const feed::SeekAdInfoResSetItem& adrest_item = adrest_response->res_items(adrest_idx);
            advt_data_t* adv = *it;
            
            CDEBUG_LOG("handle adrest for adv[%llu] idea_id[%llu]", adv->winfo_id, adv->idea_id);
            
            if (!g_switches_on(advanced_style_movedown)) {
                // advanced style plugin
                advanced_style_plugin(adv, q_ctx, src_id);

                if (g_switches_on(advanced_style_plugin_by_thompson)) {
                    CDEBUG_LOG("advanced_style_plugin_by_thompson is ON when not movedown");
                    advanced_style_plugin_by_thompson(adv, q_ctx, src_id);
                }
            }
            
            if (adrest_item.status() != 0) {
                CWARNING_LOG("adrest SeekAdInfoResSetItem index[%u] res_items status[%u] is not 0",
                        adrest_idx, adrest_item.status());
                continue;
            }

            uint32_t newstyle_size = adrest_item.nst_items_size();
            std::set<uint32_t> newstyle_mt_id_dedup_set;//做一个new_style_mt_id维度的去重
            for (uint32_t newstyle_idx = 0; newstyle_idx < newstyle_size; newstyle_idx++) {
                const feed::SeekNewStyleResItem& newstyle_item = adrest_item.nst_items(newstyle_idx);
                CDEBUG_LOG("newstyle_item[%s]", newstyle_item.ShortDebugString().c_str());
                adrest_newstyle_info_t newstyle_info;
                newstyle_info.newstyle_id = newstyle_item.mt_id();
                newstyle_info.plug_type = newstyle_item.plug_type();
                newstyle_info.json_id = newstyle_item.json_id();
                newstyle_info.mt_json = newstyle_item.json().c_str();
                newstyle_info.newstyle_id = get_mt_id_from_json_id(adv, newstyle_info.json_id);
                CDEBUG_LOG("adrest adv[%lu] get_mt_id[%u] from_json_id[%lu]",
                        adv->idea_id, newstyle_info.newstyle_id, newstyle_info.json_id);
                if (newstyle_mt_id_dedup_set.find(newstyle_info.newstyle_id) != newstyle_mt_id_dedup_set.end()) {
                    CDEBUG_LOG("adrest adv[%lu] do dedup newstyle_mt_id[%u]",
                            adv->idea_id, newstyle_info.newstyle_id);
                    continue;
                }
                newstyle_mt_id_dedup_set.insert(newstyle_info.newstyle_id);
                adv->adrest_newstyle_list.push_back(newstyle_info);
                CDEBUG_LOG("adrest adv[%lu] add newstyle[%u] json_id[%lu] mt_json[%s]",
                        adv->idea_id, newstyle_info.newstyle_id, newstyle_info.json_id,
                        newstyle_info.mt_json.c_str());

                if (g_switches_on(support_wechat_miniapp) 
                    && MINIPROG_GAME_FRONT_CARD == newstyle_info.newstyle_id) {
                    td.aspreq_data.media_support_ability |= WECHAT_RESPONSE;
                }
            }

            if (FLAGS_enable_pastore_refactor && g_switches_on(enable_pastore_refactor)
                    && (adv->is_store_refactor || adv->is_pa_refactor)) {
                CDEBUG_LOG("handle pastore adv[%llu] idea_id[%llu] in adrest",
                        adv->winfo_id, adv->idea_id);
                if (!g_switches_on(enable_pa_filter_adrest_fail)) { 
                    if (!adv->is_valid_pastore) {
                        CDEBUG_LOG("invalid pastore adv, skip");
                        continue;
                    }
                } else {
                    if (!adv->is_valid_pastore
                            && adv->filter_reason != PA_ADREST_FAILED_FLT_NUM) {
                        CDEBUG_LOG("invalid pastore adv, skip");
                        continue;
                    }
                }
                
                if (adv->is_store_refactor) {
                    pa_adrest_ctx->parse_adrest_newstyle_list(*adv);
                    
                    if (!adv->is_program_idea
                            && render_store(q_ctx, pa_adrest_ctx, *adv) != 0) {
                        CWARNING_LOG("adv[%llu] idea_id[%llu] render store failed",
                                adv->winfo_id, adv->idea_id);
                        continue;
                    }
                }

                if (FLAGS_program_idea && g_switches_on(program_idea) && adv->is_program_idea) {
                    if (parse_pastore_program_response(q_ctx, adv, adrest_item) != 0) {
                        CWARNING_LOG("adv[%llu] idea_id[%llu] parse pastore program response failed",
                                adv->winfo_id, adv->idea_id);
                        continue;
                    }
                }
            }

            // 获取程序化创意物料信息
            // 新框架的程序化创意is_program_idea字段不为1，所以这里的逻辑不会走进去
            //
            // 闪投的或者是反向流量的，is_program_idea还是1，继续执行这些逻辑
            // 新框架不会解析adrest返回的程序化创意元素（如果优化到极致，应该在adrest就不要返回，全部截断掉）
            // 跳过了这里的频控、样式过滤，全部下移到bs去做
            if (FLAGS_program_idea && g_switches_on(program_idea) && adv->is_program_idea) {
                CDEBUG_LOG("program_idea_timer is on");
                BEGIN_FUNC_TIME_TRACKER(q_ctx, "parse_program_response");
                if (TD(q_ctx).is_program_idea_srcid) { 
                    // 这里先赋值为true，推全后，直接改原函数接口
                    parse_program_response(q_ctx, adv, adrest_item, 1);
                }

                END_FUNC_TIME_TRACKER(q_ctx, "parse_program_response");
            }
            

            if (g_switches_on(auto_add_newstyle) && newstyle_size == 0) {
                const MtDesc* mt_desc = PD()->get_mt_desc_conf(adv->mt_id);
                if (mt_desc && mt_desc->auto_add_newstyle()) {
                    fill_newstylelist_by_dict(adv);
                }
            }

            bool is_newstyle_from_dict_srcid = true;
            if (PD()->global_params_conf->has_newstyle_from_dict_srcids()) {
                std::string newstyle_from_dict_srcids = PD()->global_params_conf->newstyle_from_dict_srcids();
                if (!is_src_in_config(newstyle_from_dict_srcids, src_id)) {
                    CDEBUG_LOG("src_id[%d] not match newstyle_from_dict_srcids[%s]", src_id, 
                            newstyle_from_dict_srcids.c_str());
                    is_newstyle_from_dict_srcid = false;
                }
            }
            if (adv->adrest_newstyle_list.size() > 0) {
                CDEBUG_LOG("set is_newstyle_from_dict_srcid false, because adrest_newstyle_list is not null", adv->idea_id);
                is_newstyle_from_dict_srcid = false;
            }
            
            if (g_switches_on(enable_likes_shares_exp)) {
                // check newstyle_from_dict_srcids
                if (!is_newstyle_from_dict_srcid) {
                    CDEBUG_LOG("skip likes_shares_exp for adv[%lu], because srcid not match", adv->idea_id);
                } else {
                    if (0 == append_likes_shares_combmt_exp(q_ctx, adv)) {
                        CDEBUG_LOG("user[%u] adv[%lu] success append likes shares comb mt", adv->user_id, adv->idea_id); 
                        if (g_switches_on(enable_ugc_personality_exp)) {
                            const feed::feedas::new_dict::z::UgcPersonalityDict::V* ugc_personality_res_ptr = NULL;
                            if ((ugc_personality_res_ptr = UgcPersonalityDict::seek(adv->unit_id, UNIT_ID_TYPE)) != NULL) {
                                adv->username_exp = ugc_personality_res_ptr->user_name().c_str();
                                CDEBUG_LOG("adv[%lu] set username[%s] on unitid dict", 
                                        adv->idea_id, adv->username_exp.c_str());
                                adv->portrait_exp = ugc_personality_res_ptr->user_portrait().c_str();
                                CDEBUG_LOG("user[%u] unit[%lu] adv[%lu] replace brand[%s] and portrait[%s] with ugc personality dict on unitid", 
                                        adv->user_id, adv->unit_id, adv->idea_id, adv->brand.c_str(), adv->portrait_exp.c_str());
                            } else if ((ugc_personality_res_ptr = UgcPersonalityDict::seek(adv->user_id, USER_ID_TYPE)) != NULL) {
                                adv->username_exp = ugc_personality_res_ptr->user_name().c_str();
                                CDEBUG_LOG("adv[%lu] set username[%s] on userid dict", 
                                        adv->idea_id, adv->username_exp.c_str());
                                adv->portrait_exp = ugc_personality_res_ptr->user_portrait().c_str();
                                CDEBUG_LOG("user[%u] unit[%lu] adv[%lu] replace brand[%s] and portrait[%s] with ugc personality dict on userid", 
                                        adv->user_id, adv->unit_id, adv->idea_id, adv->brand.c_str(), adv->portrait_exp.c_str());
                            } else {
                                CDEBUG_LOG("user[%u] unit[%lu] adv[%lu] not in ugc personality dict", 
                                        adv->user_id, adv->unit_id, adv->idea_id);
                            } 
                        } else {
                            CDEBUG_LOG("user[%u] unit[%lu] adv[%lu] keep brand and portrait", adv->user_id, adv->unit_id, adv->idea_id);
                        }
                    } else {
                        CDEBUG_LOG("user[%u] adv[%lu] failed append likes shares comb mt", adv->user_id, adv->idea_id);
                    }
                }
            }

            if (g_switches_on(enable_call_to_action_exp)) {
                if (!is_newstyle_from_dict_srcid) {
                    CDEBUG_LOG("skip call_to_action_exp for adv[%lu], because srcid not match", adv->idea_id);
                } else {
                    if (0 == append_call_to_action_combmt_exp(q_ctx, adv)) {
                        CDEBUG_LOG("user[%u] adv[%lu] append call_to_action comb mt success", adv->user_id, adv->idea_id);
                    } else {
                        CDEBUG_LOG("user[%u] adv[%lu] append call_to_action comb mt failed", adv->user_id, adv->idea_id);
                    }
                }
            }

            if (g_switches_on(download_mt_enlarge)) {
                const MtStrategyDesc* mt_strategy_desc = PD()->get_mt_strategy_desc("download_enlarge");
                if (mt_strategy_desc
                        && is_src_in_config(mt_strategy_desc->src_id_list(), src_id)
                        && is_mt_in_config(mt_strategy_desc->mt_id_list(), adv->mt_id)) {
                    add_download_mt_for_tuwen(adv, q_ctx);
                }
            }

            const MtStrategyDesc* mt_strategy_desc = PD()->get_mt_strategy_desc("form_prepose");
            if (mt_strategy_desc
                    && is_src_in_config(mt_strategy_desc->src_id_list(), src_id)
                    && is_mt_in_config(mt_strategy_desc->mt_id_list(), adv->mt_id)) {
                add_form_info_newstyle(adv, q_ctx);
            }

            if (g_switches_on(advanced_style_movedown)) {
                // advanced style plugin
                if (g_switches_on(advanced_style_plugin_by_thompson)) {
                    if (adv->adrest_newstyle_list.size() == 0) {
                        CDEBUG_LOG("go advanced_style_plugin_by_thompson with no newstyle_available_for_advanced_style");
                        advanced_style_plugin_by_thompson(adv, q_ctx, src_id);
                    } else {
                        CDEBUG_LOG("advanced_style_plugin_by_thompson is prefiltered");
                    }                
                }
                CDEBUG_LOG("len adrest_newstyle_list is [%u]", adv->adrest_newstyle_list.size());
                if (adv->adrest_newstyle_list.size() == 0) {
                    CDEBUG_LOG("go advanced_style_plugin with no newstyle_available_for_advanced_style");
                    advanced_style_plugin(adv, q_ctx, src_id);
                } else {
                    CDEBUG_LOG("advanced_style_plugin is prefiltered");
                }
                CDEBUG_LOG("boost the priority of advanced_style_plugin");
            } 
                        
            // 自定义互动图降级
            // 在不支持的流量上将互动图样式转换回基础样式
            // 新增互动图样式需要在配置文件 advanced_mt_info.conf 中写明支持的cmatch
            if (is_hit_advanced_style_mt(adv->mt_id) && adv->mt_id == adv->ori_mt_id) {
                CDEBUG_LOG("adv[%lu]:mt_id[%u] hit advanced style mt", adv->idea_id, adv->mt_id);
                const AdvancedMtProcessInfo* advanced_mt_info = PD()->get_advanced_mt_desc(adv->mt_id);
                if (advanced_mt_info != NULL) {
                    std::string advanced_style_srcids =
                        advanced_mt_info->srcid_list();
                    for (uint32_t i = 0; i < TD(q_ctx).aspreq_data.src_num; ++i) {
                        int tmp_src_id = TD(q_ctx).aspreq_data.src_id[i];
                        if (!is_src_in_config(advanced_style_srcids, tmp_src_id)) {
                            CDEBUG_LOG("adv[%lu]:mt_id[%u] for src_id[%u] not support for advanced style", adv->idea_id, adv->mt_id, tmp_src_id);
                            adv->advanced_style_degrade_flag = 1;
                            break;
                        }
                    }
                }
                if (advanced_mt_info != NULL && adv->advanced_style_degrade_flag != 0
                        && advanced_mt_info->has_degraded_mt_id() && advanced_mt_info->has_degraded_image_idx()) {
                    uint32_t degraded_mt_id = advanced_mt_info->degraded_mt_id();
                    uint32_t degraded_image_idx = advanced_mt_info->degraded_image_idx();
                    adv->degraded_image_idx = degraded_image_idx;

                    bsl::string degraded_mt_id_string = "";
                    degraded_mt_id_string.appendf("%u", degraded_mt_id);
                    if (hit_blacklist_mt(q_ctx, degraded_mt_id_string)) {
                        //下发的样式过滤黑名单
                        CDEBUG_LOG("degraded_mt_id[%u] hit mt blacklist", degraded_mt_id);
                        adv->advanced_style_degrade_flag = 0;
                    } else {
                        CDEBUG_LOG("adv[%lu]:mt_id[%u] degrade to degraded_mt_id[%u]", adv->idea_id, adv->mt_id, degraded_mt_id);
                        adv->mt_id = degraded_mt_id;
                        adv->advanced_style.clear();
                        adv->advanced_mt_id = 0;
                    }
                } else {
                    CDEBUG_LOG("adv[%lu]:mt_id[%u] support for advanced style", adv->idea_id, adv->mt_id);
                    adv->advanced_style_degrade_flag = 0;
                }
            }

            // zhangxiaoyi01 将style_process中的form_front_process插件迁移到此处
            if (g_switches_on(move_form_front_exp_to_adrest)) {
                const MtStrategyDesc* mt_strategy_desc = PD()->get_mt_strategy_desc("form_front_exp");
                if (mt_strategy_desc
                        && is_src_in_config(mt_strategy_desc->src_id_list(), src_id)
                        && is_mt_in_config(mt_strategy_desc->mt_id_list(), adv->mt_id)) {
                    form_front_process_exp(q_ctx, adv);
                }
            }

            // wx_game mode
            if (g_switches_on(enable_miniprog_game_mode)) {
                if (is_wx_game_qianka(adv, TD(q_ctx).aspreq_data)) {
                    adv->miniprog_game_mode = QIANKA_GAME_MODE;
                }
                else if (adv->trans_form == OCPC_XS_API &&
                    (adv->trans_type == TRANS_TYPE_LOGIN || adv->trans_type == TRANS_TYPE_PAY)) {
                    adv->miniprog_game_mode = LUODIYE_GAME_MODE;
                }
                else
                    adv->miniprog_game_mode = OTHER_GAME_MODE;
                CDEBUG_LOG("adv[%lu] hit miniprog_game_mode[%u]", adv->idea_id, adv->miniprog_game_mode);
            }
        }
    } AS_EXCEPT_CATCH(-1)
    return 0;
}

// 判断是否是互动图样式
bool AdrestProcessModule::is_hit_advanced_style_mt(uint32_t mt_id) {
    if (mt_id == ANIMATION_PIC_STYLE1 || mt_id == ANIMATION_PIC_STYLE2
            || mt_id == ANIMATION_PIC_STYLE3 || mt_id == ANIMATION_PIC_STYLE4 
            || mt_id == ANIMATION_PIC_STYLE5 || mt_id == ANIMATION_PIC_STYLE6 
            || mt_id == ANIMATION_PIC_STYLE7 || mt_id == ANIMATION_PIC_STYLE8 
            || mt_id == ANIMATION_PIC_STYLE9) {
        CDEBUG_LOG("mt_id[%u] is advanced style mt", mt_id);
        return true;
    } else {
        CDEBUG_LOG("mt_id[%u] is not advanced style mt", mt_id);
    }
    return false;
}

// 判断是否是下载样式
bool AdrestProcessModule::is_download_mt(uint32_t mt_id) {
    if (mt_id == APP_DOWNLOAD_MULTI_PIC_STYLENO || mt_id == APP_DOWNLOAD_SMALL_PIC_STYLENO
            || mt_id == APP_DOWNLOAD_LARGE_PIC_STYLENO || mt_id == APP_DOWNLOAD_BIG_PIC_VIDEO_STYLENO 
            || mt_id == SB_ERECT_VIDEO_DOWNLOAD_STYLENO || mt_id == BES_OPEN_SCREEN_VIDEO_DOWNLOAD || REWARD_BROWSE_DOWNLOAD) {
        CDEBUG_LOG("mt_id[%u] is download mt", mt_id);
        return true;
    }

    return false;
}

uint32_t AdrestProcessModule::mtid_etype_map(uint32_t mt_id) {
    if (mt_id == SB_WAP_MULTI_PIC_STYLENO || mt_id == APP_DOWNLOAD_MULTI_PIC_STYLENO) {
        CDEBUG_LOG("mt_id[%u] map etype[%u]", mt_id, PIC_SET);
        return PIC_SET;
    } else if (mt_id == SB_WAP_SINGLE_PIC_STYLENO || mt_id == APP_DOWNLOAD_SMALL_PIC_STYLENO) {
        CDEBUG_LOG("mt_id[%u] map etype[%u]", mt_id, SMALL_PIC);
        return SMALL_PIC;
    } else if (mt_id == SB_WAP_BIG_PIC_STYLENO || mt_id == APP_DOWNLOAD_LARGE_PIC_STYLENO) {
        CDEBUG_LOG("mt_id[%u] map etype[%u]", mt_id, BIG_PIC);
        return BIG_PIC;
    } else if (mt_id == SB_WAP_BIG_PIC_VIDEO_STYLENO || mt_id == APP_DOWNLOAD_BIG_PIC_VIDEO_STYLENO) {
        CDEBUG_LOG("mt_id[%u] map etype[%u]", mt_id, VIDEO_NORMAL);
        return VIDEO_NORMAL;
    } else if (mt_id == SB_ERECT_VIDEO_SYTLENO || mt_id == SB_ERECT_VIDEO_DOWNLOAD_STYLENO) {
        CDEBUG_LOG("mt_id[%u] map etype[%u]", mt_id, VIDEO_ERECT);
        return VIDEO_ERECT;
    }
    
    return 0;
}

char PROG_ELEMENT_Q_DICT[] = "prog_element_q_dict";
float get_prog_element_q(uint64_t element_id) {

    float ret_element_q = DEFAULT_ELEMENT_Q;

    feedas::dict::ProgElementQDict prog_element_q_dict;   
    if (xbuiltin::RESULT_FOUND == MDict::seek<PROG_ELEMENT_Q_DICT,
            dict::ProgElementQDict>(element_id, &prog_element_q_dict)){
        ret_element_q = prog_element_q_dict.element_q();
    }
    CDEBUG_LOG("element_id[%lu] get element_q[%f]",
            element_id, ret_element_q);

    return ret_element_q; 
}


int AdrestProcessModule::parse_program_response(
        QueryContext* q_ctx,
        advt_data_t* adv,
        const feed::SeekAdInfoResSetItem& adrest_item,
        bool is_program_select_material_srcid) {

    CHECK_STAT(q_ctx != NULL && adv != NULL, -1, "invalid q_ctx | adv");
    ThreadData& td = TD(q_ctx);
    int src_id = td.aspreq_data.src_id[0];

    if (!g_switches_on(ocpc_reshow_prepos)) {
        adv->need_reshow = false;
    }

    uint32_t element_size = adrest_item.element_item_size();

    // 元素信息来源有两个：
    // 1.请求adrest得到的结果
    // 2.pamxier返回的闪投程序化创意,在此merge进行后续优选
    for (uint32_t elem_idx = 0; elem_idx < element_size; ++elem_idx) {

        if (g_switches_on(program_ideaid_blacklist)) {
            if ((ProgBlackList::seek(adv->idea_id)) != NULL) {
                CDEBUG_LOG("the ideaid:%lu, in PROG_BLACKLIST_DICT dict, break",
                        adv->idea_id);
                break;
            }
            CDEBUG_LOG("the ideaid:%lu, not in PROG_BLACKLIST_DICT dict, continue",
                    adv->idea_id);
        }

        const feed::ProgramElementResItem& program_item =
            adrest_item.element_item(elem_idx);
        
        // 针对架构融合广告跳过这里的解析程序化创意逻辑
        if (!(FLAGS_enable_pastore_refactor 
                    && g_switches_on(enable_pastore_refactor))
                || (!adv->is_pa_refactor && !adv->is_store_refactor)) {
            // 此处只是进行了封装，没有改动逻辑
            parse_program_element(q_ctx, adv, program_item, is_program_select_material_srcid);
        }
    }

    //解析当前adv的黑名单组合
    if (g_switches_on(blk_comb_filter)) {
        uint32_t blk_comb_size = adrest_item.program_black_comb_key_size();
        std::string comb_key = "";
        for (uint32_t comb_idx = 0; comb_idx < blk_comb_size; ++comb_idx) {
            comb_key = adrest_item.program_black_comb_key(comb_idx).c_str();
            adv->program_blk_comb_set.insert(comb_key);
            CDEBUG_LOG("blk comb[%s] has been inserted", comb_key.c_str());
        }
        ubmonitor::monitor_record_general_value(q_ctx, adv->program_blk_comb_set.size() * 1.0, 
                "prog_blk_comb_set_size", "program_idea");
        CDEBUG_LOG("cur adv prog_blk_comb_set size[%u]", adv->program_blk_comb_set.size());
    }

    for (uint32_t idx = 0; idx < adv->ori_pa_program_list.size(); idx++) {
        if ((ProgBlackList::seek(adv->idea_id)) != NULL) {
            CDEBUG_LOG("the ideaid:%lu, in PROG_BLACKLIST_DICT dict, break",
                        adv->idea_id);
            break;
        }
        CDEBUG_LOG("the ideaid:%lu, not in PROG_BLACKLIST_DICT dict, continue",
                    adv->idea_id);

        const feed::ProgramElementResItem& program_item = adv->ori_pa_program_list[idx];
        parse_program_element(q_ctx, adv, program_item, is_program_select_material_srcid);
    }

    if (g_switches_on(program_funnel_update)) {
        ubmonitor::monitor_record_general_value(q_ctx, adv->program_ori_title_num * 1.0, "ori_title_num", "program_idea");
        ubmonitor::monitor_record_general_value(q_ctx, adv->program_ori_video_num * 1.0, "ori_video_num", "program_idea");
        ubmonitor::monitor_record_general_value(q_ctx, adv->program_ori_pic_num * 1.0, "ori_pic_num", "program_idea");
        ubmonitor::monitor_record_general_value(q_ctx, adv->program_title_freq_dedup_num * 1.0, "title_freq_dedup_num", "program_idea");
        ubmonitor::monitor_record_general_value(q_ctx, adv->program_video_freq_dedup_num * 1.0, "video_freq_dedup_num", "program_idea");
        ubmonitor::monitor_record_general_value(q_ctx, adv->program_pic_freq_dedup_num * 1.0, "pic_freq_dedup_num", "program_idea");
    }
    
    if (g_switches_on(prog_idea_filter_log)) { 
        if (adv->program_title_map.size() == 0 || adv->program_video_map.size() + adv->program_csid_map.size() == 0) {
            adv->prog_freq_filter_idea = true;
            ubmonitor::monitor_record_general_value(q_ctx, 1.0, "freq_filter_idea_num", "program_idea");        
        } else {
            ubmonitor::monitor_record_general_value(q_ctx, 0.0, "freq_filter_idea_num", "program_idea");
        }
    }

    // 获取广告物料集合
    BEGIN_FUNC_TIME_TRACKER(q_ctx, "get_material_set");
    get_material_set(q_ctx, adv);
    END_FUNC_TIME_TRACKER(q_ctx, "get_material_set");

    //物料预处理
    BEGIN_FUNC_TIME_TRACKER(q_ctx, "mt_preprocess");
    mt_preprocess(q_ctx, adv);
    END_FUNC_TIME_TRACKER(q_ctx, "mt_preprocess");
    return 0;
}

int AdrestProcessModule::parse_program_element(im::remix::QueryContext* q_ctx, 
                                               advt_data_t* adv, const feed::ProgramElementResItem &program_item, 
                                               bool& is_program_select_material_srcid) {
    ThreadData& td = TD(q_ctx);
    int src_id = td.aspreq_data.src_id[0];

    adrest_program_info_t program_info;
    program_info.element_id = program_item.element_id();
    program_info.etype = program_item.etype();
    program_info.element_sign = program_item.element_sign();

    if (g_switches_on(get_element_q)) {
        program_info.element_q = get_prog_element_q(program_info.element_id);
        CDEBUG_LOG("adv:[%lu] element_id[%lu] get q value[%f]", 
                         adv->idea_id, program_info.element_id, program_info.element_q);
    }

    if (g_switches_on(program_element_blacklist)) {
        if ((ProgBlackList::seek(program_info.element_id)) != NULL) {
            CDEBUG_LOG("the ideaid:%lu, element_id[%lu] in PROG_BLACKLIST_DICT dict, continue",
                       adv->idea_id, program_info.element_id);
            return -1;;
        }

        CDEBUG_LOG("the ideaid:%lu, element_id[%lu] not in PROG_BLACKLIST_DICT dict",
                   adv->idea_id, program_info.element_id);
    }

    if (g_switches_on(process_7to5_prog_material)) {
        adv->program_adv_material_q += PD()->get_prog_material_element_score(src_id, program_info.etype);
        CDEBUG_LOG("program adv masterial q value[%f]", adv->program_adv_material_q);
    }

    uint32_t content_size = program_item.content_size();
    if (content_size == 0) {
        CWARNING_LOG("program idea content empty");
        return -1;
    }
    for (uint32_t content_idx = 0; content_idx < content_size; ++content_idx) {
        std::string content = program_item.content(content_idx).c_str();
        if (g_switches_on(multi_frame_for_program) &&
            (program_info.etype == VIDEO_NORMAL ||
                program_info.etype == VIDEO_ERECT) &&
            content_idx == 2) {
            std::vector<std::string> frame_url_vec;
            boost::split(frame_url_vec, content, boost::is_any_of("|"));
            if (frame_url_vec.size() == 0) {
                CWARNING_LOG("program idea video frame url empty");
                continue;
            }
            content = frame_url_vec[0].c_str();
            CDEBUG_LOG("adv[%lu] set first frame[%s] as default",
                             adv->idea_id, content.c_str());
            if (g_switches_on(program_idea_support_frame)) {
                program_info.frame_url = frame_url_vec;
            }
        }
        program_info.content.push_back(content);
    }

    CDEBUG_LOG("content size[%u] for element_sign[%lu]", program_info.content.size(), program_info.element_sign);

    uint32_t pics_sign_size = program_item.pics_sign_size();
    if (g_switches_on(program_idea_video)) {
        if (program_info.etype != TITLE && 
                program_info.etype != VIDEO_NORMAL &&
                program_info.etype != VIDEO_ERECT &&
                pics_sign_size == 0) {
            CWARNING_LOG("program idea material pic sign empty");
            return -1;
        }
    } else {
        if (program_info.etype != TITLE && pics_sign_size == 0) {
            CWARNING_LOG("program idea material pic sign empty");
            return -1;
        }
    }

    for (uint32_t pics_sign_idx = 0; pics_sign_idx < pics_sign_size; ++pics_sign_idx) {
        std::string pics_sign = program_item.pics_sign(
            pics_sign_idx).c_str();
        if (g_switches_on(multi_frame_for_program) &&
                (program_info.etype == VIDEO_NORMAL ||
                program_info.etype == VIDEO_ERECT)) {
            if (g_switches_on(program_idea_support_frame)) {
                program_info.frame_sign.push_back(pics_sign);
                CDEBUG_LOG("adv[%lu] add frame pic_sign[%s] in program_info",
                                 adv->idea_id, pics_sign.c_str());
            }
        } else {
            program_info.pics_sign.push_back(pics_sign);
        }
    }

    uint32_t csid_size = program_item.pic_csid_size();
    if (g_switches_on(program_idea_video)) {
        if (program_info.etype != TITLE &&
                program_info.etype != VIDEO_NORMAL &&
                program_info.etype != VIDEO_ERECT &&
                csid_size == 0) {
            CWARNING_LOG("program idea material pic csid empty");
            return -1;
        }
    } else {
        if (program_info.etype != TITLE && csid_size == 0) {
            CWARNING_LOG("program idea material pic csid empty");
            return -1;
        }
    }
    bsl::string pic_csid_buf = "";
    bsl::string pic_csid_buf_imageq = "";
    for (uint32_t csid_idx = 0; csid_idx < csid_size; ++csid_idx) {
        std::string pic_csid = program_item.pic_csid(csid_idx).c_str();
        if (g_switches_on(multi_frame_for_program) &&
            (program_info.etype == VIDEO_NORMAL ||
                program_info.etype == VIDEO_ERECT)) {
            if (g_switches_on(program_idea_support_frame)){
                program_info.frame_csid.push_back(pic_csid);
                CDEBUG_LOG("adv[%lu] add frame pic_csid[%s] in program_info",
                                 adv->idea_id, pic_csid.c_str());
            }
        } else {
            if (csid_idx != 0) {
                pic_csid_buf.appendf("%s", "%");
                pic_csid_buf_imageq.appendf("%s", "#");
            }
            pic_csid_buf_imageq.appendf("%s", pic_csid.c_str());
            pic_csid_buf.appendf("%s", pic_csid.c_str());
            program_info.pic_csid.push_back(pic_csid);
        }
    }

    if (program_info.etype == TITLE) {
        if (g_switches_on(program_funnel_update)) {
            adv->program_ori_title_num += 1;
        }
        // 为了优化性能在此进行标题频控
        if (title_dedup(q_ctx, program_info.element_sign)) {
			if (g_switches_on(program_funnel_update)) {
                adv->program_title_freq_dedup_num += 1;
            }	
            return -1;    
        }
        adv->program_title_map[program_info.element_sign] = program_info;
        if (g_switches_on(add_program_notice_log)) {
            adv->adrest_res_title_ele_num += 1;
        }
    } else if (g_switches_on(program_idea_video) && 
                    (program_info.etype == VIDEO_NORMAL ||
                    program_info.etype == VIDEO_ERECT)) {
        if (g_switches_on(program_funnel_update)) {
            adv->program_ori_video_num += 1;
        }
        // 为了优化性能在此进行视频频控
        if (g_switches_on(program_per_vedio_dedup) && 
            video_dedup(q_ctx, program_info.element_sign)) {
            if (g_switches_on(program_funnel_update)) {
                adv->program_video_freq_dedup_num += 1;
            }
            return -1;    
        }

        adv->program_video_map[program_info.element_sign] = program_info;
        if (g_switches_on(add_program_notice_log)) {
            adv->adrest_res_pic_ele_num += 1;
        }
        CDEBUG_LOG("element_sign[%lu] content size[%u]", program_info.element_sign, program_info.content.size());
    } else {
		if (g_switches_on(program_funnel_update)) {
            adv->program_ori_pic_num += 1;
        }
        std::string pic_csid_str = pic_csid_buf.c_str();
        std::string pic_sign_mtq_str = pic_csid_buf_imageq.c_str();
        program_info.pic_sign_mtq = pic_sign_mtq_str;
        if (g_switches_on(save_pic_csid_key)) {
            program_info.pic_csid_key = pic_csid_buf.c_str();
            CDEBUG_LOG("adv[%lu] add pic_csid_buf[%s] in program_info",
                             adv->idea_id, pic_csid_buf.c_str());
        }
        // 为了优化性能在此进行图片频控
        if (g_switches_on(program_per_pic_dedup) && 
            program_csid_set_dedup(program_info.pic_csid, q_ctx)) {
			if (g_switches_on(program_funnel_update)) {
                adv->program_pic_freq_dedup_num += 1;
            }
            return -1;    
        }
        adv->program_csid_map[pic_csid_str] = program_info;
        if (g_switches_on(add_program_notice_log)) {
            adv->adrest_res_pic_ele_num += 1;
        }
    }
    CDEBUG_LOG("adv[%lu] element[%lu] etype[%u] sign[%lu]",
                     adv->idea_id, program_info.element_id,
                     program_info.etype, program_info.element_sign);
    return 0;
}

// 对广告物料做预处理
void AdrestProcessModule::mt_preprocess(
        QueryContext* q_ctx,
        advt_data_t* adv) {
    if (adv == NULL || q_ctx == NULL) {
        return;
    }

    // 样式过滤
    BEGIN_FUNC_TIME_TRACKER(q_ctx, "prog_mt_filter");
    prog_mt_filter(q_ctx, adv);
    END_FUNC_TIME_TRACKER(q_ctx, "prog_mt_filter");
    
    //视频时长过滤
    if (g_switches_on(program_video_length_filter)) {
        video_length_filter(q_ctx, adv); 
    }

    return;
}

bool csid_compare(const std::string& csid1, const std::string& csid2) {
    if (csid1.empty() || csid2.empty()) {
        CDEBUG_LOG("invalid parameters!");
        return false;
    }
    uint64_t csid1_64 = csid_to_uint64(csid1);
    uint64_t csid2_64 = csid_to_uint64(csid2);
    if (csid1_64 < csid2_64) {
        return true;
    }

    return false;
}

// 建筑大师
int AdrestProcessModule::judge_architecture_master_strategy(
        QueryContext* q_ctx) {
    CHECK_STAT(q_ctx != NULL, -1, "adv | q_ctx is NULL!");
    // 流量控制
    ThreadData& td = TD(q_ctx);
    std::vector<int> valid_srcids;
    bool is_architecture_master_srcid = false;
    if (PD()->global_params_conf->has_architecture_master_srcids()) {
        std::string architecture_master_srcids =
            PD()->global_params_conf->architecture_master_srcids();
        aspreq_data_t& aspreq_data = td.aspreq_data;
        for (uint32_t i = 0; i < aspreq_data.src_num; ++i) {
            int src_id = aspreq_data.src_id[i];
            if (is_src_in_config(architecture_master_srcids, src_id)) {
                is_architecture_master_srcid = true;
                valid_srcids.push_back(src_id);
            }
        }
    }
    if (!is_architecture_master_srcid) {
        CDEBUG_LOG("no need for architecture master");
        return 0;
    }
    
    // 策略控制
    bsl::string architecture_strategies;
    for (uint32_t i = 0; i < valid_srcids.size(); ++i) {
        int valid_srcid = valid_srcids[i];
        const ProgSrcInfo* prog_src_info = PD()->get_prog_src_info(valid_srcid);
        if (prog_src_info != NULL) {
            if (prog_src_info->has_architecture_strategies()) {
                std::string architecture_strategy = prog_src_info->architecture_strategies(); 
                if (i != 0) {
                    architecture_strategies.appendf("%s", ",");
                }
                architecture_strategies.appendf("%s", architecture_strategy.c_str());
                CDEBUG_LOG("program idea srcid[%d] architecture master support strategies[%s]", valid_srcid, architecture_strategy.c_str());
            }
        }
    }

    td.support_architecture_strategies = architecture_strategies.c_str();
    return 0;
}
bool AdrestProcessModule::is_available_arch_strategy(
        advt_data_t* adv,
        arch_master_info_t& arch_master_info) {
    CHECK_STAT(adv != NULL, -1, "adv is NULL!");
    //校验idea_open_flag 
    CDEBUG_LOG("adv[%lu] idea_open_flag[%lu] architecture_master strategy[%lu]",
                adv->idea_id, adv->idea_open_flag, arch_master_info.strategy);
    if (arch_master_info.strategy == ARCHI_BIG_2_VIDEO_NORMAL && !(adv->idea_open_flag & PIC_TO_VIDEO_OPEN)) {
        CDEBUG_LOG("adv[%lu] idea_open_flag[%lu] architecture_master ARCHI_BIG_2_VIDEO_NORMAL not open",
                adv->idea_id, adv->idea_open_flag);
        adv->prog_arch_maste_user_close_num += 1;            
        return false;
    }
    //判断原始物料是否存在
    //原始csid video_sign都为空,不合法
    if (arch_master_info.source_csid.size() == 0 && arch_master_info.source_video_sign == 0) {
        CDEBUG_LOG("adv[%lu] architecture_master strategy[%lu] source_csid and source_video_sign is empty",
            adv->idea_id, arch_master_info.strategy);
        return false;
    }
    //判断原始图片是否存在
    if (arch_master_info.source_csid.size() != 0) {
        for (int csid_iter = 0; csid_iter < arch_master_info.source_csid.size(); csid_iter++) {
            std::string& csid = arch_master_info.source_csid[csid_iter]; 
            if (adv->program_csid_map.find(csid) == adv->program_csid_map.end()) {
                CDEBUG_LOG("adv[%lu] architecture_master strategy[%lu] source_csid[%s] is not alive",
                        adv->idea_id, arch_master_info.strategy, csid.c_str());
                return false;
            }
        }
    }
    //判断原始视频是否存在
    if (arch_master_info.source_video_sign != 0) {
        uint64_t video_sign = arch_master_info.source_video_sign;
        if (adv->program_video_map.find(video_sign) == adv->program_video_map.end()) {
            CDEBUG_LOG("adv[%lu] architecture_master strategy[%lu] source_video_sign[%lu] is not alive",
                    adv->idea_id, arch_master_info.strategy, video_sign);
            return false;
        }
    }
    
    CDEBUG_LOG("adv[%lu] architecture_master strategy[%lu] is available", 
            adv->idea_id, arch_master_info.strategy);
    return true;
}

int AdrestProcessModule::insert_arch_element(
        QueryContext* q_ctx, 
        advt_data_t* adv,
        arch_master_info_t& arch_master_info) {
    CHECK_STAT(adv != NULL, -1, "adv is NULL!");
    ThreadData& td = TD(q_ctx); 
    adv->prog_arch_master_tot_search_num += 1;
    //准备基本信息
    std::vector<std::string>& url_vec = arch_master_info.target_cisd_url;
    std::vector<std::string>& csid_vec = arch_master_info.target_csid;
    std::vector<std::string> extra_content_vec;
    
    extra_content_vec.push_back(arch_master_info.target_element_id);
    extra_content_vec.push_back(arch_master_info.target_video_url);
    extra_content_vec.push_back(arch_master_info.target_video_id);
    extra_content_vec.push_back(arch_master_info.duriatuon);
    // 构造新物料信息 new_pinfo
    adrest_program_info_t new_pinfo;
    new_pinfo.etype = arch_master_info.target_etype;
    new_pinfo.archi_tag = arch_master_info.strategy;
    new_pinfo.pic_video_mt_id = get_mt_from_etype(adv->is_program_download_mt, arch_master_info.target_etype);
    new_pinfo.element_sign = arch_master_info.target_element_sign;
    //尺寸信息
    new_pinfo.high = arch_master_info.high;
    new_pinfo.width = arch_master_info.width;
    
    if (is_video_mtid(new_pinfo.pic_video_mt_id)) {
        int ret = new_element_assign_video_info(adv, url_vec, csid_vec, 
                extra_content_vec, new_pinfo);
        if (ret < 0) {
            adv->prog_arch_master_transfer_error_num += 1;
            return -1;
        }
        // 视频频控
        if (video_dedup(q_ctx, new_pinfo.element_sign)) {
            adv->prog_arch_master_video_freq_dedup_num += 1;
            return 0;
        }
        // video_sign查重
        if (adv->program_video_map.find(new_pinfo.element_sign) != adv->program_video_map.end()) {
            CDEBUG_LOG("video_sign_key[%lu] is already in program_video_map", 
                    new_pinfo.element_sign);
            return 0;
        }
    } else {
        int ret = new_element_assign_pic_info(adv, url_vec, csid_vec, 
                extra_content_vec, new_pinfo);
        if (ret < 0) {
            adv->prog_arch_master_transfer_error_num += 1;
            return -1;
        }
        // 图片频控
        if (program_csid_set_dedup(new_pinfo.pic_csid, q_ctx)) {
            adv->prog_arch_master_pic_freq_dedup_num += 1;
            return 0;
        }
        // csid查重
        if (adv->program_csid_map.find(new_pinfo.pic_csid_key) != adv->program_csid_map.end()) {
            CDEBUG_LOG("csid_key[%s] is already in program_csid_map", 
                    new_pinfo.pic_csid_key.c_str());
            return 0;
        }
    }
    std::string csid = new_pinfo.pic_csid_key;
    uint64_t ele_sign = new_pinfo.element_sign;
    // 增加新物料元素（后续在此switch下增加新支持的目标转置样式） 
    switch (new_pinfo.etype) {
        case SMALL_PIC:
            adv->program_csid_map[csid] = new_pinfo;
            adv->universe_small_pic_vec.push_back(csid);
            adv->prog_arch_master_insert_small_pic_num += 1;
            break;
        case BIG_PIC:
            adv->program_csid_map[csid] = new_pinfo;
            adv->universe_big_pic_vec.push_back(csid);
            adv->prog_arch_master_insert_big_pic_num += 1;
            break;
        case MULTI_PIC:
            adv->program_csid_map[csid] = new_pinfo;
            adv->universe_multi_pic_vec.push_back(csid);
            adv->prog_arch_master_insert_multi_pic_num += 1;
            break;
        case VIDEO_NORMAL:
            adv->program_video_map[ele_sign] = new_pinfo;
            adv->universe_landscape_video_vec.push_back(ele_sign);
            adv->prog_arch_master_insert_video_normal_num += 1;
            break;
        case VIDEO_ERECT:
            adv->program_video_map[ele_sign] = new_pinfo;
            adv->universe_portrate_video_vec.push_back(ele_sign);
            adv->prog_arch_master_insert_video_erect_num += 1;
            break;
        default:
            // 互动图高级样式
            if (new_pinfo.etype == ANIMATION_PIC1 || new_pinfo.etype == ANIMATION_PIC2 || new_pinfo.etype == ANIMATION_PIC3) {
                // TODO: 互动图样式在此扩展
                adv->prog_arch_master_insert_animation_pic_num += 1;
            } else {
                adv->prog_arch_master_not_support_etype_num += 1;
                CDEBUG_LOG("archi change to etype[%d] is not supported yet", new_pinfo.etype);
            }
            break; 
    }
    CDEBUG_LOG("ideaid[%lu] insert new ele with sign[%lu] csid[%s] tag[%d] mtid[%u]",
            adv->idea_id, ele_sign, csid.c_str(), arch_master_info.strategy, new_pinfo.pic_video_mt_id);

    return 0;    
}

int AdrestProcessModule::architecture_master(
        QueryContext* q_ctx,
        advt_data_t* adv) {
    CHECK_STAT(adv != NULL && q_ctx != NULL, -1, "adv | q_ctx is NULL!");
    ThreadData& td = TD(q_ctx);

    // 处理策略
    std::string support_architecture_strategies = td.support_architecture_strategies;
    CDEBUG_LOG("adv[%lu] architecture_master support strategy[%s]",
            adv->idea_id, support_architecture_strategies.c_str());
    if (!support_architecture_strategies.empty()) {
        // 小图转三图 (放在转置小图前面)
        if (is_src_in_config(support_architecture_strategies, ARCHI_SMALL_2_MULTI)) {
            uint32_t small_pic_num = adv->universe_small_pic_vec.size();
            bsl::string pic_url_buf = "";
            std::sort(adv->universe_small_pic_vec.begin(), adv->universe_small_pic_vec.end(), csid_compare);
            for (int i = 0; i < small_pic_num; ++i) {
                for (int j = i + 1; j < small_pic_num; ++j) {
                    for (int k = j + 1; k < small_pic_num; ++k) {
                        std::string ori_csid1 = adv->universe_small_pic_vec[i];
                        std::string ori_csid2 = adv->universe_small_pic_vec[j];
                        std::string ori_csid3 = adv->universe_small_pic_vec[k];
                        if (adv->program_csid_map.find(ori_csid1) == adv->program_csid_map.end()
                         || adv->program_csid_map.find(ori_csid2) == adv->program_csid_map.end()
                         || adv->program_csid_map.find(ori_csid3) == adv->program_csid_map.end()) {
                            continue;
                        }
                        adrest_program_info_t& pinfo1 = adv->program_csid_map[ori_csid1];
                        adrest_program_info_t& pinfo2 = adv->program_csid_map[ori_csid2];
                        adrest_program_info_t& pinfo3 = adv->program_csid_map[ori_csid3];
                        if (pinfo1.content.size() < 1 || pinfo2.content.size() < 1 || pinfo3.content.size() < 1) {
                            continue;
                        }
                        if (pinfo1.archi_tag > 0 || pinfo2.archi_tag > 0 || pinfo3.archi_tag > 0) {
                            // 不对建筑大师填加物料进行二次转置
                            continue;
                        }
                        bsl::string url1 = pinfo1.content[0].c_str();
                        bsl::string url2 = pinfo2.content[0].c_str();
                        bsl::string url3 = pinfo3.content[0].c_str();
                        pic_url_buf.clear();
                        pic_url_buf.appendf("%s%s%s", url1.c_str(), url2.c_str(), url3.c_str());

                        uint32_t sign_tmp[2];
                        creat_sign_fs64((char*)pic_url_buf.c_str(), pic_url_buf.length(), &sign_tmp[0], &sign_tmp[1]);
                        uint64_t ele_sign = ((uint64_t)sign_tmp[0] << 32) | sign_tmp[1];
                        CDEBUG_LOG("adv[%lu] archi_small_2_multi pic_url_buf[%s] ele_sign[%lu]",
                                adv->idea_id,pic_url_buf.c_str(), ele_sign);
                        adrest_program_info_t tmp_pinfo;
                        tmp_pinfo.element_sign = ele_sign;
                        insert_new_element(q_ctx, adv, tmp_pinfo, ARCHI_SMALL_2_MULTI, MULTI_PIC);
                    }
                }
            }
        }
        // 三图（套图）转小图
        if (is_src_in_config(support_architecture_strategies, ARCHI_PIC_SET_2_SMALL)) {
            uint32_t pic_set_num = adv->universe_set_pic_vec.size();
            for (uint32_t i = 0; i < pic_set_num; ++i) {
                std::string ori_csid = adv->universe_set_pic_vec[i];
                if (adv->program_csid_map.find(ori_csid.c_str()) == adv->program_csid_map.end()) {
                    continue;
                }
                adrest_program_info_t& pinfo = adv->program_csid_map[ori_csid.c_str()];
                if (pinfo.archi_tag > 0) { // 不对建筑大师填加物料进行二次转置
                    continue;
                }
                insert_new_element(q_ctx, adv, pinfo, ARCHI_PIC_SET_2_SMALL, SMALL_PIC);        
            }
        }
        // 三图（套图）转大图
        if (is_src_in_config(support_architecture_strategies, ARCHI_PIC_SET_2_BIG)) {
            uint32_t pic_set_num = adv->universe_set_pic_vec.size();
            for (uint32_t i = 0; i < pic_set_num; ++i) {
                std::string ori_csid = adv->universe_set_pic_vec[i];
                if (adv->program_csid_map.find(ori_csid.c_str()) == adv->program_csid_map.end()) {
                    continue;
                }
                adrest_program_info_t& pinfo = adv->program_csid_map[ori_csid.c_str()];
                if (pinfo.archi_tag > 0) { // 不对建筑大师填加物料进行二次转置
                    continue;
                }
                insert_new_element(q_ctx, adv, pinfo, ARCHI_PIC_SET_2_BIG, BIG_PIC);        
            }
        }
        // 小图转大图
        if (is_src_in_config(support_architecture_strategies, ARCHI_SMALL_2_BIG)) {
            uint32_t smallpic_num = adv->universe_small_pic_vec.size();
            for (uint32_t i = 0; i < smallpic_num; ++i) {
                std::string ori_csid = adv->universe_small_pic_vec[i];
                if (adv->program_csid_map.find(ori_csid.c_str()) == adv->program_csid_map.end()) {
                    continue;
                }
                adrest_program_info_t& pinfo = adv->program_csid_map[ori_csid.c_str()];
                if (pinfo.archi_tag > 0) { // 不对建筑大师填加物料进行二次转置
                    continue;
                }
                insert_new_element(q_ctx, adv, pinfo, ARCHI_SMALL_2_BIG, BIG_PIC);
            }
        }
        // 大图转小图
        if (is_src_in_config(support_architecture_strategies, ARCHI_BIG_2_SMALL)) {
            uint32_t bigpic_num = adv->universe_big_pic_vec.size();
            for (uint32_t i = 0; i < bigpic_num; ++i) {
                std::string ori_csid = adv->universe_big_pic_vec[i];
                if (adv->program_csid_map.find(ori_csid.c_str()) == adv->program_csid_map.end()) {
                    continue;
                }
                adrest_program_info_t& pinfo = adv->program_csid_map[ori_csid.c_str()];
                if (pinfo.archi_tag > 0) { // 不对建筑大师填加物料进行二次转置
                    continue;
                }
                insert_new_element(q_ctx, adv, pinfo, ARCHI_BIG_2_SMALL, SMALL_PIC);        
            }
        }
        // (横版)视频转大图
        if (is_src_in_config(support_architecture_strategies, ARCHI_VIDEO_2_BIG)) {
            uint32_t video_num = adv->universe_landscape_video_vec.size();
            for (uint32_t i = 0; i < video_num; ++i) {
                uint64_t video_sign = adv->universe_landscape_video_vec[i];
                if (adv->program_video_map.find(video_sign) == adv->program_video_map.end()) {
                    continue;
                }
                adrest_program_info_t& pinfo = adv->program_video_map[video_sign];
                if (pinfo.archi_tag > 0) { // 不对建筑大师填加物料进行二次转置
                    continue;
                }
                insert_new_element(q_ctx, adv, pinfo, ARCHI_VIDEO_2_BIG, BIG_PIC);
            }
        }
        // 大图转（横版）视频
        if (is_src_in_config(support_architecture_strategies, ARCHI_BIG_2_VIDEO_NORMAL)) {
            uint32_t bigpic_num = adv->universe_big_pic_vec.size();
            for (uint32_t i = 0; i < bigpic_num; ++i) {
                std::string ori_csid = adv->universe_big_pic_vec[i];
                if (adv->program_csid_map.find(ori_csid.c_str()) == adv->program_csid_map.end()) {
                    continue;
                }
                adrest_program_info_t& pinfo = adv->program_csid_map[ori_csid.c_str()];
                if (pinfo.archi_tag > 0) { // 不对建筑大师填加物料进行二次转置
                    continue;
                }
                insert_new_element(q_ctx, adv, pinfo, ARCHI_BIG_2_VIDEO_NORMAL, VIDEO_NORMAL);        
            }
        }
        // 互动图转大图
        if (is_src_in_config(support_architecture_strategies, ARCHI_ANIMATION_2_BIG)) {
            std::map<uint32_t, std::vector<std::string> >::iterator map_iter = adv->universe_pic_vec_map.begin();
            for (; map_iter != adv->universe_pic_vec_map.end(); ++map_iter) {
                for (int i = 0; i < map_iter->second.size(); ++i) {
                    std::string ori_csid = map_iter->second[i].c_str();
                    if (adv->program_csid_map.find(ori_csid) == adv->program_csid_map.end()) {
                        continue;
                    }
                    adrest_program_info_t& pinfo = adv->program_csid_map[ori_csid.c_str()];
                    if (pinfo.archi_tag > 0) { // 不对建筑大师填加物料进行二次转置
                        continue;
                    }
                    insert_new_element(q_ctx, adv, pinfo, ARCHI_ANIMATION_2_BIG, BIG_PIC);
                }
            }
        }
            
        if (g_switches_on(program_architecture_master_v2)) {
            // 拼图
            if (is_src_in_config(support_architecture_strategies, ARCHI_COMBINE)) {
                uint32_t bigpic_num = adv->universe_big_pic_vec.size();
                for (uint32_t i = 0; i < bigpic_num; ++i) {
                    std::string ori_csid = adv->universe_big_pic_vec[i];
                    if (adv->program_csid_map.find(ori_csid.c_str()) == adv->program_csid_map.end()) {
                        continue;
                    }
                    adrest_program_info_t& pinfo = adv->program_csid_map[ori_csid.c_str()];
                    if (pinfo.archi_tag > 0) { // 不对建筑大师填加物料进行二次转置
                        continue;
                    }
                    insert_new_element(q_ctx, adv, pinfo, ARCHI_COMBINE, BIG_PIC);        
                }
            }
        }
        
        // TODO:在此往后继续扩展样式
    }

    ubmonitor::monitor_record_general_value(q_ctx, adv->prog_arch_master_tot_search_num * 1.0, "archi_tot_ele_find_num", "program_idea");
    ubmonitor::monitor_record_general_value(q_ctx, adv->prog_arch_master_insert_small_pic_num * 1.0, "archi_pic_sig_num", "program_idea");
    ubmonitor::monitor_record_general_value(q_ctx, adv->prog_arch_master_insert_big_pic_num * 1.0, "archi_pic_big_num", "program_idea");
    ubmonitor::monitor_record_general_value(q_ctx, adv->prog_arch_master_insert_multi_pic_num * 1.0, "archi_pic_multi_num", "program_idea");
    ubmonitor::monitor_record_general_value(q_ctx, adv->prog_arch_master_insert_video_normal_num * 1.0, "archi_video_normal_num", "program_idea");
    ubmonitor::monitor_record_general_value(q_ctx, adv->prog_arch_master_insert_video_erect_num * 1.0, "archi_video_erect_num", "program_idea");
    ubmonitor::monitor_record_general_value(q_ctx, adv->prog_arch_master_insert_animation_pic_num * 1.0, "archi_pic_animation_num", "program_idea");
    ubmonitor::monitor_record_general_value(q_ctx, adv->prog_arch_master_not_support_etype_num * 1.0, "archi_error_etype_num", "program_idea");
    ubmonitor::monitor_record_general_value(q_ctx, adv->prog_arch_master_transfer_error_num * 1.0, "archi_transfer_error_num", "program_idea");
    ubmonitor::monitor_record_general_value(q_ctx, adv->prog_arch_master_pic_freq_dedup_num * 1.0, "archi_pic_freq_num", "program_idea");
    ubmonitor::monitor_record_general_value(q_ctx, adv->prog_arch_master_video_freq_dedup_num * 1.0, "archi_video_freq_num", "program_idea");
    return 0;
}

// 建筑大师_图片类新物料赋值
int AdrestProcessModule::new_element_assign_pic_info(
        advt_data_t* adv,
        std::vector<std::string>& url_vec,
        std::vector<std::string>& csid_vec,
        std::vector<std::string>& extra_content_vec,
        adrest_program_info_t& new_pinfo) {
    CHECK_STAT(adv != NULL, -1, "adv is NULL!");
    if (url_vec.size() != csid_vec.size() || url_vec.size() < 1) {
        CWARNING_LOG("program architecture size not match: url_vec_size[%d], csid_vec_size[%d]",
                url_vec.size(), csid_vec.size());
        return -1;
    }
    if (extra_content_vec.size() < 1) {
        // 图文extra_content值: element_id
        CWARNING_LOG("program architecture pic: extra_content_vec size[%d]",
                extra_content_vec.size());
        return -1;
    }

    std::string ele_id_str = extra_content_vec[0];
    bsl::string pic_csid_buf = "";
    bsl::string pic_csid_buf_imageq = "";
    bsl::string pic_url_buf = "";
    for (uint32_t i = 0; i < url_vec.size() && i < csid_vec.size(); ++i) {
        std::string url = url_vec[i];
        std::string csid = csid_vec[i];

        new_pinfo.pic_csid.push_back(csid); // 图片csid
        new_pinfo.content.push_back(url);   // 图片url
        new_pinfo.pics_sign.push_back(csid); // 用csid填充，保持与csid数量一致，与实际bs下发的sign内容不一致
        if (i != 0) {
            pic_csid_buf.appendf("%s", "%");
            pic_csid_buf_imageq.appendf("%s", "#");
        }
        pic_csid_buf.appendf("%s", csid.c_str());
        pic_csid_buf_imageq.appendf("%s", csid.c_str());
        pic_url_buf.appendf("%s", url.c_str());
    }
    new_pinfo.pic_sign_mtq = pic_csid_buf_imageq.c_str();
    new_pinfo.pic_csid_key = pic_csid_buf.c_str();
    try {
        // 从词表中取element_id（离线生成）
        new_pinfo.element_id = boost::lexical_cast<uint64_t>(ele_id_str.c_str());
    } catch (...) {
        CWARNING_LOG("convert element_id[%s] to uint64 error", ele_id_str.c_str());
        return -1;
    }

    CDEBUG_LOG("archi_master adv[%lu] assign_pic_info pic_sign_mtq[%s],pic_csid_key[%s],"\
            "pic_url[%s],ele_sign[%lu],ele_id[%lu]", 
            adv->idea_id, new_pinfo.pic_sign_mtq.c_str(), new_pinfo.pic_csid_key.c_str(), 
            pic_url_buf.c_str(), new_pinfo.element_sign, new_pinfo.element_id);
    return 0;
} 

// 建筑大师_视频类新物料赋值
int AdrestProcessModule::new_element_assign_video_info(
        advt_data_t* adv,
        std::vector<std::string>& url_vec,
        std::vector<std::string>& csid_vec,
        std::vector<std::string>& extra_content_vec,
        adrest_program_info_t& new_pinfo) {
    CHECK_STAT(adv != NULL, -1, "adv is NULL!");
    if (url_vec.size() != csid_vec.size() || url_vec.size() < 1) {
        CWARNING_LOG("program architecture size not match: url_vec_size[%d], csid_vec_size[%d]",
                url_vec.size(), csid_vec.size());
        return -1;
    }
    if (extra_content_vec.size() < 4) {
        // 视频extra_content值: element_id | video_url | video_id | duration
        CWARNING_LOG("program architecture video: extra_content_vec size[%d]",
                extra_content_vec.size());
        return -1;
    }
    
    std::string ele_id_str = extra_content_vec[0];
    std::string video_url = extra_content_vec[1];
    std::string video_id = extra_content_vec[2];
    std::string duration = extra_content_vec[3];
    for (uint32_t i = 0; i < url_vec.size() && i < csid_vec.size(); ++i) {
        std::string url = url_vec[i];
        std::string csid = csid_vec[i];

        new_pinfo.frame_csid.push_back(csid);    // 视频封面帧csid
        new_pinfo.frame_url.push_back(url);      // 视频封面帧url
        new_pinfo.frame_sign.push_back(csid); // 用csid填充，保持与视频帧csid数量一致，与实际bs下发的sign内容不一致
    }
    try {
        // 从词表中取element_id（离线生成）
        new_pinfo.element_id = boost::lexical_cast<uint64_t>(ele_id_str.c_str());
    } catch (...) {
        CWARNING_LOG("convert element_id[%s] to uint64 error", ele_id_str.c_str());
        return -1;
    }
    new_pinfo.content.push_back(video_url);
    new_pinfo.content.push_back(video_id);
    new_pinfo.content.push_back(new_pinfo.frame_url[0].c_str()); // 默认用第一张图片作为封面帧
    new_pinfo.content.push_back(duration);

    CDEBUG_LOG("archi_master adv[%lu] assign_video_info frame_csid[%s],frame_url[%s],ele_sign[%lu],"\
            "ele_id[%lu],video_url[%s],video_id[%s],duration[%s]", 
            adv->idea_id, new_pinfo.frame_csid[0].c_str(), new_pinfo.frame_url[0].c_str(), new_pinfo.element_sign, 
            new_pinfo.element_id, video_url.c_str(), video_id.c_str(), duration.c_str());
    return 0;
}

// 建筑大师_插入新物料
char ARCHITECTURE_MASTER_DICT[] = "architecture_master_dict";
int AdrestProcessModule::insert_new_element(
        QueryContext* q_ctx, 
        advt_data_t* adv,
        adrest_program_info_t pinfo,
        uint32_t archi_strategy,
        uint32_t etype) {
    CHECK_STAT(adv != NULL && q_ctx != NULL, -1, "adv | q_ctx is NULL!");
    ThreadData& td = TD(q_ctx);
    uint64_t source_sign = pinfo.element_sign;
    dict::ArchitectureMasterDict archi_master_res;
    if (MDict::seek<ARCHITECTURE_MASTER_DICT,
            dict::ArchitectureMasterDict>(adv->idea_id, archi_strategy, source_sign, &archi_master_res) 
            != xbuiltin::RESULT_FOUND) {
        CDEBUG_LOG("idea[%lu] strategy[%d] source_sign[%lu] not hit ArchitectureMasterDict", 
                adv->idea_id, archi_strategy, source_sign);
        return 0;
    }
    adv->prog_arch_master_tot_search_num += 1;

    const std::string urls = archi_master_res.recurls();
    const std::string csids = archi_master_res.reccsids();
    const std::string extra_content = archi_master_res.reccontent();
    std::vector<std::string> url_vec;
    std::vector<std::string> csid_vec;
    std::vector<std::string> extra_content_vec;
    for (base::StringSplitter s(urls.c_str(), '|'); s; ++s) {
        std::string tmpurl(s.field(), s.length());
        url_vec.push_back(tmpurl);
    }
    for (base::StringSplitter s(csids.c_str(), '|'); s; ++s) {
        std::string tmpcsid(s.field(), s.length());
        csid_vec.push_back(tmpcsid);
    }
    for (base::StringSplitter s(extra_content.c_str(), '|'); s; ++s) {
        std::string tmpcontent(s.field(), s.length());
        extra_content_vec.push_back(tmpcontent);
    }
    if (url_vec.size() != csid_vec.size() || url_vec.size() < 1) {
        CWARNING_LOG("program architecture size not match: url_vec_size[%d], csid_vec_size[%d]",
                url_vec.size(), csid_vec.size());
        adv->prog_arch_master_transfer_error_num += 1;
        return -1;
    }

    // 构造新物料信息 new_pinfo
    adrest_program_info_t new_pinfo;
    new_pinfo.etype = etype;
    new_pinfo.archi_tag = archi_strategy;
    new_pinfo.pic_video_mt_id = get_mt_from_etype(adv->is_program_download_mt, etype);
    
    if (is_video_mtid(new_pinfo.pic_video_mt_id)) {
        int ret = new_element_assign_video_info(adv, url_vec, csid_vec, 
                extra_content_vec, new_pinfo);
        if (ret < 0) {
            adv->prog_arch_master_transfer_error_num += 1;
            return -1;
        }
        // 视频频控
        if (video_dedup(q_ctx, new_pinfo.element_sign)) {
            adv->prog_arch_master_video_freq_dedup_num += 1;
            return 0;
        }
        // video_sign查重
        if (adv->program_video_map.find(new_pinfo.element_sign) != adv->program_video_map.end()) {
            CDEBUG_LOG("video_sign_key[%lu] is already in program_video_map", 
                    new_pinfo.element_sign);
            return 0;
        }
    } else {
        int ret = new_element_assign_pic_info(adv, url_vec, csid_vec, 
                extra_content_vec, new_pinfo);
        if (ret < 0) {
            adv->prog_arch_master_transfer_error_num += 1;
            return -1;
        }
        // 图片频控
        if (program_csid_set_dedup(new_pinfo.pic_csid, q_ctx)) {
            adv->prog_arch_master_pic_freq_dedup_num += 1;
            return 0;
        }
        // csid查重
        if (adv->program_csid_map.find(new_pinfo.pic_csid_key) != adv->program_csid_map.end()) {
            CDEBUG_LOG("csid_key[%s] is already in program_csid_map", 
                    new_pinfo.pic_csid_key.c_str());
            return 0;
        }

    }
    std::string csid = new_pinfo.pic_csid_key;
    uint64_t ele_sign = new_pinfo.element_sign;
    // 增加新物料元素（后续在此switch下增加新支持的目标转置样式） 
    switch (etype) {
        case SMALL_PIC:
            adv->program_csid_map[csid] = new_pinfo;
            adv->universe_small_pic_vec.push_back(csid);
            adv->prog_arch_master_insert_small_pic_num += 1;
            break;
        case BIG_PIC:
            adv->program_csid_map[csid] = new_pinfo;
            adv->universe_big_pic_vec.push_back(csid);
            adv->prog_arch_master_insert_big_pic_num += 1;
            break;
        case MULTI_PIC:
            adv->program_csid_map[csid] = new_pinfo;
            adv->universe_multi_pic_vec.push_back(csid);
            adv->prog_arch_master_insert_multi_pic_num += 1;
            break;
        case VIDEO_NORMAL:
            adv->program_video_map[ele_sign] = new_pinfo;
            adv->universe_landscape_video_vec.push_back(ele_sign);
            adv->prog_arch_master_insert_video_normal_num += 1;
            break;
        case VIDEO_ERECT:
            adv->program_video_map[ele_sign] = new_pinfo;
            adv->universe_portrate_video_vec.push_back(ele_sign);
            adv->prog_arch_master_insert_video_erect_num += 1;
            break;
        default:
            // 互动图高级样式
            if (etype == ANIMATION_PIC1 || etype == ANIMATION_PIC2 || etype == ANIMATION_PIC3) {
                // TODO: 互动图样式在此扩展
                adv->prog_arch_master_insert_animation_pic_num += 1;
            } else {
                adv->prog_arch_master_not_support_etype_num += 1;
                CDEBUG_LOG("archi change to etype[%d] is not supported yet", etype);
            }
            break; 
    }
    CDEBUG_LOG("ideaid[%lu] source_sign[%lu], insert new ele with sign[%lu] csid[%s] tag[%d] mtid[%u]",
            adv->idea_id, source_sign, ele_sign, csid.c_str(), archi_strategy, new_pinfo.pic_video_mt_id);

    return 0;
}
//判断该时长是否被过滤
bool AdrestProcessModule::is_filter_video_length(QueryContext* q_ctx, uint32_t duration) {
    if (q_ctx == NULL) {
        CWARNING_LOG("q_ctx is null");
        return false;
    }
    ThreadData& td = TD(q_ctx); 
    // fix 当news_video_time_length 小于0时，不与用户资讯时长作比较
    if (td.news_video_time_length == 0) {
        CDEBUG_LOG("news_video_time_length[%u] is zero, only compare max_ad_duration", td.news_video_time_length);
        if (duration > td.max_ad_duration) {
            CDEBUG_LOG("adv duration[%u] longer than max_ad_duration[%u]", duration, td.max_ad_duration);
            return true;
        }
    } else {
        if (td.news_video_time_length < td.min_user_video_length || duration > td.max_ad_duration) {
            CDEBUG_LOG("too long adv duration or too short user video");
            return true;
        }         
        if (duration > td.news_video_time_length) {
            CDEBUG_LOG("ad_duration[%u] longer than video_time_length[%u]", duration, td.news_video_time_length);
            return true;
        }
    }
    return false;
}
//遍历视频数组进行过滤
int AdrestProcessModule::check_video_length(
    QueryContext* q_ctx,
    advt_data_t* adv,
    std::vector<uint64_t>& video_vector) {
    
    CHECK_STAT(adv != NULL && q_ctx != NULL, -1, "adv | q_ctx is NULL!");
    
    std::vector<uint64_t>::iterator iter = video_vector.begin();
    for (; iter != video_vector.end();) {
        if (adv->program_video_map.find(*iter) != adv->program_video_map.end()) {
            adrest_program_info_t& program_info = adv->program_video_map[*iter];
            uint32_t duration = 0;
            if (program_info.content.size() > 3 && 0 == convert_to_uint32(program_info.content[3].c_str(), &duration)) {
                if (is_filter_video_length(q_ctx, duration)) {
                    CDEBUG_LOG("video[%lu] duration[%u] filter by video_length", *iter, duration);
                    iter = video_vector.erase(iter); 
                } else {
                    CDEBUG_LOG("video[%lu] duration[%u] not filter by video_length", *iter, duration);
                    ++iter; 
                }
            } else {
                CDEBUG_LOG("video[%lu] get duration failed filter by video_length", *iter);
                iter = video_vector.erase(iter);
            }
        } else {
            ++iter;
        }
    }
    return 0;
}

//程序化创意视频时长过滤
int AdrestProcessModule::video_length_filter(
        QueryContext* q_ctx,
        advt_data_t* adv) {
    CHECK_STAT(adv != NULL && q_ctx != NULL, -1, "adv | q_ctx is NULL!");
    ThreadData& td = TD(q_ctx); 
    if (td.is_need_video_length_filter == 0) {
        CDEBUG_LOG("no need video_length_filter");
        return 0;
    }
    CDEBUG_LOG("adv[%lu] landscape_video size[%u] portrate_video size[%u]", 
            adv->idea_id, adv->universe_landscape_video_vec.size(), adv->universe_portrate_video_vec.size());
    //landscape_video横屏
    check_video_length(q_ctx, adv, adv->universe_landscape_video_vec);
    //portrate_video竖屏
    check_video_length(q_ctx, adv, adv->universe_portrate_video_vec);
    CDEBUG_LOG("adv[%lu] landscape_video size[%u] portrate_video size[%u] after video_length_filter", 
            adv->idea_id, adv->universe_landscape_video_vec.size(), adv->universe_portrate_video_vec.size());
    return 0;
}
// 样式过滤
int AdrestProcessModule::prog_mt_filter(
        QueryContext* q_ctx,
        advt_data_t* adv) {
    CHECK_STAT(adv != NULL && q_ctx != NULL, -1, "adv | q_ctx is NULL!");
    if (!is_hit_mt_set(q_ctx, adv, SMALL_PIC)) {
        adv->universe_small_pic_vec.clear();
        CDEBUG_LOG("small_pic[%u] is not supported, clear small_pic_vec", SMALL_PIC);
    }
    if (!is_hit_mt_set(q_ctx, adv, BIG_PIC)) {
        adv->universe_big_pic_vec.clear();
        CDEBUG_LOG("big_pic[%u] is not supported, clear big_pic_vec", BIG_PIC);
    }
    if (!is_hit_mt_set(q_ctx, adv, PIC_SET)) {
        adv->universe_set_pic_vec.clear();
        adv->universe_multi_pic_vec.clear();
        CDEBUG_LOG("multi_pic[%u] is not supported, clear multi_pic_vec", PIC_SET);
    }
    if (!is_hit_mt_set(q_ctx, adv, VIDEO_NORMAL)) {
        adv->universe_landscape_video_vec.clear();
        CDEBUG_LOG("landscape_video[%u] is not supported, clear landscape_video_vec", VIDEO_NORMAL);
    }
    if (!is_hit_mt_set(q_ctx, adv, VIDEO_ERECT)) {
        adv->universe_portrate_video_vec.clear();
        CDEBUG_LOG("portrate_video[%u] is not supported, clear portrate_video_vec", VIDEO_NORMAL);
    }
    uint64_t universe_pic_vec_map_size = 0;
    if (g_switches_on(animation_style)) {
        for (std::map<uint32_t, std::vector<std::string> >::iterator map_iter = adv->universe_pic_vec_map.begin(); 
                map_iter != adv->universe_pic_vec_map.end(); ++map_iter) {
            if (!is_hit_mt_set(q_ctx, adv, map_iter->first)) {
                map_iter->second.clear();
                CDEBUG_LOG("etype[%u] is not supported, clear pic_vec", map_iter->first);
            }
            if (g_switches_on(program_funnel_update)) {
                bsl::string tmp_funnel_name;
                tmp_funnel_name.appendf("after_mt_filter_pic_vec%u", map_iter->first);
                ubmonitor::monitor_record_general_value(q_ctx, map_iter->second.size() * 1.0, const_cast<char*>(tmp_funnel_name.c_str()), "program_idea");
            }
            universe_pic_vec_map_size += map_iter->second.size();
        }
    }

    if (g_switches_on(program_funnel_update)) {
        ubmonitor::monitor_record_general_value(q_ctx, adv->universe_small_pic_vec.size() * 1.0, "after_mt_filter_small_pic", "program_idea"); 
        ubmonitor::monitor_record_general_value(q_ctx, adv->universe_big_pic_vec.size() * 1.0, "after_mt_filter_big_pic", "program_idea");
        ubmonitor::monitor_record_general_value(q_ctx, adv->universe_set_pic_vec.size() * 1.0, "after_mt_filter_set_pic", "program_idea");
        ubmonitor::monitor_record_general_value(q_ctx, adv->universe_multi_pic_vec.size() * 1.0, "after_mt_filter_multi_pic", "program_idea");
        ubmonitor::monitor_record_general_value(q_ctx, adv->universe_landscape_video_vec.size() * 1.0, "after_mt_filter_landscape_video", "program_idea");
        ubmonitor::monitor_record_general_value(q_ctx, adv->universe_portrate_video_vec.size() * 1.0, "after_mt_filter_portrate_video", "program_idea");
    }
    if (g_switches_on(prog_idea_filter_log)) {
        if (adv->universe_small_pic_vec.size() + adv->universe_big_pic_vec.size() + adv->universe_set_pic_vec.size() + 
            adv->universe_multi_pic_vec.size() + adv->universe_landscape_video_vec.size() + adv->universe_portrate_video_vec.size() + universe_pic_vec_map_size == 0) {
            adv->prog_mt_filter_idea = true;
            ubmonitor::monitor_record_general_value(q_ctx, 1.0, "mt_filter_idea_num", "program_idea");        
        } else {
            ubmonitor::monitor_record_general_value(q_ctx, 0.0, "mt_filter_idea_num", "program_idea");
        }
    }


    return 0;
}

// title 频控 
bool AdrestProcessModule::title_dedup(
        QueryContext* q_ctx,
        uint64_t titlesign) {
    CHECK_STAT(q_ctx != NULL, false, "q_ctx is NULL!");
    UserCenterProcessQueryCtx* uc_ctx = dynamic_cast<UserCenterProcessQueryCtx*>(
            GET_MODULE_CONTEXT(q_ctx, UserCenterProcessModule));
    CHECK_STAT(uc_ctx != NULL, -1, "uc_ctx is NULL");
    if (TD(q_ctx).is_uc_freq_succ) {
        const std::set<uint64_t>& upin_title_sign_dedup_set = uc_ctx->get_upin_title_sign_dedup_set();
        if (upin_title_sign_dedup_set.find(titlesign) != upin_title_sign_dedup_set.end()) {
            CDEBUG_LOG("upin dedup titlesign[%lu]", titlesign);
            return true;
        }
    }

    if (g_switches_on(program_showninfo_title_sign_dedup)) {
        bool is_dedup = true;
        if (PD()->global_params_conf->has_program_showninfo_title_sign_srcids()) {
            std::string program_showninfo_title_sign_srcids =
                PD()->global_params_conf->program_showninfo_title_sign_srcids();
            int src_id = TD(q_ctx).aspreq_data.src_id[0];
            if (!is_src_in_config(program_showninfo_title_sign_srcids, src_id)) {
                is_dedup = false;
            } else {
                CDEBUG_LOG("hit program showninfo title sign freq control");
            }
        }
        if (is_dedup) {
            ReqProcessQueryCtx* req_q_ctx = dynamic_cast<ReqProcessQueryCtx*>(
                    GET_MODULE_CONTEXT(q_ctx, ReqProcessModule));
            CHECK_STAT(req_q_ctx != NULL, -1, "req_q_ctx is NULL");
            std::set<uint64_t>& showninfo_title_sign_dedup_set =
                req_q_ctx->get_showninfo_title_sign_dedup_set();
            if (showninfo_title_sign_dedup_set.find(titlesign) != showninfo_title_sign_dedup_set.end()) {
                CDEBUG_LOG("showninfo dedup titlesign[%lu]", titlesign);
                return true;
            }
        }
    }

    CDEBUG_LOG("titlesign[%lu] not in upin set", titlesign);

    return false;
}

// 判断是否命中程序化创意广告的样式条件
bool AdrestProcessModule::is_hit_mt_set(
        QueryContext* q_ctx, 
        advt_data_t* adv,
        uint32_t pic_type) {
    if (adv == NULL) {
        CDEBUG_LOG("adv is NULL!");
        return false;
    }
    if (q_ctx == NULL) {
        CDEBUG_LOG("q_ctx is NULL!");
        return false;
    }
    ThreadData& td = TD(q_ctx);
    uint32_t multi_pic_mt = adv->is_program_download_mt ?
        APP_DOWNLOAD_MULTI_PIC_STYLENO : SB_WAP_MULTI_PIC_STYLENO;
    uint32_t big_pic_mt = adv->is_program_download_mt ?
        APP_DOWNLOAD_LARGE_PIC_STYLENO : SB_WAP_BIG_PIC_STYLENO;
    uint32_t single_pic_mt = adv->is_program_download_mt ?
        APP_DOWNLOAD_SMALL_PIC_STYLENO : SB_WAP_SINGLE_PIC_STYLENO;
    uint32_t landscape_video_mt = adv->is_program_download_mt ?
        APP_DOWNLOAD_BIG_PIC_VIDEO_STYLENO : SB_WAP_BIG_PIC_VIDEO_STYLENO;
    uint32_t portrate_video_mt = adv->is_program_download_mt ?
        SB_ERECT_VIDEO_DOWNLOAD_STYLENO : SB_ERECT_VIDEO_SYTLENO;
    uint32_t animation_pic_style1_mt = ANIMATION_PIC_STYLE1;
    uint32_t animation_pic_style2_mt = ANIMATION_PIC_STYLE2;
    uint32_t animation_pic_style3_mt = ANIMATION_PIC_STYLE3;
    uint32_t display_window_mt = SB_WAP_MULTI_PIC_CHUCHUANG_STYLENO;
    if (g_switches_on(prog_mt_filter_fix)) {
        if (pic_type == SMALL_PIC) {
            if (td.mt_set.find(single_pic_mt) != td.mt_set.end()) {
                CDEBUG_LOG("small_pic is valid for adv[%lu]!", adv->idea_id);
                return true;
            } else {
                CDEBUG_LOG("small_pic is not valid for adv[%lu]!", adv->idea_id);
            }
        }
    } else {
        if (pic_type == SMALL_PIC) {
            if (td.mt_set.find(multi_pic_mt) != td.mt_set.end() ||
                    td.mt_set.find(single_pic_mt) != td.mt_set.end()) {
                CDEBUG_LOG("small pic is valid for adv[%lu]!", adv->idea_id);
                return true;
            }
        }
    }
    if (pic_type == BIG_PIC) {
        if (td.mt_set.find(big_pic_mt) != td.mt_set.end()) {
            CDEBUG_LOG("big pic is valid for adv[%lu]!", adv->idea_id);
            return true;
        }
    }
    if (pic_type == PIC_SET) {
        if (td.mt_set.find(multi_pic_mt) != td.mt_set.end()) {
            CDEBUG_LOG("multi pic is valid for adv[%lu]", adv->idea_id);
            return true;
        }
    }
    if (pic_type == VIDEO_NORMAL) {
        if (td.mt_set.find(landscape_video_mt) != td.mt_set.end()) {
            CDEBUG_LOG("video normal is valid for adv[%lu]", adv->idea_id);
            return true;
        }
    }

    if (pic_type == VIDEO_ERECT) {
        if (td.mt_set.find(portrate_video_mt) != td.mt_set.end()) {
            CDEBUG_LOG("video normal is valid for adv[%lu]", adv->idea_id);
            return true;
        }
    }

    if (g_switches_on(animation_style)) {
        if (pic_type == ANIMATION_PIC1) {
            if (td.mt_set.find(animation_pic_style1_mt) != td.mt_set.end()) {
                CDEBUG_LOG("animation_pic_style1_mt is valid for adv[%lu]", adv->idea_id);
                return true;
            }
        }
        if (pic_type == ANIMATION_PIC2) {
            if (td.mt_set.find(animation_pic_style2_mt) != td.mt_set.end()) {
                CDEBUG_LOG("animation_pic_style2_mt is valid for adv[%lu]", adv->idea_id);
                return true;
            }
        }
        if (pic_type == ANIMATION_PIC3) {
            if (td.mt_set.find(animation_pic_style3_mt) != td.mt_set.end()) {
                CDEBUG_LOG("animation_pic_style3_mt is valid for adv[%lu]", adv->idea_id);
                return true;
            }
        }
    }
    return false;
}

//重写create_rpc_channel以支持实验平台
im::remix::remix_ret_t AdrestProcessModule::create_rpc_channel(
        im::remix::Environment *env,
        im::remix::QueryContext *q_ctx) {

    im::remix::PbrpcModQueryContext* module_ctx = this->get_self_context(q_ctx);

    im::gst::GSTransport* module_transport =
        im::remix::RemixTransport::instance().get_transport(_service_name);
    if (module_transport == NULL) {
        CWARNING_LOG("transport[%s] not exist", _service_name);
        return im::remix::REMIX_ERROR;
    }
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    uint32_t adrest_timeout = 0;
    const SrcAppTimeoutDesc* adrest_timeout_desc = PD()->get_src_app_timeout("adrest", aspreq_data.src_id[0],
            aspreq_data.chargelog[0].app_sid, aspreq_data.chargelog[0].tu);
    if (adrest_timeout_desc) {
        adrest_timeout = adrest_timeout_desc->timeout();
    }
    CDEBUG_LOG("get adrest_timeou[%u]", adrest_timeout);

    if (FLAGS_besas_enable_main_sf) {
        module_ctx->_rpc_channel = new im::rpc::GSTRpcChannel(module_transport, im::GlobalMempool::instance());
    } else {
        module_ctx->_rpc_channel = new im::rpc::GSTRpcChannel(module_transport, q_ctx->get_mem_pool());
    }

    const char* plat_tag = PD()->process_data_conf->adrest_platform_tag().c_str();
    int create_result = -1;
    char condition[NORMAL_BUFFER_LEN];

    // 1. try to fetch specified platform
    if (g_switches_on(ovlexp_priority)) {
        const char* ovlexp_route = get_exp_route(TD(q_ctx).ovlexp_info, "feedas2feedrest");
        if (ovlexp_route != NULL) {
            snprintf(condition, sizeof(condition), "%s:%s",
                    plat_tag, ovlexp_route);
            if (0 < adrest_timeout) {
                create_result = module_ctx->_rpc_channel->create_channel(condition, adrest_timeout);
                CDEBUG_LOG("set adrest_timeout[%u]", adrest_timeout);
            } else {
                create_result = module_ctx->_rpc_channel->create_channel(condition);
            }
        }
    }

    const char* exp_route = get_exp_route(TD(q_ctx).lvlexp_info, "feedas2feedrest");
    if (create_result != 0 && exp_route != NULL) {
        snprintf(condition, sizeof(condition), "%s:%s",
                plat_tag, exp_route);
        if (0 < adrest_timeout) {
            create_result = module_ctx->_rpc_channel->create_channel(condition, adrest_timeout);
            CDEBUG_LOG("set adrest_timeout[%u]", adrest_timeout);
        } else {
            create_result = module_ctx->_rpc_channel->create_channel(condition);
        }
    }
    else if (g_switches_on(xexp_route_info_fix) && !g_switches_on(ovlexp_priority)) {
        const char* ovlexp_route = get_exp_route(TD(q_ctx).ovlexp_info, "feedas2feedrest");
        if (ovlexp_route != NULL) {
            snprintf(condition, sizeof(condition), "%s:%s",
                    plat_tag, ovlexp_route);
            if (0 < adrest_timeout) {
                create_result = module_ctx->_rpc_channel->create_channel(condition, adrest_timeout);
                CDEBUG_LOG("set adrest_timeout[%u]", adrest_timeout);
            } else {
                create_result = module_ctx->_rpc_channel->create_channel(condition);
            }
        }
    }

    // 2. try to fetch default ps-platform
    if (create_result != 0) {
        snprintf(condition, sizeof(condition), "%s:%s",
                plat_tag, "n");
        if (0 < adrest_timeout) {
            create_result = module_ctx->_rpc_channel->create_channel(condition, adrest_timeout);
            CDEBUG_LOG("set adrest_timeout[%u]", adrest_timeout);
        } else {
            create_result = module_ctx->_rpc_channel->create_channel(condition);
        }
    }

    CDEBUG_LOG("target-adrest platform is [%s]", condition);
    return create_result == 0 ?
        im::remix::REMIX_GO_ON : im::remix::REMIX_ERROR;
}

void AdrestProcessModule::set_adrest_ovlexp(im::rpc::GSTRpcController* cntl,
                im::remix::QueryContext* q_ctx) {
    control_header::ovlexp_t * ovlexp_info = TD(q_ctx).ovlexp_info;
    if (ovlexp_info != NULL && cntl != NULL) {
        size_t actual_size = ovlexp_info->save(TD(q_ctx).adrest_ovlexp_buff,
                        sizeof(TD(q_ctx).adrest_ovlexp_buff));
        cntl->set_ovlexp_binary((void*)(TD(q_ctx).adrest_ovlexp_buff), actual_size);
        if (ovlexp_info->module_params_size() > 0) {
            if (ovlexp_info->module_params(0).params_size() > 0) {
                CDEBUG_LOG("ovlexp params[0]: name[%s], value[%s], adrest_ovlexp[%s]",
                                ovlexp_info->module_params(0).params(0).name(),
                                ovlexp_info->module_params(0).params(0).value(),
                                TD(q_ctx).adrest_ovlexp_buff);
            }
        }
    } else {
        CDEBUG_LOG("set adrest request ovlexp_info is null");
    }
}

bool AdrestProcessModule::should_ignore(im::remix::Environment* env,
        im::remix::QueryContext* ctx) {
    if (!(FLAGS_use_adrest && g_switches_on(use_adrest))) {
        CDEBUG_LOG("use_adrest is off, not request feed adrest");
        return true;
    }

    if (g_switches_on(tu_ignore_feedas_module)) {
        if (TD(ctx).aspreq_data.bes_stra.ignore_feedas_module & TU_IGNORE_ADREST) {
            CDEBUG_LOG("ignore_feedas_module is [%u], ignore adrest module",
                    TD(ctx).aspreq_data.bes_stra.ignore_feedas_module);
            return true;
        }
    }

    int src_id = TD(ctx).aspreq_data.src_id[0];
    
    //set if reqest adrest
    if (g_switches_on(adrest_request_update)) {
        const SrcInfoDesc* src_info = PD()->get_src_info_conf(src_id);
        if (!src_info) {
            CWARNING_LOG("src_id[%d] not in src_info_conf", src_id);
            return true;
        }
        if (src_info->is_req_adrest() == 0) {
            CDEBUG_LOG("src_id[%d] is_req_adrest false!", src_id);
            return true;
        }
        CDEBUG_LOG("src_id[%d] is_req_adrest true", src_id);

        {
            const std::string& req_adrest_tu_list = src_info->req_adrest_tu_list();
            adv_list_t& advlist = TD(ctx).original_advlist;
            bool tu_flag = req_adrest_tu_list == "0" || is_string_in_config(req_adrest_tu_list, TD(ctx).aspreq_data.chargelog[0].tu);
            bool wechat_flag = false;
            if (g_switches_on(support_wechat_miniapp)) {
                uint32_t media_support_ability = TD(ctx).aspreq_data.media_support_ability;
                const std::string &sdk_version = TD(ctx).aspreq_data.sdk_version;
                const std::string &sdk_old_version = TD(ctx).aspreq_data.os_id == MOB_OS_ID_ANDROID ?
                        PD()->global_params_conf->sdk_wechat_android_old_version() :
                        PD()->global_params_conf->sdk_wechat_ios_old_version();

                bool msa_flag = (WECHAT_SDK_MSA & media_support_ability) > 0;
                bool appid_flag = (WECHAT_APPID & media_support_ability) > 0;
                bool sdk_flag = compare_app_version_prefex(sdk_version.c_str(),  sdk_old_version.c_str()) <= 0;

                CDEBUG_LOG("before loop, media support ability[%u], sdk_version[%s], sdk_old_version[%s], flags[%u%u%u]", 
                        media_support_ability, sdk_version.c_str(), sdk_old_version.c_str(),
                        msa_flag, appid_flag, sdk_flag);

                // 微信小程序访问adrest的条件:媒体支持
                // 1.wechat开关打卡 && 下发msa (msa_flag)
                // 2.(appid开关关闭 || 下发appid(appid_flag) || sdk开关关闭 || sdk老版本(sdk_flag))
                if (msa_flag && (!g_switches_on(wechat_appid) || appid_flag
                    || !g_switches_on(sdk_version) || sdk_flag)) {
                    wechat_flag = true;
                }
            }
            bool cta_flag = tu_flag;
            for (adv_list_t::iterator it = advlist.begin(); it != advlist.end(); it++) {
                advt_data_t* adv = *it;
                for (int i = 0; i < adv->comp_info.size(); ++i) {
                    switch(adv->comp_info[i].comp_mt_id) {
                    case CALL_TO_ACTION_STYLENO:
                        if (g_switches_on(enable_bes_req_adrest_when_cta_included) && cta_flag) {
                            CDEBUG_LOG("adv comp_mt_id[%u], allow cta to req adrest", adv->comp_info[i].comp_mt_id);
                            return false;
                        }
                        break;
                    case MINIPROG_GAME_FRONT_CARD:
                        if (g_switches_on(support_wechat_miniapp) && wechat_flag) {
                            CDEBUG_LOG("adv comp_mt_id[%u], allow wechat miniprog to req adrest", adv->comp_info[i].comp_mt_id);
                            return false;
                        }
                        break;
                    default:
                        break;
                    }
                }
            }
            if (g_switches_on(support_wechat_miniapp)) {
                CDEBUG_LOG("request adrest failed because wechat message is not included");
                return true;
            }
            if (g_switches_on(enable_bes_req_adrest_when_cta_included)) {
                CDEBUG_LOG("request adrest failed because cta is not included");
                return true;
            }
            if (!tu_flag) {
                CDEBUG_LOG("tu[%s] is not in req_adrest_tu_list[%s]", 
                    TD(ctx).aspreq_data.chargelog[0].tu, req_adrest_tu_list.c_str());
                return true;
            }
            CDEBUG_LOG("tu[%s] is in req_adrest_tu_list[%s]", 
                TD(ctx).aspreq_data.chargelog[0].tu, req_adrest_tu_list.c_str());
        }
        CDEBUG_LOG("use_adrest is on, request feed adrest");
        return false;
    }

    std::string adrest_srcids = PD()->global_params_conf->adrest_srcids();
    if (is_src_in_config(adrest_srcids, src_id)) {
        CDEBUG_LOG("src_id[%d] adrest_srcids[%s] true", src_id, adrest_srcids.c_str());
        return false;
    } else {
        CDEBUG_LOG("src_id[%d] is not in adrest_srcids[%s] false", 
                src_id, adrest_srcids.c_str());
        return true;
    }

    CDEBUG_LOG("use_adrest is on, request feed adrest");
    return false;
}

// 利用csid set 频控
bool AdrestProcessModule::program_csid_set_dedup(
        std::vector<std::string> & csid_res,
        im::remix::QueryContext* q_ctx) {
    if (csid_res.empty()) {
        CDEBUG_LOG("program idea csid empty");
        return false;
    }
    CHECK_STAT(q_ctx != NULL, false, "_q_ctx is NULL");
    UserCenterProcessQueryCtx* uc_ctx = dynamic_cast<UserCenterProcessQueryCtx*>(
            GET_MODULE_CONTEXT(q_ctx, UserCenterProcessModule));
    CHECK_STAT(uc_ctx != NULL, -1, "uc_ctx is NULL");
    std::set<uint64_t> tmp;
    std::set<uint64_t> & upin_csid_sign_dedup_set = TD(q_ctx).is_uc_freq_succ ?
        uc_ctx->get_upin_csid_dedup_set() : tmp;

    std::set<uint64_t> showninfo_csid_dedup_set;
    showninfo_csid_dedup_set.clear();

    if (PD()->global_params_conf->has_program_showninfo_csid_srcids()) {
        std::string program_showninfo_csid_srcids =
            PD()->global_params_conf->program_showninfo_csid_srcids();
        int src_id = TD(q_ctx).aspreq_data.src_id[0];
        if (is_src_in_config(program_showninfo_csid_srcids, src_id)) {
            ReqProcessQueryCtx* req_q_ctx = dynamic_cast<ReqProcessQueryCtx*>(
                    GET_MODULE_CONTEXT(q_ctx, ReqProcessModule));
            CHECK_STAT(req_q_ctx != NULL, -1, "req_q_ctx is NULL");
            showninfo_csid_dedup_set =
                req_q_ctx->get_showninfo_csid_dedup_set();
        }
    }
    
    //根据数组去upin or uc 做频控，当所有csid都命中频控时则命中
    uint64_t csid = 0;
    bool is_hit = true;
    for (int i = 0; i < csid_res.size(); ++i) {
        csid = csid_to_uint64(csid_res[i]);
        // if one pic not find, not hit
        if (upin_csid_sign_dedup_set.find(csid) 
                == upin_csid_sign_dedup_set.end()) {
            if (showninfo_csid_dedup_set.find(csid) == showninfo_csid_dedup_set.end()) {
                CDEBUG_LOG("showninfo not hit csid[%lu]", csid);
                is_hit = false;
                break;
            }
        }
    }

    if (is_hit) {
        CDEBUG_LOG("program csid_res [%lu] hit upin dedup", csid);
        return true;
    }
    
    CDEBUG_LOG("program csid_res [%lu] not hit upin dedup", csid);
    return false;
}

// video 频控 
bool AdrestProcessModule::video_dedup(
        QueryContext* q_ctx,
        uint64_t video_sign) {
    CHECK_STAT(q_ctx != NULL, false, "q_ctx is NULL!");
    UserCenterProcessQueryCtx* uc_ctx = dynamic_cast<UserCenterProcessQueryCtx*>(
            GET_MODULE_CONTEXT(q_ctx, UserCenterProcessModule));
    CHECK_STAT(uc_ctx != NULL, -1, "uc_ctx is NULL");
    if (TD(q_ctx).is_uc_freq_succ) {
        const std::set<uint64_t>& upin_video_sign_dedup_set = uc_ctx->get_upin_video_sign_dedup_set();
        if (upin_video_sign_dedup_set.find(video_sign) != upin_video_sign_dedup_set.end()) {
            CDEBUG_LOG("upin dedup video sign[%lu]", video_sign);
            return true;
        }
    }

    if (PD()->global_params_conf->has_program_showninfo_video_sign_srcids()) {
        std::string program_showninfo_video_sign_srcids =
            PD()->global_params_conf->program_showninfo_video_sign_srcids();
        int src_id = TD(q_ctx).aspreq_data.src_id[0];
        if (is_src_in_config(program_showninfo_video_sign_srcids, src_id)) {
            ReqProcessQueryCtx* req_q_ctx = dynamic_cast<ReqProcessQueryCtx*>(
                    GET_MODULE_CONTEXT(q_ctx, ReqProcessModule));
            CHECK_STAT(req_q_ctx != NULL, -1, "req_q_ctx is NULL");
            std::set<uint64_t>& showninfo_video_sign_dedup_set =
                req_q_ctx->get_showninfo_video_sign_dedup_set();
            if (showninfo_video_sign_dedup_set.find(video_sign) != showninfo_video_sign_dedup_set.end()) {
                CDEBUG_LOG("showninfo dedup video_sign[%lu]", video_sign);
                return true;
            }
        }
    }

    CDEBUG_LOG("video sign[%lu] not in upin set", video_sign);

    return false;
}

int AdrestProcessModule::select_best_with_epsilon_opt(
        std::vector<bool>& cold_boot, std::vector<int>& best_top,
        uint32_t element_num, double epsilon, uint32_t best_top_size) {
    if (best_top.size() != best_top_size) {
        CDEBUG_LOG("best_top_vec size[%d] is not equal to best_top_size[%d]",
                best_top.size(), best_top_size);
        return -1;
    }
    
    uint32_t cold_boot_num = 0;
    for (uint32_t i = 0; i < element_num; ++i) {
        try {
            if (cold_boot[i]) {
                cold_boot_num++;
            }
        } catch (...) {
            CDEBUG_LOG("cold_boot size error!");
            return -1;
        }
    }
    
    for (int idx = 0; idx < best_top_size; ++idx) {
        double var = uniform();
        CDEBUG_LOG("the random variable[%.3f] is generated with uniform method", var);
        if (fabs(epsilon) <= 1e-9) {
            CFATAL_LOG("epsilon:%ld equals zero", epsilon);
            return -1;
        }
        int sec = int(cold_boot_num / epsilon * var) + 1; //标记随机变量落在的区间
        CDEBUG_LOG("the section[%u] is selected", sec);
        int count = 1;
        for (int i = 0; i < element_num; ++i) {
            try {
                if (cold_boot[i]) {
                    CDEBUG_LOG("[%d]th element is cold_boot", i);
                    // 第i张图片冷启动且与随机变量落在了同一个区间
                    if (count == sec) {
                        best_top[idx] = i;
                        CDEBUG_LOG("count[%d] equal with sec[%d] and use [%d] replacd [%d] for best_top", 
                                count, sec, i, best_top[idx]);
                        break;
                    }
                    ++count;
                }
            } catch (...) {
                CDEBUG_LOG("cold_boot size error!");
                return -1;
            }
        }
    } 
        
    CDEBUG_LOG("cold boot done!");
    return 0;
}

void get_multimap_val(
        std::multimap<double, int>& best_top_map,
        std::vector<int>& best_top) {
    std::multimap<double, int>::iterator iter = best_top_map.begin();
    for (; iter != best_top_map.end(); ++iter) {
        CDEBUG_LOG("best_top idx[%d] and q[%.3f]", iter->second, iter->first);
        best_top.push_back(iter->second);
    }
}

void get_multimap_val_descend(
        std::multimap<double, int>& best_top_map,
        std::vector<int>& best_top) {
    std::multimap<double, int>::reverse_iterator iter = best_top_map.rbegin();
    for (; iter != best_top_map.rend(); ++iter) {
        CDEBUG_LOG("best_top idx[%d] and q[%.3f] descend", iter->second, iter->first);
        best_top.push_back(iter->second);
    }
}

int AdrestProcessModule::thompson_opt(
        std::vector<thompson_opt_info_t> &thompson_opt_info_list, 
        int confi_eshow, int confi_click, double epsilon,
        std::vector<int>& best_top, uint32_t best_material_size) {
    uint32_t material_info_size = thompson_opt_info_list.size();
    if (best_material_size <= 0 || material_info_size <= 0) {
        CDEBUG_LOG("best_material_size | material_info_size error!");
        return -1;
    }
    if (thompson_opt_info_list.size() == 0) {
        CDEBUG_LOG("the size of thompson_opt_info_list is 0");
        return -1;
    }
    
    int cold_boot_num = 0;
    std::vector<bool> cold_boot(material_info_size, false);
    
    std::multimap<double, int> best_top_map;
    for (int material_idx = 0; material_idx < material_info_size; ++material_idx) {
        uint64_t eshow = thompson_opt_info_list[material_idx].get_eshow(); 
        uint64_t click = thompson_opt_info_list[material_idx].get_click();
        float cvr = thompson_opt_info_list[material_idx].get_cvr(); 
        if ((eshow < confi_eshow && click < confi_click) || eshow == 0 || click == 0) {
            cold_boot[material_idx] = true;
            cold_boot_num++;
            CDEBUG_LOG("eshow[%lu] or click[%lu] unbelievable and need cold boot", eshow, click);
            continue;
        }
        double beta_val = 0;
        beta_val = beta(eshow, click);
        
        if (g_switches_on(adjust_prog_ee_with_trans_data)) { 
            std::string material_key = thompson_opt_info_list[material_idx].get_key(); 
            dict::ProgImageqCalibDict calib_res;
            if (xbuiltin::RESULT_FOUND == MDict::seek<PROG_IMAGEQ_CALIB_DICT, \
                dict::ProgImageqCalibDict>(material_key.c_str(), &calib_res)) {
                CDEBUG_LOG("look up dict success key[%s], beta val[%f] for ith[%u] material", 
                        material_key.c_str(), beta_val, material_idx);
                beta_val *= calib_res.cvr_ratio();
            }
        }

        beta_val *= cvr;
        CDEBUG_LOG("beta_val*cvr[%f]", cvr);

        CDEBUG_LOG("beta val[%f] for ith[%u] material", beta_val, material_idx);
        if (best_top_map.size() < best_material_size) {
            best_top_map.insert(std::pair<double, int>(beta_val, material_idx));
            CDEBUG_LOG("insert beta val[%f] for ith[%u] material", beta_val, material_idx);
        } else {
            if (beta_val > best_top_map.begin()->first) {
                CDEBUG_LOG("cur beta_val[%.3f] is larger than the first element in best_top_map[%.3f]",
                        beta_val, best_top_map.begin()->first);
                best_top_map.erase(best_top_map.begin());
                best_top_map.insert(std::pair<double, int>(beta_val, material_idx));
            }
        }
    }
    
    if (best_top_map.size() == 0) {
        CDEBUG_LOG("without confi title");
        return -1;
    } 
    
    if (g_switches_on(get_bestval_descend)) {
        get_multimap_val_descend(best_top_map, best_top);
    } else {
        get_multimap_val(best_top_map, best_top);
    }
    // 如果best_top中没有充足元素，则再随机取元素塞入
    CDEBUG_LOG("best_material_size[%d] and material_info_size[%u]", best_material_size, material_info_size);
    int best_top_max_size = best_material_size > material_info_size ? material_info_size : best_material_size;
    CDEBUG_LOG("best_top_max_size[%d] and best_top size[%u]", best_top_max_size, best_top.size());
    int total_cnt = 0;
    while (best_top.size() < best_top_max_size) {
        int cold_idx = get_random_index(cold_boot_num);
        int cnt = 0;
        for (int i = 0; i < material_info_size; ++i) {
            if (cold_boot[i]) {
                if (cold_idx == cnt) {
                    best_top.push_back(i);
                    break;
                }
                ++cnt;
            }
        }
        ++total_cnt;
        if (total_cnt > best_top_max_size) {
            CWARNING_LOG("add best_top element error!");
            break;
        }
    }
    if (cold_boot_num != 0 && total_cnt == 0) {
        int result = select_best_with_epsilon_opt(
                cold_boot, best_top, material_info_size, 
                epsilon, best_material_size); 
        return result;
    }
    
    return 0;
}

// 获取本次请求src_id中样式白名单
// 对于程序化创意与普通创意程序化都适用
int AdrestProcessModule::get_src_mt_set(im::remix::QueryContext* qctx) {
    if (qctx == NULL) {
        CDEBUG_LOG("qctx is NULL!");
        return -1;
    }
    ThreadData& td = TD(qctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    for (int k = 0; k < aspreq_data.src_num; ++k) {
        int src_id = aspreq_data.src_id[k];
        {
            //bes流量使用白名单进行兜底
            PD()->get_show_mt_bes(src_id, td.mt_set, aspreq_data.mt_whitelist);
            CDEBUG_LOG("is bes req use mt_whitelist fill mt_set");
        }
    }

    return 0;
}

// 获取单图的url，用于构造的三图
std::string AdrestProcessModule::get_sig_pic_url(
        advt_data_t* adv_data,
        std::string pic_sign) {
    CHECK_STAT(adv_data != NULL, "", "adv is NULL!");
    try {
        adrest_program_info_t& program_info = adv_data->program_csid_map[pic_sign];
        try {   
            CHECK_STAT(program_info.content.size() == 1, "", "content size error");
            return program_info.content[0];
        } catch(...) {
            return "";
        }
    } catch(...) {
        return "";
    }
}

uint64_t AdrestProcessModule::get_sig_pic_id(
        advt_data_t* adv_data,
        std::string pic_sign) {
    CHECK_STAT(adv_data != NULL, -1, "adv is NULL!");
    try {
        adrest_program_info_t& program_info = adv_data->program_csid_map[pic_sign];
        return program_info.element_id;
    } catch(...) {
        return -1;
    }
}

// 插入图片信息
int AdrestProcessModule::assign_pic_info(
        advt_data_t* adv_data,
        std::string pic_sign,
        uint32_t mt_id) {
    CHECK_STAT(adv_data != NULL, -1, "adv is NULL!");
    try {
        adrest_program_info_t& program_info = adv_data->program_csid_map[pic_sign];
        try {   
            if (program_info.content.empty()) {
                return -1;
            }
            adv_data->program_pic_id.clear();

            // content
            if (program_info.etype != MULTI_PIC){
                adv_data->pro_pic.assign(
                        program_info.content.begin(), program_info.content.end());
                adv_data->program_pic_id.push_back(program_info.element_id);
                CDEBUG_LOG("adv[%lu] insert elementid[%lu]", 
                        adv_data->idea_id, program_info.element_id);
            }

            // pic_csid64
            uint32_t csid_size = program_info.pic_csid.size();
            adv_data->pic_csid64.clear();

            if (program_info.etype == MULTI_PIC) {
                adv_data->pro_pic.clear();
            }

            for (uint32_t csid_idx = 0; csid_idx < csid_size; ++csid_idx) {
                uint64_t csid = csid_to_uint64(program_info.pic_csid[csid_idx]);
                adv_data->pic_csid64.push_back(csid);
                // 由单图拼成的三图
                if (program_info.etype == MULTI_PIC) {
                    std::string url = get_sig_pic_url(adv_data, program_info.pic_csid[csid_idx]);
                    uint64_t pic_id = get_sig_pic_id(adv_data, program_info.pic_csid[csid_idx]);
                    if (url.compare("") == 0) {
                        return -1;
                    }
                    adv_data->pro_pic.push_back(url);
                    adv_data->program_pic_id.push_back(pic_id);
                }
            }
            // mt_id
            adv_data->mt_id = mt_id;
            adv_data->prog_csid = pic_sign;
            CDEBUG_LOG("adv[%lu] mt_id[%u]", adv_data->idea_id, adv_data->mt_id);

            if (g_switches_on(add_picset_info_ee) && program_info.etype == PIC_SET) {
                adv_data->is_picture_set = true;
                CDEBUG_LOG("adv[%lu] is a set pic and etype[%u]",
                    adv_data->idea_id, program_info.etype);
            }

            // archi_tag
            if (g_switches_on(program_architecture_master_base)) {
                adv_data->archi_tag = program_info.archi_tag;
                CDEBUG_LOG("adv[%lu] set archi_tag[%d] by ee", adv_data->idea_id, adv_data->archi_tag);
            }
        } catch(...) {
            return -1;
        }
    } catch(...) {
        return -1;
    }

    return 0;
}

bool AdrestProcessModule::is_video_mtid(uint32_t mt_id) {
    std::set<uint32_t> video_mtid_set;
    video_mtid_set.insert(SB_ERECT_VIDEO_DOWNLOAD_STYLENO);
    video_mtid_set.insert(SB_ERECT_VIDEO_SYTLENO);
    video_mtid_set.insert(APP_DOWNLOAD_BIG_PIC_VIDEO_STYLENO);
    video_mtid_set.insert(SB_WAP_BIG_PIC_VIDEO_STYLENO);

    if (g_switches_on(enable_add_open_screen_video_mt)) {
        video_mtid_set.insert(BES_OPEN_SCREEN_VIDEO_LINK);
        video_mtid_set.insert(BES_OPEN_SCREEN_VIDEO_DOWNLOAD);
    }    

    if (video_mtid_set.find(mt_id) == video_mtid_set.end()) {
        CDEBUG_LOG("mtid[%u] not video_mt_id", mt_id);
        return false;
    }

    return true;
}

// 插入视频信息
int AdrestProcessModule::assign_video_info(
        advt_data_t* adv_data,
        uint64_t video_sign,
        uint32_t mt_id) {
    CHECK_STAT(adv_data != NULL, -1, "adv is null");
    try {
        adrest_program_info_t& program_info = 
            adv_data->program_video_map[video_sign];
        try {
            uint32_t content_size = program_info.content.size();
            if (content_size != 4) {
                CWARNING_LOG("adv[%lu] video material[%u] size error!", adv_data->idea_id, content_size);
                return -1;
            }

            adv_data->program_video_id = program_info.element_id;
            CDEBUG_LOG("select video success, video_id[%lu]",
                    program_info.element_id);
            
            adv_data->pro_pic.clear();

            adv_data->pro_pic.push_back(program_info.content[2]);
            adv_data->program_video_sign = video_sign;
            adv_data->video_sign = video_sign;
            
            if (g_switches_on(program_fix_program_video_adv_clear)) {
                adv_data->pro_video.clear();
            }
            if (g_switches_on(prog_idea_fix_video_frame_csid64)) {
                // 视频封面帧csid64修复（程序化创意一阶段封面帧为首张图）
                if (program_info.frame_csid.size() > 0) {
                    adv_data->pic_csid64.clear();
                    uint64_t frame_csid = csid_to_uint64(program_info.frame_csid[0]);
                    adv_data->pic_csid64.push_back(frame_csid);
                    CDEBUG_LOG("adrest prog adv[%lu] assign video frame_csid[%lu]", 
                            adv_data->idea_id, frame_csid);
                }
            }

            adv_data->pro_video.push_back(program_info.content[0]);
            adv_data->pro_video.push_back(program_info.content[1]);
            adv_data->pro_video.push_back(program_info.content[2]);
            adv_data->pro_video.push_back(program_info.content[3]);
            CDEBUG_LOG("adv[%lu] select video success, video_url[%s] video_id[%s] poster_url[%s] duration[%s]",
                    adv_data->idea_id, program_info.content[0].c_str(), program_info.content[1].c_str(),
                    program_info.content[2].c_str(), program_info.content[3].c_str());
            adv_data->mt_id = mt_id;

            // archi_tag
            if (g_switches_on(program_architecture_master_base)) {
                adv_data->archi_tag = program_info.archi_tag;
                CDEBUG_LOG("adv[%lu] set archi_tag[%d] by ee", adv_data->idea_id, adv_data->archi_tag);
            }
        } catch(...) {
            return -1;
        }
    } catch(...) {
        return -1;
    }

    return 0;
}

int AdrestProcessModule::assign_title_info(
        advt_data_t* new_adv,
        uint64_t title_sign) {
    if (new_adv == NULL) {
        return -1;
    }
    adrest_program_info_t& program_info = new_adv->program_title_map[title_sign];
    if (program_info.content.empty()) {
        return -1;
    }
    new_adv->title = program_info.content[0].c_str();
    CDEBUG_LOG("adv[%lu] title_sign[%lu] before replace", new_adv->idea_id, new_adv->title_sign);
    new_adv->title_sign = title_sign;
    CDEBUG_LOG("adv[%lu] title_sign[%lu] after replace", new_adv->idea_id, new_adv->title_sign);
    new_adv->program_strategy = PROGRAM_RANDOM;
    CDEBUG_LOG("adv[%lu] title_id[%lu] before replace", new_adv->idea_id, new_adv->program_title_id);
    new_adv->program_title_id = program_info.element_id;
    CDEBUG_LOG("adv[%lu] title_id[%lu] after replace", new_adv->idea_id, new_adv->program_title_id);
    
    return 0;
}
// 获取程序化创意物料集合
int AdrestProcessModule::get_material_set(
        im::remix::QueryContext* q_ctx, advt_data_t* adv) {
    CHECK_STAT(q_ctx != NULL && adv != NULL, -1, "invalid q_ctx, adv");
    ThreadData& td = TD(q_ctx);
    aspreq_data_t& aspreq_data = td.aspreq_data;
    if (!adv->is_program_idea) {
        return -1;
    }
    
    adv->universe_title_sign_vec.reserve(PR_TITLE_NUM);
    adv->universe_small_pic_vec.reserve(PR_PIC_VIDEO_NUM);
    adv->universe_big_pic_vec.reserve(PR_PIC_VIDEO_NUM);
    adv->universe_set_pic_vec.reserve(PR_PIC_VIDEO_NUM);
    adv->universe_multi_pic_vec.reserve(PR_SMALL_THREE_PIC__NUM);
    adv->universe_landscape_video_vec.reserve(PR_PIC_VIDEO_NUM);
    adv->universe_portrate_video_vec.reserve(PR_PIC_VIDEO_NUM);
    CDEBUG_LOG("get memeory for universe_xxx_pic_vec");


    // 获取title全集
    std::map<uint64_t, adrest_program_info_t>::iterator title_it =
        adv->program_title_map.begin();
    for (; title_it != adv->program_title_map.end(); ++title_it) {
        uint64_t title_sign = title_it->first;
        adv->universe_title_sign_vec.push_back(title_sign);
    }

    CDEBUG_LOG("universe_title_sign_vec size[%u]", adv->universe_title_sign_vec.size());
    
    // 获取图片全集
    std::map<std::string, adrest_program_info_t>::iterator pic_it =
        adv->program_csid_map.begin();
    for (; pic_it != adv->program_csid_map.end(); ++pic_it) {
        adrest_program_info_t& pinfo = pic_it->second;
        uint32_t etype = pinfo.etype;
        uint32_t pic_mt_id = 0;
        switch (etype) {
            case SMALL_PIC:
                adv->universe_small_pic_vec.push_back(pic_it->first);
                if (g_switches_on(add_prog_mt_id_to_map)) {
                    pic_mt_id = adv->is_program_download_mt ?
                        APP_DOWNLOAD_SMALL_PIC_STYLENO : SB_WAP_SINGLE_PIC_STYLENO;
                }
                break;
            case BIG_PIC:
                adv->universe_big_pic_vec.push_back(pic_it->first);
                if (g_switches_on(add_prog_mt_id_to_map)) {
                    pic_mt_id = adv->is_program_download_mt ?
                        APP_DOWNLOAD_LARGE_PIC_STYLENO : SB_WAP_BIG_PIC_STYLENO;
                }
                break;
            case PIC_SET:
                adv->universe_set_pic_vec.push_back(pic_it->first);
                if (g_switches_on(add_prog_mt_id_to_map)) {
                    pic_mt_id = adv->is_program_download_mt ?
                        APP_DOWNLOAD_MULTI_PIC_STYLENO : SB_WAP_MULTI_PIC_STYLENO;
                }
                break;
            default:
                break;
        }

        if (g_switches_on(animation_style)) {
            if (etype == ANIMATION_PIC1 || etype == ANIMATION_PIC2 || etype == ANIMATION_PIC3) {
                if (adv->universe_pic_vec_map.find(etype) != adv->universe_pic_vec_map.end()) {
                    adv->universe_pic_vec_map[etype].push_back(pic_it->first);
                } else {
                    std::vector<std::string> pic_vec;
                    pic_vec.push_back(pic_it->first);
                    adv->universe_pic_vec_map[etype] = pic_vec;
                }
            }
            pic_mt_id = get_mt_from_etype(adv->is_program_download_mt, etype);
        }

        if (g_switches_on(add_prog_mt_id_to_map)) {
            pinfo.pic_video_mt_id = pic_mt_id;
            CDEBUG_LOG("adv:[%lu] element_id:[%lu] mt_id:[%u]", adv->idea_id, pinfo.element_id, pic_mt_id);
        }

    }

    // 获取视频全集
    std::map<uint64_t, adrest_program_info_t>::iterator video_it = 
        adv->program_video_map.begin();
    for (; video_it != adv->program_video_map.end(); ++video_it) {
        adrest_program_info_t& pinfo = video_it->second;
        uint32_t etype = pinfo.etype;
        uint32_t video_mt_id = 0;
        switch (etype) {
            case VIDEO_NORMAL:
                adv->universe_landscape_video_vec.push_back(video_it->first);
                if (g_switches_on(add_prog_mt_id_to_map)) {
                    video_mt_id = adv->is_program_download_mt ?
                        APP_DOWNLOAD_BIG_PIC_VIDEO_STYLENO : SB_WAP_BIG_PIC_VIDEO_STYLENO;
                }
                break;
            case VIDEO_ERECT:
                adv->universe_portrate_video_vec.push_back(video_it->first);
                if (g_switches_on(add_prog_mt_id_to_map)) {
                    video_mt_id = adv->is_program_download_mt ?
                        SB_ERECT_VIDEO_DOWNLOAD_STYLENO : SB_ERECT_VIDEO_SYTLENO;
                }
                break;
            default:
                break;
        }
        if (g_switches_on(add_prog_mt_id_to_map)) {
            pinfo.pic_video_mt_id = video_mt_id;
            CDEBUG_LOG("adv:[%lu] element_id:[%lu] mt_id:[%u]", adv->idea_id, pinfo.element_id, video_mt_id);
        }
    }

    CDEBUG_LOG("universe_title_sign_vec size[%u]", adv->universe_title_sign_vec.size());
    CDEBUG_LOG("universe_small_pic_vec size[%u]", adv->universe_small_pic_vec.size());
    CDEBUG_LOG("universe_big_pic_vec size[%u]", adv->universe_big_pic_vec.size());
    CDEBUG_LOG("universe_set_pic_vec size[%u]", adv->universe_set_pic_vec.size());
    CDEBUG_LOG("universe_multi_pic_vec size[%u]", adv->universe_multi_pic_vec.size());
    CDEBUG_LOG("universe_landscape_video_vec size[%u]", adv->universe_landscape_video_vec.size());
    CDEBUG_LOG("universe_portrate_video_vec size[%u]", adv->universe_portrate_video_vec.size());
    if (g_switches_on(program_funnel_update)) {
        ubmonitor::monitor_record_general_value(q_ctx, adv->universe_title_sign_vec.size() * 1.0, "universe_title_num", "program_idea");
        ubmonitor::monitor_record_general_value(q_ctx, adv->universe_small_pic_vec.size() * 1.0, "universe_small_pic_num", "program_idea");
        ubmonitor::monitor_record_general_value(q_ctx, adv->universe_big_pic_vec.size() * 1.0, "universe_big_pic_num", "program_idea");
        ubmonitor::monitor_record_general_value(q_ctx, adv->universe_set_pic_vec.size() * 1.0, "universe_set_pic_num", "program_idea");
        ubmonitor::monitor_record_general_value(q_ctx, adv->universe_multi_pic_vec.size() * 1.0, "universe_multi_pic_num", "program_idea");
        ubmonitor::monitor_record_general_value(q_ctx, adv->universe_landscape_video_vec.size() * 1.0, "universe_landscape_video_num", "program_idea");
        ubmonitor::monitor_record_general_value(q_ctx, adv->universe_portrate_video_vec.size() * 1.0, "universe_portrate_video_num", "program_idea");
    }
    if (g_switches_on(animation_style)) {
        for (std::map<uint32_t, std::vector<std::string> >::iterator map_iter = adv->universe_pic_vec_map.begin(); 
                map_iter != adv->universe_pic_vec_map.end(); ++map_iter) {
            CDEBUG_LOG("universe_pic_vec_map etype[%u] size[%u]",
                    map_iter->first, map_iter->second.size());
            if (g_switches_on(program_funnel_update)) {
                bsl::string tmp_funnel_name;
                tmp_funnel_name.appendf("universe_pic_vec%u", map_iter->first);
                ubmonitor::monitor_record_general_value(q_ctx, map_iter->second.size() * 1.0, const_cast<char*>(tmp_funnel_name.c_str()), "program_idea");
            }
        }
    }
    return 0;
}

// key:title_sign#csid, csid:csid1%csid2%csid3
bsl::string AdrestProcessModule::get_comb_key(prog_material_comb_t& comb_info) {
    bsl::string key;
    if (is_video_mtid(comb_info.mt_id)) {
        key.appendf("%lu%s%lu", comb_info.title_sign, "#", comb_info.video_sign);
    } else {
        key.appendf("%lu%s%s", comb_info.title_sign, "#", comb_info.csid.c_str());
    }

    return key;
}

// key:ideaid$title_sign#csid, csid:csid1%csid2%csid3
bsl::string AdrestProcessModule::get_comb_key_new(prog_material_comb_t& comb_info, uint64_t idea_id) {
    bsl::string key;
    if (is_video_mtid(comb_info.mt_id)) {
        key.appendf("%lu%s%lu%s%lu", idea_id, "$", comb_info.title_sign, "#", comb_info.video_sign);
        CDEBUG_LOG("program_two_stage key:[%s], idea_id:[%lu], title_sign:[%lu], video_sign:[%lu]",
            key.c_str(), idea_id, comb_info.title_sign, comb_info.video_sign);
    } else {
        key.appendf("%lu%s%lu%s%s", idea_id, "$", comb_info.title_sign, "#", comb_info.csid.c_str());
        CDEBUG_LOG("program_two_stage key:[%s], idea_id:[%lu], title_sign:[%lu], csid:[%s]",
            key.c_str(), idea_id, comb_info.title_sign, comb_info.csid.c_str());
    }

    return key;
}

// 获取广告在一阶段物料
int AdrestProcessModule::get_random_material_fir_stage(
        im::remix::QueryContext* qctx,
        advt_data_t* adv_data) {
    CHECK_STAT(qctx != NULL && adv_data != NULL, -1, "qctx | adv_data is NULL");
    uint32_t comb_vec_fir_stage_size = adv_data->comb_vec_fir_stage.size();
    //CHECK_STAT(comb_vec_fir_stage_size > 0, -1, "comb_vec_fir_stage_size error!");
    if (comb_vec_fir_stage_size  <= 0) {
        return -1;
    }
    uint32_t select_idx = get_random_index(comb_vec_fir_stage_size);
    prog_material_comb_t comb_info = adv_data->comb_vec_fir_stage[select_idx];
    if (assign_title_info(adv_data, comb_info.title_sign) == -1) {
        CDEBUG_LOG("adv[%lu] assign title info error!", adv_data->idea_id);
        return -1;
    }
    if (is_video_mtid(comb_info.mt_id)) {
        if (assign_video_info(adv_data, comb_info.video_sign, comb_info.mt_id) == -1) {
            CDEBUG_LOG("adv[%lu] assign video info error!", adv_data->idea_id);
            return -1;
        }
    } else {
        if (assign_pic_info(adv_data, comb_info.csid, comb_info.mt_id) == -1) {
            CDEBUG_LOG("adv[%lu] assign csid info error!", adv_data->idea_id);
            return -1;
        }
    }
    //一阶段标记选择组合状态
    if (g_switches_on(add_prog_stage_comb_fix)) {
        adv_data->prog_stage_comb = comb_info.stage;
    }

    CDEBUG_LOG("adv[%lu] assign material success!", adv_data->idea_id);
    
    return select_idx;
}

// 一阶段物料存储，用于基于竞胜能力的组合退场
int AdrestProcessModule::get_comb_materail_based_on_compete_to_quit(
        im::remix::QueryContext* q_ctx,
        advt_data_t* adv_data) {
    CHECK_STAT(q_ctx != NULL, -1, "q_ctx is NULL");
    CHECK_STAT(adv_data != NULL, -1, "adv_data is NULL");
    
    std::map<uint64_t, program_idea_compete_info_t>& program_idea_compete_quit_map = 
            TD(q_ctx).aspreq_data.program_idea_compete_quit_map;

    if (program_idea_compete_quit_map.find(adv_data->idea_id) !=
            program_idea_compete_quit_map.end()) {
        CDEBUG_LOG("ideaid[%lu] is already in program_idea_compete_quit_map",
                adv_data->idea_id);
        return 0;
    }

    program_idea_compete_info_t prog_idea_comb_mat;
    prog_idea_comb_mat.idea_id = adv_data->idea_id;
    prog_idea_comb_mat.mt_id = adv_data->mt_id;
    prog_idea_comb_mat.program_title_id = adv_data->program_title_id;
    CDEBUG_LOG("prog_idea_comb_mat ideaid[%lu], mt_id[%lu], title_id[%lu] insert succeed",
            prog_idea_comb_mat.idea_id, prog_idea_comb_mat.mt_id,  prog_idea_comb_mat.program_title_id);

    if (is_video_mtid(prog_idea_comb_mat.mt_id)) {
        prog_idea_comb_mat.program_video_id = adv_data->program_video_id;   
        CDEBUG_LOG("prog_idea_comb_mat ideaid[%lu], video_id[%lu] insert succeed",
                prog_idea_comb_mat.idea_id, prog_idea_comb_mat.program_video_id);
    } else {
        for (uint32_t pic_idx=0; pic_idx < adv_data->program_pic_id.size(); ++pic_idx) {
            prog_idea_comb_mat.program_pic_id.push_back(adv_data->program_pic_id[pic_idx]);
            CDEBUG_LOG("prog_idea_comb_mat ideaid[%lu], pic_id[%lu] insert succeed",
                    prog_idea_comb_mat.idea_id, adv_data->program_pic_id[pic_idx]);
        }
    }
    program_idea_compete_quit_map[adv_data->idea_id] = prog_idea_comb_mat;

    return 1;
}

// 将一阶vec所有组合放到二阶vec中
int AdrestProcessModule::fill_comb_vec_sec_stage_from_comb_vec_fir_stage (
        im::remix::QueryContext* qctx,
        advt_data_t* adv_data) {
    CHECK_STAT(qctx != NULL && adv_data != NULL, -1, "qctx | adv_data is NULL");
    CDEBUG_LOG("before fill fir_vec_size[%u] sec_vec_size[%u]",
            adv_data->comb_vec_fir_stage.size(), adv_data->comb_vec_sec_stage.size());

    int vec_fir_stage_size = adv_data->comb_vec_fir_stage.size();
    for (int idx = 0; idx < vec_fir_stage_size; ++idx) {
        prog_material_comb_t comb_info = adv_data->comb_vec_fir_stage[idx];
        adv_data->comb_vec_sec_stage.push_back(comb_info);
    }

    CDEBUG_LOG("after fill fir_vec_size[%u] sec_vec_size[%u]",
            adv_data->comb_vec_fir_stage.size(), adv_data->comb_vec_sec_stage.size());
    return 0;
}

// 将二阶vec所有组合全部放进一阶vec中
int AdrestProcessModule::assign_comb_vec_fir_stage_by_comb_vec_sec_stage (
        im::remix::QueryContext* qctx,
        advt_data_t* adv_data) {
    CHECK_STAT(qctx != NULL && adv_data != NULL, -1, "qctx | adv_data is NULL");
    CDEBUG_LOG("before assign fir_vec_size[%u] sec_vec_size[%u]",
            adv_data->comb_vec_fir_stage.size(), adv_data->comb_vec_sec_stage.size());
    
    adv_data->comb_vec_fir_stage.clear();
    adv_data->comb_vec_fir_stage.assign(adv_data->comb_vec_sec_stage.begin(), 
            adv_data->comb_vec_sec_stage.end());
    adv_data->comb_vec_sec_stage.clear();
    
    CDEBUG_LOG("after assign fir_vec_size[%u] sec_vec_size[%u]",
            adv_data->comb_vec_fir_stage.size(), adv_data->comb_vec_sec_stage.size());
    return 0;
}

// 确定使用一阶段广告还是二阶段广告
int AdrestProcessModule::adv_stage_select(
        im::remix::QueryContext* qctx,
        advt_data_t* adv_data) {
    CHECK_STAT(qctx != NULL && adv_data != NULL, -1, "qctx | adv_data is NULL");
    ThreadData& td = TD(qctx);
    float prob = uniform();

    // 将一阶vec所有组合放到二阶vec最后
    if (g_switches_on(prog_batch_comb_reset_stage2_vec)) {
        fill_comb_vec_sec_stage_from_comb_vec_fir_stage(qctx, adv_data);
    }

    // fix: 如果二阶段组合为空，切换成走一阶随机逻辑
    if ((prob >= td.select_fir_stage_prob && !(g_switches_on(fix_sec_empty_random) && adv_data->comb_vec_sec_stage.empty()))
            || adv_data->comb_vec_fir_stage.empty()) {
        CDEBUG_LOG("adv[%lu] select sec stage adv with prod[%.3f] and td[%.3f] comb_vec_fir_stage_size[%u], return", 
                adv_data->idea_id, prob, td.select_fir_stage_prob, adv_data->comb_vec_fir_stage.size());
        if (g_switches_on(prog_batch_comb_reset_stage2_vec)) {
            // 二阶段优选，将一阶vec清空
            adv_data->comb_vec_fir_stage.clear();
        }
        return 0;
    }

    CDEBUG_LOG("adv[%lu] select fir stage adv with prod[%.3f]", 
            prob, adv_data->idea_id);
    
    // 用二阶vec所有组合替换一阶段vec组合
    if (g_switches_on(prog_batch_comb_reset_stage1_vec)) {
        assign_comb_vec_fir_stage_by_comb_vec_sec_stage(qctx, adv_data);
    }

    // 走一阶段，随机选出一组物料，作为当前广告物料
    if (get_random_material_fir_stage(qctx, adv_data) == -1) {
        CDEBUG_LOG("adv[%lu] get first stage material failed!", adv_data->idea_id);
        return -1;
    } else {
        CDEBUG_LOG("adv[%lu] get first stage material success!", adv_data->idea_id);
        adv_data->prog_go_fir_stage = true;
    }
    
    return 0;
}
//获取组合维度的离线q
char PROG_COMB_Q_DICT[] = "prog_comb_q_dict";
int AdrestProcessModule::get_prog_comb_q(
        im::remix::QueryContext* qctx,
        advt_data_t* adv, 
        prog_material_comb_t& comb) {
    
    if (qctx == NULL || adv == NULL) {
        return 0;
    }
    //拼接生成comb_q_key
    bsl::string comb_q_key = "";
    if (is_video_mtid(comb.mt_id)) { 
        if (adv->program_video_map.find(comb.video_sign) != adv->program_video_map.end()) {
            const adrest_program_info_t& pinfo = adv->program_video_map[comb.video_sign];
            if (pinfo.frame_csid.size() > 0) {
                comb_q_key.appendf("%s#%lu#%lu", pinfo.frame_csid[0].c_str(), comb.video_sign, comb.title_sign);
                CDEBUG_LOG("set program adv[%lu] comb_q_key with frame_csid %s videosign %lu titlesign %lu", \
                        adv->idea_id, pinfo.frame_csid[0].c_str(), comb.video_sign, comb.title_sign);
            } else {
                comb_q_key.appendf("%lu#%lu", comb.video_sign, comb.title_sign);
                CDEBUG_LOG("set program adv[%lu] comb_q_key with videosign %lu titlesign %lu", \
                    adv->idea_id, comb.video_sign, comb.title_sign);
            }
        } else {
            comb.comb_q = DEFAULT_COMB_Q; 
            CDEBUG_LOG("video_sign %lu not find in program_video_map, use default_comb_q", comb.video_sign); 
            return 0;
        }
    } else {
        comb_q_key.appendf("%s#%lu", comb.csid.c_str(), comb.title_sign);
        CDEBUG_LOG("set program adv[%lu] comb_q_key with csid %s titlesign %lu", adv->idea_id, \
            comb.csid.c_str(), comb.title_sign);
    }
    //查词典获取comb_q
    float ret_comb_q = DEFAULT_COMB_Q;
    feedas::dict::ProgCombQDict prog_comb_q_dict;
    if (xbuiltin::RESULT_FOUND == MDict::seek<PROG_COMB_Q_DICT,
            dict::ProgCombQDict>(comb_q_key.c_str(), &prog_comb_q_dict)) {
        ret_comb_q = prog_comb_q_dict.comb_q();
        CDEBUG_LOG("comb_q_key[%s]  get comb_q[%.3f] succeed",
                comb_q_key.c_str(), ret_comb_q);
        if (g_switches_on(comb_q_req_num_monitor)) {
            ubmonitor::monitor_record_general_value(qctx, 1.0, "get_comb_q_success_num", "program_idea");
        }
    } else {
        CDEBUG_LOG("comb_q_key[%s]  get comb_q failed use default_q[%.3f]",
            comb_q_key.c_str(), ret_comb_q);
        if (g_switches_on(comb_q_req_num_monitor)) {
            ubmonitor::monitor_record_general_value(qctx, 0.0, "get_comb_q_success_num", "program_idea");
        }
    }
    comb.comb_q = ret_comb_q;
    
    CDEBUG_LOG("program adv[%lu] comb_q_key[%s]  get comb_q[%.3f]",
            adv->idea_id, comb_q_key.c_str(), comb.comb_q); 
    return 0;
}

int AdrestProcessModule::sort_first_stage_comb(
        im::remix::QueryContext* qctx,
        advt_data_t* adv) {
    
    if (qctx == NULL || adv == NULL) {
        return 0;
    }

    uint32_t total_first_stage_comb_size = adv->comb_vec_fir_stage.size();
    CDEBUG_LOG("adv[%lu] first stage comb size[%u]", adv->idea_id, total_first_stage_comb_size);

    for (uint32_t i = 0; i < total_first_stage_comb_size; i++) {
        prog_material_comb_t& comb = adv->comb_vec_fir_stage[i];
        
        if (g_switches_on(enable_program_comb_q)) {
            //离线q组合维度预估  
            get_prog_comb_q(qctx, adv, comb);
        } else {
            float title_q = 0.1;
            float image_q = 0.1;
        
            if (adv->program_title_map.find(comb.title_sign) != adv->program_title_map.end()) {
                title_q = adv->program_title_map[comb.title_sign].element_q;
            }

            if (is_video_mtid(comb.mt_id)) {
                if (adv->program_video_map.find(comb.video_sign) != adv->program_video_map.end()) {
                    image_q = adv->program_video_map[comb.video_sign].element_q;
                }
            } else {
                if (adv->program_csid_map.find(comb.csid) != adv->program_csid_map.end()) {
                    image_q = adv->program_csid_map[comb.csid].element_q;
                }
            }   
            comb.comb_q = title_q * image_q;
        }
    }

    sort_comb_vec_by_element_q(adv);

    ThreadData& td = TD(qctx);

    for (uint32_t i = 0; i < total_first_stage_comb_size; i++) {
        if (i >= td.batch_explore_quota) {
            (adv->comb_vec_fir_stage).pop_back();
            CDEBUG_LOG("adv[%lu] pop_back one comb idx[%u]", adv->idea_id, i);
        }
    }
    return 1;
}

// 构建mtq所需物料
int AdrestProcessModule::add_material_comb_mtq(
        im::remix::QueryContext* qctx,
        advt_data_t* adv_data) {
    CHECK_STAT(qctx != NULL && adv_data != NULL, -1, "qctx | adv_data is NULL");
    uint32_t prog_material_vec_size = adv_data->comb_vec_sec_stage.size();

    ThreadData& td = TD(qctx);
    CDEBUG_LOG("best_material_vec_size[%u]", prog_material_vec_size);

    // 判断获取的最优物料vec是否符合预期
    if (prog_material_vec_size == 0) {
        CDEBUG_LOG("prog_material_vec_size error for adv[%lu]: prog_material_vec_size[%u]", 
                adv_data->idea_id, prog_material_vec_size);
        return -1;
    }

    int cnt = 0;
    int comb_num_mtq = td.comb_num_mtq;
    for (uint32_t i = 0; i < prog_material_vec_size; ++i) {
        if (cnt >= comb_num_mtq) {
            break;
        }
        dynamic_material_info ads_info;

        // 插入title信息
        ads_info.titlesign = adv_data->comb_vec_sec_stage[i].title_sign;
        CDEBUG_LOG("insert title_info[%lu] for adv[%lu]", ads_info.titlesign, adv_data->idea_id);

        //走优选复制组合阶段到dynamic_material_info
        if (g_switches_on(add_prog_stage_comb_fix)) {
            ads_info.prog_stage_comb = adv_data->comb_vec_sec_stage[i].stage;
        }
        // 插入图片|video信息
        if (is_video_mtid(adv_data->comb_vec_sec_stage[i].mt_id)) {
            uint64_t video_sign = adv_data->comb_vec_sec_stage[i].video_sign;
            if (insert_video_mtq(adv_data, video_sign, ads_info) == -1) {
                CDEBUG_LOG("get video info failed with video_sign[%lu]!", video_sign);
                continue;
            }
            CDEBUG_LOG("insert video_info[%lu] mtid[%u] for adv[%lu]", video_sign, adv_data->comb_vec_sec_stage[i].mt_id, adv_data->idea_id);
        } else {
            if (insert_pic_mtq(adv_data, adv_data->comb_vec_sec_stage[i].csid, ads_info) == -1) {
                CDEBUG_LOG("get pic info failed with video_sign[%s]!", adv_data->comb_vec_sec_stage[i].csid.c_str());
                continue;
            }
            CDEBUG_LOG("insert pic_info[%s] for adv[%lu]", adv_data->comb_vec_sec_stage[i].csid.c_str(), adv_data->idea_id);
        }

        CDEBUG_LOG("get mtq info success");
        ++cnt;
    }

    return 0;
}

int AdrestProcessModule::insert_video_mtq(
        advt_data_t* adv_data,
        uint64_t video_sign,
        dynamic_material_info& ads_info) {
    CHECK_STAT(adv_data != NULL, -1, "adv_data is NULL");
    CHECK_STAT(adv_data->program_video_map.find(video_sign) != adv_data->program_video_map.end(), 
            -1, "can not find video_sign in program_video_map");
    adrest_program_info_t prog_info = adv_data->program_video_map[video_sign];
    uint32_t content_size = prog_info.content.size();
    CDEBUG_LOG("content_size[%u] for sign[%lu]", content_size, video_sign);
    CHECK_STAT(content_size == 4, -1, "content_size error for video!");
    if (g_switches_on(program_idea_support_frame) && g_switches_on(multi_frame_for_program)) {
        uint32_t frame_sign_size = prog_info.frame_sign.size();
        uint32_t frame_csid_size = prog_info.frame_csid.size();
        uint32_t frame_url_size = prog_info.frame_url.size();  
        if (frame_sign_size != frame_csid_size ||
                frame_sign_size != frame_url_size) {
            return -1;
        }
        for (uint32_t idx = 0; idx < frame_url_size; idx++) {
            ads_info.prog_adv = true;
            ads_info.pic_type = prog_info.etype;
            ads_info.videosign = video_sign;
            ads_info.url_vec.clear();
            ads_info.url_vec.push_back(prog_info.frame_url[idx]);
            ads_info.csid = prog_info.frame_csid[idx];
            adv_data->dynamic_ads_list.push_back(ads_info);
        }
    } else {
        ads_info.prog_adv = true;
        ads_info.pic_type = prog_info.etype;
        ads_info.videosign = video_sign;
        adv_data->dynamic_ads_list.push_back(ads_info);
    }

    return 0;
}

int AdrestProcessModule::insert_pic_mtq(
        advt_data_t* adv_data,
        std::string csid,
        dynamic_material_info& ads_info) {
    CHECK_STAT(adv_data != NULL, -1, "adv_data is NULL");
    CHECK_STAT(!csid.empty(), -1, "csid is null");
    CHECK_STAT(adv_data->program_csid_map.find(csid) != adv_data->program_csid_map.end(), 
            -1, "can not find csid in program_csid_map");
    adrest_program_info_t prog_info = adv_data->program_csid_map[csid];
    CHECK_STAT(prog_info.content.size() != 0, -1, "content size is 0!");
    ads_info.url_vec.assign(prog_info.content.begin(), prog_info.content.end());
    ads_info.csid = prog_info.pic_sign_mtq;
    ads_info.prog_adv = true;
    ads_info.pic_type = prog_info.etype;
    ads_info.prog_csid = csid;

    adv_data->dynamic_ads_list.push_back(ads_info);
    CDEBUG_LOG("add pic info success");

    return 0;
}

//char ADVANCED_STYLE_INFO[] = "advanced_style_info";
char ADVANCED_STYLE_THOMPSON_DATA_DICT[] = "advanced_style_thompson_data_dict";
int AdrestProcessModule:: advanced_style_plugin_by_thompson(
    advt_data_t* adv, 
    im::remix::QueryContext* q_ctx, 
    int src_id) {
    if (adv == NULL || q_ctx == NULL){
        return 0;
    }
    uint32_t baidulite = TD(q_ctx).aspreq_data.baidulite;
    if (baidulite == 1) {
        CDEBUG_LOG("baidulite[%u] disuse", baidulite);
        return 0;
    }

    if (adv->is_program_idea) {
        return 0;
    }

    // 判断mt_id是否在白名单中
    if (PD()->global_params_conf->has_advanced_style_thompson_opt_mtids()) {
        if (!is_src_in_config(PD()->global_params_conf->advanced_style_thompson_opt_mtids(), adv->mt_id)) {
            CDEBUG_LOG("mt_id[%d] not in advanced_style_thompson_opt_mtids", adv->mt_id);
            return 0;
        }
    }
   dict::AdvancedStyleThompsonDataDict advanced_style_thompson_data_res;
    if (MDict::seek<ADVANCED_STYLE_THOMPSON_DATA_DICT,
            dict::AdvancedStyleThompsonDataDict>(adv->idea_id, &advanced_style_thompson_data_res) != xbuiltin::RESULT_FOUND) {
        return 0;
    } else {
        CDEBUG_LOG("adv:[%lu]  hit advanced style dict",adv->idea_id);
    }
    uint64_t select_advanced_mt_id = 0;
    std::string select_advanced_style_json = "";
    std::map<uint64_t,thompson_opt_info_t> thompson_opt_info_list;
    get_advanced_style_eshow_clk_conv(adv,advanced_style_thompson_data_res,thompson_opt_info_list);
    if (thompson_opt_info_list.empty()) {
        return 0;
    } 
    advanced_style_thompson_opt(thompson_opt_info_list, adv,select_advanced_mt_id,select_advanced_style_json);
    if (select_advanced_mt_id == adv->mt_id ||select_advanced_style_json.empty()) {
        CDEBUG_LOG("the idea_id=[%lu] has no advanced style data,mt_id=[%lu],json=[%s]", 
            adv->idea_id,select_advanced_mt_id,select_advanced_style_json.c_str());
        return 0;
    } 
    advanced_style_info newstyle_info;
    newstyle_info.mt_json = select_advanced_style_json.c_str();
    const AdvancedMtProcessInfo* advanced_mt_info = PD()->get_advanced_mt_desc(select_advanced_mt_id);
    if (advanced_mt_info == NULL
        || !is_src_in_config(advanced_mt_info->srcid_list(), src_id)) {
        CDEBUG_LOG("the mt id [%lu]in not in the conf", select_advanced_mt_id);
        return 0;
    }

    // 前置上游下发样式黑名单的过滤
    if (g_switches_on(enable_prepose_advanced_style_mt_filter)) {
        bsl::string adv_mts = "";
        adv_mts.appendf("%u", select_advanced_mt_id);
        bsl::string ori_mts = adv_mts;

        // 主样式的过滤
        if (hit_blacklist_mt(q_ctx, adv_mts)) {
            CDEBUG_LOG("adv[%lu] select_advanced_mt_id[%u] hit blacklist mt and is filtered",\
                    adv->idea_id, select_advanced_mt_id);
            return 0;
        }
        // 叠加样式的过滤
        std::vector<adrest_newstyle_info_t>::iterator newstyle_item =
                adv->adrest_newstyle_list.begin();
        for (; newstyle_item != adv->adrest_newstyle_list.end(); newstyle_item++) {
            adv_mts = ori_mts; // 还原主样式
            adv_mts.appendf(",%u", newstyle_item->newstyle_id);
            if (hit_blacklist_mt(q_ctx, adv_mts)) {
                CDEBUG_LOG("adv[%lu] select_advanced_mt_id[%u] hit blacklist mt and is filtered",\
                        adv->idea_id, select_advanced_mt_id);
                return 0;
            }
        }
    }

    std::vector<uint32_t> plug_id_list;
    int plug_info_size = advanced_mt_info->plug_info_size();
    for (int i = 0; i < plug_info_size; ++i) {
        plug_id_list.push_back(advanced_mt_info->plug_info(i).plug_id());
        CDEBUG_LOG("adv[%lu] with advanced_mt[%u] add advanced style plugin[%d]", adv->idea_id, select_advanced_mt_id,
                advanced_mt_info->plug_info(i).plug_id());
    }
    newstyle_info.plug_id_list = plug_id_list;
    adv->advanced_style = newstyle_info;
    adv->advanced_mt_id = select_advanced_mt_id;
    if (g_switches_on(fix_advanced_style_mt_id)) {
        adv->mt_id = adv->advanced_mt_id;
        CDEBUG_LOG("adv[%lu] change mtid[%u] to advanced style[%u] in adrest process", 
            adv->idea_id, adv->ori_mt_id, adv->mt_id);
    }
    CDEBUG_LOG("hit dict adv[%lu] add advanced mt_id[%u] mt_json[%s]",
            adv->idea_id, adv->advanced_mt_id, newstyle_info.mt_json.c_str());
    return 0;
}

int AdrestProcessModule::get_advanced_style_eshow_clk_conv(
        advt_data_t* adv_data,
        dict::AdvancedStyleThompsonDataDict& thompson_data_res,
        std::map<uint64_t,thompson_opt_info_t>& thompson_opt_info_list) {
    int advanced_style_size = thompson_data_res.advanced_style_list_size();
    for (int data_idx = 0; data_idx < advanced_style_size; ++data_idx) {
        CDEBUG_LOG("the set thompson data execute");
        try {
            dict::AdvancedStyleThompsonData thompson_data;
            thompson_data = thompson_data_res.advanced_style_list(data_idx);
            if (!thompson_data.has_advanced_mt_id() || !thompson_data.has_eshow() 
                || !thompson_data.has_click() || !thompson_data.has_cvr()) {
                CDEBUG_LOG("adv[%lu], thompson_data[%d] miss field",
                        adv_data->idea_id, data_idx);
                continue;
            }
            uint64_t advanced_mt_id = thompson_data.advanced_mt_id();
            uint64_t eshow = thompson_data.eshow();
            uint64_t click = thompson_data.click();
            float cvr = thompson_data.cvr();
            std::string style_json = "";
            if(advanced_mt_id != adv_data->mt_id) {
                if(thompson_data.has_style_json()) {
                    style_json = thompson_data.style_json().c_str();
                }
                if (style_json.empty()) {
                    continue;
                }
            }
            thompson_opt_info_t thompson_opt_info;
            thompson_opt_info.clear();
            thompson_opt_info.set(eshow, click, cvr, style_json);
            thompson_opt_info_list.insert(make_pair(advanced_mt_id, thompson_opt_info));
             CDEBUG_LOG("set the thompson data success mt_id=[%lu],eshow=[%lu],click=[%lu],cvr=[%.2f],json=[%s]", 
                advanced_mt_id,eshow,click,cvr,style_json.c_str());
        }catch (...) {
            CWARNING_LOG("parse dict failed idea_id[%lu]", adv_data->idea_id);
            continue;
        }
    }
    return 0;
}
int AdrestProcessModule::advanced_style_thompson_opt(
        std::map<uint64_t,thompson_opt_info_t>& thompson_opt_info_list, 
        advt_data_t* adv_data,
        uint64_t& select_advanced_mt_id,
        std::string& select_advanced_json_style) {
    double max_beta_val = 0;
    int thompson_opt_info_list_size = thompson_opt_info_list.size();
    if(thompson_opt_info_list_size <= 0) {
        return 0;
    }
    std::vector<uint64_t> cold_boot_list;
    std::vector<uint64_t> thompson_opt_list;
    std::map<uint64_t,thompson_opt_info_t>::iterator iter;
    uint64_t confi_eshow = PD()->global_params_conf->advanced_style_confi_eshow();
    uint64_t confi_click = PD()->global_params_conf->advanced_style_confi_click();
    for (iter = thompson_opt_info_list.begin(); iter != thompson_opt_info_list.end(); ++iter) {
        try {
            uint64_t advanced_mt_id = iter->first;
            thompson_opt_info_t thompson_data = iter->second;
            uint64_t eshow = thompson_data.get_eshow();
            uint64_t click = thompson_data.get_click();
            float cvr = thompson_data.get_cvr();
            if ((eshow < confi_eshow && click < confi_click) || eshow == 0 || click == 0 ) {
                cold_boot_list.push_back(advanced_mt_id);
                CDEBUG_LOG("advanced style[%d] eshow[%lu] or click[%lu] unbelievable and need cold boot", advanced_mt_id, eshow, click);
                continue;
            } else {
                thompson_opt_list.push_back(advanced_mt_id);
                CDEBUG_LOG("advanced style[%d] eshow[%lu] or click[%lu] believable and enter the thompson opt", advanced_mt_id, eshow, click);
                double beta_val = 0;
                double beta_val_cali = 0;
                beta_val = beta(eshow, click);
                beta_val_cali = beta_val * cvr;
                CDEBUG_LOG("beta_val=[%.5f],beta_val_cali=[%.5f],max_beta_val=[%.5f],mt_id=[%lu]", 
                    beta_val,beta_val_cali,max_beta_val,advanced_mt_id);
                if (beta_val_cali > max_beta_val) {
                    max_beta_val = beta_val_cali;
                    std::string advanced_json_style = thompson_data.get_key();
                    select_advanced_mt_id  = advanced_mt_id;
                    select_advanced_json_style = advanced_json_style;
                    continue;
                }   
            }
        } catch(...) {
            CWARNING_LOG("select advanced mt id failed idea_id[%lu]", adv_data->idea_id);
            continue;
        }
    }
    int cold_boot_num = cold_boot_list.size();
    int thompson_opt_num = thompson_opt_list.size();
    int partition = (rand() % thompson_opt_info_list_size) + 1;
    if(FLAGS_bda_test) {
        partition = 1;
    }
    CDEBUG_LOG("list_num=[%d],cold_boot_num=[%d],thomposn_opt_num=[%d],partition=[%d]",
       thompson_opt_info_list_size,cold_boot_num,thompson_opt_num, partition);
    if (partition <= cold_boot_num) {
        CDEBUG_LOG("enter the cold boot and cold_boot_num=[%d]", cold_boot_num);
        int select_index = rand() % cold_boot_num;
        if(FLAGS_bda_test) {
            select_index = 0;
        }
        uint64_t advanced_mt_id = cold_boot_list[select_index];
        CDEBUG_LOG("the random index=[%d] and mt id=[%lu]",select_index, advanced_mt_id);
        thompson_opt_info_t thompson_data = thompson_opt_info_list[advanced_mt_id];
        std::string advanced_json_style = thompson_data.get_key();
        select_advanced_mt_id  = advanced_mt_id;
        select_advanced_json_style = advanced_json_style;
    } else {
        CDEBUG_LOG("enter the thompson opt mt_id =[%lu]", select_advanced_mt_id);
    }
    return 0;
}

// 闪投程序化创意广告在此处渲染
int AdrestProcessModule::parse_pastore_program_response(
        im::remix::QueryContext* q_ctx, advt_data_t* adv,
        const feed::SeekAdInfoResSetItem& adrest_item) {
    CHECK_STAT(q_ctx != NULL && adv != NULL, -1, "invalid q_ctx | adv");
    ThreadData& td = TD(q_ctx);
    int src_id = td.aspreq_data.src_id[0];

    PaAdrestProcessQueryCtx* pa_adrest_ctx =
        dynamic_cast<PaAdrestProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, PaAdrestProcessModule));
    CHECK_FATAL_RETURN(pa_adrest_ctx != NULL);

    uint32_t element_size = adrest_item.element_item_size();

    CDEBUG_LOG("inside pastore refactor logic, is_pa_refactor[%d], is_store_refactor[%d]",
            adv->is_pa_refactor, adv->is_store_refactor);

    for (uint32_t elem_idx = 0; elem_idx < element_size; ++elem_idx) {
        if (parse_pastore_program_idea(
            q_ctx, *adv, adrest_item.element_item(elem_idx)) != 0) {
            CWARNING_LOG("failed to parse pastore program idea");
            continue;
        }
    }

    if (adv->is_pa_refactor) {
        if (process_pa_program_idea(q_ctx, pa_adrest_ctx, *adv) != 0) {
            CWARNING_LOG("pastore process program element failed");
            return -1;
        }
    }

    if (adv->is_store_refactor) {
        if (render_store(q_ctx, pa_adrest_ctx, *adv) != 0) {
            CWARNING_LOG("render store failed");
            return -1;
        }
    }

    return 0;
}

int AdrestProcessModule::parse_pastore_program_idea(
        im::remix::QueryContext* q_ctx, advt_data_t& adv,
        const feed::ProgramElementResItem& program_item) {
    PaAdrestProcessQueryCtx* pa_adrest_ctx =
        dynamic_cast<PaAdrestProcessQueryCtx*>(GET_MODULE_CONTEXT(q_ctx, PaAdrestProcessModule));
    CHECK_FATAL_RETURN(pa_adrest_ctx != NULL);

    CDEBUG_LOG("parse pastore program idea");
    return pa_adrest_ctx->parse_program_idea_element(adv, program_item);
}

int AdrestProcessModule::process_pa_program_idea(
        im::remix::QueryContext* ctx,
        PaAdrestProcessQueryCtx* pa_adrest_ctx, advt_data_t& adv) {
    if (g_switches_on(enable_pa_filter_adrest_fail)) {
        // 程序化创意广告重新置为有效
        adv.set_pastore_valid();
    }

    if (render_pa_prog_idea(ctx, pa_adrest_ctx, adv) != 0) {
        CWARNING_LOG("failed to render pa program idea");
        return -1;
    }
    if (render_pa_prog_image(ctx, pa_adrest_ctx, adv) != 0) {
        CWARNING_LOG("failed to render pa program image");
        return -1;
    }
    if (render_pa_prog(ctx, pa_adrest_ctx, adv) != 0) {
        CWARNING_LOG("failed to render pa program");
        return -1;
    }
    if (pack_pa_prog_result(ctx, pa_adrest_ctx, adv) != 0) {
        CWARNING_LOG("failed to pack pa program result");
        return -1;
    }
   
    return 0;
}

int AdrestProcessModule::render_pa_prog_idea(
        im::remix::QueryContext* ctx,
        PaAdrestProcessQueryCtx* pa_adrest_ctx, advt_data_t& adv) {
    CHECK_FATAL_RETURN(ctx != NULL && pa_adrest_ctx != NULL);

    int ret = pa_adrest_ctx->process_one_ad_idea(ctx, adv);
    if (ret != 0) {
        if (adv.is_valid_pastore) {
            adv.set_pastore_invalid(PA_RENDER_IDEA_FAILED_FLT_NUM);
        }
    }

    CDEBUG_LOG("adv[%llu] idea_id[%llu] pa prog after render idea, ret[%d]", 
            adv.winfo_id, adv.idea_id, ret);
    return ret;
}

int AdrestProcessModule::render_pa_prog_image(
        im::remix::QueryContext* ctx,
        PaAdrestProcessQueryCtx* pa_adrest_ctx, advt_data_t& adv) {
    CHECK_FATAL_RETURN(ctx != NULL && pa_adrest_ctx != NULL);
    
    if (adv.ad_type != pa::dsp::interface::PRODUCT_CREATIVE
        && adv.ad_type != pa::dsp::interface::ECOMMENCE_STORE_CAMPAIGN) {
        CDEBUG_LOG("pa prog not product_creative, skip render_image_mod");
        return 0;
    }
    
    int ret = pa_adrest_ctx->process_one_ad_image(ctx, adv);
    if (ret != 0) {
        if (adv.is_valid_pastore) {
            adv.set_pastore_invalid(PA_RENDER_IMAGE_FAILED_FLT_NUM);
        }
    }

    CDEBUG_LOG("adv[%llu] idea_id[%llu] pa prog after render image, ret[%d]", 
            adv.winfo_id, adv.idea_id, ret);
    return ret;
}

int AdrestProcessModule::render_pa_prog(
        im::remix::QueryContext* ctx,
        PaAdrestProcessQueryCtx* pa_adrest_ctx, advt_data_t& adv) {
    CHECK_FATAL_RETURN(ctx != NULL && pa_adrest_ctx != NULL);
    
    if (pa_adrest_ctx->process_one_ad_content(ctx, adv) != 0) {
        CWARNING_LOG("render mt content failed.");
        adv.set_pastore_invalid(PA_RENDER_FAILED_FLT_NUM);
        return -1;
    }
    PaIdea* idea = pa_adrest_ctx->get_pa_idea(adv.idea_id);

    CHECK_FATAL_RETURN(idea != NULL);
    // 填充adv.ori_pa_program_list
    pack_pastore_prog_element(adv, idea);

    CDEBUG_LOG("pa prog adv[%llu] idea_id[%llu] mtid[%llu] final click_url[%s] "
                "show_url[%s] title[%s] desc[%s] mt_content[%s]",
                adv.winfo_id, adv.idea_id, adv.pa_mt_id, idea->final_click_url, idea->final_show_url, 
                idea->final_title, idea->final_desc, idea->final_mt_content);
    return 0;
}

int AdrestProcessModule::pack_pa_prog_result(
        im::remix::QueryContext* ctx,
        PaAdrestProcessQueryCtx* pa_adrest_ctx, advt_data_t& adv) {
    int ret = pa_adrest_ctx->pack_one_ad(ctx, adv);
    if (ret != 0) {
        // pack_one_ad 内部会打过滤
        CWARNING_LOG("failed to pack one ad[%llu]", adv.winfo_id);
    }

    CDEBUG_LOG("adv[%llu] idea_id[%llu] pa prog after pack adv, ret[%d]",
            adv.winfo_id, adv.idea_id, ret);
    return ret;
}

template <typename T>
int AdrestProcessModule::pack_pastore_prog_element(advt_data_t& adv, T* idea) {
    for (auto & element : idea->program_element_item_list) {
        if (!element.is_valid) {
            continue;
        }
        // 对渲染结果进行排序
        std::vector<std::string> ordered_content_after_render;
        if (get_ordered_content_after_render(
                    element, ordered_content_after_render) < 0) {
            continue;
        }
        CDEBUG_LOG("content size:%d", ordered_content_after_render.size());
        adv.ori_pa_program_list.emplace_back(feed::ProgramElementResItem());
        auto & resp_element = *adv.ori_pa_program_list.rbegin();
        resp_element.set_element_id(element.element_id);
        resp_element.set_etype(element.etype);
        resp_element.set_element_sign(element.bs_element->element_sign());
        CDEBUG_LOG("pack resp element, id[%llu] etype[%llu] element_sign[%llu]",
                element.element_id, element.etype, element.bs_element->element_sign());
        for (auto content : ordered_content_after_render) {
            CDEBUG_LOG("pack content:%s", content.c_str());
            resp_element.add_content(content);
        }
        for (auto pics_sign : element.bs_element->pics_sign()) {
            CDEBUG_LOG("pack pics_sign:%s", pics_sign.c_str());
            resp_element.add_pics_sign(pics_sign);
        }
        for (auto pic_csid : element.bs_element->pic_csid()) {
            CDEBUG_LOG("pack pic_csid:%s", pic_csid.c_str());
            resp_element.add_pic_csid(pic_csid);
        }
    }

    return 0;
}

template <typename T>
int AdrestProcessModule::get_ordered_content_after_render(
            T& element, std::vector<std::string>& ordered_content_after_render) {
    if (element.is_video_element()) {
        if (!element.content_after_render_map.seek(IDEA_VIDEO_KEY_SIGN)) {
            CWARNING_LOG("IDEA_VIDEO_KEY key miss");
            return -1;
        }
        if (!element.content_after_render_map.seek(VIDEO_ID_KEY_SIGN)) {
            CWARNING_LOG("VIDEO_ID key miss");
            return -1;
        }
        if (!element.content_after_render_map.seek(IMAGEURL_1_KEY_SIGN)) {
            CWARNING_LOG("IDEA_IMAGE_KEY key miss");
            return -1;
        }
        if (!element.content_after_render_map.seek(DURATION_KEY_SIGN)) {
            CWARNING_LOG("DURATION key miss");
            return -1;
        }
        // 视频元素content按1:视频url,2:videoid,3:picUrl,4:videoDuration排序
        ordered_content_after_render.emplace_back(
                element.content_after_render_map[IDEA_VIDEO_KEY_SIGN]);
        ordered_content_after_render.emplace_back(
                element.content_after_render_map[VIDEO_ID_KEY_SIGN]);
        ordered_content_after_render.emplace_back(
                element.content_after_render_map[IMAGEURL_1_KEY_SIGN]);
        ordered_content_after_render.emplace_back(
                element.content_after_render_map[DURATION_KEY_SIGN]);
    } else {
        if (element.is_title_element()) {
            ordered_content_after_render.emplace_back(
                    element.content_after_render_map[title_sign()]);
            CDEBUG_LOG("image title: %s", element.content_after_render_map[title_sign()]);
        }

        for (auto & image_desc : element.image_field_vec) {
            uint64_t image_key = create_sign64(image_desc.key);
            if (!element.content_after_render_map.seek(image_key)) {
                CWARNING_LOG("image key miss");
                return -1;
            }
            ordered_content_after_render.emplace_back(
                element.content_after_render_map[image_key]
            );
            CDEBUG_LOG("image url: %s", element.content_after_render_map[image_key]);
        }
        CDEBUG_LOG("set program images in order");
    }

    return 0; 
}

// 门店广告渲染函数
int AdrestProcessModule::render_store(
        im::remix::QueryContext* q_ctx,
        PaAdrestProcessQueryCtx* ctx, advt_data_t& adv) {
    CHECK_FATAL_RETURN(ctx != NULL);
    if (!adv.is_store_refactor) {
        return 0;
    }

    CDEBUG_LOG("begin render store adv[%llu], store list size[%d]", 
            adv.winfo_id, adv.product_list.size());
    if (g_switches_on(enable_pa_filter_adrest_fail)) {
        // 重新将门店adv置为valid
        adv.set_pastore_valid();
    }

    PaIdea* idea = NULL;

    if(g_switches_on(prog_super_framework) && g_switches_on(pastore_prog_super_framework)) {
        idea = ctx->get_store_idea(adv.com_idea_id);
    } else {
        idea = ctx->get_store_idea(adv.idea_id);
    }
            
    for (uint64_t store_id : adv.product_list) {
        CDEBUG_LOG("adv[%llu] parse store[%llu]", adv.winfo_id, store_id);
        PaProduct* store = ctx->get_store(store_id);
        if (store == NULL) {
            CFATAL_LOG("failed to get store[%llu]", store_id);
            continue;
        }
        if (ctx->parse_store_by_proto(*store, adv) != 0) {
            CWARNING_LOG("store_id[%llu] parse store material failed, adv[%llu]",
                store_id, adv.winfo_id);
            continue;
        }
    }

    if (ctx->process_one_ad_idea(q_ctx, adv) != 0) {
        CWARNING_LOG("failed to render ad[%llu] idea", adv.winfo_id);
        if (adv.is_valid_pastore) {
            adv.set_pastore_invalid(PA_RENDER_IDEA_FAILED_FLT_NUM);
        }
        return -1;
    }

    if (ctx->process_one_ad_image(q_ctx, adv) != 0) {
        CWARNING_LOG("failed to render ad[%llu] image", adv.winfo_id);
        if (adv.is_valid_pastore) {
            adv.set_pastore_invalid(PA_RENDER_IMAGE_FAILED_FLT_NUM);
        }
        return -1;
    }
        
    if (ctx->process_one_ad_content(q_ctx, adv) != 0) {
        CWARNING_LOG("failed to render ad[%llu]", adv.winfo_id);
        if (adv.is_valid_pastore) {
            adv.set_pastore_invalid(PA_RENDER_FAILED_FLT_NUM);
        }
        return -1;
    }
   
    if (ctx->pack_one_ad(q_ctx, adv) != 0) {
        CWARNING_LOG("failed to pack ad result[%llu]", adv.winfo_id);
        return -1;
    }

    // pack program element
    pack_pastore_prog_element(adv, idea);

    // pack newstyle list
    pack_store_newstyle_list(adv, idea);

    CDEBUG_LOG("store adv[%llu] idea_id[%llu] mtid[%llu] final click_url[%s] "
                "show_url[%s] title[%s] desc[%s] mt_content[%s]",
                adv.winfo_id, adv.idea_id, adv.pa_mt_id, idea->final_click_url, idea->final_show_url, 
                idea->final_title, idea->final_desc, idea->final_mt_content);
    return 0;
}

int AdrestProcessModule::pack_store_newstyle_list(advt_data_t& adv, PaIdea* idea) {
    if (idea == NULL) {
        return -1;
    }

    for (const auto & attached_style : idea->attached_style_list) {
        adrest_newstyle_info_t newstyle_info;
        newstyle_info.newstyle_id = attached_style.mt_id;
        newstyle_info.mt_json = attached_style.mt_json.c_str();
        adv.adrest_newstyle_list.emplace_back(newstyle_info);
        CDEBUG_LOG("store add newstyle, newstyle_id[%llu], json[%s]",
                attached_style.mt_id, attached_style.mt_json.c_str());
    }

    return 0;
}

} // namespace feedas
} // namespace feed
#undef MOD_NAME
