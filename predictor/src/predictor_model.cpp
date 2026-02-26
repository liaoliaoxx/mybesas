/***************************************************************************
 * 
 * Copyright (c) 2018 Baidu.com, Inc. All Rights Reserved
 * 
 **************************************************************************/
 
 
 
/**
 * @file tools/src/predictor_model.cpp
 * @author wangmingxuan02(com@baidu.com)
 * @date 2018/11/30 15:50:51
 * @brief 
 *  
 **/

#include "el_common.h"
#include "data_manager_module.h"
#include "feedas_defines.h"
#include "feedas_utils.h"
#include "data_prepare.h"
#include "predictor_model.h"
#include "predictor_api.pb.h"
#include "feedas_ubmonitor.h"
#include "feeduserq_if.pb.h"
#include "ctrx_weight_item.pb.h"
#include "feedas_adv_data.h"
#include "feedas_ubmonitor.h"
#include "feedas_flow_control_manager.h"
#include "flow_control_manager.h"

namespace feed {
namespace feedas {

using feed::predictor::api::RequestInnerData;
using feed::predictor::api::ReqQueryLevel;
using feed::predictor::api::ReqInnerPairLevel;
using feed::predictor::api::ReqInnerStyleLevel;
using feed::predictor::api::ReqStyleElem;
using feed::predictor::api::ResponseData;
using feed::predictor::api::ResInstance;
using feed::predictor::api::StatisticInfo;
using feed::predictor::api::TalkDetailInfo;
using feed::predictor::api::ResQuality;
using feed::predictor::api::MtqCombData;
using feed::predictor::api::SlotCvmInfo;
using baidu::rpc::ovlexp_param_t;
using baidu::rpc::module_param_t;

static const char* PREDICTOR_NAME = "predictor";
static const char* CLKQ_NAME = "feedclkq";
static const char* DISLIKEQ_NAME = "feeddislikeq";
static const char* POSITIONQ_NAME = "feedpositionq";
static const char* POSITIONQ_UE_NAME = "feedpositionq_ue";
static const char* EXAMQ_NAME = "examq";
static const char* POSITIONQ_ESHOW_NAME = "feedpositionq_eshow";
static const char* ROIQ_NAME = "feedroiq";
static const char* FEEDROIQ_GENERAL_NAME = "feedroiq_general";
static const char* FEEDROIQ_FORM_NAME = "feedroiq_form";
static const char* FEEDROIQ_ACTIVATE_NAME = "feedroiq_activate";
static const char* FEEDROIQ_SORT_NAME = "feedroiq_sort";
static const char* UNIFIED_FEEDROIQ_ACTIVATE_NAME = "unified_feedroiq_activate";
static const char* UNIFIED_FEEDROIQ_FORM_NAME = "unified_feedroiq_form";
static const char* UNIFIED_FEEDROIQ_CREDIT_NAME = "unified_feedroiq_credit";
static const char* UNIFIED_FEEDROIQ_CREDIT_SHALLOW_NAME = "credit_shallow_cvrq";
static const char* UNIFIED_FEEDROIQ_CREDIT_DEEP_NAME = "credit_deep_cvrq";
static const char* UNIFIED_FEEDROIQ_LIVEVIDEO_NAME = "unified_feedroiq_livevideo";
static const char* UNIFIED_FEEDROIQ_LIVEVIDEO_DEEP_NAME = "unified_feedroiq_livevideo_deep";
static const char* UNIFIED_FEEDROIQ_LIVEVIDEO_PROD_NAME = "unified_feedroiq_livevideo_prod";
static const char* UNIFIED_FEEDROIQ_DXD_NAME = "unified_feedroiq_dxd";
static const char* UNIFIED_FEEDROIQ_ASSIST_NAME = "unified_feedroiq_assist";
static const char* UNIFIED_FEEDROIQ_GRADE_NAME = "unified_feedroiq_grade";
std::string MULTI_GRADE_NAME[10] = {"grade_q0", "grade_q1", "grade_q2", 
"grade_q3", "grade_q4", "grade_q5", "grade_q6", "grade_q7", "grade_q8", "grade_q9"};
static const char* UNIFIED_FEEDROIQ_LTV_NAME = "unified_feedroiq_ltv";
static const char* UNIFIED_FEEDROIQ_NOVEL_NAME = "unified_feedroiq_novel";
static const char* FEEDROIQ_DNN_FORM_NAME = "feedroiq_dnn_form";
static const char* FEEDROIQ_DNN_ACTIVATE_NAME = "feedroiq_dnn_activate";
static const char* FEEDROIQ_DNN_ECOMMERCE_NAME = "feedroiq_dnn_ecommerce";
static const char* FEEDROIQ_DNN_PAYTYPE_NAME = "feedroiq_dnn_paytype";
static const char* FEEDROIQ_MOD_UNITID_EXP_NAME = "feedroiq_mod_unitid_exp";
static const char* FEED_ASQ_NAME = "feedasq";
static const char* FEED_EQ_NAME = "feedeq";
static const char* FEED_CTRQ_NAME = "feedctrq";
static const char* FEED_NNQ_NAME = "feednn_q";
static const char* FEED_TBQ_NAME = "gxyfeedtbq";
static const char* FEED_HCQ_NAME = "feedhcq";
static const char* FEED_XQ_NAME = "feedxq";//详情页q
static const char* VIDEOFEEDCTRQ_NAME = "videofeedctrq";
static const char* VIDEOFEEDASQ_NAME = "videofeedasq";
static const char* FEED_BES_CTRQ_NAME = "feedbesq"; // 联盟流量ctrq
static const char* FEED_BES_LCTRQ_NAME = "feedbesq_lq"; // 联盟低质流量ctrq
static const char* FEED_REWARD_VIDEOQ_NAME = "rewardvideoq"; // 激励视频ctrq
static const char* FEED_REWARD_VIDEOROIQ_NAME = "rewardvideoroiq"; // 激励视频roiq
static const char* FEED_REWARD_VIDEOCTRQ_NAME = "rewardvideoctrq"; // 激励视频ctrq
static const char* FEED_REWARD_VIDEOCVRQ_NAME = "rewardvideocvrq"; // 激励视频cvrq
static const char* BES_DNN_CTRQ_NAME = "feeddnnbesq";
static const char* BES_LR_CTRQ_NAME = "feeddnnbeslq";
static const char* FEED_EPLAYQ_NAME = "feedeplayq";
static const char* FEED_NSQ_NAME = "feednsq";
static const char* FEED_NNNSQ_NAME = "feednnnsq";
static const char* FEED_BES_ROIQ_NAME = "feedbes_roiq";
static const char* FEEDBESROIHQ_NAME = "feedbesroihq";
static const char* WCONVQ_NAME = "feedwconvq";
static const char* WCONVLQ_NAME = "feedwconvlq";
static const char* FEEDSTOREROIQ_NAME = "feedstoreroiq";
static const char* FEEDCLOSEQ_NAME = "feedcloseq";
static const char* BESROIDEEPQ_NAME = "besroideepq";
static const char* FEED_E2E_CVRQ_NAME = "e2e_cvrq";
static const char* FEED_E2E_CTRQ_NAME = "e2e_ctrq";
static const char* FEED_E2E_CTCVRQ_NAME = "e2e_ctcvrq";
static const char* FEEDROIQ_LABELMODEL_CONVERTQ_NAME = "feedroiq_labelmodel_convert";
static const char* FEEDROIQ_LABELMODEL_DELAYQ_NAME = "feedroiq_labelmodel_delay";
static const char* FEEDROIQ_OCPM_NAME = "feedroiq_ocpm";
static const char* FEEDASQ_OCPM_NAME = "feedasq_ocpm";
static const char* FEED_SCVRQ_NAME = "feedscvrq";
static const char* FEEDROIQ_DEEP_NAME = "feedroiq_deep";
static const char* FEEDROIQ_GAME_NAME = "feedroiq_game";
static const char* FEEDROIQ_DEEP_GENERAL_MODEL_NAME = "feedroiq_deep_general";
static const char* BES_DEEPROIQ_MODEL_NAME = "bes_deeproiq";
static const char* BES_DEEPROILQ_MODEL_NAME = "bes_deeproilq";
static const char* BES_PAYDEEPROIQ_MODEL_NAME = "bes_paydeeproiq";
static const char* BES_RAWDEEPROIQ_MODEL_NAME = "bes_rawdeeproiq";
static const char* BES_RAWDEEPROILQ_MODEL_NAME = "bes_rawdeeproilq";
static const char* BES_REMAINDEEPROIQ_MODEL_NAME = "bes_remaindeeproiq";
static const char* BES_DELAYDEEPROIQ_MODEL_NAME = "bes_delaydeeproiq";
static const char* BES_WINQ_MODEL_NAME = "bes_winq";
static const char* BES_REMARKETQ_MODEL_NAME = "bes_remarketq";
static const char* VIDEOROIQ_NAME = "videoroiq";
static const char* FEED_TBAPPQ_NAME = "gxyfeedtbappq";
static const char* ROI_USERQ_NAME = "feedroiuserq";
static const char* CTCVR_USERQ_NAME = "ctcvruserq";
static const char* TBCTCVR_USERQ_NAME = "tbctcvruserq";
static const char* VERCTCVR_USERQ_NAME = "verctcvruserq";
static const char* DEEPROIUSERQ_NAME = "deeproiuserq";
static const char* DISLIKEUSERQ_NAME = "dislikeuserq";
static const char* INFOR_TITLEQ_NAME = "infor_titleq";
static const char* DSSM_QUERY_VEC_NAME = "feedqueryq";
static const char* FEED_USERQ_NAME = "feeduserq";
static const char* FEED_ASQ_USER_NAME = "feedasq_user_model";
static const char* FEED_USERQX_NAME = "feeduserqx";
static const char* FEED_USERQHC_NAME = "feeduserqhc";
static const char* FEED_USERQTB_NAME = "feeduserqtb";
static const char* FEED_USERQTBEXP_NAME = "feeduserqtbexp";
static const char* FEED_USERQREWARDVIDEO_NAME = "feeduserqrewardvideo";
static const char* FEED_ANNQ_NAME = "feedannq";
static const char* OCPC_USERQ_NAME = "ocpcuserq";
static const char* FEED_ELEMENTQ_NAME = "feeddnnelementq";
static const char* IMAGE_USERQ_NAME = "feeddnnimageq";
static const char* IMAGE_USERQX_NAME = "feeddnnimageqx";
static const char* IMAGE_USERQV_NAME = "feeddnnimageqv";
static const char* IMAGE_USERQ_SMALL_NAME = "feeddnnimageq_small";
static const char* IMAGE_CREDIT_USERQ_NAME = "credit_feeddnnimageq";
static const char* FEEDUNIFYSORTQ_NAME = "feedunifysortq";
static const char* FEEDBS_DEEPROIUSERQ_NAME = "feeddeeproiq";
static const char* MTQ_EPLAY_NAME = "mtq_eplay";
static const char* FEEDRICHQ_RL_NAME = "feedrichq_rl";
static const char* FEED_DEEPCFQ_NAME = "deepcfq";
static const char* VIDEOANNQ_NAME = "videoannq";
static const char* VIDEOFEEDANNQ_NAME = "videofeedannq";
static const char* NOVELANNQ_NAME = "novelannq";
static const char* TIEBAANNQ_NAME = "tiebaannq";
static const char* FEED_SIMQ_NAME = "feedrelq";
static const char* BESANNQ_NAME = "besannq";
static const char* BESSCVRANNQ_NAME = "besscvrannq";
static const char* BESCTCVRUSERQ_NAME = "besctcvruserq";
static const char* BESCVRUSERQ_NAME = "bescvruserq";
static const char* BESDEEPCVRUSERQ_NAME = "besdeepcvruserq";
static const char* PRECONVQ_NAME = "preconvq";
static const char* REACHQ_NAME = "reachq";
static const char* FEED_DISLIKEASNNQ_NAME = "feeddislikeasnnq";
static const char* FEEDPAYQ_NAME = "feedpayq";
static const char* FEEDPAYLQ_NAME = "feedpaylq";
static const char* BES_ASSISTQ_NAME = "bes_assistq";
static const char* EPLAY_CONVQ_NAME = "eplay_convq";
static const char* CEPLAYQ_NAME = "ceplayq";
static const char* FEEDECOMMPAYQ_NAME = "feedecommpayq";
static const char* K12FLQ_NAME = "k12flq";
static const char* VIDEOFEEDASQAREAHIGH_NAME = "videofeedasqarea_high";
static const char* VIDEOFEEDASQAREAMEDIAN_NAME = "videofeedasqarea_median";
static const char* VIDEOFEEDASQAREALOW_NAME = "videofeedasqarea_low";
static const char* FEEDPAYROIQ_NAME = "feedpayroiq";
static const char* GAME_SHALLOWQ_NAME = "game_shallowq";
static const char* GAME_DEEPQ_NAME = "game_deepq";
static const char* LTVQ_NAME = "ltvq";
static const char* LTVQ_MULTI_CLASS_NAME = "ltvq_multi_class";
static const char* FEEDBESROIHQ_NAME_COLDBOOST = "feedbesroihq_coldboost"; 
static const char* SLIDEQ_NAME = "slideq";
static const char* ESHOW_CONVQ_NAME = "eshow_convq";
static const char* UNIFIED_FEEDROIQ_TURNUP_NAME = "unified_feedroiq_turnup";
static const char* VC_NOVELCVRQ_NAME = "vc_novelcvrq";
static const char* VC_REWARDCVRQ_NAME = "vc_rewardcvrq";
static const char* VC_TBCVRQ_NAME = "vc_tbcvrq";
static const char* UNIFIED_FEEDROIQ_STORE_LINK_NAME = "unified_feedroiq_store_link";
static const char* FEEDPAYROIQ_WX_GAME_NAME = "feedpayroiq_wx_game";
static const char* USQ_NAME = "feedusq";
 
#define CHECK_STATUS(status) \
    do { \
        if (status < 0) { \
            CDEBUG_LOG("model [%s] exit", _model_name.c_str()); \
            return 0; \
        } \
    } while (0)

//初始化model相关的配置
int PredictorModel::init(im::gst::GSTransport* gst, bsl::mempool* mempool, 
        const NewSeparateModelConf* model_conf) {
    if (g_switches_on(fix_pointer_problem)) {
        CHECK_STAT_FATAL(model_conf != NULL && mempool != NULL, -1, "model_conf is null or mempool is null");
    }
    _model_conf = model_conf;
    if (_model_conf->has_gst_id()) {
        _gst_name = _model_conf->gst_id().c_str();
    } else {
        _gst_name = _model_conf->module_name().c_str();
    }

    _model_name = _model_conf->model_name().c_str();
    _module_name = _model_conf->module_name().c_str();
    CDEBUG_LOG("ready to init model [%s]", _model_name.c_str());
    CHECK_STAT_FATAL(gst != NULL, -1, 
        "module[%s] gst is NULL!!", _module_name.c_str());
    _channel = new(std::nothrow) im::rpc::GSTRpcChannel(gst, im::GlobalMempool::instance());
    CHECK_STAT_FATAL(_channel != NULL, -1, 
        "models[%s] _channel new failed!!", _model_name.c_str());
    SchemaExtractorManager* schema_manager = SchemaExtractorManager::instance();
    _condition = schema_manager->find_condition_handler(
            _model_conf->predict_condition().c_str());
    CHECK_STAT_FATAL(_condition != NULL, -1, "model[%s]'s condition[%s] handler not found", 
            _model_name.c_str(), _model_conf->predict_condition().c_str());

    _adv_response_handler = schema_manager->find_adv_response_handler(
            _model_conf->adv_response_handler().c_str());

    _request_data = FLAGS_enable_pb3_arena_predictor? nullptr : new(std::nothrow) RequestInnerData;
    _response_data = FLAGS_enable_pb3_arena_predictor? nullptr : new(std::nothrow) ResponseData;
    CHECK_STAT_FATAL(FLAGS_enable_pb3_arena_predictor || (_request_data != NULL && _response_data != NULL), -1, 
        "models[%s] _request_data or _response_data new failed!!", _model_name.c_str());
    _controllers.resize(0);
    _package_num = 0;
    _status = g_switches_on(predictor_schema_parallel) ? -1 : 0;
    _pair_reserved_extractor = NULL;
    _model_type = DEFAULT_MODEL; 
    _succ_num = 0;
    _req_num = 0;
    _interval = PD()->process_data_conf->predictor_kpi_interval();
    _hit_cache_adv_num = 0;
    _total_adv_num = 0;
    _send_adv_num = 0;
    _succ_adv_num = 0;
    _adv_list_without_inheritors.clear();

    gettimeofday(&update_time, NULL);

    _ecom_adv_list.clear();
    for (int i = 0; i < ECOM_MONITOR_TYPE_COUNT; ++i) {
        _ecom_adv_list.emplace_back(0);
    }
    return 0;
}

void PredictorModel::print_kpi() {
    if (_interval == 0 || _req_num == 0) return;
    timeval now_time;
    gettimeofday(&now_time, NULL);
    if (now_time.tv_sec >= update_time.tv_sec) {
        update_time.tv_sec = now_time.tv_sec + _interval;
        com_writelog("KPI", "succ_{predictor_%s}:%lu all_{predictor_%s}:%lu", _model_name.c_str(), _succ_num,
            _model_name.c_str(), _req_num);
        _succ_num = 0;
        _req_num = 0;
    }
}

int PredictorModel::finalize() {
    clear();
    if (!FLAGS_enable_pb3_arena_predictor && _request_data != NULL) {
        delete _request_data;
        _request_data = NULL;
    }
    if (!FLAGS_enable_pb3_arena_predictor && _response_data != NULL) {
        delete _response_data;
        _response_data = NULL;
    }

    if (_channel != NULL) {
        delete _channel;
        _channel = NULL;
    }

    return 0;
}

int PredictorModel::set_remain_time(im::rpc::GSTRpcChannel* channel, feed::predictor::api::RequestInnerData* req_data) {
    if (_read_time_out <= 0) {
        CDEBUG_LOG("module[%s] no need set read_time_out, because value[%lu] unvalid", _module_name.c_str(), _read_time_out);
        return 0;
    }
    im::gst::GSHandler* handler = channel->get_handler();
    if(handler == NULL) {
        CFATAL_LOG("rpc handler is NULL!");
        return 0;
    }
    handler->set_read_tmo_ms(_read_time_out);
    if (req_data != nullptr) {
        // req_data->set_model_read_timeout(_read_time_out); //trans read_timeout to predictor
    }
    CDEBUG_LOG("module[%s] channel remain time %lu", _model_name.c_str(), _read_time_out);
    return 0;
}

//发送model的请求
int PredictorModel::send(im::remix::QueryContext* q_ctx) {
    CDEBUG_LOG("ready to send model [%s]", _model_name.c_str());
    CHECK_STATUS(_status);
    _status = (q_ctx == NULL) ? -1 : 0;
    CHECK_STATUS(_status);
    _status = ovlexp_route(q_ctx);
    CHECK_STATUS(_status);

    feed::predictor::api::ApiService_Stub stub(_channel);
    if (_model_type == USERQ_MODEL 
            || _model_type == USQ_MODEL 
            || _model_type == POSITIONQ_MODEL
            || _model_type == POSITIONQ_UE_MODEL
            || _model_type == POSITIONQ_ESHOW_MODEL) {
        im::rpc::GSTRpcController* controller = new(std::nothrow)  im::rpc::GSTRpcController;
        CHECK_STAT_FATAL(controller != NULL, -1, 
            "models[%s] controller new failed!!", _model_name.c_str());
        im::gst::GSTController* gst_cntl = controller->get_transport_controller();
        CHECK_STAT_FATAL(gst_cntl != NULL, -1, 
            "models[%s] get_transport_controller failed!!", _model_name.c_str());
        gst_cntl->set_request_code(TD(q_ctx).aspreq_data.qid_64);
        _controllers.push_back(controller);
        CDEBUG_LOG("model[%s] request_data[%s]",
                 _model_name.c_str(), _request_data->ShortDebugString().c_str());

        ////////// FETE_TRACE_LOG //////////
        if (FLAGS_qa_fete_trace) {
            print_fete_trace_log(TD(q_ctx).aspreq_data.qid_64, _model_name.c_str(), 
                    FETE_TRACE_REQUEST, _request_data);
        }
        ////////// FETE_TRACE_LOG //////////

        if ((g_switches_on(enable_stra_predictor_tmo) && g_switches_on(trochi_framework) && TD(q_ctx).trochi_index_conf)
            || (g_switches_on(elastic_framework) && g_switches_on(enable_elastic_framework_on_predictor) && TD(q_ctx).elastic_manager.elastic_id())) {
            set_remain_time(_channel);
        }
        stub.inference(controller, _request_data, _response_data, NULL);
        auto* handler = gst_cntl->handler();
        if (handler && _model_name.c_str()) {
            handler->set_sub_service_name(_model_name.c_str());
        }

        return 0;
    }
    
    return 0;
}

//接收model的返回结果
int PredictorModel::recv(im::remix::QueryContext* q_ctx, model_time& mt) {
    CDEBUG_LOG("ready to recv model [%s]", _model_name.c_str());
    CHECK_STATUS(_status);
    _status = (q_ctx == NULL) ? -1 : 0;
    CHECK_STATUS(_status);

    mt.recv_wait_time.start();
    if (FLAGS_besas_enable_smart_flow 
                && g_switches_on(besas_enable_smart_flow) 
                && g_switches_on(data_prepare_stra_smart_flow)) {
        ::im::gst::QueryEnvCaptureGuard query_env;
        _channel->WaitMethodDone();
    } else {
        _channel->WaitMethodDone();
    }
    mt.recv_wait_time.end();

    return 0;
}

int PredictorModel::handle_response(im::remix::QueryContext* q_ctx, model_time& mt) {
    CHECK_STAT(nullptr != q_ctx, -1, "q_ctx nullptr");
    // 打点predictor cache命中率, 并避免adv_list为空时CHECK_STATUS(_status)返回
    if (g_switches_on(add_predictor_cache_hit_rate_in_notice)) {
        mt.hit_cache_adv_num = _hit_cache_adv_num;
        mt.total_adv_num = _total_adv_num;
    }
    // 先解析命中了predictor cache的部分, 然后在处理没命中的
    if (TD(q_ctx).pcache_info.update_predictor_cache_redis && _use_predictor_cache &&
            _hit_cache_adv_num != 0) {
        CHECK_STAT(parse_response_data_from_cache(q_ctx) == 0, -1, "parse response data from cache failed !!");
    }

    CHECK_STATUS(_status);
    if (_model_type == USERQ_MODEL 
            || _model_type == USQ_MODEL 
            || _model_type == POSITIONQ_MODEL
            || _model_type == POSITIONQ_UE_MODEL
            || _model_type == POSITIONQ_ESHOW_MODEL) {
        CHECK_STAT(_controllers.size() == 1, -1, 
            "check results_size failed !!");
        if (g_switches_on(add_predictor_rpc_details_in_notice)) {
            mt.remote_sides.emplace_back(_controllers[0]->get_downstream_peer_ip());
            mt.talk_succ.emplace_back(!_controllers[0]->Failed());
        }
        if (_controllers[0]->Failed()) {
            CWARNING_LOG("failed to get response model[%s], q_downstream_ip[%s], msg[%s]", 
                _model_name.c_str(), _controllers[0]->get_downstream_peer_ip(),
                _controllers[0]->ErrorText().c_str());
            return -1;
        }
        CDEBUG_LOG("model[%s] response_data[%s]", _model_name.c_str(),
                _response_data->ShortDebugString().c_str());
        
        ////////// FETE_TRACE_LOG //////////
        if (FLAGS_qa_fete_trace) {
            print_fete_trace_log(TD(q_ctx).aspreq_data.qid_64, _model_name.c_str(), FETE_TRACE_RESPONSE, _response_data);
        }
        ////////// FETE_TRACE_LOG //////////

        if (g_switches_on(predictor_mri)) {
            parse_mri_trace_data(_response_data, q_ctx);
        }

        if (_model_type == POSITIONQ_MODEL) {
            CDEBUG_LOG("parse_response_positionq_data_on_style_level");
            CHECK_STAT(parse_response_positionq_data_on_style_level(q_ctx) == 0, -1, "parse_response failed !!");
        } else if (_model_type == USQ_MODEL) {
            CDEBUG_LOG("ready to usq_parse_response_new");
            CHECK_STAT(usq_parse_response_new(q_ctx) == 0, -1, "parse_response failed !!");
        } else if(_model_type == POSITIONQ_UE_MODEL) {
            CDEBUG_LOG("parse_response_positionq_ue_data_on_style_level");
            CHECK_STAT(parse_response_positionq_ue_data_on_style_level(q_ctx) == 0, 
                    -1, "parse_response failed !!");
        } else if(_model_type == POSITIONQ_ESHOW_MODEL) {
            CDEBUG_LOG("parse_response_positionq_eshow_data_on_style_level");
            CHECK_STAT(parse_response_positionq_eshow_data_on_style_level(q_ctx) == 0,
                    -1, "parse_response failed !!");
        } else if (_model_type == EXAMQ_MODEL) {
            CDEBUG_LOG("parse_response_examq");
            CHECK_STAT(parse_response_examq(q_ctx) == 0,
                    -1, "parse_response failed !!");
        } else {
            CHECK_STAT(parse_response_userq_data(q_ctx) == 0, -1, "parse_response failed !!");
        }

        TD(q_ctx).predictor_status[_model_name] = MODEL_REQUEST_SUCCESS;
        _succ_num ++;
        return 0;
    }

    if (_adv_list == NULL) {
        return -1;
    } 

    CHECK_STAT(_controllers.size() == _package_num, -1, 
        "check results_size failed !!");
    int ret = 0;
    for (int idx = 0; idx < _package_num; idx++) {
        if (g_switches_on(add_predictor_rpc_details_in_notice)) {
            mt.remote_sides.emplace_back(_controllers[idx]->get_downstream_peer_ip());
            mt.talk_succ.emplace_back(!_controllers[idx]->Failed());
        }

        if (_controllers[idx]->Failed()) {
            if (g_switches_on(qa_enhance_predictor_talk_info)) {
                CWARNING_LOG("failed to get response model[%s] idx[%d], q_downstream_ip[%s], msg[%s]", 
                    _model_name.c_str(), idx, _controllers[idx]->get_downstream_peer_ip(),
                    _controllers[idx]->ErrorText().c_str());
            } else {
                CWARNING_LOG("failed to get response model[%s] idx[%d]", _model_name.c_str(), idx);
            }
            ret = -1;
            continue;
        }
        if (g_switches_on(predictor_mri)) {
            parse_mri_trace_data(_response_datas[idx], q_ctx);
        }
        int check_size = (idx < _package_num - 1) ? _package_size : _adv_list->size() - _package_size * idx;
        CHECK_STAT(_response_datas[idx]->results_size() == check_size, -1, 
            "%s check results_size failed !! results_size%d but check_size%d", _model_name.c_str(), _response_datas[idx]->results_size(), check_size);

        CDEBUG_LOG("model[%s] response_datas[%d][%s]", _model_name.c_str(), idx,
                _response_datas[idx]->ShortDebugString().c_str());

        ////////// FETE_TRACE_LOG //////////
        if (FLAGS_qa_fete_trace) {
            print_fete_trace_log(TD(q_ctx).aspreq_data.qid_64, (_model_name + "_" + std::to_string(idx)).c_str(), 
                    FETE_TRACE_RESPONSE, _response_datas[idx]);
        }
        ////////// FETE_TRACE_LOG //////////
    }

    CHECK_STAT(parse_response_data(q_ctx) == 0, -1, "parse_response failed !!");
    CHECK_STAT(ret == 0, -1, "get_response failed !!");
    TD(q_ctx).predictor_status[_model_name] = MODEL_REQUEST_SUCCESS;
    _succ_num ++;
    return 0;
}

#define PARSE_FROM_ARRAY(QNAME, TD_DATA, VALID)                              \
{                                                                            \
    if (quality.q_name() == QNAME) {                                         \
        if (TD(q_ctx).TD_DATA.ParseFromArray(quality.reserved().data(),      \
                quality.reserved().size())) {                                \
            TD(q_ctx).VALID = true;                                          \
            CDEBUG_LOG("%s user vector:[%s]", quality.q_name().c_str(),      \
                    TD(q_ctx).TD_DATA.ShortDebugString().c_str());           \
            return 0;                                                        \
        } else {                                                             \
            CDEBUG_LOG("%s q_vector parse error", quality.q_name().c_str()); \
            continue;                                                        \
        }                                                                    \
    }                                                                        \
}                                                                            \

#define CTRX_FROM_ARRAY(QNAME, TD_DATA, VALID)                               \
{                                                                            \
    if (quality.q_name() == QNAME) {                                         \
        im::ctrx::CtrXReserved image_userq_res;                              \
        if (image_userq_res.ParseFromArray(quality.reserved().data(),        \
                quality.reserved().size())) {                                \
            int user_vec_len = image_userq_res.weight_item_size();           \
            td.TD_DATA.set_vec_len(user_vec_len);                            \
            for (int i = 0; i < user_vec_len; i++) {                         \
                feeduserq_if::UserVector* p_user_vector =                    \
                    td.TD_DATA.add_user_vector();                            \
                if (p_user_vector == NULL) {                                 \
                    CFATAL_LOG("p_user_vector is null");                     \
                    return -1;                                               \
                }                                                            \
                p_user_vector->set_idx(i);                                   \
                p_user_vector->set_weight(image_userq_res.weight_item(i));   \
            }                                                                \
            td.VALID = true;                                                 \
            CDEBUG_LOG("%s user vector:[%s]", quality.q_name().c_str(),      \
                    td.TD_DATA.ShortDebugString().c_str());                  \
            return 0;                                                        \
        } else {                                                             \
            CDEBUG_LOG("%s q_vector parse error", quality.q_name().c_str()); \
            continue;                                                        \
        }                                                                    \
    }                                                                        \
}                                                                            \

int PredictorModel::parse_response_userq_data(im::remix::QueryContext* q_ctx) {
    CDEBUG_LOG("ready to parse_response model [%s]", _model_name.c_str());
    _status = (q_ctx == NULL) ? -1 : 0;
    CHECK_STATUS(_status);
    CHECK_STAT(_response_data != NULL, -1, "_response_data is NULL");
    CHECK_STAT(_response_data->results_size() != 0, -1, 
        "check results_size failed !!");
    if (_response_data->results(0).instance_error_no() != 0) {
        //在线下bda测试中屏蔽回放返回失败造成的diff,线上开关不会打开
        CWARNING_LOG("[%s] predictor instance error, err[%d]", _model_name.c_str(), 
                _response_data->results(0).instance_error_no());
        return -1;
    }
    size_t quality_size = _response_data->results(0).instance_results_size();
    uint32_t enable_pack = _model_conf->enable_pack();
    for (int q_idx = 0; q_idx < quality_size; q_idx++) {
        const ResQuality& quality = _response_data->results(0).instance_results(q_idx);
        if (quality.q_error_no() != 0) {
            CWARNING_LOG("failed to parse quality[%s], err[%d]",
                    quality.q_name().c_str(), quality.q_error_no());
            return -1;
        }
        ThreadData& td = TD(q_ctx);
        if (g_switches_on(enable_mtq_comb_data) && (quality.q_name() == IMAGE_USERQ_NAME ||
                quality.q_name() == IMAGE_USERQV_NAME)) {
            const MtqCombData& mtq_comb_data = _response_data->mtq_comb_data();
            if (mtq_comb_data.has_mtq_cmd_name() && !mtq_comb_data.mtq_cmd_name().empty()) {
                td.mtq_cmd_name = mtq_comb_data.mtq_cmd_name();
                CDEBUG_LOG("%s mtq cmd name %s", quality.q_name().c_str(), td.mtq_cmd_name.c_str());
            } else {
                CDEBUG_LOG("%s has no mtq cmd name, qvalue [%f]", quality.q_name().c_str(), quality.q());
            }
            if (mtq_comb_data.has_mtq_comb_feasign() && !mtq_comb_data.mtq_comb_feasign().empty()) {
                td.mtq_comb_feasign = mtq_comb_data.mtq_comb_feasign();
                CDEBUG_LOG("%s mtq comb feasign %s", quality.q_name().c_str(), td.mtq_comb_feasign.c_str());
            } else {
                CDEBUG_LOG("%s has no mtq comb feasign, qvalue [%f]", quality.q_name().c_str(), quality.q());
            }
        }
        if (quality.has_reserved()) {
            CDEBUG_LOG("quality check has reserved success");
            if (quality.reserved().size() != 0) {
                try {
                    if (quality.q_name() == DSSM_QUERY_VEC_NAME) {
                        CDEBUG_LOG("in parse DSSM_QUERY_VEC_NAME[%s]", DSSM_QUERY_VEC_NAME);
                        td._dssm_query_res = quality;
                        td._is_dssm_query_valid = true;
                    }
                    if (g_switches_on(enable_pack_annq) && enable_pack == 1) {
                        if (td.bes_ann_info_map[quality.q_name()].ParseFromArray(quality.reserved().data(), 
                                quality.reserved().size())) {
                            CDEBUG_LOG("%s user vector:[%s]", quality.q_name().c_str(),
                                    td.bes_ann_info_map[quality.q_name()].ShortDebugString().c_str());
                        } else {
                            td.bes_ann_info_map.erase(quality.q_name());
                            CWARNING_LOG("%s q_vector parse error", quality.q_name().c_str());
                        }
                    } else {
                        PARSE_FROM_ARRAY(FEED_ASQ_USER_NAME, asq_embd_data,
                                is_feedasq_user_model_valid);
                        PARSE_FROM_ARRAY(ROI_USERQ_NAME, _roiuserq_res, _is_roiuserq_valid);
                        PARSE_FROM_ARRAY(CTCVR_USERQ_NAME, _ctcvruserq_res, _is_ctcvruserq_valid);
                        PARSE_FROM_ARRAY(TBCTCVR_USERQ_NAME, _ctcvruserq_res, _is_ctcvruserq_valid);
                        PARSE_FROM_ARRAY(VERCTCVR_USERQ_NAME, _ctcvruserq_res, _is_ctcvruserq_valid);
                        PARSE_FROM_ARRAY(FEED_USERQ_NAME, _feeduserq_res, is_feeduserq_valid);
                        PARSE_FROM_ARRAY(FEED_USERQX_NAME, _feeduserq_res, is_feeduserq_valid);
                        PARSE_FROM_ARRAY(FEED_USERQTB_NAME, _feeduserq_res, is_feeduserq_valid);
                        PARSE_FROM_ARRAY(FEED_USERQREWARDVIDEO_NAME, _feeduserq_res, is_feeduserq_valid);
                        PARSE_FROM_ARRAY(FEED_USERQTBEXP_NAME, _feeduserq_res, is_feeduserq_valid);
                        PARSE_FROM_ARRAY(FEED_USERQHC_NAME, _feeduserq_res, is_feeduserq_valid);
                        PARSE_FROM_ARRAY(FEED_ANNQ_NAME, feedannq_res, is_feedannq_valid);
                        PARSE_FROM_ARRAY(OCPC_USERQ_NAME, ocpcuserq_res, is_ocpcuserq_valid);
                        CTRX_FROM_ARRAY(FEED_ELEMENTQ_NAME, _elementuserq_res, _is_elementuserq_valid);
                        CTRX_FROM_ARRAY(IMAGE_USERQ_NAME, _imageuserq_res, _is_imageuserq_valid);
                        CTRX_FROM_ARRAY(IMAGE_USERQX_NAME, _imageuserq_res, _is_imageuserq_valid);
                        CTRX_FROM_ARRAY(IMAGE_USERQV_NAME, _imageuserq_res, _is_imageuserq_valid);
                        CTRX_FROM_ARRAY(IMAGE_USERQ_SMALL_NAME, _imageuserq_res, _is_imageuserq_valid);
                        CTRX_FROM_ARRAY(IMAGE_CREDIT_USERQ_NAME, _credit_imageuserq_res, _is_credit_imageuserq_valid);
                        CTRX_FROM_ARRAY(FEEDUNIFYSORTQ_NAME, _feedunifysortq_res, _is_feedunifysortq_valid);
                        CTRX_FROM_ARRAY(FEEDBS_DEEPROIUSERQ_NAME, _bs_deeproiuserq_res, _is_bs_deeproiuserq_valid);
                        CTRX_FROM_ARRAY(MTQ_EPLAY_NAME, _mtq_eplay_res, _is_mtq_eplay_valid);
                        CTRX_FROM_ARRAY(BESCTCVRUSERQ_NAME, _besctcvruserq_res, _is_besctcvruserq_valid);
                        CTRX_FROM_ARRAY(BESCVRUSERQ_NAME, _bescvruserq_res, _is_bescvruserq_valid);
                        CTRX_FROM_ARRAY(BESDEEPCVRUSERQ_NAME, _besdeepcvruserq_res, _is_besdeepcvruserq_valid);
                        PARSE_FROM_ARRAY(FEED_DEEPCFQ_NAME, deepcfq_res, is_deepcfq_valid);
                        PARSE_FROM_ARRAY(FEEDRICHQ_RL_NAME, _feedrichq_rl_res, _is_feedrichq_rl_valid);
                        PARSE_FROM_ARRAY(VIDEOANNQ_NAME, _videoannq_res, _is_videoannq_valid);
                        PARSE_FROM_ARRAY(VIDEOFEEDANNQ_NAME, _videofeedannq_res, _is_videofeedannq_valid);
                        PARSE_FROM_ARRAY(NOVELANNQ_NAME, _novelannq_res, _is_novelannq_valid);
                        PARSE_FROM_ARRAY(TIEBAANNQ_NAME, _novelannq_res, _is_novelannq_valid);
                        PARSE_FROM_ARRAY(BESANNQ_NAME, _besannq_res, _is_besannq_valid);
                        PARSE_FROM_ARRAY(BESSCVRANNQ_NAME, _besscvrannq_res, _is_besscvrannq_valid);
                        // PARSE_FROM_ARRAY(DSSM_QUERY_VEC_NAME, _dssm_query_res, _is_dssm_query_valid);
                        PARSE_FROM_ARRAY(DISLIKEUSERQ_NAME, _dislikeuserq_res, _is_dislikeuserq_valid);
                        //PARSE_FROM_ARRAY(INFOR_TITLEQ_NAME, _infortitleq_res, _is_infortitleq_valid);
                    }
                    if (quality.q_name() == INFOR_TITLEQ_NAME) {
                        CDEBUG_LOG("in parse INFOR_TITLEQ_NAME[%s]", INFOR_TITLEQ_NAME);
                        td._infortitleq_res = quality;
                        td._is_infortitleq_valid = true;
                        return 0;
                    }
                    feeduserq_if::FeedUserqRes userq_res;
                    if (userq_res.ParseFromArray(quality.reserved().data(), quality.reserved().size())) {
                        CDEBUG_LOG("%s user vector:[%s]", quality.q_name().c_str(),
                                userq_res.ShortDebugString().c_str());
                        fill_userq_res(quality.q_name(), q_ctx, userq_res);
                        return 0;
                    } else {
                        CDEBUG_LOG("q_vector parse error");
                        continue;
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
            } 
        } else {
            CDEBUG_LOG("%s has no reserved value, qvalue [%f]", quality.q_name().c_str(), quality.q());
        }
    }
    return -1;
}

void PredictorModel::fill_userq_res(std::string qname, im::remix::QueryContext* q_ctx,
        feeduserq_if::FeedUserqRes& userq_res) {
    if (qname == FEED_SIMQ_NAME) {
        ThreadData& td = TD(q_ctx);
        td._relq_res_list.push_back(userq_res);
        td._is_relq_valid = true;
        td.valid_emb_num = td._relq_res_list.size();
        return;
    }
}

bool PredictorModel::find_adv_in_pcache_read_map(im::remix::QueryContext* q_ctx, uint64_t com_idea_id) {
    ThreadData& td = TD(q_ctx);
    auto& p_cache_read_map = td.pcache_info.predictor_cache_read_map;
    if (p_cache_read_map.find(_phase_name) != p_cache_read_map.end()) {
        if (p_cache_read_map[_phase_name].find(_model_name) != p_cache_read_map[_phase_name].end()) {
            auto& model_map = p_cache_read_map[_phase_name][_model_name];
            if (model_map.find(com_idea_id) != model_map.end()) {
                return true;
            }
        }
    }
    return false;
}

int PredictorModel::parse_mri_trace_data(const feed::predictor::api::ResponseData* cur_response, im::remix::QueryContext* q_ctx) {
    if (!::im::mri::is_trace()) {
        CDEBUG_LOG("not hit mri trace, so ignore mri response data");
        return 0;
    }
    const im::mri::CheckPointBase* check_point = nullptr;
    const std::string PREDICTOR_PREFIX = "PREDICTOR_";
    const auto& resource_info = cur_response->resource_info();
    CDEBUG_LOG("trace predictor resource_info[%s]", resource_info.ShortDebugString().c_str());
    const auto& predictor_info_item = resource_info.predictor_cputm_info();

    if (g_switches_on(trans_all_epvqmetric)) {
        ThreadData& td = TD(q_ctx);
        td.predictor_cputms.emplace_back(predictor_info_item.value());
        CDEBUG_LOG("record predictor_cputms");    
    }
    
    if (!predictor_info_item.checkpoint_name().empty()) {
        std::string checkpoint_name = PREDICTOR_PREFIX + resource_info.module_name() + predictor_info_item.checkpoint_name();
        check_point = ::im::mri::MriCheckPointPool::instance()->get_or_create(&checkpoint_name, im::mri::PREDICTOR);
        if (check_point) {
            im::mri::trace(*check_point, im::mri::USERMODE_CPUTIME_US, predictor_info_item.value());    // trace
            CDEBUG_LOG("trace checkpoint_name[%s] value[%u]",
                    checkpoint_name.c_str(), predictor_info_item.value());
        }
    }
    auto& gfq_pv_info = resource_info.gfq_pv_info();
    if (!gfq_pv_info.checkpoint_name().empty()) {
        check_point = ::im::mri::MriCheckPointPool::instance()->get_or_create(&gfq_pv_info.checkpoint_name(), im::mri::PREDICTOR);
        if (check_point) {
            im::mri::trace(*check_point, im::mri::PV, gfq_pv_info.value());
            CDEBUG_LOG("trace checkpoint_name[%s] value[%u]",
                    gfq_pv_info.checkpoint_name().c_str(), gfq_pv_info.value());
        }
    }

    for (int i = 0; i < resource_info.xbox_key_info_size(); i++) {
        auto& xbox_info_item = resource_info.xbox_key_info(i);
        check_point = ::im::mri::MriCheckPointPool::instance()->get_or_create(&xbox_info_item.checkpoint_name(), im::mri::PREDICTOR);
        if (check_point) {
            im::mri::trace(*check_point, im::mri::XBOX_KEY_COUNT, xbox_info_item.value());    // trace
            CDEBUG_LOG("trace checkpoint_name[%s] value[%u]",
                    xbox_info_item.checkpoint_name().c_str(), xbox_info_item.value());
        }
    }
    return 0;
}

int PredictorModel::parse_response_data(im::remix::QueryContext* q_ctx) {
    CDEBUG_LOG("ready to parse_response model [%s]", _model_name.c_str());
    if (g_switches_on(predictor_schema_parallel)){
        if (_adv_list == nullptr) {
            CFATAL_LOG("[sf_log] _adv_list is nullptr");
            return 0;
        }
    }
    adv_list_t::iterator it = _adv_list->begin();
    for (int p_idx = 0; p_idx < _package_num; p_idx++) {
        size_t result_num = _response_datas[p_idx]->results_size();
        bool null_result = result_num == 0 ? true : false;
        result_num = result_num == 0 ? _package_size : result_num;
        for (int r_idx = 0; r_idx < result_num && it != _adv_list->end(); ++r_idx, ++it) {
            if (null_result) {
                continue;
            }
            if (_response_datas[p_idx]->results(r_idx).instance_error_no() != 0) {
                //在线下bda测试中屏蔽回放返回失败造成的diff,线上开关不会打开
                CWARNING_LOG("[%s] predictor instance error, err[%d]", _model_name.c_str(), 
                        _response_datas[p_idx]->results(r_idx).instance_error_no());
                continue;
            }

            if (TD(q_ctx).pcache_info.update_predictor_cache_redis && _use_predictor_cache) {
                CDEBUG_LOG("model[%s] add adv[com_idea_id=%lu] to _p_cache_map",
                        _model_name.c_str(), (*it)->com_idea_id);
                _p_cache_map[(*it)->com_idea_id] =
                        _response_datas[p_idx]->mutable_results(r_idx)->mutable_instance_results();
            }
            
            ++_succ_adv_num;
            size_t quality_size = _response_datas[p_idx]->results(r_idx).instance_results_size();
            for (int q_idx = 0; q_idx < quality_size; q_idx++) {
                const ResQuality& quality = _response_datas[p_idx]->results(r_idx).instance_results(q_idx);
                if (quality.q_error_no() != 0) {
                    CWARNING_LOG("failed to parse quality[%s], err[%d]",
                            quality.q_name().c_str(), quality.q_error_no());
                    continue;
                }
                if (_adv_response_handler != NULL) {
                    CDEBUG_LOG("model[%s] use adv_response_handler to parser predictor results", _model_name.c_str());
                    _adv_response_handler(q_ctx, quality, *it);
                } else {
                    CDEBUG_LOG("model[%s] use default function to parser predictor results", _model_name.c_str());
                    parse_adv_response(q_ctx, quality, *it);
                }
            }
        }
    }
    return 0;
}

void PredictorModel::parse_adv_response(im::remix::QueryContext* q_ctx, 
        const ResQuality& quality, advt_data_t* adv, bool is_cached_adv) {
    if (!is_cached_adv) {
        ubmonitor::monitor_record_q(q_ctx, adv, quality.q_name().c_str(),
                (uint32_t) (quality.q() * Q_FACTOR), _adv_list->size());
        if (g_switches_on(enable_ecom_monitor)) {
            ubmonitor::monitor_record_ecom_q(q_ctx, adv, quality.q_name().c_str(),
                (uint32_t) (quality.q() * Q_FACTOR), _ecom_adv_list);
        }
    }
    if (strcmp(CLKQ_NAME, quality.q_name().c_str()) == 0) {
        adv->clkq = (uint32_t) (quality.q() * Q_FACTOR);
        CDEBUG_LOG("%s value [%u]", CLKQ_NAME, adv->clkq);
        return;
    }
    if (quality.q_name() == FEEDROIQ_SORT_NAME) {
        adv->roi_sortq = (uint32_t) (quality.q() * Q_FACTOR);
        CDEBUG_LOG("%s value [%u]", quality.q_name().c_str(), adv->roi_sortq);
        return;
    }
    if (quality.q_name() == FEEDROIQ_DNN_FORM_NAME || 
            quality.q_name() == FEEDROIQ_DNN_ACTIVATE_NAME ||
            quality.q_name() == FEEDROIQ_DNN_ECOMMERCE_NAME ||
            quality.q_name() == FEEDROIQ_MOD_UNITID_EXP_NAME ||
            quality.q_name() == FEEDROIQ_DNN_PAYTYPE_NAME ||
            quality.q_name() == UNIFIED_FEEDROIQ_ACTIVATE_NAME ||
            quality.q_name() == UNIFIED_FEEDROIQ_FORM_NAME ||
            quality.q_name() == UNIFIED_FEEDROIQ_CREDIT_NAME ||
            quality.q_name() == UNIFIED_FEEDROIQ_LIVEVIDEO_NAME ||
            quality.q_name() == UNIFIED_FEEDROIQ_LIVEVIDEO_PROD_NAME ||
            quality.q_name() == UNIFIED_FEEDROIQ_DXD_NAME) {
        if (quality.has_lm_num_q()) {
            adv->orig_feedroiq_labelmodel_convertq = (uint64_t) (quality.lm_num_q() * LONG_Q_FACTOR);
            adv->feedroiq_labelmodel_convertq = adv->orig_feedroiq_labelmodel_convertq;
            CDEBUG_LOG("%s lm_num_q value [%lu]", quality.q_name().c_str(), adv->feedroiq_labelmodel_convertq);
        }
        if (quality.has_lm_den_q()) {
            adv->orig_feedroiq_labelmodel_delayq = (uint32_t) (quality.lm_den_q() * Q_FACTOR);
            adv->feedroiq_labelmodel_delayq = adv->orig_feedroiq_labelmodel_delayq;
            CDEBUG_LOG("%s lm_den_q value [%lu]", quality.q_name().c_str(), adv->feedroiq_labelmodel_delayq);
        }
    }
    
    if (quality.q_name() == FEEDROIQ_DNN_FORM_NAME || 
            quality.q_name() == FEEDROIQ_DNN_ACTIVATE_NAME ||
            quality.q_name() == FEEDROIQ_DNN_ECOMMERCE_NAME ||
            quality.q_name() == FEEDROIQ_MOD_UNITID_EXP_NAME ||
            quality.q_name() == FEEDROIQ_DNN_PAYTYPE_NAME ||
            quality.q_name() == UNIFIED_FEEDROIQ_ACTIVATE_NAME ||
            quality.q_name() == UNIFIED_FEEDROIQ_FORM_NAME ||
            quality.q_name() == UNIFIED_FEEDROIQ_CREDIT_NAME ||
            quality.q_name() == UNIFIED_FEEDROIQ_LIVEVIDEO_NAME ||
            quality.q_name() == UNIFIED_FEEDROIQ_LIVEVIDEO_PROD_NAME ||
            quality.q_name() == UNIFIED_FEEDROIQ_DXD_NAME) {
        if (quality.has_slot_miss_to_int()) {
            adv->slot_miss_to_int = (uint32_t) (quality.slot_miss_to_int());
        }
        CDEBUG_LOG("%s slot_miss_to_int [%u]", quality.q_name().c_str(), adv->slot_miss_to_int);
        if (quality.has_xbox_miss_ratio()) {
            adv->xbox_miss_ratio = quality.xbox_miss_ratio();
        }
        CDEBUG_LOG("%s xbox_miss_ratio [%f]", quality.q_name().c_str(), adv->xbox_miss_ratio);
        if (quality.slot_cvm_info_size() > 0) {
            std::vector<slot_cvm_info_t> slot_cvm_info_vector;
            slot_cvm_info_vector.reserve(quality.slot_cvm_info_size());
            for (int i = 0; i < quality.slot_cvm_info_size(); ++i) {
                const SlotCvmInfo& info = quality.slot_cvm_info(i);
                slot_cvm_info_t slot_cvm;
                slot_cvm.show = (float) (info.show());
                slot_cvm.click = (float) (info.click());
                slot_cvm_info_vector.emplace_back(slot_cvm);
            }
            adv->slot_cvm_info_list = slot_cvm_info_vector;
        }
    }

    if (quality.q_name() == FEEDROIQ_DNN_FORM_NAME || 
            quality.q_name() == FEEDROIQ_DNN_ACTIVATE_NAME ||
            quality.q_name() == FEEDROIQ_DNN_ECOMMERCE_NAME ||
            quality.q_name() == FEEDROIQ_MOD_UNITID_EXP_NAME ||
            quality.q_name() == FEEDROIQ_DNN_PAYTYPE_NAME ||
            quality.q_name() == UNIFIED_FEEDROIQ_ACTIVATE_NAME ||
            quality.q_name() == UNIFIED_FEEDROIQ_FORM_NAME ||
            quality.q_name() == UNIFIED_FEEDROIQ_CREDIT_NAME ||
            quality.q_name() == UNIFIED_FEEDROIQ_LIVEVIDEO_NAME ||
            quality.q_name() == UNIFIED_FEEDROIQ_LIVEVIDEO_PROD_NAME ||
            quality.q_name() == UNIFIED_FEEDROIQ_DXD_NAME ||
            quality.q_name() == UNIFIED_FEEDROIQ_TURNUP_NAME||
            quality.q_name() == UNIFIED_FEEDROIQ_STORE_LINK_NAME ||
            quality.q_name() == UNIFIED_FEEDROIQ_NOVEL_NAME ||
            (g_switches_on(feedpayroiq_request_org_q_invalid) && quality.q_name() == GAME_SHALLOWQ_NAME)) {
        adv->roi_sortq = (uint32_t) (quality.q() * Q_FACTOR);
        CDEBUG_LOG("%s value [%u]", quality.q_name().c_str(), adv->roi_sortq);
        return;
    }
    if (quality.q_name() == UNIFIED_FEEDROIQ_ASSIST_NAME) {
        adv->assistq =  (uint32_t) (quality.q() * Q_FACTOR);
        CDEBUG_LOG("adv[%u] assistq[%u]", adv->idea_id, adv->assistq);
        CDEBUG_LOG("%s value [%u]", quality.q_name().c_str(), adv->assistq);
    }

    for (int i = 0; i < 10; i++) {
        if (quality.q_name() == MULTI_GRADE_NAME[i]) {
            adv->grade_q_list[i] = (uint32_t) (quality.q() * Q_FACTOR);
            CDEBUG_LOG("adv[%lu] q_name[%s] grade[%d] q[%u]", adv->idea_id, 
                            quality.q_name().c_str(), i, adv->grade_q_list[i]);
        }
    }

    if (quality.q_name() == UNIFIED_FEEDROIQ_LIVEVIDEO_DEEP_NAME) {
        adv->roiq_livevideo_deepq =  (uint32_t) (quality.q() * Q_FACTOR);
        CDEBUG_LOG("feedroiq_unit_qcal. q[%d]. ", adv->roiq_livevideo_deepq);
    }
    if (quality.q_name() == UNIFIED_FEEDROIQ_LTV_NAME) {
        adv->roi_ltvq =  (uint32_t) (quality.q() * Q_FACTOR);
        CDEBUG_LOG("adv[%u] roi_ltvq[%u]", adv->idea_id, adv->roi_ltvq);
        CDEBUG_LOG("%s value [%u]", quality.q_name().c_str(), adv->roi_ltvq);
    }
    if (quality.q_name() == ESHOW_CONVQ_NAME) {
        adv->eshow_convq =  (uint64_t) (quality.q() * Q_FACTOR * Q_FACTOR);
        CDEBUG_LOG("adv[%lu] eshow_convq[%llu]", adv->idea_id, adv->eshow_convq);
        CDEBUG_LOG("%s value [%llu]", quality.q_name().c_str(), adv->eshow_convq);
    }
    if (strcmp(DISLIKEQ_NAME, quality.q_name().c_str()) == 0) {
        adv->dislikeq = (uint32_t) (quality.q() * Q_FACTOR);
        const string& lr_dislikeq_mt_fix_list = PD()->global_params_conf->lr_dislikeq_mt_fix_list();
        const string& lr_dislikeq_src_fix_list = PD()->global_params_conf->lr_dislikeq_src_fix_list();
        uint32_t lr_dislikeq_mt_default_val = PD()->global_params_conf->lr_dislikeq_mt_default_val();
        if (is_mt_in_config(lr_dislikeq_mt_fix_list, adv->mt_id) &&
            is_src_in_config(lr_dislikeq_src_fix_list, TD(q_ctx).aspreq_data.src_id[0])) {
            adv->dislikeq = lr_dislikeq_mt_default_val;     
            CDEBUG_LOG("adv[%u] mt[%u] dislikeq[%u]", adv->idea_id, adv->mt_id, adv->dislikeq);
        } 

        CDEBUG_LOG("%s value [%u]", DISLIKEQ_NAME, adv->dislikeq);
        return;
    }
    if (quality.q_name() == POSITIONQ_NAME) {
        adv->positionq = (uint32_t) (quality.q() * Q_FACTOR);
        CDEBUG_LOG("%s rank[%d] position_step[%u] value [%u]", 
                quality.q_name().c_str(), adv->rank, adv->position_step, adv->positionq);
        return;
    }
    //这里只能叠加或逻辑，其他逻辑加新if
    if (strcmp(ROIQ_NAME, quality.q_name().c_str()) == 0 ||
            strcmp(FEEDROIQ_GENERAL_NAME, quality.q_name().c_str()) == 0 ||
            strcmp(FEEDROIQ_FORM_NAME, quality.q_name().c_str()) == 0 ||
            strcmp(FEEDROIQ_ACTIVATE_NAME, quality.q_name().c_str()) == 0 || 
            strcmp(VIDEOROIQ_NAME, quality.q_name().c_str()) == 0) {
        adv->roiq = (uint32_t) (quality.q() * Q_FACTOR);
        adv->roiq = (adv->roiq == (Q_FACTOR >> 1)) ? 0 : adv->roiq; //roiq为0.5重设为0
        CDEBUG_LOG("%s value [%u]", ROIQ_NAME, adv->roiq);
        return;
    }

    if (quality.q_name() == FEED_ASQ_NAME) {
        if (adv->orig_eq == 0) { //没有eq的值
            adv->ctrq = (uint32_t) (quality.q() * Q_FACTOR);
        }
        adv->orig_asq = (uint32_t) (quality.q() * Q_FACTOR);
        CDEBUG_LOG("%s value [%u] ctrq value [%u]", quality.q_name().c_str(), adv->orig_asq,
                adv->ctrq);
        if (quality.has_reserved()) { //如果多个q含有reserved字段，迁移走用新函数统一解析
            if (g_switches_on(get_asq_dnn_layer_data)) {
                // 将asq回传的隐层数据保存在asq_dnn_layer_data中，最终透传给NAR
                if (adv->asq_dnn_layer_data.ParseFromArray(quality.reserved().data(),
                        quality.reserved().size())) {
                    CDEBUG_LOG("adv[%lu] model[%s] asq_dnn_layer size[%d] vector:[%s]", 
                            adv->idea_id, quality.q_name().c_str(), 
                            adv->asq_dnn_layer_data.embedding_size(),
                            adv->asq_dnn_layer_data.ShortDebugString().c_str());
                } else {
                    CWARNING_LOG("adv[%lu] model[%s] asq_dnn_layer parse error", 
                            adv->idea_id, quality.q_name().c_str());
                }
            } else {
                uint32_t data_len = quality.reserved().size();
                float* reserved = (float*)quality.reserved().c_str();
                int32_t vector_size = data_len / sizeof(float);
                if (vector_size > 0 && reserved) {
                    for (int j = 0; j < FEED_ASQ_EMBEDDING_NUM && j < vector_size; ++j) {
                        adv->asq_embedding_list.emplace_back(reserved[j]);
                        CDEBUG_LOG("asq_emb vec idx[%lu] value[%.6f]", j, reserved[j]);
                    }    
                }
            }
        }
        return;
    }

    if (quality.q_name() == FEED_EQ_NAME) {
        adv->ctrq = (uint32_t) (quality.q() * Q_FACTOR);
        adv->orig_eq = (uint32_t) (quality.q() * Q_FACTOR);
        CDEBUG_LOG("%s value [%u] ctrq value [%u]", quality.q_name().c_str(), adv->orig_eq, 
                adv->ctrq);
        return;
    }

    if (quality.q_name() == FEED_CTRQ_NAME ||
        quality.q_name() == FEED_NNQ_NAME ||
        quality.q_name() == FEED_TBQ_NAME ||
        quality.q_name() == FEED_HCQ_NAME ||
        quality.q_name() == FEED_XQ_NAME ||
        quality.q_name() == VIDEOFEEDCTRQ_NAME ||
        quality.q_name() == VIDEOFEEDASQ_NAME ||
        quality.q_name() == FEED_REWARD_VIDEOQ_NAME ||
        quality.q_name() == FEED_REWARD_VIDEOCTRQ_NAME ||
        quality.q_name() == FEED_TBAPPQ_NAME ||
        quality.q_name() == FEED_NSQ_NAME ||
        quality.q_name() == FEED_NNNSQ_NAME) {

        adv->ctrq = (uint32_t) (quality.q() * Q_FACTOR);
        CDEBUG_LOG("%s value [%u]", quality.q_name().c_str(), adv->ctrq);
        return;
    }

    if (quality.q_name() == BES_LR_CTRQ_NAME) {
        
        float sampling_ratio = PD()->global_params_conf->besq_samping_ratio();
        if (sampling_ratio < 1e-6) {
            sampling_ratio = 1.0;
        }
        // calibrate ctrq
        float calibration_ratio = quality.q() + (1 - quality.q()) / sampling_ratio;
        if (calibration_ratio < 1e-6) {
            calibration_ratio = 1.0;
        }
        adv->ctrq = (uint32_t) (quality.q() / calibration_ratio * Q_FACTOR);
        CDEBUG_LOG("calibrated %s value [%u]", quality.q_name().c_str(), adv->ctrq);
        return;
    } else if (quality.q_name() == FEED_BES_CTRQ_NAME
            || quality.q_name() == FEED_BES_LCTRQ_NAME
            || quality.q_name() == BES_DNN_CTRQ_NAME) {
        adv->ctrq = (uint32_t) (quality.q() * Q_FACTOR);
        adv->orig_asq = (uint32_t) (quality.q() * Q_FACTOR);
        if (adv->ctrq == 0) {
            adv->ctrq = 1;
        }
        CDEBUG_LOG("%s orig value [%u]", quality.q_name().c_str(), adv->orig_asq);
        CDEBUG_LOG("%s value [%u]", quality.q_name().c_str(), adv->ctrq);
        if (g_switches_on(enable_check_bes_request_feeddnnbesq_status)){
            adv->is_bes_request_feeddnnbesq_succ = true; 
            CDEBUG_LOG("adv[%lu] requests %s success", adv->idea_id, quality.q_name().c_str());        
        }
        return;
    }

    if (quality.q_name() == FEED_BES_ROIQ_NAME || 
            quality.q_name() == FEED_REWARD_VIDEOROIQ_NAME ||
            quality.q_name() == FEED_REWARD_VIDEOCVRQ_NAME) {
        adv->roiq = (uint32_t) (quality.q() * Q_FACTOR);
        adv->roiq = (adv->roiq == (Q_FACTOR >> 1)) ? 0 : adv->roiq; //bes_roiq为0.5重设为0
        CDEBUG_LOG("%s value [%u]", quality.q_name().c_str(), adv->roiq);
        return;
    }

    if (quality.q_name() == FEEDBESROIHQ_NAME) {
        adv->roiq = (uint32_t) (quality.q() * Q_FACTOR);
        adv->roiq = (adv->roiq == (Q_FACTOR >> 1)) ? 0 : adv->roiq;
        CDEBUG_LOG("%s value [%u]", quality.q_name().c_str(), adv->roiq);
        if (g_switches_on(enable_feedbesroihq_coldboost)) {
            adv->feedbesroihq_orig = adv->roiq;
            CDEBUG_LOG("%s value [%u]", "feedbesroihq_orig", adv->feedbesroihq_orig);
        }
        return;
    }
     
    if (g_switches_on(enable_feedbesroihq_coldboost) && (quality.q_name() == FEEDBESROIHQ_NAME_COLDBOOST)) {
        adv->feedbesroihq_coldboost = (uint32_t) (quality.q() * Q_FACTOR);
        adv->feedbesroihq_coldboost = (adv->feedbesroihq_coldboost  == (Q_FACTOR >> 1)) ? 0 : adv->feedbesroihq_coldboost;
        adv->is_request_feedbesroihq_coldboost_succ = true;
        CDEBUG_LOG("%s value [%u]", quality.q_name().c_str(), adv->feedbesroihq_coldboost);
        return; 
    }
    if (quality.q_name() == WCONVQ_NAME || quality.q_name() == WCONVLQ_NAME) {
        adv->wconvq = (uint32_t) (quality.q() * Q_FACTOR);
        CDEBUG_LOG("%s value [%u]", quality.q_name().c_str(), adv->wconvq);
        return;
    }

    if (quality.q_name() == FEEDSTOREROIQ_NAME) {
        adv->storeroiq = static_cast<uint32_t>(quality.q() * Q_FACTOR);
        CDEBUG_LOG("storeroiq[%u] before setting", adv->storeroiq);
        adv->storeroiq = (adv->storeroiq == (Q_FACTOR >> 1)) ? 0 : (uint32_t) (quality.q() * Q_FACTOR);
        CDEBUG_LOG("storeroiq[%u]", adv->storeroiq);
        if (adv->active_storeroiq && adv->is_storeroiq_cross_wconvq) {
            adv->wconvq = adv->storeroiq;
            CDEBUG_LOG("wconvq set by storeroiq[%u]", adv->storeroiq);
        }
        if (adv->active_storeroiq && adv->bid_type == OCPC_BID_TYPE) {
            adv->roiq = adv->storeroiq;
            CDEBUG_LOG("roiq set by storeroiq[%u]", adv->storeroiq);
        }
        CDEBUG_LOG("%s value [%u]", quality.q_name().c_str(), adv->storeroiq);
    }

    if (quality.q_name() == FEEDROIQ_DEEP_NAME || quality.q_name() == FEEDROIQ_DEEP_GENERAL_MODEL_NAME
            || quality.q_name() == BES_DEEPROIQ_MODEL_NAME || quality.q_name() == BES_PAYDEEPROIQ_MODEL_NAME
            || quality.q_name() == BES_RAWDEEPROIQ_MODEL_NAME || quality.q_name() == BES_DEEPROILQ_MODEL_NAME
            || quality.q_name() == BES_RAWDEEPROILQ_MODEL_NAME 
            || (g_switches_on(feedpayroiq_request_org_q_invalid) && quality.q_name() == GAME_DEEPQ_NAME)
            || (g_switches_on(enable_feedpayroiq_wx_game) && quality.q_name() == FEEDPAYROIQ_WX_GAME_NAME)) {
        
        adv->deeproiq = static_cast<uint32_t>(quality.q() * Q_FACTOR);
        CDEBUG_LOG("deeproiq[%u] before setting", adv->deeproiq);
        adv->deeproiq = (adv->deeproiq == (Q_FACTOR >> 1)) ? 0 : (uint32_t) (quality.q() * Q_FACTOR);
        CDEBUG_LOG("adv[%lu] deeproiq[%u]", adv->idea_id, adv->deeproiq);
        
        if (quality.q_name() == FEEDROIQ_DEEP_GENERAL_MODEL_NAME) {
            CDEBUG_LOG("predict by deeproiq_general model");
        }
        if(quality.q_name() == FEEDPAYROIQ_WX_GAME_NAME) {
            CDEBUG_LOG("predict by feedpayroiq_wx_game model");
        }
        if (quality.q_name() == BES_DEEPROIQ_MODEL_NAME) {
            CDEBUG_LOG("predict by bes_deeproiq model");
        }
        if (quality.q_name() == BES_PAYDEEPROIQ_MODEL_NAME) {
            CDEBUG_LOG("predict by bes_paydeeproiq model");
        }
        if (quality.q_name() == BES_RAWDEEPROIQ_MODEL_NAME) {
            CDEBUG_LOG("adv user_id[%lu] idea_id[%lu] deeproiq[%u]", adv->user_id, adv->idea_id, adv->deeproiq);
            CDEBUG_LOG("adv user_id[%lu] idea_id[%lu] deeproiq[%u]", adv->user_id, adv->idea_id, adv->deeproiq);
            CDEBUG_LOG("predict by bes_rawdeeproiq model");
        }
    }

    if (quality.q_name() == BES_REMAINDEEPROIQ_MODEL_NAME) {
        adv->remain_deeproiq = static_cast<uint32_t>(quality.q() * Q_FACTOR);
        CDEBUG_LOG("remain_deeproiq[%u] before setting", adv->deeproiq);
        adv->remain_deeproiq = (adv->deeproiq == (Q_FACTOR >> 1)) ? 0 : (uint32_t) (quality.q() * Q_FACTOR);
        CDEBUG_LOG("adv[%lu] remain_deeproiq[%u]", adv->idea_id, adv->remain_deeproiq);
    }

    if (quality.q_name() == BES_DELAYDEEPROIQ_MODEL_NAME && g_switches_on(enable_bes_delaydeeproiq)) {
        adv->delay_deeproiq = static_cast<uint32_t>(quality.q() * Q_FACTOR);
        CDEBUG_LOG("delay_deeproiq[%u] before setting", adv->delay_deeproiq);
        adv->delay_deeproiq = (adv->delay_deeproiq == (Q_FACTOR >> 1)) ? 0 : (uint32_t) (quality.q() * Q_FACTOR);
        CDEBUG_LOG("adv[%lu] delay_deeproiq[%u]", adv->idea_id, adv->delay_deeproiq);
    }

    if (quality.q_name() == BES_WINQ_MODEL_NAME && g_switches_on(enable_bes_winq_request)) {
        adv->winq = (uint32_t) (quality.q() * Q_FACTOR);
        CDEBUG_LOG("winq[%u] before setting", adv->winq);
        adv->winq = (adv->winq == (Q_FACTOR >> 1)) ? 0 : (uint32_t) (quality.q() * Q_FACTOR);
        CDEBUG_LOG("adv[%lu] winq[%u]", adv->idea_id, adv->winq);
        ubmonitor::monitor_record_q_value(q_ctx, quality.q_name().c_str(), adv->winq);
    }

    if (quality.q_name() == BES_REMARKETQ_MODEL_NAME && g_switches_on(enable_bes_remarketq_framework)) {
        adv->remarketq = (uint32_t) (quality.q() * Q_FACTOR);
        CDEBUG_LOG("remarketq[%u] before setting", adv->remarketq);
        adv->remarketq = (adv->remarketq == (Q_FACTOR >> 1)) ? 0 : (uint32_t) (quality.q() * Q_FACTOR);
        CDEBUG_LOG("adv[%lu] remarketq[%u]", adv->idea_id, adv->remarketq);
        ubmonitor::monitor_record_q_value(q_ctx, quality.q_name().c_str(), adv->remarketq);
    }

    if (quality.q_name() == FEED_DISLIKEASNNQ_NAME) {
        adv->dislikeq = (uint32_t) (quality.q() * Q_FACTOR);
        CDEBUG_LOG("%s value [%u]", quality.q_name().c_str(), adv->dislikeq);
        return;
    }
    if (quality.q_name() == FEEDROIQ_GAME_NAME) {
        adv->roiq_game = static_cast<uint32_t>(quality.q() * Q_FACTOR);
        CDEBUG_LOG("roiq_game[%u] before setting", adv->roiq_game);
        adv->roiq_game = (adv->roiq_game == (Q_FACTOR >> 1)) ? 0 : (uint32_t) (quality.q() * Q_FACTOR);
        CDEBUG_LOG("adv[%lu] roiq_game[%u]", adv->idea_id, adv->roiq_game);
    }

    if (quality.q_name() == REACHQ_NAME) {
        adv->reachq = static_cast<uint32_t>(quality.q() * Q_FACTOR);
        adv->reachq = (adv->reachq == (Q_FACTOR >> 1)) ? 0 : adv->reachq;
        CDEBUG_LOG("%s value [%u]", quality.q_name().c_str(), adv->reachq);
        return;
    } 
    if (quality.q_name() == FEEDCLOSEQ_NAME) {
        adv->closeq = (uint32_t) (quality.q() * Q_FACTOR);
        CDEBUG_LOG("%s value [%u]", quality.q_name().c_str(), adv->closeq);
        return;
    }
    
    if (quality.q_name() == BESROIDEEPQ_NAME) {
        adv->roideepq = (uint32_t) (quality.q() * Q_FACTOR);
        adv->roideepq = (adv->roideepq == (Q_FACTOR >> 1)) ? 0 : adv->roideepq;
        CDEBUG_LOG("%s value [%u]", quality.q_name().c_str(), adv->roideepq);
        return;
    }
    
    if (quality.q_name() == FEED_EPLAYQ_NAME) {
        if (g_switches_on(enable_set_eplayq_if_needed) && 
                TD(q_ctx).aspreq_data.set_eplayq_if_needed) {
            if (adv->is_need_eplayq) {
                adv->eplayq = (uint32_t) (quality.q() * Q_FACTOR);
                CDEBUG_LOG("set %s value [%u], when needeplayq", quality.q_name().c_str(), adv->eplayq);
            } else {
                CDEBUG_LOG("not set feedeplayq, when not need eplayq");
            }
        } else {
            adv->eplayq = (uint32_t) (quality.q() * Q_FACTOR);
            CDEBUG_LOG("%s value [%u]", quality.q_name().c_str(), adv->eplayq);
        }
        return;
    }
    
    if (quality.q_name() == EPLAY_CONVQ_NAME) {
        adv->eplay_convq = (uint32_t) (quality.q() * Q_FACTOR);
        CDEBUG_LOG("%s value [%u]", quality.q_name().c_str(), adv->eplay_convq);
        return;
    }
    if (quality.q_name() == CEPLAYQ_NAME) {
        adv->ceplayq = (uint32_t) (quality.q() * Q_FACTOR);
        CDEBUG_LOG("%s value [%u]", quality.q_name().c_str(), adv->ceplayq);
        return;
    }
    
    if (quality.q_name() == UNIFIED_FEEDROIQ_CREDIT_SHALLOW_NAME) {
        adv->orig_credit_shallow_cvrq = (uint32_t) (quality.q() * Q_FACTOR);
        adv->credit_shallow_cvrq = adv->orig_credit_shallow_cvrq;
        CDEBUG_LOG("%s value [%u]", quality.q_name().c_str(), adv->credit_shallow_cvrq);
        return;
    }
    if (quality.q_name() == UNIFIED_FEEDROIQ_CREDIT_DEEP_NAME) {
        adv->orig_credit_deep_cvrq = (uint32_t) (quality.q() * Q_FACTOR);
        adv->credit_deep_cvrq = adv->orig_credit_deep_cvrq;
        CDEBUG_LOG("%s value [%u]", quality.q_name().c_str(), adv->credit_deep_cvrq);
        return;
    }

    if (quality.q_name() == FEED_E2E_CVRQ_NAME) {
        adv->orig_e2e_cvrq = (uint32_t) (quality.q() * Q_FACTOR);
        adv->e2e_cvrq = (adv->orig_e2e_cvrq == (Q_FACTOR >> 1)) ? 0 : adv->orig_e2e_cvrq;
        CDEBUG_LOG("%s value [%u]", quality.q_name().c_str(), adv->e2e_cvrq);
        return;
    }

    if (quality.q_name() == FEED_E2E_CTRQ_NAME) {
        adv->orig_e2e_ctrq = (uint32_t) (quality.q() * Q_FACTOR);
        adv->e2e_ctrq = adv->orig_e2e_ctrq;
        CDEBUG_LOG("%s value [%u]", quality.q_name().c_str(), adv->e2e_ctrq);
        return;
    }

    if (quality.q_name() == FEED_E2E_CTCVRQ_NAME) {
        adv->orig_e2e_ctcvrq = (uint64_t) (quality.q() * LONG_Q_FACTOR); 
        adv->e2e_ctcvrq = adv->orig_e2e_ctcvrq;
        CDEBUG_LOG("%s value [%lu]", quality.q_name().c_str(), adv->e2e_ctcvrq);
        return;
    }
    
    if (quality.q_name() == FEEDROIQ_LABELMODEL_CONVERTQ_NAME) {
        adv->orig_feedroiq_labelmodel_convertq = (uint64_t) (quality.q() * LONG_Q_FACTOR);
        adv->feedroiq_labelmodel_convertq = adv->orig_feedroiq_labelmodel_convertq;
        CDEBUG_LOG("%s value [%lu]", quality.q_name().c_str(), adv->feedroiq_labelmodel_convertq);
        return;
    }
    
    if (quality.q_name() == FEEDROIQ_LABELMODEL_DELAYQ_NAME) {
        adv->orig_feedroiq_labelmodel_delayq = (uint32_t) (quality.q() * Q_FACTOR);
        adv->feedroiq_labelmodel_delayq = adv->orig_feedroiq_labelmodel_delayq;
        CDEBUG_LOG("%s value [%u]", quality.q_name().c_str(), adv->feedroiq_labelmodel_delayq);
        return;
    }

    if (quality.q_name() == FEEDROIQ_OCPM_NAME) {
        adv->ocpm_roiq = (uint32_t) (quality.q() * Q_FACTOR);
        adv->orig_ocpm_roiq = adv->ocpm_roiq;
        adv->ocpm_roiq = (adv->ocpm_roiq == (Q_FACTOR >> 1)) ? 0 : adv->ocpm_roiq;
        CDEBUG_LOG("%s value [%u]", quality.q_name().c_str(), adv->ocpm_roiq);
        return;
    }

    if (quality.q_name() == FEEDASQ_OCPM_NAME) {
        adv->orig_ocpm_asq = (uint32_t) (quality.q() * Q_FACTOR);
        adv->ocpm_asq = adv->orig_ocpm_asq;
        CDEBUG_LOG("%s value [%u]", quality.q_name().c_str(), adv->ocpm_asq);
        return;
    }

    if (quality.q_name() == FEED_SCVRQ_NAME) {
        double tmpq = uint32_t(quality.q() * 1e+8) / 1.0e+8;
        adv->ori_scvr = tmpq * LONG_Q_FACTOR; 
        adv->scvr = adv->ori_scvr;
        CDEBUG_LOG("%s value [%f]", quality.q_name().c_str(), quality.q());
        return;
    }

    if (quality.q_name() == PRECONVQ_NAME) {
        adv->preconvq = static_cast<uint32_t>(quality.q() * Q_FACTOR);
        adv->preconvq = (adv->preconvq == (Q_FACTOR >> 1)) ? 0 : adv->preconvq;
        CDEBUG_LOG("%s value [%u]", quality.q_name().c_str(), adv->preconvq);
        return;
    }

    if (quality.q_name() == FEEDPAYQ_NAME || quality.q_name() == FEEDPAYLQ_NAME) {
        adv->feedpayq = static_cast<uint32_t>(quality.q() * Q_FACTOR);
        CDEBUG_LOG("%s value [%u]", quality.q_name().c_str(), adv->feedpayq);
        return;
    }

    if (quality.q_name() == BES_ASSISTQ_NAME) {
        if (g_switches_on(enable_bes_vvq_seek) && g_switches_on(enable_bes_antiq_seek)) {
            CDEBUG_LOG("%s trig antiq & vvq enable, do not save Q temp", quality.q_name().c_str());
        } else if (g_switches_on(enable_bes_antiq_seek)) {
            CDEBUG_LOG("%s trig antiq enable, do not save Q temp", quality.q_name().c_str());
        } else {
            adv->bes_assistq = static_cast<uint32_t>(quality.q() * Q_FACTOR);
            CDEBUG_LOG("%s value [%u]", quality.q_name().c_str(), adv->bes_assistq);
        }
        return;
    }

    if (quality.q_name() == FEEDPAYROIQ_NAME) {
        adv->feedpayroiq = static_cast<uint32_t>(quality.q() * Q_FACTOR);
        CDEBUG_LOG("%s value [%u]", quality.q_name().c_str(), adv->feedpayroiq);
        return;
    }

    if (quality.q_name() == LTVQ_NAME) {
        adv->ltvq = static_cast<uint32_t>(quality.q() * Q_FACTOR);
        CDEBUG_LOG("%s value [%u]", quality.q_name().c_str(), adv->ltvq);
        return;
    }

    if (quality.q_name() == LTVQ_MULTI_CLASS_NAME) {
        adv->ltvq_multi_class = static_cast<uint32_t>(quality.q() * Q_FACTOR);
        CDEBUG_LOG("%s value [%u]", quality.q_name().c_str(), adv->ltvq_multi_class);
        return;
    }

    if (quality.q_name() == K12FLQ_NAME) {
        adv->k12flq = static_cast<uint32_t>(quality.q() * Q_FACTOR);
        CDEBUG_LOG("%s value [%u]", quality.q_name().c_str(), adv->k12flq);
        return;
    }

    if (quality.q_name() == SLIDEQ_NAME) {
        adv->slideq = static_cast<uint32_t>(quality.q() * Q_FACTOR);
        CDEBUG_LOG("%s value [%u]", quality.q_name().c_str(), adv->slideq);
        return;
    }

    if (g_switches_on(enable_vc_novelcvrq) && quality.q_name() == VC_NOVELCVRQ_NAME) {
        adv->vc_cvrq = static_cast<uint32_t>(quality.q() * Q_FACTOR);
        CDEBUG_LOG("%s value [%u]", quality.q_name().c_str(), adv->vc_cvrq);
        return;
    }

    if (g_switches_on(enable_vc_rewardcvrq) && quality.q_name() == VC_REWARDCVRQ_NAME) {
        adv->vc_cvrq = static_cast<uint32_t>(quality.q() * Q_FACTOR);
        CDEBUG_LOG("%s value [%u]", quality.q_name().c_str(), adv->vc_cvrq);
        return;
    }

    if (g_switches_on(enable_vc_tbcvrq) && quality.q_name() == VC_TBCVRQ_NAME) {
        adv->vc_cvrq = static_cast<uint32_t>(quality.q() * Q_FACTOR);
        CDEBUG_LOG("%s value [%u]", quality.q_name().c_str(), adv->vc_cvrq);
        return;
    }
}

/* !!注意!!注意!!注意!!注意!!
 * 构造请求
 * 因为不同model的make_request在bthread中并行执行, 为了避免数据的crash, 进而引发core的风险,
 * 在函数make_request及其调用函数中, 禁止对q_ctx, td, adv 中的同一线程变量进行写操作, 仅允许修改model自己的成员
 * !!注意!!注意!!注意!!注意!!
 */
int PredictorModel::make_request(im::remix::QueryContext* q_ctx, const NewPredictPhase* phases_conf) {
    CDEBUG_LOG("ready to make_request_data model [%s]", _model_name.c_str());
    _status = (q_ctx == NULL) ? -1 : 0;
    CHECK_STATUS(_status);
    ThreadData& td = TD(q_ctx);
    
    //merge实验参数
    _status = (phases_conf == NULL) ? -1 : 0;
    CHECK_STATUS(_status);
    _model_conf = phases_conf->get_models_by_key(_model_name);
    _status = (_model_conf == NULL) ? -1 : 0;
    CHECK_STATUS(_status);

    _status = (_model_conf->enabled() == 0) ? -1 : 0;
    CHECK_STATUS(_status);
    
    auto* arena = bes::proxy::get_arena(TD(q_ctx).besproxy_nanosvr_qctx.context());
    _request_data = FLAGS_enable_pb3_arena_predictor? 
            ::google::protobuf::Arena::CreateMessage<feed::predictor::api::RequestInnerData>(arena) : _request_data;
    _response_data = FLAGS_enable_pb3_arena_predictor?
            ::google::protobuf::Arena::CreateMessage<feed::predictor::api::ResponseData>(arena) : _response_data;

    if (_model_type == USERQ_MODEL) {
        _status = (_condition(q_ctx)) ? 0 : -1;
        CHECK_STATUS(_status);
        _req_num++;

        _status = make_query_schema(q_ctx);
        CHECK_STAT(_status == 0, -1, 
            "%s make_query_schema  failed!!", _model_name.c_str());

        _status = make_extra_pair_schema(q_ctx);
        CHECK_STAT(_status == 0, -1, 
            "%s extra_pair_schema  failed!!", _model_name.c_str());
    
        //获取实验参数
        _status = set_ovlexp(q_ctx);
        CHECK_STATUS(_status);
        return 0;
    }

    CDEBUG_LOG("_model_type[%d]", _model_type);

    if (_model_type == USQ_MODEL 
            || _model_type == POSITIONQ_MODEL
            || _model_type == POSITIONQ_UE_MODEL
            || _model_type == POSITIONQ_ESHOW_MODEL) {
        _adv_list = (TD(q_ctx).predictor_advlist);
        _status = (_adv_list == NULL) ? -1 : 0;
        CHECK_STATUS(_status);
        
        //根据请求信息判断是否请求q
        if (_adv_list->size() == 0){
            CDEBUG_LOG("_adv_list is NULL");
            _status = -1;
            return 0;
        }
        _status = (_condition(q_ctx)) ? 0 : -1;
        CHECK_STATUS(_status);
        _req_num++;
        
        CHECK_STAT_FATAL(false, -1, "deprecated branch, please check code");
        //_request_data->clear_pair_schema();
        //_request_data->clear_pair_items();
        //_request_data->clear_style_schema();
        //_request_data->clear_style_items();
        if (_request_data->query_schema_size() == 0) {
            //获取实验参数
            _status = set_ovlexp(q_ctx);
            CHECK_STATUS(_status);

            _status = make_query_schema(q_ctx);
            CHECK_STAT(_status == 0, -1, 
                "%s make_query_schema  failed!!", _model_name.c_str());
        } else {
            //_response_data->Clear();
            _channel->close_channel();
            for (int idx = 0; idx < _controllers.size(); idx++) {
                if (_controllers[idx] != NULL) {
                    delete _controllers[idx];
                    _controllers[idx] = NULL;
                }
            }
            _controllers.resize(0);
        }

        _status = make_pair_schema();
        CHECK_STAT(_status == 0, -1, 
            "%s make_pair_schema  failed!!", _model_name.c_str());
        
        _status = make_one_package_pair_schema_key(q_ctx);
        CHECK_STAT(_status == 0, -1, 
            "%s make_pair_schema_key  failed!!", _model_name.c_str());

        _status = make_extra_pair_schema(q_ctx);
        CHECK_STAT(_status == 0, -1,
            "%s extra_pair_schema  failed!!", _model_name.c_str());
        
        _status = make_one_package_style_schema_key(q_ctx);
        CHECK_STAT(_status == 0, -1,
            "%s make_style_schema_key  failed!!", _model_name.c_str());
        return 0;
    }

    //确定是否需要修改adv_list
    _adv_list = &(TD(q_ctx).original_advlist);
    if (g_switches_on(enable_skip_cache) && td._is_skip_cache) {
        _adv_list = &(td.skip_cache_advlist);
    }
    std::string adv_list_name = _model_conf->adv_list_name();
    adv_list_name = adv_list_name.empty() ? _model_name : adv_list_name;
    CDEBUG_LOG("find predictor_advlists[%s]", adv_list_name.c_str());
    if (td.predictor_advlists.count(adv_list_name) != 0) {
        CDEBUG_LOG("predictor_advlists[%s] found", adv_list_name.c_str());
        _adv_list = td.predictor_advlists[adv_list_name];
    }
    _status = (_adv_list == NULL) ? -1 : 0;
    CHECK_STATUS(_status);

    //根据请求信息判断是否请求q
    if (_adv_list->size() == 0){
        CDEBUG_LOG("_adv_list is NULL");
        _status = -1;
        return 0;
    }
    _status = (_condition(q_ctx)) ? 0 : -1;
    CHECK_STATUS(_status);

    _total_adv_num = _adv_list->size();
    // 当次pv, 当前模型是否需要使用pcache, 需要则拆分广告队列.
    // 由于src在pv中, 所以_qdiff_mode和_use_predictor_cache需要在pv来的时候确认
    if (TD(q_ctx).pcache_info.update_predictor_cache_redis) {
        int src_id = TD(q_ctx).aspreq_data.src_id[0];
        auto predictor_cache_model_src_conf =
                _model_conf->get_predictor_cache_model_src_conf_by_key(src_id);
        if (!predictor_cache_model_src_conf) {
            _use_predictor_cache = false;
            _qdiff_mode = false;
        } else {
            _use_predictor_cache = (predictor_cache_model_src_conf->use_predictor_cache() == 1);
            _qdiff_mode = (predictor_cache_model_src_conf->qdiff_mode() == 1);
        }
        if (_use_predictor_cache && FLAGS_bda_test) {
            _qdiff_mode = true;
        }
        if (_qdiff_mode && !_use_predictor_cache) {
            CFATAL_LOG("model[%s] predictor cache config error! not use pcache but in qdiff mode",
                    _model_name.c_str());
            return -1;
        }
        if (_use_predictor_cache) {
            CDEBUG_LOG("[Predictor Cache] phase[%s] model[%s] is using predictor cache, split_adv_list[%p]",
                    _phase_name.c_str(), _model_name.c_str(), _adv_list);
            if (split_adv_list(q_ctx, _adv_list) == 0){
                CDEBUG_LOG("split adv list success, cached_adv_list len = %d, need_send_predictor_adv_list len = %d",
                        _cached_adv_list.size(), _need_send_predictor_adv_list.size());
                _hit_cache_adv_num = _cached_adv_list.size();
                _adv_list = &_need_send_predictor_adv_list;
            }
        }
    }

    if (g_switches_on(skip_prediction_inheritor_advs) && _model_conf->is_skipping_inheritor_advs()) {
        skip_inheritor_advs(q_ctx); // TODO: split_adv_list()的重复实现，后续会重构。如果有其他跳过请求观星的逻辑，请联系chenfangrong确定。
    }

    //计算分包数
    _package_size = _model_conf->package_size();
    uint32_t pack_adv = td.elastic_manager.adv_per_pack();
    if (g_switches_on(enable_truncate_advlist) && pack_adv) {
        _package_size = pack_adv;
    }
    _status = (_package_size == 0) ? -1 : 0;
    CHECK_STAT(_status == 0, -1, 
        "%s _package_size == 0 ", _model_name.c_str());
    
    _package_num = (_adv_list->size() + _package_size - 1) / _package_size;
    CDEBUG_LOG("%s _package_num %zu", _model_name.c_str(), _package_num);
    _status = (_package_num == 0) ? -1 : 0;
    CHECK_STAT(_status == 0, -1, 
        "%s _package_num == 0 ", _model_name.c_str());
    _package_size = ((_adv_list->size() - 1) / _package_num) + 1;
    CDEBUG_LOG("%s _package_size %zu", _model_name.c_str(), _package_size);

    TD(q_ctx).predictor_status[_model_name] = MODEL_REQUEST_FAILED;
    _req_num++;

    //根据分包数确定大小
    _request_datas.resize(_package_num);  
    _response_datas.resize(_package_num);
    for (int i=0; i<_package_num; ++i) {
        _request_datas[i] = FLAGS_enable_pb3_arena_predictor?
            ::google::protobuf::Arena::CreateMessage<feed::predictor::api::RequestInnerData>(arena) :
            new feed::predictor::api::RequestInnerData;
        _response_datas[i] = FLAGS_enable_pb3_arena_predictor?
            ::google::protobuf::Arena::CreateMessage<feed::predictor::api::ResponseData>(arena) :
            new feed::predictor::api::ResponseData;
    }
    _status = make_query_schema(q_ctx);
    CHECK_STAT(_status == 0, -1, 
        "%s make_query_schema  failed!!", _model_name.c_str());
    
    _status = make_extra_pair_schema(q_ctx);
    CHECK_STAT(_status == 0, -1, 
        "%s extra_pair_schema  failed!!", _model_name.c_str());
    
    _status = make_pair_schema();
    CHECK_STAT(_status == 0, -1, 
        "%s make_pair_schema  failed!!", _model_name.c_str());
    //获取实验参数
    _status = set_ovlexp(q_ctx);
    CHECK_STATUS(_status);
    
    //复制请求包共有部分
    _status = copy_pb();
    CHECK_STAT(_status == 0, -1, 
        "%s copy_pb  failed!!", _model_name.c_str());

    _is_need_send = false;//这里只是和send()函数互斥
    _status = split_package_send(q_ctx);

    CHECK_STAT(_status == 0, -1, 
        "%s make_pair_schema_key  failed!!", _model_name.c_str());

    const QNameSet& q_name_set = _model_conf->q_name_set();
    _q_names.reserve(q_name_set.name_size());
    for (int i = 0; i < q_name_set.name_size(); i++) {
        _q_names.emplace_back(q_name_set.name(i));
    }
    if (_q_names.size() != 0) {
        ubmonitor::monitor_record_q_advlist(q_ctx, _q_names, _adv_list->size());
    }
    
    if (g_switches_on(enable_ecom_monitor)) {
        for (auto it = _adv_list->begin(); it != _adv_list->end(); ++it) {
            int ecom_monitor_type = ubmonitor::mapping_ecom_monitor_idx((*it)->trans_type);
            if (ecom_monitor_type >= 0) {
                _ecom_adv_list[ecom_monitor_type]++;
            }
        }
        CDEBUG_LOG("_ecom_adv_list ECOM_ORDER size[%u] ECOM_PAY size[%u]", 
            _ecom_adv_list[ECOM_ORDER], _ecom_adv_list[ECOM_PAY]);
    }

    return 0;
}

//清理线程数据
void PredictorModel::clear() {
    CDEBUG_LOG("ready to clear model [%s]", _model_name.c_str());
    print_kpi();
    for (int idx = 0; idx < _package_num; idx++) {
        if (!FLAGS_enable_pb3_arena_predictor && g_switches_on(enable_pair_schema_value_share)) {
            for (int item_idx = 0; item_idx < _request_datas[idx]->pair_items().size();
                    item_idx++) {
                ::google::protobuf::RepeatedPtrField< ::std::string>* values =
                    _request_datas[idx]->mutable_pair_items(item_idx)->mutable_values();
                //values->Reserve(values->size() * 2);
                //mutable_values() 无需判空
                while (values->size() > 0) {
                    values->ReleaseLast();
                }
            }
        }

        if (!FLAGS_enable_pb3_arena_predictor) {
            delete _request_datas[idx];
            delete _response_datas[idx];
        } else {
            _request_datas[idx] = nullptr;
            _response_datas[idx] = nullptr;
        }
    }

    if (!FLAGS_enable_pb3_arena_predictor) {
        PROTOBUF_CLEAR_PTR(feed::predictor::api::RequestInnerData, _request_data);
        PROTOBUF_CLEAR_PTR(feed::predictor::api::ResponseData, _response_data);
        _request_datas.clear();
        _response_datas.clear();
    } else {
        _request_data = nullptr;
        _response_data = nullptr;
    }
    _package_num = 0;
    _status = g_switches_on(predictor_schema_parallel) ? -1 : 0;
    _is_need_send = true;
    _read_time_out = 0;
    _channel->close_channel();
    for (int idx = 0; idx < _controllers.size(); idx++) {
        if (_controllers[idx] != NULL) {
            delete _controllers[idx];
            _controllers[idx] = NULL;
        }
    }
    _controllers.resize(0);
    _pair_reserved_extractor = NULL;
    _q_names.clear();
    _use_predictor_cache = false;
    _qdiff_mode = false;
    _cached_adv_list.clear();
    _need_send_predictor_adv_list.clear();
    _p_cache_map.clear();
    _hit_cache_adv_num = 0;
    _total_adv_num = 0;
    _send_adv_num = 0;
    _succ_adv_num = 0;
    _adv_list_without_inheritors.clear();

    _ecom_adv_list.clear();
    for (int i = 0; i < ECOM_MONITOR_TYPE_COUNT; ++i) {
        _ecom_adv_list.emplace_back(0);
    }
    
}

//填充query_schema
int PredictorModel::make_query_schema(im::remix::QueryContext* q_ctx) {
    if (q_ctx == NULL || _request_data == NULL || _model_conf == NULL) {
        CWARNING_LOG("q_ctx || _request_data || _model_conf is NULL");
        return -1;
    }
    CDEBUG_LOG("ready to make_query_schema model [%s]", _model_name.c_str());
    _request_data->set_search_id(TD(q_ctx).aspreq_data.qid_64);
    _request_data->set_cmd(_model_conf->cmd().c_str());
    
    int ret = -2;
    if (FLAGS_enable_use_a30_gpu_predictor || FLAGS_enable_use_gpu_predictor || TD(q_ctx).aspreq_data.ori_platform == "besas_hq") {
        if (TD(q_ctx).flow_control_manager.flow_pv_add(_model_conf->flow_control_buz_idx(), _package_num) < 0) {
            CWARNING_LOG("fc_buz_idx [%d] flow_pv_add error", _model_conf->flow_control_buz_idx());
        }
        ret = TD(q_ctx).flow_control_manager.judge_pass(_model_conf->flow_control_buz_idx());
        TD(q_ctx).flow_control_manager.set_buz_status(_model_conf->flow_control_buz_idx(), ret == 1 ? _package_num : 0);
    }
    // 这个开关打开代表真正通过流控判断是否下发，开关关闭表示只是落日志观察效果，不会走真正的流控逻辑判断下发
    if (g_switches_on(enable_predictor_flow_control_valid)) {
        if (ret == ::ads::flowlib::PV_CONTROL_PASS) {
            if (FLAGS_enable_use_a30_gpu_predictor && g_switches_on(enable_use_a30_gpu_predictor) && _model_conf->has_a30_gpucmd()) {
                _request_data->set_cmd(_model_conf->a30_gpucmd().c_str());
                CDEBUG_LOG("through flow control use a30_gpu, cmd from %s to %s", _model_conf->cmd().c_str(), _model_conf->a30_gpucmd().c_str());
            } else if ((FLAGS_enable_use_gpu_predictor || TD(q_ctx).aspreq_data.ori_platform == "besas_hq") && g_switches_on(enable_use_gpu_predictor) && _model_conf->has_gpucmd()) {
                _request_data->set_cmd(_model_conf->gpucmd().c_str());
                CDEBUG_LOG("through flow control use gpu, cmd from %s to %s", _model_conf->cmd().c_str(), _model_conf->gpucmd().c_str());
            }
        }
    } else {
        if (FLAGS_enable_use_a30_gpu_predictor && g_switches_on(enable_use_a30_gpu_predictor) && _model_conf->has_a30_gpucmd() && (TD(q_ctx).aspreq_data.qid_64 % uint64_t(1000)) < PD()->global_params_conf->enable_use_a30_gpu_predictor_ratio()) {
            _request_data->set_cmd(_model_conf->a30_gpucmd().c_str()); 
        } else if (FLAGS_enable_use_gpu_predictor && g_switches_on(enable_use_gpu_predictor) && _model_conf->has_gpucmd() && (TD(q_ctx).aspreq_data.qid_64 % uint64_t(1000)) < PD()->global_params_conf->enable_use_gpu_predictor_ratio()) {
            _request_data->set_cmd(_model_conf->gpucmd().c_str()); 
        }
    }

    if (g_switches_on(predictor_mri)) {
        _request_data->set_is_mri_trace(im::mri::is_trace());
        CDEBUG_LOG("request set_is_mri_trace[%u]", _request_data->is_mri_trace());
    }
    bsl::string cmatchs;
    aspreq_data_t& aspreq_data = TD(q_ctx).aspreq_data;
    for (int i = 0; i < aspreq_data.src_num; ++i) {
        if (i == 0) {
            cmatchs.appendf("%d", aspreq_data.cmatch[i]);
        } else {
            cmatchs.appendf(",%d", aspreq_data.cmatch[i]);
        }
    }
    _request_data->set_flow_type(cmatchs.c_str());  
    CDEBUG_LOG("predictor set flow_type[%s]", cmatchs.c_str());
    
    _request_data->set_upstream(PD()->container_id());
    CDEBUG_LOG("set upstream field: [%s]", STR_DEFAULT((PD()->container_id()).c_str(), "-"));

    const NewSchemaSet& schema_set = _model_conf->query_schemas();
    size_t schema_size = schema_set.schemas_size();
    SchemaExtractorManager* schema_manager = SchemaExtractorManager::instance();
    bsl::hashset<uint64_t> schema_default_set;
    bool isset_schema_default = false;
    int src_id = TD(q_ctx).aspreq_data.src_id[0];

    const std::string& schema_default_modelnames = PD()->global_params_conf->schema_default_modelnames();
    const std::string& schema_default_srcids = PD()->global_params_conf->schema_default_srcids();
    CHECK_STAT_FATAL(schema_default_modelnames != "", -1, "schema_default_modelnames para is null");
    CHECK_STAT_FATAL(schema_default_srcids != "", -1, "schema_default_srcids para is null");
    if ((is_string_in_config(schema_default_modelnames, _model_name.c_str()))
        && (is_src_in_config(schema_default_srcids, src_id))){
        std::string schema_default_schemanames = PD()->global_params_conf->schema_default_schemanames();
        CHECK_STAT_FATAL(schema_default_schemanames != "", -1, "schema_default_schemanames para is null");
        std::vector<std::string> schema_name_vector;
        CDEBUG_LOG("set schema[%s] to default - ,src_ids[%d], model_names[%s]", 
        schema_default_schemanames.c_str(), src_id, schema_default_modelnames.c_str());
        parse_string_into_string_vector(schema_default_schemanames, schema_name_vector);
        //schema_default_set.create(schema_name_vector.size());
        CHECK_STAT_FATAL(schema_default_set.create(schema_name_vector.size() * 2) == 0, -1,
            "failed creat hash set, setnum[%d]", schema_name_vector.size() * 2);
        for(int i = 0; i < schema_name_vector.size(); i++)
        {
            uint64_t schmea_sign = 0;
            CHECK_FUNC_FATAL(schema_manager->generate_key_sign(schema_name_vector[i].c_str(), &schmea_sign), -1,
            "failed to generate_key_sign for key[%s]", schema_name_vector[i].c_str());
            CHECK_STAT_FATAL(schema_default_set.set(schmea_sign) == bsl::HASH_INSERT_SEC, -1,
                "schema_default insert sign failed sign[%u] schema[%s]", schmea_sign, schema_name_vector[i].c_str());
        }
        isset_schema_default = true;
        schema_name_vector.clear();
    }

    for (size_t s_idx = 0; s_idx < schema_size; ++s_idx) {
        const std::string& schema_name = schema_set.schemas(s_idx);
        // 1. get sign
        uint64_t sign = 0;
        CHECK_FUNC_FATAL(schema_manager->generate_key_sign(schema_name.c_str(), &sign), -1,
            "failed to generate_key_sign for key[%s]", schema_name.c_str());
        // 2. get schema-key
        const char* schema_key = schema_manager->find_schema_key(sign);
        CHECK_STAT_FATAL(schema_key != NULL, -1, "model[%s] schema[%s] not found",
                _model_name.c_str(), schema_name.c_str());
        // 3. get schema-value
        query_schema_extractor extractor = nullptr;
        schema_manager->find_extractor(sign, extractor);
        CHECK_STAT_FATAL(extractor != NULL, -1, "model[%s] schema[%s] extractor not found",
                _model_name.c_str(), schema_name.c_str());
        CDEBUG_LOG("START query-schema[%s]", schema_name.c_str());
        _request_data->add_query_schema(schema_key);
        if (isset_schema_default && bsl::HASH_EXIST == schema_default_set.get(sign)) {
            _request_data->mutable_query_item()->add_values("-");
            CDEBUG_LOG("set model[%s] srcid[%d] schema[%s] to -", 
            _model_name.c_str(), src_id, schema_key);
        } else {
            const char* schema_value = extractor(q_ctx);
            CHECK_STAT_FATAL(schema_value != NULL, -1, "extract query-schema[%s] failed", schema_name.c_str());
            _request_data->mutable_query_item()->add_values(schema_value);
            CDEBUG_LOG("set model[%s] srcid[%d] schema[%s] to [%s]",
                    _model_name.c_str(), src_id, schema_key, schema_value);
        }
    }
    schema_default_set.destroy();
    if (FLAGS_enable_intent_session_framework &&
            g_switches_on(enable_intent_session_framework)) {
        make_auto_query_schema(q_ctx);
    }
    if (_model_type == USERQ_MODEL) {
        _request_data->add_pair_schema("userinfo");
        ReqInnerPairLevel* req_pair = _request_data->add_pair_items();
        aspreq_data_t* asp_req = &TD(q_ctx).aspreq_data;
        if (asp_req->mob_cuid[0] != '\0') {
            req_pair->add_values(asp_req->mob_cuid);
        } else if (asp_req->baidu_id[0] != '\0') {
            req_pair->add_values(asp_req->baidu_id);
        } else {
            req_pair->add_values("no_userid");
        }
    }
    return 0;
}

// 拆分adv_list, 分为命中predictor cache部分, 和不命中部分
int PredictorModel::split_adv_list(im::remix::QueryContext* q_ctx, adv_list_t* adv_list) {
    CDEBUG_LOG("ready to split adv list, phase_name[%s] model[%s]", _phase_name.c_str(), _model_name.c_str());
    if (q_ctx == NULL) {
        CWARNING_LOG("model [%s] exit", _model_name.c_str());
        return -1;
    }
    if (!adv_list) {
        CFATAL_LOG("adv_list is null, model[%s]", _model_name.c_str());
        return -1;
    }
    ThreadData& td = TD(q_ctx);
    PCacheReadMap* model_level_map = nullptr;
    if (td.pcache_info.predictor_cache_read_map.find(_phase_name) != td.pcache_info.predictor_cache_read_map.end()) {
        if (td.pcache_info.predictor_cache_read_map[_phase_name].find(_model_name) !=
                td.pcache_info.predictor_cache_read_map[_phase_name].end()) {
            model_level_map = &td.pcache_info.predictor_cache_read_map[_phase_name][_model_name];
        }
    }
    if (!model_level_map) {
        CDEBUG_LOG("model_level_map not find, phase_name[%s] model_name[%s]",
                _phase_name.c_str(), _model_name.c_str());
        return -1;
    }

    adv_list_t::iterator it = adv_list->begin();
    for (; it != adv_list->end(); ++it) {
        advt_data_t* adv = *it;
        if (model_level_map->find(adv->com_idea_id) != model_level_map->end()) {
            _cached_adv_list.insert_adv(adv);
            if (!_qdiff_mode) {
                adv->cache_adv_type |= PREDICTOR_CACHE_TYPE;
            } else {
                // qdiff模式下, 所有广告仍然需要发送给观星
                _need_send_predictor_adv_list.insert_adv(adv);
            }
        } else {
            _need_send_predictor_adv_list.insert_adv(adv);
        }
    }
    return 0;
}

int PredictorModel::skip_inheritor_advs(im::remix::QueryContext* q_ctx) {
    // 跳过继承者广告请求观星。由于`_adv_list`可能指向`origin_advlist`，为避免篡改原始advlist，此处通过往另一个advlist中添加需要请求的广告，再赋给`_adv_list`的方式来实现跳过，而不直接从`_adv_list`中删除。
    CHECK_FATAL_RETURN(q_ctx);
    for (adv_list_t::iterator it = _adv_list->begin(); it != _adv_list->end(); ++it) {
        if (is_inheritor(*it)) {
            CDEBUG_LOG("inheritor adv[%lu] in model[%s] is not needed to be sent to the predictor.",
                    (*it)->idea_id, _model_name.c_str());
            continue;
        }

        _adv_list_without_inheritors.insert_adv(*it);
    }
    _adv_list = &_adv_list_without_inheritors;
    return 0;
}

// 解析从cache读取的观星结果
int PredictorModel::parse_response_data_from_cache(im::remix::QueryContext* q_ctx) {
    if (_qdiff_mode) {
        // qdiff模式下, 不再解析从cache把q值到adv中, 直接使用观星返回的结果
        CDEBUG_LOG("model[%s] is in qdiff mode, skip parse_response_data_from_cache", _model_name.c_str());
        return 0;
    }
    CDEBUG_LOG("ready to parse_response from cache, model [%s]", _model_name.c_str());
    ThreadData& td = TD(q_ctx);
    PCacheReadMap* model_level_map = nullptr;
    if (td.pcache_info.predictor_cache_read_map.find(_phase_name) !=
            td.pcache_info.predictor_cache_read_map.end()) {
        if (td.pcache_info.predictor_cache_read_map[_phase_name].find(_model_name) !=
                td.pcache_info.predictor_cache_read_map[_phase_name].end()) {
            model_level_map = &td.pcache_info.predictor_cache_read_map[_phase_name][_model_name];
        }
    }
    if (!model_level_map) {
        CDEBUG_LOG("model_level_map not find, phase_name[%s] model_name[%s]",
                _phase_name.c_str(), _model_name.c_str());
        return 0;
    }

    adv_list_t::iterator it = _cached_adv_list.begin();
    for (int r_idx = 0; it != _cached_adv_list.end(); ++r_idx, ++it) {
        advt_data_t* adv = *it;
        if (model_level_map->find(adv->com_idea_id) != model_level_map->end()) {
            for (uint32_t q_idx = 0; q_idx < (*model_level_map)[adv->com_idea_id]->result_qualities_size(); ++q_idx) {
                auto quality = (*model_level_map)[adv->com_idea_id]->mutable_result_qualities(q_idx);
                if (!quality) {
                    CFATAL_LOG("quality is null");
                    return -1;
                }
                // 查表, 先将qid替换为qname
                std::string q_id = quality->q_name();
                CDEBUG_LOG("q_id is %s", q_id.c_str());
                auto q_id_to_q_name = PD()->q_name_mappings->get_q_id_to_q_name_by_key(q_id);
                if (q_id_to_q_name) {
                    const std::string& q_name = q_id_to_q_name->q_name();
                    quality->set_q_name(q_name);
                    CDEBUG_LOG("[Predictor Cache] replace qid[%s] to qname[%s]", q_id.c_str(), q_name.c_str());
                }
                if (_adv_response_handler != NULL) {
                    CDEBUG_LOG("model[%s] use adv_response_handler to parser predictor results", _model_name.c_str());
                    _adv_response_handler(q_ctx, *quality, *it);
                } else {
                    CDEBUG_LOG("model[%s] use default function to parser predictor results", _model_name.c_str());
                    parse_adv_response(q_ctx, *quality, *it, true);
                }
                // 再将qname重新替换为qid
                if (q_id_to_q_name) {
                    CDEBUG_LOG("[Predictor Cache] replace qname[%s] to qid[%s]",
                            quality->q_name().c_str(), q_id.c_str());
                    quality->set_q_name(q_id);
                }
            }
        }
    }
    CDEBUG_LOG("success parse_response_data_from_cache");
    return 0;
}

//填充extra_pair_schema
int PredictorModel::make_extra_pair_schema(im::remix::QueryContext* q_ctx) {
    CDEBUG_LOG("ready to make_extra_pair_schema model [%s]", _model_name.c_str());
    const NewSchemaSet& schema_set = _model_conf->extra_pair_schemas();
    size_t schema_size = schema_set.schemas_size();
    SchemaExtractorManager* schema_manager = SchemaExtractorManager::instance();
    for (size_t s_idx = 0; s_idx < schema_size; ++s_idx) {
        const std::string& schema_name = schema_set.schemas(s_idx);
        new_extra_schema_handler extractor = schema_manager->find_extra_extractor_new(schema_name.c_str());
        CHECK_STAT_FATAL(extractor != NULL, -1, "extractor[%s] not found", schema_name.c_str());
        CHECK_FUNC(extractor(q_ctx, _request_data), -1, "failed to fill extra pair schema for[%s]",
                schema_name.c_str());
    }
    return 0;
}

int PredictorModel::make_auto_query_schema(im::remix::QueryContext* q_ctx) {
    CDEBUG_LOG("ready to make_auto_query_schema model [%s]", _model_name.c_str());
    const NewSchemaSet& schema_set = _model_conf->auto_query_schemas();
    size_t schema_size = schema_set.schemas_size();
    SchemaExtractorManager* schema_manager = SchemaExtractorManager::instance();
    for (size_t s_idx = 0; s_idx < schema_size; ++s_idx) {
        const std::string& schema_name = schema_set.schemas(s_idx);
        // 1. get sign
        uint64_t sign = 0;
        CHECK_FUNC_FATAL(schema_manager->generate_key_sign(schema_name.c_str(), &sign), -1,
            "failed to generate_key_sign for key[%s]", schema_name.c_str());
        auto_query_schema_extractor extractor = nullptr;
        schema_manager->find_extractor(sign, extractor);
        CHECK_STAT_FATAL(extractor != NULL, -1, "extractor[%s] not found", schema_name.c_str());
        const char* schema_value = extractor(q_ctx, schema_name);
        _request_data->add_query_schema(schema_name.c_str());
        CHECK_STAT_FATAL(schema_value != NULL, -1, "extract query-schema[%s] failed", schema_name.c_str());
        _request_data->mutable_query_item()->add_values(schema_value);
        CDEBUG_LOG("set model[%s] schema[%s] to [%s]",
                    _model_name.c_str(), schema_name.c_str(), schema_value);
    }
    return 0;
}

//填充modellist
int PredictorModel::set_modellist(im::remix::QueryContext* q_ctx) {
    CDEBUG_LOG("ready to set_modellist model [%s]", _model_name.c_str());
    const char* subcmd_list = _model_conf->subcmd().c_str();
    for (base::StringSplitter s(subcmd_list, ','); s; ++s) {
        std::string subcmd(s.field(), s.length());
        _request_data->add_modellist(subcmd);  
        CDEBUG_LOG("set subcmd[%s] to modellist", subcmd.c_str());
    }
    return 0;
}

//填充pair_schema
int PredictorModel::make_pair_schema() {
    CDEBUG_LOG("ready to make_pair_schema model [%s]", _model_name.c_str());
    if (_adv_list->empty() == true) {
        CDEBUG_LOG("skip pack advlist schemas cause advlist is empty");
        return 0;
    }
    const NewSchemaSet& schema_set = _model_conf->pair_schemas();
    size_t schema_size = schema_set.schemas_size();
    _pair_extractors.resize(schema_size);
    SchemaExtractorManager* schema_manager = SchemaExtractorManager::instance();

    // 1. fill schema-key & construct pair-carrier
    for (size_t s_idx = 0; s_idx < schema_size; ++s_idx) {
        const std::string& schema_name = schema_set.schemas(s_idx);
        // 1.1 get key-sign
        uint64_t sign = 0;
        CHECK_FUNC_FATAL(schema_manager->generate_key_sign(schema_name.c_str(), &sign), -1,
            "failed to generate_key_sign for key[%s]", schema_name.c_str());
        // 1.2 fill pair-schema-key
        SchemaExtractorManager* schema_manager = SchemaExtractorManager::instance();
        const char* schema_key = schema_manager->find_schema_key(sign);
        CHECK_STAT_FATAL(schema_key != NULL, -1, "model[%s] schema[%s] not found",
                _model_name.c_str(), schema_name.c_str());
        _request_data->add_pair_schema(schema_key);
        // 1.3 construct extractor_carrier
        pair_schema_extractor extractor = nullptr;
        schema_manager->find_extractor(sign, extractor);
        CHECK_STAT_FATAL(extractor != NULL, -1, "model[%s] schema[%s] extractor not found",
                _model_name.c_str(), schema_name.c_str());
        bool is_sf_data_pre_sta_parallel = g_switches_on(predictor_schema_parallel) && (_phase_name == UNIFIED_PREDICT_PHASE);
        if (!is_sf_data_pre_sta_parallel && g_switches_on(enable_pair_schema_value_share))
        {
            int extractor_idx = schema_manager->find_extractor_idx(sign);
            CHECK_STAT_FATAL(extractor_idx >= 0, -1, "[%s]extractor_idx not found", schema_name.c_str());
            _pair_extractors[s_idx].extractor_idx = extractor_idx;
        }
        _pair_extractors[s_idx].extractor = extractor;
        _pair_extractors[s_idx].schema_name = schema_name.c_str();
    }
    // pair_reserved
    const std::string& pair_reserved = schema_set.reserved();
    if (pair_reserved.size()) {
        uint64_t sign = 0;
        CHECK_FUNC_FATAL(schema_manager->generate_key_sign(pair_reserved.c_str(), &sign), -1,
                "failed to generate_key_sign for key[%s]", pair_reserved.c_str());
        CDEBUG_LOG("generate_key_sign for key[%s] sign[%lu]", pair_reserved.c_str(), sign);
        SchemaExtractorManager* schema_manager = SchemaExtractorManager::instance();
        const char* schema_key = schema_manager->find_schema_key(sign);
        CHECK_STAT_FATAL(schema_key != NULL, -1, "failed to find schema-key for [%lu]", sign);
        //_request_data->add_pair_schema(schema_key);
        pair_reserved_extractor extractor = schema_manager->find_pair_reserved_extractor(sign);
        CHECK_STAT_FATAL(extractor != NULL, -1, "pair_reserved_extractor[%s] not found", pair_reserved.c_str());
        _pair_reserved_extractor = extractor;
    }
    
    return 0;
}

//填充style_schema_key
int PredictorModel::make_one_package_style_schema_key(im::remix::QueryContext* q_ctx) {

    CHECK_FATAL_RETURN(q_ctx != NULL);
    CDEBUG_LOG("ready to make_style_schema_key model [%s]", _model_name.c_str());
    int cur_rank = 0;
    
    if (_model_name == "feedpositionq") {
        std::unordered_map<int, std::unordered_set<int>>& cur_candidate_rank_postep_list_map 
            = TD(q_ctx).cur_candidate_rank_postep_list_map;
        if (cur_candidate_rank_postep_list_map.find(cur_rank) == cur_candidate_rank_postep_list_map.end()) {
            CDEBUG_LOG("candidate postep list of cur_rank[%d] is empty", cur_rank);
            return -1;
        }
        // 加载style_schema
        if (!PD()->global_params_conf->has_posq_style_schema()) {
            CFATAL_LOG("style_schema is null");
        }
        string posq_style_schema = PD()->global_params_conf->posq_style_schema();
        CHECK_STAT_FATAL(!posq_style_schema.empty(), -1, "posq_style_schema is null");
        _request_data->add_style_schema(posq_style_schema);
        
        int request_num = 0;
        std::unordered_set<int>& candidate_postep_set = cur_candidate_rank_postep_list_map[cur_rank]; 
        adv_list_t::iterator it = _adv_list->begin();
        for (; it != _adv_list->end(); ++it) {
            ReqInnerStyleLevel* req_style = _request_data->add_style_items();
            CHECK_STAT_FATAL(req_style != NULL, -1, "faied to add ReqStyleLevel item");
            std::vector<rank_pos_q_value_t>& pos_info_vec = (*it)->posq_struct_list;
            for (size_t idx = 0; idx < pos_info_vec.size(); ++idx) {
                int pos_step = pos_info_vec[idx].pos;
                if (candidate_postep_set.find(pos_step) == candidate_postep_set.end()) {
                    // 对请求q值的位置进行过滤
                    CDEBUG_LOG("posq adv[%lu] rank[%d] pos_step[%d] not find", 
                            (*it)->idea_id, cur_rank, pos_step);
                    continue;
                }
                ReqStyleElem* adv_style_values = req_style->add_values();
                CHECK_STAT_FATAL(adv_style_values != NULL, -1, "faied to add ReqStyleElem item");
                adv_style_values->add_values(std::to_string(pos_step).c_str());     
                request_num += 1;
            }
            CDEBUG_LOG("posq cur_adv[%lu] has style_size[%d]", (*it)->idea_id, req_style->values_size());
        }
        TD(q_ctx).posq_style_req_num = request_num;
        CDEBUG_LOG("style_item_size[%d], feedpositionq make request num[%d]", _request_data->style_items_size(), request_num);
    } 

    if (_model_name == "feedpositionq_ue") {
        std::unordered_map<int, std::unordered_set<int>>& cur_posq_ue_candidate_rank_postep_list_map 
            = TD(q_ctx).cur_posq_ue_candidate_rank_postep_list_map;
        if (cur_posq_ue_candidate_rank_postep_list_map.find(cur_rank) == cur_posq_ue_candidate_rank_postep_list_map.end()) {
            CDEBUG_LOG("candidate posq_ue postep list of cur_rank[%d] is empty", cur_rank);
            return -1;
        }
        // 加载style_schema
        if (!PD()->global_params_conf->has_posq_ue_style_schema()) {
            CFATAL_LOG("style_schema is null");
            return -1;
        }
        string posq_ue_style_schema = PD()->global_params_conf->posq_ue_style_schema();
        CHECK_STAT_FATAL(!posq_ue_style_schema.empty(), -1, "posq_ue_style_schema is null");
        _request_data->add_style_schema(posq_ue_style_schema);
        
        int request_num = 0;
        std::unordered_set<int>& candidate_postep_set = cur_posq_ue_candidate_rank_postep_list_map[cur_rank]; 
        adv_list_t::iterator it = _adv_list->begin();
        for (; it != _adv_list->end(); ++it) {
            ReqInnerStyleLevel* req_style = _request_data->add_style_items();
            CHECK_STAT_FATAL(req_style != NULL, -1, "faied to add ReqStyleLevel item");
            std::vector<rank_pos_q_value_t>& pos_info_vec = (*it)->posq_ue_struct_list;
            for (size_t idx = 0; idx < pos_info_vec.size(); ++idx) {
                int pos_step = pos_info_vec[idx].pos;
                if (candidate_postep_set.find(pos_step) == candidate_postep_set.end()) {
                    // 对请求q值的位置进行过滤
                    CDEBUG_LOG("posq_ue adv[%lu] rank[%d] pos_step[%d] not find", 
                            (*it)->idea_id, cur_rank, pos_step);
                    continue;
                }
                ReqStyleElem* adv_style_values = req_style->add_values();
                CHECK_STAT_FATAL(adv_style_values != NULL, -1, "faied to add ReqStyleElem item");
                adv_style_values->add_values(std::to_string(pos_step).c_str());     
                request_num += 1;
            }
            CDEBUG_LOG("posq_ue cur_adv[%lu] has style_size[%d]", (*it)->idea_id, req_style->values_size());
        }
        TD(q_ctx).posq_ue_style_req_num = request_num;
        CDEBUG_LOG("style_item_size[%d], feedpositionq_ue make request num[%d]", 
                _request_data->style_items_size(), request_num);
    }

    if (_model_name == "feedpositionq_eshow") {
        std::unordered_map<int, std::unordered_set<int>>& cur_posq_eshow_candidate_rank_postep_list_map
            = TD(q_ctx).cur_posq_eshow_candidate_rank_postep_list_map;
        if (cur_posq_eshow_candidate_rank_postep_list_map.find(cur_rank) == cur_posq_eshow_candidate_rank_postep_list_map.end()) {
            CDEBUG_LOG("candidate posq_eshow postep list of cur_rank[%d] is empty", cur_rank);
            return -1;
        }
        // 加载style_schema
        if (!PD()->global_params_conf->has_posq_eshow_style_schema()) {
            CFATAL_LOG("style_schema is null");
            return -1;
        }
        string posq_eshow_style_schema = PD()->global_params_conf->posq_eshow_style_schema();
        CHECK_STAT_FATAL(!posq_eshow_style_schema.empty(), -1, "posq_eshow_style_schema is null");
        _request_data->add_style_schema(posq_eshow_style_schema);

        int request_num = 0;
        std::unordered_set<int>& candidate_postep_set = cur_posq_eshow_candidate_rank_postep_list_map[cur_rank];
        adv_list_t::iterator it = _adv_list->begin();
        for (; it != _adv_list->end(); ++it) {
            ReqInnerStyleLevel* req_style = _request_data->add_style_items();
            CHECK_STAT_FATAL(req_style != NULL, -1, "faied to add ReqStyleLevel item");
            std::vector<rank_pos_q_value_t>& pos_info_vec = (*it)->posq_eshow_struct_list;
            for (size_t idx = 0; idx < pos_info_vec.size(); ++idx) {
                int pos_step = pos_info_vec[idx].pos;
                if (candidate_postep_set.find(pos_step) == candidate_postep_set.end()) {
                    // 对请求q值的位置进行过滤
                    CDEBUG_LOG("posq_eshow adv[%lu] rank[%d] pos_step[%d] not find",
                            (*it)->idea_id, cur_rank, pos_step);
                    continue;
                }
                ReqStyleElem* adv_style_values = req_style->add_values();
                CHECK_STAT_FATAL(adv_style_values != NULL, -1, "faied to add ReqStyleElem item");
                adv_style_values->add_values(std::to_string(pos_step).c_str());
                request_num += 1;
            }
            CDEBUG_LOG("posq_eshow cur_adv[%lu] has style_size[%d]", (*it)->idea_id, req_style->values_size());
        }
        TD(q_ctx).posq_eshow_style_req_num = request_num;
        CDEBUG_LOG("style_item_size[%d], feedpositionq_eshow make request num[%d]",
                _request_data->style_items_size(), request_num);
    }
    return 0;
}

//复制填充各个分包的共用字段
int PredictorModel::copy_pb() {
    CDEBUG_LOG("ready to copy_pb model [%s]", _model_name.c_str());
    for (int i = 0; i < _package_num; i++) {
        _request_datas[i]->CopyFrom(*_request_data);
    }
    return 0;
}

int PredictorModel::split_package_send(im::remix::QueryContext* q_ctx) {
    CDEBUG_LOG("ready to split_package_send model [%s]", _model_name.c_str());
    adv_list_t::iterator it = _adv_list->begin();
    int idx = 0;
    int package_adv_cnt = 0;
    int package_idx = 0;
    _status = ovlexp_route(q_ctx);
    CHECK_STATUS(_status);
    int request_num = 0;
    feed::predictor::api::ApiService_Stub stub(_channel);

    for (; it != _adv_list->end(); ++it) {
        CHECK_STAT_FATAL(_package_size != 0, -1, "_package_num error!!");
        CHECK_STAT_FATAL(idx / _package_size < _request_datas.size(), -1, "_package_num error!!");
        ReqInnerPairLevel* req_pair = _request_datas[idx / _package_size]->add_pair_items();
        CHECK_STAT_FATAL(req_pair != NULL, -1, "faied to add ReqPairLevel item");
        size_t schema_size = _pair_extractors.size();
        bool is_sf_data_pre_sta_parallel = g_switches_on(predictor_schema_parallel) && (_phase_name == UNIFIED_PREDICT_PHASE);
        for (size_t s_idx = 0; s_idx < schema_size; ++s_idx) {
            if (!is_sf_data_pre_sta_parallel && g_switches_on(enable_pair_schema_value_share))
            {
                CDEBUG_LOG("enable_pair_schema_value_share enable");
                int extractor_idx = _pair_extractors[s_idx].extractor_idx;
                if (extractor_idx >= (*it)->schema_value.size() || extractor_idx < 0) {
                    CFATAL_LOG("extractor_idx no found");
                    return -1;
                }
                std::string* schema_value = &((*it)->schema_value[extractor_idx]);
                if (schema_value->empty()) {
                    const char* value = _pair_extractors[s_idx].extractor(q_ctx, *it);
                    CHECK_STAT_FATAL(value != NULL, -1, "extract query-schema[%s] failed",
                            _pair_extractors[s_idx].schema_name);
                    *schema_value = value;
                }
                //AddAllocated通过ReleaseLast释放不能和add_*混用
                if (FLAGS_enable_pb3_arena_predictor) {
                    req_pair->add_values(*schema_value);
                } else {
                    req_pair->mutable_values()->AddAllocated(schema_value);
                }
            } else {
                const char* schema_value = _pair_extractors[s_idx].extractor(q_ctx, *it);
                CHECK_STAT_FATAL(schema_value != NULL, -1, "extract query-schema[%s] failed", 
                        _pair_extractors[s_idx].schema_name);
                req_pair->add_values(schema_value);
            }
        }
        // pair_reserved
        if (_pair_reserved_extractor) {
            std::string pair_reserved_value;
            uint32_t str_size = 0;
            CDEBUG_LOG("split_package_send(): pair_reserved_extractor is running...");
            uint32_t ret = _pair_reserved_extractor(q_ctx, *it, pair_reserved_value, str_size);
            CDEBUG_LOG("split_package_send(): pair_reserved_value length[%u] ret[%u]", 
                    str_size, ret);
            if (0 == ret) {
                req_pair->set_reserved((void*)(pair_reserved_value.data()), str_size);
                CDEBUG_LOG("split_package_send(): pair_reserved_value length[%u]", 
                        str_size);
            } else {
                CDEBUG_LOG("split_package_send(): extract pair_reserved_schema failed");
            }
        }

        idx++;
        ++package_adv_cnt;
        if (package_adv_cnt == _package_size) {
            package_adv_cnt = 0;
            im::rpc::GSTRpcController* controller = new(std::nothrow)  im::rpc::GSTRpcController;
            CHECK_STAT_FATAL(controller != NULL, -1, 
                "models[%s] controller new failed!!", _model_name.c_str());
            im::gst::GSTController* gst_cntl = controller->get_transport_controller();
            CHECK_STAT_FATAL(gst_cntl != NULL, -1, 
                "models[%s] get_transport_controller failed!!", _model_name.c_str());
            _controllers.push_back(controller);

            if (FLAGS_qa_distinguish_predictor_playback) {
                uint64_t search_id = _request_datas[package_idx]->search_id();
                _request_datas[package_idx]->set_search_id(search_id + package_idx);
            }

            CDEBUG_LOG("model[%s] request_datas[%d][%s]", _model_name.c_str(), package_idx,
                    _request_datas[package_idx]->ShortDebugString().c_str());
            
            ////////// FETE_TRACE_LOG //////////
            if (FLAGS_qa_fete_trace) {
                print_fete_trace_log(TD(q_ctx).aspreq_data.qid_64, 
                        (_model_name + "_" + std::to_string(package_idx)).c_str(), 
                        FETE_TRACE_REQUEST, _request_datas[package_idx]);
            }
            ////////// FETE_TRACE_LOG //////////

            if ((g_switches_on(enable_stra_predictor_tmo) && g_switches_on(trochi_framework) && TD(q_ctx).trochi_index_conf) 
                || (g_switches_on(elastic_framework) && g_switches_on(enable_elastic_framework_on_predictor) && TD(q_ctx).elastic_manager.elastic_id())) {
                set_remain_time(_channel);
            }
            stub.inference(controller, _request_datas[package_idx], _response_datas[package_idx], NULL);
            _send_adv_num += _request_datas[package_idx]->pair_items_size();
            auto* handler = gst_cntl->handler();
            if (handler && _model_name.c_str()) {
                handler->set_sub_service_name(_model_name.c_str());
            }
            package_idx++;
        }
    }
    if (package_adv_cnt > 0) {
        im::rpc::GSTRpcController* controller = new(std::nothrow)  im::rpc::GSTRpcController;
        CHECK_STAT_FATAL(controller != NULL, -1, 
            "models[%s] controller new failed!!", _model_name.c_str());
        im::gst::GSTController* gst_cntl = controller->get_transport_controller();
        CHECK_STAT_FATAL(gst_cntl != NULL, -1, 
            "models[%s] get_transport_controller failed!!", _model_name.c_str());
        _controllers.push_back(controller);

        if (FLAGS_qa_distinguish_predictor_playback) {
            uint64_t search_id = _request_datas[package_idx]->search_id();
            _request_datas[package_idx]->set_search_id(search_id + package_idx);
        }
        CDEBUG_LOG("model[%s] request_datas[%d][%s]", _model_name.c_str(), package_idx,
                _request_datas[package_idx]->ShortDebugString().c_str());

        ////////// FETE_TRACE_LOG //////////
        if (FLAGS_qa_fete_trace) {
            print_fete_trace_log(TD(q_ctx).aspreq_data.qid_64, 
                    (_model_name + "_" + std::to_string(package_idx)).c_str(), 
                    FETE_TRACE_REQUEST, _request_datas[package_idx]);
        }
        ////////// FETE_TRACE_LOG //////////
        
        if ((g_switches_on(enable_stra_predictor_tmo) && g_switches_on(trochi_framework) && TD(q_ctx).trochi_index_conf)
            || (g_switches_on(elastic_framework) && g_switches_on(enable_elastic_framework_on_predictor) && TD(q_ctx).elastic_manager.elastic_id())) {
            set_remain_time(_channel);
        }
        stub.inference(controller, _request_datas[package_idx], _response_datas[package_idx], NULL);
        _send_adv_num += _request_datas[package_idx]->pair_items_size();
        auto* handler = gst_cntl->handler();
        if (handler && _model_name.c_str()) {
            handler->set_sub_service_name(_model_name.c_str());
        }
    }
    CDEBUG_LOG("send_package over pachage_cnt:%d, package_adv_cnt:%d", (package_idx + 1), package_adv_cnt);
    //因为只在分区域计费中使用，是原生逻辑，因为有core风险，所以加个开关去掉
    if (!g_switches_on(predictor_schema_parallel)) {
        TD(q_ctx).roiq_area_style_req_num = request_num;
        CDEBUG_LOG("roiq_area make request num[%d]", request_num);
    }
    return 0;
}
    
//填充pair_schema_key
int PredictorModel::make_one_package_pair_schema_key(im::remix::QueryContext* q_ctx) {
    CHECK_FATAL_RETURN(q_ctx != NULL);
    CDEBUG_LOG("ready to make_pair_schema_key model [%s]", _model_name.c_str());
    adv_list_t::iterator it = _adv_list->begin();
    for (; it != _adv_list->end(); ++it) {
        ReqInnerPairLevel* req_pair = _request_data->add_pair_items();
        CHECK_STAT_FATAL(req_pair != NULL, -1, "faied to add ReqPairLevel item");
        size_t schema_size = _pair_extractors.size();
        for (size_t s_idx = 0; s_idx < schema_size; ++s_idx) {
            const char* schema_value = _pair_extractors[s_idx].extractor(q_ctx, *it);
            CHECK_STAT_FATAL(schema_value != NULL, -1, "extract query-schema[%s] failed", 
                    _pair_extractors[s_idx].schema_name);
            req_pair->add_values(schema_value);
            CDEBUG_LOG("adv[%lu] set model[%s] schema[%s] to [%s]", (*it)->idea_id,
                    _model_name.c_str(), _pair_extractors[s_idx].schema_name, schema_value);
        }
    }
    return 0;
}

//获取路由
int PredictorModel::ovlexp_route(im::remix::QueryContext* q_ctx) {
    const char* plat_tag = PD()->process_data_conf->predictor_platform_tag().c_str();
    const char* plat_name = _module_name.c_str();
    int create_result = -1;
    char condition[NORMAL_BUFFER_LEN];

    // 从文件中读取特定的q的配置, 并决定从GSTRpcChannel下发brpc_switch和headers
    bool is_deliver_brpc_switch_and_headers = false;
    im::gst::GSTBrpcSwitch brpc_switch = im::gst::GSTBrpcSwitch::DEFAULT;
    std::map<std::string, std::string>& headers = TD(q_ctx).headers;
    if (FLAGS_enable_gst_brpc_switches) {
        for (int i = 0; i < PD()->gst_brpc_switches->switches_size(); ++i) {
            auto& gst_brpc_switch = PD()->gst_brpc_switches->switches(i);
            const std::string& gst_tag = gst_brpc_switch.gst_tag();
            uint32_t switch_val = gst_brpc_switch.switch_type();
            if (_module_name == gst_tag && im::gst::IsValidGSTBrpcSwitchValue(switch_val)) {
                brpc_switch = static_cast<im::gst::GSTBrpcSwitch>(switch_val);
                is_deliver_brpc_switch_and_headers = true;
                CDEBUG_LOG("set is_deliver_brpc_switch_and_headers = true, _module_name[%s]",
                        _module_name.c_str());
                break;
            }
        }
    }

    const char* exp_route = get_exp_route(TD(q_ctx).lvlexp_info, plat_name);
    if (exp_route != NULL) {
        snprintf(condition, sizeof(condition), "%s:%s", plat_tag, exp_route);
        if (FLAGS_enable_gst_brpc_switches && is_deliver_brpc_switch_and_headers) {
            create_result = _channel->create_channel(condition, NULL, brpc_switch, &headers);
        } else {
            create_result = _channel->create_channel(condition);
        }
    } else {
        const char* ovlexp_route = get_exp_route(TD(q_ctx).ovlexp_info, plat_name);
        //先尝试从platform中取值，所有q迁移完成，取消从model_name获取逻辑
        if (ovlexp_route != NULL) {
            snprintf(condition, sizeof(condition), "%s:%s", plat_tag, ovlexp_route);
            if (FLAGS_enable_gst_brpc_switches && is_deliver_brpc_switch_and_headers) {
                create_result = _channel->create_channel(condition, NULL, brpc_switch, &headers);
            } else {
                create_result = _channel->create_channel(condition);
            }
        } else {
            const char* ovlexp_route = get_exp_route(TD(q_ctx).ovlexp_info, "api_tag", plat_name);
            if (ovlexp_route != NULL) {
                snprintf(condition, sizeof(condition), "%s:%s", plat_tag, ovlexp_route);
                if (FLAGS_enable_gst_brpc_switches && is_deliver_brpc_switch_and_headers) {
                    create_result = _channel->create_channel(condition, NULL, brpc_switch, &headers);
                } else {
                    create_result = _channel->create_channel(condition);
                }
            }
        }
    }

    if (create_result != 0) {
        snprintf(condition, sizeof(condition), "%s:%s", plat_tag, "n");
        if (FLAGS_enable_gst_brpc_switches && is_deliver_brpc_switch_and_headers) {
            create_result = _channel->create_channel(condition, NULL, brpc_switch, &headers);
        } else {
            create_result = _channel->create_channel(condition);
        }
    }

    CDEBUG_LOG("predictor platform is [%s]", condition);
    if (create_result != 0) {
        CDEBUG_LOG("predictor platform is [-]", condition);
        create_result = _channel->create_channel();
    }
    if (create_result != 0) {
        return -1;
    }
    return 0;
}

int PredictorModel::set_ovlexp(im::remix::QueryContext* q_ctx) {
    control_header::ovlexp_t* ovlexp_info = TD(q_ctx).ovlexp_info;
    if (ovlexp_info == NULL) {
        CWARNING_LOG("ovlexp_info is null");
        return -1;
    }
    _request_data->mutable_itp_request_header()->set_cmd(0);
    size_t module_params_size = ovlexp_info->module_params_size();
    for (size_t idx = 0; idx < module_params_size; ++idx) {
        const control_header::module_param_t& module_param_info = ovlexp_info->module_params(idx);

        //从对应的module_name中获取实验透传
        if (module_param_info.module_name() == _module_name) {
            module_param_t* module_param = 
                _request_data->mutable_itp_request_header()->mutable_ovlexp()->add_module_params();
            CHECK_STAT_FATAL(module_param != NULL, -1, 
                "models[%s] module_param is NULL!!", _model_name.c_str());
            module_param->set_module_name(_module_name);
            size_t params_size = module_param_info.params_size();
            for (size_t p_idx = 0; p_idx < params_size; ++p_idx) {
                ovlexp_param_t* ovlexp_param = module_param->add_params();
                CHECK_STAT_FATAL(ovlexp_param != NULL, -1, 
                    "models[%s] ovlexp_param is NULL!!", _model_name.c_str());
                const control_header::ovlexp_param_t& ovlexp_param_info =
                    module_param_info.params(p_idx);
                ovlexp_param->set_name(ovlexp_param_info.name());
                ovlexp_param->set_value(ovlexp_param_info.value());
            }
        }
 
        //将观星实验信息从predictor中迁移至model_name对应的module_name后移除
        if (strncmp(module_param_info.module_name(), PREDICTOR_NAME,
                    strlen(PREDICTOR_NAME)) == 0) {
            module_param_t* module_param = 
                _request_data->mutable_itp_request_header()->mutable_ovlexp()->add_module_params();
            CHECK_STAT_FATAL(module_param != NULL, -1, 
                "models[%s] module_param is NULL!!", _model_name.c_str());
            module_param->set_module_name(PREDICTOR_NAME);
            size_t params_size = module_param_info.params_size();
            for (size_t p_idx = 0; p_idx < params_size; ++p_idx) {
                ovlexp_param_t* ovlexp_param = module_param->add_params();
                CHECK_STAT_FATAL(ovlexp_param != NULL, -1, 
                    "models[%s] ovlexp_param is NULL!!", _model_name.c_str());
                const control_header::ovlexp_param_t& ovlexp_param_info =
                    module_param_info.params(p_idx);
                ovlexp_param->set_name(ovlexp_param_info.name());
                ovlexp_param->set_value(ovlexp_param_info.value());
            }
        }
    }
    size_t exp_ids_size = ovlexp_info->exp_ids_size();
    for (size_t idx = 0; idx < exp_ids_size; ++idx) {
        const char * value = ovlexp_info->exp_ids(idx);
        CHECK_STAT_FATAL(value != NULL, -1, 
            "models[%s] value is NULL!!", _model_name.c_str());
        _request_data->mutable_itp_request_header()->mutable_ovlexp()->add_exp_ids(value);
    }
    return 0;
}

// usq解析保存结果
int PredictorModel::usq_parse_response_new(im::remix::QueryContext* q_ctx) {
    size_t result_num = _response_data->results_size();
    CHECK_STAT(TD(q_ctx).predictor_advlist != NULL, -1, "predictor_advlist is NULL");
    adv_list_t& adv_list = *(TD(q_ctx).predictor_advlist);
    CHECK_STAT(adv_list.size() == result_num, -1, "check_response failed");
    adv_list_t::iterator it = adv_list.begin();
    for (size_t idx = 0; idx < result_num && it != adv_list.end(); ++idx, ++it) {
        advt_data_t* cur_adv = *it;
        if (cur_adv->bid_type == CPM_BID_TYPE) {
            CDEBUG_LOG("cpm_adv[%lu]", cur_adv->idea_id);
            continue;
        }
        const feed::predictor::api::ResInstance* res_pair =
            _response_data->mutable_results(idx);
        CHECK_STAT(res_pair != NULL, -1, "feedusq result[%lu] is NULL", idx);

        uint32_t instance_err_no = res_pair->instance_error_no();
        if (instance_err_no != 0) {
            CWARNING_LOG("feedusq predictor instance error, err[%d]", instance_err_no);
            continue;
        }

        size_t quality_size = res_pair->instance_results_size();
        for (size_t quality_idx = 0; quality_idx < quality_size;
                quality_idx++) {
            const feed::predictor::api::ResQuality& quality = res_pair->instance_results(quality_idx);
            uint32_t q_error_no = quality.q_error_no();
            if (q_error_no != 0) {
                CWARNING_LOG("failed to parse quality[%s], err[%d]",
                        quality.q_name().c_str(), q_error_no);
                continue;
            }
            if (strcmp(USQ_NAME, quality.q_name().c_str()) == 0) {
                (*it)->ubmq = (uint32_t) (quality.q() * Q_FACTOR);

                // 保留原始 ubmq 的值
                (*it)->ori_ubmq = (uint32_t) (quality.q() * Q_FACTOR); 
                CDEBUG_LOG("idea_id[%lu] save ori_ubmq[%u]", 
                        (*it)->idea_id, (*it)->ori_ubmq);
                CDEBUG_LOG("feedusq value [%u]", (*it)->ubmq);
                break;
            }
            else {
                CDEBUG_LOG("feedusq q_name [%s]", quality.q_name().c_str()); 
            }
        }
    }
    return 0;
}

//读取positionq结果
int PredictorModel::parse_response_positionq_data_on_style_level(im::remix::QueryContext* q_ctx) {
    CHECK_STAT(q_ctx != NULL, -1, "q_ctx is NULL");
    CHECK_STAT(TD(q_ctx).predictor_advlist != NULL, -1, "predictor_advlist is NULL");
    
    std::unordered_map<int, std::unordered_set<int>>& cur_candidate_rank_postep_list_map 
        = TD(q_ctx).cur_candidate_rank_postep_list_map;
    int cur_rank = 0;
    if (cur_candidate_rank_postep_list_map.find(cur_rank) == cur_candidate_rank_postep_list_map.end()) {
        CDEBUG_LOG("parse posq candidate_postep list of cur_rank[%d] is empty", cur_rank);
        return -1;
    }
    std::unordered_set<int>& candidate_posstep_set = cur_candidate_rank_postep_list_map[cur_rank];
    int result_num = _response_data->results_size();
    adv_list_t& adv_list = *(TD(q_ctx).predictor_advlist);
    CDEBUG_LOG("posq return adv_list size[%d], candidate_posstep_set size[%d], req_num[%d], q_num[%d]", 
            adv_list.size(), candidate_posstep_set.size(), TD(q_ctx).posq_style_req_num, result_num);
    CHECK_STAT((TD(q_ctx).posq_style_req_num == result_num), -1, "check_response failed");
    int idx_res = 0 ;
    
    for (iterator iter = adv_list.begin(); iter != adv_list.end(); ++iter) {
        std::vector<rank_pos_q_value_t>& pos_info_vec = (*iter)->posq_struct_list;
        for (int inx_style = 0; inx_style < pos_info_vec.size(); ++inx_style, ++idx_res) {
            // 查找q值对应的位置
            int pos_step = pos_info_vec[inx_style].pos;
            if (candidate_posstep_set.find(pos_step) == candidate_posstep_set.end()) {
                CDEBUG_LOG("posq adv[%lu] rank[%d] pos_step[%d] not find", 
                        (*iter)->idea_id, cur_rank, pos_step);
                --idx_res;
                continue;
            }
            if (idx_res >= result_num) {
                break;
            }
            const feed::predictor::api::ResInstance* res_pair =
                _response_data->mutable_results(idx_res);
            CHECK_STAT(res_pair != NULL, -1, "feedpositionq result[%lu] is NULL", idx_res);
            uint32_t instance_err_no = res_pair->instance_error_no();
            if (instance_err_no != 0) {
                CWARNING_LOG("feedpositionq predictor instance error, err[%d]", instance_err_no);
                continue;
            }
       
            size_t quality_size = res_pair->instance_results_size();
            for (size_t quality_idx = 0; quality_idx < quality_size;
                    quality_idx++) {
                const feed::predictor::api::ResQuality& quality = res_pair->instance_results(quality_idx);
                uint32_t q_error_no = quality.q_error_no();
                if (q_error_no != 0) {
                    CWARNING_LOG("failed to parse quality[%s], err[%d]",
                            quality.q_name().c_str(), q_error_no);
                    continue;
                }
                if (quality.q_name() == POSITIONQ_NAME){
                    (*iter)->posq_struct_list[inx_style].q_value = (uint32_t) (quality.q() * Q_FACTOR);
                    CDEBUG_LOG("return cur_adv[%lu], cur_rank[%d], pos_step[%d], index_posq[%d] , q_value[%d]",
                        (*iter)->idea_id, cur_rank, (*iter)->posq_struct_list[inx_style].pos, idx_res,
                        (*iter)->posq_struct_list[inx_style].q_value);
                    TD(q_ctx).q_value_monitor[POSITIONQ_NAME].emplace_back(
                            (*iter)->posq_struct_list[inx_style].q_value);
                    break;
                }
            }
        }
    }

    CDEBUG_LOG("usq return adv_list size[%d], req_num[%d], id_res_num[%d]", 
            adv_list.size(), TD(q_ctx).usq_style_req_num, idx_res);
    return 0;
}

int PredictorModel::parse_response_positionq_ue_data_on_style_level(im::remix::QueryContext* q_ctx) {
    CHECK_STAT(q_ctx != NULL, -1, "q_ctx is NULL");
    CHECK_STAT(TD(q_ctx).predictor_advlist != NULL, -1, "predictor_advlist is NULL");

    std::unordered_map<int, std::unordered_set<int>>& cur_posq_ue_candidate_rank_postep_list_map
        = TD(q_ctx).cur_posq_ue_candidate_rank_postep_list_map;
    int cur_rank = 0;
    if (cur_posq_ue_candidate_rank_postep_list_map.find(cur_rank) == cur_posq_ue_candidate_rank_postep_list_map.end()) {
        CDEBUG_LOG("parse posq candidate_postep list of cur_rank[%d] is empty", cur_rank);
        return -1;
    }
    std::unordered_set<int>& candidate_posstep_set = cur_posq_ue_candidate_rank_postep_list_map[cur_rank];
    int result_num = _response_data->results_size();
    adv_list_t& adv_list = *(TD(q_ctx).predictor_advlist);
    CDEBUG_LOG("posq_ue return adv_list size[%d], candidate_posstep_set size[%d], req_num[%d], q_num[%d]",
            adv_list.size(), candidate_posstep_set.size(), TD(q_ctx).posq_ue_style_req_num, result_num);
    CHECK_STAT((TD(q_ctx).posq_ue_style_req_num == result_num), -1, "check_response failed");
    int idx_res = 0 ;

    for (iterator iter = adv_list.begin(); iter != adv_list.end(); ++iter) {
        std::vector<rank_pos_q_value_t>& pos_info_vec = (*iter)->posq_ue_struct_list;
        for (int inx_style = 0; inx_style < pos_info_vec.size(); ++inx_style, ++idx_res) {
            // 查找q值对应的位置
            int pos_step = pos_info_vec[inx_style].pos;
            if (candidate_posstep_set.find(pos_step) == candidate_posstep_set.end()) {
                CDEBUG_LOG("posq adv[%lu] rank[%d] pos_step[%d] not find",
                        (*iter)->idea_id, cur_rank, pos_step);
                --idx_res;
                continue;
            }
            if (idx_res >= result_num) {
                break;
            }
            const feed::predictor::api::ResInstance* res_pair =
                _response_data->mutable_results(idx_res);
            CHECK_STAT(res_pair != NULL, -1, "feedpositionq result[%lu] is NULL", idx_res);
            uint32_t instance_err_no = res_pair->instance_error_no();
            if (instance_err_no != 0) {
                CWARNING_LOG("feedpositionq predictor instance error, err[%d]", instance_err_no);
                continue;
            }

            size_t quality_size = res_pair->instance_results_size();
            for (size_t quality_idx = 0; quality_idx < quality_size;
                    quality_idx++) {
                const feed::predictor::api::ResQuality& quality = res_pair->instance_results(quality_idx);
                uint32_t q_error_no = quality.q_error_no();
                if (q_error_no != 0) {
                    CWARNING_LOG("failed to parse quality[%s], err[%d]",
                            quality.q_name().c_str(), q_error_no);
                    continue;
                }
                if (quality.q_name() == POSITIONQ_UE_NAME){
                    (*iter)->posq_ue_struct_list[inx_style].q_value = (uint32_t) (quality.q() * Q_FACTOR);
                    CDEBUG_LOG("return cur_adv[%lu], cur_rank[%d], pos_step[%d], index_posq_ue[%d], q_value[%d]",
                        (*iter)->idea_id, cur_rank, (*iter)->posq_ue_struct_list[inx_style].pos, idx_res,
                        (*iter)->posq_ue_struct_list[inx_style].q_value);
                    if (g_switches_on(enable_hunpai_posq_ue_monitor)) {
                        TD(q_ctx).q_value_monitor[POSITIONQ_UE_NAME].emplace_back(
                                (*iter)->posq_ue_struct_list[inx_style].q_value);
                    }
                    break;
                }
            }
        }
    }

    CDEBUG_LOG("posq return adv_list size[%d], req_num[%d], id_res_num[%d]",
            adv_list.size(), TD(q_ctx).posq_ue_style_req_num, idx_res);
    return 0;
}

int PredictorModel::parse_response_positionq_eshow_data_on_style_level(im::remix::QueryContext* q_ctx) {
    CHECK_STAT(q_ctx != NULL, -1, "q_ctx is NULL");
    CHECK_STAT(TD(q_ctx).predictor_advlist != NULL, -1, "predictor_advlist is NULL");

    std::unordered_map<int, std::unordered_set<int>>& cur_posq_eshow_candidate_rank_postep_list_map
        = TD(q_ctx).cur_posq_eshow_candidate_rank_postep_list_map;
    int cur_rank = 0;
    if (cur_posq_eshow_candidate_rank_postep_list_map.find(cur_rank) == cur_posq_eshow_candidate_rank_postep_list_map.end()) {
        CDEBUG_LOG("parse posq candidate_postep list of cur_rank[%d] is empty", cur_rank);
        return -1;
    }
    std::unordered_set<int>& candidate_posstep_set = cur_posq_eshow_candidate_rank_postep_list_map[cur_rank];
    int result_num = _response_data->results_size();
    adv_list_t& adv_list = *(TD(q_ctx).predictor_advlist);
    CDEBUG_LOG("posq_eshow return adv_list size[%d], candidate_posstep_set size[%d], req_num[%d], q_num[%d]",
            adv_list.size(), candidate_posstep_set.size(), TD(q_ctx).posq_eshow_style_req_num, result_num);
    CHECK_STAT((TD(q_ctx).posq_eshow_style_req_num == result_num), -1, "check_response failed");
    int idx_res = 0 ;

    for (iterator iter = adv_list.begin(); iter != adv_list.end(); ++iter) {
        std::vector<rank_pos_q_value_t>& pos_info_vec = (*iter)->posq_eshow_struct_list;
        for (int inx_style = 0; inx_style < pos_info_vec.size(); ++inx_style, ++idx_res) {
            int pos_step = pos_info_vec[inx_style].pos;
            if (candidate_posstep_set.find(pos_step) == candidate_posstep_set.end()) {
                CDEBUG_LOG("posq adv[%lu] rank[%d] pos_step[%d] not find",
                        (*iter)->idea_id, cur_rank, pos_step);
                --idx_res;
                continue;
            }
            if (idx_res >= result_num) {
                break;
            }
            const feed::predictor::api::ResInstance* res_pair =
                _response_data->mutable_results(idx_res);
            CHECK_STAT(res_pair != NULL, -1, "feedpositionq result[%lu] is NULL", idx_res);
            uint32_t instance_err_no = res_pair->instance_error_no();
            if (instance_err_no != 0) {
                CWARNING_LOG("feedpositionq eshow predictor instance error, err[%d]", instance_err_no);
                continue;
            }

            size_t quality_size = res_pair->instance_results_size();
            for (size_t quality_idx = 0; quality_idx < quality_size;
                    quality_idx++) {
                const feed::predictor::api::ResQuality& quality = res_pair->instance_results(quality_idx);
                uint32_t q_error_no = quality.q_error_no();
                if (q_error_no != 0) {
                    CWARNING_LOG("failed to parse quality[%s], err[%d]",
                            quality.q_name().c_str(), q_error_no);
                    continue;
                }
                if (quality.q_name() == POSITIONQ_ESHOW_NAME){
                    (*iter)->posq_eshow_struct_list[inx_style].q_value = (uint32_t) (quality.q() * Q_FACTOR);
                    CDEBUG_LOG("return cur_adv[%lu], cur_rank[%d], pos_step[%d], index_posq_eshow[%d], q_value[%d]",
                        (*iter)->idea_id, cur_rank, (*iter)->posq_eshow_struct_list[inx_style].pos, idx_res,
                        (*iter)->posq_eshow_struct_list[inx_style].q_value);
                    if (g_switches_on(enable_hunpai_posq_eshow_monitor)) {
                        TD(q_ctx).q_value_monitor[POSITIONQ_ESHOW_NAME].emplace_back(
                                (*iter)->posq_eshow_struct_list[inx_style].q_value);
                    }
                    break;
                }
            }
        }
    }

    CDEBUG_LOG("posq return adv_list size[%d], req_num[%d], id_res_num[%d]",
            adv_list.size(), TD(q_ctx).posq_eshow_style_req_num, idx_res);
    return 0;
}

int PredictorModel::parse_response_examq(im::remix::QueryContext* q_ctx) {
    CHECK_STAT(q_ctx != NULL, -1, "q_ctx is NULL");
    CHECK_STAT(TD(q_ctx).predictor_advlist != NULL, -1, "predictor_advlist is NULL");
    int result_num = _response_data->results_size();
    adv_list_t& adv_list = *(TD(q_ctx).predictor_advlist);
    int idx_res = 0;
    map<uint32_t, uint32_t>& rank_examq_map = TD(q_ctx).examq_rank_map;
    for (iterator iter = adv_list.begin(); iter != adv_list.end(); ++iter, ++idx_res) {
        if (idx_res >= result_num) {
            break;
        }
        const feed::predictor::api::ResInstance* res_pair =
                _response_data->mutable_results(idx_res);
        CHECK_STAT(res_pair != NULL, -1, "examq result[%lu] is NULL", idx_res);
        uint32_t instance_err_no = res_pair->instance_error_no();
        if (instance_err_no != 0) {
            CWARNING_LOG("examq predictor instance error, err[%d]", instance_err_no);
            continue;
        }
        size_t quality_size = res_pair->instance_results_size();
        for (size_t quality_idx = 0; quality_idx < quality_size;
                    quality_idx++) {
            const feed::predictor::api::ResQuality& quality = res_pair->instance_results(quality_idx);
            uint32_t q_error_no = quality.q_error_no();
            if (q_error_no != 0) {
                CWARNING_LOG("failed to parse quality[%s], err[%d]",
                        quality.q_name().c_str(), q_error_no);
                continue;
            }
            if (quality.q_name() == EXAMQ_NAME) {
                uint32_t examq_cur_rank = TD(q_ctx).examq_cur_rank;
                rank_examq_map[examq_cur_rank] = (uint32_t) (quality.q() * Q_FACTOR);
                CDEBUG_LOG("examq rank[%d] examq[%u]", examq_cur_rank, rank_examq_map[examq_cur_rank]);
                TD(q_ctx).q_value_monitor[EXAMQ_NAME].emplace_back(rank_examq_map[examq_cur_rank]);
            }
        }
    }
    return 0;
}

}
}

/* vim: set expandtab ts=4 sw=4 sts=4 tw=100: */
